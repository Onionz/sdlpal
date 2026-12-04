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

#ifndef ITEMREDESIGN_H
#define ITEMREDESIGN_H

#include "common.h"
#include "global.h"

// Virtual consumable object IDs allocated after equipredesign's 580..594
// inside rgObject[MAX_OBJECTS = 600].
#define ITEM_ID_ZHENYUANFU          595  // 真元符 (阶3 单体护盾 280 / 3回合)
#define ITEM_ID_JINGANGFU_4         596  // 金罡符 (阶4 单体护盾 450 / 3回合)
#define ITEM_ID_NEW_FIRST           ITEM_ID_ZHENYUANFU
#define ITEM_ID_NEW_LAST            ITEM_ID_JINGANGFU_4
#define ITEM_NEW_COUNT              (ITEM_ID_NEW_LAST - ITEM_ID_NEW_FIRST + 1)

#define ENEMY_FLAG_BOSS             0x01

typedef enum tagITEMEFFECTKIND
{
   kItemEffNone = 0,
   kItemEffHealHP,           // 基础值 + MaxHP% (单体)
   kItemEffFullHP,           // 100% MaxHP (单体)
   kItemEffNineYinHeal,      // 中毒时解全部毒并满血，未中毒失败不消耗
   kItemEffRestoreMP,        // 基础值 + MaxMP% (单体/全体)
   kItemEffRestoreSP,        // 瞬回 SP (单体/全体，战内专用)
   kItemEffFoodHPSP,         // 食物血+气双补 (战外可回血，可选解尸毒)
   kItemEffGrantShield,      // 套盾 3 回合 (单体/全体，战内专用)
   kItemEffDualHPMP,         // 血+蓝双补 (基础值 + 百分比)
   kItemEffRevive,           // 单体复活 (可选加护盾/蓝/气)
   kItemEffCurePoison,       // 解毒 + 续航 + 避毒疫苗
   kItemEffCureControl,      // 驱散异常状态 + 免控疫苗 (战内专用)
   kItemEffPurifyAll,        // 全队解毒 + 驱散控制 + 避毒免控疫苗
   kItemEffPermStat,         // 永久属性提升
   kItemEffTenMileGather     // 十里香全图聚怪 (战外专用)
} ITEMEFFECTKIND;

typedef enum tagITEMPERMSTAT
{
   kPermStatNone = 0,
   kPermStatMaxHP,
   kPermStatMaxMP,
   kPermStatAttack,
   kPermStatMagic,
   kPermStatDefense,
   kPermStatDexterity,
   kPermStatFleeRate
} ITEMPERMSTAT;

typedef struct tagITEMSPEC
{
   WORD            wItemID;
   ITEMEFFECTKIND  effectKind;
   WORD            wPrice;
   BOOL            fApplyToAll;
   BOOL            fBattleOnly;
   BOOL            fOverworldOnly;
   BOOL            fClearThrowable;   // Clear bogus vanilla kItemFlagThrowable if thr==0
   SHORT           sBaseHP;
   SHORT           sPctHP;
   SHORT           sBaseMP;
   SHORT           sPctMP;
   SHORT           sSP;
   WORD            wShieldAmount;
   WORD            wShieldTurns;
   WORD            wCurePoisonMaxLvl; // 0=none, 1=normal, 99=all
   WORD            wCureSpecificPoison;
   WORD            wPoisonWardTurns;
   WORD            wPoisonWardBonus;
   WORD            wPoisonImmuneMaxLvl;
   WORD            wCtrlImmuneTurns;
   ITEMPERMSTAT    permStat;
   SHORT           sPermDelta;
   LPCWSTR         szDisplayName;     // NULL = keep vanilla name
   LPCWSTR         szDesc;            // Redesigned inventory description
} ITEMSPEC;

PAL_C_LINKAGE_BEGIN

// Catalog & metadata
const ITEMSPEC *
PAL_ItemFindSpec(
   WORD            wItemID
);

INT
PAL_ItemGetSpecCount(
   VOID
);

const ITEMSPEC *
PAL_ItemGetSpecByIndex(
   INT             iIndex
);

LPCWSTR
PAL_ItemRewriteWord(
   int             iNumWord,
   LPCWSTR         szOriginal
);

LPCWSTR
PAL_ItemGetDesc(
   WORD            wItemID
);

BOOL
PAL_ItemCanUseInBattle(
   WORD            wItemID
);

// Runtime data & stage-gated stores
VOID
PAL_ItemResetRuntimeState(
   VOID
);

VOID
PAL_ItemApplyRedesignData(
   VOID
);

BOOL
PAL_ItemIsStage4Unlocked(
   VOID
);

VOID
PAL_ItemRefreshStageStores(
   VOID
);

// Use hooks (returns TRUE if item was handled by redesign; sets *pfConsumed / *pfSucceeded)
BOOL
PAL_ItemTryUseInBattle(
   WORD            wItemID,
   WORD            wUserPlayerIndex,
   SHORT           sTargetPartyIndex,
   BOOL           *pfConsumed
);

BOOL
PAL_ItemTryUseOutOfBattle(
   WORD            wItemID,
   WORD            wTargetRole,
   BOOL           *pfSucceeded
);

// Battle vaccine & turn lifecycle
VOID
PAL_ItemBattleStart(
   VOID
);

VOID
PAL_ItemTickPlayerTurnEnd(
   WORD            wPlayerRole
);

WORD
PAL_ItemGetPoisonWardBonus(
   WORD            wPlayerRole
);

BOOL
PAL_ItemIsImmuneToPoison(
   WORD            wPlayerRole,
   WORD            wPoisonID
);

BOOL
PAL_ItemIsImmuneToStatus(
   WORD            wPlayerRole,
   WORD            wStatusID
);

// Ten-Mile Fragrance (十里香) overworld map-wide gather
VOID
PAL_ItemActivateTenMileGather(
   VOID
);

VOID
PAL_ItemClearTenMileGather(
   VOID
);

BOOL
PAL_ItemIsTenMileGatherActive(
   VOID
);

// Economy & loot: steals, post-battle drops, unified boss flags, dungeon chests
BYTE
PAL_EnemyGetFlags(
   WORD            wEnemyObjID
);

BOOL
PAL_EnemyIsBossByObjID(
   WORD            wEnemyObjID
);

BOOL
PAL_ItemTryUpgradeDungeonJunkChest(
   WORD            wScene,
   WORD            wEventObjectID,
   WORD           *pwNextScriptEntry
);

VOID
PAL_ItemApplyBattleEnemyOverride(
   WORD            wEnemyObjID,
   ENEMY          *pEnemy
);

VOID
PAL_ItemSetBattleSlotMaxHP(
   INT             iSlot,
   WORD            wMaxHP
);

WORD
PAL_ItemGetBattleSlotMaxHP(
   INT             iSlot,
   WORD            wEnemyObjID
);

INT
PAL_ItemCalcStealChancePct(
   WORD            wPlayerRole,
   WORD            wStealItemID
);

BOOL
PAL_ItemShouldSuppressVanillaBattleEndScript(
   WORD            wEnemyObjID
);

VOID
PAL_ItemRecordKilledEnemy(
   WORD            wEnemyObjID,
   WORD            wLevel,
   WORD            wMaxHP,
   BOOL            fPreservedVanillaDrop,
   BOOL            fIsBoss
);

VOID
PAL_ItemRollPostBattleDrops(
   WORD           *pwOutItems,
   INT            *piOutCount,
   INT             iMaxOut,
   INT             iFixedRoll
);

PAL_C_LINKAGE_END

#endif // ITEMREDESIGN_H
