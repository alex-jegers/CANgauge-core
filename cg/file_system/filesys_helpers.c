/**********     INCLUDES        **********/
#include "file_system/filesys_helpers.h"
#include "file_system/fatfs/ff.h"
#include "file_system/fatfs/diskio.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdlib.h>

/**********     TYPEDEFS         **********/

/**********		DEFINES		**********/

/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/
typedef struct file_save_task_info
{
	void* data;
	uint32_t size;
	const char* path;
	void (*cb)(FRESULT);
}file_save_task_info_t;
/**********		STATIC FUNCTION DECLRATIONS		**********/
void prv_file_save_task(void* args)
{
	file_save_task_info_t* info = (file_save_task_info_t*)args;
	if (info->data == NULL)
	{
		free(info);
		vTaskDelete(NULL);
	}

	/*
	 * Attempt to create and open the file, if it fails check the callback
	 * and delete the task.
	 */
	FIL file;
	FRESULT res = f_open(&file, info->path, FA_CREATE_ALWAYS | FA_WRITE);
	if (res != FR_OK)	//Fails to open.
	{
		if (info->cb != NULL)
		{
			info->cb(res);
		}
		free(info);
		vTaskDelete(NULL);
	}

	/* If creating and opening the file worked, write the data. */
	UINT bw = 0;
	res = f_write(&file, info->data, info->size, &bw);
	if (info->cb != NULL)
	{
		info->cb(res);
	}
	free(info);
	f_close(&file);
	vTaskDelete(NULL);
}
/**********		STATIC FUNCTION DEFINITIONS		**********/


/**********		GLOBAL FUNCTION DEFINITIONS		**********/
uint32_t filesys_get_total_free_space_bytes(const char* drive)
{
	DWORD free_clusters = 0;
	FATFS* fs_ptr;
	f_getfree((const TCHAR*)drive, &free_clusters, &fs_ptr);

	uint32_t free_sectors = free_clusters * fs_ptr->csize;
	uint32_t bytes_per_sector = 0;
	disk_ioctl(fs_ptr->pdrv, GET_SECTOR_SIZE, &bytes_per_sector);

	return free_sectors * bytes_per_sector;
}

uint32_t filesys_get_contiguous_free_space_bytes(const char* drive)
{
	/* Get the sector size and total available space. */
	/* This is basically copy and pasted from filesys_get_total_free_space_bytes
	 * but were calling it again so we can store the sector size in this function
	 * cause we need it later.
	 */
	DWORD free_clusters = 0;
	FATFS* fs_ptr;
	f_getfree((const TCHAR*)drive, &free_clusters, &fs_ptr);
	uint32_t free_sectors = free_clusters * fs_ptr->csize;
	uint32_t bytes_per_sector = 0;
	disk_ioctl(fs_ptr->pdrv, GET_SECTOR_SIZE, &bytes_per_sector);
	uint32_t space = free_sectors * bytes_per_sector;

	FIL file;
	FRESULT res;
	f_chdrive(drive);		//Change the current drive.

	/* Open a temp file and attempt to expand less and less it until we can. */
	res = f_open(&file, "temp.txt", FA_CREATE_NEW | FA_WRITE);
	if (res != FR_OK)
	{
		return 0;
	}
	for (;space > bytes_per_sector; space -= 512)
	{
		res = f_expand(&file, space, 0);
		if (res == FR_OK)
		{
			break;
		}
	}

	/* Close and delete the temp file. */
	f_close(&file);
	f_unlink("temp.txt");
	f_chdrive("0:/");		//Change the drive back to zero.

	return space - bytes_per_sector;		//Always leave 1 sector open.
}

bool filesys_save_to_file(void* data, uint32_t size, const char* path, void (*cb)(FRESULT))
{
	if (data == NULL) { return false; }
	if (size == 0) { return false; }

	file_save_task_info_t* info = (file_save_task_info_t*)malloc(sizeof(file_save_task_info_t));
	if (info == NULL) { return false; }
	info->data = data;
	info->path = path;
	info->size = size;
	info->cb = cb;

	BaseType_t res = xTaskCreate(prv_file_save_task, "FILE_SAVE", 2000 / 4, info, 1, NULL);
	if (res == pdFAIL)
	{
		free(info);
		return false;
	}
	return true;
}

FRESULT filesys_read_from_file(void* data, uint32_t size, const char* path)
{
	FIL file;
	UINT bw;
	FRESULT res = f_open(&file, path, FA_READ);
	if (res != FR_OK)
	{
		return res;
	}
	res = f_read(&file, data, size, &bw);
	f_close(&file);
	return res;
}
