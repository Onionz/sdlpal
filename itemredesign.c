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
#include "itemredesign.h"
#include "skillredesign.h"
#include "storyredesign.h"

#include <string.h>

#define ITEM_MAX_KILLS_PER_BATTLE 16

typedef struct tagITEMRUNTIME
{
   WORD wPoisonWardTurns[MAX_PLAYER_ROLES];
   WORD wPoisonWardBonus[MAX_PLAYER_ROLES];
   WORD wPoisonImmuneMaxLvl[MAX_PLAYER_ROLES];
   WORD wCtrlImmuneTurns[MAX_PLAYER_ROLES];
   BOOL fTenMileGatherActive;
} ITEMRUNTIME;

typedef struct tagITEMKILLEDENEMY
{
   WORD wEnemyObjID;
   WORD wLevel;
   WORD wMaxHP;
   BOOL fPreservedVanillaDrop;
   BOOL fIsBoss;
} ITEMKILLEDENEMY;

static ITEMRUNTIME     g_ItemRuntime;
static ITEMKILLEDENEMY g_rgKilledEnemies[ITEM_MAX_KILLS_PER_BATTLE];
static INT             g_iKilledCount = 0;
static WORD            g_rgSlotInitMaxHP[MAX_ENEMIES_IN_TEAM];

// Redesigned usable item catalog (docs/item_redesign.md)
// Reserved pools for future characters (Jisanniang / Caiyi) are intentionally omitted.
static const ITEMSPEC g_rgItemSpecs[] = {
   // =========================================================================
   // 1. 血（HP · 仅单体，基础值 + MaxHP%）
   // =========================================================================
   {
      99, kItemEffHealHP, 50, FALSE, FALSE, FALSE, FALSE,
      50, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"江南常见的止血疗伤草药*单体恢复体力 50+15%"
   },
   {
      100, kItemEffHealHP, 120, FALSE, FALSE, FALSE, FALSE,
      110, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"行伍常备的活血散瘀丸药*单体恢复体力 110+25%"
   },
   {
      101, kItemEffHealHP, 280, FALSE, FALSE, FALSE, FALSE,
      200, 38, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"江湖武人珍藏的上等金创药*单体恢复体力 200+38%"
   },
   {
      102, kItemEffHealHP, 600, FALSE, FALSE, FALSE, FALSE,
      260, 48, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"吸纳山林日月精华的灵果*单体恢复体力 260+48%"
   },
   {
      103, kItemEffHealHP, 1700, FALSE, FALSE, FALSE, FALSE,
      320, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"名贵药材熬制的顶级仙膏*单体恢复体力 320+60%"
   },
   {
      149, kItemEffFullHP, 1500, FALSE, FALSE, FALSE, TRUE,
      0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"罕见的续血奇虫，活肉生骨*单体体力完全回复(100%)"
   },
   {
      136, kItemEffNineYinHeal, 1100, FALSE, FALSE, FALSE, FALSE,
      0, 100, 0, 0, 0, 0, 0, 98, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"专治剧毒的以毒攻毒奇散*中毒解全毒回满体(未毒不耗)"
   },

   // =========================================================================
   // 2. 蓝（MP · 基础值 + MaxMP%，灵蛊为唯一稀世全体）
   // =========================================================================
   {
      104, kItemEffRestoreMP, 80, FALSE, FALSE, FALSE, FALSE,
      0, 0, 25, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"山林间灵气充沛的小蓝果*单体恢复真气 25+12%"
   },
   {
      105, kItemEffRestoreMP, 200, FALSE, FALSE, FALSE, FALSE,
      0, 0, 45, 18, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"道门炼制的培元凝神小丹*单体恢复真气 45+18%"
   },
   {
      106, kItemEffRestoreMP, 440, FALSE, FALSE, FALSE, FALSE,
      0, 0, 85, 26, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"生于幽谷的提气凝神灵草*单体恢复真气 85+26%"
   },
   {
      107, kItemEffRestoreMP, 900, FALSE, FALSE, FALSE, FALSE,
      0, 0, 150, 38, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"灵山绝壁采得的百年仙芝*单体恢复真气 150+38%"
   },
   {
      108, kItemEffRestoreMP, 2000, FALSE, FALSE, FALSE, FALSE,
      0, 0, 210, 48, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"极寒雪域凝结的清灵莲实*单体恢复真气 210+48%"
   },
   {
      109, kItemEffRestoreMP, 4000, FALSE, FALSE, FALSE, FALSE,
      0, 0, 300, 65, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"吸天地灵髓所聚的仙家甘露*单体恢复真气 300+65%"
   },
   {
      145, kItemEffRestoreMP, 3000, TRUE, FALSE, FALSE, FALSE,
      0, 0, 120, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"苗疆罕见的聚灵秘传神蛊*全队恢复真气 120+40%"
   },

   // =========================================================================
   // 3. 气（SP · 食物类转回气，酒为常规实用全体回气）
   // =========================================================================
   {
      80, kItemEffRestoreSP, 30, FALSE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"街头常见的冰糖山楂小吃*战中单体恢复气力 +30"
   },
   {
      78, kItemEffRestoreSP, 60, FALSE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 55, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"茶香浓郁的日常便携卤蛋*战中单体恢复气力 +55"
   },
   {
      93, kItemEffRestoreSP, 150, FALSE, TRUE, FALSE, TRUE,
      0, 0, 0, 0, 80, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"外焦里嫩的大块烤炙鲜肉*战中单体恢复气力 +80"
   },
   {
      94, kItemEffRestoreSP, 300, FALSE, TRUE, FALSE, TRUE,
      0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"风味醇厚的腊制干香肉脯*战中单体瞬间回满气(+100)"
   },
   {
      79, kItemEffFoodHPSP, 20, FALSE, FALSE, FALSE, FALSE,
      0, 10, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"清鲜补身的寻常乡野鸡蛋*单体回10%体 战中+15气力"
   },
   {
      92, kItemEffFoodHPSP, 40, FALSE, FALSE, FALSE, FALSE,
      0, 15, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"鲜甜解渴的应季山野果品*单体回15%体 战中+25气力"
   },
   {
      76, kItemEffFoodHPSP, 100, FALSE, FALSE, FALSE, FALSE,
      0, 25, 0, 0, 40, 0, 0, 0, 552, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"民间拔尸毒的传统香糯糕*回25%体 战中+40气 兼解尸毒"
   },
   {
      86, kItemEffRestoreSP, 180, TRUE, TRUE, FALSE, TRUE,
      0, 0, 0, 0, 45, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"舒筋活血的醇烈陈年美酒*战中全队瞬间恢复 +45气力"
   },

   // =========================================================================
   // 4. 盾（护盾 · 符类统一转盾，持续3回合，圣灵符为唯一稀世全体）
   // =========================================================================
   {
      61, kItemEffGrantShield, 150, FALSE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 0, 80, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"祈求慈悲庇佑的入门护符*战中单体护盾80(持续3回合)"
   },
   {
      63, kItemEffGrantShield, 600, FALSE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 0, 160, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"道门画就的金刚护体神符*战中单体护盾160(持续3回合)"
   },
   {
      ITEM_ID_ZHENYUANFU, kItemEffGrantShield, 1800, FALSE, TRUE, FALSE, TRUE,
      0, 0, 0, 0, 0, 280, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      L"真元符", L"道家聚气凝神的真元护符*战中单体护盾280(持续3回合)"
   },
   {
      ITEM_ID_JINGANGFU_4, kItemEffGrantShield, 3200, FALSE, TRUE, FALSE, TRUE,
      0, 0, 0, 0, 0, 450, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      L"金罡符", L"上乘罡气凝结的护体神符*战中单体护盾450(持续3回合)"
   },
   {
      62, kItemEffGrantShield, 2000, TRUE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 0, 300, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"传自女娲圣坛的稀世灵符*战中全队护盾300(持续3回合)"
   },

   // =========================================================================
   // 5. 单体血+蓝双补
   // =========================================================================
   {
      131, kItemEffDualHPMP, 1200, FALSE, FALSE, FALSE, FALSE,
      90, 22, 90, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"采百花精粹而成的珍稀蜜浆*单体回90+22%体力与真气"
   },
   {
      111, kItemEffDualHPMP, 2500, FALSE, FALSE, FALSE, FALSE,
      160, 35, 160, 35, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"紫金葫芦炼成的奇效双补丹*单体回160+35%体力与真气"
   },
   {
      110, kItemEffDualHPMP, 5500, FALSE, FALSE, FALSE, FALSE,
      280, 55, 280, 55, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"饮后神清气爽的云雾仙茗*单体回280+55%体力与真气"
   },

   // =========================================================================
   // 6. 复活（严格仅单体 4 阶，无群体复活）
   // =========================================================================
   {
      95, kItemEffRevive, 550, FALSE, FALSE, FALSE, FALSE,
      0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"幽香可招散失残魂的灵香*单体复活并恢复 30%体力"
   },
   {
      96, kItemEffRevive, 1500, FALSE, FALSE, FALSE, FALSE,
      0, 55, 0, 0, 0, 60, 1, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"燃亮可引归游魂的古法明灯*复活回55%体力+1回合护盾"
   },
   {
      97, kItemEffRevive, 2800, FALSE, FALSE, FALSE, FALSE,
      0, 80, 0, 45, 50, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"起死回生的幽冥古方灵汤*复活回80%体45%蓝+50气力"
   },
   {
      98, kItemEffRevive, 5000, FALSE, FALSE, FALSE, FALSE,
      0, 100, 0, 100, 100, 150, 3, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"起死回生的绝世圣品灵露*复活满血蓝气+3回合150盾"
   },

   // =========================================================================
   // 7. 解毒与净化（含避毒/免控疫苗）
   // =========================================================================
   {
      88, kItemEffCurePoison, 150, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 30, 0, 0, 1, 0, 3, 50, 1, 0, kPermStatNone, 0,
      NULL, L"驱邪避毒的端午雄黄陈酿*解普毒 +30气 3回合毒抗50"
   },
   {
      89, kItemEffCurePoison, 330, FALSE, FALSE, FALSE, FALSE,
      0, 35, 0, 0, 0, 0, 0, 98, 0, 3, 50, 1, 0, kPermStatNone, 0,
      NULL, L"生于溪涧的解毒祛疫灵草*解全毒 回35%体 3回合毒抗50"
   },
   {
      278, kItemEffCurePoison, 2000, FALSE, FALSE, FALSE, TRUE,
      0, 50, 0, 0, 0, 0, 0, 98, 0, 5, 80, 2, 0, kPermStatNone, 0,
      NULL, L"毒龙内蕴的珍稀避毒蛇胆*解全毒 回50%体 5回合毒抗80"
   },
   {
      65, kItemEffCureControl, 300, FALSE, TRUE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, kPermStatNone, 0,
      NULL, L"清心明志、破除迷障的道符*解定眠乱封4控+2回合免控"
   },
   {
      64, kItemEffPurifyAll, 1800, TRUE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 98, 0, 2, 50, 1, 2, kPermStatNone, 0,
      NULL, L"净涤百秽魔障的稀世神符*全队解毒解控+2回合抗毒控"
   },
   {
      75, kItemEffCurePoison, 60, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 35, 1, 0, kPermStatNone, 0,
      NULL, L"驱除尸毒的寻常白糯米*解常规毒与尸毒 2回合毒抗35"
   },
   {
      77, kItemEffCurePoison, 10, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 35, 1, 0, kPermStatNone, 0,
      NULL, L"粗糙却能洁创拔毒的食盐*解常规毒 2回合毒抗+35"
   },
   {
      87, kItemEffCurePoison, 50, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 35, 1, 0, kPermStatNone, 0,
      NULL, L"药铺常见的驱蛇虫解毒矿石*解常规毒 2回合毒抗+35"
   },
   {
      84, kItemEffCurePoison, 20, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 35, 1, 0, kPermStatNone, 0,
      NULL, L"辟邪驱瘴的辛辣大蒜*解常规毒 2回合毒抗+35"
   },
   {
      85, kItemEffCurePoison, 40, FALSE, FALSE, FALSE, TRUE,
      0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 35, 1, 0, kPermStatNone, 0,
      NULL, L"民间镇煞驱尸毒的黑狗血*解常规毒 2回合毒抗+35"
   },

   // =========================================================================
   // 8. 永久属性丹（精准 8 对 8，克制档位适配偷窃刷取）
   // =========================================================================
   {
      74, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatMaxHP, 5,
      NULL, L"古树吸纳灵气所结的白果*永久提升体力上限 +5"
   },
   {
      73, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatMaxMP, 5,
      NULL, L"高僧祭炼凝神的莹白灵珠*永久提升真气上限 +5"
   },
   {
      114, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatAttack, 2,
      NULL, L"蕴含八仙神力的炼体奇石*永久提升武术 +2"
   },
   {
      112, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatMagic, 2,
      NULL, L"奇异藤蔓结出的蕴灵灵果*永久提升灵力 +2"
   },
   {
      113, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatDefense, 2,
      NULL, L"相传补天遗落的五色神石*永久提升防御 +2"
   },
   {
      132, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatDexterity, 2,
      NULL, L"雪山中矫健罕见的冰霜奇蛤*永久提升身法 +2"
   },
   {
      72, kItemEffPermStat, 0, FALSE, FALSE, FALSE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatFleeRate, 2,
      NULL, L"高僧圆寂所结的吉祥灵珠*永久提升吉运 +2"
   },
   {
      150, kItemEffNone, 0, FALSE, FALSE, TRUE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"吸尽天地精华的蛊中之王*食用后人物直接提升 1 级"
   },

   // =========================================================================
   // 9. 探索工具：十里香（战外全图怪物汇聚）
   // =========================================================================
   {
      91, kItemEffTenMileGather, 640, TRUE, FALSE, TRUE, FALSE,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, kPermStatNone, 0,
      NULL, L"香气飘散十里的奇异熏香*战外全图怪物主动向主角汇聚"
   }
};

#define ITEM_SPEC_COUNT ((INT)(sizeof(g_rgItemSpecs) / sizeof(g_rgItemSpecs[0])))

static INT
ITEM_ClampInt(
   INT v,
   INT lo,
   INT hi
)
{
   if (v < lo) return lo;
   if (v > hi) return hi;
   return v;
}

static WORD
ITEM_ClampAddStat(
   WORD wCur,
   INT  iDelta,
   WORD wMax
)
{
   INT v = (INT)wCur + iDelta;
   if (v < 0) v = 0;
   if (v > (INT)wMax) v = (INT)wMax;
   return (WORD)v;
}

static BOOL
ITEM_IsForbiddenShopItem(
   WORD wItemID
)
{
   switch (wItemID)
   {
   case 150: // 金蚕王
   case 62:  // 圣灵符 (稀世全体护盾)
   case 145: // 灵蛊 (稀世全体回蓝)
   case 64:  // 净衣符 (稀世全体净化)
   case 149: // 赤血蚕 (终极满血)
   case 72:  // 舍利子
   case 73:  // 玉菩提
   case 74:  // 银杏子
   case 112: // 试炼果
   case 113: // 女娲石
   case 114: // 八仙石
   case 132: // 雪蛤蟆
      return TRUE;
   default:
      return FALSE;
   }
}

static BOOL
ITEM_IsHighValueStealOrDropItem(
   WORD wItemID
)
{
   switch (wItemID)
   {
   case 72: case 73: case 74:
   case 112: case 113: case 114: case 132:
   case 150:
   case 62: case 64: case 145: case 149:
      return TRUE;
   default:
      return FALSE;
   }
}

const ITEMSPEC *
PAL_ItemFindSpec(
   WORD            wItemID
)
{
   INT i;
   for (i = 0; i < ITEM_SPEC_COUNT; i++)
   {
      if (g_rgItemSpecs[i].wItemID == wItemID)
      {
         return &g_rgItemSpecs[i];
      }
   }
   return NULL;
}

INT
PAL_ItemGetSpecCount(
   VOID
)
{
   return ITEM_SPEC_COUNT;
}

const ITEMSPEC *
PAL_ItemGetSpecByIndex(
   INT             iIndex
)
{
   if (iIndex < 0 || iIndex >= ITEM_SPEC_COUNT)
   {
      return NULL;
   }
   return &g_rgItemSpecs[iIndex];
}

LPCWSTR
PAL_ItemRewriteWord(
   int             iNumWord,
   LPCWSTR         szOriginal
)
{
   if (PAL_SkillRedesignEnabled() && iNumWord >= 0 && iNumWord < MAX_OBJECTS)
   {
      const ITEMSPEC *s = PAL_ItemFindSpec((WORD)iNumWord);
      if (s != NULL && s->szDisplayName != NULL)
      {
         return s->szDisplayName;
      }
   }
   return szOriginal;
}

LPCWSTR
PAL_ItemGetDesc(
   WORD            wItemID
)
{
   const ITEMSPEC *s;
   if (!PAL_SkillRedesignEnabled() || wItemID == 0)
   {
      return NULL;
   }
   s = PAL_ItemFindSpec(wItemID);
   return (s != NULL) ? s->szDesc : NULL;
}

BOOL
PAL_ItemCanUseInBattle(
   WORD            wItemID
)
{
   const ITEMSPEC *s;
   if (!PAL_SkillRedesignEnabled())
   {
      return TRUE;
   }
   if (wItemID == 0 || wItemID >= MAX_OBJECTS)
   {
      return FALSE;
   }
   s = PAL_ItemFindSpec(wItemID);
   if (s != NULL)
   {
      return !s->fOverworldOnly;
   }
   // Filter overworld fragrance / non-combat quest & key items [260..294] except [278] 毒龙胆
   if (wItemID == 90 || wItemID == 91 || wItemID == 151)
   {
      return FALSE;
   }
   if (wItemID >= 260 && wItemID <= 294 && wItemID != 278)
   {
      return FALSE;
   }
   return TRUE;
}

VOID
PAL_ItemResetRuntimeState(
   VOID
)
{
   memset(&g_ItemRuntime, 0, sizeof(g_ItemRuntime));
   memset(g_rgKilledEnemies, 0, sizeof(g_rgKilledEnemies));
   memset(g_rgSlotInitMaxHP, 0, sizeof(g_rgSlotInitMaxHP));
   g_iKilledCount = 0;
}

static VOID
ITEM_StoreSetList(
   INT             iStoreIndex,
   const WORD     *pwItems,
   INT             nCount
)
{
   STORE *pStore;
   INT i;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 1 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      pStore->rgwItems[i] = (i < nCount) ? pwItems[i] : 0;
   }
}

static VOID
ITEM_StoreAddItem(
   INT             iStoreIndex,
   WORD            wItemID
)
{
   STORE *pStore;
   INT i;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 1 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (pStore->rgwItems[i] == wItemID)
      {
         return;
      }
   }
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (pStore->rgwItems[i] == 0)
      {
         pStore->rgwItems[i] = wItemID;
         return;
      }
   }
}

static VOID
ITEM_StoreRemoveForbidden(
   INT             iStoreIndex
)
{
   STORE *pStore;
   INT i, out = 0;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 1 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      WORD w = pStore->rgwItems[i];
      if (w != 0 && !ITEM_IsForbiddenShopItem(w))
      {
         pStore->rgwItems[out++] = w;
      }
   }
   while (out < MAX_STORE_ITEM)
   {
      pStore->rgwItems[out++] = 0;
   }
}

BOOL
PAL_ItemIsStage4Unlocked(
   VOID
)
{
   INT i;
   if (gpGlobals == NULL)
   {
      return FALSE;
   }
   if (PAL_StoryIsFivePoisonTrialComplete())
   {
      return TRUE;
   }
   if (PAL_CountItem(262) > 0) // 五毒珠
   {
      return TRUE;
   }
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
   {
      WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
      if (wRole < MAX_PLAYER_ROLES && gpGlobals->g.PlayerRoles.rgwLevel[wRole] >= 36)
      {
         return TRUE;
      }
   }
   return FALSE;
}

VOID
PAL_ItemRefreshStageStores(
   VOID
)
{
   static const WORD c_rgStore4[] = { 80, 79, 92, 76, 86 };
   static const WORD c_rgStore12[] = { 78, 93, 76, 88, 86, 91 };
   static const WORD c_rgStore14[] = { 100, 101, 106, 89, 96, 131, 65, 91 };
   static const WORD c_rgStore18[] = { 148, 144, 147, 131, 91, 97, 278, 94 };
   static const WORD c_rgStore19_S3[] = { 101, 102, 107, 108, 131, 97, 89, 278, 136 };
   static const WORD c_rgStore19_S4[] = { 102, 103, 108, 109, 110, 98, 278, 94, 91 };
   static const WORD c_rgStore20_S3[] = { 61, 63, ITEM_ID_ZHENYUANFU, 65, 66, 67, 68, 69, 70 };
   static const WORD c_rgStore20_S4[] = { 61, 63, ITEM_ID_ZHENYUANFU, ITEM_ID_JINGANGFU_4, 65, 66, 67, 68, 69 };

   INT i;
   BOOL fStage4;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || gpGlobals->g.lprgStore == NULL)
   {
      return;
   }

   fStage4 = PAL_ItemIsStage4Unlocked();

   // Store[0] is the Purple Gourd transform list in PAL scripts (0x0034), never touch it.
   ITEM_StoreSetList(4, c_rgStore4, (INT)(sizeof(c_rgStore4) / sizeof(c_rgStore4[0])));
   ITEM_StoreAddItem(9, 61);
   ITEM_StoreAddItem(9, 63);
   ITEM_StoreSetList(12, c_rgStore12, (INT)(sizeof(c_rgStore12) / sizeof(c_rgStore12[0])));
   ITEM_StoreSetList(14, c_rgStore14, (INT)(sizeof(c_rgStore14) / sizeof(c_rgStore14[0])));
   ITEM_StoreSetList(18, c_rgStore18, (INT)(sizeof(c_rgStore18) / sizeof(c_rgStore18[0])));

   if (fStage4)
   {
      ITEM_StoreSetList(19, c_rgStore19_S4, (INT)(sizeof(c_rgStore19_S4) / sizeof(c_rgStore19_S4[0])));
      ITEM_StoreSetList(20, c_rgStore20_S4, (INT)(sizeof(c_rgStore20_S4) / sizeof(c_rgStore20_S4[0])));
   }
   else
   {
      ITEM_StoreSetList(19, c_rgStore19_S3, (INT)(sizeof(c_rgStore19_S3) / sizeof(c_rgStore19_S3[0])));
      ITEM_StoreSetList(20, c_rgStore20_S3, (INT)(sizeof(c_rgStore20_S3) / sizeof(c_rgStore20_S3[0])));
   }

   // Enforce hard ban across all shops Store[1..nStore-1]
   for (i = 1; i < gpGlobals->g.nStore; i++)
   {
      ITEM_StoreRemoveForbidden(i);
   }
}

VOID
PAL_ItemApplyRedesignData(
   VOID
)
{
   INT i;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < ITEM_SPEC_COUNT; i++)
   {
      const ITEMSPEC *s = &g_rgItemSpecs[i];
      WORD wID = s->wItemID;
      WORD wFlags;

      if (wID >= MAX_OBJECTS)
      {
         continue;
      }

      if (wID >= ITEM_ID_NEW_FIRST && wID <= ITEM_ID_NEW_LAST)
      {
         WORD wBaseBitmap = gpGlobals->g.rgObject[63].item.wBitmap;
         memset(&gpGlobals->g.rgObject[wID], 0, sizeof(OBJECT));
         gpGlobals->g.rgObject[wID].item.wBitmap = (wBaseBitmap != 0) ? wBaseBitmap : 63;
         gpGlobals->g.rgObject[wID].item.wPrice = s->wPrice;
         gpGlobals->g.rgObject[wID].item.wFlags = (WORD)(kItemFlagUsable | kItemFlagConsuming | kItemFlagSellable);
         continue;
      }

      wFlags = gpGlobals->g.rgObject[wID].item.wFlags;
      wFlags |= (kItemFlagUsable | kItemFlagConsuming);
      if (s->wPrice > 0)
      {
         gpGlobals->g.rgObject[wID].item.wPrice = s->wPrice;
         wFlags |= kItemFlagSellable;
      }
      if (s->fApplyToAll)
      {
         wFlags |= kItemFlagApplyToAll;
      }
      else
      {
         wFlags &= (WORD)~kItemFlagApplyToAll;
      }
      if (s->fClearThrowable)
      {
         wFlags &= (WORD)~kItemFlagThrowable;
      }
      gpGlobals->g.rgObject[wID].item.wFlags = wFlags;
   }

   PAL_ItemRefreshStageStores();
}

static BOOL
ITEM_IsPlayerPoisonedAny(
   WORD wPlayerRole
)
{
   return PAL_IsPlayerPoisonedByLevel(wPlayerRole, 0);
}

static BOOL
ITEM_CureSpecificPoison(
   WORD wPlayerRole,
   WORD wPoisonID
)
{
   int i, index;
   BOOL fCured = FALSE;

   if (gpGlobals == NULL || wPoisonID == 0)
   {
      return FALSE;
   }

   for (index = 0; index <= gpGlobals->wMaxPartyMemberIndex; index++)
   {
      if (gpGlobals->rgParty[index].wPlayerRole == wPlayerRole)
      {
         break;
      }
   }
   if (index > gpGlobals->wMaxPartyMemberIndex)
   {
      return FALSE;
   }

   for (i = 0; i < MAX_POISONS; i++)
   {
      if (gpGlobals->rgPoisonStatus[i][index].wPoisonID == wPoisonID)
      {
         gpGlobals->rgPoisonStatus[i][index].wPoisonID = 0;
         gpGlobals->rgPoisonStatus[i][index].wPoisonScript = 0;
         fCured = TRUE;
      }
   }
   return fCured;
}

static BOOL
ITEM_CureControlStatuses(
   WORD wPlayerRole
)
{
   static const WORD c_rgCtrlStatuses[] = {
      kStatusConfused,
      kStatusSleep,
      kStatusSilence,
#ifdef PAL_CLASSIC
      kStatusParalyzed
#else
      kStatusSlow
#endif
   };
   INT i;
   BOOL fHadAny = FALSE;

   if (gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }

   for (i = 0; i < (INT)(sizeof(c_rgCtrlStatuses) / sizeof(c_rgCtrlStatuses[0])); i++)
   {
      WORD st = c_rgCtrlStatuses[i];
      if (gpGlobals->rgPlayerStatus[wPlayerRole][st] > 0 &&
          gpGlobals->rgPlayerStatus[wPlayerRole][st] <= 999)
      {
         PAL_RemovePlayerStatus(wPlayerRole, st);
         fHadAny = TRUE;
      }
   }
   return fHadAny;
}

static VOID
ITEM_GrantPoisonWard(
   WORD wPlayerRole,
   WORD wTurns,
   WORD wBonus,
   WORD wImmuneMaxLvl
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES || wTurns == 0)
   {
      return;
   }
   if (wTurns > g_ItemRuntime.wPoisonWardTurns[wPlayerRole])
   {
      g_ItemRuntime.wPoisonWardTurns[wPlayerRole] = wTurns;
   }
   if (wBonus > g_ItemRuntime.wPoisonWardBonus[wPlayerRole])
   {
      g_ItemRuntime.wPoisonWardBonus[wPlayerRole] = wBonus;
   }
   if (wImmuneMaxLvl > g_ItemRuntime.wPoisonImmuneMaxLvl[wPlayerRole])
   {
      g_ItemRuntime.wPoisonImmuneMaxLvl[wPlayerRole] = wImmuneMaxLvl;
   }
}

static VOID
ITEM_GrantCtrlImmune(
   WORD wPlayerRole,
   WORD wTurns
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES || wTurns == 0)
   {
      return;
   }
   if (wTurns > g_ItemRuntime.wCtrlImmuneTurns[wPlayerRole])
   {
      g_ItemRuntime.wCtrlImmuneTurns[wPlayerRole] = wTurns;
   }
}

static INT
ITEM_CalcMixedHeal(
   WORD  wMaxStat,
   SHORT sBase,
   SHORT sPct
)
{
   INT iAmt = (INT)sBase + ((INT)wMaxStat * (INT)sPct + 50) / 100;
   return (iAmt < 0) ? 0 : iAmt;
}

static WORD
ITEM_CalcReviveShield(
   WORD wPlayerRole,
   WORD wBaseShield
)
{
   WORD wDef = PAL_GetPlayerDefense(wPlayerRole);
   INT iScaled = (wBaseShield <= 60)
      ? (INT)(wDef * 0.60f + 0.5f)
      : (INT)(wDef * 1.00f + 0.5f);
   if (iScaled < (INT)wBaseShield)
   {
      iScaled = (INT)wBaseShield;
   }
   return (WORD)iScaled;
}

static BOOL
ITEM_ApplySingleTargetEffect(
   const ITEMSPEC *s,
   WORD            wTargetRole,
   BOOL            fInBattle
)
{
   WORD wMaxHP, wMaxMP, wCurHP, wCurMP;
   INT iHealHP, iHealMP;
   BOOL fDidSomething = FALSE;

   if (s == NULL || gpGlobals == NULL || wTargetRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }

   wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole];
   wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wTargetRole];
   wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wTargetRole];
   wCurMP = gpGlobals->g.PlayerRoles.rgwMP[wTargetRole];

   switch (s->effectKind)
   {
   case kItemEffHealHP:
      if (wCurHP == 0 || (!fInBattle && wCurHP >= wMaxHP))
      {
         return FALSE;
      }
      iHealHP = ITEM_CalcMixedHeal(wMaxHP, s->sBaseHP, s->sPctHP);
      PAL_IncreaseHPMP(wTargetRole, (SHORT)ITEM_ClampInt(iHealHP, 0, 30000), 0);
      return TRUE;

   case kItemEffFullHP:
      if (wCurHP == 0 || (!fInBattle && wCurHP >= wMaxHP))
      {
         return FALSE;
      }
      PAL_IncreaseHPMP(wTargetRole, (SHORT)ITEM_ClampInt((INT)wMaxHP, 0, 30000), 0);
      return TRUE;

   case kItemEffNineYinHeal:
      if (wCurHP == 0 || !ITEM_IsPlayerPoisonedAny(wTargetRole))
      {
         return FALSE;
      }
      PAL_CurePoisonByLevel(wTargetRole, 98);
      PAL_IncreaseHPMP(wTargetRole, (SHORT)ITEM_ClampInt((INT)wMaxHP, 0, 30000), 0);
      return TRUE;

   case kItemEffRestoreMP:
      if (wCurHP == 0 || (!fInBattle && wCurMP >= wMaxMP))
      {
         return FALSE;
      }
      iHealMP = ITEM_CalcMixedHeal(wMaxMP, s->sBaseMP, s->sPctMP);
      PAL_IncreaseHPMP(wTargetRole, 0, (SHORT)ITEM_ClampInt(iHealMP, 0, 30000));
      return TRUE;

   case kItemEffRestoreSP:
      if (!fInBattle || wCurHP == 0)
      {
         return FALSE;
      }
      PAL_SkillAddPlayerSP(wTargetRole, s->sSP);
      return TRUE;

   case kItemEffFoodHPSP:
      if (wCurHP == 0)
      {
         return FALSE;
      }
      if (!fInBattle)
      {
         BOOL fCured = FALSE;
         if (s->wCureSpecificPoison != 0)
         {
            fCured = ITEM_CureSpecificPoison(wTargetRole, s->wCureSpecificPoison);
         }
         if (wCurHP >= wMaxHP && !fCured)
         {
            return FALSE;
         }
      }
      else if (s->wCureSpecificPoison != 0)
      {
         ITEM_CureSpecificPoison(wTargetRole, s->wCureSpecificPoison);
      }
      iHealHP = ITEM_CalcMixedHeal(wMaxHP, s->sBaseHP, s->sPctHP);
      if (iHealHP > 0)
      {
         PAL_IncreaseHPMP(wTargetRole, (SHORT)ITEM_ClampInt(iHealHP, 0, 30000), 0);
      }
      if (fInBattle && s->sSP > 0)
      {
         PAL_SkillAddPlayerSP(wTargetRole, s->sSP);
      }
      return TRUE;

   case kItemEffGrantShield:
      if (!fInBattle || wCurHP == 0)
      {
         return FALSE;
      }
      PAL_SkillGrantPlayerShield(wTargetRole, s->wShieldAmount, s->wShieldTurns);
      return TRUE;

   case kItemEffDualHPMP:
      if (wCurHP == 0 || (!fInBattle && wCurHP >= wMaxHP && wCurMP >= wMaxMP))
      {
         return FALSE;
      }
      iHealHP = ITEM_CalcMixedHeal(wMaxHP, s->sBaseHP, s->sPctHP);
      iHealMP = ITEM_CalcMixedHeal(wMaxMP, s->sBaseMP, s->sPctMP);
      PAL_IncreaseHPMP(wTargetRole,
         (SHORT)ITEM_ClampInt(iHealHP, 0, 30000),
         (SHORT)ITEM_ClampInt(iHealMP, 0, 30000));
      return TRUE;

   case kItemEffRevive:
      if (wCurHP > 0)
      {
         return FALSE; // Dead targets only; alive fails without consuming
      }
      iHealHP = ITEM_CalcMixedHeal(wMaxHP, 0, s->sPctHP);
      if (iHealHP < 1) iHealHP = 1;
      if (iHealHP > (INT)wMaxHP) iHealHP = (INT)wMaxHP;
      gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] = (WORD)iHealHP;

      if (s->sPctMP > 0)
      {
         iHealMP = ITEM_CalcMixedHeal(wMaxMP, 0, s->sPctMP);
         gpGlobals->g.PlayerRoles.rgwMP[wTargetRole] = ITEM_ClampAddStat(wCurMP, iHealMP, wMaxMP);
      }
      PAL_CurePoisonByLevel(wTargetRole, 3);
      {
         INT x;
         for (x = 0; x < kStatusAll; x++)
         {
            PAL_RemovePlayerStatus(wTargetRole, (WORD)x);
         }
      }
      if (fInBattle)
      {
         if (s->sSP > 0)
         {
            PAL_SkillAddPlayerSP(wTargetRole, s->sSP);
         }
         if (s->wShieldTurns > 0)
         {
            WORD wSh = ITEM_CalcReviveShield(wTargetRole, s->wShieldAmount);
            PAL_SkillGrantPlayerShield(wTargetRole, wSh, s->wShieldTurns);
         }
      }
      return TRUE;

   case kItemEffCurePoison:
      if (wCurHP == 0)
      {
         return FALSE;
      }
      if (!fInBattle)
      {
         BOOL fNeedHeal = (s->sPctHP > 0 && wCurHP < wMaxHP);
         BOOL fPoisoned = ITEM_IsPlayerPoisonedAny(wTargetRole);
         if (!fNeedHeal && !fPoisoned)
         {
            return FALSE;
         }
      }
      if (s->wCurePoisonMaxLvl > 0)
      {
         PAL_CurePoisonByLevel(wTargetRole, s->wCurePoisonMaxLvl);
      }
      if (s->sPctHP > 0)
      {
         iHealHP = ITEM_CalcMixedHeal(wMaxHP, 0, s->sPctHP);
         PAL_IncreaseHPMP(wTargetRole, (SHORT)ITEM_ClampInt(iHealHP, 0, 30000), 0);
      }
      if (fInBattle)
      {
         if (s->sSP > 0)
         {
            PAL_SkillAddPlayerSP(wTargetRole, s->sSP);
         }
         ITEM_GrantPoisonWard(wTargetRole, s->wPoisonWardTurns, s->wPoisonWardBonus, s->wPoisonImmuneMaxLvl);
      }
      return TRUE;

   case kItemEffCureControl:
      if (!fInBattle || wCurHP == 0)
      {
         return FALSE;
      }
      ITEM_CureControlStatuses(wTargetRole);
      ITEM_GrantCtrlImmune(wTargetRole, s->wCtrlImmuneTurns);
      return TRUE;

   case kItemEffPurifyAll:
      if (wCurHP == 0)
      {
         return FALSE;
      }
      if (ITEM_IsPlayerPoisonedAny(wTargetRole))
      {
         fDidSomething = TRUE;
      }
      PAL_CurePoisonByLevel(wTargetRole, s->wCurePoisonMaxLvl);
      if (ITEM_CureControlStatuses(wTargetRole))
      {
         fDidSomething = TRUE;
      }
      if (fInBattle)
      {
         ITEM_GrantPoisonWard(wTargetRole, s->wPoisonWardTurns, s->wPoisonWardBonus, s->wPoisonImmuneMaxLvl);
         ITEM_GrantCtrlImmune(wTargetRole, s->wCtrlImmuneTurns);
         fDidSomething = TRUE;
      }
      return fDidSomething;

   case kItemEffPermStat:
   {
      WORD wCap = PAL_SkillRedesignEnabled() ? 9999 : 999;
      switch (s->permStat)
      {
      case kPermStatMaxHP:
      {
         WORD wEffCap;
         PAL_EquipStripMaxHPMPForSave();
         wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole];
         wEffCap = (wMaxHP > wCap) ? wMaxHP : wCap;
         gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole] =
            ITEM_ClampAddStat(wMaxHP, s->sPermDelta, wEffCap);
         PAL_EquipRestoreMaxHPMPAfterSave();
         if (gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] > 0)
         {
            gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] =
               ITEM_ClampAddStat(wCurHP, s->sPermDelta, gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole]);
         }
         return TRUE;
      }
      case kPermStatMaxMP:
      {
         WORD wEffCap;
         PAL_EquipStripMaxHPMPForSave();
         wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wTargetRole];
         wEffCap = (wMaxMP > wCap) ? wMaxMP : wCap;
         gpGlobals->g.PlayerRoles.rgwMaxMP[wTargetRole] =
            ITEM_ClampAddStat(wMaxMP, s->sPermDelta, wEffCap);
         PAL_EquipRestoreMaxHPMPAfterSave();
         if (gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] > 0)
         {
            gpGlobals->g.PlayerRoles.rgwMP[wTargetRole] =
               ITEM_ClampAddStat(wCurMP, s->sPermDelta, gpGlobals->g.PlayerRoles.rgwMaxMP[wTargetRole]);
         }
         return TRUE;
      }
      case kPermStatAttack:
      {
         WORD wCur = gpGlobals->g.PlayerRoles.rgwAttackStrength[wTargetRole];
         WORD wEffCap = (wCur > wCap) ? wCur : wCap;
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wTargetRole] =
            ITEM_ClampAddStat(wCur, s->sPermDelta, wEffCap);
         return TRUE;
      }
      case kPermStatMagic:
      {
         WORD wCur = gpGlobals->g.PlayerRoles.rgwMagicStrength[wTargetRole];
         WORD wEffCap = (wCur > wCap) ? wCur : wCap;
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wTargetRole] =
            ITEM_ClampAddStat(wCur, s->sPermDelta, wEffCap);
         return TRUE;
      }
      case kPermStatDefense:
      {
         WORD wCur = gpGlobals->g.PlayerRoles.rgwDefense[wTargetRole];
         WORD wEffCap = (wCur > wCap) ? wCur : wCap;
         gpGlobals->g.PlayerRoles.rgwDefense[wTargetRole] =
            ITEM_ClampAddStat(wCur, s->sPermDelta, wEffCap);
         return TRUE;
      }
      case kPermStatDexterity:
      {
         WORD wCur = gpGlobals->g.PlayerRoles.rgwDexterity[wTargetRole];
         WORD wEffCap = (wCur > wCap) ? wCur : wCap;
         gpGlobals->g.PlayerRoles.rgwDexterity[wTargetRole] =
            ITEM_ClampAddStat(wCur, s->sPermDelta, wEffCap);
         return TRUE;
      }
      case kPermStatFleeRate:
      {
         WORD wCur = gpGlobals->g.PlayerRoles.rgwFleeRate[wTargetRole];
         WORD wEffCap = (wCur > wCap) ? wCur : wCap;
         gpGlobals->g.PlayerRoles.rgwFleeRate[wTargetRole] =
            ITEM_ClampAddStat(wCur, s->sPermDelta, wEffCap);
         return TRUE;
      }
      default:
         return FALSE;
      }
   }

   default:
      return FALSE;
   }
}

BOOL
PAL_ItemTryUseInBattle(
   WORD            wItemID,
   WORD            wUserPlayerIndex,
   SHORT           sTargetPartyIndex,
   BOOL           *pfConsumed
)
{
   const ITEMSPEC *s;
   BOOL fSucceeded = FALSE;
   INT i;

   (void)wUserPlayerIndex;

   if (pfConsumed != NULL)
   {
      *pfConsumed = FALSE;
   }

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return FALSE;
   }

   s = PAL_ItemFindSpec(wItemID);
   if (s == NULL || s->effectKind == kItemEffNone)
   {
      return FALSE;
   }

   if (s->fOverworldOnly)
   {
      return TRUE; // Handled as unusable in battle; not consumed
   }

   if (s->fApplyToAll || sTargetPartyIndex == -1)
   {
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
      {
         WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
         if (ITEM_ApplySingleTargetEffect(s, wRole, TRUE))
         {
            fSucceeded = TRUE;
         }
      }
   }
   else if (sTargetPartyIndex >= 0 && sTargetPartyIndex <= gpGlobals->wMaxPartyMemberIndex)
   {
      WORD wRole = gpGlobals->rgParty[sTargetPartyIndex].wPlayerRole;
      fSucceeded = ITEM_ApplySingleTargetEffect(s, wRole, TRUE);
   }

   if (pfConsumed != NULL)
   {
      *pfConsumed = fSucceeded && (gpGlobals->g.rgObject[wItemID].item.wFlags & kItemFlagConsuming);
   }
   return TRUE;
}

BOOL
PAL_ItemTryUseOutOfBattle(
   WORD            wItemID,
   WORD            wTargetRole,
   BOOL           *pfSucceeded
)
{
   const ITEMSPEC *s;
   BOOL fSucceeded = FALSE;
   INT i;

   if (pfSucceeded != NULL)
   {
      *pfSucceeded = FALSE;
   }

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return FALSE;
   }

   s = PAL_ItemFindSpec(wItemID);
   if (s == NULL || s->effectKind == kItemEffNone)
   {
      return FALSE;
   }

   if (s->effectKind == kItemEffTenMileGather)
   {
      gpGlobals->wChasespeedChangeCycles = 900;
      gpGlobals->wChaseRange = 3;
      PAL_ItemActivateTenMileGather();
      if (pfSucceeded != NULL)
      {
         *pfSucceeded = TRUE;
      }
      return TRUE;
   }

   if (s->fBattleOnly)
   {
      if (pfSucceeded != NULL)
      {
         *pfSucceeded = FALSE;
      }
      return TRUE;
   }

   if (s->fApplyToAll || wTargetRole == 0xFFFF)
   {
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
      {
         WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
         if (ITEM_ApplySingleTargetEffect(s, wRole, FALSE))
         {
            fSucceeded = TRUE;
         }
      }
   }
   else
   {
      fSucceeded = ITEM_ApplySingleTargetEffect(s, wTargetRole, FALSE);
   }

   if (pfSucceeded != NULL)
   {
      *pfSucceeded = fSucceeded;
   }
   return TRUE;
}

VOID
PAL_ItemBattleStart(
   VOID
)
{
   memset(g_ItemRuntime.wPoisonWardTurns, 0, sizeof(g_ItemRuntime.wPoisonWardTurns));
   memset(g_ItemRuntime.wPoisonWardBonus, 0, sizeof(g_ItemRuntime.wPoisonWardBonus));
   memset(g_ItemRuntime.wPoisonImmuneMaxLvl, 0, sizeof(g_ItemRuntime.wPoisonImmuneMaxLvl));
   memset(g_ItemRuntime.wCtrlImmuneTurns, 0, sizeof(g_ItemRuntime.wCtrlImmuneTurns));
   memset(g_rgKilledEnemies, 0, sizeof(g_rgKilledEnemies));
   memset(g_rgSlotInitMaxHP, 0, sizeof(g_rgSlotInitMaxHP));
   g_iKilledCount = 0;
}

VOID
PAL_ItemSetBattleSlotMaxHP(
   INT             iSlot,
   WORD            wMaxHP
)
{
   if (iSlot >= 0 && iSlot < MAX_ENEMIES_IN_TEAM)
   {
      g_rgSlotInitMaxHP[iSlot] = wMaxHP;
   }
}

WORD
PAL_ItemGetBattleSlotMaxHP(
   INT             iSlot,
   WORD            wEnemyObjID
)
{
   if (iSlot >= 0 && iSlot < MAX_ENEMIES_IN_TEAM && g_rgSlotInitMaxHP[iSlot] > 0)
   {
      return g_rgSlotInitMaxHP[iSlot];
   }
   if (gpGlobals != NULL && wEnemyObjID > 0 && wEnemyObjID < MAX_OBJECTS && gpGlobals->g.lprgEnemy != NULL)
   {
      WORD wEid = gpGlobals->g.rgObject[wEnemyObjID].enemy.wEnemyID;
      if (wEid < (WORD)gpGlobals->g.nEnemy)
      {
         return gpGlobals->g.lprgEnemy[wEid].wHealth;
      }
   }
   return 0;
}

VOID
PAL_ItemTickPlayerTurnEnd(
   WORD            wPlayerRole
)
{
   if (!PAL_SkillRedesignEnabled() || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return;
   }

   if (g_ItemRuntime.wPoisonWardTurns[wPlayerRole] > 0)
   {
      g_ItemRuntime.wPoisonWardTurns[wPlayerRole]--;
      if (g_ItemRuntime.wPoisonWardTurns[wPlayerRole] == 0)
      {
         g_ItemRuntime.wPoisonWardBonus[wPlayerRole] = 0;
         g_ItemRuntime.wPoisonImmuneMaxLvl[wPlayerRole] = 0;
      }
   }

   if (g_ItemRuntime.wCtrlImmuneTurns[wPlayerRole] > 0)
   {
      g_ItemRuntime.wCtrlImmuneTurns[wPlayerRole]--;
   }
}

WORD
PAL_ItemGetPoisonWardBonus(
   WORD            wPlayerRole
)
{
   if (!PAL_SkillRedesignEnabled() || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return 0;
   }
   if (g_ItemRuntime.wPoisonWardTurns[wPlayerRole] == 0)
   {
      return 0;
   }
   return g_ItemRuntime.wPoisonWardBonus[wPlayerRole];
}

BOOL
PAL_ItemIsImmuneToPoison(
   WORD            wPlayerRole,
   WORD            wPoisonID
)
{
   WORD wLvl;
   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (g_ItemRuntime.wPoisonWardTurns[wPlayerRole] == 0 ||
       g_ItemRuntime.wPoisonImmuneMaxLvl[wPlayerRole] == 0)
   {
      return FALSE;
   }
   if (wPoisonID == 0 || wPoisonID >= MAX_OBJECTS)
   {
      return FALSE;
   }
   wLvl = gpGlobals->g.rgObject[wPoisonID].poison.wPoisonLevel;
   return (wLvl <= g_ItemRuntime.wPoisonImmuneMaxLvl[wPlayerRole]);
}

BOOL
PAL_ItemIsImmuneToStatus(
   WORD            wPlayerRole,
   WORD            wStatusID
)
{
   if (!PAL_SkillRedesignEnabled() || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (g_ItemRuntime.wCtrlImmuneTurns[wPlayerRole] == 0)
   {
      return FALSE;
   }
   switch (wStatusID)
   {
   case kStatusConfused:
   case kStatusSleep:
   case kStatusSilence:
#ifdef PAL_CLASSIC
   case kStatusParalyzed:
#else
   case kStatusSlow:
#endif
      return TRUE;
   default:
      return FALSE;
   }
}

VOID
PAL_ItemActivateTenMileGather(
   VOID
)
{
   if (PAL_SkillRedesignEnabled())
   {
      g_ItemRuntime.fTenMileGatherActive = TRUE;
   }
}

VOID
PAL_ItemClearTenMileGather(
   VOID
)
{
   g_ItemRuntime.fTenMileGatherActive = FALSE;
}

BOOL
PAL_ItemIsTenMileGatherActive(
   VOID
)
{
   return PAL_SkillRedesignEnabled() && g_ItemRuntime.fTenMileGatherActive;
}

// ============================================================================
// Economy & Loot: Steal Overrides (docs/economy_loot_redesign.md Section 5)
// ============================================================================

typedef struct tagENEMYSTEALOVERRIDE
{
   WORD wEnemyObjID;
   WORD wStealItem;
   WORD nStealItem;
} ENEMYSTEALOVERRIDE;

static const ENEMYSTEALOVERRIDE g_rgEnemyStealOverrides[] = {
   // [74] 银杏子 (MaxHP +5)
   { 509, 74, 1 }, // 尖头树妖 (Lv33 / 900 HP · 神木林)
   { 507, 74, 1 }, // 半人树妖 (Lv32 / 800 HP · 神木林)
   { 484, 74, 1 }, // 食人兽   (Lv40 / 2200 HP · 无底深渊)
   // [73] 玉菩提 (MaxMP +5)
   { 512, 73, 1 }, // 黑衣道众 (Lv30 / 1400 HP · 锁妖塔)
   { 523, 73, 1 }, // 黑苗祭司 (Lv50 / 4500 HP · 皇宫)
   // [114] 八仙石 (武术 +2)
   { 532, 114, 1 }, // 土蛟龙   (Lv21 / 1250 HP · 保留)
   { 440, 114, 1 }, // 刑天     (Lv22 / 880 HP · 锁妖塔)
   { 438, 114, 1 }, // 魔兽武士 (Lv44 / 4000 HP · 深渊)
   { 511, 114, 1 }, // 铁棍魔兵 (Lv42 / 3100 HP · 深渊)
   // [112] 试炼果 (灵力 +2)
   { 521, 112, 1 }, // 雷龙     (Lv33 / 1100 HP · 试炼窟/神木林)
   { 531, 112, 1 }, // 火蛟龙   (Lv36 / 1750 HP · 火麒麟洞)
   { 461, 112, 1 }, // 蛟龙     (Lv44 / 2250 HP · 深渊)
   // [113] 女娲石 (防御 +2)
   { 413, 113, 1 }, // 石鬼头   (Lv33 / 936 HP · 保留)
   { 429, 113, 1 }, // 傻仔龟   (Lv37 / 1886 HP · 水下高防)
   { 536, 113, 1 }, // 土蜘蛛   (Lv40 / 3050 HP · 试炼窟)
   { 528, 113, 1 }, // 巫王侍卫 (Lv50 / 4450 HP · 皇宫重甲)
   // [132] 雪蛤蟆 (身法 +2)
   { 420, 132, 1 }, // 跳跳蛙   (Lv26 / 780 HP · 神木林)
   { 533, 132, 1 }, // 黑凤凰   (Lv33 / 1400 HP · 神木林/火洞)
   { 510, 132, 1 }, // 尖嘴魔兵 (Lv40 / 2480 HP · 深渊)
   // [72] 舍利子 (吉运 +2)
   { 444, 72, 1 },  // 醉罗汉   (Lv24 / 540 HP · 锁妖塔)
   { 437, 72, 1 },  // 海螺女   (Lv35 / 1930 HP · 深层灵魅)
   { 522, 72, 1 },  // 黑巫师   (Lv46 / 2400 HP · 皇宫)
   { 524, 72, 2 },  // 智修大师 (原 x9 压回 x2 防白嫖)

   // Boss 专属高光偷窃（非可刷新小怪）
   { 487, 62, 1 },  // 赤鬼王   -> 圣灵符
   { 500, 149, 1 }, // 金蟾鬼母 -> 赤血蚕
   { 501, 62, 1 },  // 盖罗娇   -> 圣灵符
   { 498, 64, 1 },  // 玄蛛精   -> 净衣符
   { 518, 145, 1 }, // 天鬼皇   -> 灵蛊
   { 464, 149, 1 }, // 金翅凤凰 -> 赤血蚕
   { 463, 149, 1 }, // 火麒麟   -> 赤血蚕
   { 468, 62, 1 },  // 蛇妖男   -> 圣灵符
   { 478, 64, 1 },  // 鬼将军   -> 净衣符
   { 479, 145, 1 }, // 石长老   -> 灵蛊
   { 480, 149, 1 }, // 林天南   -> 赤血蚕
   { 483, 145, 1 }, // 剧情强敌 -> 灵蛊
   { 494, 145, 1 }, // 剑老头   -> 灵蛊
   { 497, 64, 1 },  // 剧情Boss -> 净衣符
   { 519, 150, 1 }, // 镇狱明王 -> 金蚕王 (限时一次性Boss)
   { 546, 150, 1 }, // 拜月教主 -> 金蚕王 (终局Boss)
   { 574, 149, 1 }, // 复活水魔兽 -> 赤血蚕
   { 575, 150, 1 }, // 狂怒拜月 -> 金蚕王
   { 576, 150, 1 }  // 合体水魔兽 -> 金蚕王
};

static BOOL
ITEM_IsBossOrSpecialNoFillEnemy(
   WORD wEnemyObjID
)
{
   switch (wEnemyObjID)
   {
   case 463: case 464: case 468: case 478: case 479:
   case 480: case 483: case 487: case 494: case 497:
   case 498: case 500: case 501: case 518: case 519:
   case 524: case 546: case 574: case 575: case 576:
      return TRUE;
   default:
      return FALSE;
   }
}

BYTE
PAL_EnemyGetFlags(
   WORD            wEnemyObjID
)
{
   LPCWSTR pszName;

   if (ITEM_IsBossOrSpecialNoFillEnemy(wEnemyObjID))
   {
      return ENEMY_FLAG_BOSS;
   }

   if (PAL_StoryRedesignEnabled() && g_StoryBattle.iActiveHall >= 0 && g_StoryBattle.iActiveHall < kHallCount)
   {
      const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);
      if (pDef != NULL && (wEnemyObjID == pDef->wMasterObjectID || wEnemyObjID == pDef->wBeastObjectID))
      {
         return ENEMY_FLAG_BOSS;
      }
   }

   if (wEnemyObjID != 0 && gpGlobals != NULL)
   {
      pszName = PAL_GetWord(wEnemyObjID);
      if (pszName != NULL &&
          (wcsstr(pszName, L"拜月") != NULL ||
           wcsstr(pszName, L"水魔兽") != NULL ||
           wcsstr(pszName, L"水魔獸") != NULL ||
           wcsstr(pszName, L"地魔兽") != NULL ||
           wcsstr(pszName, L"地魔獸") != NULL ||
           wcsstr(pszName, L"镇狱明王") != NULL ||
           wcsstr(pszName, L"鎮獄明王") != NULL ||
           wcsstr(pszName, L"天鬼皇") != NULL ||
           wcsstr(pszName, L"赤鬼王") != NULL))
      {
         return ENEMY_FLAG_BOSS;
      }
   }

   return 0;
}

BOOL
PAL_EnemyIsBossByObjID(
   WORD            wEnemyObjID
)
{
   return (PAL_EnemyGetFlags(wEnemyObjID) & ENEMY_FLAG_BOSS) != 0;
}

VOID
PAL_ItemApplyBattleEnemyOverride(
   WORD            wEnemyObjID,
   ENEMY          *pEnemy
)
{
   INT i;
   BOOL fIsBoss;

   if (!PAL_SkillRedesignEnabled() || pEnemy == NULL || wEnemyObjID == 0)
   {
      return;
   }

   if (PAL_StoryRedesignEnabled() && g_StoryBattle.iActiveHall >= 0 && g_StoryBattle.iActiveHall < kHallCount)
   {
      static const WORD c_rgHallMasterSteal[kHallCount] = { 149, 64, 145, 149, 62 };
      const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)g_StoryBattle.iActiveHall);
      if (pDef != NULL)
      {
         if (wEnemyObjID == pDef->wMasterObjectID)
         {
            pEnemy->wStealItem = c_rgHallMasterSteal[g_StoryBattle.iActiveHall];
            pEnemy->nStealItem = 1;
            return;
         }
         if (wEnemyObjID == pDef->wBeastObjectID)
         {
            // Hall companion beasts do not inherit regular mob perm-pill or junk overrides
            if (pEnemy->wStealItem == 150)
            {
               pEnemy->wStealItem = 149;
               pEnemy->nStealItem = 1;
            }
            return;
         }
      }
   }

   for (i = 0; i < (INT)(sizeof(g_rgEnemyStealOverrides) / sizeof(g_rgEnemyStealOverrides[0])); i++)
   {
      if (g_rgEnemyStealOverrides[i].wEnemyObjID == wEnemyObjID)
      {
         pEnemy->wStealItem = g_rgEnemyStealOverrides[i].wStealItem;
         pEnemy->nStealItem = g_rgEnemyStealOverrides[i].nStealItem;
         return;
      }
   }

   fIsBoss = PAL_EnemyIsBossByObjID(wEnemyObjID);

   // Hard guard: regular mobs must never carry 金蚕王 [150]
   if (pEnemy->wStealItem == 150 && !fIsBoss)
   {
      pEnemy->wStealItem = 149;
      pEnemy->nStealItem = 1;
      return;
   }

   // Fill previously empty-handed regular mobs with stage-appropriate consumables or cash
   if (pEnemy->nStealItem == 0 && !fIsBoss)
   {
      if (pEnemy->wLevel >= 36)
      {
         pEnemy->wStealItem = (wEnemyObjID & 1) ? 94 : 103; // 腌肉 / 紫菁玉蓉膏
         pEnemy->nStealItem = 1;
      }
      else if (pEnemy->wLevel >= 24)
      {
         pEnemy->wStealItem = (wEnemyObjID & 1) ? 86 : 101; // 酒 / 金创药
         pEnemy->nStealItem = 1;
      }
      else if (pEnemy->wLevel >= 12)
      {
         pEnemy->wStealItem = (wEnemyObjID & 1) ? 78 : 100; // 茶叶蛋 / 行军丹
         pEnemy->nStealItem = 1;
      }
      else
      {
         pEnemy->wStealItem = 0; // Cash
         pEnemy->nStealItem = (WORD)(60 + pEnemy->wLevel * 20);
      }
   }
}

INT
PAL_ItemCalcStealChancePct(
   WORD            wPlayerRole,
   WORD            wStealItemID
)
{
   WORD wDex = 0, wLuck = 0;
   INT iBonus;
   INT iBase;

   if (gpGlobals != NULL && wPlayerRole < MAX_PLAYER_ROLES)
   {
      wDex = PAL_GetPlayerDexterity(wPlayerRole);
      wLuck = PAL_GetPlayerFleeRate(wPlayerRole);
   }

   iBonus = ITEM_ClampInt(((INT)wDex + (INT)wLuck) / 20, 0, 20);
   iBase = ITEM_IsHighValueStealOrDropItem(wStealItemID) ? 40 : 65;
   return iBase + iBonus; // 40..60% for permanent stats / rare items; 65..85% for standard items
}

BOOL
PAL_ItemShouldSuppressVanillaBattleEndScript(
   WORD            wEnemyObjID
)
{
   if (!PAL_SkillRedesignEnabled())
   {
      return FALSE;
   }

   // 6 cancelled 傀儡虫 mission beasts: replace guaranteed 傀儡虫 with redesigned high-tier drops
   switch (wEnemyObjID)
   {
   case 465: // 金蟾
   case 490: // 五毒巨蝎
   case 492: // 五毒蜈蚣
   case 498: // 黑蜘蛛精 / 玄蛛精
   case 536: // 土蜘蛛
   case 550: // 紫九头蛇
      return TRUE;
   default:
      return FALSE;
   }
}

VOID
PAL_ItemRecordKilledEnemy(
   WORD            wEnemyObjID,
   WORD            wLevel,
   WORD            wMaxHP,
   BOOL            fPreservedVanillaDrop,
   BOOL            fIsBoss
)
{
   if (!PAL_SkillRedesignEnabled() || wEnemyObjID == 0 || g_iKilledCount >= ITEM_MAX_KILLS_PER_BATTLE)
   {
      return;
   }

   g_rgKilledEnemies[g_iKilledCount].wEnemyObjID = wEnemyObjID;
   g_rgKilledEnemies[g_iKilledCount].wLevel = wLevel;
   g_rgKilledEnemies[g_iKilledCount].wMaxHP = wMaxHP;
   g_rgKilledEnemies[g_iKilledCount].fPreservedVanillaDrop = fPreservedVanillaDrop;
   g_rgKilledEnemies[g_iKilledCount].fIsBoss = fIsBoss;
   g_iKilledCount++;
}

static BOOL
ITEM_IsFormerPuppetMonster(
   WORD wEnemyObjID
)
{
   return PAL_ItemShouldSuppressVanillaBattleEndScript(wEnemyObjID);
}

static WORD
ITEM_PickStageStandardDrop(
   WORD wLevel,
   INT  iSeed
)
{
   static const WORD c_rgS12[] = { 99, 100, 104, 106, 80, 78, 86, 88, 61, 63 };
   static const WORD c_rgS3[]  = { 101, 107, 93, 89, ITEM_ID_ZHENYUANFU, 91 };
   static const WORD c_rgS4[]  = { 102, 103, 108, 109, 94, ITEM_ID_JINGANGFU_4, 278 };

   if (wLevel >= 36)
   {
      return c_rgS4[iSeed % (INT)(sizeof(c_rgS4) / sizeof(c_rgS4[0]))];
   }
   if (wLevel >= 22)
   {
      return c_rgS3[iSeed % (INT)(sizeof(c_rgS3) / sizeof(c_rgS3[0]))];
   }
   return c_rgS12[iSeed % (INT)(sizeof(c_rgS12) / sizeof(c_rgS12[0]))];
}

static WORD
ITEM_PickStageEliteDrop(
   WORD wLevel,
   INT  iSeed
)
{
   static const WORD c_rgEliteLow[]  = { 131, 63, 89, 86 };
   static const WORD c_rgEliteHigh[] = { 110, ITEM_ID_ZHENYUANFU, ITEM_ID_JINGANGFU_4, 278, 131 };

   if (wLevel >= 30)
   {
      return c_rgEliteHigh[iSeed % (INT)(sizeof(c_rgEliteHigh) / sizeof(c_rgEliteHigh[0]))];
   }
   return c_rgEliteLow[iSeed % (INT)(sizeof(c_rgEliteLow) / sizeof(c_rgEliteLow[0]))];
}

static WORD
ITEM_PickBossRareDrop(
   WORD wEnemyObjID,
   INT  iSeed
)
{
   static const WORD c_rgRare[] = { 62, 145, 64, 149, 112, 114, 132 };
   return c_rgRare[((INT)wEnemyObjID + iSeed) % (INT)(sizeof(c_rgRare) / sizeof(c_rgRare[0]))];
}

static WORD
ITEM_PickRegionPermStat(
   WORD wLevel,
   INT  iSeed
)
{
   static const WORD c_rgPermEarly[] = { 74, 73, 114, 113 };       // 银杏子/玉菩提/八仙石/女娲石
   static const WORD c_rgPermLate[]  = { 112, 132, 72, 114, 113 }; // 试炼果/雪蛤蟆/舍利子/八仙石/女娲石
   if (wLevel >= 30)
   {
      return c_rgPermLate[iSeed % (INT)(sizeof(c_rgPermLate) / sizeof(c_rgPermLate[0]))];
   }
   return c_rgPermEarly[iSeed % (INT)(sizeof(c_rgPermEarly) / sizeof(c_rgPermEarly[0]))];
}

VOID
PAL_ItemRollPostBattleDrops(
   WORD           *pwOutItems,
   INT            *piOutCount,
   INT             iMaxOut,
   INT             iFixedRoll
)
{
   INT i;
   INT nOut = 0;

   if (piOutCount != NULL)
   {
      *piOutCount = 0;
   }

   if (!PAL_SkillRedesignEnabled() || pwOutItems == NULL || iMaxOut <= 0)
   {
      return;
   }

   for (i = 0; i < g_iKilledCount && nOut < iMaxOut; i++)
   {
      const ITEMKILLEDENEMY *k = &g_rgKilledEnemies[i];
      INT roll = (iFixedRoll >= 0) ? iFixedRoll : (INT)RandomLong(0, 99);
      INT seed = (INT)k->wEnemyObjID + i + ((iFixedRoll >= 0) ? iFixedRoll : (INT)RandomLong(0, 99));

      if (k->fPreservedVanillaDrop && !k->fIsBoss)
      {
         continue;
      }

      if (k->fIsBoss)
      {
         pwOutItems[nOut++] = ITEM_PickBossRareDrop(k->wEnemyObjID, seed);
      }
      else if (ITEM_IsFormerPuppetMonster(k->wEnemyObjID))
      {
         static const WORD c_rgFormerPuppet[] = { 110, 103, 278, 131, 108 };
         if (roll < 40)
         {
            pwOutItems[nOut++] = c_rgFormerPuppet[seed % (INT)(sizeof(c_rgFormerPuppet) / sizeof(c_rgFormerPuppet[0]))];
         }
      }
      else if (k->wLevel >= 20 && k->wMaxHP >= 700)
      {
         if (roll < 35)
         {
            pwOutItems[nOut++] = ITEM_PickStageEliteDrop(k->wLevel, seed);
         }
         if (nOut < iMaxOut)
         {
            INT permRoll = (iFixedRoll >= 0) ? iFixedRoll : (INT)RandomLong(0, 99);
            if (permRoll < 4)
            {
               pwOutItems[nOut++] = ITEM_PickRegionPermStat(k->wLevel, seed);
            }
         }
      }
      else
      {
         if (roll < 20)
         {
            pwOutItems[nOut++] = ITEM_PickStageStandardDrop(k->wLevel, seed);
         }
      }
   }

   if (piOutCount != NULL)
   {
      *piOutCount = nOut;
   }
}

static INT
ITEM_GetDungeonChestStage(
   WORD wScene
)
{
   if (gConfig.fIsWIN95)
   {
      if ((wScene >= 165 && wScene <= 173) ||
          (wScene >= 185 && wScene <= 187) ||
          (wScene >= 201 && wScene <= 202) ||
          (wScene >= 217 && wScene <= 221))
      {
         return 3;
      }
      if (wScene == 214 ||
          (wScene >= 223 && wScene <= 227) ||
          (wScene >= 280 && wScene <= 295))
      {
         return 4;
      }
      return 0;
   }

   if ((wScene >= 162 && wScene <= 170) ||
       (wScene >= 185 && wScene <= 186) ||
       wScene == 200 ||
       (wScene >= 216 && wScene <= 220))
   {
      return 3;
   }
   if (wScene == 213 ||
       (wScene >= 222 && wScene <= 226) ||
       (wScene >= 280 && wScene <= 295))
   {
      return 4;
   }
   return 0;
}

static BOOL
ITEM_IsStage1JunkReward(
   WORD wItemID
)
{
   switch (wItemID)
   {
   case 99:  case 104: case 79:  case 80:  case 92:  case 88:  case 61:
   case 95:  case 235: case 208: case 196: case 225: case 166: case 167:
      return TRUE;
   default:
      return FALSE;
   }
}

BOOL
PAL_ItemTryUpgradeDungeonJunkChest(
   WORD            wScene,
   WORD            wEventObjectID,
   WORD           *pwNextScriptEntry
)
{
   static const WORD c_rgS3Chests[] = { 101, 107, 93, ITEM_ID_ZHENYUANFU, 278, 131 };
   static const WORD c_rgS4Chests[] = { 103, 109, 94, ITEM_ID_JINGANGFU_4, 110, 98 };
   INT iStage;
   LPEVENTOBJECT pEvtObj;
   WORD wEntry;
   INT steps = 0;
   INT nAddItem = 0;
   WORD wFoundItem = 0;
   BOOL fSelfDisable = FALSE;
   WORD wNewItem;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL ||
       gpGlobals->g.lprgEventObject == NULL || gpGlobals->g.lprgScriptEntry == NULL ||
       wEventObjectID == 0 || (INT)(wEventObjectID - 1) >= gpGlobals->g.nEventObject)
   {
      return FALSE;
   }

   iStage = ITEM_GetDungeonChestStage(wScene);
   if (iStage < 3)
   {
      return FALSE;
   }

   pEvtObj = &gpGlobals->g.lprgEventObject[wEventObjectID - 1];
   if (pEvtObj->wTriggerScript == 0 || pEvtObj->sState == 0 ||
       pEvtObj->wTriggerScript >= gpGlobals->g.nScriptEntry)
   {
      return FALSE;
   }

   wEntry = pEvtObj->wTriggerScript;
   while (wEntry != 0 && wEntry < gpGlobals->g.nScriptEntry && steps < 12)
   {
      const SCRIPTENTRY *pScr = &gpGlobals->g.lprgScriptEntry[wEntry];
      WORD op = pScr->wOperation;
      steps++;

      if (op == 0x0000 || op == 0x0001)
      {
         break;
      }
      if (op == 0x0002)
      {
         if (pScr->rgwOperand[0] == 0)
         {
            fSelfDisable = TRUE;
            break;
         }
         return FALSE;
      }

      switch (op)
      {
      case 0x001F: // Add item to inventory
         if (pScr->rgwOperand[1] > 1)
         {
            return FALSE;
         }
         wFoundItem = pScr->rgwOperand[0];
         nAddItem++;
         if (nAddItem > 1)
         {
            return FALSE;
         }
         break;

      case 0x0025: // Set trigger script
         if (pScr->rgwOperand[1] == 0)
         {
            fSelfDisable = TRUE;
         }
         break;

      case 0x0049: // Set event state
         if (pScr->rgwOperand[1] == 0)
         {
            fSelfDisable = TRUE;
         }
         break;

      case 0x0005: // Redraw
      case 0x0016: // Set frame
      case 0x0024: // Set autoscript
      case 0x003B: // Set dialog location
      case 0x003C:
      case 0x003D:
      case 0x003E:
      case 0x003F:
      case 0x0040:
      case 0x0041:
      case 0x0043: // Play SFX
      case 0x0050:
      case 0x0051:
      case 0x0052:
      case 0xFFFF: // Text line
         break;

      default:
         // Abort on any branching, battle, scene transfer, party change, or quest item removal
         return FALSE;
      }

      wEntry++;
   }

   if (pEvtObj->nSpriteFrames > 1)
   {
      fSelfDisable = TRUE;
   }

   if (nAddItem != 1 || !fSelfDisable || !ITEM_IsStage1JunkReward(wFoundItem))
   {
      return FALSE;
   }

   {
      INT idx = (INT)(((DWORD)wScene * 31u + (DWORD)wEventObjectID) % 6u);
      wNewItem = (iStage >= 4) ? c_rgS4Chests[idx] : c_rgS3Chests[idx];
   }

   PAL_AddItemToInventory(wNewItem, 1);
   pEvtObj->wTriggerScript = 0;
   if (pEvtObj->nSpriteFrames > 1)
   {
      pEvtObj->wCurrentFrameNum = 1;
   }
   else
   {
      pEvtObj->sState = 0;
   }

   if (pwNextScriptEntry != NULL)
   {
      *pwNextScriptEntry = 0;
   }

#ifndef UNIT_TEST
   if (gpScreen != NULL)
   {
      WCHAR szMsg[96];
      AUDIO_PlaySound(78);
      PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(szMsg[0]), L"得到 %ls！", PAL_GetWord(wNewItem));
      PAL_StartDialog(kDialogCenterWindow, 0, 0, FALSE);
      PAL_ShowDialogText(szMsg);
      PAL_EndDialog();
   }
#endif

   return TRUE;
}
