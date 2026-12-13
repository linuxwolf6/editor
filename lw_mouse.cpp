/*************************************************************************
** Wolf3D Legacy
** Copyright (C) 2012 by LinuxWolf - Team RayCAST
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**************************************************************************
** LinuxWolf Library for Wolf3D Legacy
*************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include "lw_glfw.h"
#include "lw_mouse.h"
#include "sdl_compat.h"
#include "lw_timer.h"
#include "lw_vec.h"
using namespace lwlib;

lwlib_EnumStr(
	lwlib::Mouse_Button,
	"Left",
	"Middle",
	"Right",
);

lwlib_EnumStr(
	lwlib::Mouse_Event,
	"Down",
	"Pressed",
	"Released",
);

Mouse::Mouse(Point2i vidDims)
{
	lwlib_Zero(priv);

	priv.sensitivity = 15.0;
	priv.filter = true;
	priv.vidDims = vidDims;
}

Mouse::~Mouse()
{
	deactivate();
}

void Mouse::setIgnore(bool ignore)
{
	priv.ignore = ignore;
}

void Mouse::activate()
{
	if (!priv.active)
	{
#ifdef USE_GLFW
        //lwlib::Glfw::disableCursor();
        lwlib::Glfw::enableCursor();
#else
		//SDL_ShowCursor(SDL_DISABLE);
		SDL_ShowCursor(SDL_ENABLE);
#endif
		priv.active = true;
	}
}

void Mouse::deactivate()
{
	if (priv.active)
	{
#ifdef USE_GLFW
		lwlib::Glfw::enableCursor();
#else
		SDL_ShowCursor(SDL_ENABLE);
#endif
		priv.active = false;
	}
}

void Mouse::pollState()
{
	int buttonState;
	int sdlButtons;
	Point2i pos, mPos, mousePos, centerPos;

	if (!priv.active)
	{
		return;
	}

	centerPos = vec_divide(getActiveVidDims(), 2);

	if (!priv.stuck)
	{
#ifdef USE_GLFW
		if (!priv.ignore)
			lwlib::Glfw::setCursorPos(centerPos.v[0], centerPos.v[1]);
		lwlib::Glfw::getCursorPos(pos.v[0], pos.v[1]);
		sdlButtons = lwlib::Glfw::getMouseButtons();
#else
		if (!priv.ignore)
		  {
			SDL_WarpMouseInWindow(sdlWindow, lwlib_ExpandVector2(centerPos));
		  }
		sdlButtons = SDL_GetMouseState(&lwlib_X(pos), &lwlib_Y(pos));
		SDL_GetRelativeMouseState(&lwlib_X(pos), &lwlib_Y(pos));
#endif
		mPos = vec2i_zero();
        priv.isCentred = true;
		priv.stuck++;
	}
	else
	{
#ifdef USE_GLFW
        lwlib::Glfw::getCursorPos(pos.v[0], pos.v[1]);
        mPos = vec_sub(pos, centerPos);
        if (!priv.isCentred)
            mPos = vec2i_zero();
        if (priv.isCentred && !priv.ignore)
        {
            lwlib::Glfw::setCursorPos(centerPos.v[0], centerPos.v[1]);
        }
        sdlButtons = lwlib::Glfw::getMouseButtons();
#else
        SDL_GetRelativeMouseState(&lwlib_X(pos), &lwlib_Y(pos));
        sdlButtons = SDL_GetMouseState(&lwlib_X(pos), &lwlib_Y(pos));
        // for some reason mouse state is not at centre for a frame
        // after mouse is warped
        if (priv.pendingCentre)
        {
            priv.pendingCentre = false;
            pos = centerPos;
        }
		mPos = vec_sub(pos, centerPos);
        if (!priv.isCentred)
            mPos = vec2i_zero();
        if (priv.isCentred && !priv.ignore)
        {
				SDL_WarpMouseInWindow(sdlWindow, lwlib_ExpandVector2(centerPos));
        }
#endif
	}

	if (priv.filter)
	{
		mousePos = vec_divide(vec_add(mPos, priv.oldMPos), 2);
	}
	else
	{
		mousePos = mPos;
	}
	priv.oldMPos = mPos;

	if (priv.ignore)
	{
		priv.move = vec2i_zero();
	}
	else
	{
		priv.move = vec2f_int(
			vec_scale(vec2i_float(mousePos), priv.sensitivity)
			);
        priv.pos = pos;
	}

	if (priv.debugMove)
	{
		if (!vec_equal(mPos, vec2i_zero(), 0))
		{
			lwlib_String_t tmpStr[2];
			printf("%s -> %s\n", vec_to_string(tmpStr[0], "%d", mPos), 
				vec_to_string(tmpStr[1], "%d", priv.move));
		}
	}


	buttonState = 0;
	if (!priv.ignore)
	{
		if (sdlButtons & SDL_BUTTON(SDL_BUTTON_LEFT))
		{
			buttonState |= 0x01;
		}

		if (sdlButtons & SDL_BUTTON(SDL_BUTTON_MIDDLE))
		{
			buttonState |= 0x02;
		}

		if (sdlButtons & SDL_BUTTON(SDL_BUTTON_RIGHT))
		{
			buttonState |= 0x04;
		}
	}

	priv.newButtons = buttonState ^ priv.buttonState;
	priv.buttonState = buttonState;
}

void Mouse::addToEdit(Edit *edit)
{
	edit->addItem_bool("filter", &priv.filter);
	edit->addItem_double("sensitivity", &priv.sensitivity);
	edit->addItem_bool("debugMove", &priv.debugMove);
}

Point2i Mouse::getMove()
{
	return priv.move;
}

Point2i Mouse::getPos()
{
	return priv.pos;
}

void Mouse::centreCursorMode()
{
    Point2i centerPos;
    centerPos = vec_divide(getActiveVidDims(), 2);
#ifdef USE_GLFW
    lwlib::Glfw::setCursorPos(centerPos.v[0], centerPos.v[1]);
    priv.isCentred = true;
    lwlib::Glfw::disableCursor();
#else
	SDL_WarpMouseInWindow(sdlWindow, lwlib_ExpandVector2(centerPos));
    if (priv.debugMove)
    {
        printf("centred mouse\n");
    }
    priv.isCentred = priv.pendingCentre = true;
    SDL_ShowCursor(SDL_DISABLE);
#endif
}

void Mouse::freeCursorMode()
{
#ifdef USE_GLFW
    priv.isCentred = false;
    lwlib::Glfw::enableCursor();
#else
    priv.isCentred = false;
    SDL_ShowCursor(SDL_ENABLE);
#endif
}

void Mouse::updateFrame()
{
#ifdef USE_IMGUI
	setActiveFlagState(Mouse_ActiveFlag::EditMode, true);
	#else
	if (priv.edit->isActive())
	{
		setActiveFlagState(Mouse_ActiveFlag::EditMode, false);
	}
	else
	{
		setActiveFlagState(Mouse_ActiveFlag::EditMode, true);
	}
#endif
}

void Mouse::setEdit(Edit *edit)
{
	priv.edit = edit;
}

bool Mouse::checkButtonStatus(Mouse_Button::e button, 
	Mouse_Event::e event)
{
	bool status;
	int btnMask;

	if (priv.ignoreMButtons)
	{
		const std::vector<Mouse_Button::e> &v = *(priv.ignoreMButtons);
		if (std::find(v.begin(), v.end(), button) != v.end())
			return false;
	}

	btnMask = (1 << (int)button);
	status = false;

	switch (event)
	{
	case Mouse_Event::Down:
		status = (priv.buttonState & btnMask) != 0;
		break;
	case Mouse_Event::Pressed:
		status = (priv.newButtons & btnMask) != 0 && 
			(priv.buttonState & btnMask) != 0;
		break;
	case Mouse_Event::Released:
		status = (priv.newButtons & btnMask) != 0 && 
			(priv.buttonState & btnMask) == 0;
		break;
	default:
		break;
	}

	return status;
}

void Mouse::setActiveFlagState(Mouse_ActiveFlag::e activeFlag, bool state)
{
	int old;

	old = priv.activeStatus;
	lwlib_SetBitLValue(priv.activeStatus, activeFlag, state);

	if (priv.activeStatus == old)
	{
		return;
	}

	if (priv.activeStatus == (1 << (int)Mouse_ActiveFlag::Max) - 1)
	{
		activate();
	}
	else
	{
		deactivate();
	}
}

void Mouse::setIgnoreMButtons(std::vector<Mouse_Button::e> *ignoreMButtons)
{
	priv.ignoreMButtons = ignoreMButtons;
}

lwlib::Point2i Mouse::getActiveVidDims() const
{
    auto vidDims = priv.vidDims;
#ifdef USE_GLFW
    lwlib::Glfw::getWindowSize(vidDims.v[0], vidDims.v[1]);
#else
    if (sdlWindow)
        SDL_GetWindowSize(sdlWindow, &vidDims.v[0], &vidDims.v[1]);
#endif
    if (vidDims.v[0] <= 0 || vidDims.v[1] <= 0)
        vidDims = priv.vidDims;
    if (priv.halfVidWidthMode)
    {
        vidDims.v[0] /= 2;
    }
    return vidDims;
}
