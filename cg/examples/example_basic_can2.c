/**********     INCLUDES        **********/
#include "example_basic_can.h"
#include "cangauge.h"

/**********     TYPEDEFS         **********/

/**********		DEFINES		**********/

/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/
static TaskHandle_t prv_task_to_notify;
static can_transmit_handle_t* prv_can_echo_tx_handle;		//A CAN TX handle to echo received messages with.

/**********		STATIC FUNCTION DECLRATIONS		**********/
static void prv_can2_rx_handler()
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	vTaskNotifyGiveFromISR(prv_task_to_notify, &xHigherPriorityTaskWoken);
	portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

static void prv_can1_tx_handler(uint32_t time_ms)
{
	__NOP();
}
/**********		STATIC FUNCTION DEFINITIONS		**********/

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
void example_basic_can2_init(TaskHandle_t task_to_notify)
{
	prv_task_to_notify = task_to_notify;

	/* Initialize both CAN ports and the transmitter tasks. */
	can_init();
	can_set_baud_rate(FDCAN1, CAN_BAUD_500K);
	can_set_baud_rate(FDCAN2, CAN_BAUD_500K);
	can_run(FDCAN1);
	can_run(FDCAN2);
	can_transmit_run(FDCAN1, 5);
	can_transmit_run(FDCAN2, 5);
	can_enable_rx_rf0n_interrupt(FDCAN2);				//Enable the new message in FIFO 0 interrupt for FDCAN2.
	can_assign_rx_rf0n_cb(FDCAN2, prv_can2_rx_handler);	//And set the interrupt callback for it.

	/* Create a message to transmit on CAN1. */
	can_tx_buffer_entry_t tx;
	memset(&tx, 0, sizeof(can_tx_buffer_entry_t));
	uint8_t tx_data[8] = {0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0 };
	can_set_can_id(&tx, 0x1, CAN_ID_STD);
	can_set_data(&tx, tx_data, 8);

	/* Create a second message to transmit on CAN1. */
	can_tx_buffer_entry_t tx2;
	memset(&tx2, 0, sizeof(can_tx_buffer_entry_t));
	uint8_t tx2_data[5] = {0xaa, 0x55, 0x10, 0x00, 0xf2 };
	can_set_can_id(&tx2, 0x1, CAN_ID_STD);
	can_set_data(&tx2, tx2_data, 5);

	/* Create a transmit handle for the first CAN1 message. */
	can_transmit_handle_t* tx_hndl = can_transmit_create_msg(FDCAN1);
	assert( tx_hndl != NULL );
	can_transmit_set_msg_data(tx_hndl, &tx);		//Set the buffer entry to be transmitted.
	can_transmit_set_period(tx_hndl, 250);			//Attempt to send it every 250ms.
	can_transmit_set_active(tx_hndl);				//Activate it.

	/* Create a transmit handle. */
	can_transmit_handle_t* tx2_hndl = can_transmit_create_msg(FDCAN1);
	assert( tx2_hndl != NULL );
	can_transmit_set_msg_data(tx2_hndl, &tx2);			//Set the buffer entry to be transmitted.
	can_transmit_set_period(tx2_hndl, 1000);			//Attempt to send it every 1000ms.
	can_transmit_set_active(tx2_hndl);					//Activate it.

	/* Create the tx complete interrupt. */
	can_transmit_enable_tx_occurred_interrupts(FDCAN1);
	can_transmit_set_tx_occurred_cb(tx_hndl, prv_can1_tx_handler);

	/* Create a transmit handle to echo messages on CAN2. */
	prv_can_echo_tx_handle = can_transmit_create_high_priority_msg(FDCAN2);

	/* Raise this tasks priority above the CAN transmitter tasks (3). */
	vTaskPrioritySet(NULL, 4);
}

void example_basic_can2_run()
{
	if (ulTaskNotifyTake(pdFALSE, portMAX_DELAY))
	{
		/* Read a message from FIFO0. */
		can_rx_buffer_entry_t rx;
		memset(&rx, 0, sizeof(can_rx_buffer_entry_t));
		can_read_from_fifo0(FDCAN2, &rx);
		uint8_t rx_data[8];
		uint32_t dlc = can_get_data(&rx, rx_data);

		/* If the received message has an ID of 3 this deletes the CAN2 transmitter task and
		 * marks all the can_transmitter_handles as free/deleted.
		 */
		if (can_get_can_id(&rx) == 0x03)
		{
			can_transmit_delete_task(FDCAN2);
		}
		/*
		 * If the received message has an ID of 4, this restarts the CAN2 transmitter task and
		 * recreates the CAN2 handle for echoing messages.
		 */
		if (can_get_can_id(&rx) == 0x04)
		{
			/* If can_transmit is already running for FDCAN2 calling can_transmit_run will have
			 * no effect. But we dont want to overwrite prv_can_echo_tx_handle so we check if that is
			 * deleted internally by passing it to set_inactive. If that returns false the transmit handle
			 * was marked as deleted so we create a new one.
			 */
			can_transmit_run(FDCAN2, 5);
			if (can_transmit_set_inactive(prv_can_echo_tx_handle) == false)
			{
				prv_can_echo_tx_handle = can_transmit_create_high_priority_msg(FDCAN2);
			}
		}

		/* Again, if set_inactive fails, the tx handle doesnt exit which means the transmitter task is not
		 * running in this case and we can skip the echo.
		 */
		if (can_transmit_set_inactive(prv_can_echo_tx_handle) != false)
		{
					/* Echo it on CAN2. */
			can_tx_buffer_entry_t tx;
			memset(&tx, 0, sizeof(can_tx_buffer_entry_t));
			can_set_can_id(&tx, 2, CAN_ID_STD);
			can_set_data(&tx, rx_data, dlc);

			can_transmit_set_msg_data(prv_can_echo_tx_handle, &tx);		//Set the data to be transmitted.
			can_transmit_set_active(prv_can_echo_tx_handle);				//Activate it.
		}
	}
}
