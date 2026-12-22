/* Kompatibilitaets-Shims fuer den Uebergang devkitARM -> BlocksDS/picolibc */
#pragma once
#include <stdio.h>
/* newlib-Extension, in picolibc nicht vorhanden */
#define iprintf printf
