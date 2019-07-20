#ifndef UWEF_H
#define UWEF_H

#include <algorithm>
#include <string>
#include <vector>
#include <stdio.h>

namespace UwefDoc
{
    class Actor
    {
    public:
        std::string name;
        int rotations;
        std::string standSprite;
        std::string patrolSprite;

        Actor();
    };

    class TileMode
    {
    public:
        std::string textureEast;
        std::string textureNorth;
        std::string textureSouth;
        std::string textureWest;

        TileMode();
    };

    class Document
    {
    public:
        std::string nativeGameExt;
        std::string extSpritePath;
        std::string extTexturePath;
        std::string mapPath;
        int numMaps;
        std::vector<std::string> nativeSprites;
        std::vector<std::string> nativeTextures;
        std::vector<std::string> extSprites;
        std::vector<std::string> extTextures;
        std::vector<Actor> actors;
        TileMode tileMode;

        Document();
    };

    void parse(FILE *fp, Document &doc);
}

#endif
