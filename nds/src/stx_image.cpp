/*
 * stx_image.cpp - IMG_Load fuer konvertierte .stx-Assets + Plattform-Init
 *
 * .stx-Format (siehe tools/convert_images.py):
 *   "STX1" u16 w u16 h u8 has_alpha u8 pad[3] w*h*u16 (RGBA5551)
 *
 * Alle Dateizugriffe laufen ueber stdio und damit transparent ueber
 * NitroFS (im ROM) bzw. FAT (SD-Karte).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nds.h>
#include <fat.h>
#include <filesystem.h>
#include "SDL.h"
#include "SDL_image.h"

extern "C" int stx_platform_init(void);

int stx_platform_init(void)
{
    /* NitroFS (Daten im ROM) initialisieren; als Fallback FAT mounten. */
    bool ok = nitroFSInit(NULL);
    if (!ok)
    {
        iprintf("nitroFSInit fehlgeschlagen, versuche FAT\n");
        ok = fatInitDefault();
    }
    isDSiMode(); /* SCFG fuer DSi-Zugriff aktivieren */
    return ok ? 0 : -1;
}

SDL_Surface *IMG_Load(const char *file)
{
    if (!file)
        return NULL;

    /* .png/.jpg/.gif/.bmp -> .stx umbiegen */
    char path[512];
    snprintf(path, sizeof(path), "%s", file);
    size_t len = strlen(path);
    const char *exts[] = { ".png", ".jpg", ".gif", ".bmp" };
    int replaced = 0;
    for (unsigned i = 0; i < sizeof(exts) / sizeof(exts[0]); i++)
    {
        size_t el = strlen(exts[i]);
        if (len > el && strcasecmp(path + len - el, exts[i]) == 0)
        {
            strcpy(path + len - el, ".stx");
            replaced = 1;
            break;
        }
    }
    if (!replaced && len > 4 && strcasecmp(path + len - 4, ".stx") != 0)
    {
        /* Datei ohne bekannte Endung: direkt versuchen */
    }

    FILE *f = fopen(path, "rb");
    if (!f)
    {
        /* zweite Chance: exakt der angegebene Name */
        if (strcmp(path, file) != 0)
            f = fopen(file, "rb");
        if (!f)
            return NULL;
    }

    char magic[4];
    uint16_t w, h;
    uint8_t has_alpha;
    uint8_t pad[3];
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "STX1", 4) != 0 ||
        fread(&w, 2, 1, f) != 1 || fread(&h, 2, 1, f) != 1 ||
        fread(&has_alpha, 1, 1, f) != 1 || fread(pad, 1, 3, f) != 3)
    {
        fclose(f);
        return NULL;
    }

    SDL_Surface *s = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, 0, 0, 0, 0);
    if (!s)
    {
        fclose(f);
        return NULL;
    }
    s->alpha_fmt = has_alpha ? 1 : 0;
    if (fread(s->pixels, 2, (size_t)w * h, f) != (size_t)w * h)
    {
        SDL_FreeSurface(s);
        fclose(f);
        return NULL;
    }
    fclose(f);
    return s;
}
