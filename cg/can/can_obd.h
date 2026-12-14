/**
 * @file can_obd.h
 * @brief This is a higher level API for communicating with a vehicle over the ISO 15765 and 15031 network.
 * It supports ISO 15031 Service 01 and 09 (current data and infotype data). Service 01 is what is commonly used
 * to get data from certain "PIDs" (parameter IDs) such as RPM, coolant temp, air/fuel ratio, etc.
 * 
 * To use this API, first call can_obd_run(). This will initialize the low level CAN driver and set up a filter to 
 * accept ISO 15031 messages into FDCAN1 FIFO1. It will enable can_tranmistter.h for FDCAN1 as well. After this
 * it will determine which CAN ID to use for the vehicle it is connected to and query the vehicle for
 * what PIDs are availabe the the VIN. If initialized successfully, can_obd_is_init() will return true.
 * If it did not find a vehicle can_obd_is_init() will return false. Once initialized, data can be requested
 * from the vehicle using can_obd_set_current_data_query. When recieved, the raw data is stored in a large 2D 
 * array structed in a way that matches the format described in SAE J1979-DA (i.e. PID 0x70, data byte B and C
 * are stored in prv_current_data[0x70][1] and [0x70][2] respectively). The mapping of the raw data is defined
 * by the can_obd_current_data_t or can_obd_infotype_data_t structs. To build on the example above, PID 0x70 
 * data bytes B an C make up "Target Boost Pressure A". To retrieve Target Boost Pressure A from the vehicle,
 * the application would call can_obd_set_current_data_query(0x70, 0x00, 0x00, 0x00) (to get the PID you can
 * use can_obd_get_current_data_by_name("Target Boost Pressure A")->pid_code). After settung the query, the
 * application would call 
 * can_obd_get_processed_current_data(can_obd_get_current_data_by_name("Target Boost Pressure A")). The names 
 * and PIDs of all the current data are defined in can_obd_def.c and the CANgauge user manual.
 * 
 * @attention The internal task (prv_task_can_obd) and API use FDCAN1 so it is important that you don't use FDCAN1
 * for anything else while can_obd is running.
 */
#ifndef _CAN_UDS_H_
#define _CAN_UDS_H_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "can_obd_def.h"
#include "stdbool.h"
#include "stdint.h"
/**********     DEFINES      **********/

/**********     GLOBAL VARIABLE DECLRATIONS     **********/


/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief: can_obd_run starts a FreeRTOS task internally, the task function named prv_task_can_obd.
 * This task first intializes the low level CAN driver for FDCAN1, sets the baud rate to 500kbps,
 * initializes the CAN transmitter task. It sets up the RX filter to accept SAEJ1979 messages into
 * FIFO1. Next it attempts to communicate with the car over the ISO 15765 network and determine
 * which CAN ID the car uses. If it doesn't respond to either ID it will set the ID to 0 and set the
 * task to be deleted. Before deleting itself it sets the event bit for initialization complete.
 * If it does find a valid ISO 15675 CAN ID it will wait for a CAN frame to be received into FIFO1.
 * When a CAN frame is received into FIFO1 it will process it and store the raw data. The raw data
 * can be retrieved with can_obd_get_raw_ current_data/infotype_data and processed with
 * can_obd_get_processed_current_data.
 * @returns True if the FreeRTOS task was successfully created or already running. False if the FreeRTOS
 * task could not be created (i.e. out of memory).
 */
bool can_obd_run();
bool can_obd_stop(uint32_t block_time_ms);
uint32_t can_obd_get_raw_current_data(uint8_t pid, uint8_t first_byte, uint8_t num_params);
uint32_t can_obd_get_raw_infotype_data(uint8_t pid, uint8_t first_byte, uint8_t num_params);
bool app_can_sniffer_running();			//Delete??
bool can_obd_is_init(uint32_t block_time_ms);

/**
 * @brief Will return zero if there is no UDS on CAN found (i.e. no response
 * was returned in request for PID 0x00). Otherwise returns the ID that is
 * used to query the OBD.
 * @returns See brief.
 */
uint32_t can_obd_get_query_can_id();

/**
 * @brief //Will return zero if there is no UDS on CAN found (i.e. no response
 * was returned in request for PID 0x00). Otherwise returns the ID that was
 * received from the ECU.
 * @returns See brief.
 */
uint32_t can_obd_get_response_can_id();
void can_obd_stop_query();					//Stops all the queries for current data being sent on the bus.

/**
 * @brief Change the units of all pressure related PIDs. Default on startup is kPa and the
 * function only knows how to convert from kPa to PSI or bar. You cannot change from kPa
 * to bar then from bar to PSI. To perform that change you would change from kPa to bar,
 * restart the dev and then change from kPa to PSI.
 * @param units Either "PSI" or "bar". Anything else will be ignored.
 */
void can_obd_change_pressure_units(const char* units);

/**
 * @brief Change units from C to F for temperature related PIDs. Cannot change back to C
 * from F, have to restart.
 * @param units "F" to change to Fahrenheit.
 */
void can_obd_change_temperature_units(const char* units);

/**
 * @brief Used to change the units of speed related PIDs to mph from kph.
 * Cannot change back to kph, have to restart, kph is default on startup.
 * @param units "mph" to change to miles per hour, everything else ignored.
 */
void can_obd_change_speed_units(const char* units);

/**
 * @brief Used to change the units of torque related PIDs to ft-lbs from Nm.
 * Cannot change back to Nm, have to restart, Nm is default on startup.
 * @param units "ft-lbs" to change to foot lbs, everything else ignored.
 */
void can_obd_change_torque_units(const char* units);


#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_CAN_UDS_H_
