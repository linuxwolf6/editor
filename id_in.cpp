//
//	ID Engine
//	ID_IN.c - Input Manager
//	v1.0d1
//	By Jason Blochowiak
//

//
//	This module handles dealing with the various input devices
//
//	Depends on: Memory Mgr (for demo recording), Sound Mgr (for timing stuff),
//				User Mgr (for command line parms)
//
//	Globals:
//		LastScan - The keyboard scan code of the last key pressed
//		LastASCII - The ASCII value of the last key pressed
//	DEBUG - there are more globals
//

#include "lw_glfw.h"
#include "wl_def.h"
#include "lw_session.h"


/*
=============================================================================

					GLOBAL VARIABLES

=============================================================================
*/


//
// configuration variables
//
boolean MousePresent;
boolean forcegrabmouse;


// 	Global variables
volatile boolean    Keyboard[SDL_NUM_SCANCODES];
volatile boolean	Paused;
volatile char		LastASCII;
volatile ScanCode	LastScan;
volatile boolean    MouseWheel[2];

//KeyboardDef	KbdDefs = {0x1d,0x38,0x47,0x48,0x49,0x4b,0x4d,0x4f,0x50,0x51};
static KeyboardDef KbdDefs = {
    sc_Control,             // button0
    sc_Alt,                 // button1
    sc_Home,                // upleft
    sc_UpArrow,             // up
    sc_PgUp,                // upright
    sc_LeftArrow,           // left
    sc_RightArrow,          // right
    sc_End,                 // downleft
    sc_DownArrow,           // down
    sc_PgDn                 // downright
};

static SDL_Joystick *Joystick;
int JoyNumButtons;
static int JoyNumHats;

static bool GrabInput = false;

/*
=============================================================================

					LOCAL VARIABLES

=============================================================================
*/
byte        ASCIINames[] =		// Unshifted ASCII for scan codes       // TODO: keypad
{
//	 0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,8  ,9  ,0  ,0  ,0  ,13 ,0  ,0  ,	// 0
    0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,27 ,0  ,0  ,0  ,	// 1
	' ',0  ,0  ,0  ,0  ,0  ,0  ,39 ,0  ,0  ,'*','+',',','-','.','/',	// 2
	'0','1','2','3','4','5','6','7','8','9',0  ,';',0  ,'=',0  ,0  ,	// 3
	'`','a','b','c','d','e','f','g','h','i','j','k','l','m','n','o',	// 4
	'p','q','r','s','t','u','v','w','x','y','z','[',92 ,']',0  ,0  ,	// 5
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 6
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0		// 7
};
byte ShiftNames[] =		// Shifted ASCII for scan codes
{
//	 0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,8  ,9  ,0  ,0  ,0  ,13 ,0  ,0  ,	// 0
    0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,27 ,0  ,0  ,0  ,	// 1
	' ',0  ,0  ,0  ,0  ,0  ,0  ,34 ,0  ,0  ,'*','+','<','_','>','?',	// 2
	')','!','@','#','$','%','^','&','*','(',0  ,':',0  ,'+',0  ,0  ,	// 3
	'~','A','B','C','D','E','F','G','H','I','J','K','L','M','N','O',	// 4
	'P','Q','R','S','T','U','V','W','X','Y','Z','{','|','}',0  ,0  ,	// 5
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 6
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0		// 7
};
byte SpecialNames[] =	// ASCII for 0xe0 prefixed codes
{
//	 0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 0
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,13 ,0  ,0  ,0  ,	// 1
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 2
	0  ,0  ,0  ,0  ,0  ,'/',0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 3
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 4
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 5
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,	// 6
	0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0  ,0   	// 7
};


static	boolean		IN_Started;

static	Direction	DirTable[] =		// Quick lookup for total direction
{
    dir_NorthWest,	dir_North,	dir_NorthEast,
    dir_West,		dir_None,	dir_East,
    dir_SouthWest,	dir_South,	dir_SouthEast
};


///////////////////////////////////////////////////////////////////////////
//
//	INL_GetMouseButtons() - Gets the status of the mouse buttons from the
//		mouse driver
//
///////////////////////////////////////////////////////////////////////////
static int
INL_GetMouseButtons(void)
{
#ifdef USE_GLFW
    int buttons = lwlib::Glfw::getMouseButtons();
#else
    int buttons = SDL_GetMouseState(NULL, NULL);
#endif
    int middlePressed = buttons & SDL_BUTTON(SDL_BUTTON_MIDDLE);
    int rightPressed = buttons & SDL_BUTTON(SDL_BUTTON_RIGHT);
    buttons &= ~(SDL_BUTTON(SDL_BUTTON_MIDDLE) | SDL_BUTTON(SDL_BUTTON_RIGHT));
    if(middlePressed) buttons |= 1 << 2;
    if(rightPressed) buttons |= 1 << 1;

    buttons &= ~(1 << 3);
    if (MouseWheel[0])
    {
        buttons |= 1 << 3;
        MouseWheel[0] = false;
    }

    buttons &= ~(1 << 4);
    if (MouseWheel[1])
    {
        buttons |= 1 << 4;
        MouseWheel[1] = false;
    }

    return buttons;
}

#ifndef _WIN32
///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyDelta() - Returns the relative movement of the specified
//		joystick (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyDelta(int *dx,int *dy)
{
    if(!Joystick)
    {
        *dx = *dy = 0;
        return;
    }

    SDL_JoystickUpdate();
#ifdef _arch_dreamcast
    int x = 0;
    int y = 0;
#else
    int x = SDL_JoystickGetAxis(Joystick, 0) >> 8;
    int y = SDL_JoystickGetAxis(Joystick, 1) >> 8;
#endif

    if(param_joystickhat != -1)
    {
        uint8_t hatState = SDL_JoystickGetHat(Joystick, param_joystickhat);
        if(hatState & SDL_HAT_RIGHT)
            x += 127;
        else if(hatState & SDL_HAT_LEFT)
            x -= 127;
        if(hatState & SDL_HAT_DOWN)
            y += 127;
        else if(hatState & SDL_HAT_UP)
            y -= 127;

        if(x < -128) x = -128;
        else if(x > 127) x = 127;

        if(y < -128) y = -128;
        else if(y > 127) y = 127;
    }

    *dx = x;
    *dy = y;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyFineDelta() - Returns the relative movement of the specified
//		joystick without dividing the results by 256 (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyFineDelta(int *dx, int *dy)
{
    if(!Joystick)
    {
        *dx = 0;
        *dy = 0;
        return;
    }

    SDL_JoystickUpdate();
    int x = SDL_JoystickGetAxis(Joystick, 0);
    int y = SDL_JoystickGetAxis(Joystick, 1);

    if(x < -128) x = -128;
    else if(x > 127) x = 127;

    if(y < -128) y = -128;
    else if(y > 127) y = 127;

    *dx = x;
    *dy = y;
}

/*
===================
=
= IN_JoyButtons
=
===================
*/

int IN_JoyButtons()
{
    if(!Joystick) return 0;

    SDL_JoystickUpdate();

    int res = 0;
    for(int i = 0; i < JoyNumButtons && i < 32; i++)
        res |= SDL_JoystickGetButton(Joystick, i) << i;
    return res;
}

boolean IN_JoyPresent()
{
    return Joystick != NULL;
}
#endif

static ScanCode IN_MapKey(SDL_Scancode key)
{
    switch (key)
    {
        case SDL_SCANCODE_KP_ENTER: return sc_Return;
        case SDL_SCANCODE_RSHIFT: return sc_LShift;
        case SDL_SCANCODE_RALT: return sc_Alt;
        case SDL_SCANCODE_RCTRL: return sc_Control;
        case SDL_SCANCODE_KP_2:
        case SDL_SCANCODE_KP_4:
        case SDL_SCANCODE_KP_6:
        case SDL_SCANCODE_KP_8:
            if ((SDL_GetModState() & KMOD_NUM) == 0)
            {
                switch (key)
                {
                    case SDL_SCANCODE_KP_2: return sc_DownArrow;
                    case SDL_SCANCODE_KP_4: return sc_LeftArrow;
                    case SDL_SCANCODE_KP_6: return sc_RightArrow;
                    case SDL_SCANCODE_KP_8: return sc_UpArrow;
                    default: break;
                }
            }
            break;
        default:
            break;
    }
    return (ScanCode)key;
}

void IN_ProcessEvent(SDL_Event *event)
{
    switch (event->type)
    {
        case SDL_QUIT:
            Quit(NULL);
            break;

        case SDL_KEYDOWN:
            LastScan = IN_MapKey(event->key.keysym.scancode);
            if (LastScan > sc_None && LastScan < sc_Last)
                Keyboard[LastScan] = 1;
            break;

        case SDL_KEYUP:
        {
            ScanCode key = IN_MapKey(event->key.keysym.scancode);
            if (key > sc_None && key < sc_Last)
                Keyboard[key] = 0;
            break;
        }

#ifdef GP2X
        case SDL_JOYBUTTONDOWN:
            GP2X_ButtonDown(event->jbutton.button);
            break;

        case SDL_JOYBUTTONUP:
            GP2X_ButtonUp(event->jbutton.button);
            break;
#endif

        case SDL_MOUSEWHEEL:
            if (event->wheel.y > 0)
                MouseWheel[0] = true;
            else if (event->wheel.y < 0)
                MouseWheel[1] = true;
            break;
    }
}

static void processEvent(SDL_Event *event)
{
#ifndef USE_GLFW
    lwlib::Session::input(*event);
#endif
    IN_ProcessEvent(event);
}

void IN_WaitAndProcessEvents()
{
    SDL_Event event;
    if(!SDL_WaitEvent(&event)) return;
    do
    {
        processEvent(&event);
    }
    while(SDL_PollEvent(&event));
}

#ifndef USE_GLFW
namespace SdlMediaFw
{
    void IN_ProcessEvents();
}

void SdlMediaFw::IN_ProcessEvents()
{
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        processEvent(&event);
    }
}
#endif

#ifdef USE_GLFW
namespace GlfwMediaFw
{
    void IN_ProcessEvents();
}

void GlfwMediaFw::IN_ProcessEvents()
{
    lwlib::Glfw::pollEvents();

    SDL_Event event;

    while (lwlib::Glfw::nextEvent(event))
    {
        processEvent(&event);
    }
}
#endif

void IN_ProcessEvents()
{
#ifdef USE_GLFW
    GlfwMediaFw::IN_ProcessEvents();
#else
    SdlMediaFw::IN_ProcessEvents();
#endif
    lwlib::Session::sampleMousePosition();
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_Startup() - Starts up the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Startup(void)
{
	if (IN_Started)
		return;

    IN_ClearKeysDown();

#ifndef _WIN32
    if(param_joystickindex >= 0 && param_joystickindex < SDL_NumJoysticks())
    {
        Joystick = SDL_JoystickOpen(param_joystickindex);
        if(Joystick)
        {
            JoyNumButtons = SDL_JoystickNumButtons(Joystick);
            if(JoyNumButtons > 32) JoyNumButtons = 32;      // only up to 32 buttons are supported
            JoyNumHats = SDL_JoystickNumHats(Joystick);
            if(param_joystickhat < -1 || param_joystickhat >= JoyNumHats)
                Quit("The joystickhat param must be between 0 and %i!", JoyNumHats - 1);
        }
    }
#endif

#if defined(USE_IMGUI) && !defined(USE_GLFW)
    SDL_EventState(SDL_MOUSEMOTION, SDL_ENABLE);
#else
    SDL_EventState(SDL_MOUSEMOTION, SDL_IGNORE);
#endif

    if(fullscreen || forcegrabmouse)
    {
        GrabInput = true;
#ifndef USE_GLFW
        SDL_SetWindowGrab(sdlWindow, SDL_TRUE);
        SDL_SetRelativeMouseMode(SDL_TRUE);
#endif
    }

    // I didn't find a way to ask libSDL whether a mouse is present, yet...
#if defined(GP2X)
    MousePresent = false;
#elif defined(_arch_dreamcast)
    MousePresent = DC_MousePresent();
#else
    MousePresent = true;
#endif

    IN_Started = true;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Shutdown() - Shuts down the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Shutdown(void)
{
	if (!IN_Started)
		return;

#ifndef _WIN32
	if(Joystick)
		SDL_JoystickClose(Joystick);
#endif

	IN_Started = false;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_ClearKeysDown() - Clears the keyboard array
//
///////////////////////////////////////////////////////////////////////////
void
IN_ClearKeysDown(void)
{
	LastScan = sc_None;
	LastASCII = key_None;
	memset ((void *) Keyboard,0,sizeof(Keyboard));
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_ReadControl() - Reads the device associated with the specified
//		player and fills in the control info struct
//
///////////////////////////////////////////////////////////////////////////
void
IN_ReadControl(int player,ControlInfo *info)
{
	word		buttons;
	int			dx,dy;
	Motion		mx,my;

	dx = dy = 0;
	mx = my = motion_None;
	buttons = 0;

	IN_ProcessEvents();

    if (Keyboard[KbdDefs.upleft])
        mx = motion_Left,my = motion_Up;
    else if (Keyboard[KbdDefs.upright])
        mx = motion_Right,my = motion_Up;
    else if (Keyboard[KbdDefs.downleft])
        mx = motion_Left,my = motion_Down;
    else if (Keyboard[KbdDefs.downright])
        mx = motion_Right,my = motion_Down;

    if (Keyboard[KbdDefs.up])
        my = motion_Up;
    else if (Keyboard[KbdDefs.down])
        my = motion_Down;

    if (Keyboard[KbdDefs.left])
        mx = motion_Left;
    else if (Keyboard[KbdDefs.right])
        mx = motion_Right;

    if (Keyboard[KbdDefs.button0]) {
        buttons += 1 << 0;
    }
    if (Keyboard[KbdDefs.button1]) {
        buttons += 1 << 1;
    }

	dx = mx * 127;
	dy = my * 127;

	info->x = dx;
	info->xaxis = mx;
	info->y = dy;
	info->yaxis = my;
	info->button0 = (buttons & (1 << 0)) != 0;
	info->button1 = (buttons & (1 << 1)) != 0;
	info->button2 = (buttons & (1 << 2)) != 0;
	info->button3 = (buttons & (1 << 3)) != 0;
	info->dir = DirTable[((my + 1) * 3) + (mx + 1)];
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForKey() - Waits for a scan code, then clears LastScan and
//		returns the scan code
//
///////////////////////////////////////////////////////////////////////////
ScanCode
IN_WaitForKey(void)
{
	ScanCode	result;

	while ((result = LastScan)==0)
		IN_WaitAndProcessEvents();
	LastScan = 0;
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForASCII() - Waits for an ASCII char, then clears LastASCII and
//		returns the ASCII value
//
///////////////////////////////////////////////////////////////////////////
char
IN_WaitForASCII(void)
{
	char		result;

	while ((result = LastASCII)==0)
		IN_WaitAndProcessEvents();
	LastASCII = '\0';
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Ack() - waits for a button or key press.  If a button is down, upon
// calling, it must be released for it to be recognized
//
///////////////////////////////////////////////////////////////////////////

boolean	btnstate[NUMBUTTONS];

void IN_StartAck(void)
{
    IN_ProcessEvents();
//
// get initial state of everything
//
	IN_ClearKeysDown();
	memset(btnstate, 0, sizeof(btnstate));

    int buttons;
#ifndef _WIN32
	buttons = IN_JoyButtons() << 4;
#endif

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
		if(buttons & 1)
			btnstate[i] = true;
}


boolean IN_CheckAck (void)
{
    IN_ProcessEvents();
//
// see if something has been pressed
//
	if(LastScan)
		return true;

	int buttons;
#ifndef _WIN32
    buttons = IN_JoyButtons() << 4;
#endif

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
	{
		if(buttons & 1)
		{
			if(!btnstate[i])
            {
                // Wait until button has been released
                do
                {
                    IN_WaitAndProcessEvents();
                    buttons = 0;
#ifndef _WIN32
                    buttons = IN_JoyButtons() << 4;
#endif

                    if(MousePresent)
                        buttons |= IN_MouseButtons();
                }
                while(buttons & (1 << i));

				return true;
            }
		}
		else
			btnstate[i] = false;
	}

	return false;
}


void IN_Ack (void)
{
	IN_StartAck ();

    do
    {
        IN_WaitAndProcessEvents();
    }
	while(!IN_CheckAck ());
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_UserInput() - Waits for the specified delay time (in ticks) or the
//		user pressing a key or a mouse button. If the clear flag is set, it
//		then either clears the key or waits for the user to let the mouse
//		button up.
//
///////////////////////////////////////////////////////////////////////////
boolean IN_UserInput(longword delay)
{
	longword	lasttime;

	lasttime = GetTimeCount();
	IN_StartAck ();
	do
	{
        IN_ProcessEvents();
        if (IN_CheckAck())
          return true;
        SDL_Delay(5);
	} while (GetTimeCount() - lasttime < delay);
	return(false);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_DebugUserInput() - Waits until key is received or timeout. If
//	a key is held, returns same event at a constant rate.
//
///////////////////////////////////////////////////////////////////////////
ScanCode IN_DebugUserInput(uint32_t ms)
{
    SDL_Event event;
    uint32_t waitTimer;
    ScanCode retCode = sc_None;
    static ScanCode pressedKey = sc_None;
    static uint32_t pressedTimer = 0;

    waitTimer = SDL_GetTicks();
    while ((ms == 0 || SDL_GetTicks() < waitTimer + ms) && retCode == sc_None)
    {
        if (SDL_PollEvent(&event))
        {
            processEvent(&event);
            if (LastScan > sc_None && LastScan < sc_Last && 
                Keyboard[LastScan] == 1)
            {
                if (pressedKey != sc_None && 
                    Keyboard[pressedKey] == 0)
                {
                    pressedKey = sc_None;
                    pressedTimer = 0;
                }
                pressedKey = LastScan;
                pressedTimer = SDL_GetTicks();
                retCode = pressedKey;
            }
        }
        else
        {
            SDL_Delay(5);
        }

        if (retCode == sc_None && LastScan > sc_None && 
            LastScan < sc_Last && Keyboard[LastScan] == 1 && 
            LastScan == pressedKey && 
            SDL_GetTicks() >= pressedTimer + 100)
        {
            retCode = pressedKey;
            pressedTimer = SDL_GetTicks();
        }
    }

    return retCode;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitUserKey() - Waits until key is received. 
//
///////////////////////////////////////////////////////////////////////////
ScanCode IN_WaitUserKey()
{
    SDL_Event event;
    ScanCode retCode = sc_None;

    while (retCode == sc_None)
    {
        if (SDL_PollEvent(&event))
        {
            processEvent(&event);
            if (LastScan > sc_None && LastScan < sc_Last && 
                Keyboard[LastScan] == 1)
            {
                retCode = LastScan;
            }
            else if (event.type == SDL_MOUSEBUTTONDOWN)
            {
                retCode = sc_Mouse + 
                    (event.button.button - SDL_BUTTON_LEFT);
                if (retCode == sc_MouseRight)
                {
                    retCode = sc_MouseMiddle;
                }
                else if (retCode == sc_MouseMiddle)
                {
                    retCode = sc_MouseRight;
                }
            }
        }
        else
        {
            SDL_Delay(5);
        }
    }

    if (retCode >= 0 && retCode < sc_Last)
    {
        Keyboard[retCode] = sc_None;
    }

    return retCode;
}


//===========================================================================

/*
===================
=
= IN_MouseButtons
=
===================
*/
int IN_MouseButtons (void)
{
	if (MousePresent)
		return INL_GetMouseButtons();
	else
		return 0;
}

bool IN_IsInputGrabbed()
{
    return GrabInput;
}

void IN_CenterMouse()
{
#ifdef USE_GLFW
    lwlib::Glfw::setCursorPos(screenWidth / 2, screenHeight / 2);
#else
    SDL_WarpMouseInWindow(sdlWindow, screenWidth / 2, screenHeight / 2);
#endif
}
