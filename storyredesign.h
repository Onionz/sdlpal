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

#ifndef STORYREDESIGN_H
#define STORYREDESIGN_H

#include "common.h"
#include "global.h"

#define STORY_SIDECAR_MAGIC                 0x59545350 /* 'PSTY' */
#define STORY_SIDECAR_VERSION               1

// Key PAL-DOS object IDs verified from PAL-DOS p game data
#define STORY_ITEM_PUPPET_WORM              152   // 傀儡蟲
#define STORY_ITEM_FIVE_POISON_BEAD         262   // 五毒珠
#define STORY_ITEM_WIND_BEAD                263   // 風靈珠
#define STORY_ITEM_THUNDER_BEAD             264   // 雷靈珠
#define STORY_ITEM_WATER_BEAD               265   // 水靈珠
#define STORY_ITEM_FIRE_BEAD                266   // 火靈珠
#define STORY_ITEM_EARTH_BEAD               267   // 土靈珠
#define STORY_ITEM_PURPLE_GOURD             270   // 紫金葫蘆
#define STORY_ITEM_PHOENIX_SHELL            275   // 金鳳凰蛋殼
#define STORY_ITEM_QILIN_HORN               276   // 火眼麒麟角

// Key PAL-DOS enemy object IDs
#define STORY_ENEMY_GIANT_TOAD              465   // 金蟾 (EID 68)
#define STORY_ENEMY_SNAKE_CHARMER           471   // 玩蛇女 (EID 74, human proxy for 碧鱗婆婆)
#define STORY_ENEMY_WHIP_MIAO_GIRL          460   // 長鞭苗女 (EID 63)
#define STORY_ENEMY_FOX_SORCERESS           469   // 狐狸精 (EID 72, white-violet silk noblewoman proxy for 毒娘子人身)
#define STORY_ENEMY_BLACK_WIZARD            522   // 黑巫師 (EID 124, human proxy for 百足翁)
#define STORY_ENEMY_SCORPION_BEAST          490   // 五毒巨蠍 (EID 92)
#define STORY_ENEMY_SNAKE_BEAST             520   // 九頭毒蛇 (EID 122)
#define STORY_ENEMY_CENTIPEDE_BEAST         492   // 五毒蜈蚣 (EID 94)
#define STORY_ENEMY_SIX_LEG_SPIDER          435   // 六脚蜘蛛 (EID 38, authentic boss spider sprite)
#define STORY_ENEMY_BLACK_SPIDER            498   // 黑蜘蛛精 (EID 99 -> renamed 玄蛛精 in capital)
#define STORY_ENEMY_TOAD_MOTHER             500   // 金蟾鬼母 (EID 101)
#define STORY_ENEMY_GAI_LUOJIAO             501   // 蓋羅嬌1 (EID 102, native human sprite)
#define STORY_ENEMY_EARTH_SPIDER            536   // 土蜘蛛 (EID 138, Trial Cave giant spider)
#define STORY_ENEMY_BAIYUE                  546   // 拜月教主
#define STORY_ENEMY_WATER_BEAST_REVIVED     574   // 復活水魔獸
#define STORY_ENEMY_BAIYUE_ENRAGED          575   // 狂怒拜月
#define STORY_ENEMY_BAIYUE_MERGED           576   // 合體水魔獸

// Key PAL-DOS battle team IDs
#define STORY_TEAM_TOAD_MOTHER_AND_TOAD     36    // [500:金蟾鬼母, 465:金蟾]
#define STORY_TEAM_PURE_GIANT_TOAD          378   // [465:金蟾]
#define STORY_TEAM_CAPITAL_SPIDER           43    // [498:黑蜘蛛精]
#define STORY_TEAM_GAI_AND_SCORPION         223   // [501:蓋羅嬌1, 490:五毒巨蠍]
#define STORY_TEAM_BAIYUE_ORIG              313   // [546:拜月教主]
#define STORY_TEAM_BAIYUE_DREAM_1           388   // [575:狂怒拜月, 574:復活水魔獸]
#define STORY_TEAM_BAIYUE_DREAM_2           389   // [576:合體水魔獸]

// Key PAL-DOS scene IDs (1-based, matching gpGlobals->wNumScene)
#define STORY_SCENE_LIN_HALL                34    // 苏州林家堡大厅
#define STORY_SCENE_TOAD_FOOT               101   // 蛤蟆山山脚
#define STORY_SCENE_TOAD_PATH               102   // 蛤蟆山山道
#define STORY_SCENE_TOAD_CAVE               103   // 蛤蟆山洞
#define STORY_SCENE_WILD_INN                109   // 山间野店
#define STORY_SCENE_SPIDER_FOREST           138   // 黑蜘蛛森林
#define STORY_SCENE_SHANGSHU_AFTER          140   // 尚书府后段
#define STORY_SCENE_SHUSHAN_HALL            159   // 蜀山大厅
#define STORY_SCENE_SHENGGU_HOUSE           173   // 圣姑家
#define STORY_SCENE_SHENMULIN               185   // 神木林
#define STORY_SCENE_QILIN_CAVE              200   // 火麒麟洞
#define STORY_SCENE_DALI_CITY               202   // 大理城
#define STORY_SCENE_TRIAL_NUWA_RUINS        213   // 试炼窟最底层·女娲遗迹
#define STORY_SCENE_TRIAL_OUTER_VALLEY      214   // 试炼窟外谷入口
#define STORY_SCENE_TRIAL_FRONT_VALLEY      215   // 试炼窟前谷（原盖罗娇驻守处）
#define STORY_SCENE_TRIAL_FLOOR_1           216   // 试炼窟浅层一层（蟾蜍堂）
#define STORY_SCENE_TRIAL_FLOOR_2           217   // 试炼窟浅层二层（蜘蛛堂）
#define STORY_SCENE_TRIAL_FLOOR_3           218   // 试炼窟浅层三层（蜈蚣堂）
#define STORY_SCENE_TRIAL_FLOOR_4           219   // 试炼窟浅层四层（蛇堂）
#define STORY_SCENE_TRIAL_FLOOR_5           220   // 试炼窟浅层五层（蝎子堂·盖罗娇压轴）
#define STORY_SCENE_TRIAL_DEEP_1            222   // 试炼窟中下层迷宫起点
#define STORY_SCENE_TRIAL_DEEP_TELE_A       225   // 试炼窟深层传送迷宫 A
#define STORY_SCENE_TRIAL_DEEP_TELE_B       226   // 试炼窟深层传送迷宫 B
#define STORY_SCENE_FLASHBACK_FIRST         232   // 回魂仙梦起始场景
#define STORY_SCENE_FLASHBACK_LAST          257   // 回魂仙梦结束场景
#define STORY_SCENE_DALI_TEMPLE_PRAY        258   // 祭坛祈雨
#define STORY_SCENE_DALI_CHIEF_LATE         259   // 大理城（后期白苗族长）
#define STORY_SCENE_PRAY_ALTAR_START        264   // 女娲神殿祈雨前
#define STORY_SCENE_FINAL_BOSS_DREAM        297   // 终战（合体水魔兽）

// Key Steam PAL98 (Win95) scene IDs verified from PAL98 Sss.mkf
#define STORY_WIN95_SCENE_TOAD_FOOT         102   // 蛤蟆山山脚 (Map 98)
#define STORY_WIN95_SCENE_TOAD_PATH         103   // 蛤蟆山山道 (Map 97)
#define STORY_WIN95_SCENE_TOAD_CAVE         104   // 蛤蟆山洞 (Map 99)
#define STORY_WIN95_SCENE_SPIDER_FOREST     139   // 黑蜘蛛森林 (Map 130)
#define STORY_WIN95_SCENE_SHANGSHU_AFTER    140   // 尚书府后段 (Map 129)
#define STORY_WIN95_SCENE_SHENGGU_HOUSE     175   // 圣姑家 (Map 202)
#define STORY_WIN95_SCENE_SHENMULIN         186   // 神木林 (Map 152)
#define STORY_WIN95_SCENE_QILIN_CAVE        201   // 火麒麟洞
#define STORY_WIN95_SCENE_DALI_CITY         203   // 大理城 (Map 162)
#define STORY_WIN95_SCENE_TRIAL_NUWA_RUINS  214   // 试炼窟最底层·女娲遗迹 (Map 225)
#define STORY_WIN95_SCENE_TRIAL_OUTER_VALLEY 215  // 试炼窟外谷入口 (Map 212)
#define STORY_WIN95_SCENE_TRIAL_FRONT_VALLEY 216  // 试炼窟前谷 (Map 213)
#define STORY_WIN95_SCENE_TRIAL_FLOOR_1     217   // 试炼窟浅层一层·蟾蜍堂 (Map 214)
#define STORY_WIN95_SCENE_TRIAL_FLOOR_2     218   // 试炼窟浅层二层·蜘蛛堂 (Map 215)
#define STORY_WIN95_SCENE_TRIAL_FLOOR_3     219   // 试炼窟浅层三层·蜈蚣堂 (Map 216)
#define STORY_WIN95_SCENE_TRIAL_FLOOR_4     220   // 试炼窟浅层四层·灵蛇堂 (Map 217)
#define STORY_WIN95_SCENE_TRIAL_FLOOR_5     221   // 试炼窟浅层五层·蝎子堂 (Map 218)
#define STORY_WIN95_SCENE_TRIAL_DEEP_1      223   // 试炼窟中下层迷宫起点 (Map 220)
#define STORY_WIN95_SCENE_TRIAL_DEEP_TELE_A 226   // 试炼窟深层传送迷宫 A (Map 223)
#define STORY_WIN95_SCENE_TRIAL_DEEP_TELE_B 227   // 试炼窟深层传送迷宫 B (Map 224)
#define STORY_WIN95_SCENE_DALI_TEMPLE_PRAY  228   // 祭坛祈雨 (Map 176)
#define STORY_WIN95_SCENE_DALI_CHIEF_LATE   229   // 大理城后期 (Map 162)
#define STORY_WIN95_SCENE_PRAY_ALTAR_START  234   // 女娲神殿祈雨前 (Map 175)
#define STORY_WIN95_SCENE_FLASHBACK_FIRST   247   // 回魂仙梦起始场景
#define STORY_WIN95_SCENE_FLASHBACK_LAST    277   // 回魂仙梦结束场景

// Player role indices (matching PAL-DOS PlayerRoles, 0-based)
#define STORY_ROLE_XIAOYAO                  0     // 李逍遙 (SetParty operand 1)
#define STORY_ROLE_LINGER                   1     // 趙靈兒 (SetParty operand 2)
#define STORY_ROLE_YUERU                    2     // 林月如 (SetParty operand 3)
#define STORY_ROLE_WUHOUR                   3     // 巫后   (SetParty operand 4)
#define STORY_ROLE_ANU                      4     // 阿奴   (SetParty operand 5)

// Story progression flag bits (persisted in <slot>.sty)
typedef enum tagSTORYFLAG
{
   kStoryFlag_LinTiannanHint       = (1u << 0),  // 林天南已叮囑赴蜀山拜見劍聖
   kStoryFlag_ToadCleared          = (1u << 1),  // 蛤蟆山純大蛤蟆已擊敗（無五毒珠）
   kStoryFlag_SpiderCleared        = (1u << 2),  // 尚書府/黑蜘蛛林玄蛛精已擊敗
   kStoryFlag_ShushanUltUnlocked   = (1u << 3),  // 蜀山先禮後兵：逍遙/月如神技傳承已啟
   kStoryFlag_YueruSurvivedTower   = (1u << 4),  // 鎖妖塔倒塌林月如存活
   kStoryFlag_ShenmulinAnuMet      = (1u << 5),  // 神木林月如×阿奴初遇並入隊（三人組）
   kStoryFlag_LingerRecovered      = (1u << 6),  // 靈兒康復/誕憶如歸隊（四人齊聚）
   kStoryFlag_DaliChiefVisited     = (1u << 7),  // 四人已拜見大理白苗族長（開放試煉窟）
   kStoryFlag_TrialCaveIntroDone   = (1u << 8),  // 試煉窟前谷找蓋羅嬌被攔，已知需闖五堂
   kStoryFlag_HallToadDone         = (1u << 9),  // 淺層一層·蟾蜍堂通關
   kStoryFlag_HallSpiderDone       = (1u << 10), // 淺層二層·蜘蛛堂通關
   kStoryFlag_HallCentipedeDone    = (1u << 11), // 淺層三層·蜈蚣堂通關
   kStoryFlag_HallSnakeDone        = (1u << 12), // 淺層四層·蛇堂通關
   kStoryFlag_HallScorpionDone     = (1u << 13), // 淺層五層·蠍子堂（蓋羅嬌）通關→得五毒珠、解鎖求雨
   kStoryFlag_TrialCaveUltUnlocked = (1u << 14), // 最底層女媧遺跡：靈兒/阿奴神技傳承已啟
   kStoryFlag_PrayRainStarted      = (1u << 15), // 大理祈雨已開啟
   kStoryFlag_HappyEndingDone      = (1u << 16), // 終戰四人不死大團圓 HE 完成
   kStoryFlag_LingerSnakeAwakened  = (1u << 17), // 鎖妖塔底趙靈兒女媧覺醒（解鎖靈蛇系技能）
   kStoryFlag_QilinBanterDone      = (1u << 18), // 火麒麟洞月如三人同行互動已完成
   kStoryFlag_PrayAltarBanterDone  = (1u << 19), // 女媧神殿/祈雨壇月如四人同行互動已完成
   kStoryFlag_PalaceBanterDone     = (1u << 20), // 南詔皇宮/無底深淵月如終戰前互動已完成
} STORYFLAG;

// Five Poison Sect halls in Trial Cave shallow floors
typedef enum tagFIVEPOISONHALL
{
   kHallToad      = 0,  // 蟾蜍堂：金蟾鬼母 + 巨型金蟾 (Scene 216)
   kHallSpider    = 1,  // 蜘蛛堂：毒娘子（純人身）+ 巨型毒蛛 (Scene 217)
   kHallCentipede = 2,  // 蜈蚣堂：百足翁·墨千足 + 巨型毒蜈蚣 (Scene 218)
   kHallSnake     = 3,  // 蛇　堂：碧鱗婆婆 + 巨型毒蛇 (Scene 219)
   kHallScorpion  = 4,  // 蠍子堂：蓋羅嬌（五堂首座壓軸）+ 巨型毒蠍 (Scene 220)
   kHallCount     = 5
} FIVEPOISONHALL;

// Sentinel trigger script IDs for Story Redesign dynamic NPCs (safely above max script index)
#define STORY_SCRIPT_TEST_HALL_BASE         0xFFE0 // 0xFFE0..0xFFE4 = Repeatable Test Room Hall duels 0..4
#define STORY_SCRIPT_TEST_XUANZHUJING       0xFFE5 // Repeatable Test Room 玄蛛精 duel
#define STORY_SCRIPT_HALL_BASE              0xFFF0 // 0xFFF0..0xFFF4 = Five Poison Hall Masters 0..4
#define STORY_SCRIPT_HONOR_GUARD            0xFFF5 // Entrance White Miao 5-Poison Honor Guard NPC

typedef struct tagFIVEPOISONHALLDEF
{
   FIVEPOISONHALL  hall;
   WORD            wSceneNum;
   DWORD           dwDoneFlag;
   LPCWSTR         szHallName;
   LPCWSTR         szMasterName;
   LPCWSTR         szBeastName;
   WORD            wMasterObjectID;   // Enemy object ID (human sprite!)
   WORD            wBeastObjectID;    // Enemy object ID (Trial Cave giant poison beast)
   INT             iMasterColorShift; // Distinct palette tint for proxy human sprites
   INT             iBeastColorShift;
   WORD            wMasterLevel;
   WORD            wMasterHP;
   SHORT           sMasterAtkOff;     // Signed PAL1 ENEMY offset added to (Lv+6)*6
   SHORT           sMasterMagOff;     // Signed PAL1 ENEMY offset added to (Lv+6)*6
   SHORT           sMasterDefOff;     // Signed PAL1 ENEMY offset added to (Lv+6)*4
   SHORT           sMasterDexOff;     // Signed PAL1 ENEMY offset added to (Lv+6)*3
   WORD            wMasterMagic1;
   WORD            wMasterMagic2;
   WORD            wMasterMagic3;     // Optional 3rd skill (0 if unused)
   WORD            wMasterMagicRate;
   WORD            wMasterEqItem;
   WORD            wMasterEqItemRate;
   WORD            wMasterDualMove;
   WORD            wMasterPhyRes;
   WORD            wMasterPoiRes;
   WORD            rgwMasterElemRes[5];
   WORD            wBeastHP;
   SHORT           sBeastAtkOff;
   SHORT           sBeastMagOff;
   SHORT           sBeastDefOff;
   SHORT           sBeastDexOff;
   WORD            wBeastMagic1;
   WORD            wBeastMagic2;
   WORD            wBeastMagicRate;
   WORD            wBeastEqItem;
   WORD            wBeastEqItemRate;
   WORD            wBeastPhyRes;
   WORD            wBeastPoiRes;
   WORD            rgwBeastElemRes[5];
   WORD            wRewardExp;
   WORD            wRewardCash;
} FIVEPOISONHALLDEF;

typedef struct tagSTORYREDESIGNSAVE
{
   DWORD           dwMagic;
   WORD            wVersion;
   WORD            wReserved;
   DWORD           dwFlags;
   DWORD           dwReserved[4];
} STORYREDESIGNSAVE;

typedef struct tagSTORYBATTLESTATE
{
   INT             iActiveHall;       // -1 = normal battle, 0..4 = Five Poison Hall dual boss battle
   BOOL            fToadMountainPure; // TRUE during Toad Mountain pure Giant Toad battle
   BOOL            fCapitalSpider;    // TRUE during Capital Black Spider Forest battle
   BOOL            fFinalBossScaled;  // TRUE when final boss stats were scaled for 4-hero party
   BOOL            fForceCapitalSpider; // TRUE during repeatable Test Room 玄蛛精 duel
} STORYBATTLESTATE;

PAL_C_LINKAGE_BEGIN

extern STORYREDESIGNSAVE g_StorySave;
extern STORYBATTLESTATE  g_StoryBattle;

// Feature & flag queries
BOOL
PAL_StoryRedesignEnabled(
   VOID
);

BOOL
PAL_StoryShouldUseHappyEnding(
   VOID
);

VOID
PAL_StoryRedesignReset(
   VOID
);

BOOL
PAL_StoryHasFlag(
   DWORD           dwFlag
);

VOID
PAL_StorySetFlag(
   DWORD           dwFlag
);

BOOL
PAL_StoryIsTrialCaveUnlocked(
   VOID
);

BOOL
PAL_StoryIsFivePoisonTrialComplete(
   VOID
);

BOOL
PAL_StoryIsPrayRainUnlocked(
   VOID
);

// Sidecar persistence (<slot>.sty)
BOOL
PAL_StoryRedesignLoadSidecar(
   INT             iSaveSlot
);

BOOL
PAL_StoryRedesignSaveSidecar(
   INT             iSaveSlot
);

BOOL
PAL_StoryRedesignLoadSidecarFile(
   LPCSTR          szFilePath
);

BOOL
PAL_StoryRedesignSaveSidecarFile(
   LPCSTR          szFilePath
);

VOID
PAL_StoryRedesignDeleteSidecar(
   INT             iSaveSlot
);

// Hall metadata
const FIVEPOISONHALLDEF *
PAL_StoryGetHallDef(
   FIVEPOISONHALL  hall
);

INT
PAL_StoryGetHallForScene(
   WORD            wSceneNum
);

// Pure 4-party SetParty filter (called from script.c 0x0075 & unit-testable)
// Input/output operands use PAL script 1-based role numbers (1=逍遙, 2=靈兒, 3=月如, 4=巫后, 5=阿奴; 0=empty).
VOID
PAL_StoryFilterSetPartyOperands(
   WORD            wSceneNum,
   WORD           *pwOp0,
   WORD           *pwOp1,
   WORD           *pwOp2,
   WORD           *pwOp3,
   INT            *piOutCount
);

// Message & word rewrites (called from text.c)
LPCWSTR
PAL_StoryRewriteMsg(
   INT             iNumMsg,
   LPCWSTR         szOriginal
);

LPCWSTR
PAL_StoryRewriteWord(
   INT             iNumWord,
   LPCWSTR         szOriginal
);

// Battle setup & display hooks (called from battle.c / uibattle.c)
VOID
PAL_StoryOnBattleSetup(
   WORD            wEnemyTeam,
   BOOL            fIsBoss
);

VOID
PAL_StoryOnBattleEnd(
   INT             iBattleResult
);

LPCWSTR
PAL_StoryGetBattleEnemyDisplayName(
   WORD            wEnemyIndex,
   WORD            wObjectID,
   LPCWSTR         szDefaultName
);

WORD
PAL_StorySelectHallEnemyMagic(
   WORD            wEnemyIndex,
   WORD            wDefaultMagic
);

// Scene & script interception hooks (called from scene.c / play.c / script.c)
VOID
PAL_StoryOnEnterScene(
   WORD            wSceneNum
);

VOID
PAL_StoryOnSceneReady(
   WORD            wSceneNum
);

// Returns TRUE if the story hook handled/consumed the script entry and updated *pwScriptEntry.
BOOL
PAL_StoryOnScriptInstruction(
   WORD           *pwScriptEntry,
   WORD            wEventObjectID
);

// Generate Lv36 4-hero playtest save at Trial Cave entrance (Slot 3)
BOOL
PAL_StoryRedesignGenerateTestSaves(
   WORD           *pwOutScene,
   INT            *piOutTileX,
   INT            *piOutTileY
);

#define STORY_FACE_BAIZUWENG                201
#define STORY_FACE_BILINPOPO                202
#define STORY_FACE_XUANZHUJING              203
#define STORY_SPR_BAIZUWENG                 901
#define STORY_SPR_BILINPOPO                 902

INT
PAL_StoryLoadCustomFace(
   WORD            wFaceID,
   LPBYTE          lpOutBuf,
   INT             iOutBufSize
);

LPSPRITE
PAL_StoryLoadCustomOverworldSprite(
   WORD            wSpriteNum
);

LPSPRITE
PAL_StoryLoadHallMasterBattleSprite(
   FIVEPOISONHALL  hall,
   ENEMY          *pEnemyData,
   INT            *piColorShift
);

LPSPRITE
PAL_StoryLoadCustomBattleSprite(
   WORD            wEnemyIndex,
   ENEMY          *pEnemyData,
   INT            *piColorShift
);

BOOL
PAL_StoryIsTestRoomUnsafeScene(
   WORD            wSceneNum
);

BOOL
PAL_StoryPopulateNewRoleTestRoom(
   WORD            wSceneNum,
   INT             dpx,
   INT             dpy
);

PAL_C_LINKAGE_END

#endif
