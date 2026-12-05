/* -*- mode: c; tab-width: 4; c-basic-offset: 4; c-file-style: "linux" -*- */
//
// Copyright (c) 2026, SDLPAL contributors.
// All rights reserved.
//
// This file is part of SDLPAL.
//
// SDLPAL is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License, version 3
// as published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//

#include "main.h"
#include "storyredesign.h"
#include "skillredesign.h"
#include "skillvfx.h"

#include <stdio.h>
#include <string.h>
#include <wchar.h>

STORYREDESIGNSAVE g_StorySave;
STORYBATTLESTATE  g_StoryBattle = { -1, FALSE, FALSE, FALSE, FALSE };

// Portrait face IDs verified from both PAL-DOS and Steam PAL98 SSS.MKF
#define FACE_NONE          0
#define FACE_XIAOYAO       1
#define FACE_LINGER        11
#define FACE_YUERU         21
#define FACE_ANU           27
#define FACE_JIUJIANXIAN   37
#define FACE_GAILUOJIAO    44
#define FACE_MIAOCHIEF     45
#define FACE_CAIYI         48
#define FACE_DUNIANGZI     53
#define FACE_JIANSHEG      63
#define FACE_LINTIANNAN    64
#define FACE_LIUFUREN      67
#define FACE_SHUZHONGXIAN  69
#define FACE_BAIYUE        80
#define FACE_SHENGGU       82
#define FACE_TOADMOTHER    84
#define FACE_LINGER_HOLY   88

// Overworld sprite IDs verified from Steam PAL98 MGO.MKF
#define SPR_MIAO_SOLDIER   443   // 白苗女士兵 (4-dir, 3 frames)
#define SPR_GAILUOJIAO     26    // 盖罗娇 (4-dir, 3 frames)
#define SPR_TOAD_MOTHER    19    // 金蟾鬼母
#define SPR_DUNIANGZI      27    // 毒娘子（人身）
#define SPR_CAIYI          23    // 彩依（备用女使行走图，4-dir, 3 frames）
#define SPR_WIZARD_ELDER   492   // 百足翁·墨千足（苗族黑袍长老）
#define SPR_LIUFUREN       81    // 碧鳞婆婆（暂用宰相/尚书夫人行走图，4-dir, 3 frames）
#define SPR_BEAST_TOAD     591   // 巨蟾（入口仪仗）
#define SPR_BEAST_BIGTOAD  485   // 巨型金蟾（蟾蜍堂守关）
#define SPR_BEAST_SPIDER   488   // 巨型毒蛛
#define SPR_BOSS_SPIDER    480   // 六脚蜘蛛 Boss (Mgo.mkf #480)
#define SPR_BEAST_CENTIPEDE 626  // 五毒蜈蚣
#define SPR_BEAST_SNAKE    472   // 五毒巨蛇
#define SPR_BEAST_SCORPION 633   // 五毒巨蝎

// Magic & Attack-Equiv Item IDs verified from PAL98 WORD_chs.txt / Data.mkf
#define MAG_GUIJIANG       305   // 鬼降
#define MAG_DILIETIANBENG  334   // 地裂天崩
#define MAG_WANYISHIXIANG  354   // 万蚁蚀象
#define MAG_LIANYUZHUA     357   // 炼狱爪
#define MAG_BIANJI         360   // 鞭击
#define MAG_ZHANGQI        371   // 瘴气
#define MAG_WANGUSHITIAN   372   // 万蛊蚀天
#define MAG_DUTUNTIANXIA   373   // 毒吞天下
#define MAG_BAOZHAGU       374   // 爆炸蛊
#define MAG_ZHOUSHE        376   // 咒蛇
#define MAG_MIEJUEYIJI     379   // 灭绝一击
#define MAG_DAZHOUSHE      395   // 大咒蛇

#define ITEM_DUCHANLUAN    119   // 毒蟾卵
#define ITEM_FUSHEXIAN     130   // 腹蛇涎
#define ITEM_CHANHUNSI     159   // 缠魂丝

// ============================================================================
// Dual-version (Steam PAL98 Win95 + PAL-DOS) runtime profile table
// ============================================================================

typedef struct tagSTORYVERSIONPROFILE
{
   BOOL fIsWin95;

   // Key scene IDs
   WORD wSceneToadFoot;
   WORD wSceneToadPath;
   WORD wSceneToadCave;
   WORD wSceneSpiderForest;
   WORD wSceneShangshuAfter;
   WORD wSceneTrialNuwaRuins;
   WORD wSceneTrialOuterValley;
   WORD wSceneTrialFrontValley;
   WORD wSceneTrialFloor1;
   WORD wSceneTrialDeepTeleB;
   WORD wSceneFlashbackFirst;
   WORD wSceneFlashbackLast;

   // Trial Cave battlefields
   WORD wBattlefieldTrialValley;
   WORD wBattlefieldTrialInterior;

   // Event object IDs
   WORD wEvToadMother;
   WORD wEvToadBeast;
   WORD wEvToadBelly;
   WORD wEvTrialGai;

   // Script hook addresses
   WORD wMsgYuhangScroll;
   WORD wScrLinTiannanA;
   WORD wScrLinTiannanB;

   WORD wScrToadTriggerA;
   WORD wScrToadTriggerB;
   WORD wScrToadTriggerC;
   WORD wScrToadEndMain;
   WORD wScrToadEndAlt;
   WORD wScrToadAddBeadA;
   WORD wScrToadAddBeadB;
   WORD wScrToadBellyCut;
   WORD wScrToadBellyEnd;

   WORD wScrWildInnGai;
   WORD wScrPurpleGourdSkipMagic;

   WORD wScrShushanA;
   WORD wScrShushanB;

   WORD wScrTowerCollapse;
   WORD wScrShengguWake;
   WORD wScrShengguWakeResume;

   WORD wScrShenmulinA;
   WORD wScrShenmulinB;

   WORD wScrYiruCancelWorms;
   WORD wScrYiruResume;
   WORD wScrWormRemind;
   WORD wScrWormRemindEnd;

   WORD wScrTrialGate[4];
   WORD wScrTrialGaiAmbush;
   WORD wScrTrialGaiEnd;

   WORD wScrHallDown[kHallCount][4];
   WORD wScrNuwaStatues[5];

   WORD wScrPrayGate[3];
   WORD wScrFinalEnding[3];
} STORYVERSIONPROFILE;

static const STORYVERSIONPROFILE g_ProfileDOS = {
   FALSE,

   STORY_SCENE_TOAD_FOOT,
   STORY_SCENE_TOAD_PATH,
   STORY_SCENE_TOAD_CAVE,
   STORY_SCENE_SPIDER_FOREST,
   STORY_SCENE_SHANGSHU_AFTER,
   STORY_SCENE_TRIAL_NUWA_RUINS,
   STORY_SCENE_TRIAL_OUTER_VALLEY,
   STORY_SCENE_TRIAL_FRONT_VALLEY,
   STORY_SCENE_TRIAL_FLOOR_1,
   STORY_SCENE_TRIAL_DEEP_TELE_B,
   STORY_SCENE_FLASHBACK_FIRST,
   STORY_SCENE_FLASHBACK_LAST,

   6,    // Trial Cave Outer/Front Valley battlefield (PAL-DOS p)
   58,   // Trial Cave Interior battlefield (PAL-DOS p)

   1984, 1986, 0,
   3887,

   9409,
   0x317E, 0x3525,

   0x6545, 0x64BA, 0x0000,
   0x6566, 0x6566,
   0x64C2, 0x656B,
   0x6567, 0x656F,

   0x5332,
   0x0000,

   0x6A63, 0x6BE4,

   0x72C3,
   0x7E31, 0x0000,

   0x7793, 0x877F,

   0x7FF4, 0x8029,
   0x802A, 0x8040,

   { 0x8832, 0x887E, 0x8886, 0x888E },
   0x8A06, 0x8A80,

   {
      { 0x883A, 0x8842, 0x884A, 0x8872 }, // Floor 1 (Sc216 -> Sc217)
      { 0x884E, 0x8852, 0x885A, 0x8876 }, // Floor 2 (Sc217 -> Sc218)
      { 0x8862, 0x886A, 0x887A, 0x0000 }, // Floor 3 (Sc218 -> Sc219)
      { 0x88DE, 0x0000, 0x0000, 0x0000 }, // Floor 4 (Sc219 -> Sc220)
      { 0x889E, 0x88A6, 0x0000, 0x0000 }  // Floor 5 (Sc220 -> Sc222)
   },
   { 0x0E24, 0x0E2A, 0x0E30, 0x0E36, 0x0E3F },

   { 0x9492, 0x966E, 0x9691 },
   { 0x111A, 0x8C7A, 0x635D }
};

static const STORYVERSIONPROFILE g_ProfileWin95 = {
   TRUE,

   STORY_WIN95_SCENE_TOAD_FOOT,
   STORY_WIN95_SCENE_TOAD_PATH,
   STORY_WIN95_SCENE_TOAD_CAVE,
   STORY_WIN95_SCENE_SPIDER_FOREST,
   STORY_WIN95_SCENE_SHANGSHU_AFTER,
   STORY_WIN95_SCENE_TRIAL_NUWA_RUINS,
   STORY_WIN95_SCENE_TRIAL_OUTER_VALLEY,
   STORY_WIN95_SCENE_TRIAL_FRONT_VALLEY,
   STORY_WIN95_SCENE_TRIAL_FLOOR_1,
   STORY_WIN95_SCENE_TRIAL_DEEP_TELE_B,
   STORY_WIN95_SCENE_FLASHBACK_FIRST,
   STORY_WIN95_SCENE_FLASHBACK_LAST,

   20,   // Trial Cave Outer/Front Valley battlefield (PAL98 0x77B9: op 0x004A 20)
   34,   // Trial Cave Interior battlefield (PAL98 0x77DD: op 0x004A 34)

   1909, 1910, 1911,
   3658,

   12560, // MSG[12560] "飞龙探云手"以及"冰心诀"
   0x202D, 0x2320,

   0x53AA, 0x540B, 0x5383,
   0x542F, 0x5391,
   0x538B, 0x5434,
   0x5430, 0x5438,

   0x41F2,
   0x40EE, // Skip AddMagic(384 灵葫咒) because Purple Gourd is passive

   0x58A4, 0x5AAF,

   0x6C5C,
   0x6CFC, 0x6D2E,

   0x665E, 0x772F,

   0x6EC5, 0x6EE2, // Keep 0x6EE2..0x6EF4 Dali world-state updates, skip 36 Puppet Worms!
   0x6EF5, 0x6EF4, // Jump to END (0x6EF4) so 0x6F03 CheckItem(152,36) never runs

   { 0x77E2, 0x782E, 0x7836, 0x783E },
   0x79B6, 0x7A30,

   {
      { 0x77EA, 0x77F2, 0x77FA, 0x7822 }, // Floor 1 (Sc217 -> Sc218)
      { 0x77FE, 0x7802, 0x780A, 0x7826 }, // Floor 2 (Sc218 -> Sc219)
      { 0x7812, 0x781A, 0x782A, 0x0000 }, // Floor 3 (Sc219 -> Sc220)
      { 0x788E, 0x0000, 0x0000, 0x0000 }, // Floor 4 (Sc220 -> Sc221)
      { 0x784E, 0x7856, 0x0000, 0x0000 }  // Floor 5 (Sc221 -> Sc223)
   },
   { 0x7B25, 0x7B2B, 0x7B31, 0x7B37, 0x7B40 },

   { 0x7B46, 0x7C6A, 0x7D26 },
   { 0x8B25, 0x0000, 0x0000 }
};

// PAL98 visible Hall Master + Beast placement right in front of each floor's main staircase
typedef struct tagHALLGUARDPLACEMENT
{
   WORD wMasterEv;
   WORD wBeastEv;
   WORD wExtraHideEv1;
   WORD wExtraHideEv2;
   WORD wMasterSpr;
   WORD wMasterFrames;
   WORD wBeastSpr;
   WORD wMasterX;
   WORD wMasterY;
   WORD wBeastX;
   WORD wBeastY;
   WORD wDir;
   LPCWSTR szLocationHint;
} HALLGUARDPLACEMENT;

static const HALLGUARDPLACEMENT g_rgPal98HallGuards[kHallCount] = {
   // Floor 1 (Sc 217, Map 214) - Main Stair Ev 3672 (1008,424)
   { 3684, 3685, 0,    0,    SPR_TOAD_MOTHER,  0, SPR_BEAST_BIGTOAD,   976,  440, 1040,  440, 0, L"一层北侧主阶梯口" },
   // Floor 2 (Sc 218, Map 215) - Main Stair Ev 3691 (864,1264)
   { 3697, 3698, 0,    0,    SPR_DUNIANGZI,    0, SPR_BEAST_SPIDER,    832, 1280,  896, 1280, 0, L"二层中央主阶梯口" },
   // Floor 3 (Sc 219, Map 216) - Main Stair Ev 3716 (1008,1688)
   { 3730, 3731, 3732, 3733, STORY_SPR_BAIZUWENG, 0, SPR_BEAST_CENTIPEDE, 992, 1656, 1040, 1672, 0, L"三层南侧大殿阶梯口" },
   // Floor 4 (Sc 220, Map 217) - ONLY Stair Ev 3737 (1408,416)
   { 3739, 3740, 0,    0,    STORY_SPR_BILINPOPO, 0, SPR_BEAST_SNAKE,    1440,  384, 1408,  400, 1, L"四层东北阶梯通道口" },
   // Floor 5 (Sc 221, Map 218) - Main Stair Ev 3785 (1296,456)
   { 3810, 3811, 0,    0,    SPR_GAILUOJIAO,   3, SPR_BEAST_SCORPION, 1264,  472, 1328,  472, 0, L"五层东北主阶梯口" }
};

static BOOL
STORY_IsWin95(
   VOID
)
{
   if (gConfig.fIsWIN95)
   {
      return TRUE;
   }
   if (gpGlobals != NULL && gpGlobals->g.nScriptEntry == 43557)
   {
      return TRUE;
   }
   return FALSE;
}

static const STORYVERSIONPROFILE *
STORY_GetProfile(
   VOID
)
{
   return STORY_IsWin95() ? &g_ProfileWin95 : &g_ProfileDOS;
}

static BOOL
STORY_MatchWordList(
   WORD            wVal,
   const WORD     *pList,
   INT             iCount
)
{
   INT i;
   if (wVal == 0)
   {
      return FALSE;
   }
   for (i = 0; i < iCount; i++)
   {
      if (pList[i] != 0 && pList[i] == wVal)
      {
         return TRUE;
      }
   }
   return FALSE;
}

// ============================================================================
// Five Poison Sect halls on Trial Cave shallow floors
// Calibrated using exact PAL1 ENEMY formulas:
//   ActualAtk = (Lv+6)*6 + sAtkOff, ActualMag = (Lv+6)*6 + sMagOff
//   ActualDef = (Lv+6)*4 + sDefOff, ActualDex = (Lv+6)*3 + sDexOff
// Balanced for normal Lv 35..40 4-hero parties (below final Baiyue Lv50).
// ============================================================================

#define DEFINE_HALL_DEFS(name, base_scene) \
static const FIVEPOISONHALLDEF name[kHallCount] = { \
   { \
      kHallToad, \
      (WORD)((base_scene) + 0), \
      kStoryFlag_HallToadDone, \
      L"蟾蜍堂", \
      L"金蟾鬼母", \
      L"巨型金蟾", \
      STORY_ENEMY_TOAD_MOTHER, \
      STORY_ENEMY_GIANT_TOAD, \
      0, 0, \
      35, 5200, 0, 24, 20, -3, \
      MAG_ZHANGQI, MAG_GUIJIANG, 0, 5, 0, 0, 0, \
      3, 8, { 3, 1, 7, 5, 8 }, \
      6000, 20, -36, 46, -20, \
      MAG_DILIETIANBENG, MAG_ZHANGQI, 4, ITEM_DUCHANLUAN, 4, \
      4, 10, { 3, 0, 8, 5, 9 }, \
      6500, 4000 \
   }, \
   { \
      kHallSpider, \
      (WORD)((base_scene) + 1), \
      kStoryFlag_HallSpiderDone, \
      L"蜘蛛堂", \
      L"毒娘子", \
      L"巨型毒蛛", \
      STORY_ENEMY_FOX_SORCERESS, \
      STORY_ENEMY_EARTH_SPIDER, \
      0, 0, \
      36, 5800, 14, 34, 0, 46, \
      MAG_DUTUNTIANXIA, MAG_ZHANGQI, 0, 6, ITEM_CHANHUNSI, 5, 0, \
      2, 8, { 3, 7, 5, 1, 7 }, \
      5400, 10, -20, 4, 30, \
      MAG_LIANYUZHUA, MAG_ZHANGQI, 5, ITEM_CHANHUNSI, 4, \
      3, 10, { 3, 7, 5, 0, 8 }, \
      7200, 4500 \
   }, \
   { \
      kHallCentipede, \
      (WORD)((base_scene) + 2), \
      kStoryFlag_HallCentipedeDone, \
      L"蜈蚣堂", \
      L"百足翁·墨千足", \
      L"巨型毒蜈蚣", \
      STORY_ENEMY_BLACK_WIZARD, \
      STORY_ENEMY_CENTIPEDE_BEAST, \
      3, 0, \
      37, 6400, 12, 44, 34, 11, \
      MAG_WANYISHIXIANG, MAG_BAOZHAGU, 0, 6, ITEM_FUSHEXIAN, 4, 0, \
      4, 8, { 5, 2, 6, 1, 7 }, \
      6800, 32, -30, 60, -4, \
      MAG_ZHANGQI, MAG_WANYISHIXIANG, 4, ITEM_FUSHEXIAN, 5, \
      5, 10, { 6, 2, 7, 0, 8 }, \
      8000, 5000 \
   }, \
   { \
      kHallSnake, \
      (WORD)((base_scene) + 3), \
      kStoryFlag_HallSnakeDone, \
      L"灵蛇堂", \
      L"碧鳞婆婆", \
      L"九头毒蛇", \
      STORY_ENEMY_SNAKE_CHARMER, \
      STORY_ENEMY_SNAKE_BEAST, \
      4, 0, \
      38, 7000, 0, 60, 10, 32, \
      MAG_DAZHOUSHE, MAG_ZHOUSHE, 0, 6, ITEM_FUSHEXIAN, 4, 0, \
      2, 8, { 5, 1, 9, 5, 2 }, \
      6400, 20, 30, 8, 28, \
      MAG_ZHOUSHE, MAG_ZHANGQI, 5, ITEM_FUSHEXIAN, 6, \
      3, 10, { 5, 0, 9, 5, 2 }, \
      8800, 5500 \
   }, \
   { \
      kHallScorpion, \
      (WORD)((base_scene) + 4), \
      kStoryFlag_HallScorpionDone, \
      L"蝎子堂", \
      L"盖罗娇", \
      L"巨型毒蝎", \
      STORY_ENEMY_GAI_LUOJIAO, \
      STORY_ENEMY_SCORPION_BEAST, \
      0, 0, \
      40, 9500, 40, 44, 20, 58, \
      MAG_WANGUSHITIAN, MAG_BIANJI, MAG_DUTUNTIANXIA, 6, ITEM_CHANHUNSI, 3, 1, \
      3, 8, { 5, 5, 3, 6, 5 }, \
      7800, 30, -20, 28, 34, \
      MAG_MIEJUEYIJI, MAG_ZHANGQI, 4, ITEM_FUSHEXIAN, 5, \
      4, 10, { 5, 5, 2, 7, 5 }, \
      12000, 8000 \
   } \
}

DEFINE_HALL_DEFS(g_rgHallDefsDOS,   STORY_SCENE_TRIAL_FLOOR_1);
DEFINE_HALL_DEFS(g_rgHallDefsWin95, STORY_WIN95_SCENE_TRIAL_FLOOR_1);

// ============================================================================
// Internal dialog, NPC & party helpers (headless-safe in UNIT_TEST)
// ============================================================================

static VOID
STORY_ShowDialog(
   BYTE            bLocation,
   INT             iFace,
   LPCWSTR         szSpeaker,
   LPCWSTR         szLine1,
   LPCWSTR         szLine2,
   LPCWSTR         szLine3
)
{
   if (gpScreen == NULL)
   {
      return;
   }

   PAL_StartDialog(bLocation, 0, iFace, FALSE);
   if (szSpeaker != NULL && szSpeaker[0] != L'\0')
   {
      PAL_ShowDialogText(szSpeaker);
   }
   if (szLine1 != NULL && szLine1[0] != L'\0')
   {
      PAL_ShowDialogText(szLine1);
   }
   if (szLine2 != NULL && szLine2[0] != L'\0')
   {
      PAL_ShowDialogText(szLine2);
   }
   if (szLine3 != NULL && szLine3[0] != L'\0')
   {
      PAL_ShowDialogText(szLine3);
   }
   PAL_EndDialog();
}

static VOID
STORY_SetActivePartyRoles(
   const WORD     *rgRoles0Based,
   INT             iCount
)
{
   INT i;

   if (gpGlobals == NULL || iCount <= 0)
   {
      return;
   }
   if (iCount > MAX_PLAYERS_IN_PARTY)
   {
      iCount = MAX_PLAYERS_IN_PARTY;
   }

   for (i = 0; i < iCount; i++)
   {
      gpGlobals->rgParty[i].wPlayerRole = rgRoles0Based[i];
      if (gpGlobals->g.PlayerRoles.rgwHP[rgRoles0Based[i]] == 0)
      {
         gpGlobals->g.PlayerRoles.rgwHP[rgRoles0Based[i]] =
            gpGlobals->g.PlayerRoles.rgwMaxHP[rgRoles0Based[i]];
      }
   }
   gpGlobals->wMaxPartyMemberIndex = (WORD)(iCount - 1);

   if (gpScreen != NULL)
   {
      PAL_SetLoadFlags(kLoadPlayerSprite);
      PAL_LoadResources();
      memset(gpGlobals->rgPoisonStatus, 0, sizeof(gpGlobals->rgPoisonStatus));
      PAL_UpdateEquipments();
   }
}

static VOID
STORY_HealPartyRespite(
   VOID
)
{
   INT i;

   if (gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
      if (wRole < MAX_PLAYER_ROLES)
      {
         gpGlobals->g.PlayerRoles.rgwHP[wRole] = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];
         gpGlobals->g.PlayerRoles.rgwMP[wRole] = gpGlobals->g.PlayerRoles.rgwMaxMP[wRole];
      }
   }
   memset(gpGlobals->rgPoisonStatus, 0, sizeof(gpGlobals->rgPoisonStatus));
}

static BOOL
STORY_ConfigureNpcEvent(
   WORD            wEv1Based,
   WORD            wX,
   WORD            wY,
   WORD            wSpriteNum,
   WORD            wSpriteFrames,
   WORD            wDirection,
   WORD            wTriggerMode,
   WORD            wTriggerScript
)
{
   LPEVENTOBJECT pEv;
   BOOL fSprChanged = FALSE;

   if (gpGlobals == NULL || gpGlobals->g.lprgEventObject == NULL ||
       wEv1Based == 0 || (INT)wEv1Based > gpGlobals->g.nEventObject)
   {
      return FALSE;
   }

   pEv = &gpGlobals->g.lprgEventObject[wEv1Based - 1];
   if (pEv->wSpriteNum != wSpriteNum)
   {
      fSprChanged = TRUE;
   }

   pEv->sVanishTime      = 0;
   pEv->x                = wX;
   pEv->y                = wY;
   pEv->sLayer           = 0;
   pEv->wTriggerScript   = wTriggerScript;
   pEv->wAutoScript      = 0;
   pEv->sState           = kObjStateBlocker;
   pEv->wTriggerMode     = wTriggerMode;
   pEv->wSpriteNum       = wSpriteNum;
   pEv->nSpriteFrames    = wSpriteFrames;
   pEv->wDirection       = wDirection;
   pEv->wCurrentFrameNum = 0;
   pEv->nScriptIdleFrame = 0;
   pEv->wSpritePtrOffset = 0;
   pEv->wScriptIdleFrameCountAuto = 0;
   return fSprChanged;
}

static VOID
STORY_HideEventRange(
   WORD            wFirst1Based,
   WORD            wLast1Based
)
{
   WORD ev;
   if (gpGlobals == NULL || gpGlobals->g.lprgEventObject == NULL || wFirst1Based == 0)
   {
      return;
   }
   if (wLast1Based < wFirst1Based)
   {
      wLast1Based = wFirst1Based;
   }
   for (ev = wFirst1Based; ev <= wLast1Based; ev++)
   {
      if ((INT)ev <= gpGlobals->g.nEventObject)
      {
         gpGlobals->g.lprgEventObject[ev - 1].sState = kObjStateHidden;
      }
   }
}

// ============================================================================
// Feature & flag queries
// ============================================================================

BOOL
PAL_StoryRedesignEnabled(
   VOID
)
{
   return gConfig.fEnableStoryRedesign;
}

BOOL
PAL_StoryShouldUseHappyEnding(
   VOID
)
{
   return PAL_StoryRedesignEnabled();
}

VOID
PAL_StoryRedesignReset(
   VOID
)
{
   memset(&g_StorySave, 0, sizeof(g_StorySave));
   g_StorySave.dwMagic   = STORY_SIDECAR_MAGIC;
   g_StorySave.wVersion  = STORY_SIDECAR_VERSION;
   g_StorySave.dwFlags   = 0;

   g_StoryBattle.iActiveHall         = -1;
   g_StoryBattle.fToadMountainPure   = FALSE;
   g_StoryBattle.fCapitalSpider      = FALSE;
   g_StoryBattle.fFinalBossScaled    = FALSE;
   g_StoryBattle.fForceCapitalSpider = FALSE;
   PAL_ResetHappyEndingPlayed();
}

BOOL
PAL_StoryHasFlag(
   DWORD           dwFlag
)
{
   return (g_StorySave.dwFlags & dwFlag) == dwFlag;
}

VOID
PAL_StorySetFlag(
   DWORD           dwFlag
)
{
   g_StorySave.dwFlags |= dwFlag;

   // Keep Skill Redesign ultimate & Lock Demon Tower snake-bloodline flags synchronized
   if (dwFlag & kStoryFlag_ShushanUltUnlocked)
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_SHUSHAN;
   }
   if (dwFlag & kStoryFlag_TrialCaveUltUnlocked)
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_TRIAL_CAVE;
   }
   if (dwFlag & (kStoryFlag_LingerSnakeAwakened | kStoryFlag_YueruSurvivedTower | kStoryFlag_LingerRecovered))
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_LINGER_SNAKE_UNLOCK;
   }
}

BOOL
PAL_StoryIsTrialCaveUnlocked(
   VOID
)
{
   return PAL_StoryHasFlag(kStoryFlag_LingerRecovered) &&
          PAL_StoryHasFlag(kStoryFlag_DaliChiefVisited);
}

BOOL
PAL_StoryIsFivePoisonTrialComplete(
   VOID
)
{
   const DWORD dwAllHalls =
      kStoryFlag_HallToadDone |
      kStoryFlag_HallSpiderDone |
      kStoryFlag_HallCentipedeDone |
      kStoryFlag_HallSnakeDone |
      kStoryFlag_HallScorpionDone;

   return PAL_StoryHasFlag(dwAllHalls);
}

BOOL
PAL_StoryIsPrayRainUnlocked(
   VOID
)
{
   // Strictly require completing the Five Poison Sect Trial (defeating all 5 halls
   // and obtaining Five Poison Bead from Gai Luojiao) before Pray-for-Rain opens.
   return PAL_StoryIsFivePoisonTrialComplete();
}

// ============================================================================
// Sidecar persistence (<slot>.sty)
// ============================================================================

static BOOL
STORY_BuildSidecarPath(
   INT             iSaveSlot,
   BOOL            fForWrite,
   LPSTR           szBuf,
   size_t          cbBuf
)
{
   LPCSTR pszBase;
   const char *pszOut;

   if (iSaveSlot <= 0 || szBuf == NULL || cbBuf == 0)
   {
      return FALSE;
   }

   pszBase = (gConfig.pszSavePath != NULL && gConfig.pszSavePath[0] != '\0')
      ? gConfig.pszSavePath : "./";

   if (fForWrite)
   {
      pszOut = UTIL_CombinePath(szBuf, cbBuf, 2, pszBase, PAL_va(1, "%d.sty", iSaveSlot));
   }
   else
   {
      pszOut = UTIL_GetFullPathName(szBuf, cbBuf, pszBase, PAL_va(1, "%d.sty", iSaveSlot));
   }
   return (pszOut != NULL);
}

BOOL
PAL_StoryRedesignLoadSidecarFile(
   LPCSTR          szFilePath
)
{
   FILE             *fp;
   STORYREDESIGNSAVE tmp;

   PAL_StoryRedesignReset();

   if (szFilePath == NULL || szFilePath[0] == '\0')
   {
      return FALSE;
   }

   fp = fopen(szFilePath, "rb");
   if (fp == NULL)
   {
      return FALSE;
   }

   if (fread(&tmp, 1, sizeof(tmp), fp) != sizeof(tmp))
   {
      fclose(fp);
      return FALSE;
   }
   fclose(fp);

   if (tmp.dwMagic != STORY_SIDECAR_MAGIC || tmp.wVersion != STORY_SIDECAR_VERSION)
   {
      return FALSE;
   }

   g_StorySave = tmp;

   // Synchronize Skill Redesign ultimate & snake-bloodline flags on load
   if (PAL_StoryHasFlag(kStoryFlag_ShushanUltUnlocked))
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_SHUSHAN;
   }
   if (PAL_StoryHasFlag(kStoryFlag_TrialCaveUltUnlocked))
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_TRIAL_CAVE;
   }
   if (PAL_StoryHasFlag(kStoryFlag_LingerSnakeAwakened) ||
       PAL_StoryHasFlag(kStoryFlag_YueruSurvivedTower) ||
       PAL_StoryHasFlag(kStoryFlag_LingerRecovered))
   {
      g_SkillSave.wUltimateFlags |= SKILL_FLAG_LINGER_SNAKE_UNLOCK;
   }
   return TRUE;
}

BOOL
PAL_StoryRedesignSaveSidecarFile(
   LPCSTR          szFilePath
)
{
   FILE *fp;

   if (szFilePath == NULL || szFilePath[0] == '\0')
   {
      return FALSE;
   }

   g_StorySave.dwMagic  = STORY_SIDECAR_MAGIC;
   g_StorySave.wVersion = STORY_SIDECAR_VERSION;

   fp = fopen(szFilePath, "wb");
   if (fp == NULL)
   {
      return FALSE;
   }

   if (fwrite(&g_StorySave, 1, sizeof(g_StorySave), fp) != sizeof(g_StorySave))
   {
      fclose(fp);
      return FALSE;
   }
   fclose(fp);
   return TRUE;
}

BOOL
PAL_StoryRedesignLoadSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   if (!STORY_BuildSidecarPath(iSaveSlot, FALSE, szPath, sizeof(szPath)))
   {
      PAL_StoryRedesignReset();
      return FALSE;
   }
   return PAL_StoryRedesignLoadSidecarFile(szPath);
}

BOOL
PAL_StoryRedesignSaveSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   if (!STORY_BuildSidecarPath(iSaveSlot, TRUE, szPath, sizeof(szPath)))
   {
      return FALSE;
   }
   return PAL_StoryRedesignSaveSidecarFile(szPath);
}

VOID
PAL_StoryRedesignDeleteSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   if (STORY_BuildSidecarPath(iSaveSlot, TRUE, szPath, sizeof(szPath)))
   {
      remove(szPath);
   }
}

// ============================================================================
// Five Poison Hall queries
// ============================================================================

const FIVEPOISONHALLDEF *
PAL_StoryGetHallDef(
   FIVEPOISONHALL  hall
)
{
   const FIVEPOISONHALLDEF *pTable;
   if (hall < 0 || hall >= kHallCount)
   {
      return NULL;
   }
   pTable = STORY_IsWin95() ? g_rgHallDefsWin95 : g_rgHallDefsDOS;
   return &pTable[hall];
}

INT
PAL_StoryGetHallForScene(
   WORD            wSceneNum
)
{
   const FIVEPOISONHALLDEF *pTable = STORY_IsWin95() ? g_rgHallDefsWin95 : g_rgHallDefsDOS;
   INT i;
   for (i = 0; i < kHallCount; i++)
   {
      if (pTable[i].wSceneNum == wSceneNum)
      {
         return i;
      }
   }
   return -1;
}

// ============================================================================
// Pure 4-party SetParty (0x0075) filter
// ============================================================================

static BOOL
STORY_OperandsContain(
   WORD            op0,
   WORD            op1,
   WORD            op2,
   WORD            wTarget1Based
)
{
   return (op0 == wTarget1Based || op1 == wTarget1Based || op2 == wTarget1Based);
}

static BOOL
STORY_IsPostTowerTwoHeroScene(
   const STORYVERSIONPROFILE *p,
   WORD            wSceneNum
)
{
   if (p->fIsWin95)
   {
      return (wSceneNum == 173 || wSceneNum == 174 || wSceneNum == 175 ||
              wSceneNum == 177 || wSceneNum == 178 || wSceneNum == 185 ||
              wSceneNum == 186 || wSceneNum == 188);
   }
   return (wSceneNum == STORY_SCENE_SHENGGU_HOUSE || wSceneNum == STORY_SCENE_SHENMULIN ||
           wSceneNum == 172 || wSceneNum == 174 || wSceneNum == 184 || wSceneNum == 188);
}

VOID
PAL_StoryFilterSetPartyOperands(
   WORD            wSceneNum,
   WORD           *pwOp0,
   WORD           *pwOp1,
   WORD           *pwOp2,
   WORD           *pwOp3,
   INT            *piOutCount
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   WORD op0 = pwOp0 ? *pwOp0 : 0;
   WORD op1 = pwOp1 ? *pwOp1 : 0;
   WORD op2 = pwOp2 ? *pwOp2 : 0;
   WORD op3 = 0;
   INT  cnt = 0;
   BOOL fInFlashback;
   BOOL fHasWuhou;
   BOOL fSoloAnu;

   if (pwOp3) *pwOp3 = 0;

   // Never disturb the 10-years-ago 回魂仙梦 flashback,
   // or scripts featuring Wu Hou (role 4) or solo A'nu talking to her mother (5,0,0).
   fInFlashback = (wSceneNum >= p->wSceneFlashbackFirst && wSceneNum <= p->wSceneFlashbackLast);
   fHasWuhou    = STORY_OperandsContain(op0, op1, op2, 4);
   fSoloAnu     = (op0 == 5 && op1 == 0 && op2 == 0);

   if (!fInFlashback && !fHasWuhou && !fSoloAnu)
   {
      if (PAL_StoryHasFlag(kStoryFlag_LingerRecovered))
      {
         BOOL fHasXY = STORY_OperandsContain(op0, op1, op2, 1);
         BOOL fHasLE = STORY_OperandsContain(op0, op1, op2, 2);
         BOOL fHasAN = STORY_OperandsContain(op0, op1, op2, 5);
         BOOL fHasYR = STORY_OperandsContain(op0, op1, op2, 3);

         if (fHasXY && (fHasLE || fHasAN || fHasYR))
         {
            if (op0 == 2)
            {
               op0 = 2; // 赵灵儿
               op1 = 1; // 李逍遥
               op2 = 3; // 林月如
               op3 = 5; // 阿奴
            }
            else
            {
               op0 = 1; // 李逍遥
               op1 = 2; // 赵灵儿
               op2 = 3; // 林月如
               op3 = 5; // 阿奴
            }
         }
      }
      else if (PAL_StoryHasFlag(kStoryFlag_ShenmulinAnuMet))
      {
         BOOL fHasXY = STORY_OperandsContain(op0, op1, op2, 1);
         BOOL fHasAN = STORY_OperandsContain(op0, op1, op2, 5);
         BOOL fHasLE = STORY_OperandsContain(op0, op1, op2, 2);

         if (fHasXY && fHasAN && !fHasLE)
         {
            op0 = 1; // 李逍遥
            op1 = 3; // 林月如
            op2 = 5; // 阿奴
            op3 = 0;
         }
      }
      else if (PAL_StoryHasFlag(kStoryFlag_YueruSurvivedTower))
      {
         if (op0 == 1 && op1 == 0 && op2 == 0 && STORY_IsPostTowerTwoHeroScene(p, wSceneNum))
         {
            op0 = 1; // 李逍遥
            op1 = 3; // 林月如
            op2 = 0;
            op3 = 0;
         }
      }
   }

   if (op0 != 0) cnt++;
   if (op1 != 0) cnt++;
   if (op2 != 0) cnt++;
   if (op3 != 0) cnt++;

   if (pwOp0) *pwOp0 = op0;
   if (pwOp1) *pwOp1 = op1;
   if (pwOp2) *pwOp2 = op2;
   if (pwOp3) *pwOp3 = op3;
   if (piOutCount) *piOutCount = cnt;
}

// ============================================================================
// Message & word rewrites (non-destructive runtime localization override)
// ============================================================================

static BOOL
STORY_ReplaceSubstrW(
   LPCWSTR         szSrc,
   LPCWSTR         szOld,
   LPCWSTR         szNew,
   WCHAR          *szOut,
   size_t          cchOut
)
{
   const WCHAR *pHit;
   size_t oldLen, newLen, outIdx = 0;

   if (szSrc == NULL || szOld == NULL || szNew == NULL || szOut == NULL || cchOut == 0)
   {
      return FALSE;
   }
   pHit = wcsstr(szSrc, szOld);
   if (pHit == NULL)
   {
      return FALSE;
   }

   oldLen = wcslen(szOld);
   newLen = wcslen(szNew);
   while (*szSrc != L'\0' && outIdx + 1 < cchOut)
   {
      pHit = wcsstr(szSrc, szOld);
      if (pHit == NULL)
      {
         while (*szSrc != L'\0' && outIdx + 1 < cchOut)
         {
            szOut[outIdx++] = *szSrc++;
         }
         break;
      }
      while (szSrc < pHit && outIdx + 1 < cchOut)
      {
         szOut[outIdx++] = *szSrc++;
      }
      {
         size_t k;
         for (k = 0; k < newLen && outIdx + 1 < cchOut; k++)
         {
            szOut[outIdx++] = szNew[k];
         }
      }
      szSrc = pHit + oldLen;
   }
   szOut[outIdx] = L'\0';
   return TRUE;
}

static LPCWSTR
STORY_RewriteMsgScopedFallback(
   LPCWSTR         szOriginal
)
{
   static WCHAR s_rgBuf[2][512];
   static INT   s_iSlot = 0;
   WCHAR       *szWork;
   WCHAR        szTmp[512];
   BOOL         fChanged = FALSE;
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   WORD         wScene = (gpGlobals != NULL) ? gpGlobals->wNumScene : 0;

   if (szOriginal == NULL || szOriginal[0] == L'\0' || gpGlobals == NULL)
   {
      return szOriginal;
   }

   szWork = s_rgBuf[s_iSlot & 1];
   wcsncpy(szWork, szOriginal, 511);
   szWork[511] = L'\0';

   // Shangshu Mansion & Black Spider Forest: replace 毒娘子 -> 玄蛛精
   if (wScene == p->wSceneSpiderForest || wScene == p->wSceneShangshuAfter ||
       (p->fIsWin95 ? (wScene >= 134 && wScene <= 141) : (wScene >= 133 && wScene <= 141)))
   {
      if (STORY_ReplaceSubstrW(szWork, L"毒娘子", L"玄蛛精", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
   }

   // Toad Mountain: replace 金蟾鬼母 -> 巨型毒蛤
   if (wScene == p->wSceneToadFoot || wScene == p->wSceneToadPath || wScene == p->wSceneToadCave)
   {
      if (STORY_ReplaceSubstrW(szWork, L"金蟾鬼母", L"巨型毒蛤", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
   }

   // Post-Lock Demon Tower survival: replace 傀儡虫 & mourning Yueru lines
   if (PAL_StoryHasFlag(kStoryFlag_YueruSurvivedTower))
   {
      if (STORY_ReplaceSubstrW(szWork, L"傀儡虫", L"灵药", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
      if (STORY_ReplaceSubstrW(szWork, L"傀儡蟲", L"靈藥", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
      if (STORY_ReplaceSubstrW(szWork, L"月如已死", L"月如休养", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
      if (STORY_ReplaceSubstrW(szWork, L"月如死了", L"月如重伤", szTmp, 512))
      {
         wcsncpy(szWork, szTmp, 511);
         szWork[511] = L'\0';
         fChanged = TRUE;
      }
   }

   if (!fChanged)
   {
      return szOriginal;
   }
   s_iSlot ^= 1;
   return szWork;
}

LPCWSTR
PAL_StoryRewriteMsg(
   INT             iNumMsg,
   LPCWSTR         szOriginal
)
{
   if (szOriginal == NULL)
   {
      return szOriginal;
   }

   if (STORY_IsWin95())
   {
      switch (iNumMsg)
      {
      case 8032:
      case 8036:
      case 8050:
      case 8062:
      case 8067:
         return L"玄蛛精：";
      case 8118:
         return L"玄蛛精一死，相公的毒";

      case 7872:
         return L"据说那大蛤蟆生性剧毒，";
      case 7873:
         return L"寻常人根本难以靠近！";
      case 7910:
      case 7970:
         return L"巨型毒蛤蟆倒地不起，前方山道已然畅通！";

      case 5785:
         return L"这葫芦自带灵性，无须繁复咒诀，";
      case 5786:
         return L"凡斩妖除魔之时，便会自动吸纳妖、毒、";
      case 5787:
         return L"蛊三气，随时皆可炼化丹药毒蛊。";
      case 5790:
         return L"紫金葫芦已启用（被动自动吸取三维灵葫值）";
      case 12979:
         return L"斩妖除魔自动吸取妖/毒/蛊三气炼化。";

      case 2519:
         return L"虽有惊天死劫，然贵人点化、同心可破！";

      case 10038:
         return L"这个孩子，多亏月如姐姐在锁妖塔拼命护住我们，";
      case 10039:
         return L"我想借姐姐名中一个『如』字，唤她作『忆如』，";
      case 10040:
         return L"愿她日后也像月如姐姐这般勇敢侠义、平安长大。";
      case 10041:
         return L"林月如笑着点头：好丫头，这干娘我可当定了！";

      default:
         break;
      }

      return STORY_RewriteMsgScopedFallback(szOriginal);
   }

   switch (iNumMsg)
   {
   case 6506:
      return L"玄蛛精：";
   case 6571:
      return L"玄蛛精一死，相公的毒";

   case 6389:
      return L"据说那大蛤蟆生性剧毒，寻常人难以靠近";
   case 6414:
   case 6454:
      return L"巨型毒蛤蟆倒地不起，前方山道已然畅通！";

   case 4843:
      return L"这葫芦自带灵性，无须繁复咒诀，";
   case 4844:
      return L"凡斩妖除魔之时，便会自动吸纳妖、毒、";
   case 4845:
      return L"蛊三气，随时皆可炼化丹药毒蛊。";
   case 4847:
      return L"紫金葫芦已启用（被动自动吸取三维灵葫值）";

   case 9816:
      return L"算命仙沉吟半晌道：此行虽有惊天死劫，然贵人点化、同心可破！";

   case 7981:
      return L"这个孩子，多亏月如姐姐在锁妖塔拼命护住我们，";
   case 7982:
      return L"我想借姐姐名中一个『如』字，唤她作『忆如』，";
   case 7983:
      return L"愿她日后也像月如姐姐这般勇敢侠义、平安长大。";
   case 7984:
      return L"林月如笑着点头：好丫头，这干娘我可当定了！";

   default:
      break;
   }

   return STORY_RewriteMsgScopedFallback(szOriginal);
}

LPCWSTR
PAL_StoryRewriteWord(
   INT             iNumWord,
   LPCWSTR         szOriginal
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();

   if (szOriginal == NULL)
   {
      return szOriginal;
   }

   // Override enemy display names during Five Poison Sect 5-Hall Dual Boss battles
   if (g_StoryBattle.iActiveHall >= 0 && g_StoryBattle.iActiveHall < kHallCount)
   {
      const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);
      if (pDef != NULL)
      {
         if (iNumWord == (INT)pDef->wMasterObjectID)
         {
            return pDef->szMasterName;
         }
         if (iNumWord == (INT)pDef->wBeastObjectID)
         {
            return pDef->szBeastName;
         }
      }
   }

   // Rename Capital Black Spider Forest boss to 玄蛛精 so 毒娘子 stays pure human in Five Poison Sect
   if (iNumWord == STORY_ENEMY_BLACK_SPIDER && g_StoryBattle.iActiveHall < 0)
   {
      if (g_StoryBattle.fCapitalSpider ||
          (gpGlobals != NULL &&
           (gpGlobals->wNumScene == p->wSceneSpiderForest ||
            gpGlobals->wNumScene == p->wSceneShangshuAfter)))
      {
         return L"玄蛛精";
      }
   }

   return szOriginal;
}

// ============================================================================
// Battle setup, skill rotation & display hooks
// ============================================================================

static VOID
STORY_ApplyEnemyStats(
   BATTLEENEMY    *pEnemy,
   WORD            wObjectID,
   INT             iColorShift,
   WORD            wLevel,
   WORD            wHP,
   SHORT           sAtkOff,
   SHORT           sMagOff,
   SHORT           sDefOff,
   SHORT           sDexOff,
   WORD            wMagic,
   WORD            wMagicRate,
   WORD            wEqItem,
   WORD            wEqItemRate,
   WORD            wDualMove,
   WORD            wPhyRes,
   WORD            wPoiRes,
   const WORD      rgwElemRes[5],
   WORD            wExp,
   WORD            wCash
)
{
   WORD wEnemyID;
   INT  k;

   if (pEnemy == NULL || gpGlobals == NULL)
   {
      return;
   }

   memset(pEnemy, 0, sizeof(BATTLEENEMY));
   pEnemy->wObjectID = wObjectID;
   wEnemyID = gpGlobals->g.rgObject[wObjectID].enemy.wEnemyID;
   if (wEnemyID < (WORD)gpGlobals->g.nEnemy)
   {
      pEnemy->e = gpGlobals->g.lprgEnemy[wEnemyID];
   }
   pEnemy->state              = kFighterWait;
   // Clear vanilla turn/ready scripts so proxy sprites never fire unrelated vanilla events
   pEnemy->wScriptOnTurnStart = 0;
   pEnemy->wScriptOnBattleEnd = 0;
   pEnemy->wScriptOnReady     = 0;
   pEnemy->iColorShift        = iColorShift;
#ifndef PAL_CLASSIC
   pEnemy->flTimeMeter        = 50.0f;
#endif

   pEnemy->e.wLevel               = wLevel;
   pEnemy->e.wHealth              = wHP;
   pEnemy->e.wAttackStrength      = (WORD)sAtkOff;
   pEnemy->e.wMagicStrength       = (WORD)sMagOff;
   pEnemy->e.wDefense             = (WORD)sDefOff;
   pEnemy->e.wDexterity           = (WORD)sDexOff;
   pEnemy->e.wMagic               = wMagic;
   pEnemy->e.wMagicRate           = wMagicRate;
   pEnemy->e.wAttackEquivItem     = wEqItem;
   pEnemy->e.wAttackEquivItemRate = wEqItemRate;
   pEnemy->e.wDualMove            = wDualMove;
   pEnemy->e.wPhysicalResistance  = wPhyRes;
   pEnemy->e.wPoisonResistance    = wPoiRes;
   for (k = 0; k < NUM_MAGIC_ELEMENTAL; k++)
   {
      pEnemy->e.wElemResistance[k] = rgwElemRes[k];
   }
   pEnemy->e.wExp      = wExp;
   pEnemy->e.wCash     = wCash;
   pEnemy->e.wFleeRate = 0; // Boss cannot be fled
}

WORD
PAL_StorySelectHallEnemyMagic(
   WORD            wEnemyIndex,
   WORD            wDefaultMagic
)
{
   const FIVEPOISONHALLDEF *pDef;
   WORD rgPool[3];
   INT  nPool = 0;

   if (g_StoryBattle.iActiveHall < 0 || g_StoryBattle.iActiveHall >= kHallCount)
   {
      return wDefaultMagic;
   }

   pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);
   if (pDef == NULL)
   {
      return wDefaultMagic;
   }

   if (wEnemyIndex == 0)
   {
      if (pDef->wMasterMagic1 != 0) rgPool[nPool++] = pDef->wMasterMagic1;
      if (pDef->wMasterMagic2 != 0) rgPool[nPool++] = pDef->wMasterMagic2;
      if (pDef->wMasterMagic3 != 0) rgPool[nPool++] = pDef->wMasterMagic3;
   }
   else if (wEnemyIndex == 1)
   {
      if (pDef->wBeastMagic1 != 0) rgPool[nPool++] = pDef->wBeastMagic1;
      if (pDef->wBeastMagic2 != 0) rgPool[nPool++] = pDef->wBeastMagic2;
   }

   if (nPool <= 0)
   {
      return wDefaultMagic;
   }
   if (nPool == 1)
   {
      return rgPool[0];
   }
   return rgPool[RandomLong(0, nPool - 1)];
}

VOID
PAL_StoryOnBattleSetup(
   WORD            wEnemyTeam,
   BOOL            fIsBoss
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   INT i;

   (void)fIsBoss;

   g_StoryBattle.fToadMountainPure = FALSE;
   g_StoryBattle.fCapitalSpider    = FALSE;
   g_StoryBattle.fFinalBossScaled  = FALSE;

   if (gpGlobals == NULL)
   {
      return;
   }

   // Ensure Trial Cave battlefields match the active version's scene palettes
   // (PAL98: 20 = Outer/Front Valley, 34 = Cave Interior; PAL-DOS: 6 / 58)
   if (gpGlobals->wNumScene == p->wSceneTrialOuterValley ||
       gpGlobals->wNumScene == p->wSceneTrialFrontValley)
   {
      gpGlobals->wNumBattleField = p->wBattlefieldTrialValley;
   }
   else if (gpGlobals->wNumScene >= p->wSceneTrialFloor1 &&
            gpGlobals->wNumScene <= p->wSceneTrialDeepTeleB)
   {
      gpGlobals->wNumBattleField = p->wBattlefieldTrialInterior;
   }

   // 1. Five Poison Sect Hall Dual Boss Battle (Human Hall Master + Trial Cave Giant Poison Beast)
   if (g_StoryBattle.iActiveHall >= 0 && g_StoryBattle.iActiveHall < kHallCount)
   {
      const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);

      for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
      {
         memset(&g_Battle.rgEnemy[i], 0, sizeof(BATTLEENEMY));
      }

      // Slot 0: Human Hall Master
      STORY_ApplyEnemyStats(&g_Battle.rgEnemy[0],
         pDef->wMasterObjectID, pDef->iMasterColorShift,
         pDef->wMasterLevel, pDef->wMasterHP,
         pDef->sMasterAtkOff, pDef->sMasterMagOff, pDef->sMasterDefOff, pDef->sMasterDexOff,
         pDef->wMasterMagic1, pDef->wMasterMagicRate,
         pDef->wMasterEqItem, pDef->wMasterEqItemRate,
         pDef->wMasterDualMove, pDef->wMasterPhyRes, pDef->wMasterPoiRes, pDef->rgwMasterElemRes,
         (WORD)(pDef->wRewardExp / 2), (WORD)(pDef->wRewardCash / 2));

      // Slot 1: Signature Trial Cave Giant Poison Beast
      STORY_ApplyEnemyStats(&g_Battle.rgEnemy[1],
         pDef->wBeastObjectID, pDef->iBeastColorShift,
         pDef->wMasterLevel, pDef->wBeastHP,
         pDef->sBeastAtkOff, pDef->sBeastMagOff, pDef->sBeastDefOff, pDef->sBeastDexOff,
         pDef->wBeastMagic1, pDef->wBeastMagicRate,
         pDef->wBeastEqItem, pDef->wBeastEqItemRate,
         0, pDef->wBeastPhyRes, pDef->wBeastPoiRes, pDef->rgwBeastElemRes,
         (WORD)(pDef->wRewardExp - pDef->wRewardExp / 2),
         (WORD)(pDef->wRewardCash - pDef->wRewardCash / 2));

      g_Battle.wMaxEnemyIndex = 1;
      g_Battle.fIsBoss = TRUE;
      return;
   }

   // 2. Toad Mountain: remove 金蟾鬼母 from Team 36 -> pure Giant Toad battle!
   if (wEnemyTeam == STORY_TEAM_TOAD_MOTHER_AND_TOAD &&
       (gpGlobals->wNumScene == p->wSceneToadCave ||
        gpGlobals->wNumScene == p->wSceneToadFoot ||
        gpGlobals->wNumScene == p->wSceneToadPath))
   {
      INT dst = 0;
      for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
      {
         if (g_Battle.rgEnemy[i].wObjectID == STORY_ENEMY_TOAD_MOTHER)
         {
            continue;
         }
         if (dst != i)
         {
            g_Battle.rgEnemy[dst] = g_Battle.rgEnemy[i];
         }
         dst++;
      }
      for (i = dst; i < MAX_ENEMIES_IN_TEAM; i++)
      {
         memset(&g_Battle.rgEnemy[i], 0, sizeof(BATTLEENEMY));
      }
      if (dst > 0)
      {
         g_Battle.wMaxEnemyIndex = (WORD)(dst - 1);
         g_StoryBattle.fToadMountainPure = TRUE;
      }
      return;
   }

   // 3. Capital Black Spider Forest: track renamed 玄蛛精 fight
   if ((wEnemyTeam == STORY_TEAM_CAPITAL_SPIDER || wEnemyTeam == 42) &&
       (g_StoryBattle.fForceCapitalSpider || gpGlobals->wNumScene == p->wSceneSpiderForest))
   {
      g_StoryBattle.fCapitalSpider = TRUE;
      return;
   }

   // 4. Final Boss scaling for 4-hero full-ultimate party (clamped safely to <= 32000)
   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      WORD wObj = g_Battle.rgEnemy[i].wObjectID;
      BOOL fMatchTeam = (wEnemyTeam == STORY_TEAM_BAIYUE_ORIG ||
                         wEnemyTeam == STORY_TEAM_BAIYUE_DREAM_1 ||
                         wEnemyTeam == STORY_TEAM_BAIYUE_DREAM_2);
      BOOL fMatchID = (wObj == STORY_ENEMY_BAIYUE ||
                       wObj == STORY_ENEMY_BAIYUE_ENRAGED ||
                       wObj == STORY_ENEMY_WATER_BEAST_REVIVED ||
                       wObj == STORY_ENEMY_BAIYUE_MERGED);
      BOOL fMatchName = FALSE;
      if (!fMatchID && wObj != 0)
      {
         LPCWSTR pszEnemyName = PAL_GetWord(wObj);
         if (pszEnemyName != NULL &&
             (wcsstr(pszEnemyName, L"拜月") != NULL ||
              wcsstr(pszEnemyName, L"水魔兽") != NULL ||
              wcsstr(pszEnemyName, L"水魔獸") != NULL))
         {
            fMatchName = TRUE;
         }
      }

      if ((fMatchTeam && fMatchID) || fMatchName)
      {
         DWORD dwNewHP = ((DWORD)g_Battle.rgEnemy[i].e.wHealth * 135u) / 100u;
         SHORT sAtk    = (SHORT)g_Battle.rgEnemy[i].e.wAttackStrength;
         SHORT sMag    = (SHORT)g_Battle.rgEnemy[i].e.wMagicStrength;
         if (dwNewHP > 32000u) dwNewHP = 32000u;
         // Gently boost signed PAL1 attack/magic offsets (+25, safely capped)
         if (sAtk < 120) sAtk = (SHORT)(sAtk + 25);
         if (sMag < 120) sMag = (SHORT)(sMag + 25);
         g_Battle.rgEnemy[i].e.wHealth         = (WORD)dwNewHP;
         g_Battle.rgEnemy[i].e.wAttackStrength = (WORD)sAtk;
         g_Battle.rgEnemy[i].e.wMagicStrength  = (WORD)sMag;
         g_StoryBattle.fFinalBossScaled = TRUE;
      }
   }
}

VOID
PAL_StoryOnBattleEnd(
   INT             iBattleResult
)
{
   if (iBattleResult == kBattleResultWon)
   {
      if (g_StoryBattle.fToadMountainPure)
      {
         PAL_StorySetFlag(kStoryFlag_ToadCleared);
      }
      if (g_StoryBattle.fCapitalSpider && !g_StoryBattle.fForceCapitalSpider)
      {
         PAL_StorySetFlag(kStoryFlag_SpiderCleared);
      }
   }
   g_StoryBattle.fToadMountainPure = FALSE;
   g_StoryBattle.fCapitalSpider    = FALSE;
   g_StoryBattle.fFinalBossScaled  = FALSE;
}

LPCWSTR
PAL_StoryGetBattleEnemyDisplayName(
   WORD            wEnemyIndex,
   WORD            wObjectID,
   LPCWSTR         szDefaultName
)
{
   if (g_StoryBattle.iActiveHall >= 0 && g_StoryBattle.iActiveHall < kHallCount)
   {
      const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);
      if (pDef != NULL)
      {
         if (wEnemyIndex == 0)
         {
            return pDef->szMasterName;
         }
         if (wEnemyIndex == 1)
         {
            return pDef->szBeastName;
         }
      }
   }

   if (g_StoryBattle.fCapitalSpider &&
       (wObjectID == STORY_ENEMY_BLACK_SPIDER || wObjectID == STORY_ENEMY_SIX_LEG_SPIDER))
   {
      return L"玄蛛精";
   }

   return szDefaultName;
}

// ============================================================================
// Five Poison Hall encounter runner (Shallow Floors 1..5)
// ============================================================================

static VOID
STORY_HideHallGuardsOnVictory(
   FIVEPOISONHALL  hall
)
{
   if (STORY_IsWin95() && hall >= 0 && hall < kHallCount)
   {
      const HALLGUARDPLACEMENT *g = &g_rgPal98HallGuards[hall];
      STORY_HideEventRange(g->wMasterEv, g->wMasterEv);
      STORY_HideEventRange(g->wBeastEv, g->wBeastEv);
   }
}

static BOOL
STORY_RunHallTrial(
   FIVEPOISONHALL  hall
)
{
   const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef(hall);
   BATTLERESULT res;

   if (pDef == NULL)
   {
      return TRUE;
   }
   if (PAL_StoryHasFlag(pDef->dwDoneFlag))
   {
      STORY_HideHallGuardsOnVictory(hall);
      return TRUE;
   }

   // Pre-battle intro tailored to each Hall Master
   switch (hall)
   {
   case kHallToad:
      STORY_ShowDialog(kDialogUpper, FACE_TOADMOTHER, L"金蟾鬼母：",
         L"哼！来闯白苗五毒试炼的小鬼们，",
         L"老身镇守试炼窟第一关『蟾蜍堂』，",
         L"先接下我和大金蟾的毒瘴再说！");
      break;

   case kHallSpider:
      STORY_ShowDialog(kDialogUpper, FACE_DUNIANGZI, L"毒娘子：",
         L"呵呵，能过老鬼婆那关倒有几分本事。",
         L"我乃五毒教蜘蛛堂堂主毒娘子，不靠妖身，",
         L"凭手中毒丝与巨型毒蛛便足矣——接招吧！");
      break;

   case kHallCentipede:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BAIZUWENG, L"百足翁·墨千足：",
         L"桀桀桀，好久没人走到这『蜈蚣堂』了！",
         L"老夫驯养的五毒巨蜈蚣甲硬如铁，",
         L"四个小娃娃，且看你们如何破我百虫阵！");
      break;

   case kHallSnake:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BILINPOPO, L"碧鳞婆婆：",
         L"慢着……这姑娘身上，竟有远古女娲灵蛇的血脉？",
         L"既入我『灵蛇堂』，便容不得半点侥幸，",
         L"老身须亲自试过你们的斤两，方能放你们见盖首座！");
      break;

   case kHallScorpion:
      STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
         L"哈哈，李公子、林姑娘，野店一别，想不到真在苗疆重逢了！",
         L"连灵儿公主与阿奴少主都齐聚于此，甚好！",
         L"我乃蝎子堂主兼五堂首座，过了我这最后一关，五毒珠便归你们！");
      break;

   default:
      break;
   }

   // Run the Dual Boss battle (in headless UNIT_TEST, skip rendering and succeed cleanly)
   g_StoryBattle.iActiveHall = (INT)hall;
   if (gpScreen != NULL)
   {
      res = PAL_StartBattle(STORY_TEAM_GAI_AND_SCORPION, TRUE);
   }
   else
   {
      res = kBattleResultWon;
   }
   g_StoryBattle.iActiveHall = -1;

   if (res != kBattleResultWon)
   {
      STORY_ShowDialog(kDialogUpper, FACE_NONE, NULL,
         L"五毒试炼尚未通过，先重整旗鼓再来挑战吧！", NULL, NULL);
      return FALSE;
   }

   PAL_StorySetFlag(pDef->dwDoneFlag);
   STORY_HideHallGuardsOnVictory(hall);
   STORY_HealPartyRespite();

   // Post-battle resolution
   switch (hall)
   {
   case kHallToad:
      STORY_ShowDialog(kDialogUpper, FACE_TOADMOTHER, L"金蟾鬼母：",
         L"罢了罢了，算你们过关！身后阶梯已开。",
         L"二层中央阶梯口由毒娘子的蜘蛛堂镇守，可别大意了。",
         L"（队伍已稍作调息，气血真气恢复！）");
      break;

   case kHallSpider:
      STORY_ShowDialog(kDialogUpper, FACE_DUNIANGZI, L"毒娘子：",
         L"好凌厉的配合……看来阿奴少主找来的帮手确非泛泛之辈。",
         L"蜘蛛堂放行！三层南侧大殿百足翁的蜈蚣甲壳极硬，多用法术破阵吧。",
         L"（队伍已稍作调息，气血真气恢复！）");
      break;

   case kHallCentipede:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BAIZUWENG, L"百足翁·墨千足：",
         L"哎哟，老夫的宝贝蜈蚣竟被打服了！佩服，佩服！",
         L"去吧去吧，四层东北通道口的碧鳞婆婆脾气怪得很，祝你们好运！",
         L"（队伍已稍作调息，气血真气恢复！）");
      break;

   case kHallSnake:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BILINPOPO, L"碧鳞婆婆：",
         L"果真是女娲后人……老身心服口服，通往五层之路已开。",
         L"前方终关由盖首座在五层东北阶梯口亲自镇守；据古籍传闻，试炼窟更深处藏着",
         L"远古女娲遗迹，过了盖首座那一关，或许便是你的机缘所在。");
      break;

   case kHallScorpion:
      // Award Five Poison Bead (Item 262) + White Miao Silver Crown (588) and unlock Pray-for-Rain!
      if (gpGlobals != NULL)
      {
         PAL_AddItemToInventory(STORY_ITEM_FIVE_POISON_BEAD, 1);
         if (PAL_SkillRedesignEnabled())
         {
            PAL_AddItemToInventory(EQUIP_ID_BAIMIAO_YINGUAN, 1);
         }
      }
      STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
         L"痛快！好久没打得这么酣畅淋漓了！",
         PAL_SkillRedesignEnabled()
            ? L"我代表教主（白苗族长），正式将镇教之宝『五毒珠』与『白苗银冠』赐予你们！"
            : L"我代表教主（白苗族长），正式将镇教之宝『五毒珠』赐予你们！",
         L"如今五毒试炼已成，你们随时可回大理复命，开启祭坛祈雨大典！");
      STORY_ShowDialog(kDialogLower, FACE_GAILUOJIAO, L"盖罗娇：",
         L"对了，身后阶梯再往下还连着极深的古老迷宫，据说布满诡异传送阵、",
         L"藏有不少绝世秘宝，最底层更传说有远古『女娲遗迹』。",
         L"连我们五毒教弟子也很少深入，你们既有五毒珠护体，不妨下去探个究竟！");
      STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
         PAL_SkillRedesignEnabled()
            ? L"获得「五毒珠」与「白苗银冠」！已解锁大理祭坛祈雨主线！"
            : L"获得「五毒珠」！已解锁大理祭坛祈雨主线！",
         NULL, NULL);
      break;

   default:
      break;
   }

   return TRUE;
}

// ============================================================================
// Scene entry hook: Entrance 5-Pair Honor Guard & Visible Hall Masters
// ============================================================================

static BOOL
STORY_IsDaliChiefScene(
   const STORYVERSIONPROFILE *p,
   WORD            wSceneNum
)
{
   // Only interior Chief Hall scenes (never outdoor Dali City entrance 203/202)
   if (p->fIsWin95)
   {
      return (wSceneNum == 204 || wSceneNum == 205 ||
              wSceneNum == 230 || wSceneNum == 231 || wSceneNum == 232);
   }
   return (wSceneNum == STORY_SCENE_DALI_CHIEF_LATE ||
           wSceneNum == 203 || wSceneNum == 263);
}

static VOID
STORY_RunTestHallDuel(
   FIVEPOISONHALL  hall
)
{
   switch (hall)
   {
   case kHallToad:
      STORY_ShowDialog(kDialogUpper, FACE_TOADMOTHER, L"金蟾鬼母：",
         L"哼！来见识老身与大金蟾的毒瘴吧！", NULL, NULL);
      break;
   case kHallSpider:
      STORY_ShowDialog(kDialogUpper, FACE_DUNIANGZI, L"毒娘子：",
         L"我乃蜘蛛堂堂主毒娘子，凭手中毒丝与巨型毒蛛便足矣——接招吧！", NULL, NULL);
      break;
   case kHallCentipede:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BAIZUWENG, L"百足翁·墨千足：",
         L"桀桀桀，且看你们如何破老夫与五毒巨蜈蚣的百虫阵！", NULL, NULL);
      break;
   case kHallSnake:
      STORY_ShowDialog(kDialogUpper, STORY_FACE_BILINPOPO, L"碧鳞婆婆：",
         L"老身镇守灵蛇堂，便来亲自试过你们的斤两！", NULL, NULL);
      break;
   case kHallScorpion:
      STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
         L"哈哈，我乃蝎子堂主兼五堂首座，来与我和巨毒蝎痛快一战！", NULL, NULL);
      break;
   default:
      return;
   }

   g_StoryBattle.iActiveHall = (INT)hall;
   if (gpScreen != NULL)
   {
      PAL_StartBattle(STORY_TEAM_GAI_AND_SCORPION, TRUE);
   }
   g_StoryBattle.iActiveHall = -1;
   STORY_HealPartyRespite();
}

static VOID
STORY_RunTestXuanzhujingDuel(
   VOID
)
{
   STORY_ShowDialog(kDialogUpper, STORY_FACE_XUANZHUJING, L"玄蛛精：",
      L"嘶嘶……竟敢闯入本座蛛网，统统留下当点心吧！", NULL, NULL);

   g_StoryBattle.fForceCapitalSpider = TRUE;
   if (gpScreen != NULL)
   {
      PAL_StartBattle(STORY_TEAM_CAPITAL_SPIDER, TRUE);
   }
   g_StoryBattle.fForceCapitalSpider = FALSE;
   g_StoryBattle.fCapitalSpider      = FALSE;
   STORY_HealPartyRespite();
}

static BOOL
STORY_PartyHasRole(
   WORD            wRole
)
{
   INT i;
   if (gpGlobals == NULL) return FALSE;
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
   {
      if (gpGlobals->rgParty[i].wPlayerRole == wRole)
      {
         return TRUE;
      }
   }
   return FALSE;
}

static VOID
STORY_StepPartyBackFromTrigger(
   VOID
)
{
   INT iCurX, iCurY, iBackX, iBackY;
   if (gpGlobals == NULL)
   {
      return;
   }
   iCurX = PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset);
   iCurY = PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset);
   iBackX = gpGlobals->rgTrail[1].x;
   iBackY = gpGlobals->rgTrail[1].y;
   if ((iBackX == 0 && iBackY == 0) || (iBackX == iCurX && iBackY == iCurY))
   {
      INT dx = (gpGlobals->wPartyDirection == kDirWest || gpGlobals->wPartyDirection == kDirSouth) ? 16 : -16;
      INT dy = (gpGlobals->wPartyDirection == kDirWest || gpGlobals->wPartyDirection == kDirNorth) ? 8 : -8;
      iBackX = iCurX + dx;
      iBackY = iCurY + dy;
   }
   gpGlobals->viewport = PAL_XY(iBackX - PAL_X(gpGlobals->partyoffset),
                                iBackY - PAL_Y(gpGlobals->partyoffset));
   gpGlobals->rgTrail[0].x = (WORD)iBackX;
   gpGlobals->rgTrail[0].y = (WORD)iBackY;
}

static BOOL
STORY_SetupPal98TrialValleyHonorGuard(
   WORD            wSceneNum
)
{
   BOOL fSpritesChanged = FALSE;

   if (wSceneNum == STORY_WIN95_SCENE_TRIAL_OUTER_VALLEY)
   {
      // Outer Valley (Sc 215, Map 212): once unlocked, part roadside guards to left/right edges
      if (PAL_StoryIsTrialCaveUnlocked() && gpGlobals->g.nEventObject >= 3653)
      {
         fSpritesChanged |= STORY_ConfigureNpcEvent(3648, 1344, 688, SPR_MIAO_SOLDIER,   3, 2, 1, STORY_SCRIPT_HONOR_GUARD);
         fSpritesChanged |= STORY_ConfigureNpcEvent(3652, 1344, 720, SPR_BEAST_TOAD,     0, 2, 1, STORY_SCRIPT_HONOR_GUARD);
         fSpritesChanged |= STORY_ConfigureNpcEvent(3651, 1344, 752, SPR_MIAO_SOLDIER,   3, 2, 1, STORY_SCRIPT_HONOR_GUARD);
         fSpritesChanged |= STORY_ConfigureNpcEvent(3649, 1504, 688, SPR_MIAO_SOLDIER,   3, 0, 1, STORY_SCRIPT_HONOR_GUARD);
         fSpritesChanged |= STORY_ConfigureNpcEvent(3653, 1504, 720, SPR_BEAST_SCORPION, 0, 0, 1, STORY_SCRIPT_HONOR_GUARD);
         fSpritesChanged |= STORY_ConfigureNpcEvent(3650, 1504, 752, SPR_MIAO_SOLDIER,   3, 0, 1, STORY_SCRIPT_HONOR_GUARD);
      }
   }
   else if (wSceneNum == STORY_WIN95_SCENE_TRIAL_FRONT_VALLEY &&
            gpGlobals->g.nEventObject >= 3668)
   {
      // Front Valley (Sc 216, Map 213):
      // Replace the blocking scorpion squad with 5 pairs of White Miao Female Soldiers +
      // all 5 Poison Beasts (Toad, Spider, Centipede, Snake, Scorpion) lining BOTH sides
      // of the avenue, leaving the central road completely open!
      // Left (SW) flank facing NE/East:
      fSpritesChanged |= STORY_ConfigureNpcEvent(3662, 1024, 272, SPR_MIAO_SOLDIER,    3, 2, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3659, 1056, 288, SPR_BEAST_TOAD,      0, 2, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3663, 1056, 304, SPR_MIAO_SOLDIER,    3, 2, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3660, 1104, 328, SPR_BEAST_SPIDER,    0, 2, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3664, 1136, 344, SPR_MIAO_SOLDIER,    3, 2, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3661, 1168, 360, SPR_BEAST_CENTIPEDE, 0, 2, 1, STORY_SCRIPT_HONOR_GUARD);

      // Right (NE) flank facing SW:
      fSpritesChanged |= STORY_ConfigureNpcEvent(3665, 1184, 320, SPR_MIAO_SOLDIER,    3, 0, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3666, 1216, 336, SPR_BEAST_SNAKE,     0, 0, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3667, 1248, 352, SPR_MIAO_SOLDIER,    3, 0, 1, STORY_SCRIPT_HONOR_GUARD);
      fSpritesChanged |= STORY_ConfigureNpcEvent(3668, 1264, 392, SPR_BEAST_SCORPION,  0, 0, 1, STORY_SCRIPT_HONOR_GUARD);

      // Gai Luojiao (Ev 3658): stands at the head of the avenue until intro done, then moves to Floor 5
      if (PAL_StoryHasFlag(kStoryFlag_TrialCaveIntroDone))
      {
         STORY_HideEventRange(3658, 3658);
      }
      else
      {
         gpGlobals->g.lprgEventObject[3658 - 1].sState = kObjStateBlocker;
         gpGlobals->g.lprgEventObject[3658 - 1].wTriggerMode = 2;
      }
   }

   return fSpritesChanged;
}

static BOOL
STORY_SetupPal98HallGuardNpcs(
   WORD            wSceneNum
)
{
   INT iHall = PAL_StoryGetHallForScene(wSceneNum);
   const FIVEPOISONHALLDEF  *pDef;
   const HALLGUARDPLACEMENT *g;
   BOOL fSpritesChanged = FALSE;

   if (iHall < 0 || iHall >= kHallCount)
   {
      return FALSE;
   }

   pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)iHall);
   g    = &g_rgPal98HallGuards[iHall];

   if (g->wExtraHideEv1 != 0)
   {
      STORY_HideEventRange(g->wExtraHideEv1, g->wExtraHideEv1);
   }
   if (g->wExtraHideEv2 != 0)
   {
      STORY_HideEventRange(g->wExtraHideEv2, g->wExtraHideEv2);
   }

   if (PAL_StoryHasFlag(pDef->dwDoneFlag))
   {
      // Already defeated -> Hall Master & Beast have stepped aside
      STORY_HideEventRange(g->wMasterEv, g->wMasterEv);
      STORY_HideEventRange(g->wBeastEv, g->wBeastEv);
      return FALSE;
   }

   // Place visible Hall Master + Signature Giant Poison Beast waiting right in front of the main stair!
   fSpritesChanged |= STORY_ConfigureNpcEvent(
      g->wMasterEv, g->wMasterX, g->wMasterY,
      g->wMasterSpr, g->wMasterFrames, g->wDir,
      2, (WORD)(STORY_SCRIPT_HALL_BASE + iHall));

   fSpritesChanged |= STORY_ConfigureNpcEvent(
      g->wBeastEv, g->wBeastX, g->wBeastY,
      g->wBeastSpr, 0, g->wDir,
      2, (WORD)(STORY_SCRIPT_HALL_BASE + iHall));

   return fSpritesChanged;
}

VOID
PAL_StoryOnEnterScene(
   WORD            wSceneNum
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   BOOL fSpritesChanged = FALSE;

   if (gpGlobals == NULL || gpGlobals->g.lprgEventObject == NULL)
   {
      return;
   }

   // 1. Toad Mountain Cave: hide 金蟾鬼母's sprite so only the giant toad blocks the way
   if (wSceneNum == p->wSceneToadCave)
   {
      if ((INT)p->wEvToadMother <= gpGlobals->g.nEventObject && p->wEvToadMother > 0)
      {
         gpGlobals->g.lprgEventObject[p->wEvToadMother - 1].wSpriteNum = 0;
         if (PAL_StoryHasFlag(kStoryFlag_ToadCleared))
         {
            STORY_HideEventRange(p->wEvToadMother, p->wEvToadMother);
            STORY_HideEventRange(p->wEvToadBeast, p->wEvToadBeast);
            STORY_HideEventRange(p->wEvToadBelly, p->wEvToadBelly);
         }
      }
   }

   // 2. Trial Cave Entrance Honor Guard & Visible 5-Hall Masters
   if (p->fIsWin95)
   {
      fSpritesChanged |= STORY_SetupPal98TrialValleyHonorGuard(wSceneNum);
      fSpritesChanged |= STORY_SetupPal98HallGuardNpcs(wSceneNum);
   }
   else
   {
      if (wSceneNum == p->wSceneTrialFrontValley &&
          PAL_StoryHasFlag(kStoryFlag_TrialCaveIntroDone))
      {
         STORY_HideEventRange(p->wEvTrialGai, p->wEvTrialGai);
      }
   }

   if (fSpritesChanged && gpScreen != NULL)
   {
      PAL_SetLoadFlags(kLoadScene);
      PAL_LoadResources();
   }
}

VOID
PAL_StoryOnSceneReady(
   WORD            wSceneNum
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   WORD wQilinScene = p->fIsWin95 ? STORY_WIN95_SCENE_QILIN_CAVE : STORY_SCENE_QILIN_CAVE;
   WORD wPrayAltarScene = p->fIsWin95 ? STORY_WIN95_SCENE_PRAY_ALTAR_START : STORY_SCENE_PRAY_ALTAR_START;

   if (!PAL_StoryRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   // 1. Dali Chief Hall after Ling'er recovers: grant Chief's blessing for Trial Cave
   if (STORY_IsDaliChiefScene(p, wSceneNum) &&
       PAL_StoryHasFlag(kStoryFlag_LingerRecovered) &&
       !PAL_StoryHasFlag(kStoryFlag_DaliChiefVisited))
   {
      PAL_StorySetFlag(kStoryFlag_DaliChiefVisited);
      STORY_ShowDialog(kDialogUpper, FACE_MIAOCHIEF, L"白苗族长：",
         L"灵儿公主无恙、四位少侠齐聚，实乃我白苗之幸！",
         L"祈雨事关两族存亡，动身前请先往城外试炼窟寻盖罗娇，",
         L"通过我白苗五毒教五堂试炼、取得『五毒珠』后，再来开启祈雨大典！");
      return;
   }

   // 2. Fire Qilin Cave: 3-hero banter (Xiaoyao + Yueru + A'nu)
   if (wSceneNum == wQilinScene &&
       PAL_StoryHasFlag(kStoryFlag_ShenmulinAnuMet) &&
       !PAL_StoryHasFlag(kStoryFlag_QilinBanterDone) &&
       STORY_PartyHasRole(STORY_ROLE_YUERU) &&
       STORY_PartyHasRole(STORY_ROLE_ANU))
   {
      PAL_StorySetFlag(kStoryFlag_QilinBanterDone);
      STORY_ShowDialog(kDialogUpper, FACE_YUERU, L"林月如：",
         L"好炙热的洞窟！阿奴妹妹跟紧些，火麒麟性情暴烈，待会儿咱们联手制住它！", NULL, NULL);
      STORY_ShowDialog(kDialogLower, FACE_ANU, L"阿奴：",
         L"放心啦月如姐姐，有你和李大哥在前面顶着，我的毒蛊正好大显身手！", NULL, NULL);
      return;
   }

   // 3. Nuwa Temple / Pray Rain Altar: 4-hero Yueru encouragement
   if (wSceneNum == wPrayAltarScene &&
       PAL_StoryHasFlag(kStoryFlag_PrayRainStarted) &&
       !PAL_StoryHasFlag(kStoryFlag_PrayAltarBanterDone) &&
       STORY_PartyHasRole(STORY_ROLE_YUERU) &&
       STORY_PartyHasRole(STORY_ROLE_LINGER))
   {
      PAL_StorySetFlag(kStoryFlag_PrayAltarBanterDone);
      STORY_ShowDialog(kDialogUpper, FACE_YUERU, L"林月如：",
         L"灵儿妹子，这里便是女娲神殿了吧？有我们三人陪着你，只管安心祈雨！", NULL, NULL);
      STORY_ShowDialog(kDialogLower, FACE_LINGER, L"赵灵儿：",
         L"嗯……谢谢月如姐姐，谢谢逍遥哥哥与阿奴妹妹。", NULL, NULL);
      return;
   }

   // 4. Nanzhao Palace / Abyss approach: 4-hero pre-finale banter
   if ((wSceneNum == 287 || wSceneNum == 290) &&
       PAL_StoryHasFlag(kStoryFlag_PrayRainStarted) &&
       !PAL_StoryHasFlag(kStoryFlag_PalaceBanterDone) &&
       STORY_PartyHasRole(STORY_ROLE_YUERU))
   {
      PAL_StorySetFlag(kStoryFlag_PalaceBanterDone);
      STORY_ShowDialog(kDialogUpper, FACE_YUERU, L"林月如：",
         L"拜月教主机关算尽，今日便是了结这一切的时候——四人并肩，绝不退缩！", NULL, NULL);
   }
}

// ============================================================================
// Script instruction interception hook (called from script.c)
// ============================================================================

static VOID
STORY_TriggerShushanInheritance(
   VOID
)
{
   if (PAL_StoryHasFlag(kStoryFlag_ShushanUltUnlocked))
   {
      return;
   }

   PAL_StorySetFlag(kStoryFlag_ShushanUltUnlocked);
   if (gpGlobals != NULL && PAL_SkillRedesignEnabled())
   {
      PAL_AddItemToInventory(EQUIP_ID_QINGLONG_BIXUEYU, 1);
   }

   STORY_ShowDialog(kDialogUpper, FACE_YUERU, L"林月如：",
      L"剑圣前辈！晚辈林月如，家父林天南临别时再三叮嘱，",
      L"若日后来到蜀山，务必代他老人家向您问安请教。", NULL);
   STORY_ShowDialog(kDialogLower, FACE_JIANSHEG, L"剑圣：",
      PAL_SkillRedesignEnabled()
         ? L"原来是天南老弟的千金！你爹当年曾将林家先祖绝学残卷与『青龙碧血玉』"
         : L"原来是天南老弟的千金！你爹当年曾将林家先祖绝学残卷",
      L"托付于我印证。观你一路历练、锋芒已敛，正合破境之机——",
      PAL_SkillRedesignEnabled()
         ? L"这套林家家传心诀『武神、九天玄女、财神』与古玉，今日便一并还予你吧！"
         : L"这套林家家传绝学心诀，今日便一并点化予你吧！");
   STORY_ShowDialog(kDialogUpper, FACE_JIUJIANXIAN, L"酒剑仙：",
      L"哈哈！师兄这么大方，我这做师父的也不能小气！",
      L"逍遥，本门『剑神、三清降世、斗尊』三脉心法连同『酒神』，",
      L"一并传你！待你们修为臻至三十六重（Lv 36），神技自会融会贯通！");
   STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
      PAL_SkillRedesignEnabled()
         ? L"获得「青龙碧血玉」！逍遥与月如已得蜀山神技传承！（达 36 级解封）"
         : L"逍遥与月如已得蜀山神技传承！（达 36 级解封）",
      NULL, NULL);
}

static VOID
STORY_TriggerNuwaRuinsInheritance(
   VOID
)
{
   if (PAL_StoryHasFlag(kStoryFlag_TrialCaveUltUnlocked))
   {
      STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
         L"女娲遗迹的远古灵光依旧温润地映照着四人。", NULL, NULL);
      return;
   }

   PAL_StorySetFlag(kStoryFlag_TrialCaveUltUnlocked);
   if (gpGlobals != NULL && PAL_SkillRedesignEnabled())
   {
      PAL_AddItemToInventory(EQUIP_ID_NUWA_SHUANGJIAN, 1);
      PAL_AddItemToInventory(EQUIP_ID_MENGHUA_TIANSHE, 1);
   }

   STORY_ShowDialog(kDialogUpper, FACE_LINGER, L"赵灵儿：",
      L"这座古老祭坛……竟然呼应着我体内的女娲血脉！",
      PAL_SkillRedesignEnabled()
         ? L"风、雷、雪、火、山五灵之力与先祖圣器『女娲双剑』『梦华天蛇冠』正在现世……"
         : L"风、雷、雪、火、山五灵之力与女娲圣灵真诀正在呼应苏醒……",
      NULL);
   STORY_ShowDialog(kDialogLower, FACE_ANU, L"阿奴：",
      L"咦？连我白苗巫月先祖的毒蛊圣印也在发光耶！",
      L"原来这就是盖姐姐说的传说遗迹——我的毒神、蛊神与苗族先祖秘法",
      L"全都豁然开朗啦！");
   STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
      PAL_SkillRedesignEnabled()
         ? L"获得「女娲双剑」与「梦华天蛇冠」！灵儿与阿奴已获女娲遗迹传承！（Lv 36 解封）"
         : L"灵儿与阿奴已获女娲遗迹神技传承！（Lv 36 解封）",
      NULL, NULL);
}

static VOID
STORY_PlayHappyEndingEpilogue(
   VOID
)
{
   if (PAL_StoryHasFlag(kStoryFlag_HappyEndingDone))
   {
      return;
   }

   PAL_StorySetFlag(kStoryFlag_HappyEndingDone);

   STORY_ShowDialog(kDialogUpper, FACE_LINGER_HOLY, L"赵灵儿：",
      L"水魔兽遇水重生，若不趁此刻彻底净化，洪水必将吞没南诏……",
      L"逍遥哥哥、月如姐姐、阿奴，请把你们的力量借给我！", NULL);
   STORY_ShowDialog(kDialogLower, FACE_XIAOYAO, L"李逍遥：",
      L"这一次，我绝不会放开你的手！",
      L"蜀山剑意与女娲圣灵合璧——我们四个人一起破了这场天劫！", NULL);
   STORY_ShowDialog(kDialogUpper, FACE_YUERU, L"林月如：",
      L"没错！锁妖塔都没能拆散我们，区区水魔兽更休想！",
      L"说好了要吃到老、玩到老，一个都不准少！", NULL);
   STORY_ShowDialog(kDialogLower, FACE_ANU, L"阿奴：",
      L"哼，巫月先祖保佑——大坏蛋彻底完蛋啦！",
      L"灵儿姐姐撑住，我们接住你了！", NULL);
   STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
      L"四道神技光华冲霄而起，拜月与水魔兽的魔气彻底消散。",
      L"洪水退去，阳光穿透云层——灵儿虽灵力耗尽昏厥，却平安生还！",
      L"李逍遥、林月如、赵灵儿、阿奴四人相视而笑，迎来圆满结局。");
}

BOOL
PAL_StoryOnScriptInstruction(
   WORD           *pwScriptEntry,
   WORD            wEventObjectID
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   WORD wEntry;
   INT  h;

   (void)wEventObjectID;

   if (pwScriptEntry == NULL || gpGlobals == NULL)
   {
      return FALSE;
   }

   wEntry = *pwScriptEntry;

   // =========================================================================
   // 0. Dynamic Story Redesign Sentinel NPCs (0xFFF0..0xFFF5)
   // =========================================================================
   if (wEntry == STORY_SCRIPT_HONOR_GUARD)
   {
      STORY_ShowDialog(kDialogUpper, FACE_NONE, L"白苗五毒教弟子：",
         L"参见阿奴少主与灵儿公主！",
         L"我等奉族长与盖首座之命携五毒兽列阵迎候，道路已让开。",
         L"五位堂主正在试炼窟浅层各主阶梯入口恭候大驾！");
      return TRUE;
   }

   if (wEntry >= STORY_SCRIPT_TEST_HALL_BASE &&
       wEntry < (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallCount))
   {
      STORY_RunTestHallDuel((FIVEPOISONHALL)(wEntry - STORY_SCRIPT_TEST_HALL_BASE));
      return TRUE;
   }

   if (wEntry == STORY_SCRIPT_TEST_XUANZHUJING)
   {
      STORY_RunTestXuanzhujingDuel();
      return TRUE;
   }

   if (wEntry >= STORY_SCRIPT_HALL_BASE &&
       wEntry < (WORD)(STORY_SCRIPT_HALL_BASE + kHallCount))
   {
      STORY_RunHallTrial((FIVEPOISONHALL)(wEntry - STORY_SCRIPT_HALL_BASE));
      return TRUE;
   }

   // =========================================================================
   // 1. Yuhang Town Auntie's Scroll -> Qigong foreshadowing
   // =========================================================================
   if (wEntry < gpGlobals->g.nScriptEntry &&
       gpGlobals->g.lprgScriptEntry[wEntry].wOperation == 0xFFFF &&
       gpGlobals->g.lprgScriptEntry[wEntry].rgwOperand[0] == p->wMsgYuhangScroll)
   {
      STORY_ShowDialog(kDialogLower, FACE_NONE, NULL,
         L"手卷上除飞龙探云手与冰心诀外，亦载有李家祖传吐纳气功心法。", NULL, NULL);
      return FALSE;
   }

   // =========================================================================
   // 2. Suzhou Lin Family Farewell -> Lin Tiannan Shushan hint
   // =========================================================================
   if ((wEntry == p->wScrLinTiannanA || wEntry == p->wScrLinTiannanB) &&
       !PAL_StoryHasFlag(kStoryFlag_LinTiannanHint))
   {
      PAL_StorySetFlag(kStoryFlag_LinTiannanHint);
      STORY_ShowDialog(kDialogUpper, FACE_LINTIANNAN, L"林天南：",
         L"如儿，此去江湖路远，你性子急，家传绝学最后一层火候始终差了点拨。",
         L"老夫与蜀山独孤剑圣乃多年拜把兄弟，早年曾将林家先祖心诀托他印证——",
         L"日后若途经蜀山，切记代我拜见剑圣前辈，他老人家必能指点于你！");
      return FALSE;
   }

   // =========================================================================
   // 3. Toad Mountain: Remove 金蟾鬼母, fight pure Giant Toad, NO 五毒珠!
   // =========================================================================
   if ((wEntry == p->wScrToadTriggerA) ||
       (wEntry == p->wScrToadTriggerB) ||
       (p->wScrToadTriggerC != 0 && wEntry == p->wScrToadTriggerC))
   {
      BATTLERESULT res;
      WORD wEndTarget = (p->wScrToadTriggerC != 0 && wEntry == p->wScrToadTriggerC)
         ? p->wScrToadEndAlt : p->wScrToadEndMain;

      if (PAL_StoryHasFlag(kStoryFlag_ToadCleared))
      {
         *pwScriptEntry = wEndTarget;
         return TRUE;
      }

      STORY_ShowDialog(kDialogUpper, FACE_XIAOYAO, L"李逍遥：",
         L"小心！前方洞口盘踞着一只修炼多年的巨型毒蛤蟆！",
         L"看来不将它赶跑，咱们是过不去了。", NULL);

      g_StoryBattle.fToadMountainPure = TRUE;
      if (gpScreen != NULL)
      {
         res = PAL_StartBattle(STORY_TEAM_TOAD_MOTHER_AND_TOAD, TRUE);
      }
      else
      {
         res = kBattleResultWon;
      }
      g_StoryBattle.fToadMountainPure = FALSE;

      if (res == kBattleResultWon)
      {
         PAL_StorySetFlag(kStoryFlag_ToadCleared);
         STORY_HideEventRange(p->wEvToadMother, p->wEvToadMother);
         STORY_HideEventRange(p->wEvToadBeast, p->wEvToadBeast);
         STORY_HideEventRange(p->wEvToadBelly, p->wEvToadBelly);
         STORY_ShowDialog(kDialogLower, FACE_YUERU, L"林月如：",
            L"好大一只毒蛤蟆！总算解决了，咱们赶紧穿过山洞上路吧。", NULL, NULL);
      }
      *pwScriptEntry = wEndTarget;
      return TRUE;
   }

   if (wEntry == p->wScrToadAddBeadA ||
       wEntry == p->wScrToadAddBeadB ||
       wEntry == p->wScrToadBellyCut)
   {
      if (wEntry == p->wScrToadBellyCut)
      {
         STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
            L"巨型毒蛤蟆已死，腹中并无异物。", NULL, NULL);
         *pwScriptEntry = p->wScrToadBellyEnd;
      }
      else
      {
         *pwScriptEntry = (WORD)(wEntry + 1);
      }
      return TRUE;
   }

   // =========================================================================
   // 4. Wild Inn Gai Luojiao & Purple Gourd passive guard
   // =========================================================================
   if (wEntry == p->wScrWildInnGai)
   {
      STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
         L"日后若是有缘踏足大理白苗，定让两位见识一下",
         L"咱们白苗五毒教的真正手段！", NULL);
      return FALSE;
   }

   if (p->wScrPurpleGourdSkipMagic != 0 && wEntry == p->wScrPurpleGourdSkipMagic)
   {
      *pwScriptEntry = (WORD)(wEntry + 1);
      return TRUE;
   }

   // =========================================================================
   // 5. Shushan Inheritance
   // =========================================================================
   if ((wEntry == p->wScrShushanA || wEntry == p->wScrShushanB) &&
       !PAL_StoryHasFlag(kStoryFlag_ShushanUltUnlocked))
   {
      STORY_TriggerShushanInheritance();
      return FALSE;
   }

   // =========================================================================
   // 6. Lock Demon Tower Collapse & Shenggu Wake-up (Lin Yueru SURVIVES!)
   // =========================================================================
   if (wEntry == p->wScrTowerCollapse && !PAL_StoryHasFlag(kStoryFlag_YueruSurvivedTower))
   {
      PAL_StorySetFlag(kStoryFlag_LingerSnakeAwakened | kStoryFlag_YueruSurvivedTower);
      STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
         L"锁妖塔轰然倾塌之际，林月如催动蜀山所悟林家护体真气，",
         L"与李逍遥合力撑开落石护住赵灵儿——三人齐齐重伤昏迷，",
         L"幸得赶来的独孤剑圣及时救出，送往苗疆圣姑居所救治！");
      return FALSE;
   }

   if (wEntry == p->wScrShengguWake)
   {
      const WORD rgTwo[2] = { STORY_ROLE_XIAOYAO, STORY_ROLE_YUERU };
      PAL_StorySetFlag(kStoryFlag_YueruSurvivedTower);

      STORY_ShowDialog(kDialogUpper, FACE_SHENGGU, L"圣姑：",
         L"呵呵，那丫头命大得很！靠着一身护体真气硬扛了落石，",
         L"经婆婆调养早就醒了，这会儿正等着跟你一块去找凤凰蛋壳呢！", NULL);
      STORY_ShowDialog(kDialogLower, FACE_YUERU, L"林月如：",
         L"呆瓜小贼，灵儿妹子就交给圣姑照看，",
         L"神木林和火麒麟洞，我陪你走一遭！", NULL);

      STORY_SetActivePartyRoles(rgTwo, 2);

      if (p->fIsWin95 && gpGlobals->g.lprgEventObject != NULL && gpGlobals->g.nEventObject >= 2876)
      {
         gpGlobals->g.lprgEventObject[2870 - 1].sState = kObjStateHidden;
         gpGlobals->g.lprgEventObject[2875 - 1].sState = kObjStateHidden;
         gpGlobals->g.lprgEventObject[2876 - 1].sState = kObjStateBlocker;
      }

      if (p->wScrShengguWakeResume != 0)
      {
         *pwScriptEntry = p->wScrShengguWakeResume;
      }
      else
      {
         while (*pwScriptEntry < gpGlobals->g.nScriptEntry &&
                gpGlobals->g.lprgScriptEntry[*pwScriptEntry].wOperation != 0x0000)
         {
            (*pwScriptEntry)++;
         }
      }
      return TRUE;
   }

   // =========================================================================
   // 7. Shenmulin (Wind Bead / Phoenix Shell) -> Yueru x A'nu banter & 3-hero party
   // =========================================================================
   if ((wEntry == p->wScrShenmulinA || wEntry == p->wScrShenmulinB) &&
       !PAL_StoryHasFlag(kStoryFlag_ShenmulinAnuMet))
   {
      const WORD rgThree[3] = { STORY_ROLE_XIAOYAO, STORY_ROLE_YUERU, STORY_ROLE_ANU };
      PAL_StorySetFlag(kStoryFlag_YueruSurvivedTower);
      PAL_StorySetFlag(kStoryFlag_ShenmulinAnuMet);

      STORY_ShowDialog(kDialogUpper, FACE_ANU, L"阿奴：",
         L"哇！这位拿鞭子的姐姐好凶呀，不过身手真利落！",
         L"你是李大哥的红粉知己吗？", NULL);
      STORY_ShowDialog(kDialogLower, FACE_YUERU, L"林月如：",
         L"小鬼头嘴真甜！少贫嘴，咱们还得赶去大理火麒麟洞取麒麟角呢！",
         L"（李逍遥、林月如、阿奴三人同行！）", NULL);

      STORY_SetActivePartyRoles(rgThree, 3);
      return FALSE;
   }

   // =========================================================================
   // 8. Shenggu House Yiru Birth & Cancel 36 Puppet Worms Quest -> 4-HERO PARTY!
   // =========================================================================
   if (wEntry == p->wScrYiruCancelWorms)
   {
      const WORD rgFour[4] = {
         STORY_ROLE_XIAOYAO, STORY_ROLE_LINGER, STORY_ROLE_YUERU, STORY_ROLE_ANU
      };

      PAL_StorySetFlag(kStoryFlag_YueruSurvivedTower);
      PAL_StorySetFlag(kStoryFlag_ShenmulinAnuMet);
      PAL_StorySetFlag(kStoryFlag_LingerRecovered);

      STORY_ShowDialog(kDialogUpper, FACE_SHENGGU, L"圣姑：",
         L"月如丫头平安无事，灵儿也已复原，老婆婆便不用再劳动你们抓什么傀儡虫啦！",
         L"如今大理白苗干旱连年、黑苗步步紧逼，",
         L"你们四人快去大理拜见白苗族长，商议祈雨平乱的大计吧！");
      STORY_ShowDialog(kDialogCenterWindow, FACE_NONE, NULL,
         L"赵灵儿正式归队！李逍遥、林月如、赵灵儿、阿奴四人齐聚！", NULL, NULL);

      STORY_SetActivePartyRoles(rgFour, 4);
      STORY_HealPartyRespite();

      *pwScriptEntry = p->wScrYiruResume;
      return TRUE;
   }

   if (wEntry == p->wScrWormRemind)
   {
      STORY_ShowDialog(kDialogUpper, FACE_SHENGGU, L"圣姑：",
         L"孩子我替你们照看着，快去大理见白苗族长与盖罗娇吧！", NULL, NULL);
      *pwScriptEntry = p->wScrWormRemindEnd;
      return TRUE;
   }

   // =========================================================================
   // 9. Trial Cave Entry Gate
   // =========================================================================
   if (STORY_MatchWordList(wEntry, p->wScrTrialGate, 4))
   {
      if (!PAL_StoryIsTrialCaveUnlocked())
      {
         STORY_ShowDialog(kDialogUpper, FACE_NONE, L"五毒教守卫：",
            L"止步！此处乃白苗五毒教禁地『试炼窟』，",
            L"未得族长允准，任何人不得擅入！",
            L"（须待赵灵儿康复入队并前往大理拜见白苗族长后开启）");
         STORY_StepPartyBackFromTrigger();
         return TRUE;
      }
      if (wEntry != p->wScrTrialGate[0] &&
          !PAL_StoryHasFlag(kStoryFlag_TrialCaveIntroDone))
      {
         PAL_StorySetFlag(kStoryFlag_TrialCaveIntroDone);
         STORY_ShowDialog(kDialogUpper, FACE_NONE, L"五毒教守卫：",
            L"四位是要闯白苗五毒试炼吗？盖首座已在五层蝎子堂等候。",
            L"五位堂主分别在试炼窟浅层 1~5 层主阶梯入口处迎战，",
            L"请依次击败五堂、取得『五毒珠』后再开启祈雨大典！");
         STORY_HideEventRange(p->wEvTrialGai, p->wEvTrialGai);
      }
      return FALSE;
   }

   // Front Valley Gai Luojiao welcome (keeps the 5-pair honor guard visible!)
   if (wEntry == p->wScrTrialGaiAmbush)
   {
      if (!PAL_StoryIsTrialCaveUnlocked())
      {
         STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
            L"此地正在操练五毒兽，未奉族长谕令不得入窟，请回吧！", NULL, NULL);
      }
      else
      {
         PAL_StorySetFlag(kStoryFlag_TrialCaveIntroDone);
         STORY_ShowDialog(kDialogUpper, FACE_GAILUOJIAO, L"盖罗娇：",
            L"阿奴少主、灵儿公主，还有李公子、林姑娘！",
            L"族长既已准许你们参加五毒试炼，我已命五毒仪仗让开山门大道——",
            L"浅层一至四层由蟾蜍、蜘蛛、蜈蚣、灵蛇四堂主在入口迎候，我在五层蝎子堂候着你们！");
         // Only Gai Luojiao heads inside; the 5-pair honor guard stays lined up!
         STORY_HideEventRange(p->wEvTrialGai, p->wEvTrialGai);
      }
      *pwScriptEntry = p->wScrTrialGaiEnd;
      return TRUE;
   }

   // =========================================================================
   // 10. Trial Cave Shallow Floors 1..5 Down-Stairs
   //     On PAL98: Hall Masters visibly wait at each floor's main entrance!
   //     Stepping on an alternate stair before defeating them guides the player
   //     to the Hall Master instead of triggering surprise air combat.
   // =========================================================================
   for (h = 0; h < kHallCount; h++)
   {
      if (STORY_MatchWordList(wEntry, p->wScrHallDown[h], 4))
      {
         const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)h);
         if (PAL_StoryHasFlag(pDef->dwDoneFlag))
         {
            return FALSE; // Hall cleared -> all stairs down open freely!
         }

         if (p->fIsWin95)
         {
            WCHAR szMsg2[128];
            swprintf(szMsg2, sizeof(szMsg2) / sizeof(szMsg2[0]),
               L"本层『%ls』由%ls镇守，请先前往%ls与其交手！",
               pDef->szHallName, pDef->szMasterName, g_rgPal98HallGuards[h].szLocationHint);
            STORY_ShowDialog(kDialogUpper, FACE_NONE, L"五毒结界：",
               L"前路被五毒教试炼结界暂时封住——",
               szMsg2,
               L"（击败本层堂主后，所有下楼阶梯即可通行）");
            STORY_StepPartyBackFromTrigger();
            return TRUE;
         }

         // PAL-DOS fallback: trigger Hall Trial directly
         if (!STORY_RunHallTrial((FIVEPOISONHALL)h))
         {
            return TRUE;
         }
         return FALSE;
      }
   }

   // =========================================================================
   // 11. Trial Cave Bottom Nuwa Ruins (5 Statues)
   // =========================================================================
   if (gpGlobals->wNumScene == p->wSceneTrialNuwaRuins &&
       STORY_MatchWordList(wEntry, p->wScrNuwaStatues, 5))
   {
      STORY_TriggerNuwaRuinsInheritance();
      while (*pwScriptEntry < gpGlobals->g.nScriptEntry &&
             gpGlobals->g.lprgScriptEntry[*pwScriptEntry].wOperation != 0x0000)
      {
         (*pwScriptEntry)++;
      }
      return TRUE;
   }

   // =========================================================================
   // 12. Dali Pray-for-Rain Gate
   // =========================================================================
   if (STORY_MatchWordList(wEntry, p->wScrPrayGate, 3))
   {
      if (!PAL_StoryIsPrayRainUnlocked())
      {
         STORY_ShowDialog(kDialogUpper, FACE_MIAOCHIEF, L"白苗族长：",
            L"祭坛祈雨关系全族气运，须先往试炼窟通过五毒教五堂试炼、",
            L"取得镇教之宝『五毒珠』后，方可开启祈雨大典！", NULL);
         while (*pwScriptEntry < gpGlobals->g.nScriptEntry &&
                gpGlobals->g.lprgScriptEntry[*pwScriptEntry].wOperation != 0x0000)
         {
            (*pwScriptEntry)++;
         }
         return TRUE;
      }
      PAL_StorySetFlag(kStoryFlag_PrayRainStarted);
      return FALSE;
   }

   // =========================================================================
   // 13. Final Boss Victory -> 4-Hero All-Survive Happy Ending (HE)!
   // =========================================================================
   if (STORY_MatchWordList(wEntry, p->wScrFinalEnding, 3))
   {
      if (!PAL_StoryHasFlag(kStoryFlag_HappyEndingDone))
      {
         STORY_PlayHappyEndingEpilogue();
      }
      while (*pwScriptEntry < gpGlobals->g.nScriptEntry &&
             gpGlobals->g.lprgScriptEntry[*pwScriptEntry].wOperation != 0x0000)
      {
         (*pwScriptEntry)++;
      }
      if (gpScreen != NULL)
      {
         PAL_PlayHappyEndingSequence();
         PAL_AdditionalCredits();
#ifndef UNIT_TEST
         PAL_Shutdown(0);
#endif
      }
      return TRUE;
   }

   return FALSE;
}

// ============================================================================
// Playtest Save Generator (Slot 3: 4 Lv99 Max-Stats Heroes at Trial Cave Front Valley)
// ============================================================================

BOOL
PAL_StoryRedesignGenerateTestSaves(
   WORD           *pwOutScene,
   INT            *piOutTileX,
   INT            *piOutTileY
)
{
   static const WORD rgRoles[4] = {
      STORY_ROLE_XIAOYAO, STORY_ROLE_LINGER, STORY_ROLE_YUERU, STORY_ROLE_ANU
   };
   const STORYVERSIONPROFILE *p;
   BOOL fPrevStory, fPrevSkill;
   INT i;

   if (gpGlobals == NULL)
   {
      return FALSE;
   }

   fPrevStory = gConfig.fEnableStoryRedesign;
   fPrevSkill = gConfig.fEnableSkillRedesign;
   gConfig.fEnableStoryRedesign = TRUE;
   gConfig.fEnableSkillRedesign = TRUE;

   PAL_InitGameData(0);
   PAL_SkillRedesignReset();
   PAL_StoryRedesignReset();

   p = STORY_GetProfile();

   // Set up 4-hero Lv99 MAX-STATS party right after Shushan + Ling'er recovery + Dali Chief visit
   for (i = 0; i < 4; i++)
   {
      WORD wRole = rgRoles[i];
      gpGlobals->rgParty[i].wPlayerRole = wRole;
      gpGlobals->g.PlayerRoles.rgwLevel[wRole]          = 99;
      gpGlobals->g.PlayerRoles.rgwMaxHP[wRole]          = 999;
      gpGlobals->g.PlayerRoles.rgwHP[wRole]             = 999;
      gpGlobals->g.PlayerRoles.rgwMaxMP[wRole]          = 999;
      gpGlobals->g.PlayerRoles.rgwMP[wRole]             = 999;
      gpGlobals->g.PlayerRoles.rgwAttackStrength[wRole] = 999;
      gpGlobals->g.PlayerRoles.rgwMagicStrength[wRole]  = 999;
      gpGlobals->g.PlayerRoles.rgwDefense[wRole]        = 999;
      gpGlobals->g.PlayerRoles.rgwDexterity[wRole]      = 999;
      gpGlobals->g.PlayerRoles.rgwFleeRate[wRole]       = 999;
   }
   gpGlobals->wMaxPartyMemberIndex = 3; // 4 heroes
   gpGlobals->dwCash = 999999;

   // Equip top main + dual-weapon offhand gear so every redesigned school works immediately
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][STORY_ROLE_XIAOYAO] = 190; // 太极剑
   PAL_SkillSetOffhandWeapon(STORY_ROLE_XIAOYAO, 0);                               // 空手(气功)
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][STORY_ROLE_LINGER]  = 195; // 天蛇杖
   PAL_SkillSetOffhandWeapon(STORY_ROLE_LINGER, 181);                              // 双龙剑
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][STORY_ROLE_YUERU]   = 180; // 凤鸣剑
   PAL_SkillSetOffhandWeapon(STORY_ROLE_YUERU, 165);                               // 金蛇鞭
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][STORY_ROLE_ANU]     = 188; // 巫月神刀
   PAL_SkillSetOffhandWeapon(STORY_ROLE_ANU, 194);                                 // 冥蛇杖

   for (i = 0; i < (INT)kSkillCount; i++)
   {
      g_SkillSave.wProficiency[i] = SKILL_TEST_MAX_PROF;
   }

   // Give 4 Elemental Beads already collected (Earth, Thunder, Wind, Fire) + Purple Gourd + supplies
   PAL_AddItemToInventory(STORY_ITEM_EARTH_BEAD, 1);
   PAL_AddItemToInventory(STORY_ITEM_THUNDER_BEAD, 1);
   PAL_AddItemToInventory(STORY_ITEM_WIND_BEAD, 1);
   PAL_AddItemToInventory(STORY_ITEM_FIRE_BEAD, 1);
   PAL_AddItemToInventory(STORY_ITEM_PURPLE_GOURD, 1);
   PAL_AddItemToInventory(90, 20);  // 驱魔香 (方便快速赶路测剧情)
   PAL_AddItemToInventory(86, 20);  // 酒 (供酒神测试)

   // Story progression up to Dali Chief visited -> Trial Cave Front Valley ready!
   PAL_StorySetFlag(
      kStoryFlag_LinTiannanHint |
      kStoryFlag_ToadCleared |
      kStoryFlag_SpiderCleared |
      kStoryFlag_ShushanUltUnlocked |
      kStoryFlag_YueruSurvivedTower |
      kStoryFlag_ShenmulinAnuMet |
      kStoryFlag_LingerRecovered |
      kStoryFlag_DaliChiefVisited);

   // Place party right in the middle of the wide open avenue in Front Valley (Map 213)
   // facing Northwest toward Gai Luojiao and the 5-pair Five Poison Honor Guard!
   // Tile (38, 23, 0) -> px (1216, 368), verified open walkable corridor on Map 213!
   gpGlobals->wNumScene       = p->wSceneTrialFrontValley;
   gpGlobals->wNumMusic       = 70;
   gpGlobals->wNumBattleMusic = 37;
   gpGlobals->wNumBattleField = p->wBattlefieldTrialValley;
   gpGlobals->wPartyDirection = kDirNorth;
   gpGlobals->viewport        = PAL_XY(1056, 256);
   gpGlobals->partyoffset     = PAL_XY(160, 112);

   {
      INT iLeaderX = PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset);
      INT iLeaderY = PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset);
      for (i = 0; i < MAX_PLAYABLE_PLAYER_ROLES; i++)
      {
         gpGlobals->rgTrail[i].x = (WORD)(iLeaderX + i * 16);
         gpGlobals->rgTrail[i].y = (WORD)(iLeaderY + i * 8);
         gpGlobals->rgTrail[i].wDirection = gpGlobals->wPartyDirection;
      }
      // Initial non-overlapping 4-hero formation trailing cleanly SE along the open road
      gpGlobals->rgParty[0].x = 160; gpGlobals->rgParty[0].y = 112;
      gpGlobals->rgParty[1].x = 176; gpGlobals->rgParty[1].y = 120;
      gpGlobals->rgParty[2].x = 192; gpGlobals->rgParty[2].y = 128;
      gpGlobals->rgParty[3].x = 208; gpGlobals->rgParty[3].y = 136;
   }

   // Pre-apply the 5-pair honor guard layout into the saved scene event objects
   if (p->fIsWin95)
   {
      STORY_SetupPal98TrialValleyHonorGuard(gpGlobals->wNumScene);
   }

   PAL_UpdateEquipments();
   PAL_SaveGame(3, 1);

   gConfig.fEnableStoryRedesign = fPrevStory;
   gConfig.fEnableSkillRedesign = fPrevSkill;

   if (pwOutScene) *pwOutScene = gpGlobals->wNumScene;
   if (piOutTileX) *piOutTileX = 38;
   if (piOutTileY) *piOutTileY = 23;
   return TRUE;
}

INT
PAL_StoryLoadCustomFace(
   WORD            wFaceID,
   LPBYTE          lpOutBuf,
   INT             iOutBufSize
)
{
   LPCSTR szPng = NULL;
   WORD   wFallback = 0;
   INT    nBytes = 0;

   if (!PAL_StoryRedesignEnabled() || lpOutBuf == NULL || iOutBufSize <= 4)
   {
      return 0;
   }

   if (wFaceID == STORY_FACE_BAIZUWENG)
   {
      szPng = "baizuweng_face.png";
      wFallback = FACE_SHUZHONGXIAN;
   }
   else if (wFaceID == STORY_FACE_BILINPOPO)
   {
      szPng = "bilinpopo_face.png";
      wFallback = FACE_LIUFUREN;
   }
   else if (wFaceID == STORY_FACE_XUANZHUJING)
   {
      szPng = "xuanzhujing_face.png";
      wFallback = 0;
   }
   else if (wFaceID == FACE_DUNIANGZI && gpGlobals != NULL)
   {
      const STORYVERSIONPROFILE *p = STORY_GetProfile();
      WORD wScene = gpGlobals->wNumScene;
      if (wScene == p->wSceneSpiderForest || wScene == p->wSceneShangshuAfter ||
          (p->fIsWin95 ? (wScene >= 134 && wScene <= 141) : (wScene >= 133 && wScene <= 141)))
      {
         szPng = "xuanzhujing_face.png";
         wFallback = FACE_DUNIANGZI;
      }
      else
      {
         return 0;
      }
   }
   else
   {
      return 0;
   }

   nBytes = PAL_SkillVfxLoadStoryPngRLEBitmap(szPng, 80, 96, NULL, lpOutBuf, iOutBufSize);
   if (nBytes > 0)
   {
      return nBytes;
   }

   if (wFallback != 0 && gpGlobals != NULL && gpGlobals->f.fpRGM != NULL)
   {
      INT r = PAL_MKFReadChunk(lpOutBuf, (UINT)iOutBufSize, wFallback, gpGlobals->f.fpRGM);
      if (r > 0)
      {
         return r;
      }
   }
   return 0;
}

LPSPRITE
PAL_StoryLoadCustomOverworldSprite(
   WORD            wSpriteNum
)
{
   LPCSTR   szPng = NULL;
   WORD     wFallback = 0;
   LPSPRITE spr = NULL;

   if (!PAL_StoryRedesignEnabled())
   {
      return NULL;
   }

   if (wSpriteNum == STORY_SPR_BAIZUWENG)
   {
      szPng = "baizuweng_overworld.png";
      wFallback = SPR_WIZARD_ELDER;
   }
   else if (wSpriteNum == STORY_SPR_BILINPOPO)
   {
      szPng = "bilinpopo_overworld.png";
      wFallback = SPR_LIUFUREN;
   }
   else
   {
      return NULL;
   }

   spr = PAL_SkillVfxLoadStoryPngSprite(szPng, 44, 60, NULL);
   if (spr != NULL)
   {
      return spr;
   }

   if (wFallback != 0 && gpGlobals != NULL && gpGlobals->f.fpMGO != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(wFallback, gpGlobals->f.fpMGO);
      if (l > 0)
      {
         spr = (LPSPRITE)UTIL_malloc((size_t)l);
         if (spr != NULL && PAL_MKFDecompressChunk(spr, (UINT)l, wFallback, gpGlobals->f.fpMGO) > 0)
         {
            return spr;
         }
         free(spr);
      }
   }
   return NULL;
}

LPSPRITE
PAL_StoryLoadHallMasterBattleSprite(
   FIVEPOISONHALL  hall,
   ENEMY          *pEnemyData,
   INT            *piColorShift
)
{
   static const LPCSTR rgBaizuweng[3] = {
      "baizuweng_battle_idle.png",
      "baizuweng_battle_magic.png",
      "baizuweng_battle_attack.png"
   };
   static const LPCSTR rgBilinpopo[3] = {
      "bilinpopo_battle_idle.png",
      "bilinpopo_battle_magic.png",
      "bilinpopo_battle_attack.png"
   };
   static const LPCSTR rgDuniangzi[3] = {
      "duniangzi_battle_idle.png",
      "duniangzi_battle_magic.png",
      "duniangzi_battle_attack.png"
   };
   const LPCSTR *rgFiles = NULL;
   LPSPRITE      spr = NULL;

   if (!PAL_StoryRedesignEnabled())
   {
      return NULL;
   }

   if (hall == kHallSpider)
   {
      rgFiles = rgDuniangzi;
   }
   else if (hall == kHallCentipede)
   {
      rgFiles = rgBaizuweng;
   }
   else if (hall == kHallSnake)
   {
      rgFiles = rgBilinpopo;
   }
   else
   {
      return NULL;
   }

   spr = PAL_SkillVfxLoadStoryPngMultiFrameSprite(rgFiles, 3, 120, 120, NULL);
   if (spr != NULL)
   {
      if (pEnemyData != NULL)
      {
         pEnemyData->wIdleFrames   = 1;
         pEnemyData->wMagicFrames  = 1;
         pEnemyData->wAttackFrames = 1;
      }
      if (piColorShift != NULL)
      {
         *piColorShift = 0;
      }
   }
   return spr;
}

LPSPRITE
PAL_StoryLoadCustomBattleSprite(
   WORD            wEnemyIndex,
   ENEMY          *pEnemyData,
   INT            *piColorShift
)
{
   if (!PAL_StoryRedesignEnabled() || wEnemyIndex != 0)
   {
      return NULL;
   }

   // Capital Black Spider Forest & Test Room 玄蛛精: display the iconic six-legged boss spider
   // sprite (Obj 435 / Abc.mkf #38) instead of the black-yellow thunder spider (Abc.mkf #99),
   // while preserving Team 43's killable combat stats intact.
   if (g_StoryBattle.fCapitalSpider)
   {
      WORD  wBossEID = 38;
      FILE *fpAbc = UTIL_OpenFile("abc.mkf");
      if (gpGlobals != NULL &&
          gpGlobals->g.rgObject[STORY_ENEMY_SIX_LEG_SPIDER].enemy.wEnemyID != 0)
      {
         wBossEID = gpGlobals->g.rgObject[STORY_ENEMY_SIX_LEG_SPIDER].enemy.wEnemyID;
      }
      if (fpAbc != NULL)
      {
         INT l = PAL_MKFGetDecompressedSize(wBossEID, fpAbc);
         LPSPRITE spr = (l > 0) ? (LPSPRITE)UTIL_calloc((size_t)l, 1) : NULL;
         if (spr != NULL)
         {
            if (PAL_MKFDecompressChunk(spr, (UINT)l, wBossEID, fpAbc) > 0)
            {
               if (pEnemyData != NULL &&
                   gpGlobals != NULL &&
                   gpGlobals->g.lprgEnemy != NULL &&
                   (INT)wBossEID < gpGlobals->g.nEnemy)
               {
                  const ENEMY *pBossDef = &gpGlobals->g.lprgEnemy[wBossEID];
                  pEnemyData->wIdleFrames    = pBossDef->wIdleFrames;
                  pEnemyData->wMagicFrames   = pBossDef->wMagicFrames;
                  pEnemyData->wAttackFrames  = pBossDef->wAttackFrames;
                  pEnemyData->wIdleAnimSpeed = pBossDef->wIdleAnimSpeed;
                  pEnemyData->wActWaitFrames = pBossDef->wActWaitFrames;
                  pEnemyData->wYPosOffset    = pBossDef->wYPosOffset;
               }
               if (piColorShift != NULL)
               {
                  *piColorShift = 0;
               }
               fclose(fpAbc);
               return spr;
            }
            free(spr);
         }
         fclose(fpAbc);
      }
      return NULL;
   }

   if (g_StoryBattle.iActiveHall < 0 || g_StoryBattle.iActiveHall >= kHallCount)
   {
      return NULL;
   }

   return PAL_StoryLoadHallMasterBattleSprite(
      (FIVEPOISONHALL)g_StoryBattle.iActiveHall, pEnemyData, piColorShift);
}

BOOL
PAL_StoryIsTestRoomUnsafeScene(
   WORD            wSceneNum
)
{
   const STORYVERSIONPROFILE *p = STORY_GetProfile();
   WORD wQilinScene = p->fIsWin95 ? STORY_WIN95_SCENE_QILIN_CAVE : STORY_SCENE_QILIN_CAVE;
   WORD wPrayAltarScene = p->fIsWin95 ? STORY_WIN95_SCENE_PRAY_ALTAR_START : STORY_SCENE_PRAY_ALTAR_START;

   if (wSceneNum == 0)
   {
      return TRUE;
   }
   if (wSceneNum == p->wSceneToadCave ||
       wSceneNum == p->wSceneTrialOuterValley ||
       wSceneNum == p->wSceneTrialFrontValley ||
       PAL_StoryGetHallForScene(wSceneNum) >= 0 ||
       STORY_IsDaliChiefScene(p, wSceneNum) ||
       wSceneNum == wQilinScene ||
       wSceneNum == wPrayAltarScene ||
       wSceneNum == 287 ||
       wSceneNum == 290)
   {
      return TRUE;
   }
   return FALSE;
}

BOOL
PAL_StoryPopulateNewRoleTestRoom(
   WORD            wSceneNum,
   INT             dpx,
   INT             dpy
)
{
   static const struct {
      INT  dx;
      INT  dy;
      WORD wSpriteNum;
      WORD wSpriteFrames;
      WORD wDir;
      WORD wTriggerScript;
   } rgNpcs[7] = {
      { -96, -48, SPR_TOAD_MOTHER,     0, kDirSouth, (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallToad) },
      { -48, -48, SPR_DUNIANGZI,       0, kDirSouth, (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallSpider) },
      {   0, -48, STORY_SPR_BAIZUWENG, 0, kDirSouth, (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallCentipede) },
      {  48, -48, STORY_SPR_BILINPOPO, 0, kDirSouth, (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallSnake) },
      {  96, -48, SPR_GAILUOJIAO,      3, kDirSouth, (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallScorpion) },
      { -80,  16, SPR_BOSS_SPIDER,     0, kDirSouth, STORY_SCRIPT_TEST_XUANZHUJING },
      {  80,   0, SPR_MIAO_SOLDIER,    3, kDirSouth, STORY_SCRIPT_HONOR_GUARD }
   };
   WORD wBegin, wEnd, e;
   INT  k;

   if (gpGlobals == NULL || gpGlobals->g.lprgEventObject == NULL ||
       wSceneNum == 0 || wSceneNum > MAX_SCENES)
   {
      return FALSE;
   }

   wBegin = gpGlobals->g.rgScene[wSceneNum - 1].wEventObjectIndex;
   wEnd = (wSceneNum < MAX_SCENES)
      ? gpGlobals->g.rgScene[wSceneNum].wEventObjectIndex
      : (WORD)gpGlobals->g.nEventObject;
   if (wEnd > (WORD)gpGlobals->g.nEventObject)
   {
      wEnd = (WORD)gpGlobals->g.nEventObject;
   }
   if ((INT)wEnd - (INT)wBegin < 7)
   {
      return FALSE;
   }

   gpGlobals->g.rgScene[wSceneNum - 1].wScriptOnEnter    = 0;
   gpGlobals->g.rgScene[wSceneNum - 1].wScriptOnTeleport = 0;

   for (e = wBegin; e < wEnd; e++)
   {
      memset(&gpGlobals->g.lprgEventObject[e], 0, sizeof(EVENTOBJECT));
      gpGlobals->g.lprgEventObject[e].sState = kObjStateHidden;
   }

   for (k = 0; k < 7; k++)
   {
      STORY_ConfigureNpcEvent(
         (WORD)(wBegin + k + 1),
         (WORD)(dpx + rgNpcs[k].dx),
         (WORD)(dpy + rgNpcs[k].dy),
         rgNpcs[k].wSpriteNum,
         rgNpcs[k].wSpriteFrames,
         rgNpcs[k].wDir,
         kTriggerSearchNormal,
         rgNpcs[k].wTriggerScript);
   }

   return TRUE;
}
