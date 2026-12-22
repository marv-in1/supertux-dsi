/*
 * SDL_image.h - Kompatibilitaets-Stub.
 * IMG_Load laedt konvertierte .stx-Dateien (tools/convert_images.py);
 * Dateinamen mit .png/.jpg/.gif werden intern auf .stx abgebildet.
 */
#ifndef MINI_SDL_IMAGE_H
#define MINI_SDL_IMAGE_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

SDL_Surface *IMG_Load(const char *file);

#ifdef __cplusplus
}
#endif

#endif
