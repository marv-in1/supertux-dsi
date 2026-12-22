/*
 * SDL.h - SDL-1.2-Kompatibilitaetsschicht fuer SuperTux DSi (nur DSi!)
 *
 * Implementiert genau den SDL-API-Subset, den die SuperTux-Milestone-1-
 * Engine benutzt, direkt auf libnds. Kein echtes SDL.
 *
 * Interne Darstellung: 16-Bit-Oberflaechen.
 *   - RGB565 fuer opake Pixel (und der Bildschirm-Puffer)
 *   - RGBA5551 (Bit15 = Alpha) fuer Oberflaechen mit Alpha-Kanal
 *   - konstante Alpha-Werte (SDL_SetAlpha) werden beim Blitten gemischt
 */
#ifndef MINI_SDL_H
#define MINI_SDL_H

#include <stdint.h>
#include <nds.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t  Uint8;
typedef int8_t   Sint8;
typedef uint16_t Uint16;
typedef int16_t  Sint16;
typedef unsigned int Uint32;
typedef int          Sint32;

#define SDL_LIL_ENDIAN 1234
#define SDL_BIG_ENDIAN 4321
#define SDL_BYTEORDER  SDL_LIL_ENDIAN

/* Flaechen-Flags */
#define SDL_SWSURFACE 0
#define SDL_HWSURFACE (1 << 0)
#define SDL_SRCCOLORKEY (1 << 9)
#define SDL_SRCALPHA (1 << 10)
#define SDL_RLEACCELOK 0
#define SDL_FULLSCREEN (1 << 12)
#define SDL_OPENGL (1 << 16)
#define SDL_GL_DOUBLEBUFFER 0
#define SDL_DOUBLEBUF 0

#define SDL_MUSTLOCK(surface) 0

/* Init-Flags */
#define SDL_INIT_TIMER 1
#define SDL_INIT_AUDIO 2
#define SDL_INIT_VIDEO 4
#define SDL_INIT_JOYSTICK 8

/* Ereignis-Typen */
enum {
    SDL_NOEVENT = 0,
    SDL_KEYDOWN,
    SDL_KEYUP,
    SDL_MOUSEMOTION,
    SDL_MOUSEBUTTONDOWN,
    SDL_MOUSEBUTTONUP,
    SDL_JOYAXISMOTION,
    SDL_JOYBALLMOTION,
    SDL_JOYHATMOTION,
    SDL_JOYBUTTONDOWN,
    SDL_JOYBUTTONUP,
    SDL_QUIT
};

#define SDL_BUTTON_LEFT 1
#define SDL_BUTTON_MIDDLE 2
#define SDL_BUTTON_RIGHT 3
#define SDL_BUTTON(x) (1 << ((x) - 1))

/* Tasten-Codes (SDL-1.2-Werte fuer die benutzten Tasten) */
enum {
    SDLK_UNKNOWN = 0,
    SDLK_ESCAPE = 27,
    SDLK_SPACE = 32,
    SDLK_TAB = 9,
    SDLK_RETURN = 13,
    SDLK_DELETE = 127,
    SDLK_INSERT = 277,
    SDLK_HOME = 278,
    SDLK_END = 279,
    SDLK_PAGEUP = 280,
    SDLK_PAGEDOWN = 281,
    SDLK_F1 = 282,
    SDLK_F2 = 283,
    SDLK_F3 = 284,
    SDLK_F4 = 285,
    SDLK_F9 = 290,
    SDLK_F10 = 291,
    SDLK_UP = 273,
    SDLK_DOWN = 274,
    SDLK_RIGHT = 275,
    SDLK_LEFT = 276,
    SDLK_RSHIFT = 303,
    SDLK_LSHIFT = 304,
    SDLK_RCTRL = 305,
    SDLK_LCTRL = 306,
    SDLK_RALT = 307,
    SDLK_LALT = 308,
    /* Buchstaben als ASCII */
    SDLK_a = 'a', SDLK_b = 'b', SDLK_c = 'c', SDLK_d = 'd',
    SDLK_e = 'e', SDLK_f = 'f', SDLK_g = 'g', SDLK_h = 'h',
    SDLK_i = 'i', SDLK_j = 'j', SDLK_k = 'k', SDLK_l = 'l',
    SDLK_m = 'm', SDLK_n = 'n', SDLK_o = 'o', SDLK_p = 'p',
    SDLK_q = 'q', SDLK_r = 'r', SDLK_s = 's', SDLK_t = 't',
    SDLK_u = 'u', SDLK_v = 'v', SDLK_w = 'w', SDLK_x = 'x',
    SDLK_y = 'y', SDLK_z = 'z',
    SDLK_0 = '0', SDLK_1 = '1', SDLK_2 = '2', SDLK_3 = '3',
    SDLK_4 = '4', SDLK_5 = '5', SDLK_6 = '6', SDLK_7 = '7',
    SDLK_8 = '8', SDLK_9 = '9'
};
/* Buchstaben/Ziffern direkt als ASCII */

typedef enum {
    SDL_ENABLE = 1,
    SDL_DISABLE = 0,
    SDL_QUERY = -1
} SDL_GrabMode_dummy;

typedef Uint16 SDLKey;
typedef Uint16 SDLMod;

enum {
    KMOD_NONE = 0
};

typedef struct SDL_keysym {
    Uint8 scancode;
    Uint16 sym;      /* SDLKey */
    Uint16 unicode;
    Uint16 mod;
} SDL_keysym;

typedef struct SDL_KeyboardEvent {
    Uint8 type;
    Uint8 which;
    Uint8 state;
    SDL_keysym keysym;
} SDL_KeyboardEvent;

typedef struct SDL_MouseMotionEvent {
    Uint8 type;
    Uint8 state;
    Uint16 x, y;
    Sint16 xrel, yrel;
} SDL_MouseMotionEvent;

typedef struct SDL_MouseButtonEvent {
    Uint8 type;
    Uint8 button;
    Uint8 state;
    Uint16 x, y;
} SDL_MouseButtonEvent;

typedef union SDL_Event {
    Uint8 type;
    SDL_KeyboardEvent key;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
} SDL_Event;

typedef struct SDL_Rect {
    Sint16 x, y;
    Uint16 w, h;
} SDL_Rect;

typedef struct SDL_PixelFormat {
    Uint8 BitsPerPixel;
    Uint8 BytesPerPixel;
    Uint8 alpha;
    Uint32 Rmask, Gmask, Bmask, Amask;
} SDL_PixelFormat;

/* Unsere Surface: 16-Bit. format: 0 = RGB565 (opak),
 * 1 = RGBA5551 (Bit15 = Alpha). 32-Bit-Werte aus MapRGBA tragen
 * das konstante Alpha im obersten Byte. */
typedef struct SDL_Surface {
    Uint32 flags;
    SDL_PixelFormat *format;
    int w, h;
    Uint16 pitch;          /* Bytes pro Zeile */
    void *pixels;
    SDL_Rect clip_rect;
    /* Mini-SDL-Erweiterungen */
    uint8_t alpha_fmt;     /* 1: RGBA5551, 0: RGB565 */
    uint8_t alpha;         /* konstantes Alpha (0..255), 255 = opak */
    uint16_t colorkey;     /* gueltig wenn flags & SDL_SRCCOLORKEY */
    int refcount;
} SDL_Surface;

#define SDL_DEFAULT_REPEAT_DELAY  500
#define SDL_DEFAULT_REPEAT_INTERVAL 30

/* --- API --- */
int SDL_Init(Uint32 flags);
void SDL_Quit(void);
char *SDL_GetError(void);
void SDL_SetError(const char *fmt, ...);

SDL_Surface *SDL_SetVideoMode(int w, int h, int bpp, Uint32 flags);
SDL_Surface *SDL_GetVideoSurface(void);
int SDL_Flip(SDL_Surface *screen);
void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h);

SDL_Surface *SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth,
                                   Uint32 R, Uint32 G, Uint32 B, Uint32 A);
SDL_Surface *SDL_DisplayFormat(SDL_Surface *src);
SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *src);
void SDL_FreeSurface(SDL_Surface *surface);
int SDL_LockSurface(SDL_Surface *surface);
void SDL_UnlockSurface(SDL_Surface *surface);
void SDL_GetClipRect(SDL_Surface *s, SDL_Rect *r);
void SDL_SetClipRect(SDL_Surface *s, const SDL_Rect *r);

Uint32 SDL_MapRGB(const SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b);
Uint32 SDL_MapRGBA(const SDL_PixelFormat *fmt, Uint8 r, Uint8 g, Uint8 b, Uint8 a);

int SDL_BlitSurface(SDL_Surface *src, SDL_Rect *srcrect,
                    SDL_Surface *dst, SDL_Rect *dstrect);
int SDL_FillRect(SDL_Surface *dst, SDL_Rect *rect, Uint32 color);
int SDL_SoftStretch(SDL_Surface *src, SDL_Rect *srcrect,
                    SDL_Surface *dst, SDL_Rect *dstrect);
void SDL_SetAlpha(SDL_Surface *surface, Uint32 flag, Uint8 alpha);
void SDL_SetColorKey(SDL_Surface *surface, Uint32 flag, Uint32 key);

int SDL_PollEvent(SDL_Event *event);
Uint8 SDL_GetMouseState(int *x, int *y);
void SDL_EnableKeyRepeat(int delay, int interval);
int SDL_EnableUNICODE(int enable);
Uint8 SDL_GetModState(void);
char *SDL_GetKeyName(int key);
void SDL_ShowCursor(int toggle);
void SDL_Delay(Uint32 ms);
Uint32 SDL_GetTicks(void);

void SDL_WM_SetCaption(const char *title, const char *icon);
void SDL_GL_SwapBuffers(void);
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask);
int SDL_ShowSimpleMessageBox(Uint32 flags, const char *title,
                             const char *message, void *window);
void SDL_ClearError(void);

/* Joystick: nur Stubs (Engine prueft) */
typedef struct SDL_Joystick SDL_Joystick;
int SDL_NumJoysticks(void);
SDL_Joystick *SDL_JoystickOpen(int index);
int SDL_JoystickNumButtons(SDL_Joystick *j);
int SDL_JoystickNumAxes(SDL_Joystick *j);

#define SDL_MESSAGEBOX_WARNING 0

#ifdef __cplusplus
}
#endif

#endif /* MINI_SDL_H */
