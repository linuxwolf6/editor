#include "wl_def.h"

int ChunksInFile;
int PMSpriteStart;
int PMSoundStart;

bool PMSoundInfoPagePadded = false;

// holds the whole VSWAP
uint32_t *PMPageData;
size_t PMPageDataSize;

// ChunksInFile+1 pointers to page starts.
// The last pointer points one byte after the last page.
uint8_t **PMPages;

void PM_Startup()
{
    char fname[13] = "vswap.";
    strcat(fname,extension);

    FILE *file = fopen(fname,"rb");
    if(!file)
        CA_CannotOpen(fname);

    ChunksInFile = 0;
    fread(&ChunksInFile, sizeof(word), 1, file);
    PMSpriteStart = 0;
    fread(&PMSpriteStart, sizeof(word), 1, file);
    PMSoundStart = 0;
    fread(&PMSoundStart, sizeof(word), 1, file);

    uint32_t* pageOffsets = (uint32_t *) malloc((ChunksInFile + 1) * sizeof(int32_t));
    CHECKMALLOCRESULT(pageOffsets);
    fread(pageOffsets, sizeof(uint32_t), ChunksInFile, file);

    word *pageLengths = (word *) malloc(ChunksInFile * sizeof(word));
    CHECKMALLOCRESULT(pageLengths);
    fread(pageLengths, sizeof(word), ChunksInFile, file);

    fseek(file, 0, SEEK_END);
    const int fileSize = ftell(file);
    const int pageDataSize = fileSize - pageOffsets[0];

    pageOffsets[ChunksInFile] = fileSize;

    uint32_t dataStart = pageOffsets[0];
    int i;

    // Check that all pageOffsets are valid
    for(i = 0; i < ChunksInFile; i++)
    {
        if(!pageOffsets[i]) continue;   // sparse page
        if(pageOffsets[i] < dataStart || pageOffsets[i] >= (size_t) fileSize)
            Quit("Illegal page offset for page %i: %u (filesize: %u)",
                    i, pageOffsets[i], fileSize);
    }

    // Calculate total amount of padding needed for sprites and sound info page
    int alignPadding = 0;
    for(i = PMSpriteStart; i < PMSoundStart; i++)
    {
        if(!pageOffsets[i]) continue;   // sparse page
        uint32_t offs = pageOffsets[i] - dataStart + alignPadding;
        if(offs & 1)
            alignPadding++;
    }

    if((pageOffsets[ChunksInFile - 1] - dataStart + alignPadding) & 1)
        alignPadding++;

    PMPageDataSize = (size_t) pageDataSize + alignPadding;
    PMPageData = (uint32_t *) malloc(PMPageDataSize);
    CHECKMALLOCRESULT(PMPageData);

    PMPages = (uint8_t **) malloc((ChunksInFile + 1) * sizeof(uint8_t *));
    CHECKMALLOCRESULT(PMPages);

    // Load pages and initialize PMPages pointers
    uint8_t *ptr = (uint8_t *) PMPageData;
    for(i = 0; i < ChunksInFile; i++)
    {
        if((i >= PMSpriteStart && i < PMSoundStart) || 
            i == ChunksInFile - 1)
        {
            size_t offs = ptr - (uint8_t *) PMPageData;

            // pad with zeros to make it 2-byte aligned
            if(offs & 1)
            {
                *ptr++ = 0;
                if(i == ChunksInFile - 1) PMSoundInfoPagePadded = true;
            }
        }

        PMPages[i] = ptr;

        if(!pageOffsets[i])
            continue;               // sparse page

        // Use specified page length, when next page is sparse page.
        // Otherwise, calculate size from the offset difference between this and the next page.
        uint32_t size;
        if(!pageOffsets[i + 1]) size = pageLengths[i];
        else size = pageOffsets[i + 1] - pageOffsets[i];

        fseek(file, pageOffsets[i], SEEK_SET);
        fread(ptr, 1, size, file);
        ptr += size;
    }

    // last page points after page buffer
    PMPages[ChunksInFile] = ptr;

    free(pageLengths);
    free(pageOffsets);
    fclose(file);
}

void PM_Shutdown()
{
    free(PMPages);
    free(PMPageData);
}

word *PM_BuildSprite(SDL_Surface *surf)
{
    byte pix;
    int x, y;
    word leftpix, rightpix, spanpix, totalpix, prevpix;
    int total_linecmds;
    t_compshape *shape = NULL;
    short *linecmds;
    byte *data;
    int numbytes;
    word *cmdptr;
    byte *pixels;
    int starty, endy;
    byte *image;
    int pixels_offset;
    int linecmds_offset;
    int scalefactor;

#ifdef USE_HIRES
    assert(surf->w == TEXTURESIZE && surf->h == TEXTURESIZE);
    scalefactor = 1;
#else
    if ((surf->w % TEXTURESIZE) != 0 || (surf->h % TEXTURESIZE) != 0)
        Quit("Cannot convert surface of wrong size!");
    scalefactor = (surf->w / TEXTURESIZE);
#endif

    SDL_LockSurface(surf);
    image = (byte *)surf->pixels;

    leftpix = -1;
    for (x = 0; x < surf->w; x++)
    {
        for (y = 0; y < surf->h; y++)
        {
            pix = image[y * surf->w + x];
            if (pix != 0xff)
            {
                break;
            }
        }
        if (y != surf->h)
        {
            leftpix = x;
            break;
        }
    }

    rightpix = -1;
    for (x = surf->w - 1; x >= 0; x--)
    {
        for (y = 0; y < surf->h; y++)
        {
            pix = image[y * surf->w + x];
            if (pix != 0xff)
            {
                break;
            }
        }
        if (y != surf->h)
        {
            rightpix = x;
            break;
        }
    }

    if (leftpix == (word)-1 || rightpix == (word)-1)
    {
        shape = (t_compshape *)malloc(sizeof(t_compshape));
        CHECKMALLOCRESULT(shape);
        memset(shape, 0, sizeof(t_compshape));
        shape->leftpix = shape->rightpix = (word)-1;
        goto out;
    }

    totalpix = 0;
    total_linecmds = 0;
    for (x = leftpix; x <= rightpix; x++)
    {
        starty = endy = 0;
        prevpix = 0xff;
        for (y = 0; y < surf->h; y++)
        {
            pix = image[y * surf->w + x];
            if (pix != 0xff)
            {
                totalpix++;
            }

            if (prevpix == 0xff && pix != 0xff)
            {
                starty = y;
            }
            else if (prevpix != 0xff && pix == 0xff)
            {
                endy = y;
            }
            else if (y == surf->h - 1 && pix != 0xff)
            {
                endy = surf->h;
            }

            if (endy > starty)
            {
                total_linecmds++;
                endy = starty = 0;
            }

            prevpix = pix;
        }
        total_linecmds++;
    }

    spanpix = rightpix - leftpix + 1;
    linecmds_offset = 4 + (spanpix * 2);
    pixels_offset = linecmds_offset + (total_linecmds * 6);
    numbytes = pixels_offset + totalpix;
    data = (byte *)malloc(numbytes);
    CHECKMALLOCRESULT(data);
    memset(data, 0, numbytes);

    shape = (t_compshape *)data;
    shape->leftpix = leftpix;
    shape->rightpix = rightpix;

    if (rightpix < leftpix)
        goto out;

#ifndef USE_HIRES
    // store scalefactor in rightpix
    if (scalefactor > 1)
        shape->rightpix |= scalefactor << 8;
#endif

    cmdptr = shape->dataofs;
    linecmds = (short *)(data + linecmds_offset);
    pixels = data + pixels_offset;

    for (x = leftpix; x <= rightpix; x++)
    {
        *cmdptr++ = (word)((uintptr_t)linecmds - (uintptr_t)data);

        starty = endy = 0;
        prevpix = 0xff;
        for (y = 0; y < surf->h; y++)
        {
            pix = image[y * surf->w + x];
            if (pix != 0xff)
            {
                *pixels++ = pix;
            }

            if (prevpix == 0xff && pix != 0xff)
            {
                starty = y;
            }
            else if (prevpix != 0xff && pix == 0xff)
            {
                endy = y;
            }
            else if (y == surf->h - 1 && pix != 0xff)
            {
                endy = surf->h;
            }

            if (endy > starty)
            {
                linecmds[0] = 2 * endy;
                linecmds[1] = (word)((uintptr_t)pixels - 
                    (endy - starty) - (uintptr_t)data - starty);
                linecmds[2] = 2 * starty;
                linecmds += 3;

                endy = starty = 0;
            }

            prevpix = pix;
        }
        linecmds[0] = linecmds[1] = linecmds[2] = 0;
        linecmds += 3;
    }

out:
    SDL_UnlockSurface(surf);
    return (word *)shape;
}

void PM_ShapeToImage(int shapenum, byte *image, byte bg)
{
	int x, y, i;
	word *cmdptr;
	t_compshape *shape;
	byte *sprite;
	short *linecmds;

	memset(image, bg, TEXTURESIZE * TEXTURESIZE);

	shape = (t_compshape *)PM_GetSprite(shapenum);
	sprite = (byte *)shape;

	cmdptr = shape->dataofs;
	for (x = shape->leftpix; x <= shape->rightpix; x++)
	{
		linecmds = (short *)(sprite + *cmdptr++);
		for (; *linecmds; linecmds += 3)
		{
			i = linecmds[2] / 2 + linecmds[1];
			for (y = linecmds[2] / 2; y < linecmds[0] / 2; y++, i++)
			{
				image[x * 64 + y] = sprite[i];
			}
		}
	}
}

void PM_RenderText(const std::string &s, uint8_t *data, int yoff)
{
    int yend = 0;

    fontnumber = 0;
    SETFONTCOLOR(0xc,0x0);
    CA_CacheGrChunk (STARTFONT);

    //px = 0;
    //py = yoff;
    //VWB_DrawPropStringToTexture(s.c_str(), data, yend);

    //memset(data + (yoff * TEXTURESIZE), 0, (yend - yoff) * TEXTURESIZE);

    px = 0;
    py = yoff;
    VWB_DrawPropStringToTexture(s.c_str(), data, yend);
}

static SDL_Surface *PM_LoadSpriteFile(enum Spr shapenum, const char *ipath, pakfile *pak)
{
    SDL_Surface *surf;
    lwlib_String_t path, abspath;

    lwlib_StrCopy(path, ipath);

    surf = NULL;

    if (pak && !checkPak(pak))
        surf = loadBMP(path, pak);
    else
    {
        lwlib_String_t path2;
        snprintf(path2, sizeof(path2), "%s%s", GAMESPRDIR, path);
        memcpy(abspath, path2, sizeof(abspath));

        surf = SDL_LoadBMP(abspath);
    }

    return surf;
}

static t_compshape *PM_GetSpriteFromBMP(enum Spr shapenum)
{
    typedef std::pair<bool, t_compshape *> BmpShape;
    static std::vector<BmpShape> PMShapesFromBMP;

    if (PMShapesFromBMP.size() < SprDef::count())
        PMShapesFromBMP.resize(SprDef::count());
    if (PMShapesFromBMP.size() < shapenum+1)
        PMShapesFromBMP.resize(shapenum+1);

    SDL_Surface *surf;
    lwlib_String_t path;
    t_compshape *shape;

    if (PMShapesFromBMP[shapenum].first)
        return PMShapesFromBMP[shapenum].second;

    {
        using namespace SprFile;
        if (m.find(shapenum) != m.end())
        {
            lwlib_VaString(path, "sprites/%s", m[shapenum].c_str());
        }
        else if (shapenum >= SprDef::count())
        {
            lwlib_VaString(path, "sprites/%d.bmp", shapenum);
        }
        else
        {
            lwlib_VaString(path, "sprites/%s.bmp",
                SprDef::strof(shapenum).c_str());
        }
    }

    surf = PM_LoadSpriteFile(shapenum, path, NULL);
    if (!surf)
        surf = PM_LoadSpriteFile(shapenum, path, mainpak);

    if (!surf)
    {
        BmpShape &x = PMShapesFromBMP[shapenum];
        x.first = true;
        x.second = NULL;
        return NULL;
    }

#ifndef USE_HIRES
    if ((surf->w % TEXTURESIZE) != 0 || (surf->h % TEXTURESIZE) != 0)
        Quit("Wrong size %dx%d: %s!", surf->w, surf->h, path);
#endif

    shape = (t_compshape *)PM_BuildSprite(surf);
    SDL_FreeSurface(surf);

    BmpShape &x = PMShapesFromBMP[shapenum];
    x.first = true;
    x.second = shape;
    return shape;
}

void PM_LoadExtBMPs(void)
{
    for (int i = 0; i < SprDef::count(); i++)
        PM_GetSpriteFromBMP((enum Spr)i);
}

uint16_t *PM_GetSprite(int shapenum)
{
    t_compshape *shape = PM_GetSpriteFromBMP((enum Spr)shapenum);
    if (shape != NULL)
        return (uint16_t *)shape;
    {
        int page = PMSpriteStart + shapenum;
        if(page < 0 || page >= ChunksInFile)
            return PM_GetSprite(0);
    }
    // correct alignment is enforced by PM_Startup()
    return (uint16_t *) (void *) PM_GetPage(PMSpriteStart + shapenum);
}
