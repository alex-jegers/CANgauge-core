/**
 * @file can_transmitter.h
 * @brief This is a scheduler for transmitting messages on FDCAN 1 and/or 2. It abstracts away the management of individual
 * CAN message buffers and allows the application to send periodically timed messages or single one-shot CAN messages.
 * 
 * CAN messages can be assigned to a regular or high priority message slot. 
 * High-priority handles are checked first each cycle and are always one
 * shot. Regular handles are scanned round-robin starting from the last stop position.
 * One-shot messages are sent and then deactivated while regular periodic messages are sent when
 * their period has elapsed. The time between transmissions will never exceed
 * min_time_between_msg_ms that is passed to can_transmit_run. The max amount of total handles
 * is 32 for each CAN instance, this is the max number of buffers available in the FDCAN peripheral. 
 * The number of high priority handles is determined by the CAN1_TX_NUM_HIGH_PRI_MSGS and CAN2_TX_NUM_HIGH_PRI_MSGS 
 * macros in this file. The number of regular handles is simply 32 - number_high_priority_handles.
 * @attention Handles are statically allocated and should not be used after being deleted with can_transmit_delete_handle. 
 * The handle is not actually 'freed' and will not be NULL, but it will be marked as such internally so it can be reused
 * by the next call to can_transmit_create_msg or can_transmit_create_high_priority_msg.
 */


#ifndef _APP_CAN_TRANSMIT_H_
#define _APP_CAN_TRANSMIT_H_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "FreeRTOS.h"
#include "task.h"
#include "drivers/drivers.h"

/**********     DEFINES      **********/
/**
 * @brief Configure the number of messages here. These two macros set the number of high priority message buffers.
 * There is a max of 32 buffers so the number of normal buffers are simply 32 - number_high_priority_buffers.
 */
#define CAN1_TX_NUM_HIGH_PRI_MSGS	3
#define CAN2_TX_NUM_HIGH_PRI_MSGS	3

#define CAN_TRANSMIT_PERIOD_ONE_SHOT        0xFFFFFFFF
/**********     TYPEDEFS        **********/
typedef struct prv_can_tx_ctrl_struct prv_can_tx_ctrl_t;
typedef struct 
{
    bool active;
    uint32_t period_ms;     //use CAN_TRANSMIT_PERIOD_ONE_SHOT for a single, non-repeating msg.
    uint32_t last_time_sent;
    can_tx_buffer_entry_t* buf;
    prv_can_tx_ctrl_t* instance;		    //Assigned at creation internally. Need this so we know which task to notify when a msg is activated.
    void (*tx_brp_cb)(uint32_t time_ms);    //Callback function to call when the message is requested to be sent.
    void (*tx_bto_cb)(uint32_t time_ms);	//Callback function to call after a message is transmitted. Can be NULL if not needed.
    bool pending; 							//There's no way to clear the transmission occurred bit so we need a way to know which ones switched from pending to occurred.
    bool delete_on_send;					//If this is set to true, the API will mark the message as deleted when it's sent.
}can_transmit_handle_t;



/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief Starts the CAN transmitter task. Does not initialize the low level CAN
 * driver, that must be done before.
 * @param can The CAN instance to run the task for, either FDCAN1 or FDCAN2.
 * @param min_time_between_msg_ms The minimum time between messages in milliseconds. 
 * Messages will never be sent with less time in between them than this, this is to prevent flooding the bus.
 * @return True if the task was created successfully, false if it failed or is already running.
 */
bool can_transmit_run(FDCAN_GlobalTypeDef* can, uint32_t min_time_between_msg_ms);

/**
 * @brief Deletes the CAN transmit task associated with the given FDCAN_GlobalTypeDef instance
 * and nullifies the task handle.
 * @param can The CAN instance to delete the task for, either FDCAN1 or FDCAN2.
 * @return true If the task was deleted successfully.
 * @return false If the task was not running.
 */
bool can_transmit_delete_task(FDCAN_GlobalTypeDef* can);

/**
 * @brief Calling this is the first step to adding a message to the CAN transmit
 * scheduler. It will return a handle that can be used to set the message data, period, and active state.
 * 
 * @return can_transmit_handle_t* Will return NULL if there is no room left in the scheduler or if the 
 * FDCAN_GlobalTypeDef instance is invalid.
 */
can_transmit_handle_t* can_transmit_create_msg(FDCAN_GlobalTypeDef* canbus);

/**
 * @brief creates an inactive handle with a default period of ONE_SHOT.
 * Will get transmitted first on the next cycle after being activated.
 * @return can_transmit_handle_t* Will return NULL if there is no more high priority handles left in the 
 * scheduler or if the FDCAN_GlobalTypeDef instance is invalid.
 */
can_transmit_handle_t* can_transmit_create_high_priority_msg(FDCAN_GlobalTypeDef* canbus);

/**
 * @brief Sets the period in milliseconds at which to send a CAN message. CAN_TRANSMIT_PERIOD_ONE_SHOT can be used
 * to send a message once. After a message with a period of CAN_TRANSMIT_PERIOD_ONE_SHOT is sent it will be marked
 * as inactive but not deleted. It can be sent as a one shot message again by passing it to can_transmit_set_active.
 */
bool can_transmit_set_period(can_transmit_handle_t* hndl, uint32_t period_ms);

/**
 * @brief Will delete a handle after requesting it to be sent. Has no effect if used on a handle that doesn't have
 * a period of one shot.
 */
bool can_transmit_set_delete_on_send(can_transmit_handle_t* hndl);

/**
 * @brief buf gets copied into CAN TX message RAM and does not need a permanent lifespan. buf can be
 * 	accessed and edited through hndl after a message is created.
 */
bool can_transmit_set_msg_data(can_transmit_handle_t* hndl, can_tx_buffer_entry_t* buf);

/**
 * @brief Sets a handle as active so the scheduler will transmit when its period expires. Handles with a period
 * of CAN_TRANSMIT_PERIOD_ONE_SHOT or high priority handles will be marked inactive after their transmission.
 */
bool can_transmit_set_active(can_transmit_handle_t* hndl);

/**
 * @brief Sets a handle as inactive so the scheduler will never attempt to send it until it has been marked as inactive again.
 */
bool can_transmit_set_inactive(can_transmit_handle_t* hndl);

/**
 * @brief The handles are allocated statically internally so deleting them only marks them as free internally. To check if a handle
 * is allocated or not pass it to can_transmit_set_inactive or any other of the setters and if it returns false the handle
 * is marked as free and you will need to create another with can_transmit_create_msg or create_high_priority_msg.
 */
void can_transmit_delete_handle(can_transmit_handle_t* hndl);

/**
 * @brief Enables the low level CAN TX BTO interrupt and assigns the interrupt callback function internally. This has to be called
 * before using can_transmit_set_tx_occurred_cb.
 */
void can_transmit_enable_tx_occurred_interrupts(FDCAN_GlobalTypeDef* can);

/**
 * @brief Set a function to be called when the CAN message is successfully sent on the bus.
 * @param func The function to callback. It will pass a timestamp in ms from the start of the scheduler.
 */
void can_transmit_set_tx_occurred_cb(can_transmit_handle_t* hndl, void (*func)(uint32_t));

TaskHandle_t* can_transmit_get_task_handle();


#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_APP_CAN_TRANSMIT_H_
