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

#include <iostream>
#include <sstream>
#include <tuple>
#include "lw_resourcelib.h"
#include "uwefdoc.h"
#include "wl_def.h"
using namespace lwlib;
using namespace ResourceLib;

ResourceInfoMan::ResourceInfoMan(const UwefDoc::Document &uwefDoc)
{
	addNativeToIndex(uwefDoc.nativeSprites, Record::sprite);
	addNativeToIndex(uwefDoc.nativeTextures, Record::texture);
	addExtToIndex(uwefDoc.extSpritePath, uwefDoc.extSprites, Record::sprite);
	addExtToIndex(uwefDoc.extTexturePath, uwefDoc.extTextures, Record::texture);
}

void ResourceInfoMan::addNativeToIndex(const std::vector<std::string> &names, Record::Type type)
{
	int nativeInd = 0;

	typedef std::vector<std::string> Vec;
	for (Vec::const_iterator it = names.begin(); it != names.end(); ++it)
	{
		Record &rec = m[*it];
		rec.nativeInd = nativeInd++;
		rec.type = type;
		rec.path.clear();
	}
}

void ResourceInfoMan::addExtToIndex(std::string path, const std::vector<std::string> &names, Record::Type type)
{
	typedef std::vector<std::string> Vec;
	for (Vec::const_iterator it = names.begin(); it != names.end(); ++it)
	{
		Record &rec = m[*it];
		rec.path = path + *it;
		rec.type = type;
		rec.nativeInd = -1;
	}
}

bool ResourceInfoMan::get(std::string name, Record &rec) const
{
	if (m.find(name) != m.end())
	{
		rec = m.find(name)->second;
		return true;
	}
	return false;
}

ResourceMgr::ResourceMgr(ResourceInfoMan *infoman_) : infoman(infoman_)
{
}

Img_t ResourceMgr::getTexture(const std::string &name)
{
	lwlib::Img_t img = NULL;
	ResourceInfoMan::Record resourceInfo;

	typedef std::tuple<unsigned char, unsigned char, unsigned char> ColorTriple;
	auto toCol = [=](const std::string &name) -> ColorTriple {
		auto getCpt = [&](int ind) -> unsigned char
		{
			int cpt = 0;
			std::stringstream ss(name.substr(1 + (ind * 2), 2));
			ss >> std::hex >> cpt;
			return (unsigned char)lwlib::clip(cpt, 0, 255);
		};
		return std::make_tuple(getCpt(0), getCpt(1), getCpt(2));
	};

	if (name.length() > 0 && name[0] == '#')
	{
		if (m.find(name) == m.end())
		{
			const auto col = toCol(name);

			unsigned char *buf = (unsigned char *)lwlib_Calloc(3);
			buf[0] = std::get<0>(col);
			buf[1] = std::get<1>(col);
			buf[2] = std::get<2>(col); 
			img = new lwlib::Img();
			img->fromSource(buf, 1, 1, 3, 3, true, NULL);

			m[name] = img;
		}
		else
		{
			img = m[name];
		}
	}
	else if (infoman->get(name, resourceInfo))
	{
		if (m.find(name) == m.end())
		{
			if (resourceInfo.nativeInd == -1 && !resourceInfo.path.empty())
			{
				SDL_Surface *surf = SDL_LoadBMP(resourceInfo.path.c_str());
				if (surf != NULL)
				{
					if (surf->format && surf->format->BitsPerPixel == 8 &&
						surf->format->palette &&
						surf->format->palette->ncolors == 256 &&
						surf->format->palette->colors)
					{
						img = new lwlib::Img();
						img->fromSource((lwlib_Byte_t *)surf->pixels, surf->w, surf->h, 1,
							surf->pitch, false, surf->format->palette->colors);
						img->expandPalette(true);
					}
					SDL_FreeSurface(surf);
				}
			}
			else if (resourceInfo.nativeInd != -1 && resourceInfo.path.empty())
			{
				int tile;
				if (resourceInfo.type == ResourceInfoMan::Record::texture &&
					(tile = resourceInfo.nativeInd) < PMSpriteStart)
				{
					byte *source = (byte *)PM_GetPage(tile);
					img = new Img();
					img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
						TEXTURESIZE, false, gamepal);
				}
				else if (resourceInfo.type == ResourceInfoMan::Record::sprite &&
					(tile = resourceInfo.nativeInd) < (PMSoundStart - PMSpriteStart))
				{
					byte *source = lwlib_CallocMany(byte, TEXTURESIZE * TEXTURESIZE);
					PM_ShapeToImage(tile, source, 0xff);
					img = new Img();
					img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
						TEXTURESIZE, true, gamepal);
				}

				if (img != NULL)
				{
					img->transpose();
					img->expandPalette(true);
				}
			}

			m[name] = img;
		}
		else
		{
			img = m[name];
		}
	}

	if (!img)
		img = captionImg(name);
	
	return img;
}

Img_t ResourceMgr::getCaption(const std::string &text)
{
	return captionImg(text);
}

Img_t ResourceMgr::captionImg(const std::string &str)
{
	const std::string caption = str;
	Img_t img = NULL;

	std::map<std::string, Img_t> &m = captionM;
	if (m.find(caption) != m.end())
	{
		img = m[caption];
	}
	else
	{
		uint8_t *data = (uint8_t *)malloc(TEXTURESIZE *
			TEXTURESIZE);
		CHECKMALLOCRESULT(data);
		memset(data, 0xff, TEXTURESIZE * TEXTURESIZE);

		int yoff = 0;
		PM_RenderText(caption, data, yoff);

		img = new Img();
		img->fromSource(data, TEXTURESIZE, TEXTURESIZE, 1, 
			TEXTURESIZE, true, gamepal);
		img->expandPalette(true);

		m[caption] = img;
	}

	return img;
}

