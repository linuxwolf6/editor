#ifndef UWEF_H
#define UWEF_H

#include <algorithm>
#include <string>
#include <vector>
#include <stdio.h>

namespace UwefDoc
{
    extern const char *NULL_NAME;

    class Actor
    {
    public:
        std::string name;
        int rotations;
        std::string standSprite;
        std::string patrolSprite;
        int oldnum;

        Actor();
    };

    namespace SidePane
    {
        class TileMode
        {
        public:
            std::string textureEast;
            std::string textureNorth;
            std::string textureSouth;
            std::string textureWest;

            TileMode();
        };

        class YankMode
        {
        public:
            std::string textureTile;
            std::string textureSector;
            std::string textureZone;
            std::string texturePreview;
            std::string texturePicker;
            std::string textureTileBox;
            std::string textureThing;
            std::string textureTrigger;

            YankMode();
        };

        class FloorCeilingToggle
        {
        public:
            std::string textureFloor;
            std::string textureCeiling;

            FloorCeilingToggle();
        };
    }

    class Document
    {
    public:
        std::string nativeGameExt;
        std::string extSpritePath;
        std::string extTexturePath;
        std::string mapPath;
        std::string wadPath;
        int numMaps;
        std::vector<std::string> nativeSprites;
        std::vector<std::string> nativeTextures;
        std::vector<std::string> extSprites;
        std::vector<std::string> extTextures;
        std::vector<Actor> actors;
        SidePane::TileMode tileMode;
        SidePane::YankMode yankMode;
        SidePane::FloorCeilingToggle floorCeilingToggle;

        Document();
    };

    void parse(FILE *fp, Document &doc);
}

#endif
