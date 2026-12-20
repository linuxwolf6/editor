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

#ifndef LWLIB_MAPTOOL_H
#define LWLIB_MAPTOOL_H

#include <atomic>
#include <filesystem>
#include <map>
#include <array>
#include <thread>

#include "lw_edit.h"
#include "lw_keys.h"
#include "lw_misc.h"
#include "lw_mouse.h"
#include "lw_nbmap.h"
#include "lw_picker.h"
#include "lw_tileviewer.h"
#include "lw_tool.h"
#include "lw_vec.h"
#include "lw_tilesetpreview.h"

namespace lwlib
{
namespace MapTool_FileFormat
{
enum e
{
    Game,
    Raw,
    Nb,
    CE,
    TileShooter,
};
}

namespace MapTool_YankMode
{
enum e
{
    Wall,
    Actor,
    FloorCeil,
    LightLevel,
    WallPatch,
    Picker,
    TileBox,
    Max,
};
}

namespace MapTool_LockEditMode
{
enum e
{
    Wall,
    Actor,
    FloorCeil,
    LightLevel,
    Max,
};
}

namespace MapTool_SkyboxId
{
enum e
{
    StarrySky = 0,
    Max = 1,
    NONE = -1,
};
}

namespace MapTool_PlaneEditMode
{
enum e
{
    Normal, // walls, actors, floor and ceiling
    Light, // light plane only
};
}

struct CMapFog
{
    double strength;
    Point3b color;
};

namespace MapTool_Const
{
enum e
{
    // these must match wl_def.h
    MaxTitleChars = 16,  // MAXTITLECHARS
#ifdef USE_FLOORCEILINGTEX
    MapPlanes = 3,  // MAPPLANES
#else
    MapPlanes = 2,  // MAPPLANES
#endif
#ifdef USE_BIGMAPS
    MapShift = 7,  // mapshift
#else
    MapShift = 6,  // mapshift
#endif
    MapSize = (1 << MapShift),
    MapArea = MapSize * MapSize,
    NumMaps = 60,  // NUMMAPS

    // tileset is up to 32x32 but we wastefully store up to 64x32
    // storage is y-major consistent with map planes
    TilesetStride = MapSize,
    TilesetMaxSize = 32 * TilesetStride,
};
}  // namespace MapTool_Const

namespace MapTool_LightTileComponent
{
enum e
{
    Ambient, // New GetShade with tile intensity
    Lit, // New GetShade with tile intensity
    Last = Lit,
    Max,
};
}

using MapTool_LightTileValue_t = std::pair<uint8_t, uint8_t>;
using MapTool_LightLevel_t = std::array<MapTool_LightTileValue_t, MapTool_LightTileComponent::Max>;
typedef uint16_t MapTool_Word_t;
typedef MapTool_Word_t MapTool_Planes_t[MapTool_Const::MapPlanes][MapTool_Const::MapArea];
typedef MapTool_Word_t MapTool_Plane_t[MapTool_Const::MapArea];
typedef MapTool_LightLevel_t MapTool_LightPlane_t[MapTool_Const::MapArea];

typedef struct MapTool_Map_s
{
    struct CHeightPair
    {
        enum
        {
            FLOOR = 0,
            CEIL = 1
        };
        std::array<int, 2> v;
    };
    using THeightPlane = std::array<CHeightPair, MapTool_Const::MapArea>;

    MapTool_Word_t width;
    MapTool_Word_t height;
    char name[MapTool_Const::MaxTitleChars];
    MapTool_Planes_t planes;
    int secretLevelIndex;
    CMapFog fog;
    MapTool_SkyboxId::e skyTexture;
    THeightPlane heightPlane;
    MapTool_Plane_t floorplane;
    MapTool_LightPlane_t lightplane;
} MapTool_Map_t;

typedef struct MapTool_CommandSet_s
{
    Command *yankTile;
    Command *pasteTile;
    Command *lockEditTile;
    Command *unlockEditTile;
    Command *fillPasteTile;
    Command *fixUpFloors;
    Command *flipXyTileBox;
    Command *flipXTileBox;
    Command *flipYTileBox;
    Command *zoomIn;
    Command *zoomOut;
    Command *toggleCeilingMode;
    Command *toggleShadedLightMode;
    Command *pushWall;
    Command *ambush;
    Command *toggleGrid;
    Command *saveMaps;
    Command *mapHistoryUndo;
    Command *mapHistoryRedo;
    Command *loadMaps;
    Command *exportConfig;
    Command *picker;
    Command *removeTile;
    Command *nextDir;
    Command *nextSkill;
    Command *clearMap;
    Command *cutTile;
    Command *tileBox;
    Command *nextMap;
    Command *prevMap;
    Command *moveTileLeft;
    Command *moveTileRight;
    Command *moveTileUp;
    Command *moveTileDown;
    Command *moveViewLeft;
    Command *moveViewRight;
    Command *moveViewUp;
    Command *moveViewDown;
    Command *shiftTileLeft;
    Command *shiftTileRight;
    Command *shiftTileUp;
    Command *shiftTileDown;
    Command *setFogColor;
    Command *panView;
    Command *seekActor1;
    Command *seekActor2;
    Command *seekActor3;
    Command *pfStart;
    Command *pfEnd;
    Command *pfAddBlockActor;
    Command *toggle3DView;
    Command *toggle3DViewCaptureInput;
    Command *nbRaiseHeight;
    Command *nbLowerHeight;
    Command *lightMode;
    Command *tilesetMode;
    Command *prepareTileset;
    Command *clearTileset;
    Command *regenerateTilesets;
    Command *updateFrameTilesetCb;
    Command *agentExecute;
    Command *agentCommandEdit;
    Command *setMark;
    Command *lightScenery;
    CommandPtrVec_t all;
} MapTool_CommandSet_t;

using MapTool_Tileset = std::array<MapTool_Word_t, MapTool_Const::TilesetMaxSize>;

namespace MapTool_TilesetLayer
{
enum e
{
    Walls,
    Actors,
    Floors,
    Max,
};
}; // namespace MapTool_TilesetLayer

using MapTool_LayeredTileset = std::array<MapTool_Tileset, MapTool_TilesetLayer::Max>;

typedef struct lwlib_MapTool_Yank_s
{
    MapTool_YankMode::e mode;
    int wall;
    int actor;
    int wallPatch;
    int floorceil;
    MapTool_LightLevel_t light;
    MapTool_Map_t::CHeightPair height;
    bool tileBoxForming;
    Box2i tileBox;
    MapTool_Planes_t planes;
    MapTool_Map_t::THeightPlane heightPlane;
    MapTool_Plane_t floorplane;
    MapTool_LightPlane_t lightplane;
    MapTool_LayeredTileset tileset;
    std::array<bool, MapTool_TilesetLayer::Max> tilesetTargetLayers;
} lwlib_MapTool_Yank_t;

typedef struct lwlib_MapTool_LockEdit_s
{
    bool active;
    MapTool_LockEditMode::e mode;
    int wall;
    int actor;
    int floorceil;
    MapTool_LightLevel_t light;
} lwlib_MapTool_LockEdit_t;

typedef struct lwlib_MapTool_DrawCache_s
{
    MapTool_Planes_t planes;
    MapTool_Map_t::THeightPlane heightPlane;
    MapTool_Plane_t floorplane;
    MapTool_LightPlane_t lightplane;
} lwlib_MapTool_DrawCache_t;

typedef struct lwlib_MapTool_TileReplace_s
{
    int sourceTileFirst;
    int sourceTileLast;
    int destTileFirst;
    int destTileLast;
    int plane;
    bool go;
} lwlib_MapTool_TileReplace_t;

typedef struct lwlib_MapTool_InsertActorBlock_s
{
    int first;
    int last;
    int plane;
    bool go;
} lwlib_MapTool_InsertActorBlock_t;

class MapToolDisp {
public:
    bool floor;
    bool ceil;

    MapToolDisp() : floor(false), ceil(false) {}
};

typedef struct MapToolPf_Block_s
{
    int actor;
} MapTool_PfBlock_t;

typedef struct MapTool_View3D_s
{
    bool activeDisplay;
    bool captureInput;
    double scale;
} MapTool_View3D_t;

typedef struct MapTool_MessageQueueEntry_s
{
    lwlib_String_t text;
    lwlib::Timer createdAt;
} MapTool_MessageQueueEntry_t;

typedef vec_t(MapTool_MessageQueueEntry_t) MapTool_MessageQueueEntrySeq_t;

class ActiveView3DWindow {
public:
    SDL_Surface *renderSurf;
    bool activeDisplay;
    double scale;
    Point2f playerPos;
    int32_t playerFineAngle;

    ActiveView3DWindow() : renderSurf(0), activeDisplay(false), scale(0), playerFineAngle(0) {}
};

typedef vec_t(MapTool_PfBlock_t) MapTool_PfBlockSeq_t;

class MapTool : public Tool {
    typedef struct RawMapEntry_s
    {
        MapTool_FileFormat::e fileFormat;
        lwlib_String_t rawFileName;
        bool isTileset;  // True only when tileset dimensions are valid.
        Point2i tilesetDims;  // Parsed from rawFileName's tileset-<w>x<h> prefix.
        lwlib_String_t ceFileName;
        lwlib_String_t tsFileName;
        bool loadable;
    } RawMapEntry_t;

    typedef vec_t(RawMapEntry_t) RawMapEntrySeq_t;

    struct NonPodData;

    struct
    {
        int mapIndex;
        MapTool_Map_t maps[MapTool_Const::NumMaps];
        bool loadMaps;
        bool saveMaps;
        MapTool_FileFormat::e fileFormat;
        lwlib_String_t rawFileName;
        lwlib_String_t nbFileName;
        lwlib_String_t ceFileName;
        lwlib_String_t tsFileName;
        Gl *gl;
        TileViewer *tileViewer;
        Point2i tilePos;
        Point2f tileMove;
        double tileMoveSensitivity;
        Point3f pan;
        Mouse_t mouse;
        lwlib_Keys_t keys;
        Edit *edit;
        Font *font;
        Picker *picker;
        int gridValues[2];
        int grid;
        lwlib_MapTool_Yank_t yank;
        lwlib_MapTool_LockEdit_t lockEdit;
        double tileCursorSize;
        int ceilingMode;
        MapTool_LightTileComponent::e lightTileComponent;
        int lightTileControlMask;
        int lightTileShapeId;
        int planeToManip;
        bool fillArea;
        int areaCode;
        bool areaTileVisit[MapTool_Const::MapArea];
        MapTool_CommandSet_t commandSet;
        Command *numberDownCommands[10];
        bool pickerPending;
        Command *leftMapClickCommand;
        const char *leftMapClickCommandName;
        Command *rightMapClickCommand;
        const char *rightMapClickCommandName;
        lwlib_MapTool_DrawCache_t drawCache;
        lwlib_MapTool_TileReplace_t tileReplace;
        lwlib_MapTool_InsertActorBlock_t insertActorBlock;
        bool showGrid;
        MapTool_FileFormat::e initialLoadFormat;
        int seekActors[3];
        Point2i pfStart;
        Point2i pfEnd;
        MapTool_PfBlockSeq_t pfBlockSeq;
        MapTool_View3D_t view3D;
        RawMapEntrySeq_t rawMapEntrySeq;
        MapTool_PlaneEditMode::e planeEditMode;
        bool isShadedLightMode;
        NonPodData* nonPodData;
        char agentCommandBuffer[256];
        char agentModelBuffer[128];
        char agentStatusBuffer[128];
        char tileInfoBuffer[1024];
        std::thread *agentThread;
        std::atomic<bool> agentThreadDone;
        std::atomic<int> agentExitCode;
        bool agentPromptTargetActive;
        Point2i markPos;
        bool markPosSet;
        MapTool_MessageQueueEntrySeq_t messageQueue;
        Point2i tilesetAdjust;
        Point2i tilesetDims;
        Box2i tilesetBounds;
        bool tilesetMode;
        TilesetPreview* tilesetPreviewPtr;
        std::size_t lastTilesetId;
    } priv;
    MapToolDisp disp;
    std::map<int, bool> pfBlockActorMap;
    ActiveView3DWindow activeView3DWindow;

    bool mapHistoryCurrentTarget(std::filesystem::path &target) const;
    void mapHistorySetEnabled(bool enabled);
    void mapHistoryOpen(const std::filesystem::path &target);
    void mapHistoryUpdate();
    void mapHistoryReconcileCurrent();
    void mapHistoryApplyCurrentPosition();
    void mapHistorySave();
    void mapHistoryCommitCurrent();
    bool mapHistoryUndo();
    bool mapHistoryRedo();
    bool mapHistoryRollback(std::size_t entry);
    void mapHistoryReset();
    void drawImguiMapHistory();

    void map_UpdateEdit(Edit *edit);

    int map_ComputeSecretLevel(MapTool_Map_t *map);

    void loadMaps_FileFormatGame();

    void loadMaps_FileFormatRaw();

    bool loadSingleMapFile(const std::filesystem::path &path);

    void loadMaps(MapTool_FileFormat::e fileFormat);

    void updateMapChecksums();

    int saveMapHead();

    lwlib_Byte_t *mapPlaneOnDisk(int mapNum, int planeNum, int *onDiskSize);

    int mapPlaneSizeOnDisk(int mapNum, int planeNum);

    void saveMapHeaders(int handle, int off);

    void saveMapPlanes(int handle);

    void saveMaps_FileFormatGame();

    bool saveMaps_FileFormatRaw(const char *rawFileName = nullptr);

    void saveMaps_FileFormatNb(const char *nbFileName = nullptr);

    bool saveMaps_FileFormatCE(const char *ceFileName = nullptr);

    void saveMaps_FileFormatTileShooter(const char *tsFileName = nullptr);

    void saveMaps();
    void exportTileShooterConfig();

    void tilePosMotion();

    void panMotion();

    void setAreaTile(Point2i pos);

    void setFloorTile(Point2i pos);

    void removeSolidWall();

    void fixUpFloors();

    void lightScenery();

    void setYankMode(MapTool_YankMode::e yankMode);

    bool yankTile();

    bool yankTileLightMode();

    void lockEditTile();

    void unlockEditTile();

    bool insertPicked(Picker_ObjType::e pickerObjType, int tile);

    void pasteTileBox();

    void pasteTileBoxLightMode();

    bool pasteTile();

    void fillPasteTile();

    bool pasteTileLightMode();

    void flipXyTileBox();

    void flipXTileBox();

    void flipYTileBox();

    void flipXTileset();

    void flipYTileset();

    void flipXyTileset();

    void cutTile();

    void removeTile();

    void tileManip();
    void logTileOperation(const char *action, Point2i position, int width = 1, int height = 1) const;
    void logClipboardOperation(const char *action, bool paste) const;
    void logPickerInsert(Picker_ObjType::e type, int tile) const;

    void drawTileInfo();

    void drawTileInfoLightMode();

    void drawStatusAndMessages();

    void drawTileCursor();

    void drawTileBox();

    Img_t captionImg(const std::string &str);

    void drawTiles();

    void drawTilesLightMode();

    void commandSet_AddToEdit(Edit *edit);

    void tileReplace_AddToEdit(Edit *edit);

    void insertActorBlock_AddToEdit(Edit *edit);

    void saveLoad_AddToEdit(Edit *edit);

    void view3D_AddToEdit(Edit *edit);

    void shiftTile(int x, int y);

    void checkTileReplace();

    void checkInsertActorBlock();

    void seekActor(int actor);

    void updatePfMap();

    void setMark();

#ifdef __GNUC__
    void enqueueMessage(const char *format, ...) __attribute__((format(printf, 2, 3)));
#else
    void enqueueMessage(const char *format, ...);
#endif

    void pruneMessageQueue();

    void drawMessageQueue();

    Point2i resolveRoomOutlineSourcePos() const;

    void prepare3DView(void);

    void drawView3D(Gl *gl);

    void agentExecute();

    void agentFinish();

    void agentRunSceneryBlocking();

    void agentRunEnginePrompt();

    void updateView3D();

    bool view3DHasFocus() const;

    void ignoreScansView3D(std::vector<SDLKey> &v) const;

    void ignoreMButtonsView3D(std::vector<Mouse_Button::e> &v) const;

    static void RawMapEntry_AddToEdit(void *elem, lwlib::Edit *edit);

    void enterLightMode();

    void leaveLightMode();

    void toggleCeilingMode();

    void toggleLightTileComponent();

    void enterShadedLightMode();

    void leaveShadedLightMode();

    void setTileLightLevel(int numberDown);

    void insertBoundPickerItem(int numberDown);

    lwlib::Point4b getLightTileDrawColor(MapTool_LightLevel_t tile, MapTool_LightTileComponent::e component);

    lwlib::Point2i getActiveViewDims();

    bool tilesetMapDimensions(int mapIndex, Point2i &dims) const;

    void prepareTilesets();

    void prepareTilesetsForMap(MapTool_Map_t *map, Point2i dims);

    void prepareTilesetsFromEntries();

    void clearTilesets();

    void matchTilesetDims(Picker_ObjType::e pickerObjType, int pickerTile);

    void updateFrameTileset();

    Img_t tilesetImage(const MapTool_LayeredTileset &tileset, Point2i dims, int doorThemeTile);

    void enterTilesetMode();

    void leaveTilesetMode();

    bool yankTileset();

    bool pasteTileset();

    void drawImguiMapTools();

    void drawImguiTilesetTools();

public:
    MapTool(Gl *gl, TileViewer *tileViewer, Mouse_t mouse, lwlib_Keys_t keys, Edit *edit,
            Font *font, Picker *picker, const std::filesystem::path &programDataPath,
            const std::filesystem::path &promptTargetPath, TilesetPreview &tilesetPreview);

    virtual ~MapTool();

    virtual void addToEdit(Edit *edit);

    virtual void updateEdit(Edit *edit);

    virtual void updateFrame();

    virtual void draw(Gl *gl);

    void drawImgui() override;

    bool pickerPending();

    void pickerReturned();
    void pickerReturned(Picker_ObjType::e pickerObjType, int pickerTile);

    int getPickerDoorThemeTile();

    Point2i tilesetCorner() const;

    Point2i tilesetPos() const;
};
}  // namespace lwlib

#endif
