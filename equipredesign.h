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

#ifndef EQUIPREDESIGN_H
#define EQUIPREDESIGN_H

#include "common.h"
#include "global.h"

// 15 brand-new virtual equipment object IDs allocated in the unused tail
// of rgObject[MAX_OBJECTS = 600] (PAL98 uses 0..564; storyredesign uses 574..576).
#define EQUIP_ID_NEW_FIRST          580
#define EQUIP_ID_TAOMUZHANG         580  // 桃木杖 (阶1 灵儿 法杖)
#define EQUIP_ID_LINGMUZHANG        581  // 灵木杖 (阶1 灵儿 法杖)
#define EQUIP_ID_YINSI_RUANBIAN     582  // 银丝软鞭 (阶2 月如 长鞭)
#define EQUIP_ID_CHILIAN_BIAN       583  // 赤练鞭 (阶3 月如 长鞭)
#define EQUIP_ID_NUWA_SHUANGJIAN    584  // 女娲双剑 (阶4 灵儿 双剑 Lv36)
#define EQUIP_ID_BAIYU_LONGGUBIAN   585  // 白玉龙骨鞭 (阶4 月如 长鞭 Lv36)
#define EQUIP_ID_MENGHUA_TIANSHE    586  // 梦华天蛇冠 (阶4 灵儿 头戴 Lv36)
#define EQUIP_ID_JINFENG_YUNGUAN    587  // 金凤云冠 (阶4 月如 头戴 Lv36)
#define EQUIP_ID_BAIMIAO_YINGUAN    588  // 白苗银冠 (阶4 阿奴 头戴 Lv36)
#define EQUIP_ID_SUSHA_PIJIAN       589  // 素纱披肩 (阶1 灵儿 披挂)
#define EQUIP_ID_QINGLIAN_PISHA     590  // 青莲披纱 (阶3 灵儿 披挂)
#define EQUIP_ID_FEIYAN_PIFENG      591  // 飞燕披风 (阶2 月如 披挂)
#define EQUIP_ID_XUANNV_NISHANG     592  // 玄女霓裳 (阶4 月如 披挂 Lv36)
#define EQUIP_ID_LINGBO_SHENXUE     593  // 凌波神靴 (阶4 月如 脚穿 Lv36)
#define EQUIP_ID_QINGLONG_BIXUEYU   594  // 青龙碧血玉 (阶4 月如 佩带 Lv36)
#define EQUIP_ID_NEW_LAST           594
#define EQUIP_NEW_COUNT             (EQUIP_ID_NEW_LAST - EQUIP_ID_NEW_FIRST + 1)

// Role equip bitmasks matching (kItemFlagEquipableByPlayerRole_First << role) >> 6
#define EQUIP_ROLE_XY               (1 << 0)  // 李逍遥 (role 0)
#define EQUIP_ROLE_LE               (1 << 1)  // 赵灵儿 (role 1)
#define EQUIP_ROLE_YR               (1 << 2)  // 林月如 (role 2)
#define EQUIP_ROLE_WH               (1 << 3)  // 巫后 (role 3)
#define EQUIP_ROLE_AN               (1 << 4)  // 阿奴 (role 4)
#define EQUIP_ROLE_ALL              (EQUIP_ROLE_XY | EQUIP_ROLE_LE | EQUIP_ROLE_YR | EQUIP_ROLE_WH | EQUIP_ROLE_AN)
#define EQUIP_ROLE_XY_YR            (EQUIP_ROLE_XY | EQUIP_ROLE_YR)
#define EQUIP_ROLE_LE_WH            (EQUIP_ROLE_LE | EQUIP_ROLE_WH)
#define EQUIP_ROLE_LE_AN            (EQUIP_ROLE_LE | EQUIP_ROLE_WH | EQUIP_ROLE_AN)

typedef enum tagEQUIPSPECIAL
{
   kEquipSpecNone = 0,
   kEquipSpecNightCloakEvade,      // [212] 夜行衣: +22% physical evasion
   kEquipSpecGhostThorns,          // [219] 鬼针胄: reflect 25% melee physical dmg taken
   kEquipSpecHeartMirrorCritGuard, // [228] 护心镜: -25% physical dmg on heavy hits or when HP <= 50%
   kEquipSpecSachetPoisonRes,      // [248] 香袋: 0 five-stats, +30 poison resistance
   kEquipSpecPearlSleepImmune,     // [252] 珍珠: 0 five-stats, immune to Sleep
   kEquipSpecBeadsHolyWeakDR,      // [254] 念珠: 0 five-stats, -10% dmg taken from Holy-Weak enemies
   kEquipSpecBronzeMirrorAllRes,   // [256] 铜镜: 0 five-stats, +10 all 5 elemental resistances
   kEquipSpecJadeBangleHealUp,     // [253] 玉镯: 0 five-stats, +15% healing received
   kEquipSpecGourdTurnRegen,       // [269] 寿葫芦: Lv36, +10 Def, end-of-turn 8% HP + 6% MP + 10 SP
   kEquipSpecFivePoisonBead,       // [262] 五毒珠: +50 poison res + 20% direct poison skill dmg
   kEquipSpecQiankunReflect,       // [258] 乾坤镜: Lv36, 35% chance to reflect 40% single-target enemy magic dmg
   kEquipSpecHolyBeadCtrlImmune,   // [260] 圣灵珠: Lv36, immune to Confuse & Silence
   kEquipSpecJingangGuard,         // [261] 金罡珠: Lv36, auto-cover dying ally from physical attack (-35% dmg)
   kEquipSpecQinglongGuts          // [594] 青龙碧血玉: Lv36, survive lethal hit at 1 HP once per battle
} EQUIPSPECIAL;

typedef struct tagEQUIPSPEC
{
   WORD          wItemID;
   BYTE          bBodyPart;
   BYTE          bRoleMask;
   BYTE          bReqLevel;
   WORD          wPrice;
   SHORT         sAttack;
   SHORT         sMagic;
   SHORT         sDefense;
   SHORT         sDexterity;
   SHORT         sFleeRate;
   SHORT         sMaxHP;
   SHORT         sMaxMP;
   SHORT         sPoisonRes;
   SHORT         rgsElemRes[NUM_MAGIC_ELEMENTAL]; // Wind, Thunder, Water, Fire, Earth
   EQUIPSPECIAL  special;
   LPCWSTR       szDisplayName; // NULL = keep vanilla name
   LPCWSTR       szDesc;        // Redesigned inventory description (supports '*' line break)
} EQUIPSPEC;

PAL_C_LINKAGE_BEGIN

// Lookup & metadata
const EQUIPSPEC *
PAL_EquipFindSpec(
   WORD            wItemID
);

INT
PAL_EquipGetSpecCount(
   VOID
);

const EQUIPSPEC *
PAL_EquipGetSpecByIndex(
   INT             iIndex
);

LPCWSTR
PAL_EquipRewriteWord(
   int             iNumWord,
   LPCWSTR         szOriginal
);

LPCWSTR
PAL_EquipGetDesc(
   WORD            wItemID
);

// Runtime data injection & save-safe MaxHP/MaxMP tracking
VOID
PAL_EquipResetRuntimeState(
   VOID
);

VOID
PAL_EquipApplyRedesignData(
   VOID
);

VOID
PAL_EquipApplyInitialPartyGear(
   VOID
);

WORD
PAL_EquipFindChestOverride(
   WORD            wScene,
   WORD            wEventObjectID
);

BOOL
PAL_EquipTryHandleChestEvent(
   WORD            wScene,
   WORD            wEventObjectID,
   WORD           *pwNextScriptEntry
);

VOID
PAL_EquipBattleStart(
   VOID
);

BOOL
PAL_EquipTryEquipItem(
   WORD            wItem,
   WORD            wPlayerRole
);

VOID
PAL_EquipPostUpdateEquipments(
   VOID
);

VOID
PAL_EquipStripMaxHPMPForSave(
   VOID
);

VOID
PAL_EquipRestoreMaxHPMPAfterSave(
   VOID
);

// Special armor & accessory combat helpers
BOOL
PAL_EquipRoleHasSpecial(
   WORD            wPlayerRole,
   EQUIPSPECIAL    special
);

BOOL
PAL_EquipRollNightCloakEvade(
   WORD            wPlayerRole,
   INT             iFixedRoll100
);

INT
PAL_EquipCalcGhostThornsDamage(
   WORD            wPlayerRole,
   INT             iIncomingPhysDmg
);

INT
PAL_EquipApplyIncomingPhysMod(
   WORD            wPlayerRole,
   INT             iDamage,
   WORD            wEnemyObjectID,
   BOOL            fIsJingangCover
);

INT
PAL_EquipApplyIncomingMagicMod(
   WORD            wPlayerRole,
   INT             iDamage,
   WORD            wEnemyObjectID
);

INT
PAL_EquipCalcQiankunReflect(
   WORD            wPlayerRole,
   INT             iIncomingMagicDmg,
   INT             iFixedRoll100
);

BOOL
PAL_EquipIsImmuneToStatus(
   WORD            wPlayerRole,
   WORD            wStatusID
);

INT
PAL_EquipScaleHealReceived(
   WORD            wPlayerRole,
   INT             iHealAmount
);

VOID
PAL_EquipCalcGourdTurnRegen(
   WORD            wPlayerRole,
   WORD            wMaxHP,
   WORD            wMaxMP,
   INT            *piOutHP,
   INT            *piOutMP,
   INT            *piOutSP
);

INT
PAL_EquipFindJingangCoverPartyIndex(
   WORD            wTargetRole
);

BOOL
PAL_EquipTryQinglongSurvive(
   WORD            wPlayerRole,
   WORD            wCurrentHP,
   INT            *piDamageInOut
);

typedef struct tagEQUIPDELTAPREVIEW
{
   BOOL          fCanEquip;
   BOOL          fRoleMatches;
   INT           iTargetSlot;       // 0 = main/normal slot, 1 = offhand slot, -1 = same-type conflict
   WORD          wReplacedItem;
   WORD          wReqLevel;
   SHORT         rgsStatDelta[5];   // Attack, Magic, Defense, Dexterity, FleeRate
   SHORT         sMaxHPDelta;
   SHORT         sMaxMPDelta;
} EQUIPDELTAPREVIEW;

BOOL
PAL_EquipCalcPreviewDelta(
   WORD               wItem,
   WORD               wPlayerRole,
   EQUIPDELTAPREVIEW *pOut
);

PAL_C_LINKAGE_END

#endif // EQUIPREDESIGN_H
