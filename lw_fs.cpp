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

#include <string>
#include <stdio.h>
#include "lw_fs.h"
#include "lw_misc.h"
using namespace lwlib;

// read in blocks of 64k
#define	LWLIB_MAX_READ 0x10000

#define LWLIB_FIELD_SPACE 20

#define LWLIB_QUOTECHAR '"'

typedef lwlib_Byte_t byte;

lwlib_EnumStr(
	lwlib::Fs_FileMode,
	"Read",
	"Write",
	"ReadText",
	"WriteText",
);

static int lwlib_GetFileLength(FILE *fp)
{
	int pos, end;

	if (fp == NULL)
	{
		return 0;
	}

	pos = ftell(fp);
	fseek(fp, 0, SEEK_END);
	end = ftell(fp);
	fseek(fp, pos, SEEK_SET);

	return end;
}

static bool lwlib_ReadFile(void *buffer, int len, FILE *fp)
{
	int block, remaining, read;
	unsigned char *buf;

	buf = (unsigned char *)buffer;

	// read in chunks for progress bar
	remaining = len;
	while (remaining)
	{
		block = remaining;
		if(block > LWLIB_MAX_READ) 
			block = LWLIB_MAX_READ;
		read = fread(buf, 1, block, fp);

		if(read <= 0)
		{
			return false;
		}

		remaining -= read;
		buf += read;
	}

	return true;
}

void Fs::consumeLine(lwlib_String_t s)
{
	int c, l;
	bool more;

	l = 0;
	do
	{
		c = fgetc(priv.fp);
		more = (c != EOF && (char)c != '\n');

		if (s != NULL && l < lwlib_StringSize - 1 && more)
		{
			s[l] = c;
			l++;
		}
	} while (more);

	if (s != NULL)
	{
		s[l] = '\0';
	}
}

Fs::Fs(const char *fileName, Fs_FileMode::e fileMode)
{
	FILE *fp;
	const char *mode;

	lwlib_Zero(priv);

	mode = "";
	switch (fileMode)
	{
	case Fs_FileMode::Read:
		mode = "rb";
		break;
	case Fs_FileMode::Write:
		mode = "wb";
		break;
	case Fs_FileMode::ReadText:
		mode = "r";
		break;
	case Fs_FileMode::WriteText:
		mode = "w";
		break;
	}

	// TODO: check status
	fp = fopen(fileName, mode);

	priv.fp = fp;
	priv.fileMode = fileMode;
}

Fs::~Fs()
{
	fclose(priv.fp);
}

void Fs::commit(void *buf, int count, Fs_VarType::e varType, 
	const char *desc)
{
	int ret;
	int *bufInt;
	double *bufDouble;
	bool *bufBool;
	short *bufShort;
	unsigned char *bufUChar;
	char *tmpStrPtr;
	lwlib_String_t tmpStr;

	switch (priv.fileMode)
	{
	case Fs_FileMode::Read:
		ret = fread(buf, count, 1, priv.fp);
		if (ret == 0)
		{
			memset((byte *)buf, 0, count);
		}
		break;
	case Fs_FileMode::Write:
		fwrite(buf, count, 1, priv.fp);
		break;
	case Fs_FileMode::ReadText:
		switch (varType)
		{
		case Fs_VarType::Int:
			bufInt = (int *)buf;
			ret = fscanf(priv.fp, "%d", bufInt);
			if (ret != 1)
			{
				*bufInt = 0;
			}
			consumeLine(tmpStr);
			break;
		case Fs_VarType::Short:
			bufShort = (short *)buf;
			ret = fscanf(priv.fp, "%hd", bufShort);
			if (ret != 1)
			{
				*bufShort = 0;
			}
			consumeLine(tmpStr);
			break;
		case Fs_VarType::UChar:
			bufUChar = (unsigned char *)buf;
			ret = fscanf(priv.fp, "%hhd", bufUChar);
			if (ret != 1)
			{
				*bufUChar = 0;
			}
			consumeLine(tmpStr);
			break;
		case Fs_VarType::Double:
			bufDouble = (double *)buf;

			ret = fscanf(priv.fp, "%lf", bufDouble);
			if (ret != 1)
			{
				*bufDouble = 0.0;
			}
			consumeLine(tmpStr);
			break;
		case Fs_VarType::Bool:
			bufBool = (bool *)buf;
			*bufBool = false;

			consumeLine(tmpStr);
			tmpStrPtr = strchr(tmpStr, ' ');
			if (tmpStrPtr != NULL)
			{
				*tmpStrPtr = '\0';
				if (strcmp(tmpStr, "true") == 0)
				{
					*bufBool = true;
				}
			}
			break;
		case Fs_VarType::Raw:
			ret = fread(buf, count, 1, priv.fp);
			if (ret == 0)
			{
				memset((byte *)buf, 0, count);
			}
			consumeLine(tmpStr);
			break;
		case Fs_VarType::String:
			consumeLine(tmpStr);
			tmpStrPtr = tmpStr[0] == '"' ? strchr(tmpStr + 1, '"') : NULL;
			if (tmpStrPtr != NULL)
			{
				*tmpStrPtr = '\0';
				strncpy((char *)buf, tmpStr + 1, count - 1);
				((char *)buf)[count - 1] = '\0';
			}
			else
			{
				memset((byte *)buf, 0, count);
			}
			break;
		case Fs_VarType::StdString:
			consumeLine(tmpStr);
			tmpStrPtr = tmpStr[0] == '"' ? strchr(tmpStr + 1, '"') : NULL;
			if (tmpStrPtr != NULL)
			{
				*tmpStrPtr = '\0';
				*((std::string *)buf) = tmpStr;
			}
			else
			{
				*((std::string *)buf) = "";
			}
			break;
		case Fs_VarType::Informative:
			consumeLine(tmpStr);
			break;
		}
		break;
	case Fs_FileMode::WriteText:
		switch (varType)
		{
		case Fs_VarType::Int:
			bufInt = (int *)buf;
			lwlib_Snprintf(tmpStr, "%%-%dd %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, *bufInt);
			break;
		case Fs_VarType::Short:
			bufShort = (short *)buf;
			lwlib_Snprintf(tmpStr, "%%-%dhd %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, *bufShort);
			break;
		case Fs_VarType::UChar:
			bufUChar = (unsigned char *)buf;
			lwlib_Snprintf(tmpStr, "%%-%dhhd %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, *bufUChar);
			break;
		case Fs_VarType::Double:
			bufDouble = (double *)buf;
			lwlib_Snprintf(tmpStr, "%%-%dlf %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, *bufDouble);
			break;
		case Fs_VarType::Bool:
			bufBool = (bool *)buf;
			lwlib_Snprintf(tmpStr, "%%-%ds %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, *bufBool ? "true" : "false");
			break;
		case Fs_VarType::Raw:
			fwrite(buf, count, 1, priv.fp);
			if (count < LWLIB_FIELD_SPACE)
			{
				lwlib_Snprintf(tmpStr, "%%%ds %s\r\n", LWLIB_FIELD_SPACE - count, desc);
			}
			else
			{
				lwlib_Snprintf(tmpStr, "%%s %s\r\n", desc);
			}
			fprintf(priv.fp, tmpStr, "");
			break;
		case Fs_VarType::String:
			fputc(LWLIB_QUOTECHAR, priv.fp);
			fwrite(buf, count, 1, priv.fp);
			fputc(LWLIB_QUOTECHAR, priv.fp);

			if (count + 2 < LWLIB_FIELD_SPACE)
			{
				lwlib_Snprintf(tmpStr, "%%%ds %s\r\n",
					LWLIB_FIELD_SPACE - (count + 2), desc);
			}
			else
			{
				lwlib_Snprintf(tmpStr, "%%s %s\r\n", desc);
			}
			fprintf(priv.fp, tmpStr, "");
			break;
		case Fs_VarType::StdString:
			{
				std::string s = *((std::string*)buf);
				count = s.length();

				fputc(LWLIB_QUOTECHAR, priv.fp);
				fwrite(s.c_str(), count, 1, priv.fp);
				fputc(LWLIB_QUOTECHAR, priv.fp);

				if (count + 2 < LWLIB_FIELD_SPACE)
				{
					lwlib_Snprintf(tmpStr, "%%%ds %s\r\n",
						LWLIB_FIELD_SPACE - (count + 2), desc);
				}
				else
				{
					lwlib_Snprintf(tmpStr, "%%s %s\r\n", desc);
				}
				fprintf(priv.fp, tmpStr, "");
			}
			break;
		case Fs_VarType::Informative:
			lwlib_Snprintf(tmpStr, "%%%ds %s\r\n", LWLIB_FIELD_SPACE, desc);
			fprintf(priv.fp, tmpStr, "");
			break;
		}
		break;
	}
}

bool Fs::loadEntireFile()
{
	int len;
	lwlib_Byte_t *data;

	len = lwlib_GetFileLength(priv.fp);
	if (len == 0)
	{
		return false;
	}

	data = lwlib_CallocMany(lwlib_Byte_t, len);
	if (data == NULL)
	{
		return false;
	}

	if (!lwlib_ReadFile(data, len, priv.fp))
	{
		return false;
	}

	if (priv.data != NULL)
	{
		free(priv.data);
	}
	priv.data = data;

	priv.length = len;
	return true;
}

lwlib_Byte_t *Fs::getData()
{
	return priv.data;
}

int Fs::getLength()
{
	return priv.length;
}

Fs_FileMode::e Fs::getFileMode()
{
	return priv.fileMode;
}
