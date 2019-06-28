#ifndef UWEF_H
#define UWEF_H

#include <algorithm>
#include <string>
#include <vector>
#include <stdio.h>

namespace UwefDoc
{
    template <typename T>
    class OptionalProperty
    {
        typename std::pair<bool, T> p;

    public:
        class UndefinedValueException
        {
        public:
        };

        OptionalProperty() { }

        explicit OptionalProperty(const T &x) : p(true, x) { }

        T &val()
        {
            p.first = true;
            return p.second;
        }

        bool defined() const
        {
            return p.first;
        }

        const T &val() const
        {
            if (!defined())
                throw UndefinedValueException();
            return p.second;
        }

        bool operator==(const OptionalProperty &x) const
        {
            return p == x.p;
        }
    };

    class Actor
    {
    public:
        std::string name;
        int rotations;
        std::string standSprite;
        std::string patrolSprite;

        Actor();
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

        Document();
    };

    void parse(FILE *fp, Document &doc);
}

#endif
