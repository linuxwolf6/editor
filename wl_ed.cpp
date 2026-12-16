//
//	WL Edit
//	WL_ED.cpp - Game Editor
//	By Linux Wolf - Team RayCAST
//

#include "wl_ed.h"
#include <map>
#include <string>
#include <iostream>
#include <png.h>
#include <iostream>
#include <fstream>
#include <vector>
#include "lw_glfw.h"
#include "lw_imgui.h"
#include "lw_session.h"
#include "lw.h"
#include "lw_agent.h"
#include "lw_nbmap.h"
#include "lw_tilesetpreview.h"
#include "wl_def.h"
#include "wl_shade.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif

#define ED_FONTPATH "editor/textures/ui/font.tga"
#define ED_FONTPATH_LARGE "editor/textures/ui/font_big.tga"
#ifdef EDITSTATE_FILE
#define ED_STATEFILE EDITSTATE_FILE
#else
#define ED_STATEFILE "editstate.wle"
#endif

typedef enum ED_ToolId_e
{
	ED_ToolId_MapTool,
	ED_ToolId_TileViewer,
	ED_ToolId_PicViewer,
	ED_ToolId_Picker,
	ED_ToolId_Last = ED_ToolId_Picker,
} ED_ToolId_t;

lwlib_EnumStr(
	ED_ToolId,
	"mapTool",
	"tileViewer",
	"picViewer",
	"picker",
);

typedef struct ED_StateHandler_s
{
	const char *name;
	ED_ThinkFunc_t thinkFunc;
} ED_StateHandler_t;

static ED_StateHandler_t ED_StateHandlers[] =
{
#define ED_LH(func) { #func, (ED_ThinkFunc_t)func }
	ED_LH(A_BJRocketBlast),
	ED_LH(A_DeathScream),
	ED_LH(A_RemoveBlocking),
	ED_LH(A_BecomeShootable),
	ED_LH(A_RemoveShootable),
	ED_LH(A_BecomeVulnerable),
	ED_LH(A_RocketBlast),
	ED_LH(A_Slurpie),
	ED_LH(A_Smoke),
	ED_LH(T_Aim),
	ED_LH(T_Aim2),
	ED_LH(T_Attack),
	ED_LH(T_BoneShrapnel),
	ED_LH(T_BossRefire),
	ED_LH(T_BossShoot),
	ED_LH(T_BossShootS),
	ED_LH(T_CageMutWait),
	ED_LH(T_CageMutAwake),
	ED_LH(A_CageMutFinishEscape),
	ED_LH(A_CageMutEscapeSound),
	ED_LH(T_LadderMutWait),
	ED_LH(T_LadderMutFinishClimb),
	ED_LH(T_Chase),
	ED_LH(T_DogBite),
	ED_LH(T_DogChase),
	ED_LH(T_Melee),
	ED_LH(T_MG42GrdLoop),
	ED_LH(T_MG42MutLoop),
	ED_LH(T_MG42OfcLoop),
	ED_LH(T_MG42Shoot),
	ED_LH(T_MG42ShootS),
	ED_LH(T_MG42SkelLoop),
	ED_LH(T_MG42SSLoop),
	ED_LH(T_MG42Wait),
	ED_LH(T_MG42ZSSLoop),
	ED_LH(T_MP40Shoot),
	ED_LH(T_STG44Shoot),
	ED_LH(T_OfcRefire),
	ED_LH(T_Path),
	ED_LH(T_PistolShoot),
	ED_LH(T_Player),
	ED_LH(T_Projectile),
	ED_LH(T_Reload),
	ED_LH(T_RifleShoot),
	ED_LH(T_RopeMutWait),
	ED_LH(T_RopeMutFinishSlide),
	ED_LH(T_SciRefire),
	ED_LH(T_SciMelee),
	ED_LH(T_SciThrow),
	ED_LH(T_SkelAttack),
	ED_LH(T_SkelBuried),
	ED_LH(T_SkelFireBomb),
	ED_LH(T_SkelMeleeLoop),
	ED_LH(T_SSRefire),
	ED_LH(T_SSOfcRefire),
	ED_LH(T_Stand),
	ED_LH(T_StartDig),
	ED_LH(T_StartDigInChase),
	ED_LH(T_StartRise),
	ED_LH(T_Underground),
	ED_LH(T_ZSSAttack),
	ED_LH(T_ZSSBuried),
	ED_LH(T_ZSSRefire),
	ED_LH(T_ZWake),
	ED_LH(T_KnightSkelWait),
	ED_LH(A_KnightSkelFinishDrop),
	ED_LH(T_BossShootFireProj),
	ED_LH(A_BossBurnStart),
	ED_LH(A_BossBurnRepeat),
	ED_LH(T_FireProj),
	ED_LH(T_FireShotgun),
	ED_LH(A_HangedMutFinishDrop),
	ED_LH(A_BrownHorseRandomDelay),
	ED_LH(A_BrownHorsePlaySound),
	ED_LH(A_BarrelSplashDamage),
	ED_LH(T_DamageMut),
	ED_LH(T_TableMutDamage),
	ED_LH(A_BecomeBlocking),
	ED_LH(A_SpawnSurpriseEnemy),
	ED_LH(A_VillagerStart),
	ED_LH(T_Villager),
	ED_LH(A_VillagerFinishResponse),
	ED_LH(A_VillagerRandomDelay),
	ED_LH(A_BarrelDebrisFall),
	ED_LH(T_BarrelDebrisHurt),
	ED_LH(A_GreenToxBarrelHurt),
	ED_LH(A_MechMut2Evacuate),
	ED_LH(A_MechMut4Evacuate),
	ED_LH(T_MechMut4Chase),
	ED_LH(T_MechMut4OneArmChase),
	ED_LH(T_MechaSuit),
	ED_LH(T_MechaSuitOneArm),
	ED_LH(T_MechaSuitNoArms),
	ED_LH(T_MechaExit),
	ED_LH(A_PlayMechBoomSound),
	ED_LH(A_BlackCatPlaySound),
	ED_LH(A_MechaSound),
	ED_LH(A_FlameScream),
	ED_LH(T_MechaSuitEnemyEnter),
	ED_LH(A_FlameBurn),
	ED_LH(A_MechMut4Explode),
	ED_LH(A_MechMut4NoArms),
	ED_LH(A_MechMut1SpawnSuit),
	ED_LH(A_BecomeNoPain),
	ED_LH(A_RemoveNoPain),
	ED_LH(A_WaterMutEnter),
	ED_LH(A_WaterMutExit),
	ED_LH(A_BecomeUnderground),
	ED_LH(A_RemoveUnderground),
	ED_LH(A_Dead),
	ED_LH(A_SewerBossShoot),
#undef ED_LH
};

typedef struct ED_SDLApp_s
{
	bool visible;
	bool mouseFocus;
	bool keyboardFocus;
} ED_SDLApp_t;

typedef struct ED_NonPODData_s
{
    std::filesystem::path programDataPath;
    std::filesystem::path gameSpecificDataPath;
    std::filesystem::path rawmapsPath;
    lwlib::TilesetPreview tilesetPreview;
} ED_NonPODData_t;

typedef struct ED_NbTileMapping_s
{
    struct CTileInfoWrapper {
		CTileInfoWrapper() = default;

		constexpr CTileInfoWrapper(lwlib::NbInfoEnums::TileInfoId value)
			: til(value) {}
		
		lwlib::NbInfoEnums::TileInfoId til = lwlib::NbInfoEnums::TileInfoId::til_COUNT;
    };
    static constexpr auto MAX_TILES = 256;
    std::array<CTileInfoWrapper, MAX_TILES> wallIdTable;
    std::array<CTileInfoWrapper, MAX_TILES> floorIdTable;

    inline bool RemapTile(short &maptile, bool mapToWallId, bool mapToFloorId)
    {
        if (maptile > 0 && maptile < MAX_TILES)
        {
			if (mapToWallId) {
				auto wall_id = wallIdTable.at(maptile);
				if (wall_id.til != lwlib::NbInfoEnums::til_COUNT) {
					maptile = static_cast<short>(wall_id.til);
					return true;
				}
			}
            else if (mapToFloorId)
            {
				auto floor_id = floorIdTable.at(maptile);
				if (floor_id.til != lwlib::NbInfoEnums::til_COUNT) {
					maptile = static_cast<short>(floor_id.til);
					return true;
				}
            }
        }
        return false;
    }
} ED_NbTileMapping_t;

typedef struct ED_Priv_s
{
	lwlib::Gl *gl;
	lwlib::Font *font;
	lwlib::Edit *edit;
	lwlib_Keys_t keys;
	lwlib::ColorRemap *colorRemap;
	SDL_Color *palette;
	lwlib::Edit_Persist_t persist;
	int fontSizePercent;
	bool quit;
	bool imguiCaptureKeyboard;
	ED_SpriteSeq_t sprites;
	lwlib_StrMap_t spriteMap;
	ED_ExtSprSeq_t extSprs;
	lwlib_StrMap_t extSprMap;
	ED_StatInfoSeq_t statInfos;
	lwlib_IntMap_t statInfoMap;
	ED_LightInfoSeq_t lightInfos;
	lwlib::MapTool *mapTool;
	lwlib::Picker *picker;
	lwlib::ToolPtrSeq_t toolPtrs;
	ED_ToolId_t activeTool;
	ED_StateHandler_t *stateHandlers;
	int numStateHandlers;
	lwlib_StrMap_t stateHandlerMap;
	ED_SpawnSeq_t spawns;
	lwlib_IntMap_t spawnMap;
	lwlib::Img_t signonImg;
	ED_SDLApp_t sdlApp;
	ED_EnemyConfig_t enemyConfig;
	ED_ProjSeq_t projs;
	lwlib_StrMap_t projMap;
	ED_ProjPhysSeq_t projPhysSeq;
	lwlib_StrMap_t projPhysMap;
	ED_Inject_t inject;
	lwlib::Mouse_t mouse;
	ED_SoundSeq_t sounds;
	lwlib_StrMap_t soundMap;
	ED_RandomSoundSeq_t randomSounds;
	lwlib_StrMap_t randomSoundMap;
	ED_BonusSeq_t bonuses;
	lwlib_StrMap_t bonusMap;
	lwlib::PicViewer *picViewer;
	ED_FootStepSeq_t footSteps;
	lwlib_IntMap_t footStepMap;
	ED_ChanceRangeSeq_t chanceRanges;
	ED_VSWAPInfo_t vswapInfo;
	ED_AmbientSeq_t ambients;
	lwlib_IntMap_t ambientMap;
	lwlib_StrMap_t ambientStrMap;
	ED_TileInfo_t tileInfo;
	int lrPack;
	ED_AmbientSettings_t ambientSettings;
	lwlib_String_t gameExt;
    ED_NonPODData_t *nonPODDataPtr;
    ED_NbTileMapping_t nbTileMapping;
    int mapPlanes;
} ED_Priv_t;

extern byte signon[];
extern bool g_disable_fs_commit;

lwlib_EnumStr(
	ED_Stat,
	"none",
	"block",
	"bo_mg42_mounted",
	"bo_any",
);

lwlib_EnumStr(
	ED_DamageType,
    "dam_none",
    "dam_melee",
    "dam_bullet",
    "dam_mutagen",
    "dam_rifle",
    "dam_fire",
    "dam_chaingun",
    "dam_rocket",
    "dam_selfdestruct",
    "dam_infection",
);

lwlib_EnumStr(
	ED_ObjFlag,
	"FL_NONE",
	"FL_SHOOTABLE",
	"FL_BONUS",
	"FL_NEVERMARK",
	"FL_VISABLE",
	"FL_ATTACKMODE",
	"FL_FIRSTATTACK",
	"FL_AMBUSH",
	"FL_NONMARK",
	"FL_FULLBRIGHT",
//#ifdef USE_DIR3DSPR
	"FL_DIR_HORIZ_MID",
	"FL_DIR_HORIZ_FW",
	"FL_DIR_HORIZ_BW",
	"FL_DIR_VERT_MID",
	"FL_DIR_VERT_FW",
	"FL_DIR_VERT_BW",
	"FL_DIR_VERT_FLAG",
//#endif
	"FL_BLOCK",
	"FL_UNKILLABLE",
	"FL_SUPPRESSPAIN",
	"FL_FENCING",
	"FL_UNDERGROUND",
	"FL_WEAKTOROCKETS",
	"FL_NODAMAGE",
	"FL_SPAWNEDGHOST",
	"FL_GLOWBRIGHT",
);

lwlib_EnumVal(
	ED_ObjFlag,
	FL_NONE,
	FL_SHOOTABLE,
	FL_BONUS,
	FL_NEVERMARK,
	FL_VISABLE,
	FL_ATTACKMODE,
	FL_FIRSTATTACK,
	FL_AMBUSH,
	FL_NONMARK,
	FL_FULLBRIGHT,
//#ifdef USE_DIR3DSPR
	FL_DIR_HORIZ_MID,
	FL_DIR_HORIZ_FW,
	FL_DIR_HORIZ_BW,
	FL_DIR_VERT_MID,
	FL_DIR_VERT_FW,
	FL_DIR_VERT_BW,
	FL_DIR_VERT_FLAG,
//#endif
	FL_BLOCK,
	FL_UNKILLABLE,
	FL_SUPPRESSPAIN,
	FL_FENCING,
	FL_UNDERGROUND,
	FL_WEAKTOROCKETS,
);

lwlib_EnumStr(
	ED_AmmoType,
	"ammo_bullet",
	"ammo_rifle",
	"ammo_stg44",
	"ammo_flame",
	"ammo_chaingun",
	"ammo_rocket",
	"ammo_shotgun",
	"ammo_fuel",
	"ammo_antidote",
);

lwlib_EnumStr(
	ED_EnemyRangeAttackVariant,
	"Normal",
	"Long",
);

static const int ED_WeaponType_Vals[] =
{
	wp_none,
	wp_knife,
	wp_pistol,
	wp_kar98k,
	wp_sniper,
	wp_mp40,
	wp_stg44,
	wp_shotgun,
	wp_flamethrower,
	wp_chaingun,
	wp_panzerschreck,
	wp_wirecutters,
	wp_cyringe,
	wp_mg42_mounted,
	wp_mecha,
};

static const int ED_AmbientType_Vals[] =
{
	amb_area,
	amb_rain,
	amb_raincover,
	amb_water,
	amb_scenery,
};

lwlib_EnumStr(
	ED_FeatureType,
	"feat_resurrection",
	"feat_watermut",
	"feat_boss",
	"feat_damagedebris",
	"feat_skillprofile",
	"feat_playvoice",
	"feat_melee",
	"feat_summoner",
	"feat_guarded",
	"feat_music",
);

static void ED_Sprite_AddToEdit(void *elem, lwlib::Edit *edit)
{
	ED_Sprite_t *sprite;

	sprite = (ED_Sprite_t *)elem;

	edit->addItem_string("name", sprite->name, sizeof(sprite->name));
}

static void ED_ExtSpr_AddToEdit(void *elem, lwlib::Edit *edit)
{
	ED_ExtSpr_t *extSpr;

	extSpr = (ED_ExtSpr_t *)elem;

	edit->addItem_string("name", extSpr->name, sizeof(extSpr->name));
	edit->addItem_string("path", extSpr->path, sizeof(extSpr->path));
}

static void ED_StatInfo_AddToEdit(void *elem, lwlib::Edit *edit)
{
	ED_StatInfo_t *statInfo;

	statInfo = (ED_StatInfo_t *)elem;

	edit->addItem_string("name", statInfo->name, sizeof(statInfo->name));
	edit->addItem_string("picnum", statInfo->picnum, 
		sizeof(statInfo->picnum));
	edit->addItem_int("actor", &statInfo->actor);
	edit->addItem_enum("nbMrkId",
                       (int *)&statInfo->nbMrkId, lwlib::NbInfoEnums_MarkerInfoId_Str,
                       NULL, lwlib::NbInfoEnums_MarkerInfoId_StrCount);
	edit->addItem_enum("nbTileId",
                       (int *)&statInfo->nbTileId, lwlib::NbInfoEnums_TileInfoId_Str,
                       NULL, lwlib::NbInfoEnums_TileInfoId_StrCount);
	edit->addItem_int("lightId", &statInfo->lightId);
}

static void ED_LightInfo_AddToEdit(void *elem, lwlib::Edit *edit)
{
	ED_LightInfo_t *lightInfo;

	lightInfo = (ED_LightInfo_t *)elem;

	edit->addItem_string("name", lightInfo->name, sizeof(lightInfo->name));
	edit->addItem_enum("shape", &lightInfo->shape,
                       lwlib::AgentLightHaloShape_Str, NULL,
                       lwlib::AgentLightHaloShape_StrCount);
	edit->addItem_int("tileRadius", &lightInfo->tileRadius);
	edit->addItem_int("maxLitLevel", &lightInfo->maxLitLevel);
}

static void ED_Spawn_AddToEdit(void *elem, lwlib::Edit *edit)
{
	ED_Spawn_t *spawn;

	spawn = (ED_Spawn_t *)elem;

	edit->addItem_string("enemyName", spawn->enemyName, 
		sizeof(spawn->enemyName));
	edit->addItem_string("startState", spawn->startState,
		sizeof(spawn->startState));
	edit->addItem_int("dir", &spawn->dir);
	edit->addItem_bool("patrol", &spawn->patrol);
	edit->addItem_int("skill", &spawn->skill);
	edit->addItem_int("actor", &spawn->actor);
	edit->addItem_int("rotate", &spawn->rotate);
	edit->addItem_enum("nbMrkId",
                       (int *)&spawn->nbMrkId, lwlib::NbInfoEnums_MarkerInfoId_Str,
                       NULL, lwlib::NbInfoEnums_MarkerInfoId_StrCount);
}

#ifdef USE_IMGUI
static void ED_EditPreview_DrawImage(lwlib::Img_t img, float side)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	if (img == nullptr || img->getWidth() <= 0 || img->getHeight() <= 0)
	{
		ImGui::Dummy(ImVec2(side, side));
		return;
	}

	img->refreshTex(priv->gl);
	const float scale = lwlib_MIN(side / (float)img->getWidth(),
		side / (float)img->getHeight());
	const ImVec2 imageSize(img->getWidth() * scale, img->getHeight() * scale);
	const ImTextureRef texture((ImTextureID)(uintptr_t)img->texId());
	ImGui::Image(texture, imageSize);
}

static void ED_Sprite_EditPreview(void *, int index, float side, void *userData)
{
	lwlib::TileViewer *tileViewer = static_cast<lwlib::TileViewer *>(userData);
	ED_EditPreview_DrawImage(tileViewer->getTileImg(index + PMSpriteStart), side);
}

static void ED_StatInfo_EditPreview(void *elem, int, float side, void *userData)
{
	ED_StatInfo_t *statInfo = static_cast<ED_StatInfo_t *>(elem);
	lwlib::TileViewer *tileViewer = static_cast<lwlib::TileViewer *>(userData);
	lwlib::Img_t img = ED_ExtSprImg(ed, statInfo->picnum.v, statInfo->nbMrkId);
	const int sprite = ED_SpriteNum(ed, statInfo->picnum.v);
	if (img == nullptr && sprite >= 0)
	{
		img = tileViewer->getTileImg(sprite + PMSpriteStart);
	}
	ED_EditPreview_DrawImage(img, side);
}

static void ED_Spawn_EditPreview(void *elem, int, float side, void *userData)
{
	ED_Spawn_t *spawn = static_cast<ED_Spawn_t *>(elem);
	lwlib::TileViewer *tileViewer = static_cast<lwlib::TileViewer *>(userData);
	lwlib::Img_t img = ED_ExtSprImg(ed, spawn->startState.v, spawn->nbMrkId);
	int sprite = ED_SpriteNum(ed, spawn->startState.v);
	if (img == nullptr)
	{
		img = tileViewer->getTileImg((sprite < 0 ? 0 : sprite) + PMSpriteStart);
	}
	ED_EditPreview_DrawImage(img, side);
}
#endif

static void ED_Inject_AddToEdit(ED_Inject_t *inject, lwlib::Edit *edit)
{
	edit->addItem_string("actorName", 
		inject->actorName, sizeof(inject->actorName));
	edit->addItem_int("tilex", &inject->tilex);
	edit->addItem_int("tiley", &inject->tiley);
	edit->addItem_bool("enabled", &inject->enabled);
}

static void ED_VSWAPInfo_AddToEdit(ED_VSWAPInfo_t *vswapInfo,
       lwlib::Edit *edit)
{
	edit->addItem_int("wallPatchStart",
		&vswapInfo->wallPatchStart);
}

static void ED_TileInfo_AddToEdit(ED_TileInfo_t *tileInfo,
       lwlib::Edit *edit)
{
	edit->addItem_int("firstWallPatchActor",
		&tileInfo->firstWallPatchActor);
	edit->addItem_int("lastWallPatchActor",
		&tileInfo->lastWallPatchActor);
	edit->addItem_bool("enableDoorThemes",
		&tileInfo->enableDoorThemes);
}

static void ED_AddToEdit(ED_t ed, lwlib::Edit *edit)
{
	int i;
	const char *toolName;
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

    auto initSpawnElem = [](void *elem)
    {
        auto spawn = reinterpret_cast<ED_Spawn_t *>(elem);
        memset(spawn, 0, sizeof(*spawn));
        spawn->nbMrkId = lwlib::NbInfoEnums::mrk_NONE;
    };

    auto initStatInfoElem = [](void *elem)
    {
        auto statInfo = reinterpret_cast<ED_StatInfo_t *>(elem);
        memset(statInfo, 0, sizeof(*statInfo));
        statInfo->nbMrkId = lwlib::NbInfoEnums::mrk_NONE;
        statInfo->nbTileId = lwlib::NbInfoEnums::til_NONE;
        statInfo->lightId = -1;
    };

    auto initLightInfoElem = [](void *elem)
    {
        auto lightInfo = reinterpret_cast<ED_LightInfo_t *>(elem);
        memset(lightInfo, 0, sizeof(*lightInfo));
        lightInfo->shape = lwlib::AgentLightHaloShape::Round;
        lightInfo->tileRadius = 4;
        lightInfo->maxLitLevel = 15;
    };

    edit->navigateTop();
	lwlib_Edit_AddVec(edit, "sprites", priv->sprites, 
		NULL, NULL, ED_Sprite_AddToEdit);
	lwlib_Edit_AddVec(edit, "extSprs", priv->extSprs, 
		NULL, NULL, ED_ExtSpr_AddToEdit);
	edit->addPersistGroup(&priv->persist);
	lwlib_Edit_AddVec(edit, "statInfos", priv->statInfos, 
		initStatInfoElem, NULL, ED_StatInfo_AddToEdit);
	lwlib_Edit_AddVec(edit, "lightInfos", priv->lightInfos,
		initLightInfoElem, NULL, ED_LightInfo_AddToEdit);
	lwlib_Edit_AddVec(edit, "spawns", priv->spawns,
		initSpawnElem, NULL, ED_Spawn_AddToEdit);
#ifdef USE_IMGUI
	lwlib::TileViewer *tileViewer = static_cast<lwlib::TileViewer *>(
		vec_at(priv->toolPtrs, ED_ToolId_TileViewer));
	edit->setVecPreview("sprites", ED_Sprite_EditPreview, tileViewer);
	edit->setVecPreview("statInfos", ED_StatInfo_EditPreview, tileViewer);
	edit->setVecPreview("spawns", ED_Spawn_EditPreview, tileViewer);
#endif
	edit->addItem_enum("activeTool", (int *)&priv->activeTool,
		ED_ToolId_Str, NULL, lwlib_CountArray(ED_ToolId_Str));
	for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
	{
		tool = vec_at(priv->toolPtrs, i);
		toolName = ED_ToolId_Str[i];

		lwlib_Edit_AddGroup(edit, toolName, 
			tool->addToEdit(edit));
	}
	lwlib_Edit_AddGroup(edit, "inject", 
		ED_Inject_AddToEdit(&priv->inject, edit));
	lwlib_Edit_AddGroup(edit, "mouse", 
		priv->mouse->addToEdit(edit));
	lwlib_Edit_AddGroup(edit, "vswapInfo",
		ED_VSWAPInfo_AddToEdit(&priv->vswapInfo, edit));
	lwlib_Edit_AddGroup(edit, "tileInfo",
		ED_TileInfo_AddToEdit(&priv->tileInfo, edit));
	edit->addItem_int("lrPack", &priv->lrPack);
	edit->addItem_string("gameExt", priv->gameExt, sizeof(priv->gameExt));
	edit->addItem_int("mapPlanes", &priv->mapPlanes);
	if (priv->fontSizePercent < lwlib::Imgui::FontSizeMinPercent ||
		priv->fontSizePercent > lwlib::Imgui::FontSizeMaxPercent)
	{
		priv->fontSizePercent = lwlib::Imgui::FontSizeDefaultPercent;
	}
}

static void ED_RefreshEditItems(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	priv->edit->clearItems();
	ED_AddToEdit(ed, priv->edit);
}

static void ED_Load(ED_t ed, const std::filesystem::path &gameSpecificDataPath)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_StrCopy(priv->persist.fileName, (gameSpecificDataPath / ED_STATEFILE).string().c_str());
	priv->persist.fileMode = lwlib::Fs_FileMode::ReadText;
	priv->persist.commit = true;

	lwlib_Edit_CheckPersist(priv->persist, 
		ED_AddToEdit(ed, fsEdit));
}

static void ED_UpdateEdit(ED_t ed, lwlib::Edit *edit)
{
	int i;
	int flg;
	const char *toolName;
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
	{
		tool = vec_at(priv->toolPtrs, i);
		toolName = ED_ToolId_Str[i];

		edit->navigateItem(toolName);
		tool->updateEdit(edit);
		edit->navigateBack();

		flg = edit->getItemFlags(toolName);
		lwlib_SetBitLValue(
			flg, lwlib::Edit_ItemFlag::Disabled, 
			(priv->activeTool != i)
			);
		edit->setItemFlags(toolName, flg);
	}

#ifdef USE_IMGUI
	edit->drawImgui(priv->fontSizePercent);
#else
	edit->updateFrame();
#endif

	lwlib_Edit_CheckPersist(priv->persist, 
		ED_AddToEdit(ed, fsEdit));
}

static void ED_UpdateFrame(ED_t ed)
{
	int i;
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ED_UpdateEdit(ed, priv->edit);

	for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
	{
		tool = vec_at(priv->toolPtrs, i);
		if (priv->activeTool == i)
		{
			tool->updateFrame();
			break;
		}
	}

	if (lwlib_Keys_CheckEvent(priv->keys, "esc", lwlib_Keys_Event(Pressed)))
	{
		priv->quit = true;
	}

	priv->mouse->pollState();
	priv->mouse->updateFrame();

#ifdef USE_IMGUI
	if (priv->edit->isActive() && priv->activeTool == ED_ToolId_Picker &&
		priv->mouse->isCursorCentred())
	{
		priv->mouse->freeCursorMode();
	}
#endif
	lwlib::Imgui::setMouseCursorChanges(priv->activeTool != ED_ToolId_Picker ||
		priv->edit->isActive());
}

static int ED_PickerDelegateGetDoorThemeTile(void *obj)
{
	ED_Priv_t *priv = (ED_Priv_t *)obj;
	return priv->mapTool->getPickerDoorThemeTile();
}

ED_t ED_New(const std::filesystem::path &programDataPath, const std::filesystem::path &gameSpecificDataPath)
{
	int i, j;
	ED_Sprite_t *sprite;
	ED_ExtSpr_t *extSpr;
	ED_StatInfo_t *statInfo;
	ED_t ed;
	lwlib::TileViewer *tileViewer;
	lwlib::PicViewer *picViewer;
	ED_StateHandler_t *stateHandler;
	ED_Spawn_t *spawn;
	ED_Proj_t *proj;
	ED_ProjPhys_t *projPhys;
	ED_Sound_t *sound;
	ED_RandomSound_t *randomSound;
	ED_Bonus_t *bonus;
	int floorTile;
	ED_FootStep_t *footStep;
	ED_AnimatedWallTile_t *animatedWallTile;
	ED_Ambient_t *ambient;
	lwlib::Picker_DelegateAPI_t pickerDelegateAPI;

	lwlib_Zero(ed);
	ed.priv = lwlib_CallocSingle(ED_Priv_t);

	lwlib_GetPriv(ED_Priv_t, ed);

    priv->nonPODDataPtr = new ED_NonPODData_t{};
    auto privNonPOD = priv->nonPODDataPtr;
    privNonPOD->programDataPath = programDataPath;
    privNonPOD->gameSpecificDataPath = gameSpecificDataPath;
    privNonPOD->rawmapsPath = std::filesystem::current_path() / "rawmaps";
    priv->mapPlanes = MAPPLANES;

	priv->gl = new lwlib::Gl();

	priv->keys = lwlib_Keys_New();
	priv->colorRemap = new lwlib::ColorRemap();

	priv->palette = gamepal;

    auto fontPath = programDataPath / (param_largefont ? ED_FONTPATH_LARGE : ED_FONTPATH);
	priv->font = new lwlib::Font(fontPath.string().c_str(), priv->palette, param_largefont);
	priv->font->setColorRemap(priv->colorRemap);
	priv->font->setGl(priv->gl);

	priv->edit = new lwlib::Edit();
	priv->edit->setActive(lwlib::Imgui::initialEditToolPanelVisible());
	priv->edit->setKeys(priv->keys);
	priv->edit->setFont(priv->font);
	priv->edit->setStringHistoryFile((gameSpecificDataPath / "edit-history.txt").string().c_str());

	priv->mouse = new lwlib::Mouse(
		lwlib::vec2i(screenWidth, screenHeight));
	priv->mouse->setEdit(priv->edit);

	tileViewer = new lwlib::TileViewer();
	tileViewer->setGl(priv->gl);
	tileViewer->setKeys(priv->keys);
	tileViewer->setFont(priv->font);
	tileViewer->setPalette(priv->palette);
	tileViewer->setDataPath(programDataPath.string().c_str());
	tileViewer->setEdit(priv->edit);

	picViewer = new lwlib::PicViewer();
	picViewer->setGl(priv->gl);
	picViewer->setKeys(priv->keys);
	picViewer->setFont(priv->font);
	picViewer->setPalette(priv->palette);
	picViewer->setEdit(priv->edit);
	priv->picViewer = picViewer;

	{
		lwlib::Picker_DelegateAPI_t *delegateAPI = &pickerDelegateAPI;
		lwlib_InitDelegate(getDoorThemeTile, priv,
			ED_PickerDelegateGetDoorThemeTile);
	}

	priv->picker = new lwlib::Picker(
		priv->keys,
		priv->gl,
		priv->font,
		priv->edit,
		tileViewer,
		priv->mouse,
		priv->palette,
		pickerDelegateAPI,
        priv->nonPODDataPtr->tilesetPreview,
        programDataPath,
        gameSpecificDataPath
		);

        priv->mapTool =
            new lwlib::MapTool(priv->gl, tileViewer, priv->mouse, priv->keys, priv->edit,
                               priv->font, priv->picker, programDataPath,
                               param_prompt_target_path != nullptr
                                   ? std::filesystem::path(param_prompt_target_path)
                                   : std::filesystem::path(),
                               priv->nonPODDataPtr->tilesetPreview);

        // create generic vector of tools
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->mapTool);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, tileViewer);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->picViewer);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->picker);

	ED_Load(ed, gameSpecificDataPath);
	priv->picker->loadPersistedSettings();
	ED_RefreshEditItems(ed);

	for (i = 0; (size_t)i < vec_size(priv->sprites); i++)
	{
		sprite = &vec_at(priv->sprites, i);
		lwlib_StrMapInsert(&priv->spriteMap, sprite->name, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->extSprs); i++)
	{
		extSpr = &vec_at(priv->extSprs, i);
		lwlib_StrMapInsert(&priv->extSprMap, extSpr->name, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->statInfos); i++)
	{
		statInfo = &vec_at(priv->statInfos, i);
		if (statInfo->actor != 0)
		{
			lwlib_IntMapInsert(&priv->statInfoMap, statInfo->actor, (lwlib_Word_t)i);
		}
	}

	priv->stateHandlers = ED_StateHandlers;
	priv->numStateHandlers = lwlib_CountArray(ED_StateHandlers);

	for (i = 0; i < priv->numStateHandlers; i++)
	{
		stateHandler = &priv->stateHandlers[i];
		lwlib_StrMapInsert(&priv->stateHandlerMap, stateHandler->name, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->spawns); i++)
	{
		spawn = &vec_at(priv->spawns, i);
		lwlib_IntMapInsert(&priv->spawnMap, spawn->actor, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->projs); i++)
	{
		proj = &vec_at(priv->projs, i);
		lwlib_StrMapInsert(&priv->projMap, proj->name, (lwlib_Word_t)i);
		if (strcmp(proj->name, "mechmut4noarms") == 0)
		{
			proj->hitsScenery = true;
		}
	}

	for (i = 0; (size_t)i < vec_size(priv->projPhysSeq); i++)
	{
		projPhys = &vec_at(priv->projPhysSeq, i);
		lwlib_StrMapInsert(&priv->projPhysMap, projPhys->name, 
			(lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->sounds); i++)
	{
		sound = &vec_at(priv->sounds, i);
		lwlib_StrMapInsert(&priv->soundMap, sound->name, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->randomSounds); i++)
	{
		randomSound = &vec_at(priv->randomSounds, i);
		lwlib_StrMapInsert(&priv->randomSoundMap, randomSound->name, 
			(lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->bonuses); i++)
	{
		bonus = &vec_at(priv->bonuses, i);
		lwlib_StrMapInsert(&priv->bonusMap, bonus->name, (lwlib_Word_t)i);
	}

	for (i = 0; (size_t)i < vec_size(priv->footSteps); i++)
	{
		footStep = &vec_at(priv->footSteps, i);
		for (j = 0; (size_t)j < vec_size(footStep->floorTiles); j++)
		{
			floorTile = vec_at(footStep->floorTiles, j);
			lwlib_IntMapInsert(&priv->footStepMap, floorTile,
				(lwlib_Word_t)i);
		}
	}

	for (i = 0; (size_t)i < vec_size(priv->vswapInfo.animatedWallTiles); i++)
	{
		animatedWallTile = &vec_at(priv->vswapInfo.animatedWallTiles, i);
		priv->vswapInfo.animatedWallTileMap[
			animatedWallTile->animStartTile] = i + 1;
	}

	for (i = 0; (size_t)i < vec_size(priv->ambients); i++)
	{
		ambient = &vec_at(priv->ambients, i);
		lwlib_IntMapInsert(&priv->ambientMap, ambient->actor,
			(lwlib_Word_t)i);
		lwlib_StrMapInsert(&priv->ambientStrMap, ambient->soundDef,
			(lwlib_Word_t)i);
	}

	if (priv->lrPack > MAX_LRPACK)
	{
		Quit("LRPack %d is larger than maximum of %d!\n", priv->lrPack,
			MAX_LRPACK);
	}

	priv->ambientSettings.radius = 
		lwlib_MIN(priv->ambientSettings.radius, 
		ED_VISFACTOR_MATRIX_SIZE / 2);

    using namespace lwlib::NbInfoEnums;
	static constexpr auto NOWALL = ED_NbTileMapping_t::CTileInfoWrapper{};
	static constexpr auto NB_WALLS =
		std::array<ED_NbTileMapping_t::CTileInfoWrapper,
				   ED_NbTileMapping_t::MAX_TILES>{
		NOWALL, til_WallTile1, til_WallTile2, til_WallTile3, til_WallTile4, til_SpaceComputerOff, til_WallTile5, NOWALL,
		til_SpaceWall, til_SpaceComputerOn,
		NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL,
		NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL,
		NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL,
		NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL,
		NOWALL, NOWALL, NOWALL, NOWALL, NOWALL, NOWALL,
		til_FenceTileNS, til_FenceTileEW,
		NOWALL, NOWALL,
		til_BarDoorTileExtNS, til_BarDoorTileExtEW,
		til_SpaceDoorNS, til_SpaceDoorEW,
		til_SwitchDoorBNSInt, til_SwitchDoorBEWInt,
		til_SwitchA, til_SwitchDoorANSExt, til_SwitchDoorAEWExt, til_SwitchDoorANSInt, til_SwitchDoorAEWInt,
		til_WindowTileN,
		til_WindowTileS,
		til_WindowTileE,
		til_WindowTileW,
		til_SpaceWindowTileN, til_SpaceWindowTileS, til_SpaceWindowTileE, til_SpaceWindowTileW,
	};
    static constexpr std::array<ED_NbTileMapping_t::CTileInfoWrapper, ED_NbTileMapping_t::MAX_TILES> NB_FLOORS = {
        til_Void,       til_NewSpaceFloorDark,  til_FloorTile1B,        til_FloorTile1C,
        til_FloorTile1, til_NewSpaceFloorLight, til_NewSpaceFloorGlass, til_OldSpaceFloor, til_OldSpaceFloorDark, til_OldSpaceFloorLight, til_OldSpaceFloorGlass,
    };
    priv->nbTileMapping.wallIdTable = NB_WALLS;
    priv->nbTileMapping.floorIdTable = NB_FLOORS;

	return ed;
}

ED_t ED_Free(ED_t ed)
{
	int i;
	lwlib::Tool *tool;
	lwlib_GetPriv(ED_Priv_t, ed);
	ED_FootStep_t *footStep;
	ED_Ambient_t *ambient;

	if (priv)
	{
		for (i = 0; (size_t)i < vec_size(priv->ambients); i++)
		{
			ambient = &vec_at(priv->ambients, i);
			vec_free(ambient->actors, ED_AmbientActor_t);
		}
		vec_free(priv->ambients, ED_Ambient_t);
		lwlib_IntMapClear(&priv->ambientMap);
		lwlib_StrMapClear(&priv->ambientStrMap);
		vec_free(priv->vswapInfo.animatedWallTiles, ED_AnimatedWallTile_t);
		vec_free(priv->chanceRanges, ED_ChanceRange_t);
		lwlib_IntMapClear(&priv->footStepMap);
		for (i = 0; (size_t)i < vec_size(priv->footSteps); i++)
		{
			footStep = &vec_at(priv->footSteps, i);
			vec_free(footStep->floorTiles, ED_FloorTile_t);
		}
		vec_free(priv->footSteps, ED_FootStep_t);
		lwlib_StrMapClear(&priv->bonusMap);
		vec_free(priv->bonuses, ED_Bonus_t);
		lwlib_StrMapClear(&priv->soundMap);
		vec_free(priv->sounds, ED_Sound_t);
		lwlib_StrMapClear(&priv->randomSoundMap);
		vec_free(priv->randomSounds, ED_RandomSound_t);
		lwlib_StrMapClear(&priv->projMap);
		vec_free(priv->projs, ED_Proj_t);
		lwlib_StrMapClear(&priv->projPhysMap);
		vec_free(priv->projPhysSeq, ED_ProjPhys_t);
		lwlib_IntMapClear(&priv->spawnMap);
		vec_free(priv->spawns, ED_Spawn_t);
		lwlib_StrMapClear(&priv->stateHandlerMap);
		lwlib_IntMapClear(&priv->statInfoMap);
		vec_free(priv->statInfos, ED_StatInfo_t);
		vec_free(priv->lightInfos, ED_LightInfo_t);
		lwlib_StrMapClear(&priv->spriteMap);
		vec_free(priv->sprites, ED_Sprite_t);
		lwlib_StrMapClear(&priv->extSprMap);
		vec_free(priv->extSprs, ED_ExtSpr_t);
		for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
		{
			tool = vec_at(priv->toolPtrs, i);
			delete tool;
		}
		vec_free(priv->toolPtrs, lwlib::ToolPtr_t);
		delete priv->edit;
		delete priv->font;
		delete priv->colorRemap;
		delete priv->mouse;
		lwlib_Keys_Free(priv->keys);
		delete priv->signonImg;
		delete priv->gl;
        delete priv->nonPODDataPtr;
		free(priv);
	}

	lwlib_Zero(ed);
	return ed;
}

#ifndef USE_GLFW
static std::vector<SDL_Event> ED_PendingEvents;
#endif

static void ED_PollEvents(void)
{
#ifdef USE_GLFW
	// Queue events first; ED_SendKeyEvents forwards them after ImGui updates
	// its capture flags for this frame.
	lwlib::Glfw::pollEvents();
#else
	SDL_Event event;
	ED_PendingEvents.clear();
	while (SDL_PollEvent(&event))
	{
		lwlib::Session::input(event);
		lwlib::Imgui::processEvent(&event);
		ED_PendingEvents.push_back(event);
	}
#endif
	lwlib::Session::sampleMousePosition();
}

static void ED_UpdateInputCapture(ED_t ed)
{
	bool captureMouse;
	bool captureKeyboard;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	captureMouse = lwlib::Imgui::wantsCaptureMouse();
	captureKeyboard = lwlib::Imgui::wantsCaptureKeyboard();

	if (captureKeyboard != priv->imguiCaptureKeyboard)
	{
		lwlib_Keys_KeyboardFocusReturned(priv->keys);
		IN_ClearKeysDown();
		priv->imguiCaptureKeyboard = captureKeyboard;
	}

	lwlib_Keys_SetIgnore(priv->keys, captureKeyboard);
	priv->mouse->setIgnore(captureMouse);
}

static void ED_SendKeyEvents(ED_t ed)
{
	SDL_Event event;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_Keys_ResetTransientEvents(priv->keys);

#ifdef USE_GLFW
	while (lwlib::Glfw::nextEvent(event))
	{
#else
	for (size_t eventIndex = 0; eventIndex < ED_PendingEvents.size(); eventIndex++)
	{
#endif
#ifndef USE_GLFW
		event = ED_PendingEvents[eventIndex];
#endif
		switch (event.type)
		{
		case SDL_KEYDOWN:
		case SDL_KEYUP:
			if (!priv->imguiCaptureKeyboard)
			{
				lwlib_Keys_ProcessEvent(priv->keys,
					event.key.keysym.sym,
					(event.key.state == SDL_PRESSED));
				IN_ProcessEvent(&event);
			}
			break;
		case SDL_WINDOWEVENT:
			switch (event.window.event)
			{
			case SDL_WINDOWEVENT_SHOWN:
			case SDL_WINDOWEVENT_EXPOSED:
			case SDL_WINDOWEVENT_RESTORED:
				priv->sdlApp.visible = true;
				break;
			case SDL_WINDOWEVENT_HIDDEN:
			case SDL_WINDOWEVENT_MINIMIZED:
				priv->sdlApp.visible = false;
				break;
			case SDL_WINDOWEVENT_ENTER:
				priv->sdlApp.mouseFocus = true;
				priv->mouse->setActiveFlagState(lwlib::Mouse_ActiveFlag::AppFocus, true);
				break;
			case SDL_WINDOWEVENT_LEAVE:
				priv->sdlApp.mouseFocus = false;
				priv->mouse->setActiveFlagState(lwlib::Mouse_ActiveFlag::AppFocus, false);
				break;
			case SDL_WINDOWEVENT_FOCUS_GAINED:
				priv->sdlApp.keyboardFocus = true;
				lwlib_Keys_KeyboardFocusReturned(priv->keys);
				break;
			case SDL_WINDOWEVENT_FOCUS_LOST:
				priv->sdlApp.keyboardFocus = false;
				break;
			default:
				break;
			}
			break;
		}

		if (event.type != SDL_KEYDOWN && event.type != SDL_KEYUP &&
			(event.type != SDL_MOUSEWHEEL || !lwlib::Imgui::wantsCaptureMouse()))
		{
			IN_ProcessEvent(&event);
		}
	}

#ifndef USE_GLFW
	ED_PendingEvents.clear();
#endif
	lwlib_Keys_ProcessEvent(priv->keys, SDLK_UNKNOWN, false);
}

static void ED_Draw(ED_t ed)
{
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	priv->gl->lockScreen();

	priv->signonImg->drawScaled(priv->gl, 0, 0, 
		screenWidth, screenHeight, false, 0);

	if (priv->activeTool >= 0 && (size_t)priv->activeTool < 
		vec_size(priv->toolPtrs))
	{
		tool = vec_at(priv->toolPtrs, priv->activeTool);
		tool->draw(priv->gl);
	}
#ifndef USE_IMGUI
	priv->edit->draw();
#endif

	priv->gl->unlockScreen();
}

static void ED_LoopMenu(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	while (!priv->quit)
	{
		ED_PollEvents();

		lwlib::Imgui::newFrame(priv->fontSizePercent);
		ED_UpdateInputCapture(ed);

		ED_SendKeyEvents(ed);

		ED_UpdateFrame(ed);
		lwlib::g_frameTimer = lwlib::Timer();

		priv->gl->clearScreen();

		ED_Draw(ed);

		if (priv->activeTool >= 0 && (size_t)priv->activeTool <
			vec_size(priv->toolPtrs))
		{
			vec_at(priv->toolPtrs, priv->activeTool)->drawImgui();
		}
		lwlib::Imgui::drawUi();
		lwlib::Imgui::render();

		priv->gl->updateScreen();
		SDL_Delay(8);
	}
}

static void ED_DarkenBackdrop(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (priv->signonImg == NULL)
	{
#ifdef USE_SHADING
		GenerateShadeTable(0, 0, 0, gamepal, 0);
#endif

		priv->signonImg = priv->picViewer->getPicImg(CREDITSPIC);
		priv->signonImg->scaleIntensity(192);
	}
}

void ED_LaunchMenu(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	priv->edit->setActive(lwlib::Imgui::initialEditToolPanelVisible());
	if (priv->picker->imguiOpen() !=
		lwlib::Imgui::initialPickerToolPanelVisible())
	{
		priv->picker->toggleImgui();
	}
	ED_DarkenBackdrop(ed);
	ED_LoopMenu(ed);
}

const char *ED_SpriteName(ED_t ed, int index)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return vec_at(priv->sprites, index).name;
}

int ED_NumSprites(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return vec_size(priv->sprites);
}

short ED_SpriteNum(ED_t ed, const char *name)
{
	short spriteNum;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (lwlib_StrMapContains(&priv->spriteMap, name))
	{
		spriteNum = (short)lwlib_StrMapElem(&priv->spriteMap, name);
	}
	else
	{
		spriteNum = -1;
		sscanf(name, "%hd", &spriteNum);
	}

	return spriteNum;
}

ED_StatInfo_t *ED_GetStatInfos(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &vec_at(priv->statInfos, 0);
}

ED_LightInfoSeq_t ED_LightInfos(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return priv->lightInfos;
}

ED_LightInfo_t *ED_LightInfo(ED_t ed, int lightId)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (lightId < 0 || (size_t)lightId >= vec_size(priv->lightInfos))
	{
		return nullptr;
	}

	return &vec_at(priv->lightInfos, lightId);
}

int ED_ActorStatInfo(ED_t ed, int actor)
{
	int type;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (lwlib_IntMapContains(&priv->statInfoMap, actor))
	{
		type = (int)lwlib_IntMapElem(&priv->statInfoMap, actor);
	}
	else
	{
		type = -1;
	}

	return type;
}

ED_SpriteSeq_t *ED_Sprites(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->sprites;
}

ED_ThinkFunc_t ED_ThinkFunc(ED_t ed, const char *name)
{
	int stateHandlerNum;
	ED_ThinkFunc_t thinkFunc;
	ED_StateHandler_t *stateHandler;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	thinkFunc = NULL;
	if (lwlib_StrMapContains(&priv->stateHandlerMap, name))
	{
		stateHandlerNum = (int)lwlib_StrMapElem(&priv->stateHandlerMap, name);
		stateHandler = &priv->stateHandlers[stateHandlerNum];
		thinkFunc = stateHandler->thinkFunc;
	}

	return thinkFunc;
}

ED_Spawn_t *ED_ActorSpawn(ED_t ed, int actor)
{
	ED_Spawn_t *spawn;
	int spawnNum;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	spawn = NULL;
	if (lwlib_IntMapContains(&priv->spawnMap, actor))
	{
		spawnNum = (int)lwlib_IntMapElem(&priv->spawnMap, actor);
		spawn = &vec_at(priv->spawns, spawnNum);
	}

	return spawn;
}

ED_Spawn_t *ED_SpawnByEnemyName(ED_t ed, const char *name, int dir)
{
	int i;
	ED_Spawn_t *spawn;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	for (i = 0; (size_t)i < vec_size(priv->spawns); i++)
	{
		spawn = &vec_at(priv->spawns, i);
		if (strcmp(spawn->enemyName, name) == 0 && 
			(dir == -1 || spawn->dir == dir))
		{
			return spawn;
		}
	}

	return NULL;
}

void ED_SetVideoMode(ED_t ed)
{
	lwlib::Gl_Screen_t glScreen;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_Zero(glScreen);
	glScreen.width = screenWidth;
	glScreen.height = screenHeight;
	glScreen.bits = screenBits;
	glScreen.fullscreen = fullscreen;
#ifndef SDL_TRUE_COLOR
	glScreen.palette = gamepal;
#endif
	priv->gl->setVideoMode(&glScreen);
	screenSurf = glScreen.screenSurf;
	//usedoublebuffering = glScreen.isDoubleBuffered;
}

void ED_InitGl(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	priv->gl->init();
}

ED_EnemyConfig_t *ED_EnemyConfig(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->enemyConfig;
}

ED_ProjIndex_t ED_ProjIndex(ED_t ed, const char *name)
{
	ED_ProjIndex_t projNum;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	projNum = 0;
	if (lwlib_StrMapContains(&priv->projMap, name))
	{
		projNum = (int)lwlib_StrMapElem(&priv->projMap, name) + 1;
	}

	return projNum;
}

const ED_Proj_t *ED_Proj(ED_t ed, const char *name)
{
	ED_Proj_t *proj;
	ED_ProjIndex_t projIndex;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	proj = NULL;

	projIndex = ED_ProjIndex(ed, name);
	if (projIndex != 0)
	{
		proj = &vec_at(priv->projs, projIndex - 1);
	}

	return proj;
}

const ED_Proj_t *ED_Projs(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &vec_at(priv->projs, 0);
}

const ED_Proj_t *ED_ProjByIndex(ED_t ed, ED_ProjIndex_t projIndex)
{
	static const ED_Proj_t dummy = { { 0 } };
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (projIndex == 0)
	{
		return &dummy;
	}

	return &vec_at(priv->projs, projIndex - 1);
}

int ED_ProjPhysIndex(ED_t ed, const char *name)
{
	int projPhysNum;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	projPhysNum = -1;
	if (lwlib_StrMapContains(&priv->projPhysMap, name))
	{
		projPhysNum = (int)lwlib_StrMapElem(&priv->projPhysMap, name);
	}

	return projPhysNum;
}

const ED_ProjPhys_t *ED_ProjPhys(ED_t ed, const char *name)
{
	int projPhysIndex;
	ED_ProjPhys_t *projPhys;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	projPhys = NULL;

	projPhysIndex = ED_ProjPhysIndex(ed, name);
	if (projPhysIndex != -1)
	{
		projPhys = &vec_at(priv->projPhysSeq, projPhysIndex);
	}

	return projPhys;
}

ED_Inject_t *ED_Inject(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->inject;
}

int ED_StatInfoByName(ED_t ed, const char *name)
{
	int i;
	ED_StatInfo_t *statInfo;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	for (i = 0; (size_t)i < vec_size(priv->statInfos); i++)
	{
		statInfo = &vec_at(priv->statInfos, i);
		if (strcmp(statInfo->name, name) == 0)
		{
			return i;
		}
	}

	return -1;
}

int ED_FindFreeActor(ED_t ed)
{
	int actor;
	int endActorCode;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	endActorCode = priv->tileInfo.firstWallPatchActor;

	for (actor = 23; actor < endActorCode; actor++)
	{
		if (actor == DEADGUARDTILE || (actor >= ICONARROWS && 
			actor <= KEY4ENEMYBLOCK))
		{
			continue;
		}

		if (!lwlib_IntMapContains(&priv->statInfoMap, actor) &&
			!lwlib_IntMapContains(&priv->spawnMap, actor))
		{
			break;
		}
	}

	if (actor == endActorCode)
	{
		return 0;
	}

	return actor;
}

bool ED_AddStatInfo(ED_t ed, ED_StatInfo_t statInfo)
{
	int actor, terminalIndex;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	actor = ED_FindFreeActor(ed);
	if (actor == 0)
	{
		return false;
	}

	assert(vec_size(priv->statInfos) > 0);
	terminalIndex = vec_size(priv->statInfos) - 1;

	vec_push(priv->statInfos, ED_StatInfo_t, statInfo);

	vec_top(priv->statInfos) = vec_at(priv->statInfos, 
		terminalIndex);

	statInfo.actor = actor;
	lwlib_IntMapInsert(&priv->statInfoMap, actor, 
		(lwlib_Word_t)terminalIndex);
	vec_at(priv->statInfos, terminalIndex) = statInfo;
	return true;
}

ED_SoundIndex_t ED_SoundIndex(ED_t ed, const char *name)
{
	int i;
	ED_SoundIndex_t soundIndex;
	ED_SoundIndex_t randomSoundIndex;
	ED_RandomSound_t *randomSound;
	lwlib_Str_t *soundDef;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (name == NULL)
	{
		return -1;
	}

	if (lwlib_StrMapContains(&priv->randomSoundMap, name))
	{
		randomSoundIndex = (int)lwlib_StrMapElem(
			&priv->randomSoundMap, name);
		randomSound = &vec_at(priv->randomSounds, randomSoundIndex);

		const int n = vec_size(randomSound->soundDefs);
		if (n > 0)
		{
			i = lwlib_RandInt(n);
			if (i >= n)
			{
				i = n - 1;
			}
			soundDef = &vec_at(randomSound->soundDefs, i);
			name = soundDef->v;
		}
	}

	soundIndex = -1;
	if (lwlib_StrMapContains(&priv->soundMap, name))
	{
		soundIndex = (int)lwlib_StrMapElem(&priv->soundMap, name);
	}

	return soundIndex;
}

ED_Sound_t *ED_Sound(ED_t ed, const char *name)
{
	ED_Sound_t *sound;
	ED_SoundIndex_t soundIndex;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	sound = NULL;

	soundIndex = ED_SoundIndex(ed, name);
	if (soundIndex != -1)
	{
		sound = &vec_at(priv->sounds, soundIndex);
	}

	return sound;
}

ED_Sound_t *ED_Sounds(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &vec_at(priv->sounds, 0);
}

int ED_NumSounds(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return vec_size(priv->sounds);
}

ED_BonusIndex_t ED_BonusIndex(ED_t ed, const char *name)
{
	ED_BonusIndex_t bonusIndex;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	bonusIndex = -1;
	if (lwlib_StrMapContains(&priv->bonusMap, name))
	{
		bonusIndex = (int)lwlib_StrMapElem(&priv->bonusMap, name);
	}

	return bonusIndex;
}

ED_Bonus_t *ED_Bonus(ED_t ed, const char *name)
{
	ED_Bonus_t *bonus;
	ED_BonusIndex_t bonusIndex;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	bonus = NULL;

	bonusIndex = ED_BonusIndex(ed, name);
	if (bonusIndex != -1)
	{
		bonus = &vec_at(priv->bonuses, bonusIndex);
	}

	return bonus;
}

ED_Bonus_t *ED_Bonuses(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &vec_at(priv->bonuses, 0);
}

int ED_NumBonuses(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return vec_size(priv->bonuses);
}

const char *ED_FootStepByFloorTile(ED_t ed, int floorTile)
{
	int footStepIndex;
	ED_FootStep_t *footStep;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (lwlib_IntMapContains(&priv->footStepMap, floorTile))
	{
		footStepIndex = (int)lwlib_IntMapElem(&priv->footStepMap,
			floorTile);
		footStep = &vec_at(priv->footSteps, footStepIndex);

		return footStep->soundDef;
	}

	return NULL;
}

int ED_ReplaceSprite(const ED_Enemy_t *enemy, int shapenum)
{
	if (lwlib_IntMapContains(&enemy->spriteReplMap, shapenum))
	{
		shapenum = (int)lwlib_IntMapElem(&enemy->spriteReplMap, shapenum);
	}
	return shapenum;
}

ED_VSWAPInfo_t *ED_GetVSWAPInfo(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->vswapInfo;
}

ED_TileInfo_t *ED_GetTileInfo(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->tileInfo;
}

int ED_FirstPatchTile(ED_t ed)
{
	return (ED_GetVSWAPInfo(ed)->wallPatchStart / 2) + 1;
}

int ED_LastPatchTile(ED_t ed)
{
	return ((ED_GetVSWAPInfo(ed)->skyStart + 1) / 2) - 1;
}

bool ED_PatchPicIsGlow(int patchpic)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return (priv->vswapInfo.glowPatchStart != 0 &&
		patchpic >= priv->vswapInfo.glowPatchStart &&
		patchpic <= priv->vswapInfo.glowPatchEnd);
}

int ED_AnimateWallTile(ED_t ed, int tile)
{
	int index;
	ED_AnimatedWallTile_t *animatedWallTile;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	index = priv->vswapInfo.animatedWallTileMap[tile];
	if (index != 0)
	{
		index--;
		animatedWallTile = &vec_at(priv->vswapInfo.animatedWallTiles,
			index);
		tile = animatedWallTile->animStartTile + 
			((gamestate.TimeCount / animatedWallTile->animTics) % 
			animatedWallTile->animNumTiles);
	}

	return tile;
}

void ED_StatInfoReport(ED_t ed)
{
    int i;
    int spriteNum;
    ED_StatInfo_t *statInfo;
	ED_Spawn_t *spawn;
    lwlib_GetPrivAssert(ED_Priv_t, ed);

    printf("static objects\n");
    for (i = 0; (size_t)i < vec_size(priv->statInfos); i++)
    {
        statInfo = &vec_at(priv->statInfos, i);
        spriteNum = lwlib_StrMapElem(&priv->spriteMap, statInfo->picnum);
        printf("%d - %s (%s: %d)\n", statInfo->actor, statInfo->name.v, statInfo->picnum.v,
               spriteNum);
    }

    printf("actors\n");
    for (i = 0; (size_t)i < vec_size(priv->spawns); i++)
    {
        spawn = &vec_at(priv->spawns, i);
        printf("%d - %s", spawn->actor, spawn->enemyName.v);
        if (spawn->dir != 8)
        {
            printf(", dir %d", spawn->dir);
        }
        if (spawn->patrol)
        {
            printf(", patrol");
        }
        printf("\n");
    }
}

int ED_StatInfoPickerTile(ED_t ed, int statInfoNum)
{
	int tile;
	ED_StatInfo_t *statInfo;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (statInfoNum < 0 || (size_t)statInfoNum >= vec_size(priv->statInfos))
	{
		return -1;
	}

	statInfo = &vec_at(priv->statInfos, statInfoNum);

	tile = ED_SPR(statInfo->picnum);
	if (tile == -1)
	{
		return -1;
	}

	tile += PMSpriteStart;
	return tile;
}

bool ED_StatInfoPicNum(ED_t ed, int statInfoNum, std::string &picnum)
{
	ED_StatInfo_t *statInfo;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (statInfoNum < 0 || (size_t)statInfoNum >= vec_size(priv->statInfos))
	{
		return false;
	}

	statInfo = &vec_at(priv->statInfos, statInfoNum);
	picnum = statInfo->picnum;
	return true;
}

ED_StatInfo_t *ED_StatInfo(ED_t ed, int statInfoNum)
{
	ED_StatInfo_t *statInfo;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (statInfoNum < 0 || (size_t)statInfoNum >= vec_size(priv->statInfos))
	{
		return nullptr;
	}

	statInfo = &vec_at(priv->statInfos, statInfoNum);
    return statInfo;
}

int ED_SpawnPickerTile(ED_t ed, int spawnNum)
{
	int spriteNum;
	ED_Spawn_t *spawn;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (spawnNum < 0 || (size_t)spawnNum >= vec_size(priv->spawns))
	{
		return -1;
	}

	spawn = &vec_at(priv->spawns, spawnNum);

	spriteNum = ED_SpriteNum(ed, spawn->startState);
	if (spriteNum == -1)
	{
		return 0;
	}

	return spriteNum + PMSpriteStart;
}

bool ED_SpawnStartState(ED_t ed, int spawnNum, std::string &name)
{
	ED_Spawn_t *spawn;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (spawnNum < 0 || (size_t)spawnNum >= vec_size(priv->spawns))
	{
		return false;
	}

	spawn = &vec_at(priv->spawns, spawnNum);
	name = spawn->startState;
	return true;
}

ED_Spawn_t *ED_Spawn(ED_t ed, int spawnNum)
{
	ED_Spawn_t *spawn;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (spawnNum < 0 || (size_t)spawnNum >= vec_size(priv->spawns))
	{
		return nullptr;
	}

	spawn = &vec_at(priv->spawns, spawnNum);
	return spawn;
}

lwlib_Str_t ED_SpawnPickerInfoString(ED_t ed, int spawnNum)
{
	ED_Spawn_t *spawn;
	lwlib_String_t infoStr;
	lwlib_String_t tmpStr[2];
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (spawnNum < 0 || (size_t)spawnNum >= vec_size(priv->spawns))
	{
		return lwlib_Str("");
	}

	spawn = &vec_at(priv->spawns, spawnNum);

	lwlib_Snprintf(infoStr, "actor: %d, %s", spawnNum, spawn->enemyName.v);
	if (spawn->dir != 8)
	{
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], ", dir %d", spawn->dir);
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
	}
	if (spawn->patrol)
	{
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_StrCopy(tmpStr[1], ", patrol");
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
	}
	if (spawn->skill > 0 && spawn->skill < 4)
	{
		const char *skillNames[4] = { "baby", "easy", "medium", "hard" };
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], ", skill %s", skillNames[spawn->skill]);
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0].v, tmpStr[1].v);
	}

	return lwlib_Str(infoStr);
}

int ED_MoveStatInfo(ED_t ed, int statInfoNum, int move)
{
	int i;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	assert(statInfoNum >= 0 && (size_t)statInfoNum < vec_size(priv->statInfos));
	
	for (i = 0; i < abs(move); i++)
	{
		if (move > 0)
		{
			if (vec_size(priv->statInfos) > 1 && 
				(size_t)statInfoNum < vec_size(priv->statInfos) - 1)
			{
				lwlib_IntMapInsert(&priv->statInfoMap, 
					vec_at(priv->statInfos, statInfoNum).actor,
					statInfoNum + 1);

				lwlib_IntMapInsert(&priv->statInfoMap, 
					vec_at(priv->statInfos, statInfoNum + 1).actor,
					statInfoNum);

				lwlib_Swap(vec_at(priv->statInfos, statInfoNum), 
					vec_at(priv->statInfos, statInfoNum + 1),
					ED_StatInfo_t);
				statInfoNum++;
			}
		}
		else
		{
			if (statInfoNum > 0)
			{
				lwlib_IntMapInsert(&priv->statInfoMap, 
					vec_at(priv->statInfos, statInfoNum).actor,
					statInfoNum - 1);

				lwlib_IntMapInsert(&priv->statInfoMap, 
					vec_at(priv->statInfos, statInfoNum - 1).actor,
					statInfoNum);

				lwlib_Swap(vec_at(priv->statInfos, statInfoNum), 
					vec_at(priv->statInfos, statInfoNum - 1),
					ED_StatInfo_t);
				statInfoNum--;
			}
		}
	}

	return statInfoNum;
}

ED_SpawnSeq_t ED_Spawns(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return priv->spawns;
}

void ED_InsertSpawn(ED_t ed, ED_Spawn_t spawn)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_IntMapInsert(&priv->spawnMap, spawn.actor, (lwlib_Word_t)
		vec_size(priv->spawns));
	vec_push(priv->spawns, ED_Spawn_t, spawn);
}

void ED_InsertSound(ED_t ed, ED_Sound_t sound)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_StrMapInsert(&priv->soundMap, sound.name, (lwlib_Word_t)
		vec_size(priv->sounds));
	vec_push(priv->sounds, ED_Sound_t, sound);

	ASM_Audiosegs = (sample *)realloc(ASM_Audiosegs, sizeof(sample) * 
		vec_size(priv->sounds));
	lwlib_Zero(ASM_Audiosegs[vec_size(priv->sounds) - 1]);
}

ED_Ambient_t *ED_ActorAmbient(ED_t ed, int tile)
{
	int ambientIndex;
	ED_Ambient_t *ambient;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ambient = NULL;

	if (lwlib_IntMapContains(&priv->ambientMap, tile))
	{
		ambientIndex = (int)lwlib_IntMapElem(&priv->ambientMap, tile);
		ambient = &vec_at(priv->ambients, ambientIndex);
	}

	return ambient;
}

ED_Ambient_t *ED_Ambients(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &vec_at(priv->ambients, 0);
}

int ED_NumAmbients(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return vec_size(priv->ambients);
}

void ED_ResetAmbients(ED_t ed)
{
	int i;
	ED_Ambient_t *ambient;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	for (i = 0; (size_t)i < vec_size(priv->ambients); i++)
	{
		ambient = &vec_at(priv->ambients, i);
		ambient->chan = 0;
		ED_RandomizeAmbientTimePeriod(ed, i);
	}
}

ED_Ambient_t *ED_AmbientByName(ED_t ed, const char *soundName)
{
	int ambientIndex;
	ED_Ambient_t *ambient;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ambient = NULL;

	if (lwlib_StrMapContains(&priv->ambientStrMap, soundName))
	{
		ambientIndex = (int)lwlib_StrMapElem(&priv->ambientStrMap, 
			soundName);
		ambient = &vec_at(priv->ambients, ambientIndex);
	}

	return ambient;
}

void ED_RandomizeAmbientTimePeriod(ED_t ed, int ambientNum)
{
	ED_Ambient_t *ambient;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ambient = &vec_at(priv->ambients, ambientNum);
	ambient->timer = 0;
	ambient->timePeriod = US_RndT_Range(
		ambient->minTimePeriod, ambient->maxTimePeriod);
}

bool ED_ActorIsWallPatch(ED_t ed, int actor)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	if (priv->tileInfo.firstWallPatchActor == 0 &&
		priv->tileInfo.lastWallPatchActor == 0)
		return false;
	return actor >= priv->tileInfo.firstWallPatchActor &&
		actor <= priv->tileInfo.lastWallPatchActor;
}

int ED_ActorToWallPatch(ED_t ed, int actor)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return ED_FirstPatchTile(ed) + (actor - 
		priv->tileInfo.firstWallPatchActor);
}

bool ED_CanBurrowFloor(ED_t ed, int floor)
{
	int i;
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	
	for (i = 0; (size_t)i < vec_size(priv->tileInfo.burrowFloorTiles); i++)
	{
		if (floor == vec_at(priv->tileInfo.burrowFloorTiles, i))
		{
			return true;
		}
	}

	return false;
}

bool ED_FloorIsWater(ED_t ed, int floor)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return floor == priv->tileInfo.waterFloorTile;
}

double ED_RandomConst_Eval(const ED_RandomConst_t *randomConst)
{
	if (randomConst->min == randomConst->max)
	{
		return randomConst->min;
	}
	return US_RndT() * (randomConst->max - randomConst->min) / 255.0 + 
		randomConst->min;
}

int ED_RandomInt_Eval(const ED_RandomInt_t *randomInt)
{
	if (randomInt->min == randomInt->max)
	{
		return randomInt->min;
	}
	return US_RndT() * (randomInt->max - randomInt->min) / 255 + 
		randomInt->min;
}

bool ED_TileIsTruckTile(ED_t ed, int tile)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return tile >= priv->tileInfo.firstTruckTile && 
		tile <= priv->tileInfo.lastTruckTile;
}

ED_SoundIndex_t ED_GetThemedSound(ED_t ed, ED_SoundDef_t soundDef)
{
    bool isWood;
    lwlib_GetPrivAssert(ED_Priv_t, ed);

    isWood = (DOORPAGE_START == priv->tileInfo.woodenDoorStartTile);

    if (strcmp(soundDef, "OPENDOORSND") == 0)
    {
        soundDef = isWood ? "OPENDOORWOODSND" : "OPENDOORMETALSND";
    }
    else if (strcmp(soundDef, "CLOSEDOORSND") == 0)
    {
        soundDef = isWood ? "CLOSEDOORWOODSND" : "CLOSEDOORMETALSND";
    }

    return ED_SND(soundDef);
}

bool ED_ActorIsBreakableWall(ED_t ed, int actor)
{
	return false;
}

int ED_LRPack(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return priv->lrPack;
}

ED_AmbientSettings_t *ED_AmbientSettings(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return &priv->ambientSettings;
}

bool ED_ExtSprPath(ED_t ed, std::string name, std::string &path)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_StrMapKey_t key;
	memset(key, 0, sizeof(key));
	snprintf(key, sizeof(key), "%s", name.c_str());

	if (lwlib_StrMapContains(&priv->extSprMap, key))
	{
		const int ind = (short)lwlib_StrMapElem(&priv->extSprMap, key);
		path = std::string(vec_at(priv->extSprs, ind).path);
		return true;
	}

    path = key;
	return true;
}

lwlib::Img_t read_png(const char *file_name)
{
    FILE *fp = fopen(file_name, "rb");
    if (!fp)
    {
        //std::cerr << "File could not be opened for reading: " << file_name << std::endl;
        return nullptr;
    }

    unsigned char sig[8];
    fread(sig, 1, 8, fp);
    if (!png_check_sig(sig, 8))
        return nullptr;   /* bad signature */

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png)
    {
        std::cerr << "png_create_read_struct failed" << std::endl;
        fclose(fp);
        return nullptr;
    }

    png_infop info = png_create_info_struct(png);
    if (!info)
    {
        std::cerr << "png_create_info_struct failed" << std::endl;
        png_destroy_read_struct(&png, nullptr, nullptr);
        fclose(fp);
        return nullptr;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        std::cerr << "Error during init_io" << std::endl;
        png_destroy_read_struct(&png, &info, nullptr);
        fclose(fp);
        return nullptr;
    }

    png_init_io(png, fp);
    png_set_sig_bytes(png, 8);
    png_read_info(png, info);

    int width = png_get_image_width(png, info);
    int height = png_get_image_height(png, info);
    png_byte bit_depth = png_get_bit_depth(png, info);
    png_byte color_type = png_get_color_type(png, info);

    //std::cout << "Width: " << width << ", Height: " << height << ", Bit Depth: " << (int)bit_depth << std::endl;
    //printf("color-type = %02x\n", (int)color_type);

    // Check that the image is in 8-bit color format
    if (bit_depth != 8 ||
        (color_type != PNG_COLOR_TYPE_PALETTE && color_type != PNG_COLOR_TYPE_RGBA &&
         color_type != PNG_COLOR_TYPE_RGB))
    {
        std::cerr << "Unsupported format: Bit depth must be 8 and color type must be PALETTE/RGB/RGBA." << std::endl;
        std::cerr << ".. while loading file at path: " << file_name << std::endl;
        png_destroy_read_struct(&png, &info, nullptr);
        fclose(fp);
        return nullptr;
    }

    png_read_update_info(png, info); // Update info structure for reading

    png_uint_32 rowbytes;
    rowbytes = png_get_rowbytes(png, info);

    // 8-bit palette PNG
    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        png_colorp palette;
        int num_palette;
        png_get_PLTE(png, info, &palette, &num_palette);

        unsigned char background_index = 0xff;
        png_color_16p background_color;
        if (png_get_bKGD(png, info, &background_color)) {
            background_index = background_color->index;
            //printf("bkgd - %d\n", (int)background_color->index);
        }

        png_bytep *row_pointers = (png_bytep *)malloc(sizeof(png_bytep) * height);
        for (int y = 0; y < height; y++)
        {
            row_pointers[y] = (png_byte *)malloc(png_get_rowbytes(png, info));
        }

        png_read_image(png, row_pointers);

        unsigned char *image_data = reinterpret_cast<unsigned char *>(malloc(width * height * 4));
        for (int y = 0; y < height; y++)
        {
            png_bytep row = row_pointers[y];
            for (int x = 0; x < width; x++)
            {
                unsigned char index = row[x];
                image_data[(y * width + x) * 4] = palette[index].red;
                image_data[(y * width + x) * 4 + 1] = palette[index].green;
                image_data[(y * width + x) * 4 + 2] = palette[index].blue;
                image_data[(y * width + x) * 4 + 3] = (index == background_index ? 0 : 0xff);
            }
        }

        png_read_end(png, NULL);

        for (int y = 0; y < height; y++) {
            free(row_pointers[y]);
        }
        free(row_pointers);

        auto img = new lwlib::Img();
        img->fromSource(image_data, width, height, 4,
                        rowbytes, true, gamepal);

        fclose(fp);
        return img;
    }
    // 8-bit RGB/RGBA

    unsigned char *image_data_walpha = nullptr;
    png_uint_32 rowbytes_walpha = 0;
    if (color_type == PNG_COLOR_TYPE_RGB)
    {
        //std::cerr << "RGB format file: " << file_name << std::endl;
        // from 192 to 256 bytes per row to include alpha channel
        rowbytes_walpha = width * 4;
        image_data_walpha =
            reinterpret_cast<unsigned char *>(malloc(rowbytes_walpha * height));
    }

    // Create a vector to hold the pixel data
    unsigned char *image_data = reinterpret_cast<unsigned char *>(malloc(rowbytes * height));

    // Read the image data into row pointers
    std::vector<png_bytep> row_pointers(height);
    for (int y = 0; y < height; y++)
    {
        row_pointers[y] = &image_data[y * rowbytes]; // Point to the correct row in image_data
    }

    png_read_image(png, row_pointers.data());
    png_read_end(png, NULL);

    // set alpha channel data
    const unsigned char transparent_pixel[4] = {0x98, 0x0, 0x88, 0xff};
    if (image_data_walpha != nullptr)
    {
        for (int x = 0; x < width; ++x)
        {
            for (int y = 0; y < height; ++y)
            {
                size_t offset = y * rowbytes_walpha + x * 4;
                memcpy(image_data_walpha + offset, image_data + y * rowbytes + x * 3, 3);
                image_data_walpha[offset + 3] = 0xff; // default alpha

                if (memcmp(image_data_walpha + offset, transparent_pixel, 4) == 0)
                {
                    image_data_walpha[offset + 3] = 0x00;
                }
            }
        }

        std::swap(image_data, image_data_walpha);
        std::swap(rowbytes, rowbytes_walpha);
        free(image_data_walpha);
    }
    else
    {
        for (int x = 0; x < width; ++x)
        {
            for (int y = 0; y < height; ++y)
            {
                size_t offset = y * rowbytes + x * 4;
                if (memcmp(image_data + offset, transparent_pixel, 4) == 0)
                {
                    image_data[offset + 3] = 0x00;
                }
            }
        }
    }

    auto img = new lwlib::Img();
    img->fromSource(image_data, width, height, 4,
                    rowbytes, true, gamepal);
    //img->expandPalette(true);

    fclose(fp);

    // Now 'image_data' contains the pixel data in row-major order
    // Example access: Get the pixel value at (x, y)
    // unsigned char pixel_value = image_data[y * width + x];  // Grayscale value
    return img;
}

bool ED_NbRemapTile(ED_t ed, short &maptile, bool mapToWallId, bool mapToFloorId)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
    return priv->nbTileMapping.RemapTile(maptile, mapToWallId, mapToFloorId);
}

lwlib::Img_t ED_ExtTextureImg(ED_t ed, short maptile, std::optional<bool> vertwall, bool mapToFloorId, bool useCeilTex)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	lwlib::Img_t img = NULL;

    std::stringstream ss;
    bool mappedToWall = false;
    if (priv->nbTileMapping.RemapTile(maptile, !mapToFloorId, mapToFloorId))
        mappedToWall = true;
    else if (!priv->nbTileMapping.RemapTile(maptile, false, false))
        return NULL;

    ss << maptile;
    if (mappedToWall)
	{
        if (useCeilTex)
        {
            ss << "_ceil";
        }
		ss << "_wid";
	}
    if (vertwall.has_value())
    {
        ss << "_" << (vertwall.value() ? "vert" : "horiz");
    }
    const std::string name = ss.str();

	std::string path;
    static std::map<std::string, lwlib::Img_t> m;
    if (m.find(name) == m.end())
    {
        path = (priv->nonPODDataPtr->gameSpecificDataPath / "textures" / (name + ".png")).string();
        img = read_png(path.c_str());
        m[name] = img;
	}
    else
    {
        img = m[name];
    }

	return img;
}

lwlib::Img_t ED_ExtSprImg(ED_t ed, std::string name, lwlib::NbInfoEnums::MarkerInfoId mrkid)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	lwlib::Img_t img = NULL;

    if (mrkid != lwlib::NbInfoEnums::mrk_NONE)
    {
        char path[32] = {};
        snprintf(path, sizeof(path) - 1, "%d_mrk", static_cast<int>(mrkid));
        name = path;
    }
    
    std::string path;
    static std::map<std::string, lwlib::Img_t> m;
    if (m.find(name) == m.end())
    {
        // first try for PNG on the key
        path = (priv->nonPODDataPtr->gameSpecificDataPath / "sprites" / (name + ".png")).string();
        img = read_png(path.c_str());

        if (img == nullptr && ED_ExtSprPath(ed, name, path))
        {
            path = (priv->nonPODDataPtr->gameSpecificDataPath / "sprites" / (path + ".bmp")).string();

            SDL_Surface *surf = SDL_LoadBMP(path.c_str());
            if (surf != NULL)
            {
                byte *source = lwlib_CallocMany(byte,
                    TEXTURESIZE * TEXTURESIZE);
                memcpy(source, surf->pixels, TEXTURESIZE * TEXTURESIZE);
                img = new lwlib::Img();
                img->fromSource(source, TEXTURESIZE, TEXTURESIZE, 1,
                    TEXTURESIZE, true, gamepal);
                img->expandPalette(true);
            }
        }
        m[name] = img;
	}
    else
    {
        img = m[name];
    }

	return img;
}

const char *ED_GameExtension(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return priv->gameExt;
}

ED_State_t *ED_StateForSpawn(ED_t ed, const ED_Spawn_t &spawn)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	static std::map<std::string, ED_State_t*> m;
    auto it = m.find(spawn.startState.v);
	if (it != m.end())
		return it->second;
	
	ED_State_t state;
	lwlib_Zero(state);
	state.rotate = spawn.rotate;
	memcpy(state.shapenum, spawn.startState, sizeof(state.shapenum));
	m[spawn.startState.v] = new ED_State_t(state);

	return m.find(spawn.startState.v)->second;
}

int ED_MapPlanes(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return priv->mapPlanes;
}
