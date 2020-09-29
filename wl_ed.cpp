//
//	WL Edit
//	WL_ED.cpp - Game Editor
//	By Linux Wolf - Team RayCAST
//

#include <map>
#include <string>
#include "lw_glfw.h"
#include "lw.h"
#include "lw_command.h"
#include "lw_uwmftool.h"
#include "wl_def.h"
#include "wl_shade.h"

#define ED_FONTPATH "editor/textures/ui/font.tga"
#ifdef EDITSTATE_FILE
#define ED_STATEFILE EDITSTATE_FILE
#else
#define ED_STATEFILE "editstate.wle"
#endif

typedef enum ED_ToolId_e
{
	ED_ToolId_UwmfTool,
	ED_ToolId_MapTool,
	ED_ToolId_TileViewer,
	ED_ToolId_PicViewer,
	ED_ToolId_Picker,
	ED_ToolId_UwefPicker,
	ED_ToolId_Last = ED_ToolId_Picker,
} ED_ToolId_t;

lwlib_EnumStr(
	ED_ToolId,
	"uwmfTool",
	"mapTool",
	"tileViewer",
	"picViewer",
	"picker",
	"uwefPicker",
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

typedef struct ED_CommandSet_s
{
	lwlib::Command *quit;
	lwlib::CommandPtrVec_t all;
} ED_CommandSet_t;

using WxKey = std::pair<wxChar,int>;

typedef struct ED_Priv_s
{
	lwlib::Gl *gl;
	lwlib::Font *font;
	lwlib::Edit *edit;
	lwlib_Keys_t keys;
	lwlib::ColorRemap *colorRemap;
	SDL_Color *palette;
	lwlib::Edit_Persist_t persist;
	bool quit;
	ED_SpriteSeq_t sprites;
	lwlib_StrMap_t spriteMap;
	ED_ExtSprSeq_t extSprs;
	lwlib_StrMap_t extSprMap;
	ED_StatInfoSeq_t statInfos;
	lwlib_IntMap_t statInfoMap;
	lwlib::MapTool *mapTool;
	UwmfToolLib::UwmfTool *uwmfTool;
	lwlib::Picker *picker;
	lwlib::ToolPtrSeq_t toolPtrs;
	ED_ToolId_t activeTool;
	ED_ToolId_t lastActiveTool;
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
	ED_CommandSet_t commandSet;
	UwefPickerLib::Picker *uwefPicker;
	UwefDoc::Document *uwefDoc;
	ResourceLib::ResourceInfoMan *resourceInfoMan;
	ResourceLib::ResourceMgr *resourceMgr;
	bool lastEditActive;
	std::vector<SDL_Event> *keyEvents;
	std::vector<WxKey> *wxKeyEvents;
} ED_Priv_t;

extern byte signon[];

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
}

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

static void ED_CommandSet_AddToEdit(ED_t ed, lwlib::Edit *edit)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_Edit_AddGroup(edit, "quit",
		priv->commandSet.quit->addToEdit(edit));
}

static void ED_AddToEdit(ED_t ed, lwlib::Edit *edit)
{
	int i;
	const char *toolName;
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	edit->navigateTop();
	lwlib_Edit_AddVec(edit, "sprites", priv->sprites, 
		NULL, NULL, ED_Sprite_AddToEdit);
	lwlib_Edit_AddVec(edit, "extSprs", priv->extSprs, 
		NULL, NULL, ED_ExtSpr_AddToEdit);
	edit->addPersistGroup(&priv->persist);
	lwlib_Edit_AddVec(edit, "statInfos", priv->statInfos, 
		NULL, NULL, ED_StatInfo_AddToEdit);
	lwlib_Edit_AddVec(edit, "spawns", priv->spawns,
		NULL, NULL, ED_Spawn_AddToEdit);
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
	lwlib_Edit_AddGroup(edit, "commandSet",
		ED_CommandSet_AddToEdit(ed, edit));
}

static void ED_RefreshEditItems(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	priv->edit->clearItems();
	ED_AddToEdit(ed, priv->edit);
}

static void ED_Load(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_StrCopy(priv->persist.fileName, ED_STATEFILE);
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

	edit->updateFrame();

	if (edit->isActive() != priv->lastEditActive)
	{
		for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
		{
			tool = vec_at(priv->toolPtrs, i);
			tool->handleEditActivation(edit);
		}
	}
	priv->lastEditActive = edit->isActive();

	lwlib_Edit_CheckPersist(priv->persist, 
		ED_AddToEdit(ed, fsEdit));
}

static void ED_UpdateFrame(ED_t ed)
{
	int i;
	lwlib::Tool *tool, *lastTool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ED_UpdateEdit(ed, priv->edit);

	vec_repeat(priv->commandSet.all, lwlib::CommandPtr_t,
		x->processEvents(priv->keys, priv->mouse));

refresh:
	for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
	{
		tool = vec_at(priv->toolPtrs, i);
		if (priv->activeTool == i)
		{
			lastTool = vec_at(priv->toolPtrs, priv->lastActiveTool);
			if (!tool->started())
			{
				if (priv->activeTool != priv->lastActiveTool)
				{
					assert(lastTool->started());
					lastTool->exited();
				}
				tool->startup();
				tool->entered();
			}
			else
			{
				if (priv->activeTool != priv->lastActiveTool)
				{
					lastTool->exited();
					tool->entered();
				}
			}
			priv->lastActiveTool = priv->activeTool;
			tool->updateFrame();
			break;
		}
	}

	priv->mouse->pollState();
	priv->mouse->updateFrame();

	if (priv->commandSet.quit->pending())
	{
		priv->quit = true;
	}

	if (priv->mapTool->pickerPending())
	{
		priv->activeTool = ED_ToolId_Picker;
		goto refresh;
	}

	if (priv->picker->mapToolPending())
	{
		priv->activeTool = ED_ToolId_MapTool;
		goto refresh;
	}

	if (priv->uwmfTool->pickerPending())
	{
		priv->activeTool = ED_ToolId_UwefPicker;
		goto refresh;
	}

	if (priv->uwefPicker->uwmfToolPending())
	{
		priv->activeTool = ED_ToolId_UwmfTool;
		goto refresh;
	}
}

static int ED_PickerDelegateGetDoorTile(void *obj, int lock)
{
	ED_Priv_t *priv = (ED_Priv_t *)obj;
	return priv->mapTool->getPickerDoorTile(lock);
}

ED_t ED_New(void)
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

	priv->gl = new lwlib::Gl();

	priv->keys = lwlib_Keys_New();
	priv->colorRemap = new lwlib::ColorRemap();

	priv->palette = gamepal;

	priv->font = new lwlib::Font(ED_FONTPATH, priv->palette);
	priv->font->setColorRemap(priv->colorRemap);
	priv->font->setGl(priv->gl);

	priv->edit = new lwlib::Edit();
	priv->edit->setKeys(priv->keys);
	priv->edit->setFont(priv->font);

	priv->mouse = new lwlib::Mouse(
		lwlib::vec2i(screenWidth, screenHeight));
	priv->mouse->setEdit(priv->edit);

	tileViewer = new lwlib::TileViewer();
	tileViewer->setGl(priv->gl);
	tileViewer->setKeys(priv->keys);
	tileViewer->setFont(priv->font);
	tileViewer->setPalette(priv->palette);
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
		lwlib_InitDelegate(getDoorTile, priv, 
			ED_PickerDelegateGetDoorTile);
	}

	priv->commandSet.quit = new lwlib::Command();
	vec_push(priv->commandSet.all, lwlib::CommandPtr_t,
		priv->commandSet.quit);

	{
		FILE *fp = fopen(conf_gamedesc, "r");
		if (fp != NULL)
		{
			priv->uwefDoc = new UwefDoc::Document();
			parse(fp, *(priv->uwefDoc));
			fclose(fp);
		}
	}

	priv->picker = new lwlib::Picker(
		priv->keys,
		priv->gl,
		priv->font,
		priv->edit,
		tileViewer,
		priv->mouse,
		priv->palette,
		pickerDelegateAPI
		);

	priv->mapTool = new lwlib::MapTool(
		priv->gl,
		tileViewer,
		priv->mouse,
		priv->keys,
		priv->edit,
		priv->font,
		priv->picker
		);

	if (priv->uwefDoc)
	{
		priv->resourceInfoMan = new ResourceLib::ResourceInfoMan(*(priv->uwefDoc));
		priv->resourceMgr = new ResourceLib::ResourceMgr(priv->resourceInfoMan);
	}

	priv->uwefPicker = new UwefPickerLib::Picker(
		priv->keys,
		priv->gl,
		priv->font,
		priv->edit,
		priv->mouse,
		priv->uwefDoc,
		priv->resourceMgr
		);
	
	priv->uwmfTool = new UwmfToolLib::UwmfTool(
		priv->gl,
		priv->mouse,
		priv->keys,
		priv->edit,
		priv->font,
		priv->uwefPicker,
		priv->uwefDoc,
		priv->resourceMgr,
		priv->commandSet.quit
		);

	// create generic vector of tools
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->uwmfTool);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->mapTool);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, tileViewer);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->picViewer);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->picker);
	vec_push(priv->toolPtrs, lwlib::ToolPtr_t, priv->uwefPicker);

	ED_Load(ed);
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

	// set activeTool to a sensible default
	for (i = 0; (size_t)i < vec_size(priv->toolPtrs); i++)
	{
		lwlib::ToolPtr_t tool = vec_at(priv->toolPtrs, i);
		if (tool->requestsDefaultRun())
		{
			priv->activeTool = (ED_ToolId_t)i;
			break;
		}
	}
	priv->lastActiveTool = priv->activeTool;

	priv->keyEvents = new std::vector<SDL_Event>;
	priv->wxKeyEvents = new std::vector<WxKey>;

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
		delete priv->uwefDoc;
		delete priv->resourceInfoMan;
		delete priv->resourceMgr;
		free(priv);
	}

	lwlib_Zero(ed);
	return ed;
}

void ED_QueueKeyEvent(SDL_Event sdl_event)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	
	auto &keyEvents = *(priv->keyEvents);
	keyEvents.push_back(sdl_event);
}

void ED_QueueKeyEvent(WxKey wxKey)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	
	auto &keyEvents = *(priv->wxKeyEvents);
	keyEvents.push_back(wxKey);
}

lwlib::Tool& ED_GetActiveTool( ED_ToolID id )
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	if (id == ED_ToolID::ACTIVE)
	{
		if (priv->activeTool >= 0 && (size_t)priv->activeTool < 
			vec_size(priv->toolPtrs))
		{
			auto* ptool = vec_at(priv->toolPtrs, priv->activeTool);
			return *ptool;
		}
	}
	else if (id == ED_ToolID::UWMF)
		return *priv->uwmfTool;
	else if (id == ED_ToolID::PICKER)
		return *priv->uwefPicker;
	else if (id == ED_ToolID::MAPTOOL)
		return *priv->mapTool;
	else if (id == ED_ToolID::W3DPICKER)
		return *priv->picker;

	class NullTool : public lwlib::Tool
	{
	public:
		virtual void draw(lwlib::Gl *gl) { }
		virtual void addToEdit(lwlib::Edit *edit) { }
		virtual void updateEdit(lwlib::Edit *edit) { }
		virtual void updateFrame() { }
	};
	static NullTool nullTool;
	return nullTool;
}

ED_ToolID ED_GetActiveToolID()
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	static const std::map< ED_ToolId_t, ED_ToolID > m = {
		{ ED_ToolId_UwmfTool, ED_ToolID::UWMF },
		{ ED_ToolId_UwefPicker, ED_ToolID::PICKER },
		{ ED_ToolId_MapTool, ED_ToolID::MAPTOOL },
		{ ED_ToolId_Picker, ED_ToolID::W3DPICKER },
	};

	auto it = m.find( priv->activeTool );
	return ( it != m.end() ? it->second : ED_ToolID::ACTIVE );
}

UwmfToolLib::UwmfTool& ED_GetUwmfTool()
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return *priv->uwmfTool;
}

lwlib::MapTool& ED_GetMapTool()
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return *priv->mapTool;
}

lwlib::Picker& ED_GetPicker()
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	return *priv->picker;
}

void ED_SendKeyEvents(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_Keys_ResetTransientEvents(priv->keys);

#ifdef USE_WX
	auto &keyEvents = *(priv->keyEvents);
	for (auto event : keyEvents)
#endif
#ifdef USE_GLFW
	SDL_Event event;
	lwlib::Glfw::pollEvents();
	while (lwlib::Glfw::nextEvent(event))
#endif
#ifdef USE_SDLWM
	SDL_Event event;
	while (SDL_PollEvent(&event))
#endif
	{
		switch (event.type)
		{
		case SDL_KEYDOWN:
		case SDL_KEYUP:
			lwlib_Keys_ProcessEvent(priv->keys, 
				event.key.keysym.sym, 
				(event.key.state == SDL_PRESSED));
			break;
		case SDL_ACTIVEEVENT:
			if (event.active.state & SDL_APPACTIVE)
			{
				if (event.active.gain)
				{
					priv->sdlApp.visible = true;
				}
				else
				{
					priv->sdlApp.visible = false;
				}
			}
			if (event.active.state & SDL_APPMOUSEFOCUS)
			{
				if (event.active.gain)
				{
					priv->sdlApp.mouseFocus = true;
					priv->mouse->setActiveFlagState(
						lwlib::Mouse_ActiveFlag::AppFocus, true);
				}
				else
				{
					priv->sdlApp.mouseFocus = false;
					priv->mouse->setActiveFlagState(
						lwlib::Mouse_ActiveFlag::AppFocus, false);
				}
			}
			if (event.active.state & SDL_APPINPUTFOCUS)
			{
				if (event.active.gain)
				{
					priv->sdlApp.keyboardFocus = true;
					lwlib_Keys_KeyboardFocusReturned(priv->keys);
				}
				else
				{
					priv->sdlApp.keyboardFocus = false;
				}
			}
			break;
		}

		IN_ProcessEvent (&event);
	}

#ifdef USE_WX
	auto &wxKeyEvents = *(priv->wxKeyEvents);
	for (auto event : wxKeyEvents)
	{
		lwlib_Keys_ProcessEvent(priv->keys, event);
	}
#endif

	lwlib_Keys_ProcessEvent(priv->keys, SDLK_UNKNOWN, false);

#ifdef USE_WX
	keyEvents.clear();
	wxKeyEvents.clear();
#endif
}

static void ED_Draw(ED_t ed)
{
	lwlib::Tool *tool;
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	priv->gl->lockScreen();

	priv->signonImg->drawScaled(priv->gl, 0, 0, 
		screenWidth, screenHeight, false);

	if (priv->activeTool >= 0 && (size_t)priv->activeTool < 
		vec_size(priv->toolPtrs))
	{
		tool = vec_at(priv->toolPtrs, priv->activeTool);
		tool->draw(priv->gl);
	}
	priv->edit->draw();

	priv->gl->unlockScreen();
}

void ED_LoopMenu(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	ED_SendKeyEvents(ed);

	ED_UpdateFrame(ed);
	lwlib::g_frameTimer = lwlib::Timer();

	priv->gl->clearScreen();

	ED_Draw(ed);

	priv->gl->updateScreen();
}

void ED_DarkenBackdrop(ED_t ed)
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

	while (!priv->quit)
	{
		ED_LoopMenu(ed);
	}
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
#ifndef SDL_TRUE_COLOR
	glScreen.palette = gamepal;
#endif
	priv->gl->setVideoMode(&glScreen);
	//screenSurf = glScreen.surf;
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

lwlib_Str_t ED_SpawnPickerInfoString(ED_t ed, int spawnNum)
{
	ED_Spawn_t *spawn;
	lwlib_String_t infoStr;
	lwlib_String_t tmpStr[2];
	lwlib_GetPrivAssert(ED_Priv_t, ed);

	lwlib_Zero(infoStr);

	if (spawnNum < 0 || (size_t)spawnNum >= vec_size(priv->spawns))
	{
		return lwlib_Str("");
	}

	spawn = &vec_at(priv->spawns, spawnNum);

	lwlib_Snprintf(infoStr, "actor: %d, %s", spawnNum, spawn->enemyName);
	if (spawn->dir != 8)
	{
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], ", dir %d", spawn->dir);
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0], tmpStr[1]);
	}
	if (spawn->patrol)
	{
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_StrCopy(tmpStr[1], ", patrol");
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0], tmpStr[1]);
	}
	if (spawn->skill > 0 && spawn->skill < 4)
	{
		const char *skillNames[4] = { "baby", "easy", "medium", "hard" };
		lwlib_Copy(tmpStr[0], infoStr);
		lwlib_Snprintf(tmpStr[1], ", skill %s", skillNames[spawn->skill]);
		lwlib_Snprintf(infoStr, "%s%s", tmpStr[0], tmpStr[1]);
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

ED_SoundIndex_t ED_GetThemedSound(ED_t ed, const ED_SoundDef_t soundDef)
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

	return false;
}

lwlib::Img_t ED_ExtSprImg(ED_t ed, std::string name)
{
	lwlib::Img_t img = NULL;

	std::string path;
	if (ED_ExtSprPath(ed, name, path))
	{
		static std::map<std::string, lwlib::Img_t> m;
		if (m.find(name) == m.end())
		{
			path = "sprites/" + path;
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

			m[name] = img;
		}
		else
		{
			img = m[name];
		}
	}

	return img;
}

const char *ED_GameExtension(ED_t ed)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	if (priv->uwefDoc)
		return priv->uwefDoc->nativeGameExt.c_str();
	return priv->gameExt;
}

ED_State_t *ED_StateForSpawn(ED_t ed, const ED_Spawn_t &spawn)
{
	lwlib_GetPrivAssert(ED_Priv_t, ed);
	static std::map<std::string, ED_State_t*> m;
	if (m.find(spawn.startState) != m.end())
		return m.find(spawn.startState)->second;
	
	ED_State_t state;
	lwlib_Zero(state);
	state.rotate = spawn.rotate;
	memcpy(state.shapenum, spawn.startState, sizeof(state.shapenum));
	m[spawn.startState] = new ED_State_t(state);

	return m.find(spawn.startState)->second;
}
