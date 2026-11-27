/**
 * @file example_basic_can2.h
 * @brief Demonstrating how to use the can_transmitter.h functions and low level CAN functions to send
 * and receive data on CAN.
 * @date 2026-11-19
 * 
 */
#ifndef _EXAMPLE_BASIC_CAN2_
#define _EXAMPLE_BASIC_CAN2_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "FreeRTOS.h"
#include "task.h"

/**********     TYPEDEFS         **********/

/**********     DEFINES      **********/

/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief
 */
void example_basic_can2_init(TaskHandle_t task_to_notify);
void example_basic_can2_run();

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_EXAMPLE_BASIC_CAN2_
