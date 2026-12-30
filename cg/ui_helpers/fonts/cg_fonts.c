/**********     INCLUDES        **********/
#include "cg_fonts.h"
#ifndef WINDOWS
#include "cangauge.h"
#endif // !WINDOWS



#include <string.h>
#include <stdlib.h>

/**********     TYPEDEFS         **********/

/**********		DEFINES		**********/
#define PRV_TTF_DIR_PATH    "0:/fonts/"

/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/

/**********		STATIC FUNCTION DECLRATIONS		**********/

/**********		STATIC FUNCTION DEFINITIONS		**********/

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
#ifndef WINDOWS
int16_t cg_fonts_get_number_of_fonts()
{
    DIR font_dir;
    FILINFO fil_info;
    FRESULT res = f_opendir(&font_dir, PRV_TTF_DIR_PATH);
    if (res != FR_OK)
    {
        return 0;
    }
    int16_t num_ttf_files = 0;
    uint16_t counter = 0;       //Loop counter to make sure we dont get stuck.
    while (counter < 255)
    {
        counter++;
        res = f_readdir(&font_dir, &fil_info);
        if (res != FR_OK)
        {
            f_closedir(&font_dir);
            return -1;
        }
        if (fil_info.fname[0] == 0) { break; }                  //Checks for end of directory.
        uint8_t len = strlen(fil_info.fname);
        if (len <= 4) { continue; }                             //Invalid file name if len is less than or equal to 4.
        const char* file_extension = fil_info.fname + len - 4;  //Gets the last 4 chars of fname.
        if ((strcmp(file_extension, ".ttf") == 0) || (strcmp(file_extension, ".TTF") == 0))
        {
            //If it hits here it is a .ttf file.
            num_ttf_files++;
        }
    }
    f_closedir(&font_dir);
    return num_ttf_files;
}

int16_t cg_fonts_get_font_names(char* names[], uint8_t num_fonts)
{
    if (names == NULL)
    {
        return 0;
    }
    DIR font_dir;
    FILINFO fil_info;
    FRESULT res = f_opendir(&font_dir, PRV_TTF_DIR_PATH);
    if (res != FR_OK)
    {
        return -1;
    }

    int16_t num_ttf_files = 0;
    uint16_t counter = 0;       //Loop counter to make sure we dont get stuck.
    while (counter < 255)
    {
        counter++;
        if (num_ttf_files >= num_fonts) { break; }
        res = f_readdir(&font_dir, &fil_info);
        if (res != FR_OK)
        {
            f_closedir(&font_dir);
            return -1;
        }
        if (fil_info.fname[0] == 0) { break; }                  //Checks for end of directory.
        uint8_t len = strlen(fil_info.fname);
        if (len <= 4) { continue; }                             //Invalid file name if len is less than or equal to 4.
        const char* file_extension = fil_info.fname + len - 4;  //Gets the last 4 chars of fname.
        if ((strcmp(file_extension, ".ttf") == 0) || (strcmp(file_extension, ".TTF") == 0))
        {
            //If it hits here it is a .ttf file.
            uint8_t name_len = len - 4;                 //Length - '.ttf'.
            char* name = (char*)malloc(name_len + 1);   //name_len + 1 for the null terminator.
            if (name == NULL)                          //malloc NULL check.
            {
                f_closedir(&font_dir);
                return -1;
            }
            memcpy(name, fil_info.fname, name_len);
            name[name_len] = 0;                         //Null terminate the string.
            names[num_ttf_files] = name;                //Add it to the caller's array.
            num_ttf_files++;
        }
    }
    f_closedir(&font_dir); 
    return num_ttf_files;
}

lv_font_t* cg_fonts_get_font(const char* name, uint8_t font_size_pts)
{
    if (name == NULL) { return NULL; }
    const uint8_t ext_len = 4;          //Equiv to strlen(.ttf)
    uint16_t dir_len = strlen(PRV_TTF_DIR_PATH);
    uint16_t name_len = strlen(name);
    uint16_t full_name_length = name_len + ext_len + dir_len + 1;   //Plus 1 for NULL terminator.
    char* full_name = (char*)malloc(name_len + ext_len + dir_len + 1); 
    if (full_name == NULL) { return NULL; }
    snprintf(full_name, full_name_length, "%s%s.ttf", PRV_TTF_DIR_PATH, name);

    FIL ttf_file;
    FRESULT res = f_open(&ttf_file, full_name, FA_READ);
    free(full_name);
    if (res != FR_OK) { return NULL; }
    uint32_t ttf_size_bytes = f_size(&ttf_file);
    uint8_t* ttf_data = (uint8_t*)malloc(ttf_size_bytes);
    if (ttf_data == NULL)
    {
        f_close(&ttf_file);
        return NULL;
    }
    UINT br = 0;
    res = f_read(&ttf_file, ttf_data, ttf_size_bytes, &br);
    if (res != FR_OK || br != ttf_size_bytes)
    {
        f_close(&ttf_file);
        free(ttf_data);
        return NULL;
    }
    lv_font_t* font = lv_tiny_ttf_create_data(ttf_data, 
        ttf_size_bytes, font_size_pts);                 //Create the font.
    if (font == NULL) 
    { 
        f_close(&ttf_file);
        free(ttf_data);
        return NULL; 
    }
    font->user_data = ttf_data;
    f_close(&ttf_file);
    return font;
}
#endif //WINDOWS

void cg_fonts_delete_font(lv_font_t* font)
{
    if (font == NULL) { return; }
    uint8_t* ttf_data = font->user_data;
    lv_tiny_ttf_destroy(font);
    if (ttf_data != NULL)
    {
        free(ttf_data);     
    }
}

lv_font_t* cg_fonts_get_builtin_font(const char* font_name, uint8_t font_size_pxs)
{
	const struct
	{
		const char* name;
		const int8_t* data;
	} builtin_fonts[] =
	{
		{ "Museo Moderno", MuseoModerno_Regular },
		{ "Orbitron", Orbitron_Regular },
		{ "Museo Moderno - Black", MuseoModerno_Black },
		{ "Space Grotesk", SpaceGrotesk_Regular },
		{ "Digital Italic", Digital_Italic },
		{ "Press Start 2P", PressStart2P_Regular },
		{ "Roboto", Roboto_Regular },
		{ "Sansation", Sansation_Regular }
	};

	if (font_name == NULL) { return NULL; }
	for (size_t i = 0; i < sizeof(builtin_fonts) / sizeof(builtin_fonts[0]); i++)
	{
		if (strcmp(font_name, builtin_fonts[i].name) == 0)
{
			return lv_tiny_ttf_create_data(builtin_fonts[i].data,
				sizeof(builtin_fonts[i]), font_size_pxs);
		}
	}
	return NULL;
}
