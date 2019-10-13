#ifndef WL_UWMFMAP_H
#define WL_UWMFMAP_H

#include <functional>
#include <vector>
#include <memory>

class UwmfMap
{
public:
    using GetShapeTexFn = std::function<byte *(unsigned shapenum)>;

    int width = 0;
    int height = 0;
    word *tilemap = 0;
    byte *spotvis = 0;
    word *flatmap = 0;
    byte **flattexpages[2] = { 0, 0 };
    byte **tiletexpages[4] = { 0, 0, 0, 0 };

    class Object
    {
    public:
        fixed       x, y;
        int         tilex, tiley;
        int         angle, fineangle;
        short       viewx;
        word        viewheight;
        fixed       transx, transy;      // in global coord
        int         dir;

        class State
        {
        public:
            uint8_t     rotate;
            unsigned    shapenum;

            State() :
                rotate(0),
                shapenum(0)
            {
            }
        };
        std::shared_ptr<State> state;

        Object() : 
            x(0), y(0), tilex(0), tiley(0), angle(0), fineangle(0),
            viewx(0), viewheight(0), transx(0), transy(0), dir(0), state(std::make_shared<State>())
        {
        }
    };
    std::vector<Object> objlist;

    GetShapeTexFn GetShapeTex;
};

extern UwmfMap uwmfmap;

#endif
