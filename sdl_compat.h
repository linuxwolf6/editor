#ifndef SDL_COMPAT_H
#define SDL_COMPAT_H

#include <SDL.h>

extern SDL_Window *sdlWindow;
extern SDL_GLContext sdlGlContext;

typedef SDL_Keycode SDLKey;
typedef SDL_Keymod SDLMod;

// Names retained by the editor's shortcut table from SDL 1.2.
#define SDLK_LAST ((SDL_Keycode)SDL_NUM_SCANCODES)
#define SDLK_SCROLLOCK SDLK_SCROLLLOCK
#define SDLK_PRINT SDLK_PRINTSCREEN
#define SDLK_LMETA SDLK_LGUI
#define SDLK_RMETA SDLK_RGUI
#define SDLK_LSUPER SDLK_LGUI
#define SDLK_RSUPER SDLK_RGUI
#define SDLK_NUMLOCK SDLK_NUMLOCKCLEAR
#define SDLK_KP0 SDLK_KP_0
#define SDLK_KP1 SDLK_KP_1
#define SDLK_KP2 SDLK_KP_2
#define SDLK_KP3 SDLK_KP_3
#define SDLK_KP4 SDLK_KP_4
#define SDLK_KP5 SDLK_KP_5
#define SDLK_KP6 SDLK_KP_6
#define SDLK_KP7 SDLK_KP_7
#define SDLK_KP8 SDLK_KP_8
#define SDLK_KP9 SDLK_KP_9
#define SDLK_EURO ((SDL_Keycode)(SDLK_LAST + 100))
#define SDLK_COMPOSE ((SDL_Keycode)(SDLK_LAST + 101))
#define SDLK_BREAK ((SDL_Keycode)(SDLK_LAST + 102))

#endif
