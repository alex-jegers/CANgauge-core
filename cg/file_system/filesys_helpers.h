/**
 * @file filesys_helpers.h
 * @author Alex Jegers
 * @brief Contains utility functions that help or enhance the use of the rest of the FatFS API.
 *          Depends on the FatFS API as well as standard library files string.h, stdlib.h, and
 *          stdint.h.
 */
#ifndef _FILESYS_HELPERS_H_
#define _FILESYS_HELPERS_H_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include <stdint.h>
#include "fatfs/ff.h"
#include <stdbool.h>
/**********     TYPEDEFS         **********/

/**********     DEFINES      **********/

/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief Gets the total amount of space available in a file system.
 *          This is not necessarily the amount of usable space as it
 *          may not be continuous. Use filesys_get_contiguous_free_space_bytes
 *          for the largest amount of continuous space.
 * @param drive The volume of which to check for the available space of (i.e. "0:/" or "1:/" or "0:").
 * @returns The total available space in bytes on the drive. Will return 0 on
 *          file system error as well.
 */
uint32_t filesys_get_total_free_space_bytes(const char* drive);
uint32_t filesys_get_contiguous_free_space_bytes(const char* drive);

/**
 * @brief Creates a low priority task to save 'data' of size 'size' to 'path'.
 * @param data The data to save to the file. It needs to be static or have a
 * 		lifespan lasting until cb is called.
 * @param size The size of data in bytes.
 * @param cb An optional function callback to call when the task is complete. Will
 * pass the result of the FatFS operation.
 * @returns true If the task was created successfully.
 * @returns false If the task was not created successfully.
 */
bool filesys_save_to_file(void* data, uint32_t size, const char* path, void (*cb)(FRESULT));

/**
 * @brief Will read 'size' number of bytes into 'data' from the file at the path specified.
 * @return The result of the file read operation.
 */
FRESULT filesys_read_from_file(void* data, uint32_t size, const char* path);



#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_TEMPLATE_H_
