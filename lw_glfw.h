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

#ifndef LWLIB_GLFW_H
#define LWLIB_GLFW_H

#include <SDL.h>

namespace lwlib
{
	namespace Glfw
	{
		void createWindow(int w, int h);

		void destroyWindow(void);

		void swapBuffers(void);

		void pollEvents();

		bool nextEvent(SDL_Event &sdlEvent);

		void getCursorPos(int &xpos, int &ypos);

		void getWindowSize(int &width, int &height);

		void setCursorPos(int xpos, int ypos);

		void disableCursor(void);

		void enableCursor(void);

		int getMouseButtons(void);
	}
}

#endif
