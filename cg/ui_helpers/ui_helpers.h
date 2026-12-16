
#ifndef _UI_HELPERS_H_
#define _UI_HELPERS_H_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "lvgl.h"
/**********     DEFINES      **********/
#define UI_COLOR_LIGHT_MODE 0

#if UI_COLOR_LIGHT_MODE
#define lv_color_hex(UI_COLOR_RED)		lv_color_hex(0x000000)
#define lv_color_hex(UI_COLOR_LIGHT_RED)	lv_color_hex(0xdbc1c1)
#define lv_color_hex(UI_COLOR_DARK_RED)	lv_color_hex(0x4a0404)
#define lv_color_hex(UI_COLOR_WHITE)		lv_color_hex(0x000000)
#define lv_color_hex(UI_COLOR_BLACK)		lv_color_hex(0xfafafa)
#define lv_color_hex(UI_COLOR_BLUE)		lv_color_hex(0x0c65b3)
#define lv_color_hex(UI_COLOR_TRUE_BLACK)	lv_color_hex(0x000000)
#define lv_color_hex(UI_COLOR_GRAY)		lv_color_hex(0x3b3b3b)
#define lv_color_hex(UI_COLOR_DARK_GRAY)	lv_color_hex(0x262626)
#else


#define UI_COLOR_RED		0xdb1616
#define UI_COLOR_GREEN		0x21e90c
#define UI_COLOR_LIGHT_RED	0xdbc1c1
#define UI_COLOR_DARK_RED	0x4a0404
#define UI_COLOR_WHITE		0xfafafa
#define UI_COLOR_BLACK		0x000000
#define UI_COLOR_BLUE		0x0c65b3
#define UI_COLOR_TRUE_BLACK	0x000000
#define UI_COLOR_GRAY		0x3b3b3b
#define UI_COLOR_DARK_GRAY	0x262626
#define UI_COLOR_YELLOW		0xffd700

#endif

#define UI_BTN_FONT			&lv_font_montserrat_20

/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
void ui_helpers_init_styles();
bool ui_helpers_is_demo_mode();
void ui_helpers_set_demo_mode(bool demo_mode);
lv_obj_t* ui_helpers_create_btn_with_text(lv_obj_t* parent, const char* text, const lv_font_t* font);
lv_obj_t* ui_helpers_create_checkbox_with_text(lv_obj_t* parent, const char* text, const lv_font_t* font);
lv_obj_t* ui_helpers_create_gauge_old(lv_obj_t* parent, int32_t min_val, int32_t max_val, uint32_t angle_range, uint32_t angle_rotation, lv_obj_t** needle);
lv_obj_t* ui_helpers_create_gauge(lv_obj_t* parent, uint32_t total_tick_count, uint32_t major_tick_increment, uint32_t angle_range, uint32_t angle_rotation, lv_obj_t** needle);
void ui_helpers_create_gauge_animation(lv_anim_t* anim, lv_obj_t* obj, lv_anim_exec_xcb_t func, uint32_t duration, uint32_t min, uint32_t max);
lv_obj_t* ui_helpers_add_text_to_act_scr(char* text, lv_align_t alignment, uint32_t x, uint32_t y);
lv_obj_t* ui_helpers_show_msgbox(const char* text, const char* btn_text, lv_event_cb_t func);
void ui_helpers_add_msgbox_close_btn(lv_obj_t* msgbox, void (*func)());
lv_obj_t* ui_helpers_show_loading_wheel(lv_obj_t* parent, const char* msg);
lv_obj_t* ui_helpers_load_number_pad();			//Returns the keyboard object.
void ui_helpers_delete_number_pad();

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_UI_HELPERS_H_
