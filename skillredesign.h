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

#ifndef SKILLREDESIGN_H
#define SKILLREDESIGN_H

#include "common.h"
#include "global.h"

// Virtual object ID range for redesigned skills (well above MAX_OBJECTS = 600, != 0xFFFF).
#define SKILL_EXT_ID_BASE               0x8000
#define SKILL_EXT_ID_MASK               0x00FF
#define SKILL_MAX_SLOTS_PER_ROLE        24
#define SKILL_SCHOOLS_PER_ROLE          3
#define SKILL_SCHOOL_SLOT_SUPPORT       3
#define SKILL_ULTIMATE_UNLOCK_LEVEL     36
#define SKILL_ULTIMATE_EQUIP_LEVEL      36
#define SKILL_FIVE_POISON_BEAD_RES      50
#define SKILL_FIVE_POISON_BEAD_DMG_PCT  20
#define SKILL_MAX_SP                    100
#define SKILL_PROF_REQ_ADV              1000
#define SKILL_PROF_REQ_ULT              1500
#define SKILL_TEST_MAX_PROF             2000

#define SKILL_ROLE_XIAOYAO              0
#define SKILL_ROLE_LINGER               1
#define SKILL_ROLE_YUERU                2
#define SKILL_ROLE_ANU                  4

typedef enum tagSKILLSCHOOL
{
   kSchoolNone = 0,
   // Li Xiaoyao (偏肉战士)
   kSchoolSword,         // 剑术: 伤=武术, 效=灵力破防 (需剑)
   kSchoolTalisman,      // 符法: 伤=灵力(圣), 效=吉运咒封
   kSchoolQigong,        // 气功: 伤=防御, 效=武术降身法
   // Lin Yueru (偏高速输出)
   kSchoolLinMartial,    // 林家武学: 伤=灵力, 效=身法斩杀(对Boss无效) (需剑)
   kSchoolWhip,          // 鞭法: 伤=武术, 效=身法二连击 (需鞭)
   kSchoolThrow,         // 投掷: 伤=身法, 效=吉运暴击 (不耗钱)
   // Zhao Ling'er (偏倒霉向法师)
   kSchoolFiveElem,      // 五行法术: 伤=灵力, 效=灵力放大克制
   kSchoolSnakePhys,     // 女娲物理/梦蛇: 伤=武术, 效=身法受击反击
   kSchoolHolyBless,     // 圣灵祝祷: 伤=灵力(圣), 效=防御团队护盾 (需杖)
   // A'nu (幸运骚扰型辅助)
   kSchoolPoison,        // 毒术: 纯灵力, 现有HP%伤害(对Boss效果低)
   kSchoolGu,            // 蛊术: 伤=灵力(无属性), 效=吉运疯魔混乱
   kSchoolMiaoBlade,     // 苗刀: 伤=武术, 效=身法撕裂流血最大HP%(对Boss效果低) (需刀)
   // Support / Healing
   kSchoolSupport,
   kSchoolCount
} SKILLSCHOOL;

typedef enum tagSKILLWEAPONREQ
{
   kWeaponReqNone      = 0,
   kWeaponReqSword     = 1,  // 单剑 (仅李逍遥、林月如)
   kWeaponReqWhip      = 2,
   kWeaponReqStaff     = 3,
   kWeaponReqBlade     = 4,
   kWeaponReqBareHand  = 5,
   kWeaponReqDualSword = 6,  // 双剑 (赵灵儿专属)
   kWeaponReqCount
} SKILLWEAPONREQ;

typedef enum tagSKILLCOSTTYPE
{
   kSkillCostMP       = 0,  // 真气 (蓝): 灵力/吉运法术与辅助
   kSkillCostSP       = 1,  // 气力 (橙): 武术/身法物理流派 (上限100, 自动回复)
   kSkillCostShieldHP = 2   // 护盾优先->不足扣血 (金/红): 防御流派(气功)
} SKILLCOSTTYPE;

typedef enum tagSKILLDAMAGEATTR
{
   kDmgAttrPhysical = 0,
   kDmgAttrWind     = 1,
   kDmgAttrThunder  = 2,
   kDmgAttrWater    = 3,
   kDmgAttrFire     = 4,
   kDmgAttrEarth    = 5,
   kDmgAttrPoison   = 6,
   kDmgAttrHoly     = 7,
   kDmgAttrNone     = 8
} SKILLDAMAGEATTR;

typedef enum tagSKILLTIER
{
   kSkillTierSingle    = 0,  // 初级单体
   kSkillTierAdvSingle = 1,  // 高级单体 (需初级单体熟练度满)
   kSkillTierAll       = 2,  // 初级全体
   kSkillTierAdvAll    = 3,  // 高级全体 (需初级全体熟练度满)
   kSkillTierUltimate  = 4,  // 神技 (Lv36 + 需本系高级单/全熟练度满)
   kSkillTierSpecial   = 5,  // 特殊传承 (酒神等)
   kSkillTierHeal      = 6,  // 治疗/复活
   kSkillTierBuff      = 7   // 辅助/Buff/探云手
} SKILLTIER;

typedef enum tagHOLYRESISTTAG
{
   kHolyNormal = 0,   // 1.0x
   kHolyWeak   = 1,   // 1.4x
   kHolyResist = 2    // 0.6x
} HOLYRESISTTAG;

typedef enum tagSKILLID
{
   // --- Li Xiaoyao (0) ---
   kSkillXY_SwordSingle = 0,     // 御剑术 (初单)
   kSkillXY_SwordSingleAdv,      // 斩妖剑 (高单)
   kSkillXY_SwordAll,            // 万剑诀 (初全)
   kSkillXY_SwordAllAdv,         // 天剑 (高全)
   kSkillXY_SwordUlt,            // 剑神 (神技)
   kSkillXY_JiuShen,             // 酒神 (蜀山特殊传承)

   kSkillXY_TalismanSingle,      // 天师符法 (初单)
   kSkillXY_TalismanSingleAdv,   // 五雷天师符 (高单)
   kSkillXY_TalismanAll,         // 封魔符 (初全)
   kSkillXY_TalismanAllAdv,      // 八卦伏魔阵 (高全)
   kSkillXY_TalismanUlt,         // 道尊 (神技)

   kSkillXY_QigongSingle,        // 气功波 (初单)
   kSkillXY_QigongSingleAdv,     // 混元掌 (高单)
   kSkillXY_QigongAll,           // 罡气震 (初全)
   kSkillXY_QigongAllAdv,        // 气吞山河 (高全)
   kSkillXY_QigongUlt,           // 斗尊 (神技)

   kSkillXY_HealQi,              // 气疗术
   kSkillXY_HealIceHeart,        // 冰心诀
   kSkillXY_Steal,               // 飞龙探云手
   kSkillXY_BuffHaste,           // 仙风云体术
   kSkillXY_BuffProtect,         // 真元护体
   kSkillXY_BuffBravery,         // 天罡战气
   kSkillXY_BuffDual,            // 醉仙望月步

   // --- Lin Yueru (2) ---
   kSkillYR_LinSingle,           // 气剑指 (初单)
   kSkillYR_LinSingleAdv,        // 一阳指 (高单)
   kSkillYR_LinAll,              // 七诀剑气 (初全)
   kSkillYR_LinAllAdv,           // 斩龙诀 (高全)
   kSkillYR_LinUlt,              // 武神 (神技)

   kSkillYR_WhipSingle,          // 灵蛇鞭 (初单)
   kSkillYR_WhipSingleAdv,       // 金蛇缠丝 (高单)
   kSkillYR_WhipAll,             // 旋风鞭 (初全)
   kSkillYR_WhipAllAdv,          // 乱红鞭影 (高全)
   kSkillYR_WhipUlt,             // 玄女 (神技)

   kSkillYR_ThrowSingle,         // 铜钱镖 (初单)
   kSkillYR_ThrowSingleAdv,      // 穿心金镖 (高单)
   kSkillYR_ThrowAll,            // 天女散花 (初全)
   kSkillYR_ThrowAllAdv,         // 乾坤一掷 (高全)
   kSkillYR_ThrowUlt,            // 财神 (神技)

   kSkillYR_HealEmergency,       // 凝神归元

   // --- Zhao Ling'er (1) ---
   kSkillLE_WindSingle,          // 旋风咒 (初单)
   kSkillLE_WindSingleAdv,       // 狂风术 (高单)
   kSkillLE_WindAll,             // 风卷残云 (初全)
   kSkillLE_WindAllAdv,          // 龙卷风 (高全)
   kSkillLE_WindUlt,             // 风神 (神技)

   kSkillLE_ThunderSingle,       // 雷咒 (初单)
   kSkillLE_ThunderSingleAdv,    // 天雷破 (高单)
   kSkillLE_ThunderAll,          // 狂雷 (初全)
   kSkillLE_ThunderAllAdv,       // 雷动九天 (高全)
   kSkillLE_ThunderUlt,          // 雷神 (神技)

   kSkillLE_IceSingle,           // 冰咒 (初单)
   kSkillLE_IceSingleAdv,        // 玄冰咒 (高单)
   kSkillLE_IceAll,              // 冰雹 (初全)
   kSkillLE_IceAllAdv,           // 风雪冰天 (高全)
   kSkillLE_IceUlt,              // 雪妖 (神技)

   kSkillLE_FireSingle,          // 炎咒 (初单)
   kSkillLE_FireSingleAdv,       // 炎杀咒 (高单)
   kSkillLE_FireAll,             // 三昧真火 (初全)
   kSkillLE_FireAllAdv,          // 炼狱真火 (高全)
   kSkillLE_FireUlt,             // 火神 (神技)

   kSkillLE_EarthSingle,         // 土咒 (初单)
   kSkillLE_EarthSingleAdv,      // 飞岩术 (高单)
   kSkillLE_EarthAll,            // 地裂 (初全)
   kSkillLE_EarthAllAdv,         // 泰山压顶 (高全)
   kSkillLE_EarthUlt,            // 山神 (神技)

   kSkillLE_SnakeSingle,         // 灵蛇摆尾 (初单)
   kSkillLE_SnakeSingleAdv,      // 蛇尾重抽 (高单)
   kSkillLE_SnakeAll,            // 蛇尾横扫 (初全)
   kSkillLE_SnakeAllAdv,         // 腾蛇翻浪 (高全)
   kSkillLE_SnakeUlt,            // 女娲 (神技)
   kSkillLE_BuffMengShe,         // 梦蛇 (隐藏代理ID，自动触发)

   kSkillLE_HolySingle,          // 圣灵咒 (初单)
   kSkillLE_HolySingleAdv,       // 圣灵镇压 (高单)
   kSkillLE_HolyAll,             // 灵光普照 (初全)
   kSkillLE_HolyAllAdv,          // 净世莲华 (高全)
   kSkillLE_HolyUlt,             // 圣灵 (神技)

   kSkillLE_HealGuanyin,         // 观音咒
   kSkillLE_HealYuanling,        // 元灵归心术
   kSkillLE_HealWuqi,            // 五气朝元
   kSkillLE_Revive,              // 还魂咒
   kSkillLE_BuffKingkong,        // 金刚咒

   // --- A'nu (4) ---
   kSkillAN_PoisonSingle,        // 万蚁蚀象 (初单)
   kSkillAN_PoisonSingleAdv,     // 三尸毒 (高单)
   kSkillAN_PoisonAll,           // 御蜂术 (初全)
   kSkillAN_PoisonAllAdv,        // 万毒蚀天 (高全)
   kSkillAN_PoisonUlt,           // 毒神 (神技)

   kSkillAN_GuSingle,            // 迷魂蛊 (初单)
   kSkillAN_GuSingleAdv,         // 断肠蛊 (高单)
   kSkillAN_GuAll,               // 百蛊噬心 (初全)
   kSkillAN_GuAllAdv,            // 万蛊乱心 (高全)
   kSkillAN_GuUlt,               // 蛊神 (神技)

   kSkillAN_HealYuanling,        // 元灵归心术 (阿奴吉运版)
   kSkillAN_HealLingxue,         // 灵血咒 (群体持续回春)
   kSkillAN_Revive,              // 赎魂 (阿奴吉运复活)

   kSkillAN_BladeSingle,         // 鬼影斩 (初单)
   kSkillAN_BladeSingleAdv,      // 裂魂斩 (高单)
   kSkillAN_BladeAll,            // 落英刀舞 (初全)
   kSkillAN_BladeAllAdv,         // 鬼影乱舞 (高全)
   kSkillAN_BladeUlt,            // 苗祖 (神技)

   kSkillCount
} SKILLID;

typedef struct tagSKILLDEF
{
   SKILLID         id;
   WORD            wRole;              // 0=逍遥, 1=灵儿, 2=月如, 4=阿奴
   BYTE            bSchoolSlot;        // 0=上, 1=左, 2=右, 3=辅助
   SKILLSCHOOL     school;
   SKILLTIER       tier;
   SKILLWEAPONREQ  weaponReq;
   SKILLDAMAGEATTR dmgAttr;
   BOOL            fToEnemy;
   BOOL            fApplyToAll;
   BOOL            fUsableOutside;

   LPCWSTR         szName;
   LPCWSTR         szDesc;

   WORD            wUnlockLevel;       // Level at which skill appears/unlocks
   SHORT           sPrereqSkill1;      // Required prerequisite skill 1 (-1 = none)
   SHORT           sPrereqSkill2;      // Required prerequisite skill 2 (-1 = none, used by Ultimates)
   WORD            wPrereqProf;        // Required proficiency on each prereq skill to cast
   WORD            wMasterProf;        // Proficiency target for THIS skill (displayed on basic/adv skills)

   WORD            wCostMP;
   WORD            wBaseDmg;
   FLOAT           flScale;            // Attribute growth coeff k

   // Runtime proxy animation lookup names (Simplified & Traditional Chinese)
   LPCWSTR         szProxyCHS;
   LPCWSTR         szProxyCHT;
} SKILLDEF, *LPSKILLDEF;

typedef struct tagSKILLDAMAGERESULT
{
   INT             iDamage;
   BOOL            fCritical;
   FLOAT           flCritMult;
   INT             iExtraPercentDamage; // Poison current HP% damage
   INT             iShieldGranted;      // Holy Bless shield value
   BOOL            fInflictSilence;
   INT             iSilenceTurns;
   BOOL            fInflictSlow;
   INT             iSlowPct;
   INT             iSlowTurns;
   BOOL            fInflictConfuse;
   INT             iConfuseTurns;
   BOOL            fInflictBleed;
   INT             iBleedDmgPerTurn;
   INT             iBleedTurns;
   BOOL            fGrantCounterStance;
   INT             iCounterTurns;
   INT             iDualHitCount;       // 1 normal, 2 for Whip dual strike
} SKILLDAMAGERESULT;

typedef struct tagSKILLHEALRESULT
{
   INT             iHealAmount;
   INT             iShieldAmount;       // Overflow shield (Zhao Ling'er)
   BOOL            fCritical;
   BOOL            fRevive;
   BOOL            fCleanse;
   BOOL            fGrantRandomBuff;    // A'nu lucky Yuanling crit bonus
   BOOL            fGrantReviveProtect; // A'nu lucky Shuhun bonus
   INT             iRegenPerTurn;       // A'nu Lingxue HoT
   INT             iRegenTurns;
} SKILLHEALRESULT;

typedef struct tagENEMYGOURDVALUES
{
   BYTE            bYao;
   BYTE            bDu;
   BYTE            bGu;
} ENEMYGOURDVALUES;

typedef struct tagSKILLBATTLESTATE
{
   WORD            wPlayerSP[MAX_PLAYER_ROLES];
   WORD            wPlayerShield[MAX_PLAYER_ROLES];
   WORD            wPlayerShieldTurns[MAX_PLAYER_ROLES];
   WORD            wPlayerCounterTurns[MAX_PLAYER_ROLES];
   WORD            wPlayerRegenAmount[MAX_PLAYER_ROLES];
   WORD            wPlayerRegenTurns[MAX_PLAYER_ROLES];
   WORD            wPlayerRegenCasterLuck[MAX_PLAYER_ROLES];
   WORD            wPlayerWineBuffTurns[MAX_PLAYER_ROLES];
   BOOL            fJiuShenUsedInBattle;
   BOOL            fLingerSnakeForm;
   BOOL            fDummyBattle;

   WORD            wEnemyMaxHP[MAX_ENEMIES_IN_TEAM];
   WORD            wEnemySlowPct[MAX_ENEMIES_IN_TEAM];
   WORD            wEnemySlowTurns[MAX_ENEMIES_IN_TEAM];
   WORD            wEnemyBleedDmg[MAX_ENEMIES_IN_TEAM];
   WORD            wEnemyBleedTurns[MAX_ENEMIES_IN_TEAM];
   BYTE            bEnemyFlags[MAX_ENEMIES_IN_TEAM];
} SKILLBATTLESTATE;

#define SKILL_SIDECAR_MAGIC             0x4C4B5350 /* 'PSKL' */
#define SKILL_SIDECAR_VERSION           3

#define SKILL_FLAG_ULT_SHUSHAN          0x0001     // bit 0: Shushan Sword Sect ultimate inheritance
#define SKILL_FLAG_ULT_TRIAL_CAVE       0x0002     // bit 1: Trial Cave Nuwa Ruins ultimate inheritance
#define SKILL_FLAG_LINGER_SNAKE_UNLOCK  0x0004     // bit 2: Lock Demon Tower bottom Nuwa snake awakening
#define SKILL_FLAG_XY_SHUSHAN_BASICS    0x0008     // bit 3: Xiaoyao learned Sword & Talisman from Jiu Jianxian at Broken Temple

#define SKILL_TEST_SCRIPT_DUMMY_1       0xFFFE
#define SKILL_TEST_SCRIPT_DUMMY_3       0xFFFD
#define SKILL_TEST_SCRIPT_TOGGLE_PROF   0xFFFC

typedef struct tagSKILLREDESIGNSAVE
{
   DWORD           dwMagic;
   WORD            wVersion;
   WORD            wUltimateFlags;      // bit 0: Shushan, bit 1: Trial Cave, bit 2: Ling'er Tower Snake unlock
   WORD            wProficiency[kSkillCount];
   DWORD           dwGourdYao;
   DWORD           dwGourdDu;
   DWORD           dwGourdGu;
   WORD            wOffhandWeapon[MAX_PLAYER_ROLES]; // v2: Diablo2-style off-hand weapon slot (0 = barehand; Xiaoyao single-weapon stowed slot)
} SKILLREDESIGNSAVE;

PAL_C_LINKAGE_BEGIN

extern SKILLBATTLESTATE   g_SkillBattle;
extern SKILLREDESIGNSAVE  g_SkillSave;

// Feature query
BOOL
PAL_SkillRedesignEnabled(
   VOID
);

BOOL
PAL_SkillIsRedesignedRole(
   WORD            wPlayerRole
);

BOOL
PAL_SkillIsExtObjectID(
   WORD            wObjectID
);

SKILLID
PAL_SkillIDFromObjectID(
   WORD            wObjectID
);

WORD
PAL_SkillObjectIDFromID(
   SKILLID         id
);

const SKILLDEF *
PAL_SkillGetDef(
   SKILLID         id
);

// Lifecycle & sidecar persistence
VOID
PAL_SkillRedesignReset(
   VOID
);

VOID
PAL_SkillRedesignResolveProxies(
   VOID
);

BOOL
PAL_SkillRedesignLoadSidecar(
   INT             iSaveSlot
);

BOOL
PAL_SkillRedesignSaveSidecar(
   INT             iSaveSlot
);

VOID
PAL_SkillRedesignDeleteSidecar(
   INT             iSaveSlot
);

BOOL
PAL_SkillRedesignLoadSidecarFile(
   LPCSTR          szFilePath
);

BOOL
PAL_SkillRedesignSaveSidecarFile(
   LPCSTR          szFilePath
);

VOID
PAL_SkillRedesignBattleStart(
   VOID
);

BOOL
PAL_BattleEnemyIsBoss(
   INT             iEnemySlot
);

// School metadata & weapon restrictions
LPCWSTR
PAL_SkillGetSchoolShortName(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
);

SKILLWEAPONREQ
PAL_SkillGetSchoolWeaponReq(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
);

SKILLWEAPONREQ
PAL_SkillDetectWeaponTypeByName(
   LPCWSTR         szWeaponName
);

BOOL
PAL_SkillCheckWeaponReqForRole(
   WORD            wPlayerRole,
   SKILLWEAPONREQ  req
);

BOOL
PAL_SkillIsSchoolEnabledForRole(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
);

WORD
PAL_SkillGetItemRequiredLevelByName(
   LPCWSTR         szItemName
);

// Custom redesigned equipment icon lookup & loading (48x47 PAL98 RLE)
LPCBITMAPRLE
PAL_SkillGetCustomItemBitmapByName(
   LPCWSTR         szItemName,
   INT            *piOutSize
);

INT
PAL_SkillLoadItemBitmap(
   WORD            wObjectID,
   LPBYTE          lpBuffer,
   INT             iBufferSize
);

BOOL
PAL_SkillIsItemFivePoisonBeadByName(
   LPCWSTR         szItemName
);

WORD
PAL_SkillGetRolePoisonDamageBonusPct(
   WORD            wPlayerRole
);

INT
PAL_SkillApplyPoisonGearBonus(
   INT             iDamage,
   WORD            wBonusPct
);

VOID
PAL_SkillPostUpdateEquipments(
   VOID
);

BOOL
PAL_SkillCanRoleEquipWeaponByName(
   LPCWSTR         szWeaponName,
   WORD            wPlayerRole,
   BOOL            fVanillaAllowed
);

BOOL
PAL_SkillCanRoleEquipFootwearByName(
   LPCWSTR         szItemName,
   WORD            wPlayerRole,
   BOOL            fVanillaAllowed
);

BOOL
PAL_SkillCanRoleEquipItem(
   WORD            wItem,
   WORD            wPlayerRole
);

BOOL
PAL_SkillIsItemWeaponForRole(
   WORD            wItem,
   WORD            wPlayerRole
);

// Dual-weapon swap (Diablo 2 style) & auto-select best weapon
BOOL
PAL_SkillRoleHasDualWeaponSlot(
   WORD            wPlayerRole
);

WORD
PAL_SkillGetOffhandWeapon(
   WORD            wPlayerRole
);

VOID
PAL_SkillSetOffhandWeapon(
   WORD            wPlayerRole,
   WORD            wItem
);

VOID
PAL_SkillClearXiaoyaoStowedWeapon(
   VOID
);

BOOL
PAL_SkillEquipOffhandWeaponForRole(
   WORD            wPlayerRole,
   WORD            wItem,
   WORD           *pwOutPrevOffhand
);

// Smart slot selector for equipping a weapon:
// returns 0 = Main hand, 1 = Off-hand (replaces same weapon type without disturbing the other type,
// or adds into empty slot when that weapon type is not yet equipped).
INT
PAL_SkillChooseWeaponEquipSlot(
   WORD            wPlayerRole,
   WORD            wNewWeapon
);

VOID
PAL_SkillGetItemStatBonuses(
   WORD            wItem,
   SHORT          *psAtk,
   SHORT          *psMag,
   SHORT          *psDef,
   SHORT          *psDex,
   SHORT          *psLuck
);

INT
PAL_SkillGetItemBodyPart(
   WORD            wItem
);

VOID
PAL_SkillGetRoleStatsWithWeapon(
   WORD            wPlayerRole,
   WORD            wWeaponObj,
   WORD           *pwAtk,
   WORD           *pwMag,
   WORD           *pwDef,
   WORD           *pwDex,
   WORD           *pwLuck
);

BOOL
PAL_SkillSwapWeaponsForRole(
   WORD            wPlayerRole
);

BOOL
PAL_SkillAutoActivateWeaponForSkill(
   WORD            wPlayerRole,
   SKILLID         id
);

// Zhao Ling'er Lock Demon Tower bottom Snake-school awakening
BOOL
PAL_SkillIsLingerSnakeUnlocked(
   VOID
);

VOID
PAL_SkillUnlockLingerSnake(
   VOID
);

// Three-track resource system (MP / SP / Shield-HP) & form bonuses
SKILLCOSTTYPE
PAL_SkillGetCostType(
   SKILLID         id
);

WORD
PAL_SkillGetResourceCost(
   SKILLID         id,
   WORD            wRoleLevel,
   WORD            wRoleMaxHP
);

BOOL
PAL_SkillCanAfford(
   SKILLID         id,
   WORD            wPlayerRole
);

VOID
PAL_SkillDeductCost(
   SKILLID         id,
   WORD            wPlayerRole
);

WORD
PAL_SkillGetPlayerSP(
   WORD            wPlayerRole
);

VOID
PAL_SkillAddPlayerSP(
   WORD            wPlayerRole,
   INT             iDelta
);

WORD
PAL_SkillGetShieldCap(
   WORD            wPlayerRole
);

VOID
PAL_SkillOnPlayerDefend(
   WORD            wPlayerRole
);

BOOL
PAL_SkillIsLingerSnakeForm(
   VOID
);

VOID
PAL_SkillSetLingerSnakeForm(
   BOOL            fEnable
);

WORD
PAL_SkillGetRoleExtraAttackBonus(
   WORD            wPlayerRole,
   WORD            wBaseAttack
);

WORD
PAL_SkillGetRoleExtraDefenseBonus(
   WORD            wPlayerRole,
   WORD            wBaseDefense
);

WORD
PAL_SkillGetRoleExtraDexterityBonus(
   WORD            wPlayerRole,
   WORD            wBaseDexterity
);

// Unlocking, evolution & UI queries
BOOL
PAL_SkillIsXiaoyaoShushanBasicsUnlocked(
   VOID
);

VOID
PAL_SkillUnlockXiaoyaoShushanBasics(
   VOID
);

BOOL
PAL_SkillIsUnlocked(
   SKILLID         id,
   WORD            wRoleLevel
);

BOOL
PAL_SkillIsEvolved(
   SKILLID         id,
   WORD            wRoleLevel
);

WORD
PAL_SkillGetProficiency(
   SKILLID         id
);

BOOL
PAL_SkillCheckProfPrereqs(
   SKILLID         id
);

VOID
PAL_SkillGetPrereqHint(
   SKILLID         id,
   WCHAR          *pszOut,
   size_t          cchOut
);

BOOL
PAL_SkillRecordCastAndCheckUnlock(
   SKILLID         id,
   WORD            wRoleLevel,
   SKILLID        *pOutUnlockedID
);

VOID
PAL_SkillGrantHiddenStatExp(
   SKILLID         skillId,
   WORD            wPlayerRole
);

LPCWSTR
PAL_SkillGetDisplayName(
   SKILLID         id,
   WORD            wRoleLevel
);

WORD
PAL_SkillGetCostMP(
   SKILLID         id,
   WORD            wRoleLevel
);

WORD
PAL_SkillGetProxyObjectID(
   SKILLID         id,
   WORD            wRoleLevel
);

BOOL
PAL_SkillRecordCastAndCheckEvolve(
   SKILLID         id,
   WORD            wRoleLevel
);

INT
PAL_SkillListForRoleSchool(
   WORD            wPlayerRole,
   INT             iSchoolSlot,  // -1 = all schools, 0/1/2 = specific cross slot
   BOOL            fInBattle,
   SKILLID        *pOutIDs,
   INT             iMaxOut
);

// Holy 3-tier & 3D Gourd passive lookup
HOLYRESISTTAG
PAL_SkillGetEnemyHolyTagByName(
   LPCWSTR         szEnemyName
);

HOLYRESISTTAG
PAL_SkillGetEnemyHolyTag(
   WORD            wEnemyObjectID
);

FLOAT
PAL_SkillGetHolyMultiplier(
   HOLYRESISTTAG   tag
);

ENEMYGOURDVALUES
PAL_SkillGetEnemyGourdValuesByName(
   LPCWSTR         szEnemyName,
   WORD            wOrigCollectValue
);

VOID
PAL_SkillOnEnemyKilled(
   WORD            wEnemyObjectID,
   WORD            wOrigCollectValue,
   BOOL            fIsBoss
);

// Core combat math (pure, unit-testable)
SHORT
PAL_SkillCalcBaseDamage(
   WORD            wEffAttack,
   WORD            wEffDefense
);

WORD
PAL_SkillGetEffectiveMainStat(
   SKILLSCHOOL     school,
   WORD            wAttack,
   WORD            wMagic,
   WORD            wDefense,
   WORD            wDexterity
);

VOID
PAL_SkillCalcAttackSkill(
   SKILLID            id,
   WORD               wRoleLevel,
   WORD               wAttack,
   WORD               wMagic,
   WORD               wDefense,
   WORD               wDexterity,
   WORD               wLuck,
   BOOL               fHasBraveryBuff,
   WORD               wEnemyDefense,
   WORD               wEnemyHP,
   WORD               wEnemyMaxHP,
   const WORD         rgwEnemyElemRes[NUM_MAGIC_ELEMENTAL],
   WORD               wEnemyPoisonRes,
   WORD               wEnemyPhysRes,
   HOLYRESISTTAG      holyTag,
   BOOL               fIsBoss,
   INT                iRoll0To99,      // -1 = use RandomLong(0, 99)
   SKILLDAMAGERESULT *pOut
);

VOID
PAL_SkillCalcHealSkill(
   SKILLID          id,
   WORD             wMagic,
   WORD             wDefense,
   WORD             wDexterity,
   WORD             wLuck,
   WORD             wTargetHP,
   WORD             wTargetMaxHP,
   INT              iRoll0To99,        // -1 = use RandomLong(0, 99)
   SKILLHEALRESULT *pOut
);

// Battle runtime helpers (shield absorb, counter check, turn ticks, level-up)
WORD
PAL_SkillAbsorbPlayerShield(
   WORD            wPlayerRole,
   WORD            wIncomingDamage
);

VOID
PAL_SkillGrantPlayerShield(
   WORD            wPlayerRole,
   WORD            wShieldAmount,
   WORD            wTurns
);

BOOL
PAL_SkillRollPlayerCounter(
   WORD            wPlayerRole,
   WORD            wDexterity,
   INT             iRoll0To99
);

BOOL
PAL_SkillRollLingerTaunt(
   WORD            wDexterity,
   INT             iRoll0To99
);

BOOL
PAL_SkillRollDrunkEvade(
   WORD            wDexterity,
   BOOL            fIsMagic,
   INT             iRoll0To99
);

BOOL
PAL_SkillHasWineBuff(
   WORD            wPlayerRole
);

INT
PAL_SkillApplyWineBuffBonus(
   INT             iDamage,
   WORD            wPlayerRole
);

SHORT
PAL_SkillApplyEnemySlowToDex(
   WORD            wEnemyIndex,
   SHORT           sBaseDex
);

VOID
PAL_SkillTickEnemyTurnEnd(
   WORD            wEnemyIndex,
   INT            *pOutBleedDamage
);

VOID
PAL_SkillTickPlayerTurnEnd(
   WORD            wPlayerRole,
   INT            *pOutRegenHeal,
   BOOL           *pOutRegenCrit
);

VOID
PAL_SkillApplyRoleLevelUpGrowth(
   WORD            wPlayerRole,
   WORD            wNumLevel
);

// Generate Lv99 playtest saves (Slot 3: Test Dummy Room, Slot 4 & 5: Black Miao Underground 4-Hero)
BOOL
PAL_SkillRedesignGenerateTestSaves(
   WORD           *pwOutScene,
   INT            *piOutTileX,
   INT            *piOutTileY
);

// Test Dummy Arena helpers (0 Atk, 30000 HP, 0 Resistance, Full-Heal each turn)
VOID
PAL_SkillStartDummyBattle(
   INT             iDummyCount
);

INT
PAL_SkillGetPendingDummyCount(
   VOID
);

VOID
PAL_SkillSetupDummyEnemies(
   VOID
);

VOID
PAL_SkillToggleTestProficiency(
   VOID
);

// Smart Cast & Continuous Auto-Battle with Danger Pause (v1.1)
typedef enum tagSMARTCASTDANGER
{
   kSmartDangerNone = 0,
   kSmartDangerUnrevivableDown,
   kSmartDangerMultiDown,
   kSmartDangerCriticalNoHeal
} SMARTCASTDANGER;

typedef struct tagSMARTCASTACTION
{
   WORD            wActionType;
   WORD            wObjectID;
   SHORT           sTarget;
} SMARTCASTACTION;

typedef struct tagSMARTCASTROUNDSTATE
{
   BOOL            rgfAllyRevived[MAX_PLAYERS_IN_PARTY];
   BOOL            rgfAllyHealed[MAX_PLAYERS_IN_PARTY];
   BOOL            rgfAllyCleansed[MAX_PLAYERS_IN_PARTY];
   INT             rgiEnemyVirtualHP[MAX_ENEMIES_IN_TEAM];
} SMARTCASTROUNDSTATE;

VOID
PAL_SmartCastInitRoundState(
   SMARTCASTROUNDSTATE *pState
);

SMARTCASTDANGER
PAL_SmartCastCheckDanger(
   LPCWSTR             *ppszOutReason
);

VOID
PAL_SmartCastPlanForPlayer(
   WORD                 wPartyIndex,
   SMARTCASTROUNDSTATE *pState,
   SMARTCASTACTION     *pOutAction
);

// Purple-Gold Gourd 3D Alchemy (v1.1)
typedef enum tagGOURDCATEGORY
{
   kGourdCatYao = 0,
   kGourdCatDu  = 1,
   kGourdCatGu  = 2,
   kGourdCatCount
} GOURDCATEGORY;

typedef struct tagGOURDRECIPE
{
   GOURDCATEGORY   eCategory;
   WORD            wCost;
   WORD            wItemID;
   LPCWSTR         szFallbackName;
   LPCWSTR         szTierLabel;
} GOURDRECIPE;

BOOL
PAL_SkillHasPurpleGourd(
   VOID
);

DWORD
PAL_SkillGetGourdPool(
   GOURDCATEGORY   eCat
);

INT
PAL_SkillGetGourdRecipeCount(
   GOURDCATEGORY   eCat
);

const GOURDRECIPE *
PAL_SkillGetGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex
);

BOOL
PAL_SkillCanRefineGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex
);

BOOL
PAL_SkillRefineGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex,
   WORD           *pwOutItemID
);

PAL_C_LINKAGE_END

#endif
