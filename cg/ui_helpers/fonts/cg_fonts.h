/**
 * @file cg_fonts.h
 * @brief This file can be included to forward declare the additional fonts.
 * 
 */
#ifndef _CG_FONTS_H_
#define _CG_FONTS_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "lvgl.h"

/*********		TYPEDEFS		**********/

/**********     DEFINES      ***********/
/*** GENERATED SECTION START ***/

#define CG_FONT_MUSEO_MODERNO_BLACK_16 1
#define CG_FONT_MUSEO_MODERNO_BLACK_22 1
#define CG_FONT_MUSEO_MODERNO_BLACK_24 1
#define CG_FONT_MUSEO_MODERNO_BLACK_30 1
#define CG_FONT_MUSEO_MODERNO_BLACK_36 1
#define CG_FONT_MUSEO_MODERNO_BLACK_42 1
#define CG_FONT_MUSEO_MODERNO_BLACK_48 1
#define CG_FONT_MUSEO_MODERNO_BLACK_64 1
#define CG_FONT_MUSEO_MODERNO_BLACK_72 1

#if CG_FONT_MUSEO_MODERNO_BLACK_16
LV_FONT_DECLARE(museo_moderno_black_16)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_22
LV_FONT_DECLARE(museo_moderno_black_22)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_24
LV_FONT_DECLARE(museo_moderno_black_24)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_30
LV_FONT_DECLARE(museo_moderno_black_30)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_36
LV_FONT_DECLARE(museo_moderno_black_36)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_42
LV_FONT_DECLARE(museo_moderno_black_42)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_48
LV_FONT_DECLARE(museo_moderno_black_48)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_64
LV_FONT_DECLARE(museo_moderno_black_64)
#endif
#if CG_FONT_MUSEO_MODERNO_BLACK_72
LV_FONT_DECLARE(museo_moderno_black_72)
#endif
/*** GENERATED SECTION STOP ***/

/**********     GLOBAL VARIABLE DECLARATIONS        **********/
extern const int8_t MuseoModerno_Regular[];
extern const size_t MuseoModerno_Regular_size;
extern const int8_t MuseoModerno_Black[];
extern const size_t MuseoModerno_Black_size;
extern const int8_t Orbitron_Regular[];
extern const size_t Orbitron_Regular_size;
extern const int8_t SpaceGrotesk_Regular[];
extern const size_t SpaceGrotesk_Regular_size;
extern const int8_t Digital_Italic[];
extern const size_t Digital_Italic_size;
extern const int8_t PressStart2P_Regular[];
extern const size_t PressStart2P_Regular_size;

/**********     GLOBAL FUNCTION DECLARATIONS        **********/
/**
 * @brief This returns how many fonts are availabe in the directory
 * specified in the cg_fonts.c defines.
 * @return The number of TTF files available or -1 for a file sys error.
*/
int16_t cg_fonts_get_number_of_fonts();

/**
 * @brief Use this to get a list of all the font names available.
 * @param names An already allocated array of const char* for a qty of num fonts.
 * @param num_fonts The size of the array names in const char*. Use 
 * cg_fonts_get_number_of_fonts to determine how large names needs to be.
 * @return The number of const char*'s written to names. Or -1 for a file sys error.
 * 
 */
int16_t cg_fonts_get_font_names(char* names[], uint8_t num_fonts);

/**
 * @brief This will convert a font from ttf to lv_font and allocate memory
 * for the bitmap.
 * @param name The name of the font to convert, get a list of the names of the
 * fonts by using cg_fonts_get_font_names.
 * @param font_size_pts The size of the font to create in pts.
 * @return A pointer to an lv_font_t that can be used the same as lv_font_montserrat_24
 * for example. Returns NULL if there was an error or if one of the parameters was
 * invalid.
 */
lv_font_t* cg_fonts_get_font(const char* name, uint8_t font_size_pts);

/**
 * @brief Creates a font from a built-in .ttf file stored as a C array.
 * @param font_name The built-in font name, such as "Museo Moderno" or "Orbitron".
 * @param font_size_pxs The size of the font to create in pixels.
 * @return The created font, or NULL if the name is not supported or creation fails.
 */
lv_font_t* cg_fonts_get_builtin_font(const char* font_name, uint8_t font_size_pxs);

void cg_fonts_delete_font(lv_font_t* font);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_CG_FONTS_H_
