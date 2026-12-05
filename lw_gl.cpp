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

#include "version.h"

#ifdef USE_GLFW
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#else
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glext.h>
#endif
#include "lw_glfw.h"
#include "lw_gl.h"
#include "lw_imgui.h"
#include "lw_img.h"
using namespace lwlib;

SDL_Window *sdlWindow = NULL;
SDL_GLContext sdlGlContext = NULL;
extern SDL_Surface *screenSurf;

namespace lwlib
{
	static int Gl_LoadTexture(uint8_t *texData, int texWidth, 
		int texHeight, int texBpp, bool mipmap, bool clamp)
	{
		int sw, sh;
		uint8_t *upData;
		GLuint glTex;
		GLint maxTexSize;

		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);

		glGenTextures(1, &glTex);
		glBindTexture(GL_TEXTURE_2D, glTex);

		// set texture parameters
		if (!mipmap)
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, 
				GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
				GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
				GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
				GL_CLAMP_TO_EDGE);
		}
		else
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, 
				(mipmap ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR));
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
				clamp ? GL_CLAMP_TO_EDGE : GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
				clamp ? GL_CLAMP_TO_EDGE : GL_REPEAT);
		}

		// scaled size, should be a power of 2, not greater then maxTexSize
		for (sw = 1; sw < texWidth; sw <<= 1);
		for (sh = 1; sh < texHeight; sh <<= 1);
		sw = std::min(sw, maxTexSize);
		sh = std::min(sh, maxTexSize);

		upData = lwlib_CallocMany(uint8_t, sw * sh * texBpp);
		if (sw != texWidth || sh != texHeight)
		{
			Img::resample(upData, sw, sh, texData, texWidth,
				texHeight, texBpp);
		}
		else
		{
			memcpy(upData, texData, sw * sh * texBpp);
		}

		// uploading base image
		glTexImage2D(GL_TEXTURE_2D, 0, texBpp, sw, sh, 0,
			texBpp == 4 ? GL_RGBA : GL_RGB, GL_UNSIGNED_BYTE,
			upData);
		// uploading mipmaps if required
		if (mipmap)
		{
			int level = 0;

			while (Img::mipMap(upData, &sw, &sh, texBpp))
			{
				++level;
				glTexImage2D(GL_TEXTURE_2D, level, texBpp, sw, sh, 0,
					texBpp == 4 ? GL_RGBA : GL_RGB,
					GL_UNSIGNED_BYTE, upData);
			}
		}
		free(upData);

		return glTex;
	}
}

Gl::Gl()
{
	lwlib_Zero(priv);
}

Gl::~Gl()
{
	for (int i = 0; (size_t)i < vec_size(priv.texIdSeq); i++)
	{
		GLuint texId = vec_at(priv.texIdSeq, i);
		glDeleteTextures(1, &texId);
	}
	vec_free(priv.texIdSeq, GLuint);
}

void Gl::setVideoMode(Gl_Screen_t *screen)
{
#ifndef USE_GLFW
	SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	Uint32 flags = SDL_WINDOW_OPENGL;
	if (screen->fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN;
	sdlWindow = SDL_CreateWindow("Eisen Edit", SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED, screen->width, screen->height, flags);
	if (!sdlWindow)
	{
		printf("Unable to create window: %s\n", SDL_GetError());
		exit(1);
		return;
	}
	sdlGlContext = SDL_GL_CreateContext(sdlWindow);
	if (!sdlGlContext || SDL_GL_MakeCurrent(sdlWindow, sdlGlContext) < 0)
	{
		printf("Unable to create OpenGL context: %s\n", SDL_GetError());
		exit(1);
		return;
	}
	Imgui::init(sdlWindow, sdlGlContext);
#endif

	screen->screenSurf = SDL_CreateRGBSurfaceWithFormat(0, screen->width,
		screen->height, 32, SDL_PIXELFORMAT_RGBA32);
	if (!screen->screenSurf)
	{
		printf("Unable to create screen surface: %s\n", SDL_GetError());
		exit(1);
	}
	screen->isDoubleBuffered = true;
	priv.screenWidth = screen->width;
	priv.screenHeight = screen->height;
	priv.isDoubleBuffered = true;
}

void Gl::init()
{
	/* viewport */
	glViewport(0, 0, priv.screenWidth, priv.screenHeight);
	glScissor(0, 0, priv.screenWidth, priv.screenHeight);

	/* set matrixes for 2D display */
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, priv.screenWidth, priv.screenHeight, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	/* Misc Init */
	glClearColor(0.35, 0.35, 0.35, 0);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DITHER);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_BLEND);
	glPolygonMode(GL_FRONT, GL_FILL);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glCullFace(GL_BACK);

	/* Funcs Init */
	glDepthFunc(GL_LEQUAL);	
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glAlphaFunc(GL_GREATER, 0.0);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	/* Hints */
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	glHint(GL_FOG_HINT, GL_NICEST);

	/* clear buffers */
	glClear(GL_COLOR_BUFFER_BIT);
}

void Gl::clearScreen()
{
	glClear(GL_COLOR_BUFFER_BIT);
}

void Gl::updateScreen()
{
#ifdef USE_GLFW
	Glfw::swapBuffers();
#else
	if (sdlWindow)
		SDL_GL_SwapWindow(sdlWindow);
#endif
}

void VL_UpdateScreen(void)
{
	if (!screenSurf || !screenSurf->pixels)
		return;

	glPushAttrib(GL_PIXEL_MODE_BIT | GL_VIEWPORT_BIT);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, screenSurf->w, screenSurf->h, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	glViewport(0, 0, screenSurf->w, screenSurf->h);
	GLint oldUnpackAlignment, oldUnpackRowLength;
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &oldUnpackAlignment);
	glGetIntegerv(GL_UNPACK_ROW_LENGTH, &oldUnpackRowLength);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, screenSurf->pitch / 4);
	glPixelZoom(1.0f, -1.0f);
	glRasterPos2i(0, 0);
	glDrawPixels(screenSurf->w, screenSurf->h, GL_RGBA, GL_UNSIGNED_BYTE,
		screenSurf->pixels);
	glPixelZoom(1.0f, 1.0f);
	glPixelStorei(GL_UNPACK_ALIGNMENT, oldUnpackAlignment);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, oldUnpackRowLength);
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glPopAttrib();

#ifdef USE_GLFW
	lwlib::Glfw::swapBuffers();
#else
	if (sdlWindow)
		SDL_GL_SwapWindow(sdlWindow);
#endif
}

int Gl::uploadTex(lwlib_Byte_t *data, int w, int h, int bpp,
	SDL_Color *palette)
{
	int texId;

	texId = Gl_LoadTexture(data, w, h, bpp, false, true);
	vec_push(priv.texIdSeq, GLuint, texId);

	return texId;
}

void Gl::deleteTex(int texId)
{
	int i;

	assert(vec_size(priv.texIdSeq) > 0);

	for (i = 0; (size_t)i < vec_size(priv.texIdSeq); i++)
	{
		if (vec_at(priv.texIdSeq, i) == (size_t)texId)
		{
			break;
		}
	}

	assert((size_t)i != vec_size(priv.texIdSeq));
	vec_remove_unordered(priv.texIdSeq, i);

	glDeleteTextures(1, (GLuint *)&texId);
}

void Gl::lockScreen()
{
}

void Gl::unlockScreen()
{
}

void Gl::drawScaledImage(int texId, int ix, int iy, int iw, int ih, 
	int w, int h, int cx, int cy, int sw, int sh, bool transparent, 
	int triangle)
{

	struct
	{
		GLfloat xyz[3];
		GLfloat uv[2];
	} pts[4];
	GLfloat x1, x2, y1, y2;
	GLfloat u1, u2, v1, v2;

	x1 = (GLfloat)cx;
	x2 = (GLfloat)(cx + sw);
	y1 = (GLfloat)cy;
	y2 = (GLfloat)(cy + sh);
	u1 = (GLfloat)ix / w;
	u2 = (GLfloat)(ix + iw) / w;
	v1 = (GLfloat)iy / h;
	v2 = (GLfloat)(iy + ih) / h;

	pts[0].xyz[0] = x1;
	pts[0].xyz[1] = y1;
	pts[0].xyz[2] = 0;
	pts[0].uv[0] = u1;
	pts[0].uv[1] = v1;
	pts[1].xyz[0] = x2;
	pts[1].xyz[1] = y1;
	pts[1].xyz[2] = 0;
	pts[1].uv[0] = u2;
	pts[1].uv[1] = v1;
	pts[2].xyz[0] = x2;
	pts[2].xyz[1] = y2;
	pts[2].xyz[2] = 0;
	pts[2].uv[0] = u2;
	pts[2].uv[1] = v2;
	pts[3].xyz[0] = x1;
	pts[3].xyz[1] = y2;
	pts[3].xyz[2] = 0;
	pts[3].uv[0] = u1;
	pts[3].uv[1] = v2;

	if (transparent)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, texId);

	if (triangle == 0)
	{
		glBegin(GL_QUADS);
		glTexCoord2fv(pts[0].uv);
		glVertex3fv(pts[0].xyz);
		glTexCoord2fv(pts[1].uv);
		glVertex3fv(pts[1].xyz);
		glTexCoord2fv(pts[2].uv);
		glVertex3fv(pts[2].xyz);
		glTexCoord2fv(pts[3].uv);
		glVertex3fv(pts[3].xyz);
		glEnd();
	}
	else if (triangle == 1)
	{
		glBegin(GL_TRIANGLES);
		glTexCoord2fv(pts[0].uv);
		glVertex3fv(pts[0].xyz);
		glTexCoord2fv(pts[1].uv);
		glVertex3fv(pts[1].xyz);
		glTexCoord2fv(pts[2].uv);
		glVertex3fv(pts[2].xyz);
		glEnd();
	}
	else if (triangle == 2)
	{
		glBegin(GL_TRIANGLES);
		glTexCoord2fv(pts[0].uv);
		glVertex3fv(pts[0].xyz);
		glTexCoord2fv(pts[1].uv);
		glVertex3fv(pts[1].xyz);
		glTexCoord2fv(pts[3].uv);
		glVertex3fv(pts[3].xyz);
		glEnd();
	}
	else if (triangle == 3)
	{
		glBegin(GL_TRIANGLES);
		glTexCoord2fv(pts[0].uv);
		glVertex3fv(pts[0].xyz);
		glTexCoord2fv(pts[2].uv);
		glVertex3fv(pts[2].xyz);
		glTexCoord2fv(pts[3].uv);
		glVertex3fv(pts[3].xyz);
		glEnd();
	}
	else if (triangle == 4)
	{
		glBegin(GL_TRIANGLES);
		glTexCoord2fv(pts[1].uv);
		glVertex3fv(pts[1].xyz);
		glTexCoord2fv(pts[2].uv);
		glVertex3fv(pts[2].xyz);
		glTexCoord2fv(pts[3].uv);
		glVertex3fv(pts[3].xyz);
		glEnd();
	}

	glDisable(GL_TEXTURE_2D);

	if (transparent)
	{
		glDisable(GL_BLEND);
	}
}

void Gl::setCurColor(Point4b colorRgba)
{
	glColor4ubv(colorRgba.v);
}

void Gl::resetCurColor()
{
	setCurColor(vec4b(0xFF, 0xFF, 0xFF, 0xFF));
}

void Gl::drawBox(int x, int y, int w, int h, Point4b colorRgba,
	bool lines, int triangle)
{
	const bool transparent = (lwlib_W(colorRgba) != 255);

	if (lines)
	{
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	}

	if (transparent)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	setCurColor(colorRgba);

	if (triangle == 0)
	{
		glBegin(GL_QUADS);
		glVertex3f(x, y, 0);
		glVertex3f(x + w, y, 0);
		glVertex3f(x + w, y + h, 0);
		glVertex3f(x, y + h, 0);
		glEnd();
	}
	else if (triangle == 1)
	{
		glBegin(GL_TRIANGLES);
		glVertex3f(x, y, 0);
		glVertex3f(x + w, y, 0);
		glVertex3f(x + w, y + h, 0);
		glEnd();
	}
	else if (triangle == 2)
	{
		glBegin(GL_TRIANGLES);
		glVertex3f(x, y, 0);
		glVertex3f(x + w, y, 0);
		glVertex3f(x, y + h, 0);
		glEnd();
	}
	else if (triangle == 3)
	{
		glBegin(GL_TRIANGLES);
		glVertex3f(x, y, 0);
		glVertex3f(x + w, y + h, 0);
		glVertex3f(x, y + h, 0);
		glEnd();
	}
	else if (triangle == 4)
	{
		glBegin(GL_TRIANGLES);
		glVertex3f(x + w, y, 0);
		glVertex3f(x + w, y + h, 0);
		glVertex3f(x, y + h, 0);
		glEnd();
	}

	resetCurColor();

	if (transparent)
	{
		glDisable(GL_BLEND);
	}

	if (lines)
	{
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}
}

void Gl::drawBoxArrow(int x, int y, int w, int h, int r, 
	Point4b colorRgba, double dir)
{
	const bool transparent = (lwlib_W(colorRgba) != 255);

	if (transparent)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	setCurColor(colorRgba);

	glPushMatrix();
	glTranslatef(x, y, 0);
	glRotatef(-dir * 90.0, 0, 0, 1);
	glTranslatef(r, 0, 0);
	glScalef(w, h, 1);

	glBegin(GL_TRIANGLES);
	glVertex3f(0, -1, 0);
	glVertex3f(1, 0, 0);
	glVertex3f(0, 1, 0);
	glEnd();

	glPopMatrix();

	resetCurColor();

	if (transparent)
	{
		glDisable(GL_BLEND);
	}
}

void Gl::pushMatrix()
{
	glPushMatrix();
}

void Gl::popMatrix()
{
	glPopMatrix();
}

void Gl::translateMatrix(double tx, double ty, double tz)
{
	glTranslated(tx, ty, tz);
}

void Gl::drawLine(int x1, int y1, int x2, int y2, 
	Point4b colorRgba)
{
	const bool transparent = (lwlib_W(colorRgba) != 255);

	if (transparent)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	setCurColor(colorRgba);

	glBegin(GL_LINES);
	glVertex3f(x1, y1, 0);
	glVertex3f(x2, y2, 0);
	glEnd();

	resetCurColor();

	if (transparent)
	{
		glDisable(GL_BLEND);
	}
}

int Gl::getWidth()
{
	return priv.screenWidth;
}

int Gl::getHeight()
{
	return priv.screenHeight;
}

Point2i Gl::getDims()
{
	return vec2i(priv.screenWidth, priv.screenHeight);
}

void Gl::transferSurfPixels(SDL_Surface *surf, int x, int y)
{
	glRasterPos2i(x,y);
	glPixelZoom(1.0,-1.0);
	glDrawPixels(surf->w, surf->h, GL_RGBA, GL_UNSIGNED_BYTE, (GLbyte*)surf->pixels);
	//glFlush();
}

#if 0
void lwlib_GL_SaveBMP(SDL_Surface *surf, const char *fname)
{
	int i;
	int sw, sh;
	byte *grabPixels;
	int alloc;
	int pitch;

	sw = screenWidth;
	sh = screenHeight;
	pitch = screenPitch;

	grabAlloc = pitch * (sh + 1);
	grabPixels = (GLvoid *)malloc(grabAlloc);

	glReadPixels(0, 0, sw, sh, GL_RGBA, GL_UNSIGNED_BYTE, grabPixels);

	// flip image upside down
	for (i = 0; i < sh / 2; i++)
	{
		memcpy(&grabPixels[lwgl.grabAlloc - pitch],
			&grabPixels[i * pitch], pitch);
		memcpy(&grabPixels[i * pitch], &grabPixels[(sh - i - 1) * pitch],
			pitch);
		memcpy(&grabPixels[(sh - i - 1) * pitch], 
			&grabPixels[lwgl.grabAlloc - pitch], pitch);
	}

	surf = SDL_CreateRGBSurfaceFrom(lwgl.grabPixels, 
		sw, sh, 32, pitch, 
		lwgl.rmask, lwgl.gmask, lwgl.bmask, lwgl.amask);
	SaveBMPSDL(surf, fname);

	SDL_FreeSurface(surf);
}
#endif
