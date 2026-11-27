/**********     INCLUDES        **********/
#include "error_handler.h"
#include "drivers/drivers.h"
/**********     TYPEDEFS         **********/

/**********		DEFINES		**********/

/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/

/**********		STATIC FUNCTION DECLRATIONS		**********/

/**********		STATIC FUNCTION DEFINITIONS		**********/

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
void error_show_msgbox(const char* msg)
{
	assert( lv_port_take_lvgl_mutex(500) );
	lv_obj_t* msg_box = ui_helpers_show_msgbox(msg, NULL, NULL);
	ui_helpers_add_msgbox_close_btn(msg_box, NULL);
	lv_port_give_lvgl_mutex();
}

void error_show_msgbox_from_lvgl_task(const char* msg)
{
	lv_obj_t* msg_box = ui_helpers_show_msgbox(msg, NULL, NULL);
	ui_helpers_add_msgbox_close_btn(msg_box, NULL);
}

uint32_t error_handler_write_debugger(char* buffer)
{

	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	ITM->LAR = 0xC5ACCE55UL;
	ITM->TCR |= ITM_TCR_ITMENA_Msk;
	ITM->TER |= 1UL;
	uint32_t number_of_bytes = strlen(buffer);
    for (int byte_index = 0; byte_index < number_of_bytes; byte_index++)
    {
        ITM_SendChar((uint32_t)buffer[byte_index]);
    }
    return number_of_bytes;
}
