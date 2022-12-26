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
#include <png.h>
using namespace lwlib;
using namespace ResourceLib;

namespace LoadPng
{
int x, y;

int width, height;
png_byte color_type;
png_byte bit_depth;

png_structp png_ptr;
png_infop info_ptr;
int number_of_passes;
png_bytep * row_pointers;

void abort_(const char * s, ...)
{
	va_list args;
	va_start(args, s);
	vfprintf(stderr, s, args);
	fprintf(stderr, "\n");
	va_end(args);
	abort();
}

lwlib::Img_t read_png_file(const char* file_name)
{
	char header[8];    // 8 is the maximum size that can be checked

	/* open file and test for it being a png */
	FILE *fp = fopen(file_name, "rb");
	if (!fp)
	{
		return nullptr;
		//abort_("[read_png_file] File %s could not be opened for reading", file_name);
	}
	fread(header, 1, 8, fp);
	if (png_sig_cmp((png_bytep)header, 0, 8))
		abort_("[read_png_file] File %s is not recognized as a PNG file", file_name);


	/* initialize stuff */
	png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);

	if (!png_ptr)
		abort_("[read_png_file] png_create_read_struct failed");

	info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr)
		abort_("[read_png_file] png_create_info_struct failed");

	if (setjmp(png_jmpbuf(png_ptr)))
		abort_("[read_png_file] Error during init_io");

	png_init_io(png_ptr, fp);
	png_set_sig_bytes(png_ptr, 8);

	png_read_info(png_ptr, info_ptr);

	width = png_get_image_width(png_ptr, info_ptr);
	height = png_get_image_height(png_ptr, info_ptr);
	color_type = png_get_color_type(png_ptr, info_ptr);
	bit_depth = png_get_bit_depth(png_ptr, info_ptr);

	number_of_passes = png_set_interlace_handling(png_ptr);
	png_read_update_info(png_ptr, info_ptr);


	/* read file */
	if (setjmp(png_jmpbuf(png_ptr)))
		abort_("[read_png_file] Error during read_image");

	row_pointers = (png_bytep*) malloc(sizeof(png_bytep) * height);
	for (y=0; y<height; y++)
		row_pointers[y] = (png_byte*) malloc(png_get_rowbytes(png_ptr,info_ptr));

	png_read_image(png_ptr, row_pointers);

	fclose(fp);

	if (png_get_color_type(png_ptr, info_ptr) == PNG_COLOR_TYPE_PALETTE &&
			height == TEXTURESIZE && width == TEXTURESIZE)
	{
		byte *source = lwlib_CallocMany(byte, TEXTURESIZE * TEXTURESIZE);
		for (y=0; y<height; y++)
		{
			png_byte* row = row_pointers[y];
			for (x=0; x<width; x++) {
				png_byte* ptr = &(row[x]);
				// the pngs in astrostein use blue '1' for transparency
				source[x*TEXTURESIZE + y] = (ptr[0] == 0 ? 255 : ptr[0]);
			}
		}

		auto img = new Img();
		img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1, 
			TEXTURESIZE, true, gamepal);
		return img;
	}
	return nullptr;
}

} // namespace LoadPng

ResourceInfoMan::ResourceInfoMan(const UwefDoc::Document &uwefDoc) : runningResId(0)
{
	addNativeToIndex(uwefDoc.nativeSprites, Record::sprite);
	addNativeToIndex(uwefDoc.nativeTextures, Record::texture);
	addExtToIndex(uwefDoc.extSpritePath, uwefDoc.extSprites, Record::sprite);
	addExtToIndex(uwefDoc.extTexturePath, uwefDoc.extTextures, Record::texture);

	// populate oldNumToInfoMap
	for (const auto &actor : uwefDoc.actors)
	{
		if (actor.oldnum != 0)
		{
			auto oldnum = actor.oldnum;
			if (actor.rotations == 8)
			{
				if (actor.standSprite != UwefDoc::NULL_NAME)
				{
					for (int i = 0; i < 4; ++i)
					{
						oldNumToInfoMap.insert(std::begin(oldNumToInfoMap),
								{oldnum, {actor.standSprite,i,actor.name}});
						++oldnum;
					}
				}
				else
				{
					oldnum += 4;
				}
				if (actor.patrolSprite != UwefDoc::NULL_NAME)
				{
					for (int i = 0; i < 4; ++i)
					{
						oldNumToInfoMap.insert(std::begin(oldNumToInfoMap),
								{oldnum, {actor.patrolSprite,i,actor.name}});
						++oldnum;
					}
				}
			}
			else
			{
				oldNumToInfoMap.insert(std::begin(oldNumToInfoMap),
						{oldnum, {actor.standSprite,-1,actor.name}});
			}
		}
	}
}

void ResourceInfoMan::addNativeToIndex(const std::vector<std::string> &names, Record::Type type)
{
	int nativeInd = 0;

	typedef std::vector<std::string> Vec;
	for (Vec::const_iterator it = names.begin(); it != names.end(); ++it)
	{
		const auto resId = ++runningResId;
		resIdToNameMap[resId] = *it;
		Record &rec = m[*it];
		rec.nativeInd = nativeInd++;
		rec.type = type;
		rec.path.clear();
		rec.resId = resId;
	}
}

void ResourceInfoMan::addExtToIndex(std::string path, const std::vector<std::string> &names, Record::Type type)
{
	typedef std::vector<std::string> Vec;
	for (Vec::const_iterator it = names.begin(); it != names.end(); ++it)
	{
		const auto resId = ++runningResId;
		resIdToNameMap[resId] = *it;
		Record &rec = m[*it];
		rec.path = path + *it;
		rec.type = type;
		rec.nativeInd = -1;
		rec.resId = resId;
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

Img_t ResourceMgr::getTexture(const std::string &name, TexFormat::e texFormat)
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

	const auto key = std::make_pair(name, texFormat);

	if (name.length() > 0 && name[0] == '#')
	{
		if (m.find(key) == m.end())
		{
			const auto col = toCol(name);

			unsigned char *buf = (unsigned char *)lwlib_Calloc(3);
			buf[0] = std::get<0>(col);
			buf[1] = std::get<1>(col);
			buf[2] = std::get<2>(col); 
			img = new lwlib::Img();
			img->fromSource(buf, 1, 1, 3, 3, true, NULL);

			if (isPalettized(texFormat))
			{
				img->palettize(gamepal, false, 0xff);

				// palette img of constant colour is probably a floor/ceil texture
				// ..so make it big
				const int fulltexbytes = TEXTURESIZE*TEXTURESIZE;
				unsigned char *buf = (unsigned char *)lwlib_Calloc(fulltexbytes);
				memset(buf, img->getData()[0], fulltexbytes);
				lwlib::Img_t imgdim64 = new lwlib::Img();
				imgdim64->fromSource(buf, TEXTURESIZE, TEXTURESIZE, 1, TEXTURESIZE, true, NULL);

				delete img;
				img = imgdim64;
			}

			m[key] = img;
		}
		else
		{
			img = m[key];
		}
	}
	else if (infoman->get(name, resourceInfo))
	{
		if (m.find(key) == m.end())
		{
			if (resourceInfo.nativeInd == -1 && !resourceInfo.path.empty())
			{
				const auto extpath = resourceInfo.path + ".bmp";
				SDL_Surface *surf = SDL_LoadBMP(extpath.c_str());
				if (surf != NULL)
				{
					if (surf->format && surf->format->BitsPerPixel == 8)
					{
						img = new lwlib::Img();
						img->fromSource((lwlib_Byte_t *)surf->pixels, surf->w, surf->h, 1,
							surf->pitch, false, gamepal);
						if (isTrueColor(texFormat))
							img->expandPalette(true);
					}
					SDL_FreeSurface(surf);
				}
				else
				{
					const auto extpath = resourceInfo.path + ".png";
					img = LoadPng::read_png_file(extpath.c_str());

					if (img != NULL)
					{
						if (!isNoTranspose(texFormat))
							img->transpose();
						if (isTrueColor(texFormat))
							img->expandPalette(true);
					}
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
					if (!isNoTranspose(texFormat))
						img->transpose();
					if (isTrueColor(texFormat))
						img->expandPalette(true);
				}
			}

			m[key] = img;
		}
		else
		{
			img = m[key];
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

lwlib::Img_t ResourceMgr::getTextureForOldNum(OldNum oldnum, int& dirnum,
		TexFormat::e texFormat)
{
	auto it = infoman->oldNumToInfoMap.find(oldnum);
	if (it != std::end(infoman->oldNumToInfoMap))
	{
		dirnum = it->second.dir;
		return getTexture(it->second.resName, texFormat);
	}
	return lwlib::Img_t{};
}
