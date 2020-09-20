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

#ifndef LWLIB_GL_H
#define LWLIB_GL_H

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glext.h>
#endif
#include <SDL.h>
#include "lw_misc.h"
#include "lw_vec.h"

namespace lwlib
{
	typedef struct Gl_Screen_s
	{
		int width;
		int height;
		int bits;
		bool fullscreen;
		bool useDoubleBuffering;
		SDL_Surface *screenSurf;
		bool isDoubleBuffered;
	#ifndef SDL_TRUE_COLOR
		SDL_Color *palette;
	#endif
	} Gl_Screen_t;

	typedef vec_t(GLuint) Gl_TexIdSeq_t;

	class Gl
	{
		struct
		{
			Gl_TexIdSeq_t texIdSeq;
			int screenWidth;
			int screenHeight;
			int screenPitch;
			bool isDoubleBuffered;
		} priv;

	public:
		Gl();

		~Gl();

		void setVideoMode(Gl_Screen_t *screen);

		void init();

		void clearScreen();

		void updateScreen();

		int uploadTex(lwlib_Byte_t *data, int w, int h, int bpp);

		void deleteTex(int texId);

		void lockScreen();

		void unlockScreen();

		void drawScaledImage(int texId, int ix, int iy, int iw, int ih, 
			int w, int h, int cx, int cy, int sw, int sh, bool transparent);

		void setCurColor(Point4b colorRgba);

		void resetCurColor();

		void drawBox(int x, int y, int w, int h, Point4b colorRgba, 
			bool lines);

		void drawBox(Point2i p1, Point2i p2, Point4b colorRgba, bool lines)
		{
			drawBox(p1.v[0], p1.v[1], p2.v[0]-p1.v[0], p2.v[1]-p1.v[1], colorRgba, lines);
		}

		void drawBox(PointPair2i rect, Point4b colorRgba, bool lines)
		{
			return drawBox(rect.p[0], rect.p[1], colorRgba, lines);
		}

		void drawBoxArrow(int x, int y, int w, int h, int r, 
			Point4b colorRgba, double dir);

		void pushMatrix();

		void popMatrix();

		void translateMatrix(double tx, double ty, double tz);

		void drawLine(int x1, int y1, int x2, int y2,
			Point4b colorRgba);

		void drawLine(Point2i p1, Point2i p2, Point4b colorRgba);

		int getWidth();

		int getHeight();

		Point2i getDims();

		void transferSurfPixels(SDL_Surface *surf, int x, int y);

		void enableBlend();

		void disableBlend();

		void enableSaturate();

		void disableSaturate();

		void enableScissor(int x, int y, int w, int h);

		void disableScissor(void);
	};

#ifndef LWLIB_GL_PTRTYPE
#define LWLIB_GL_PTRTYPE
	typedef Gl *Gl_t;
#endif
}

#endif
