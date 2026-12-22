// Shim de FatFs: solo el numero de serie de la tarjeta que hay puesta (SD_MMC.h)
#pragma once
#include <stdint.h>
#define FF_USE_LABEL 1
typedef uint32_t DWORD;
enum FRESULT { FR_OK, FR_DISK_ERR };
FRESULT f_getlabel(const char *path, char *label, DWORD *vsn);
