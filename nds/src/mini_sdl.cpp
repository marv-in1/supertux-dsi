/*
 * mini_sdl.cpp - SDL-1.2-Subset auf libnds, DSi-only
 *
 * Darstellung: alles 16-Bit RGBA5551 (Bit15 = Alpha, DS-2D-nativ).
 * Der Bildschirm-Puffer liegt im Hauptspeicher und wird beim Flip
 * per u32-Kopie in VRAM geschoben. Der Touchscreen liefert die
 * Maus-Ereignisse (Menuesteuerung wie im Original mit Maus).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <nds.h>
#include "SDL.h"
#include "SDL_mixer.h"

/* ------------------------------------------------------------------ */
/* Hilfen                                                             */
/* ------------------------------------------------------------------ */

/* DS-2D-Bitmap ist BGR555: B in Bit 10-14, R in Bit 0-4! */
#define RGB555(r, g, b) \
    ((uint16_t)(0x8000 | (((b) >> 3) << 10) | (((g) >> 3) << 5) | ((r) >> 3)))

static SDL_PixelFormat stx_format = {
    16, 2, 255,
    0x001F, 0x03E0, 0x7C00, 0x8000
};

static char error_msg[128];
static SDL_Surface *video_surface = NULL;
static int unicode_enabled = 0;
static int repeat_delay = SDL_DEFAULT_REPEAT_DELAY;
static int repeat_interval = SDL_DEFAULT_REPEAT_INTERVAL;

/* Timer fuer GetTicks: TIMER2 ( cascaded -> TIMER3 ), DIV_1024 */
#define TICKS_PER_MS 33  /* 33514000/1024 = 32728.7 Hz -> /33.0 ≈ ms */

static void ticks_init(void)
{
    TIMER_DATA(2) = 0;
    TIMER_CR(2) = TIMER_ENABLE | TIMER_DIV_1024;
    TIMER_DATA(3) = 0;
    TIMER_CR(3) = TIMER_ENABLE | TIMER_CASCADE | TIMER_DIV_1;
}

Uint32 SDL_GetTicks(void)
{
    uint32_t lo = TIMER_DATA(2);
    uint32_t hi = TIMER_DATA(3);
    uint64_t t = ((uint64_t)hi << 16) | lo;
    return (Uint32)(t / TICKS_PER_MS);
}

void SDL_Delay(Uint32 ms)
{
    Uint32 start = SDL_GetTicks();
    while (SDL_GetTicks() - start < ms)
    {
        if (ms > 17)
            swiWaitForVBlank();
    }
}

char *SDL_GetError(void)
{
    return error_msg;
}

void SDL_SetError(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(error_msg, sizeof(error_msg), fmt, ap);
    va_end(ap);
}

void SDL_ClearError(void)
{
    error_msg[0] = 0;
}

/* ------------------------------------------------------------------ */
/* Surfaces                                                           */
/* ------------------------------------------------------------------ */

static SDL_Surface *surface_new(int w, int h, uint8_t alpha_fmt)
{
    SDL_Surface *s = (SDL_Surface *)calloc(1, sizeof(SDL_Surface));
    if (!s)
        return NULL;
    s->format = (SDL_PixelFormat *)malloc(sizeof(SDL_PixelFormat));
    if (!s->format)
    {
        free(s);
        return NULL;
    }
    *s->format = stx_format;
    s->format->alpha = 255;
    s->w = w;
    s->h = h;
    s->pitch = w * 2;
    s->pixels = malloc((size_t)w * h * 2);
    if (!s->pixels)
    {
        free(s);
        return NULL;
    }
    s->clip_rect.x = 0;
    s->clip_rect.y = 0;
    s->clip_rect.w = w;
    s->clip_rect.h = h;
    s->alpha_fmt = alpha_fmt;
    s->alpha = 255;
    s->flags = SDL_SWSURFACE;
    s->refcount = 1;
    return s;
}

SDL_Surface *SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth,
                                  Uint32 R, Uint32 G, Uint32 B, Uint32 A)
{
    (void)flags;
    (void)depth;
    (void)R;
    (void)G;
    (void)B;
    (void)A;
    if (w <= 0 || h <= 0)
        return NULL;
    return surface_new(w, h, 0);
}

SDL_Surface *SDL_DisplayFormat(SDL_Surface *src)
{
    if (!src)
        return NULL;
    SDL_Surface *s = surface_new(src->w, src->h, src->alpha_fmt);
    if (!s)
        return NULL;
    memcpy(s->pixels, src->pixels, (size_t)src->w * src->h * 2);
    s->alpha = src->alpha;
    return s;
}

SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *src)
{
    return SDL_DisplayFormat(src);
}

void SDL_FreeSurface(SDL_Surface *surface)
{
    if (surface)
    {
        free(surface->pixels);
        free(surface->format);
        free(surface);
    }
}

int SDL_LockSurface(SDL_Surface *surface)
{
    (void)surface;
    return 0;
}

void SDL_UnlockSurface(SDL_Surface *surface)
{
    (void)surface;
}

void SDL_GetClipRect(SDL_Surface *s, SDL_Rect *r)
{
    *r = s->clip_rect;
}

void SDL_SetClipRect(SDL_Surface *s, const SDL_Rect *r)
{
    if (!r)
    {
        s->clip_rect.x = 0;
        s->clip_rect.y = 0;
        s->clip_rect.w = s->w;
        s->clip_rect.h = s->h;
    }
    else
    {
        s->clip_rect = *r;
        if (s->clip_rect.x < 0)
        {
            s->clip_rect.w += s->clip_rect.x;
            s->clip_rect.x = 0;
        }
        if (s->clip_rect.y < 0)
        {
            s->clip_rect.h += s->clip_rect.y;
            s->clip_rect.y = 0;
        }
        if (s->clip_rect.x + s->clip_rect.w > s->w)
            s->clip_rect.w = s->w - s->clip_rect.x;
        if (s->clip_rect.y + s->clip_rect.h > s->h)
            s->clip_rect.h = s->h - s->clip_rect.y;
    }
}

Uint32 SDL_MapRGB(const SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b)
{
    (void)fmt;
    /* BGR555: B in die hohen Bits, R in die niedrigen (DS-2D-Format) */
    return 0x8000 | (((uint32_t)b >> 3) << 10) | (((uint32_t)g >> 3) << 5) | (r >> 3);
}

Uint32 SDL_MapRGBA(const SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    /* Konstantes Alpha im obersten Byte transportieren
     * (FillRect wertet es aus). */
    return ((uint32_t)a << 24) | SDL_MapRGB(fmt, r, g, b);
}

void SDL_SetAlpha(SDL_Surface *surface, Uint32 flag, Uint8 alpha)
{
    if (flag & SDL_SRCALPHA)
    {
        surface->flags |= SDL_SRCALPHA;
        surface->alpha = alpha;
    }
    else
    {
        surface->flags &= ~SDL_SRCALPHA;
        surface->alpha = 255;
    }
    if (surface->format)
        surface->format->alpha = surface->alpha;
}

void SDL_SetColorKey(SDL_Surface *surface, Uint32 flag, Uint32 key)
{
    if (flag & SDL_SRCCOLORKEY)
    {
        surface->flags |= SDL_SRCCOLORKEY;
        surface->colorkey = (uint16_t)(key & 0xFFFF);
    }
    else
    {
        surface->flags &= ~SDL_SRCCOLORKEY;
    }
}

/* ------------------------------------------------------------------ */
/* Blitten                                                            */
/* ------------------------------------------------------------------ */

static inline uint16_t blend565(uint16_t src, uint16_t dst, int a5)
{
    /* RGBA5551-Mischung mit Alpha 0..31 */
    int sr = (src >> 10) & 31, sg = (src >> 5) & 31, sb = src & 31;
    int dr = (dst >> 10) & 31, dg = (dst >> 5) & 31, db = dst & 31;
    int inv = 31 - a5;
    int r = (sr * a5 + dr * inv) / 31;
    int g = (sg * a5 + dg * inv) / 31;
    int b = (sb * a5 + db * inv) / 31;
    return 0x8000 | (r << 10) | (g << 5) | b;
}

int SDL_BlitSurface(SDL_Surface *src, SDL_Rect *srcrect,
                    SDL_Surface *dst, SDL_Rect *dstrect)
{
    if (!src || !dst)
        return -1;

    SDL_Rect srcr;
    if (srcrect)
        srcr = *srcrect;
    else
    {
        srcr.x = 0;
        srcr.y = 0;
        srcr.w = src->w;
        srcr.h = src->h;
    }

    SDL_Rect dstr;
    if (dstrect)
        dstr = *dstrect;
    else
    {
        dstr.x = 0;
        dstr.y = 0;
    }

    /* Ziel auf Clip-Rect beschneiden */
    int dx = dstr.x, dy = dstr.y;
    int w = srcr.w, h = srcr.h;
    if (dx < dst->clip_rect.x)
    {
        w -= dst->clip_rect.x - dx;
        srcr.x += dst->clip_rect.x - dx;
        dx = dst->clip_rect.x;
    }
    if (dy < dst->clip_rect.y)
    {
        h -= dst->clip_rect.y - dy;
        srcr.y += dst->clip_rect.y - dy;
        dy = dst->clip_rect.y;
    }
    if (dx + w > dst->clip_rect.x + dst->clip_rect.w)
        w = dst->clip_rect.x + dst->clip_rect.w - dx;
    if (dy + h > dst->clip_rect.y + dst->clip_rect.h)
        h = dst->clip_rect.y + dst->clip_rect.h - dy;
    if (w <= 0 || h <= 0)
    {
        if (dstrect)
        {
            dstrect->x = dx;
            dstrect->y = dy;
            dstrect->w = 0;
            dstrect->h = 0;
        }
        return 0;
    }

    uint16_t *sp = (uint16_t *)src->pixels + (size_t)srcr.y * src->w + srcr.x;
    uint16_t *dp = (uint16_t *)dst->pixels + (size_t)dy * dst->w + dx;

    int src_per_pixel_alpha = (src->alpha_fmt != 0) && !(src->flags & SDL_SRCALPHA);
    int const_alpha = (src->flags & SDL_SRCALPHA) ? src->alpha : 255;
    int blend = const_alpha < 255;
    int a5 = (const_alpha * 31) / 255;
    uint16_t key = src->colorkey;
    int colorkey = (src->flags & SDL_SRCCOLORKEY) != 0;

    for (int y = 0; y < h; y++)
    {
        uint16_t *s = sp;
        uint16_t *d = dp;
        if (!src_per_pixel_alpha && !blend && !colorkey)
        {
            /* Fast path: alles opak */
            memcpy(d, s, (size_t)w * 2);
        }
        else
        {
            for (int x = 0; x < w; x++, s++, d++)
            {
                uint16_t px = *s;
                if (colorkey && px == key)
                    continue;
                if (src_per_pixel_alpha)
                {
                    if (!(px & 0x8000))
                        continue;
                    px |= 0x8000;
                }
                if (blend)
                    *d = blend565(px, *d, a5);
                else
                    *d = px;
            }
        }
        sp += src->w;
        dp += dst->w;
    }

    if (dstrect)
    {
        dstrect->x = dx;
        dstrect->y = dy;
        dstrect->w = w;
        dstrect->h = h;
    }
    return 0;
}

int SDL_FillRect(SDL_Surface *dst, SDL_Rect *rect, Uint32 color)
{
    SDL_Rect r;
    if (rect)
    {
        r = *rect;
        if (r.x < dst->clip_rect.x)
        {
            r.w += r.x - dst->clip_rect.x;
            r.x = dst->clip_rect.x;
        }
        if (r.y < dst->clip_rect.y)
        {
            r.h += r.y - dst->clip_rect.y;
            r.y = dst->clip_rect.y;
        }
        if (r.x + r.w > dst->clip_rect.x + dst->clip_rect.w)
            r.w = dst->clip_rect.x + dst->clip_rect.w - r.x;
        if (r.y + r.h > dst->clip_rect.y + dst->clip_rect.h)
            r.h = dst->clip_rect.y + dst->clip_rect.h - r.y;
    }
    else
    {
        r.x = dst->clip_rect.x;
        r.y = dst->clip_rect.y;
        r.w = dst->clip_rect.w;
        r.h = dst->clip_rect.h;
    }
    if (r.w <= 0 || r.h <= 0)
        return 0;

    uint8_t calpha = (uint8_t)(color >> 24);
    uint16_t c = (uint16_t)(color & 0xFFFF);
    if (c & 0x8000)
        c = (uint16_t)(c & 0x7FFF) | 0x8000;

    uint16_t *p = (uint16_t *)dst->pixels + (size_t)r.y * dst->w + r.x;
    if (calpha == 0 || calpha == 255)
    {
        for (int y = 0; y < r.h; y++)
        {
            for (int x = 0; x < r.w; x++)
                p[x] = c;
            p += dst->w;
        }
    }
    else
    {
        int a5 = (calpha * 31) / 255;
        for (int y = 0; y < r.h; y++)
        {
            for (int x = 0; x < r.w; x++)
                p[x] = blend565(c, p[x], a5);
            p += dst->w;
        }
    }
    return 0;
}

int SDL_SoftStretch(SDL_Surface *src, SDL_Rect *srcrect,
                    SDL_Surface *dst, SDL_Rect *dstrect)
{
    SDL_Rect s0, d0;
    if (!srcrect)
    {
        s0.x = 0;
        s0.y = 0;
        s0.w = src->w;
        s0.h = src->h;
        srcrect = &s0;
    }
    if (!dstrect)
    {
        d0.x = 0;
        d0.y = 0;
        d0.w = dst->w;
        d0.h = dst->h;
        dstrect = &d0;
    }

    for (int y = 0; y < dstrect->h; y++)
    {
        int sy = srcrect->y + y * srcrect->h / dstrect->h;
        uint16_t *s = (uint16_t *)src->pixels + (size_t)sy * src->w + srcrect->x;
        uint16_t *d = (uint16_t *)dst->pixels + (size_t)(dstrect->y + y) * dst->w + dstrect->x;
        for (int x = 0; x < dstrect->w; x++)
        {
            int sx = x * srcrect->w / dstrect->w;
            d[x] = s[sx] | 0x8000;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Video                                                              */
/* ------------------------------------------------------------------ */

static int bg_id = -1;
static uint16_t *vram_screen = NULL;

int SDL_Init(Uint32 flags)
{
    (void)flags;
    error_msg[0] = 0;

    /* Haupt-Screen: 2D-Engine A, 16-Bit-Bitmap-Layer */
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    bg_id = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    vram_screen = (uint16_t *)bgGetGfxPtr(bg_id);

    /* Unter-Screen: Textkonsole fuer Debug-Ausgaben */
    videoSetModeSub(MODE_0_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    /* Bewaehrtes Standard-Setup (4bpp, Mapbase 22, Tilebase 3) -
     * 8bpp mit Base 0 fuehrte zu defekten Glyphen auf der Konsole */
    consoleInit(NULL, 0, BgType_Text4bpp, BgSize_T_256x256, 22, 3, false, true);

    /* Tasten + Touch */
    keysSetRepeat(repeat_delay, repeat_interval);

    ticks_init();

    video_surface = surface_new(256, 192, 0);
    if (!video_surface)
    {
        SDL_SetError("kein Speicher fuer Screen-Surface");
        return -1;
    }
    /* mit opakem Schwarz initialisieren */
    SDL_FillRect(video_surface, NULL, 0x8000);
    return 0;
}

void SDL_Quit(void)
{
    /* nichts zu tun (Exit zum Loader via Startup-Routine) */
}

SDL_Surface *SDL_SetVideoMode(int w, int h, int bpp, Uint32 flags)
{
    (void)bpp;
    (void)flags;
    if (w != 256 || h != 192)
    {
        SDL_SetError("nur 256x192 unterstuetzt");
        return NULL;
    }
    return video_surface;
}

SDL_Surface *SDL_GetVideoSurface(void)
{
    return video_surface;
}

static uint32_t flip_count = 0;

int SDL_Flip(SDL_Surface *screen)
{
    if (!screen || !vram_screen)
        return 0;

    flip_count++;
    /* Diagnose: Blink-Kachel oben rechts (rot/blau) */
    {
        uint16_t col = (flip_count & 1) ? 0x801F : 0x8000;
        for (int y = 0; y < 4; y++)
            for (int x = 0; x < 4; x++)
                ((uint16_t *)screen->pixels)[y * 256 + (252 + x)] = col;
    }

    /* Auf VBlank warten, dann Puffer in VRAM schieben.
     * CPU-Copy (liest durch den Cache -> immer aktuelle Daten).
     * DMA-Variante (DC_FlushRange+dmaCopy) zeigte auf echter Hardware
     * einen stehengebliebenen Screen -> erstmal wieder CPU-Copy. */
    swiWaitForVBlank();
    uint32_t *src = (uint32_t *)screen->pixels;
    uint32_t *dst = (uint32_t *)vram_screen;
    int n = 256 * 192 / 2;
    for (int i = 0; i < n; i++)
        dst[i] = src[i];

    /* HW-Diagnose: roter Marker direkt ins VRAM schreiben.
     * Bewegt sich der rote Balken auf dem Top-Screen, lebt der
     * VRAM->Display-Pfad; dann liegt das Problem am Surface-Inhalt. */
    {
        int mx = (int)((flip_count * 2) % 248);
        uint16_t red = 0x801F; /* BGR555: R in Bit 0-4 */
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++)
                vram_screen[(4 + y) * 256 + mx + x] = red;
    }

    if ((flip_count % 30) == 0)
    {
        /* HW-Diagnose: Checksumme des Surface-Inhalts. Obere 8 Zeilen
         * aussparen (dort liegt das Blink-Tile). Ausgabe als Wort, damit
         * sie auf dem kleinen Screen eindeutig lesbar ist. */
        uint32_t sum = 0;
        const uint16_t *p = (const uint16_t *)screen->pixels;
        for (int i = 8 * 256; i < 256 * 192; i += 97)
            sum = sum * 31 + p[i];
        static uint32_t last_sum = 0xFFFFFFFF;
        int changed = (sum != last_sum);
        last_sum = sum;
        iprintf("\x1b[20;0H f=%u sum=%s h=%u ",
                (unsigned)flip_count, changed ? "AENDERT" : "STUCK",
                (unsigned)(getHeapLimit() - (uint32_t)sbrk(0)));
    }
    return 0;
}

void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h)
{
    /* Wir zeichnen immer den kompletten Puffer; Ausschnitt ignorieren */
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)screen;
}

/* ------------------------------------------------------------------ */
/* Events                                                             */
/* ------------------------------------------------------------------ */

/* DS-Taste -> SDL-Taste */
typedef struct
{
    uint16_t nds_key;
    uint16_t sdl_key;
} StxKeyMap;

static const StxKeyMap key_map[] = {
    { KEY_LEFT, SDLK_LEFT },
    { KEY_RIGHT, SDLK_RIGHT },
    { KEY_UP, SDLK_UP },
    { KEY_DOWN, SDLK_DOWN },
    { KEY_A, SDLK_LCTRL },
    { KEY_B, SDLK_LALT },
    { KEY_X, SDLK_SPACE },
    { KEY_Y, SDLK_s },
    { KEY_L, SDLK_PAGEUP },
    { KEY_R, SDLK_PAGEDOWN },
    { KEY_START, SDLK_ESCAPE },
    { KEY_SELECT, SDLK_F3 },
};
#define KEY_MAP_N (sizeof(key_map) / sizeof(key_map[0]))

/* Wiederholung (Vereinfachung: libnds-Repeat wird gepollt) */
static uint32_t last_flip = 0;

static int mouse_x = 128, mouse_y = 96;
static int mouse_down = 0;
static touchPosition last_touch;

int SDL_PollEvent(SDL_Event *event)
{
    static uint32_t last_tick = 0;
    uint32_t now = SDL_GetTicks();
    (void)last_flip;

    scanKeys();
    uint32_t down = keysDown();
    uint32_t up = keysUp();
    uint32_t held = keysHeld();
    (void)held;

    /* Tastatur-Ereignisse */
    for (unsigned i = 0; i < KEY_MAP_N; i++)
    {
        if (down & key_map[i].nds_key)
        {
            event->type = SDL_KEYDOWN;
            event->key.state = 0;
            event->key.keysym.sym = key_map[i].sdl_key;
            event->key.keysym.unicode = unicode_enabled ? key_map[i].sdl_key : 0;
            event->key.keysym.mod = 0;
            event->key.keysym.scancode = 0;
            return 1;
        }
        if (up & key_map[i].nds_key)
        {
            event->type = SDL_KEYUP;
            event->key.state = 1;
            event->key.keysym.sym = key_map[i].sdl_key;
            event->key.keysym.unicode = 0;
            event->key.keysym.mod = 0;
            event->key.keysym.scancode = 0;
            return 1;
        }
    }

    /* Touch -> Maus */
    touchPosition t;
    touchRead(&t);
    if (t.px != 0 || t.py != 0)
    {
        if (!mouse_down)
        {
            mouse_down = 1;
            event->type = SDL_MOUSEBUTTONDOWN;
            event->button.button = SDL_BUTTON_LEFT;
            event->button.state = 0;
            event->button.x = t.px;
            event->button.y = t.py;
            mouse_x = t.px;
            mouse_y = t.py;
            return 1;
        }
        if (t.px != last_touch.px || t.py != last_touch.py)
        {
            event->type = SDL_MOUSEMOTION;
            event->motion.x = t.px;
            event->motion.y = t.py;
            mouse_x = t.px;
            mouse_y = t.py;
            last_touch = t;
            return 1;
        }
    }
    else if (mouse_down)
    {
        mouse_down = 0;
        event->type = SDL_MOUSEBUTTONUP;
        event->button.button = SDL_BUTTON_LEFT;
        event->button.state = 1;
        event->button.x = mouse_x;
        event->button.y = mouse_y;
        return 1;
    }

    last_tick = now;
    (void)last_tick;
    event->type = SDL_NOEVENT;
    return 0;
}

Uint8 SDL_GetMouseState(int *x, int *y)
{
    if (x)
        *x = mouse_x;
    if (y)
        *y = mouse_y;
    return mouse_down;
}

void SDL_EnableKeyRepeat(int delay, int interval)
{
    repeat_delay = delay;
    repeat_interval = interval;
    keysSetRepeat(delay, interval);
}

int SDL_EnableUNICODE(int enable)
{
    int old = unicode_enabled;
    unicode_enabled = enable;
    return old;
}

Uint8 SDL_GetModState(void)
{
    return 0;
}

char *SDL_GetKeyName(int key)
{
    static char buf[16];
    if (key >= 32 && key < 127)
    {
        buf[0] = (char)key;
        buf[1] = 0;
    }
    else
    {
        switch (key)
        {
        case SDLK_LEFT: return (char *)"left";
        case SDLK_RIGHT: return (char *)"right";
        case SDLK_UP: return (char *)"up";
        case SDLK_DOWN: return (char *)"down";
        case SDLK_LCTRL: return (char *)"left ctrl";
        case SDLK_LALT: return (char *)"left alt";
        case SDLK_SPACE: return (char *)"space";
        case SDLK_ESCAPE: return (char *)"escape";
        case SDLK_RETURN: return (char *)"return";
        default: snprintf(buf, sizeof(buf), "key %d", key);
        }
    }
    return buf;
}

void SDL_ShowCursor(int toggle)
{
    (void)toggle;
}

void SDL_WM_SetCaption(const char *title, const char *icon)
{
    (void)title;
    (void)icon;
}

void SDL_GL_SwapBuffers(void) { }

void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask)
{
    (void)icon;
    (void)mask;
}

int SDL_ShowSimpleMessageBox(Uint32 flags, const char *title,
                             const char *message, void *window)
{
    (void)flags;
    (void)window;
    iprintf("[%s] %s\n", title ? title : "?", message ? message : "?");
    return 0;
}

/* Joystick-Stubs */
int SDL_NumJoysticks(void)
{
    return 0;
}

SDL_Joystick *SDL_JoystickOpen(int index)
{
    (void)index;
    return NULL;
}

int SDL_JoystickNumButtons(SDL_Joystick *j)
{
    (void)j;
    return 0;
}

int SDL_JoystickNumAxes(SDL_Joystick *j)
{
    (void)j;
    return 0;
}

/* ------------------------------------------------------------------ */
/* SDL_mixer-Shim auf MaxMod                                          */
/* ------------------------------------------------------------------ */

#include <maxmod9.h>
#include <soundbank.h>

/* Musik-Dateiname -> Modul-Handle im Soundbank (siehe soundbank.h) */
static struct
{
    const char *file;
    mm_word module;
} music_map[] = {
    { "cave.mod", MOD_CAVE },
    { "fortress.mod", MOD_FORTRESS },
    { "fortress2.mod", MOD_FORTRESS2 },
    { "Mortimers_chipdisko.mod", MOD_MORTIMERS_CHIPDISKO },
    { "Mortimers_chipdisko", MOD_MORTIMERS_CHIPDISKO },
    { "SALCON.MOD", MOD_SALCON },
    { "theme.mod", MOD_THEME },
    { "credits.mod", MOD_THEME },
    { "credits.ogg", MOD_THEME },
    { "theme.ogg", MOD_THEME },
    { "leveldone", MOD_LEVELDONE },
};

int Mix_OpenAudio(int freq, Uint16 format, int channels, int chunksize)
{
    (void)freq;
    (void)format;
    (void)channels;
    (void)chunksize;
    return 0;
}

void Mix_CloseAudio(void)
{
}

int Mix_AllocateChannels(int n)
{
    (void)n;
    return 0;
}

int Mix_ReserveChannels(int n)
{
    (void)n;
    return 0;
}

static mm_word music_handle = 0xFFFF;

Mix_Music *Mix_LoadMUS(const char *file)
{
    const char *base = strrchr(file, '/');
    base = base ? base + 1 : file;
    for (unsigned i = 0; i < sizeof(music_map) / sizeof(music_map[0]); i++)
    {
        if (strcasecmp(base, music_map[i].file) == 0)
        {
            music_handle = music_map[i].module;
            return (Mix_Music *)(uintptr_t)(i + 1);
        }
    }
    return NULL;
}

int Mix_PlayMusic(Mix_Music *music, int loops)
{
    (void)music;
    if (music_handle == 0xFFFF)
        return -1;
    mmLoad(music_handle);
    mmStart(music_handle, loops == -1 ? MM_PLAY_LOOP : MM_PLAY_ONCE);
    return 0;
}

void Mix_HaltMusic(void)
{
    mmStop();
}

void Mix_FreeMusic(Mix_Music *music)
{
    (void)music;
}

void Mix_SetPanning(int channel, Uint8 left, Uint8 right)
{
    (void)channel;
    (void)left;
    (void)right;
}

void Mix_UnregisterAllEffects(int channel)
{
    (void)channel;
}

Mix_Chunk *Mix_LoadWAV(const char *file)
{
    (void)file;
    return NULL;
}

void Mix_FreeChunk(Mix_Chunk *c)
{
    (void)c;
}

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops)
{
    (void)channel;
    (void)chunk;
    (void)loops;
    return 0;
}
