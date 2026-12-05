/**********     INCLUDES        **********/
#include "can_transmitter.h"
#include "drivers/drivers.h"

#include "event_groups.h"
#include "semphr.h"

#include <string.h>

/**********		DEFINES		**********/
/**
 * @brief The normal buffers and the array initialization size is all determined automatically from what is input
 * to the number of high priority messages.
 */
#define CAN1_TX_NUM_REG_MSGS				(CAN1_TX_BUFFER_ELEMENTS - CAN1_TX_NUM_HIGH_PRI_MSGS)
#define CAN2_TX_NUM_REG_MSGS				(CAN2_TX_BUFFER_ELEMENTS - CAN2_TX_NUM_HIGH_PRI_MSGS)
#define CAN_TX_TOT_MSGS                 CAN1_TX_BUFFER_ELEMENTS
/**
 * @brief This defines the constants for the array size based on which CAN instance has more buffers.
 */
/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/
struct prv_can_tx_ctrl_struct
{
    FDCAN_GlobalTypeDef* canbus;
    can_transmit_handle_t handles[CAN_TX_TOT_MSGS];
    uint8_t num_high_pri_msgs;
    uint32_t time_between_msgs;
    TaskHandle_t task_handle;
};

static prv_can_tx_ctrl_t prv_can1 =
{
    .canbus = FDCAN1,
    .num_high_pri_msgs = CAN1_TX_NUM_HIGH_PRI_MSGS,
};

static prv_can_tx_ctrl_t prv_can2 =
{
    .canbus = FDCAN2,
    .num_high_pri_msgs = CAN2_TX_NUM_HIGH_PRI_MSGS,
};

/**
 * @brief Protects the create msg functions in case two tasks try to
 * create a message at the same time they cant end up with the same one.
 */
static SemaphoreHandle_t prv_create_msg_mutex = NULL;

/**********		STATIC FUNCTION DECLRATIONS		**********/
static void prv_task_can_transmit(void* context);
static void prv_delete_handle(can_transmit_handle_t* hndl);
static void prv_set_handle_pending(can_transmit_handle_t* hndl);		//Sets pending equal to true.
static void prv_set_handle_not_pending(can_transmit_handle_t* hndl);	//Sets pending equal to false.
static void prv_can_tx_bto_int_handler(prv_can_tx_ctrl_t* can_tx_ctrl);		//Called when the CAN TX BTO interrupt is triggered.
static void prv_can1_tx_bto_int_handler();		//Called when the CAN TX BTO interrupt is triggered.
static void prv_can2_tx_bto_int_handler();		//Called when the CAN TX BTO interrupt is triggered.
static can_transmit_handle_t* prv_get_high_pri_handle(prv_can_tx_ctrl_t* can_tx_ctrl, uint8_t index);
static can_transmit_handle_t* prv_get_reg_handle(prv_can_tx_ctrl_t* can_tx_ctrl, uint8_t index);    

/**********		STATIC FUNCTION DEFINITIONS		**********/
static void prv_task_can_transmit(void* context)
{
    prv_can_tx_ctrl_t* this_context = (prv_can_tx_ctrl_t*)context;

    FDCAN_GlobalTypeDef* canbus = this_context->canbus;
    uint32_t min_time_between_ms = this_context->time_between_msgs;
    uint8_t num_high_pri_handles = this_context->num_high_pri_msgs;
    uint8_t num_reg_handles = CAN_TX_TOT_MSGS - num_high_pri_handles;
    

    uint32_t current_time_ms = 0;
    uint32_t time_till_next = pdMS_TO_TICKS(500);
    uint32_t last_tx_timestamp = 0;
    uint8_t restart_position = 0;
    uint8_t i = restart_position;

    while (1)
    {
    	current_time_ms = xTaskGetTickCount();
        /* First check the high priority handles and see if any of them need to be transmitted. */
        for (uint8_t x = 0; x < num_high_pri_handles; x++)
        {
            can_transmit_handle_t* this_high_pri_handle = prv_get_high_pri_handle(this_context, x);
        	if (this_high_pri_handle->active == true)							//If a high priority handle is active, it needs to be sent.
        	{
        		prv_set_handle_pending(this_high_pri_handle);					//Set it as pending to be sent.
        		can_tx(canbus, CAN_TX_TOT_MSGS - num_high_pri_handles + x);		//Request the buffer to be sent.
        		last_tx_timestamp = current_time_ms;
        		if ((this_high_pri_handle->delete_on_send == true)  && (this_high_pri_handle->tx_bto_cb == NULL))				//If it is a delete on send, delete it.
        		{
        			prv_delete_handle(this_high_pri_handle);
        		}
        		xTaskDelayUntil(&current_time_ms, pdMS_TO_TICKS(min_time_between_ms));	//Delay for min time between.
        		can_transmit_set_inactive(this_high_pri_handle);		//This will just return false if it was deleted.
        		current_time_ms = xTaskGetTickCount();					//Reset the current time.
        	}
        }


        time_till_next = 0xFFFFFFFF;//pdMS_TO_TICKS(500);

        uint8_t i = restart_position;
        do
        {
            can_transmit_handle_t* this_handle = prv_get_reg_handle(this_context, i);
            /* If the the handle doesnt point to a buffer go to the next one. */
            if (this_handle->buf == NULL)
            {
                continue;
            }
            /* If it's not active go to the next one. */
            if (this_handle->active == false)
            {
                continue;
            }

            /*
             * If the period is one shot, send it then in-activate it, if delete after send is set,
             * delete it. Delay for the min time between messages.
             */
            if (this_handle->period_ms == CAN_TRANSMIT_PERIOD_ONE_SHOT)
            {
            	prv_set_handle_pending(this_handle);
                can_tx(canbus, i);
                last_tx_timestamp = current_time_ms;
        		if ((this_handle->delete_on_send == true) && (this_handle->tx_bto_cb == NULL))				//If it is a delete on send, delete it.
        		{
        			prv_delete_handle(this_handle);
        		}
                can_transmit_set_inactive(this_handle);
                time_till_next = min_time_between_ms;
                restart_position = i;
                break;
            }

            int32_t time_since_last = current_time_ms - this_handle->last_time_sent;
            /* If the time since the last TX is greater than the period... */
            if (time_since_last >= this_handle->period_ms)
            {
                /* Transmit the message. */
            	prv_set_handle_pending(this_handle);
                can_tx(canbus, i);

                /* Reset the last time sent. */
                this_handle->last_time_sent = current_time_ms;
                
                time_till_next = min_time_between_ms;
                last_tx_timestamp = current_time_ms;
                restart_position = i + 1;

                /* Make sure were not trying to restart at a value higher than possible. */
                if (restart_position >= num_reg_handles)
                {
                	restart_position = 0;
                }
                break;
            }
            else
            {
                /* If the buffer isn't due to be sent... */
                /* Calculate how much time is left till it is ready to be sent. */
                int32_t next = this_handle->period_ms - time_since_last;
                /* Check if this is less than the current amount of time to wait. */
                if (next <= time_till_next)
                {
                    time_till_next = next;
                }   
            }
        } while ((i = ((i + 1) % num_reg_handles)) != restart_position);

        if (can_get_last_error_code(canbus) == CAN_ERROR_CODE_ACK_ERROR)
        {

        }

        /*
         * We want to make sure that if something was sent we wait for the min time between even if
         * another handle is newly activating notifying the task.
         */
     //   if (time_till_next != 0xFFFFFFFF)
       // {
       // 	time_till_next = time_till_next - (xTaskGetTickCount() - current_time_ms);
       // 	vTaskDelay(min_time_between_ms);
        //}
        ulTaskNotifyTake(pdFALSE, time_till_next);
        int32_t delayed_time_ms = xTaskGetTickCount() - last_tx_timestamp;
        if (delayed_time_ms < min_time_between_ms)
        {
        	vTaskDelay(min_time_between_ms - delayed_time_ms);
        }

    }
    /*** END OF TASK. ***/
    vTaskDelete(NULL);
}

static void prv_delete_handle(can_transmit_handle_t* hndl)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
    	return;
    }
    memset(hndl, 0, sizeof(can_transmit_handle_t));
}

static void prv_set_handle_pending(can_transmit_handle_t* hndl)
{
	hndl->pending = true;
}

static void prv_set_handle_not_pending(can_transmit_handle_t* hndl)
{
	hndl->pending = false;
}

static void prv_can_tx_bto_int_handler(prv_can_tx_ctrl_t* can_tx_ctrl)
{
	/* Find the handles that are marked pending, check if their BTO bit is set,
	 * if it is, call the callback if it's not NULL, then mark the handle not pending.
	 */
	FDCAN_GlobalTypeDef* can = can_tx_ctrl->canbus;
	can_transmit_handle_t* handles = can_tx_ctrl->handles;
	uint32_t bto_msk = can_get_tx_bto_reg(can);
	for (uint8_t i = 0; i < CAN_TX_TOT_MSGS; i++)
	{
		if (handles[i].pending == false)
		{
			continue;
		}
		if (handles[i].tx_bto_cb == NULL)
		{
			continue;
		}
		//Pending is true, it has a callback.
		uint32_t buf_index = can_get_tx_buffer_index(can, handles[i].buf);
		uint32_t buf_msk = 1 << buf_index;
		if (bto_msk & buf_msk)
		{
			handles[i].tx_bto_cb(xTaskGetTickCountFromISR());
			prv_set_handle_not_pending(&handles[i]);
            if (handles[i].delete_on_send == true)
            {
                prv_delete_handle(&handles[i]);
            }
		}
	}
}

static void prv_can1_tx_bto_int_handler()
{
	prv_can_tx_bto_int_handler(&prv_can1);
}

static void prv_can2_tx_bto_int_handler()
{
	prv_can_tx_bto_int_handler(&prv_can2);
}


static can_transmit_handle_t* prv_get_high_pri_handle(prv_can_tx_ctrl_t* can_tx_ctrl, uint8_t index)
{
	if (index >= can_tx_ctrl->num_high_pri_msgs) { return NULL; }
	return &can_tx_ctrl->handles[CAN_TX_TOT_MSGS - can_tx_ctrl->num_high_pri_msgs + index];
}
static can_transmit_handle_t* prv_get_reg_handle(prv_can_tx_ctrl_t* can_tx_ctrl, uint8_t index)
{
	uint8_t num_reg_handles = CAN_TX_TOT_MSGS - can_tx_ctrl->num_high_pri_msgs;
	if (index >= num_reg_handles) { return NULL; }
	return &can_tx_ctrl->handles[index];
}

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
bool can_transmit_run(FDCAN_GlobalTypeDef* can, uint32_t min_time_between_msg_ms)
{
    if (prv_create_msg_mutex == NULL)
    {
    	prv_create_msg_mutex = xSemaphoreCreateMutex();
    }
    if (prv_create_msg_mutex == NULL)
    {
        return false;
    }

    BaseType_t val = pdFAIL;
    if (can == FDCAN1)
    {
    	if (prv_can1.task_handle != NULL)
    	{
    		return true;
    	}
    	prv_can1.time_between_msgs = min_time_between_msg_ms;
    	TaskHandle_t* task_handle = &prv_can1.task_handle;
        val = xTaskCreate(prv_task_can_transmit, "CAN_TX_1", 900 / 4, &prv_can1, 3, task_handle);
    }
    else if (can == FDCAN2)
    {
    	if (prv_can2.task_handle != NULL)
    	{
    		return true;
    	}
    	prv_can2.time_between_msgs = min_time_between_msg_ms;
    	TaskHandle_t* task_handle = &prv_can2.task_handle;
        val = xTaskCreate(prv_task_can_transmit, "CAN_TX_2", 900 / 4, &prv_can2, 3, task_handle);
    }

    if (val == pdPASS)
    {
    	return true;
    }
    else
    {
    	return false;
    }
}

bool can_transmit_delete_task(FDCAN_GlobalTypeDef* can)
{
	prv_can_tx_ctrl_t* can_tx_ctrl;
    if (can == FDCAN1)
    {
    	can_tx_ctrl = &prv_can1;
    }

    else if (can == FDCAN2)
    {
    	can_tx_ctrl = &prv_can2;
    }
    else
    {
    	return false;
    }

    if (can_tx_ctrl->task_handle == NULL)
    {
        return false;
    }
    vTaskDelete(can_tx_ctrl->task_handle);
    can_tx_ctrl->task_handle = NULL;

    /* Delete the handles. */
    for (uint8_t i = 0; i < CAN_TX_TOT_MSGS; i++)
    {
    	can_transmit_delete_handle(&can_tx_ctrl->handles[i]);
    }
    return true;
}

TaskHandle_t* can_transmit_get_task_handle()
{

}

can_transmit_handle_t* can_transmit_create_msg(FDCAN_GlobalTypeDef* canbus)
{
    if (prv_create_msg_mutex == NULL) { return NULL; }
    if (xSemaphoreTake(prv_create_msg_mutex, pdMS_TO_TICKS(500)) == pdTRUE)
    {
    	can_transmit_handle_t* handles;
    	uint8_t num_reg_handles;
        prv_can_tx_ctrl_t* this_instance = NULL;
        /* Get the handles array and number of handles based on the CAN instance. */
    	if (canbus == FDCAN1)
    	{
    	    handles = prv_can1.handles;
    	    num_reg_handles = CAN1_TX_NUM_REG_MSGS;
            this_instance = &prv_can1;
    	}
        else if (canbus == FDCAN2)
    	{
    	    handles = prv_can2.handles;
    	    num_reg_handles = CAN2_TX_NUM_REG_MSGS;
            this_instance = &prv_can2;
    	}
        else 
        { 
            xSemaphoreGive(prv_create_msg_mutex);
            return NULL; 
        }

        /* Check if there is a handle in the array that is NULL, that means it's not being used
            and we can take it.
        */
    	for (uint32_t i = 0; i < num_reg_handles; i++)
    	{
    		if (handles[i].buf == NULL)
    		{
    			handles[i].buf = can_get_tx_buffer(canbus, i);
                handles[i].period_ms = 0;
                handles[i].last_time_sent = 0;
                handles[i].instance = this_instance;
    			xSemaphoreGive(prv_create_msg_mutex);
    			return &handles[i];
    		}
    	}
        xSemaphoreGive(prv_create_msg_mutex);
    }

    return NULL;
}

can_transmit_handle_t* can_transmit_create_high_priority_msg(FDCAN_GlobalTypeDef* canbus)
{
    if (prv_create_msg_mutex == NULL) { return NULL; }
    if (xSemaphoreTake(prv_create_msg_mutex, pdMS_TO_TICKS(500)) == pdTRUE)
    {
    	uint8_t num_high_pri_handles;
        prv_can_tx_ctrl_t* this_instance;

        /* Get the handles array and number of handles based on the CAN instance. */
    	if (canbus == FDCAN1)
    	{
    		num_high_pri_handles = prv_can1.num_high_pri_msgs;
            this_instance = &prv_can1;
    	}
        else if (canbus == FDCAN2)
    	{
        	num_high_pri_handles = prv_can2.num_high_pri_msgs;
            this_instance = &prv_can2;
    	}
        else 
        { 
            xSemaphoreGive(prv_create_msg_mutex);
            return NULL; 
        }

        /* Check if there is a handle in the array that is NULL, that means it's not being used
            and we can take it.
        */
    	for (uint32_t i = 0; i < num_high_pri_handles; i++)
    	{
    		can_transmit_handle_t* this_hndl = prv_get_high_pri_handle(this_instance, i);
    		if (this_hndl->buf == NULL)
    		{
    			this_hndl->buf = can_get_tx_buffer(canbus, CAN_TX_TOT_MSGS - num_high_pri_handles + i);
    			this_hndl->instance = this_instance;
                xSemaphoreGive(prv_create_msg_mutex);
    			return this_hndl;
    		}
    	}
        xSemaphoreGive(prv_create_msg_mutex);
    }
    return NULL;
}

bool can_transmit_set_period(can_transmit_handle_t* hndl, uint32_t period_ms)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
        return false;
    }
    hndl->period_ms = period_ms;
    return true;
}

bool can_transmit_set_delete_on_send(can_transmit_handle_t* hndl)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
        return false;
    }
    hndl->delete_on_send = true;
    return true;
}

bool can_transmit_set_msg_data(can_transmit_handle_t* hndl, can_tx_buffer_entry_t* buf)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
        return false;
    }

    /* Copy it to message RAM. */
    *hndl->buf = *buf;

    return true;
}

bool can_transmit_set_active(can_transmit_handle_t* hndl)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
        return false;
    }
    hndl->active = true;
    xTaskNotifyGive(hndl->instance->task_handle);
    return true;
}

bool can_transmit_set_inactive(can_transmit_handle_t* hndl)
{
    if ((hndl == NULL) || (hndl->buf == NULL))
    {
        return false;
    }
    hndl->active = false;
    return true;
}

void can_transmit_delete_handle(can_transmit_handle_t* hndl)
{
    prv_delete_handle(hndl);
}

void can_transmit_enable_tx_occurred_interrupts(FDCAN_GlobalTypeDef* can)
{
	can_enable_tx_bto_interrupt(can);
	if (can == FDCAN1)
	{
		can_set_tx_bto_cb(can, prv_can1_tx_bto_int_handler);
	}
	if (can == FDCAN2)
	{
		can_set_tx_bto_cb(can, prv_can2_tx_bto_int_handler);
	}
}

void can_transmit_set_tx_occurred_cb(can_transmit_handle_t* hndl, void (*func)(uint32_t))
{
	hndl->tx_bto_cb = func;
}

