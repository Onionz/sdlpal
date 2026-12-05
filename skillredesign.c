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
#include "skillredesign.h"
#include "equipicons_data.h"
#include <math.h>
#include <stddef.h>

SKILLBATTLESTATE   g_SkillBattle;
SKILLREDESIGNSAVE  g_SkillSave;

static WORD        g_rgProxyObj[kSkillCount];
static BOOL        g_fProxiesResolved = FALSE;
static INT         g_iPendingDummyCount = 0;

static const SKILLDEF g_rgSkillDefs[kSkillCount] =
{
   // ==================== 李逍遥 (Role 0 · 偏肉战士) ====================
   // Slot 0 (上): 剑术 (伤=武术, 效=灵力破防, 需单剑, 耗气力)
   {
      kSkillXY_SwordSingle, SKILL_ROLE_XIAOYAO, 0, kSchoolSword, kSkillTierSingle,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"御剑术", L"伤:60+0.65武 破:10+0.12%灵*破防上限35% (0防不变负)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 60, 0.65f,  L"御剑术", L"御劍術"
   },
   {
      kSkillXY_SwordSingleAdv, SKILL_ROLE_XIAOYAO, 0, kSchoolSword, kSkillTierAdvSingle,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"斩妖剑", L"伤:140+1.00武 破:10+0.12%灵*破防上限55%",
      20, kSkillXY_SwordSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 140, 1.00f,  L"御剑术", L"御劍術"
   },
   {
      kSkillXY_SwordAll, SKILL_ROLE_XIAOYAO, 0, kSchoolSword, kSkillTierAll,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"万剑诀", L"伤:48+0.48武 破:10+0.12%灵*全体，破防上限35%",
      10, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 48, 0.48f,  L"万剑诀", L"萬劍訣"
   },
   {
      kSkillXY_SwordAllAdv, SKILL_ROLE_XIAOYAO, 0, kSchoolSword, kSkillTierAdvAll,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"天剑", L"伤:115+0.76武 破:10+0.12%灵*全体，破防上限55%",
      28, kSkillXY_SwordAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 115, 0.76f,  L"天剑", L"天劍"
   },
   {
      kSkillXY_SwordUlt, SKILL_ROLE_XIAOYAO, 0, kSchoolSword, kSkillTierUltimate,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"剑神", L"伤:300+1.40武 破:10+0.12%灵*全屏神技，破防上限65%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillXY_SwordSingleAdv, kSkillXY_SwordAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 300, 1.40f,  L"剑神", L"劍神"
   },
   {
      kSkillXY_JiuShen, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, TRUE, FALSE,
      L"酒神", L"全队+45气+20%蓝+解控*3回合伤+25%(每战限1次)",
      22, -1, -1, 0, 0,  75, 0, 0.0f,  L"酒神", L"酒神"
   },

   // Slot 1 (左): 符法 (圣属性, 伤=灵力, 效=吉运咒封, 通用, 耗真气)
   {
      kSkillXY_TalismanSingle, SKILL_ROLE_XIAOYAO, 1, kSchoolTalisman, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrHoly, TRUE, FALSE, FALSE,
      L"天师符法", L"圣:46+0.50x1.08灵*咒封:10+0.15%吉(限50/18%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 46, 0.50f,  L"天师符法", L"天師符法"
   },
   {
      kSkillXY_TalismanSingleAdv, SKILL_ROLE_XIAOYAO, 1, kSchoolTalisman, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrHoly, TRUE, FALSE, FALSE,
      L"五雷天师符", L"圣:120+0.90x1.08灵*咒封:10+0.15%吉(限50/18%)",
      20, kSkillXY_TalismanSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 120, 0.90f,  L"天师符法", L"天師符法"
   },
   {
      kSkillXY_TalismanAll, SKILL_ROLE_XIAOYAO, 1, kSchoolTalisman, kSkillTierAll,
      kWeaponReqNone, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"封魔符", L"圣:38+0.38x1.08灵*全体 咒封:10+0.15%吉(28/10%)",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 38, 0.38f,  L"天师符法", L"天師符法"
   },
   {
      kSkillXY_TalismanAllAdv, SKILL_ROLE_XIAOYAO, 1, kSchoolTalisman, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"八卦伏魔阵", L"圣:95+0.68x1.08灵*全体 咒封:10+0.15%吉(28/10%)",
      28, kSkillXY_TalismanAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 95, 0.68f,  L"天师符法", L"天師符法"
   },
   {
      kSkillXY_TalismanUlt, SKILL_ROLE_XIAOYAO, 1, kSchoolTalisman, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"道尊", L"圣:260+1.24x1.08灵*全屏 咒封:15+0.15%吉(28/10%)",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillXY_TalismanSingleAdv, kSkillXY_TalismanAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 260, 1.24f,  L"剑神", L"劍神"
   },

   // Slot 2 (右): 气功 (伤=防御, 效=武术降身法, 需空手守势, 耗护盾/生命)
   {
      kSkillXY_QigongSingle, SKILL_ROLE_XIAOYAO, 2, kSchoolQigong, kSkillTierSingle,
      kWeaponReqBareHand, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"气功波", L"伤:60+0.64x0.8防(耗盾血)*降速:12+0.12%武(限55/25%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 60, 0.64f,  L"御剑术", L"御劍術"
   },
   {
      kSkillXY_QigongSingleAdv, SKILL_ROLE_XIAOYAO, 2, kSchoolQigong, kSkillTierAdvSingle,
      kWeaponReqBareHand, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"混元掌", L"伤:140+0.98x0.8防(耗盾血)*降速:12+0.12%武(限55/25%)",
      20, kSkillXY_QigongSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 140, 0.98f,  L"斩龙诀", L"斬龍訣"
   },
   {
      kSkillXY_QigongAll, SKILL_ROLE_XIAOYAO, 2, kSchoolQigong, kSkillTierAll,
      kWeaponReqBareHand, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"罡气震", L"伤:48+0.48x0.8防(耗盾血)*全体 降速:12+0.12%武",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  17, 48, 0.48f,  L"风卷残云", L"風捲殘雲"
   },
   {
      kSkillXY_QigongAllAdv, SKILL_ROLE_XIAOYAO, 2, kSchoolQigong, kSkillTierAdvAll,
      kWeaponReqBareHand, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"气吞山河", L"伤:112+0.74x0.8防(耗盾血)*全体 降速:12+0.12%武",
      28, kSkillXY_QigongAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 112, 0.74f,  L"泰山压顶", L"泰山壓頂"
   },
   {
      kSkillXY_QigongUlt, SKILL_ROLE_XIAOYAO, 2, kSchoolQigong, kSkillTierUltimate,
      kWeaponReqBareHand, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"斗尊", L"伤:295+1.36x0.8防(耗盾血)*全屏 降速:20+0.12%武",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillXY_QigongSingleAdv, kSkillXY_QigongAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 295, 1.36f,  L"武神", L"武神"
   },

   // Li Xiaoyao Support (Slot 3)
   {
      kSkillXY_HealQi, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"气疗术", L"回血:50+0.90防*防御加成单体疗伤",
      1, -1, -1, 0, 0,  10, 0, 0.0f,  L"气疗术", L"氣療術"
   },
   {
      kSkillXY_HealIceHeart, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"冰心诀", L"回血:35+0.60防+驱散*解定身/混乱/咒封/麻痹",
      5, -1, -1, 0, 0,  14, 0, 0.0f,  L"冰心诀", L"冰心訣"
   },
   {
      kSkillXY_Steal, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, TRUE, FALSE, FALSE,
      L"飞龙探云手", L"偷率:40+((身+吉)/20)%*稀有物品40~60% 每怪1次",
      10, -1, -1, 0, 0,  10, 0, 0.0f,  L"飞龙探云手", L"飛龍探雲手"
   },
   {
      kSkillXY_BuffHaste, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"仙风云体术", L"提升目标身法(5回合)*加快行动与出手顺位",
      13, -1, -1, 0, 0,  16, 0, 0.0f,  L"仙风云体术", L"仙風雲體術"
   },
   {
      kSkillXY_BuffProtect, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"真元护体", L"加防+护盾:50+0.80防*护盾持续3回合",
      16, -1, -1, 0, 0,  18, 0, 0.0f,  L"真元护体", L"真元護體"
   },
   {
      kSkillXY_BuffBravery, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"天罡战气", L"物理系技能伤+50%(5回合)*剑/气功/武学/鞭/投/蛇/刀",
      20, -1, -1, 0, 0,  22, 0, 0.0f,  L"天罡战气", L"天罡戰氣"
   },
   {
      kSkillXY_BuffDual, SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"醉仙望月步", L"物闪<=60% 法闪<=35%*持续4回合保命增益",
      24, -1, -1, 0, 0,  22, 0, 0.0f,  L"醉仙望月步", L"醉仙望月步"
   },

   // ==================== 林月如 (Role 2 · 偏高速输出) ====================
   // Slot 0 (上): 林家武学 (伤=灵力, 效=身法斩杀, 需单剑, 耗真气)
   {
      kSkillYR_LinSingle, SKILL_ROLE_YUERU, 0, kSchoolLinMartial, kSkillTierSingle,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"气剑指", L"伤:75+0.66x1.12灵*残血斩杀最高1.85x(Boss1.35x)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 75, 0.66f,  L"气剑指", L"氣劍指"
   },
   {
      kSkillYR_LinSingleAdv, SKILL_ROLE_YUERU, 0, kSchoolLinMartial, kSkillTierAdvSingle,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"一阳指", L"伤:165+1.02x1.12灵*残血斩杀最高1.85x(Boss1.35x)",
      20, kSkillYR_LinSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 165, 1.02f,  L"一阳指", L"一陽指"
   },
   {
      kSkillYR_LinAll, SKILL_ROLE_YUERU, 0, kSchoolLinMartial, kSkillTierAll,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"七诀剑气", L"伤:58+0.50x1.12灵*全体 残血斩杀最高1.85x",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 58, 0.50f,  L"七诀剑气", L"七訣劍氣"
   },
   {
      kSkillYR_LinAllAdv, SKILL_ROLE_YUERU, 0, kSchoolLinMartial, kSkillTierAdvAll,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"斩龙诀", L"伤:130+0.78x1.12灵*全体 残血斩杀最高1.85x",
      28, kSkillYR_LinAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 130, 0.78f,  L"斩龙诀", L"斬龍訣"
   },
   {
      kSkillYR_LinUlt, SKILL_ROLE_YUERU, 0, kSchoolLinMartial, kSkillTierUltimate,
      kWeaponReqSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"武神", L"伤:330+1.40x1.12灵*全屏神技，残血斩杀最高1.85x",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillYR_LinSingleAdv, kSkillYR_LinAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 330, 1.40f,  L"武神", L"武神"
   },

   // Slot 1 (左): 鞭法 (伤=武术, 效=身法二连击, 需鞭, 耗气力)
   {
      kSkillYR_WhipSingle, SKILL_ROLE_YUERU, 1, kSchoolWhip, kSkillTierSingle,
      kWeaponReqWhip, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"灵蛇鞭", L"伤:52+0.54武 二连:10+0.1%身*二段70%伤，连击上限35%",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 52, 0.54f,  L"鞭击", L"鞭擊"
   },
   {
      kSkillYR_WhipSingleAdv, SKILL_ROLE_YUERU, 1, kSchoolWhip, kSkillTierAdvSingle,
      kWeaponReqWhip, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"金蛇缠丝", L"伤:118+0.80武 连:10+0.12%身*二段70%伤，连击上限50%",
      20, kSkillYR_WhipSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 118, 0.80f,  L"鞭击", L"鞭擊"
   },
   {
      kSkillYR_WhipAll, SKILL_ROLE_YUERU, 1, kSchoolWhip, kSkillTierAll,
      kWeaponReqWhip, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"旋风鞭", L"伤:42+0.42武 二连:10+0.1%身*全体，二段70%伤，上限35%",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 42, 0.42f,  L"鞭击", L"鞭擊"
   },
   {
      kSkillYR_WhipAllAdv, SKILL_ROLE_YUERU, 1, kSchoolWhip, kSkillTierAdvAll,
      kWeaponReqWhip, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"乱红鞭影", L"伤:92+0.62武 连:10+0.12%身*全体，二段70%伤，上限50%",
      28, kSkillYR_WhipAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 92, 0.62f,  L"鞭击", L"鞭擊"
   },
   {
      kSkillYR_WhipUlt, SKILL_ROLE_YUERU, 1, kSchoolWhip, kSkillTierUltimate,
      kWeaponReqWhip, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"玄女", L"伤:205+0.92武 必二连击*全屏神技，二段70%伤",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillYR_WhipSingleAdv, kSkillYR_WhipAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 205, 0.92f,  L"鞭击", L"鞭擊"
   },

   // Slot 2 (右): 投掷 (伤=身法, 效=吉运暴击, 通用, 耗气力)
   {
      kSkillYR_ThrowSingle, SKILL_ROLE_YUERU, 2, kSchoolThrow, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"铜钱镖", L"伤:52+0.52x1.04身(不耗钱)*暴率15+0.2%吉 暴伤<=1.8x",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  8, 52, 0.52f,  L"铜钱镖", L"銅錢鏢"
   },
   {
      kSkillYR_ThrowSingleAdv, SKILL_ROLE_YUERU, 2, kSchoolThrow, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"穿心金镖", L"伤:115+0.76x1.04身(不耗钱)*暴率<=60% 暴伤1.35+0.002吉",
      20, kSkillYR_ThrowSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 115, 0.76f,  L"铜钱镖", L"銅錢鏢"
   },
   {
      kSkillYR_ThrowAll, SKILL_ROLE_YUERU, 2, kSchoolThrow, kSkillTierAll,
      kWeaponReqNone, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"天女散花", L"伤:40+0.40x1.04身(不耗钱)*全体 暴率15+0.2%吉",
      10, -1, -1, 0, SKILL_PROF_REQ_ADV,  16, 40, 0.40f,  L"乾坤一掷", L"乾坤一擲"
   },
   {
      kSkillYR_ThrowAllAdv, SKILL_ROLE_YUERU, 2, kSchoolThrow, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"乾坤一掷", L"伤:90+0.58x1.04身(不耗钱)*全体 暴率<=60% 暴伤<=1.8x",
      28, kSkillYR_ThrowAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 90, 0.58f,  L"乾坤一掷", L"乾坤一擲"
   },
   {
      kSkillYR_ThrowUlt, SKILL_ROLE_YUERU, 2, kSchoolThrow, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"财神", L"伤:195+0.86x1.04身 必暴击*全屏神技 暴伤1.35+0.002吉",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillYR_ThrowSingleAdv, kSkillYR_ThrowAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 195, 0.86f,  L"乾坤一掷", L"乾坤一擲"
   },

   // Lin Yueru Support (Slot 3)
   {
      kSkillYR_HealEmergency, SKILL_ROLE_YUERU, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"凝神归元", L"回血:60+1.35身 (残血x1.6)*目标HP<35%触发1.6倍急救",
      1, -1, -1, 0, 0,  18, 0, 0.0f,  L"凝神归元", L"凝神歸元"
   },

   // ==================== 赵灵儿 (Role 1 · 偏倒霉向法师) ====================
   // Slot 0 (上): 五行法术 (伤=灵力, 弱点增幅, 通用, 耗真气)
   {
      kSkillLE_WindSingle, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrWind, TRUE, FALSE, FALSE,
      L"风咒", L"风伤:50+0.46灵 x(10-抗)/10*0抗增8+0.03%灵(上限28%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 50, 0.46f,  L"风咒", L"風咒"
   },
   {
      kSkillLE_WindSingleAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrWind, TRUE, FALSE, FALSE,
      L"狂风术", L"风伤:106+0.67灵 x(10-抗)/10*0抗增<=28% 1~3抗<=15%",
      20, kSkillLE_WindSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 106, 0.67f,  L"狂风术", L"狂風術"
   },
   {
      kSkillLE_WindAll, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAll,
      kWeaponReqNone, kDmgAttrWind, TRUE, TRUE, FALSE,
      L"龙卷风", L"风伤:40+0.35灵 x(10-抗)/10*全体 弱点增幅<=28%",
      10, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 40, 0.35f,  L"狂风术", L"狂風術"
   },
   {
      kSkillLE_WindAllAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrWind, TRUE, TRUE, FALSE,
      L"风卷残云", L"风伤:85+0.51灵 x(10-抗)/10*全体 弱点增幅<=28%",
      28, kSkillLE_WindAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 85, 0.51f,  L"风卷残云", L"風捲殘雲"
   },
   {
      kSkillLE_WindUlt, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrWind, TRUE, TRUE, FALSE,
      L"风神", L"风伤:210+0.92灵 x(10-抗)/10*全屏风神 弱点增幅<=28%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_WindSingleAdv, kSkillLE_WindAllAdv, SKILL_PROF_REQ_ULT, 0,
      80, 210, 0.92f,  L"风神", L"風神"
   },

   {
      kSkillLE_ThunderSingle, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrThunder, TRUE, FALSE, FALSE,
      L"雷咒", L"雷伤:54+0.48灵 x(10-抗)/10*0抗增8+0.03%灵(上限28%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 54, 0.48f,  L"雷咒", L"雷咒"
   },
   {
      kSkillLE_ThunderSingleAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrThunder, TRUE, FALSE, FALSE,
      L"天雷破", L"雷伤:112+0.69灵 x(10-抗)/10*0抗增<=28% 1~3抗<=15%",
      20, kSkillLE_ThunderSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 112, 0.69f,  L"天雷破", L"天雷破"
   },
   {
      kSkillLE_ThunderAll, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAll,
      kWeaponReqNone, kDmgAttrThunder, TRUE, TRUE, FALSE,
      L"五雷咒", L"雷伤:42+0.36灵 x(10-抗)/10*全体 弱点增幅<=28%",
      10, -1, -1, 0, SKILL_PROF_REQ_ADV,  19, 42, 0.36f,  L"五雷咒", L"五雷咒"
   },
   {
      kSkillLE_ThunderAllAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrThunder, TRUE, TRUE, FALSE,
      L"狂雷", L"雷伤:88+0.53灵 x(10-抗)/10*全体 弱点增幅<=28%",
      28, kSkillLE_ThunderAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 88, 0.53f,  L"狂雷", L"狂雷"
   },
   {
      kSkillLE_ThunderUlt, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrThunder, TRUE, TRUE, FALSE,
      L"雷神", L"雷伤:218+0.95灵 x(10-抗)/10*全屏雷神 弱点增幅<=28%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_ThunderSingleAdv, kSkillLE_ThunderAllAdv, SKILL_PROF_REQ_ULT, 0,
      80, 218, 0.95f,  L"雷神", L"雷神"
   },

   {
      kSkillLE_IceSingle, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrWater, TRUE, FALSE, FALSE,
      L"冰咒", L"冰伤:50+0.46灵 x(10-抗)/10*0抗增8+0.03%灵(上限28%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 50, 0.46f,  L"冰咒", L"冰咒"
   },
   {
      kSkillLE_IceSingleAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrWater, TRUE, FALSE, FALSE,
      L"冰雹", L"冰伤:106+0.67灵 x(10-抗)/10*0抗增<=28% 1~3抗<=15%",
      20, kSkillLE_IceSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 106, 0.67f,  L"天女散花", L"天女散花"
   },
   {
      kSkillLE_IceAll, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAll,
      kWeaponReqNone, kDmgAttrWater, TRUE, TRUE, FALSE,
      L"玄冰咒", L"冰伤:40+0.35灵 x(10-抗)/10*全体 弱点增幅<=28%",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 40, 0.35f,  L"玄冰咒", L"玄冰咒"
   },
   {
      kSkillLE_IceAllAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrWater, TRUE, TRUE, FALSE,
      L"风雪冰天", L"冰伤:85+0.51灵 x(10-抗)/10*全体 弱点增幅<=28%",
      28, kSkillLE_IceAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 85, 0.51f,  L"风雪冰天", L"風雪冰天"
   },
   {
      kSkillLE_IceUlt, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrWater, TRUE, TRUE, FALSE,
      L"雪妖", L"冰伤:210+0.92灵 x(10-抗)/10*全屏雪妖 弱点增幅<=28%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_IceSingleAdv, kSkillLE_IceAllAdv, SKILL_PROF_REQ_ULT, 0,
      80, 210, 0.92f,  L"雪妖", L"雪妖"
   },

   {
      kSkillLE_FireSingle, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrFire, TRUE, FALSE, FALSE,
      L"炎咒", L"火伤:54+0.48灵 x(10-抗)/10*0抗增8+0.03%灵(上限28%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 54, 0.48f,  L"炎咒", L"炎咒"
   },
   {
      kSkillLE_FireSingleAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrFire, TRUE, FALSE, FALSE,
      L"炎杀咒", L"火伤:112+0.69灵 x(10-抗)/10*0抗增<=28% 1~3抗<=15%",
      20, kSkillLE_FireSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 112, 0.69f,  L"炎杀咒", L"炎殺咒"
   },
   {
      kSkillLE_FireAll, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAll,
      kWeaponReqNone, kDmgAttrFire, TRUE, TRUE, FALSE,
      L"三昧真火", L"火伤:42+0.36灵 x(10-抗)/10*全体 弱点增幅<=28%",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  19, 42, 0.36f,  L"三昧真火", L"三昧真火"
   },
   {
      kSkillLE_FireAllAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrFire, TRUE, TRUE, FALSE,
      L"炼狱真火", L"火伤:88+0.53灵 x(10-抗)/10*全体 弱点增幅<=28%",
      28, kSkillLE_FireAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  40, 88, 0.53f,  L"炼狱真火", L"煉獄真火"
   },
   {
      kSkillLE_FireUlt, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrFire, TRUE, TRUE, FALSE,
      L"火神", L"火伤:218+0.95灵 x(10-抗)/10*全屏火神 弱点增幅<=28%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_FireSingleAdv, kSkillLE_FireAllAdv, SKILL_PROF_REQ_ULT, 0,
      80, 218, 0.95f,  L"火神", L"火神"
   },

   {
      kSkillLE_EarthSingle, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrEarth, TRUE, FALSE, FALSE,
      L"土咒", L"土伤:52+0.47灵 x(10-抗)/10*0抗增8+0.03%灵(上限28%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 52, 0.47f,  L"土咒", L"土咒"
   },
   {
      kSkillLE_EarthSingleAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrEarth, TRUE, FALSE, FALSE,
      L"地裂", L"土伤:108+0.68灵 x(10-抗)/10*0抗增<=28% 1~3抗<=15%",
      20, kSkillLE_EarthSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 108, 0.68f,  L"地裂天崩", L"地裂天崩"
   },
   {
      kSkillLE_EarthAll, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAll,
      kWeaponReqNone, kDmgAttrEarth, TRUE, TRUE, FALSE,
      L"飞岩术", L"土伤:41+0.36灵 x(10-抗)/10*全体 弱点增幅<=28%",
      12, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 41, 0.36f,  L"飞岩术", L"飛岩術"
   },
   {
      kSkillLE_EarthAllAdv, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrEarth, TRUE, TRUE, FALSE,
      L"泰山压顶", L"土伤:86+0.52灵 x(10-抗)/10*全体 弱点增幅<=28%",
      28, kSkillLE_EarthAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 86, 0.52f,  L"泰山压顶", L"泰山壓頂"
   },
   {
      kSkillLE_EarthUlt, SKILL_ROLE_LINGER, 0, kSchoolFiveElem, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrEarth, TRUE, TRUE, FALSE,
      L"山神", L"土伤:212+0.93灵 x(10-抗)/10*全屏山神 弱点增幅<=28%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_EarthSingleAdv, kSkillLE_EarthAllAdv, SKILL_PROF_REQ_ULT, 0,
      80, 212, 0.93f,  L"山神", L"山神"
   },

   // Slot 1 (左): 双剑/梦蛇 (伤=武术 双段出手, 效=身法反击+觉醒后化蛇嘲讽, 需双剑, 耗气力)
   {
      kSkillLE_SnakeSingle, SKILL_ROLE_LINGER, 1, kSchoolSnakePhys, kSkillTierSingle,
      kWeaponReqDualSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"灵蛇摆尾", L"伤:(32+0.33武)x2 觉醒化蛇*反击15+0.2%身(<=65%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 32, 0.33f,  L"土咒", L"土咒"
   },
   {
      kSkillLE_SnakeSingleAdv, SKILL_ROLE_LINGER, 1, kSchoolSnakePhys, kSkillTierAdvSingle,
      kWeaponReqDualSword, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"蛇尾重抽", L"伤:(74+0.51武)x2 觉醒化蛇*嘲讽<=60% 反击<=65%",
      20, kSkillLE_SnakeSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 74, 0.51f,  L"地裂", L"地裂"
   },
   {
      kSkillLE_SnakeAll, SKILL_ROLE_LINGER, 1, kSchoolSnakePhys, kSkillTierAll,
      kWeaponReqDualSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"蛇尾横扫", L"伤:(26+0.25武)x2 全体化蛇*嘲讽<=60% 反击<=65%",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  17, 26, 0.25f,  L"地裂", L"地裂"
   },
   {
      kSkillLE_SnakeAllAdv, SKILL_ROLE_LINGER, 1, kSchoolSnakePhys, kSkillTierAdvAll,
      kWeaponReqDualSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"腾蛇翻浪", L"伤:(58+0.39武)x2 全体化蛇*嘲讽<=60% 反击<=65%",
      28, kSkillLE_SnakeAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 58, 0.39f,  L"泰山压顶", L"泰山壓頂"
   },
   {
      kSkillLE_SnakeUlt, SKILL_ROLE_LINGER, 1, kSchoolSnakePhys, kSkillTierUltimate,
      kWeaponReqDualSword, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"女娲", L"伤:(152+0.70武)x2 全屏化蛇*嘲讽<=60% 反击<=65%",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_SnakeSingleAdv, kSkillLE_SnakeAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 152, 0.70f,  L"武神", L"武神"
   },
   {
      // Hidden proxy lookup for vanilla MengShe sprite
      kSkillLE_BuffMengShe, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"梦蛇", L"蛇身形态:武+25% 防+25% 身+20%",
      999, -1, -1, 0, 0,  28, 0, 0.0f,  L"梦蛇", L"夢蛇"
   },

   // Slot 2 (右): 圣灵祝祷 (圣属性, 伤=灵力, 效=防御团队护盾, 需杖, 耗真气, 自动回人形)
   {
      kSkillLE_HolySingle, SKILL_ROLE_LINGER, 2, kSchoolHolyBless, kSkillTierSingle,
      kWeaponReqStaff, kDmgAttrHoly, TRUE, FALSE, FALSE,
      L"圣灵咒", L"圣伤:48+0.42灵*全队盾:25+0.45防(3回合)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  11, 48, 0.42f,  L"天师符法", L"天師符法"
   },
   {
      kSkillLE_HolySingleAdv, SKILL_ROLE_LINGER, 2, kSchoolHolyBless, kSkillTierAdvSingle,
      kWeaponReqStaff, kDmgAttrHoly, TRUE, FALSE, FALSE,
      L"圣灵镇压", L"圣伤:108+0.62灵*全队盾:50+0.70防(3回合)",
      20, kSkillLE_HolySingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  25, 108, 0.62f,  L"天师符法", L"天師符法"
   },
   {
      kSkillLE_HolyAll, SKILL_ROLE_LINGER, 2, kSchoolHolyBless, kSkillTierAll,
      kWeaponReqStaff, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"灵光普照", L"圣伤:38+0.33灵*全体 全队盾:25+0.45防(3回合)",
      11, -1, -1, 0, SKILL_PROF_REQ_ADV,  20, 38, 0.33f,  L"风雪冰天", L"風雪冰天"
   },
   {
      kSkillLE_HolyAllAdv, SKILL_ROLE_LINGER, 2, kSchoolHolyBless, kSkillTierAdvAll,
      kWeaponReqStaff, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"净世莲华", L"圣伤:85+0.48灵*全体 全队盾:50+0.70防(3回合)",
      28, kSkillLE_HolyAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  40, 85, 0.48f,  L"风雪冰天", L"風雪冰天"
   },
   {
      kSkillLE_HolyUlt, SKILL_ROLE_LINGER, 2, kSchoolHolyBless, kSkillTierUltimate,
      kWeaponReqStaff, kDmgAttrHoly, TRUE, TRUE, FALSE,
      L"圣灵", L"圣伤:215+0.88灵*全屏 全队盾:100+1.10防(3回合)",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillLE_HolySingleAdv, kSkillLE_HolyAllAdv, SKILL_PROF_REQ_ULT, 0,
      90, 215, 0.88f,  L"雪妖", L"雪妖"
   },

   // Zhao Ling'er Support (Slot 3)
   {
      kSkillLE_HealGuanyin, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"观音咒", L"回血:65+0.95灵*零吉运稳健单体疗伤",
      1, -1, -1, 0, 0,  12, 0, 0.0f,  L"观音咒", L"觀音咒"
   },
   {
      kSkillLE_HealYuanling, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"元灵归心术", L"回血:140+2.10灵+全解*溢出40%+0.1%防转圣灵盾",
      18, -1, -1, 0, 0,  28, 0, 0.0f,  L"凝神归元", L"凝神歸元"
   },
   {
      kSkillLE_HealWuqi, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, TRUE, TRUE,
      L"五气朝元", L"全队回血:120+1.60灵*溢出35%+0.08%防转圣灵盾",
      25, -1, -1, 0, 0,  48, 0, 0.0f,  L"五气朝元", L"五氣朝元"
   },
   {
      kSkillLE_Revive, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"还魂咒", L"复活回30+0.15%灵最大血*上限85% MaxHP",
      10, -1, -1, 0, 0,  35, 0, 0.0f,  L"还魂咒", L"還魂咒"
   },
   {
      kSkillLE_BuffKingkong, SKILL_ROLE_LINGER, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierBuff,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, FALSE,
      L"金刚咒", L"加防+护盾:50+0.80防*护盾持续3回合",
      12, -1, -1, 0, 0,  16, 0, 0.0f,  L"金刚咒", L"金剛咒"
   },

   // ==================== 阿奴 (Role 4 · 幸运骚扰型辅助) ====================
   // Slot 0 (上): 毒术 (毒云系: 纯灵力, 现有HP%伤害, 通用, 耗真气)
   {
      kSkillAN_PoisonSingle, SKILL_ROLE_ANU, 0, kSchoolPoison, kSkillTierSingle,
      kWeaponReqNone, kDmgAttrPoison, TRUE, FALSE, FALSE,
      L"瘴毒咒", L"毒伤:45+0.46灵+现血4%*追加<=180(Boss2%/150)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  11, 45, 0.46f,  L"瘴气", L"瘴氣"
   },
   {
      kSkillAN_PoisonSingleAdv, SKILL_ROLE_ANU, 0, kSchoolPoison, kSkillTierAdvSingle,
      kWeaponReqNone, kDmgAttrPoison, TRUE, FALSE, FALSE,
      L"三尸咒", L"毒伤:105+0.72灵+现血6%*追加<=320(Boss3.5%/280)",
      25, kSkillAN_PoisonSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 105, 0.72f,  L"三尸咒", L"三屍咒"
   },
   {
      kSkillAN_PoisonAll, SKILL_ROLE_ANU, 0, kSchoolPoison, kSkillTierAll,
      kWeaponReqNone, kDmgAttrPoison, TRUE, TRUE, FALSE,
      L"腐尸毒", L"毒伤:36+0.36灵+现血3%*全体 追加<=140(Boss2%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  19, 36, 0.36f,  L"万蛊蚀天", L"萬蠱蝕天"
   },
   {
      kSkillAN_PoisonAllAdv, SKILL_ROLE_ANU, 0, kSchoolPoison, kSkillTierAdvAll,
      kWeaponReqNone, kDmgAttrPoison, TRUE, TRUE, FALSE,
      L"万毒蚀天", L"毒伤:82+0.55灵+现血4.5%*全体 追加<=240(Boss3%)",
      28, kSkillAN_PoisonAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  38, 82, 0.55f,  L"万蛊蚀天", L"萬蠱蝕天"
   },
   {
      kSkillAN_PoisonUlt, SKILL_ROLE_ANU, 0, kSchoolPoison, kSkillTierUltimate,
      kWeaponReqNone, kDmgAttrPoison, TRUE, TRUE, FALSE,
      L"毒神", L"毒伤:210+0.98灵+现血9%*全屏 追加<=520(Boss5%)",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillAN_PoisonSingleAdv, kSkillAN_PoisonAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 210, 0.98f,  L"万蛊蚀天", L"萬蠱蝕天"
   },

   // Slot 1 (左): 蛊术 (毒虫系: 无属性, 伤=灵力, 效=吉运疯魔混乱, 需杖, 耗真气)
   {
      kSkillAN_GuSingle, SKILL_ROLE_ANU, 1, kSchoolGu, kSkillTierSingle,
      kWeaponReqStaff, kDmgAttrNone, TRUE, FALSE, FALSE,
      L"万蚁蚀象", L"无伤:62+0.62灵 乱:10+0.08%吉*上限40%(Boss10%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  10, 62, 0.62f,  L"万蚁蚀象", L"萬蟻蝕象"
   },
   {
      kSkillAN_GuSingleAdv, SKILL_ROLE_ANU, 1, kSchoolGu, kSkillTierAdvSingle,
      kWeaponReqStaff, kDmgAttrNone, TRUE, FALSE, FALSE,
      L"赤练咒蛇", L"无伤:145+0.94灵 乱:10+0.08%吉*上限40%(Boss10%)",
      25, kSkillAN_GuSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  24, 145, 0.94f,  L"咒蛇", L"咒蛇"
   },
   {
      kSkillAN_GuAll, SKILL_ROLE_ANU, 1, kSchoolGu, kSkillTierAll,
      kWeaponReqStaff, kDmgAttrNone, TRUE, TRUE, FALSE,
      L"御蜂术", L"无伤:50+0.48灵 乱:10+0.08%吉*全体 混乱上限22%(Boss8%)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  18, 50, 0.48f,  L"御蜂术", L"御蜂術"
   },
   {
      kSkillAN_GuAllAdv, SKILL_ROLE_ANU, 1, kSchoolGu, kSkillTierAdvAll,
      kWeaponReqStaff, kDmgAttrNone, TRUE, TRUE, FALSE,
      L"百蛊噬灵", L"无伤:115+0.72灵 乱:10+0.08%吉*全体 混乱上限22%(Boss8%)",
      28, kSkillAN_GuAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 115, 0.72f,  L"大咒蛇", L"大咒蛇"
   },
   {
      kSkillAN_GuUlt, SKILL_ROLE_ANU, 1, kSchoolGu, kSkillTierUltimate,
      kWeaponReqStaff, kDmgAttrNone, TRUE, TRUE, FALSE,
      L"蛊神", L"无伤:295+1.32灵 乱:15+0.08%吉*全屏 混乱上限28%(Boss8%)",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillAN_GuSingleAdv, kSkillAN_GuAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 295, 1.32f,  L"御蜂术", L"御蜂術"
   },

   // A'nu Support (Slot 3)
   {
      kSkillAN_HealYuanling, SKILL_ROLE_ANU, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"元灵归心术", L"回血:110+1.65灵+全解*暴击1.9x(15+0.3%吉)+随机增益",
      1, -1, -1, 0, 0,  26, 0, 0.0f,  L"凝神归元", L"凝神歸元"
   },
   {
      kSkillAN_HealLingxue, SKILL_ROLE_ANU, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, TRUE, TRUE,
      L"灵血咒", L"回血:45+0.65灵(连3跳)+解毒*每跳可暴1.8x(15+0.3%吉)",
      1, -1, -1, 0, 0,  36, 0, 0.0f,  L"灵血咒", L"靈血咒"
   },
   {
      kSkillAN_Revive, SKILL_ROLE_ANU, SKILL_SCHOOL_SLOT_SUPPORT, kSchoolSupport, kSkillTierHeal,
      kWeaponReqNone, kDmgAttrNone, FALSE, FALSE, TRUE,
      L"赎魂", L"复活回40%血(暴击满血+护体)*暴击率10+0.25%吉(上限60%)",
      1, -1, -1, 0, 0,  32, 0, 0.0f,  L"赎魂", L"贖魂"
   },

   // Slot 2 (右): 苗刀 (伤=武术, 效=身法概率撕裂流血, 需刀, 耗气力)
   {
      kSkillAN_BladeSingle, SKILL_ROLE_ANU, 2, kSchoolMiaoBlade, kSkillTierSingle,
      kWeaponReqBlade, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"鬼影斩", L"伤:58+0.60x1.32武*流血:20+0.22%身 3回合6%血",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  9, 58, 0.60f,  L"御剑术", L"御劍術"
   },
   {
      kSkillAN_BladeSingleAdv, SKILL_ROLE_ANU, 2, kSchoolMiaoBlade, kSkillTierAdvSingle,
      kWeaponReqBlade, kDmgAttrPhysical, TRUE, FALSE, FALSE,
      L"裂魂斩", L"伤:132+0.92x1.32武*流血:20+0.22%身 3回合8%血",
      25, kSkillAN_BladeSingle, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  22, 132, 0.92f,  L"一阳指", L"一陽指"
   },
   {
      kSkillAN_BladeAll, SKILL_ROLE_ANU, 2, kSchoolMiaoBlade, kSkillTierAll,
      kWeaponReqBlade, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"落英刀舞", L"伤:46+0.46x1.32武*全体 流血3回合6%血(封顶200)",
      1, -1, -1, 0, SKILL_PROF_REQ_ADV,  17, 46, 0.46f,  L"万剑诀", L"萬劍訣"
   },
   {
      kSkillAN_BladeAllAdv, SKILL_ROLE_ANU, 2, kSchoolMiaoBlade, kSkillTierAdvAll,
      kWeaponReqBlade, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"鬼影乱舞", L"伤:105+0.70x1.32武*全体 流血3回合8%血(封顶340)",
      28, kSkillAN_BladeAll, -1, SKILL_PROF_REQ_ADV, SKILL_PROF_REQ_ULT,  36, 105, 0.70f,  L"七诀剑气", L"七訣劍氣"
   },
   {
      kSkillAN_BladeUlt, SKILL_ROLE_ANU, 2, kSchoolMiaoBlade, kSkillTierUltimate,
      kWeaponReqBlade, kDmgAttrPhysical, TRUE, TRUE, FALSE,
      L"苗祖", L"伤:275+1.28x1.32武*全屏 流血10%血(封顶480)",
      SKILL_ULTIMATE_UNLOCK_LEVEL, kSkillAN_BladeSingleAdv, kSkillAN_BladeAllAdv, SKILL_PROF_REQ_ULT, 0,
      85, 275, 1.28f,  L"剑神", L"劍神"
   }
};

static BOOL
SKILL_WcsContains(
   LPCWSTR         szHaystack,
   LPCWSTR         szNeedle
)
{
   if (szHaystack == NULL || szNeedle == NULL || szNeedle[0] == L'\0')
   {
      return FALSE;
   }
   return (wcsstr(szHaystack, szNeedle) != NULL);
}

static BOOL
SKILL_IsKnownMagicObject(
   WORD            wObj
)
{
   int i, r;
   if (gpGlobals == NULL || wObj == 0 || wObj >= MAX_OBJECTS)
   {
      return FALSE;
   }
   for (r = 0; r < MAX_PLAYER_ROLES; r++)
   {
      if (gpGlobals->g.PlayerRoles.rgwCooperativeMagic[r] == wObj)
      {
         return TRUE;
      }
      for (i = 0; i < MAX_PLAYER_MAGICS; i++)
      {
         if (gpGlobals->g.PlayerRoles.rgwMagic[i][r] == wObj)
         {
            return TRUE;
         }
      }
   }
   if (gpGlobals->g.lprgLevelUpMagic != NULL)
   {
      for (i = 0; i < gpGlobals->g.nLevelUpMagic; i++)
      {
         for (r = 0; r < MAX_PLAYABLE_PLAYER_ROLES; r++)
         {
            if (gpGlobals->g.lprgLevelUpMagic[i].m[r].wMagic == wObj)
            {
               return TRUE;
            }
         }
      }
   }
   return FALSE;
}

static BOOL
SKILL_IsValidMagicObject(
   WORD            wObj
)
{
   WORD wMagicNum, wType;
   if (gpGlobals == NULL || gpGlobals->g.lprgMagic == NULL || wObj == 0 || wObj >= MAX_OBJECTS)
   {
      return FALSE;
   }
   wMagicNum = gpGlobals->g.rgObject[wObj].magic.wMagicNumber;
   if (wMagicNum >= (WORD)gpGlobals->g.nMagic)
   {
      return FALSE;
   }
   // Note: Magic[0] is 風咒/风咒 (Obj[312]) in PAL98/DOS; reject wMagicNum==0 only for non-magic objects
   if (wMagicNum == 0 && (wObj < 0x0120 || gpGlobals->g.rgObject[wObj].magic.wFlags == 0))
   {
      return FALSE;
   }
   if (gpGlobals->g.rgObject[wObj].magic.wReserved1 != 0 ||
       (gConfig.fIsWIN95
          ? (gpGlobals->g.rgObject[wObj].magic.wScriptDesc != 0)
          : (gpGlobals->g.rgObject[wObj].magic.wReserved2 != 0)))
   {
      return FALSE;
   }
   wType = gpGlobals->g.lprgMagic[wMagicNum].wType;
   if (wType > kMagicTypeSummon)
   {
      return FALSE;
   }
#ifndef UNIT_TEST
   if (wType == kMagicTypeSummon)
   {
      int j = gpGlobals->g.lprgMagic[wMagicNum].rgSpecific.wSummonEffect + 10;
      if (gpGlobals->f.fpF != NULL && PAL_MKFGetDecompressedSize(j, gpGlobals->f.fpF) <= 0)
      {
         return FALSE;
      }
   }
   else if (gpGlobals->f.fpFIRE != NULL)
   {
      if (PAL_MKFGetDecompressedSize(gpGlobals->g.lprgMagic[wMagicNum].wEffect, gpGlobals->f.fpFIRE) <= 0)
      {
         return FALSE;
      }
   }
#endif
   return TRUE;
}

static WORD
SKILL_FindObjectByName(
   LPCWSTR         szCHS,
   LPCWSTR         szCHT
)
{
   int i, pass;
   if (szCHS == NULL && szCHT == NULL)
   {
      return 0;
   }

   // Pass 0: Exact match among known learned/level-up magic objects
   // Pass 1: Exact match among valid magic objects (preferring magic object range >= 0x0120)
   // Pass 2: Partial match among known learned/level-up magic objects
   // Pass 3: Partial match among valid magic objects in magic range >= 0x0120
   for (pass = 0; pass < 4; pass++)
   {
      int iStart = (pass == 1 || pass == 3) ? 0x0120 : 1;
      for (i = iStart; i < MAX_OBJECTS; i++)
      {
         LPCWSTR w;
         BOOL fMatch;

         if (!SKILL_IsValidMagicObject((WORD)i))
         {
            continue;
         }
         if ((pass == 0 || pass == 2) && !SKILL_IsKnownMagicObject((WORD)i))
         {
            continue;
         }

         w = PAL_GetWord(i);
         if (w == NULL || w[0] == L'\0')
         {
            continue;
         }

         if (pass < 2)
         {
            fMatch = (szCHS != NULL && wcscmp(w, szCHS) == 0) ||
                     (szCHT != NULL && wcscmp(w, szCHT) == 0);
         }
         else
         {
            fMatch = (szCHS != NULL && SKILL_WcsContains(w, szCHS)) ||
                     (szCHT != NULL && SKILL_WcsContains(w, szCHT));
         }

         if (fMatch)
         {
            return (WORD)i;
         }
      }
   }
   return 0;
}

BOOL
PAL_SkillRedesignEnabled(
   VOID
)
{
   return gConfig.fEnableSkillRedesign;
}

BOOL
PAL_SkillIsRedesignedRole(
   WORD            wPlayerRole
)
{
   return (wPlayerRole == SKILL_ROLE_XIAOYAO ||
           wPlayerRole == SKILL_ROLE_LINGER ||
           wPlayerRole == SKILL_ROLE_YUERU ||
           wPlayerRole == SKILL_ROLE_ANU);
}

BOOL
PAL_SkillIsExtObjectID(
   WORD            wObjectID
)
{
   if (wObjectID == 0xFFFF || (wObjectID & SKILL_EXT_ID_BASE) == 0)
   {
      return FALSE;
   }
   return ((wObjectID & SKILL_EXT_ID_MASK) < kSkillCount);
}

SKILLID
PAL_SkillIDFromObjectID(
   WORD            wObjectID
)
{
   return (SKILLID)(wObjectID & SKILL_EXT_ID_MASK);
}

WORD
PAL_SkillObjectIDFromID(
   SKILLID         id
)
{
   return (WORD)(SKILL_EXT_ID_BASE | ((WORD)id & SKILL_EXT_ID_MASK));
}

const SKILLDEF *
PAL_SkillGetDef(
   SKILLID         id
)
{
   if (id < 0 || id >= kSkillCount)
   {
      return NULL;
   }
   return &g_rgSkillDefs[id];
}

VOID
PAL_SkillRedesignReset(
   VOID
)
{
   memset(&g_SkillSave, 0, sizeof(g_SkillSave));
   g_SkillSave.dwMagic = SKILL_SIDECAR_MAGIC;
   g_SkillSave.wVersion = SKILL_SIDECAR_VERSION;
   memset(&g_SkillBattle, 0, sizeof(g_SkillBattle));
   g_fProxiesResolved = FALSE;
   g_iPendingDummyCount = 0;
}

VOID
PAL_SkillRedesignResolveProxies(
   VOID
)
{
   int i;
   memset(g_rgProxyObj, 0, sizeof(g_rgProxyObj));

   for (i = 0; i < kSkillCount; i++)
   {
      g_rgProxyObj[i] = SKILL_FindObjectByName(
         g_rgSkillDefs[i].szProxyCHS,
         g_rgSkillDefs[i].szProxyCHT);
   }
   g_fProxiesResolved = TRUE;
}

static INT
SKILL_GetProfTierGroup(
   const SKILLDEF *def
)
{
   if (def == NULL || def->school == kSchoolSupport)
   {
      return -1;
   }
   if (def->tier == kSkillTierSingle || def->tier == kSkillTierAll)
   {
      return 0; // Basic tier (Single + All shared -> 1000)
   }
   if (def->tier == kSkillTierAdvSingle || def->tier == kSkillTierAdvAll)
   {
      return 1; // Advanced tier (AdvSingle + AdvAll shared -> 1500)
   }
   return -1;
}

static BOOL
SKILL_SharesProfGroup(
   const SKILLDEF *a,
   const SKILLDEF *b
)
{
   INT ga = SKILL_GetProfTierGroup(a);
   if (ga < 0 || b == NULL)
   {
      return FALSE;
   }
   return (a->wRole == b->wRole &&
           a->school == b->school &&
           ga == SKILL_GetProfTierGroup(b));
}

static VOID
SKILL_SyncAllSharedProficiencies(
   VOID
)
{
   int i, j;
   for (i = 0; i < kSkillCount; i++)
   {
      const SKILLDEF *di = &g_rgSkillDefs[i];
      WORD wMax;
      if (SKILL_GetProfTierGroup(di) < 0)
      {
         continue;
      }
      wMax = g_SkillSave.wProficiency[i];
      for (j = 0; j < kSkillCount; j++)
      {
         if (SKILL_SharesProfGroup(di, &g_rgSkillDefs[j]) &&
             g_SkillSave.wProficiency[j] > wMax)
         {
            wMax = g_SkillSave.wProficiency[j];
         }
      }
      for (j = 0; j < kSkillCount; j++)
      {
         if (SKILL_SharesProfGroup(di, &g_rgSkillDefs[j]))
         {
            g_SkillSave.wProficiency[j] = wMax;
         }
      }
   }
}

BOOL
PAL_SkillRedesignLoadSidecarFile(
   LPCSTR          szFilePath
)
{
   FILE *fp;
   SKILLREDESIGNSAVE tmp;
   size_t n;

   PAL_SkillRedesignReset();
   if (szFilePath == NULL || szFilePath[0] == '\0')
   {
      return FALSE;
   }

   fp = fopen(szFilePath, "rb");
   if (fp == NULL)
   {
      return FALSE;
   }

   memset(&tmp, 0, sizeof(tmp));
   n = fread(&tmp, 1, sizeof(tmp), fp);
   fclose(fp);

   if (tmp.dwMagic != SKILL_SIDECAR_MAGIC)
   {
      return FALSE;
   }
   if (tmp.wVersion == SKILL_SIDECAR_VERSION && n == sizeof(tmp))
   {
      g_SkillSave = tmp;
      SKILL_SyncAllSharedProficiencies();
      // Enforce Li Xiaoyao single-weapon invariant (cannot hold two weapons simultaneously)
      if (gpGlobals != NULL &&
          gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_XIAOYAO] != 0 &&
          g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO] != 0)
      {
         g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO] = 0;
      }
      return TRUE;
   }
   return FALSE;
}

BOOL
PAL_SkillRedesignSaveSidecarFile(
   LPCSTR          szFilePath
)
{
   FILE *fp;
   size_t n;

   if (szFilePath == NULL || szFilePath[0] == '\0')
   {
      return FALSE;
   }

   g_SkillSave.dwMagic = SKILL_SIDECAR_MAGIC;
   g_SkillSave.wVersion = SKILL_SIDECAR_VERSION;

   fp = fopen(szFilePath, "wb");
   if (fp == NULL)
   {
      return FALSE;
   }

   n = fwrite(&g_SkillSave, 1, sizeof(g_SkillSave), fp);
   fclose(fp);
   return (n == sizeof(g_SkillSave));
}

BOOL
PAL_SkillRedesignLoadSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   const char *pszFull;
   if (iSaveSlot <= 0)
   {
      PAL_SkillRedesignReset();
      return FALSE;
   }
   pszFull = UTIL_GetFullPathName(szPath, sizeof(szPath), gConfig.pszSavePath, PAL_va(1, "%d.skl", iSaveSlot));
   if (pszFull == NULL)
   {
      PAL_SkillRedesignReset();
      return FALSE;
   }
   return PAL_SkillRedesignLoadSidecarFile(pszFull);
}

BOOL
PAL_SkillRedesignSaveSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   const char *pszOut;
   if (iSaveSlot <= 0)
   {
      return FALSE;
   }
   pszOut = UTIL_CombinePath(szPath, sizeof(szPath), 2, gConfig.pszSavePath, PAL_va(1, "%d.skl", iSaveSlot));
   if (pszOut == NULL)
   {
      return FALSE;
   }
   return PAL_SkillRedesignSaveSidecarFile(pszOut);
}

VOID
PAL_SkillRedesignDeleteSidecar(
   INT             iSaveSlot
)
{
   char szPath[PAL_MAX_PATH];
   const char *pszOut;
   if (iSaveSlot <= 0)
   {
      return;
   }
   pszOut = UTIL_CombinePath(szPath, sizeof(szPath), 2, gConfig.pszSavePath, PAL_va(1, "%d.skl", iSaveSlot));
   if (pszOut != NULL)
   {
      remove(pszOut);
   }
}

VOID
PAL_SkillRedesignBattleStart(
   VOID
)
{
   int i;
   memset(&g_SkillBattle, 0, sizeof(g_SkillBattle));
   PAL_EquipBattleStart();
   g_SkillBattle.fDummyBattle = (g_iPendingDummyCount > 0);
   for (i = 0; i < MAX_PLAYER_ROLES; i++)
   {
      g_SkillBattle.wPlayerSP[i] = SKILL_MAX_SP;
   }
   g_SkillBattle.fLingerSnakeForm = FALSE;

   if (gpGlobals != NULL)
   {
      gpGlobals->rgEquipmentEffect[kBodyPartExtra].rgwSpriteNumInBattle[SKILL_ROLE_LINGER] = 0;
   }

   for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID != 0)
      {
         g_SkillBattle.wEnemyMaxHP[i] = g_Battle.rgEnemy[i].e.wHealth;
         if (!g_SkillBattle.fDummyBattle &&
             (g_Battle.fIsBoss || PAL_EnemyIsBossByObjID(g_Battle.rgEnemy[i].wObjectID)))
         {
            g_SkillBattle.bEnemyFlags[i] |= ENEMY_FLAG_BOSS;
         }
      }
   }
   if (!g_fProxiesResolved)
   {
      PAL_SkillRedesignResolveProxies();
   }

   // Li Xiaoyao (tanky bruiser) enters battle with an initial Defense-based Guardian Shield
   if (gpGlobals != NULL && gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO] > 0)
   {
      WORD wDef = PAL_GetPlayerDefense(SKILL_ROLE_XIAOYAO);
      WORD wInitShield = (WORD)(wDef * 0.80f + 0.5f);
      if (wInitShield < 30) wInitShield = 30;
      PAL_SkillGrantPlayerShield(SKILL_ROLE_XIAOYAO, wInitShield, 5);
   }
}

BOOL
PAL_BattleEnemyIsBoss(
   INT             iEnemySlot
)
{
   if (g_SkillBattle.fDummyBattle)
   {
      return FALSE;
   }
   if (iEnemySlot >= 0 && iEnemySlot < MAX_ENEMIES_IN_TEAM)
   {
      if ((g_SkillBattle.bEnemyFlags[iEnemySlot] & ENEMY_FLAG_BOSS) != 0)
      {
         return TRUE;
      }
      if (g_Battle.rgEnemy[iEnemySlot].wObjectID != 0 &&
          PAL_EnemyIsBossByObjID(g_Battle.rgEnemy[iEnemySlot].wObjectID))
      {
         return TRUE;
      }
   }
   return g_Battle.fIsBoss;
}

LPCWSTR
PAL_SkillGetSchoolShortName(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
)
{
   if (bSchoolSlot == SKILL_SCHOOL_SLOT_SUPPORT)
   {
      return L"辅助";
   }
   if (bSchoolSlot >= SKILL_SCHOOLS_PER_ROLE)
   {
      return L"";
   }
   switch (wPlayerRole)
   {
   case SKILL_ROLE_XIAOYAO:
      return (bSchoolSlot == 0) ? L"剑术" : (bSchoolSlot == 1 ? L"符法" : L"气功");
   case SKILL_ROLE_YUERU:
      return (bSchoolSlot == 0) ? L"武学" : (bSchoolSlot == 1 ? L"鞭法" : L"投掷");
   case SKILL_ROLE_LINGER:
      return (bSchoolSlot == 0) ? L"五行" : (bSchoolSlot == 1 ? (PAL_SkillIsLingerSnakeUnlocked() ? L"梦蛇" : L"双剑") : L"圣灵");
   case SKILL_ROLE_ANU:
      return (bSchoolSlot == 0) ? L"毒术" : (bSchoolSlot == 1 ? L"蛊术" : L"苗刀");
   default:
      return L"仙术";
   }
}

SKILLWEAPONREQ
PAL_SkillGetSchoolWeaponReq(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
)
{
   if (bSchoolSlot == SKILL_SCHOOL_SLOT_SUPPORT)
   {
      return kWeaponReqNone;
   }
   switch (wPlayerRole)
   {
   case SKILL_ROLE_XIAOYAO:
      if (bSchoolSlot == 0) return kWeaponReqSword;
      if (bSchoolSlot == 2) return kWeaponReqBareHand;
      return kWeaponReqNone;
   case SKILL_ROLE_YUERU:
      if (bSchoolSlot == 0) return kWeaponReqSword;
      if (bSchoolSlot == 1) return kWeaponReqWhip;
      return kWeaponReqNone;
   case SKILL_ROLE_LINGER:
      if (bSchoolSlot == 1) return kWeaponReqDualSword;
      if (bSchoolSlot == 2) return kWeaponReqStaff;
      return kWeaponReqNone;
   case SKILL_ROLE_ANU:
      if (bSchoolSlot == 1) return kWeaponReqStaff;
      if (bSchoolSlot == 2) return kWeaponReqBlade;
      return kWeaponReqNone;
   default:
      return kWeaponReqNone;
   }
}

SKILLWEAPONREQ
PAL_SkillDetectWeaponTypeByName(
   LPCWSTR         szWeaponName
)
{
   if (szWeaponName == NULL || szWeaponName[0] == L'\0')
   {
      return kWeaponReqNone;
   }
   if (SKILL_WcsContains(szWeaponName, L"鞭") || SKILL_WcsContains(szWeaponName, L"索"))
   {
      return kWeaponReqWhip;
   }
   if (SKILL_WcsContains(szWeaponName, L"杖") || SKILL_WcsContains(szWeaponName, L"禅") || SKILL_WcsContains(szWeaponName, L"禪"))
   {
      return kWeaponReqStaff;
   }
   // Dual swords (赵灵儿专属): 双剑系、仙女剑，以及兼容原版未改名底包的芙蓉刀/柳月刀
   if (SKILL_WcsContains(szWeaponName, L"仙女剑") || SKILL_WcsContains(szWeaponName, L"仙女劍") ||
       SKILL_WcsContains(szWeaponName, L"芙蓉刀") || SKILL_WcsContains(szWeaponName, L"柳月刀") ||
       ((SKILL_WcsContains(szWeaponName, L"双") || SKILL_WcsContains(szWeaponName, L"雙")) &&
        (SKILL_WcsContains(szWeaponName, L"剑") || SKILL_WcsContains(szWeaponName, L"劍"))))
   {
      return kWeaponReqDualSword;
   }
   // 凤鸣刀 -> 凤鸣剑 (林月如中后期单剑，兼容未改名底包)
   if (SKILL_WcsContains(szWeaponName, L"凤鸣刀") || SKILL_WcsContains(szWeaponName, L"鳳鳴刀"))
   {
      return kWeaponReqSword;
   }
   if (SKILL_WcsContains(szWeaponName, L"刀") || SKILL_WcsContains(szWeaponName, L"刃"))
   {
      return kWeaponReqBlade;
   }
   if (SKILL_WcsContains(szWeaponName, L"剑") || SKILL_WcsContains(szWeaponName, L"劍") ||
       SKILL_WcsContains(szWeaponName, L"莫邪") || SKILL_WcsContains(szWeaponName, L"纯钧") ||
       SKILL_WcsContains(szWeaponName, L"純鈞"))
   {
      return kWeaponReqSword;
   }
   return kWeaponReqNone;
}

static BOOL
SKILL_WeaponMatchesReq(
   WORD            wWeaponObj,
   SKILLWEAPONREQ  req
)
{
   if (req == kWeaponReqNone)
   {
      return TRUE;
   }
   if (req == kWeaponReqBareHand)
   {
      return (wWeaponObj == 0);
   }
   if (wWeaponObj == 0)
   {
      return FALSE;
   }
   return (PAL_SkillDetectWeaponTypeByName(PAL_GetWord(wWeaponObj)) == req);
}

BOOL
PAL_SkillCheckWeaponReqForRole(
   WORD            wPlayerRole,
   SKILLWEAPONREQ  req
)
{
   WORD wMain, wOff;

   if (req == kWeaponReqNone)
   {
      return TRUE;
   }
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }

   wMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
   wOff  = g_SkillSave.wOffhandWeapon[wPlayerRole];

   return SKILL_WeaponMatchesReq(wMain, req) || SKILL_WeaponMatchesReq(wOff, req);
}

BOOL
PAL_SkillRoleHasDualWeaponSlot(
   WORD            wPlayerRole
)
{
   // Li Xiaoyao uses a single weapon slot + default bare-hand Qigong stance;
   // Lin Yueru, Zhao Ling'er, and A'nu use Diablo 2-style Main + Off-hand dual weapon slots.
   return (wPlayerRole == SKILL_ROLE_LINGER ||
           wPlayerRole == SKILL_ROLE_YUERU ||
           wPlayerRole == SKILL_ROLE_ANU);
}

WORD
PAL_SkillGetOffhandWeapon(
   WORD            wPlayerRole
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return 0;
   }
   return g_SkillSave.wOffhandWeapon[wPlayerRole];
}

VOID
PAL_SkillSetOffhandWeapon(
   WORD            wPlayerRole,
   WORD            wItem
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return;
   }
   // Li Xiaoyao cannot equip a second weapon in the off-hand slot (only 1 weapon total;
   // wOffhandWeapon[XIAOYAO] is exclusively reserved for stowing his single sword when in bare-hand stance).
   if (!PAL_SkillRoleHasDualWeaponSlot(wPlayerRole))
   {
      g_SkillSave.wOffhandWeapon[wPlayerRole] = 0;
      return;
   }
   g_SkillSave.wOffhandWeapon[wPlayerRole] = wItem;
}

VOID
PAL_SkillClearXiaoyaoStowedWeapon(
   VOID
)
{
   WORD wStowed;
   if (gpGlobals == NULL)
   {
      g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO] = 0;
      return;
   }
   wStowed = g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO];
   if (wStowed != 0)
   {
      PAL_AddItemToInventory(wStowed, 1);
      g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO] = 0;
   }
}

BOOL
PAL_SkillEquipOffhandWeaponForRole(
   WORD            wPlayerRole,
   WORD            wItem,
   WORD           *pwOutPrevOffhand
)
{
   WORD wOldOff;

   if (pwOutPrevOffhand != NULL)
   {
      *pwOutPrevOffhand = 0;
   }
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }
   if (!PAL_SkillRoleHasDualWeaponSlot(wPlayerRole))
   {
      return FALSE;
   }
   if (wItem != 0 && !PAL_SkillIsItemWeaponForRole(wItem, wPlayerRole))
   {
      return FALSE;
   }

   wOldOff = g_SkillSave.wOffhandWeapon[wPlayerRole];
   if (wItem == wOldOff)
   {
      return FALSE;
   }

   if (wItem != 0)
   {
      if (PAL_GetItemAmount(wItem) <= 0)
      {
         return FALSE;
      }
      PAL_AddItemToInventory(wItem, -1);
   }
   if (wOldOff != 0)
   {
      PAL_AddItemToInventory(wOldOff, 1);
   }

   g_SkillSave.wOffhandWeapon[wPlayerRole] = wItem;
   if (pwOutPrevOffhand != NULL)
   {
      *pwOutPrevOffhand = wOldOff;
   }
   return TRUE;
}

BOOL
PAL_SkillIsLingerSnakeUnlocked(
   VOID
)
{
   return ((g_SkillSave.wUltimateFlags & SKILL_FLAG_LINGER_SNAKE_UNLOCK) != 0);
}

VOID
PAL_SkillUnlockLingerSnake(
   VOID
)
{
   g_SkillSave.wUltimateFlags |= SKILL_FLAG_LINGER_SNAKE_UNLOCK;
}

BOOL
PAL_SkillIsXiaoyaoShushanBasicsUnlocked(
   VOID
)
{
   if ((g_SkillSave.wUltimateFlags &
        (SKILL_FLAG_XY_SHUSHAN_BASICS | SKILL_FLAG_ULT_SHUSHAN)) != 0)
   {
      return TRUE;
   }
   // Backward-compatibility: recognize mid-game saves that already learned Jianxian basics
   if (gpGlobals != NULL)
   {
      INT i;
      for (i = 0; i < MAX_PLAYER_MAGICS; i++)
      {
         WORD wMag = gpGlobals->g.PlayerRoles.rgwMagic[i][SKILL_ROLE_XIAOYAO];
         if (wMag == 345 || wMag == 346 || wMag == 348 || wMag == 349 || wMag == 363)
         {
            return TRUE;
         }
      }
   }
   return FALSE;
}

VOID
PAL_SkillUnlockXiaoyaoShushanBasics(
   VOID
)
{
   g_SkillSave.wUltimateFlags |= SKILL_FLAG_XY_SHUSHAN_BASICS;
}

BOOL
PAL_SkillSwapWeaponsForRole(
   WORD            wPlayerRole
)
{
   WORD wOldMain, wOldOff;
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }
   wOldMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
   wOldOff  = g_SkillSave.wOffhandWeapon[wPlayerRole];
   if (wOldMain == wOldOff)
   {
      return FALSE;
   }
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole] = wOldOff;
   g_SkillSave.wOffhandWeapon[wPlayerRole] = wOldMain;
   PAL_UpdateEquipments();
   return TRUE;
}

static VOID
SKILL_GetWeaponStatBonuses(
   WORD            wItem,
   SHORT          *psAtk,
   SHORT          *psMag,
   SHORT          *psDef,
   SHORT          *psDex,
   SHORT          *psLuck
)
{
   WORD wScript;
   int steps;
   *psAtk = 0; *psMag = 0; *psDef = 0; *psDex = 0; *psLuck = 0;
   if (wItem == 0 || wItem >= MAX_OBJECTS || gpGlobals == NULL)
   {
      return;
   }
   if (PAL_SkillRedesignEnabled())
   {
      const EQUIPSPEC *eq = PAL_EquipFindSpec(wItem);
      if (eq != NULL)
      {
         *psAtk  = eq->sAttack;
         *psMag  = eq->sMagic;
         *psDef  = eq->sDefense;
         *psDex  = eq->sDexterity;
         *psLuck = eq->sFleeRate;
         return;
      }
   }
   if (gpGlobals->g.lprgScriptEntry == NULL)
   {
      return;
   }
   wScript = gpGlobals->g.rgObject[wItem].item.wScriptOnEquip;
   for (steps = 0; steps < 32 && wScript > 0 && wScript < gpGlobals->g.nScriptEntry; steps++, wScript++)
   {
      LPSCRIPTENTRY p = &gpGlobals->g.lprgScriptEntry[wScript];
      if (p->wOperation == 0x0000) break;
      if (p->wOperation == 0x0012 || p->wOperation == 0x0013) continue;
      // Opcode 0x0017 in PAL equip scripts sets equipment bonus: operand[1]=attr, operand[2]=val
      // Opcode 0x0019 / 0x001A kept as fallback for custom/test scripts: operand[0]=attr, operand[1]=val
      if (p->wOperation == 0x0017)
      {
         SHORT val = (SHORT)p->rgwOperand[2];
         switch (p->rgwOperand[1])
         {
         case 0x11: *psAtk  += val; break;
         case 0x12: *psMag  += val; break;
         case 0x13: *psDef  += val; break;
         case 0x14: *psDex  += val; break;
         case 0x15: *psLuck += val; break;
         default: break;
         }
      }
      else if (p->wOperation == 0x0019 || p->wOperation == 0x001A)
      {
         SHORT val = (SHORT)p->rgwOperand[1];
         switch (p->rgwOperand[0])
         {
         case 0x11: *psAtk  += val; break;
         case 0x12: *psMag  += val; break;
         case 0x13: *psDef  += val; break;
         case 0x14: *psDex  += val; break;
         case 0x15: *psLuck += val; break;
         default: break;
         }
      }
   }
}

INT
PAL_SkillChooseWeaponEquipSlot(
   WORD            wPlayerRole,
   WORD            wNewWeapon
)
{
   WORD wMain, wOff;
   SKILLWEAPONREQ newType, mainType, offType;

   if (!PAL_SkillRoleHasDualWeaponSlot(wPlayerRole) || gpGlobals == NULL || wNewWeapon == 0)
   {
      return 0; // Single-weapon role (Li Xiaoyao) always equips to Main hand
   }

   wMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
   wOff  = g_SkillSave.wOffhandWeapon[wPlayerRole];

   newType  = PAL_SkillDetectWeaponTypeByName(PAL_GetWord(wNewWeapon));
   mainType = (wMain != 0) ? PAL_SkillDetectWeaponTypeByName(PAL_GetWord(wMain)) : kWeaponReqNone;
   offType  = (wOff  != 0) ? PAL_SkillDetectWeaponTypeByName(PAL_GetWord(wOff))  : kWeaponReqNone;

   if (newType != kWeaponReqNone)
   {
      // 1. Strict same-type replacement: if already holding this weapon type, ONLY replace that slot
      if (wMain != 0 && mainType == newType)
      {
         return 0;
      }
      if (wOff != 0 && offType == newType)
      {
         return 1;
      }
      // 2. Not holding this weapon type yet: add directly into an empty slot without touching the other type
      if (wMain == 0)
      {
         return 0;
      }
      if (wOff == 0)
      {
         return 1;
      }
      // 3. Only replace a non-typed legacy weapon if one occupies a slot; NEVER overwrite a different typed weapon
      if (mainType == kWeaponReqNone)
      {
         return 0;
      }
      if (offType == kWeaponReqNone)
      {
         return 1;
      }
      return -1;
   }

   if (wMain == 0) return 0;
   if (wOff == 0) return 1;
   return 0;
}

VOID
PAL_SkillGetItemStatBonuses(
   WORD            wItem,
   SHORT          *psAtk,
   SHORT          *psMag,
   SHORT          *psDef,
   SHORT          *psDex,
   SHORT          *psLuck
)
{
   SKILL_GetWeaponStatBonuses(wItem, psAtk, psMag, psDef, psDex, psLuck);
}

static INT SKILL_GetItemBodyPart(WORD wItem);

INT
PAL_SkillGetItemBodyPart(
   WORD            wItem
)
{
   return SKILL_GetItemBodyPart(wItem);
}

VOID
PAL_SkillGetRoleStatsWithWeapon(
   WORD            wPlayerRole,
   WORD            wWeaponObj,
   WORD           *pwAtk,
   WORD           *pwMag,
   WORD           *pwDef,
   WORD           *pwDex,
   WORD           *pwLuck
)
{
   INT iAtk, iMag, iDef, iDex, iLuck;
   SHORT sAtk = 0, sMag = 0, sDef = 0, sDex = 0, sLuck = 0;
   int i;

   if (gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      if (pwAtk)  *pwAtk  = 0;
      if (pwMag)  *pwMag  = 0;
      if (pwDef)  *pwDef  = 0;
      if (pwDex)  *pwDex  = 0;
      if (pwLuck) *pwLuck = 0;
      return;
   }

   iAtk  = (INT)gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole];
   iMag  = (INT)gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole];
   iDef  = (INT)gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole];
   iDex  = (INT)gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole];
   iLuck = (INT)gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole];

   for (i = 0; i <= MAX_PLAYER_EQUIPMENTS; i++)
   {
      if (i == kBodyPartHand) continue;
      iAtk  += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwAttackStrength[wPlayerRole];
      iMag  += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwMagicStrength[wPlayerRole];
      iDef  += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwDefense[wPlayerRole];
#ifdef PAL_CLASSIC
      iDex  += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwDexterity[wPlayerRole];
#else
      if (i <= MAX_PLAYER_EQUIPMENTS - 1)
      {
         iDex += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwDexterity[wPlayerRole];
      }
#endif
      iLuck += (SHORT)gpGlobals->rgEquipmentEffect[i].rgwFleeRate[wPlayerRole];
   }

   SKILL_GetWeaponStatBonuses(wWeaponObj, &sAtk, &sMag, &sDef, &sDex, &sLuck);
   iAtk  += sAtk;
   iMag  += sMag;
   iDef  += sDef;
   iDex  += sDex;
   iLuck += sLuck;

   if (iAtk  < 0) iAtk  = 0;
   if (iMag  < 0) iMag  = 0;
   if (iDef  < 0) iDef  = 0;
   if (iDex  < 0) iDex  = 0;
   if (iLuck < 0) iLuck = 0;

   // Apply Li Xiaoyao bare-hand Qigong defense stance (+20% Defense when weapon == 0)
   if (PAL_SkillRedesignEnabled() && wPlayerRole == SKILL_ROLE_XIAOYAO && wWeaponObj == 0)
   {
      iDef += iDef / 5;
   }
   // Apply Zhao Ling'er Snake Form battle bonuses if currently transformed
   if (PAL_SkillRedesignEnabled() && gpGlobals->fInBattle &&
       wPlayerRole == SKILL_ROLE_LINGER && g_SkillBattle.fLingerSnakeForm)
   {
      iAtk += iAtk / 4;
      iDef += iDef / 4;
      iDex += iDex / 5;
   }

   if (pwAtk)  *pwAtk  = (WORD)iAtk;
   if (pwMag)  *pwMag  = (WORD)iMag;
   if (pwDef)  *pwDef  = (WORD)iDef;
   if (pwDex)  *pwDex  = (WORD)iDex;
   if (pwLuck) *pwLuck = (WORD)iLuck;
}

static FLOAT
SKILL_ScoreWeaponForSkill(
   WORD            wItem,
   WORD            wPlayerRole,
   const SKILLDEF *def
)
{
   SHORT atk, mag, sdef, dex, luck;
   SKILL_GetWeaponStatBonuses(wItem, &atk, &mag, &sdef, &dex, &luck);

   // Xiaoyao bare-hand stance grants +20% total Defense (valuable for Qigong / Qi Heal)
   if (wPlayerRole == SKILL_ROLE_XIAOYAO && wItem == 0 && gpGlobals != NULL)
   {
      INT iTotalDef = (INT)gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole];
      int part;
      for (part = 0; part <= MAX_PLAYER_EQUIPMENTS; part++)
      {
         if (part == kBodyPartHand) continue;
         iTotalDef += (SHORT)gpGlobals->rgEquipmentEffect[part].rgwDefense[wPlayerRole];
      }
      if (iTotalDef > 0)
      {
         sdef += (SHORT)(iTotalDef / 5);
      }
   }

   if (def == NULL)
   {
      return (FLOAT)atk;
   }

   switch (def->school)
   {
   case kSchoolThrow:
      return dex * 1.04f + luck * 0.45f;
   case kSchoolTalisman:
      return mag * 1.32f + luck * 0.15f;
   case kSchoolLinMartial:
      return mag * 1.12f + dex * 0.15f;
   case kSchoolHolyBless:
      return mag * 1.0f + sdef * 0.25f;
   case kSchoolFiveElem:
   case kSchoolPoison:
      return mag * 1.0f;
   case kSchoolGu:
      return mag * 1.0f + luck * 0.15f;
   case kSchoolQigong:
      return sdef * 0.80f + atk * 0.25f;
   case kSchoolSword:
   case kSchoolWhip:
   case kSchoolSnakePhys:
      return atk * 1.0f + dex * 0.30f;
   case kSchoolMiaoBlade:
      return atk * 1.32f + dex * 0.30f;
   case kSchoolSupport:
      if (def->id == kSkillXY_HealQi || def->id == kSkillXY_HealIceHeart)
         return sdef * 1.20f + mag * 0.10f;
      if (def->id == kSkillYR_HealEmergency)
         return dex * 1.45f;
      if (def->id == kSkillLE_HealYuanling || def->id == kSkillLE_HealWuqi)
         return mag * 1.0f + sdef * 0.25f;
      if (def->id == kSkillLE_HealGuanyin || def->id == kSkillLE_Revive)
         return mag * 1.0f;
      return mag * 1.0f + luck * 0.30f;
   default:
      return (FLOAT)(atk + mag);
   }
}

BOOL
PAL_SkillAutoActivateWeaponForSkill(
   WORD            wPlayerRole,
   SKILLID         id
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   WORD wMain, wOff;

   if (def == NULL || wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }

   wMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
   wOff  = g_SkillSave.wOffhandWeapon[wPlayerRole];

   if (def->weaponReq != kWeaponReqNone)
   {
      if (SKILL_WeaponMatchesReq(wMain, def->weaponReq))
      {
         return TRUE;
      }
      if (SKILL_WeaponMatchesReq(wOff, def->weaponReq))
      {
         PAL_SkillSwapWeaponsForRole(wPlayerRole);
         return TRUE;
      }
      return FALSE;
   }

   // Universal / Support skill: auto-select whichever of Main / Off-hand gives better stat score
   if (wMain != wOff)
   {
      FLOAT flMain = SKILL_ScoreWeaponForSkill(wMain, wPlayerRole, def);
      FLOAT flOff  = SKILL_ScoreWeaponForSkill(wOff, wPlayerRole, def);
      if (flOff > flMain + 0.01f)
      {
         PAL_SkillSwapWeaponsForRole(wPlayerRole);
      }
   }
   return TRUE;
}

SKILLCOSTTYPE
PAL_SkillGetCostType(
   SKILLID         id
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   if (def == NULL)
   {
      return kSkillCostMP;
   }
   switch (def->school)
   {
   case kSchoolSword:
   case kSchoolWhip:
   case kSchoolThrow:
   case kSchoolSnakePhys:
   case kSchoolMiaoBlade:
      return kSkillCostSP;
   case kSchoolQigong:
      return kSkillCostShieldHP;
   default:
      return kSkillCostMP;
   }
}

WORD
PAL_SkillGetResourceCost(
   SKILLID         id,
   WORD            wRoleLevel,
   WORD            wRoleMaxHP
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   SKILLCOSTTYPE costType;

   if (def == NULL)
   {
      return 0;
   }

   costType = PAL_SkillGetCostType(id);

   if (costType == kSkillCostSP)
   {
      switch (def->tier)
      {
      case kSkillTierSingle:    return 20;
      case kSkillTierAdvSingle: return 30;
      case kSkillTierAll:       return 30;
      case kSkillTierAdvAll:    return 45;
      case kSkillTierUltimate:  return 75;
      default:                  return 25;
      }
   }

   if (costType == kSkillCostShieldHP)
   {
      WORD wPct, wMin, wAmt;
      switch (def->tier)
      {
      case kSkillTierSingle:    wPct = 6;  wMin = 25;  break;
      case kSkillTierAdvSingle: wPct = 10; wMin = 45;  break;
      case kSkillTierAll:       wPct = 8;  wMin = 35;  break;
      case kSkillTierAdvAll:    wPct = 12; wMin = 65;  break;
      case kSkillTierUltimate:  wPct = 18; wMin = 100; break;
      default:                  wPct = 8;  wMin = 30;  break;
      }
      wAmt = (WORD)(((DWORD)wRoleMaxHP * wPct) / 100);
      return (wAmt < wMin) ? wMin : wAmt;
   }

   return PAL_SkillGetCostMP(id, wRoleLevel);
}

BOOL
PAL_SkillCanAfford(
   SKILLID         id,
   WORD            wPlayerRole
)
{
   WORD wLevel, wMaxHP, wCost;
   SKILLCOSTTYPE costType;

   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }

   if (id == kSkillXY_JiuShen && !g_SkillBattle.fDummyBattle && g_SkillBattle.fJiuShenUsedInBattle)
   {
      return FALSE;
   }

   wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
   if (wLevel == 0) wLevel = 1;
   wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
   costType = PAL_SkillGetCostType(id);
   wCost = PAL_SkillGetResourceCost(id, wLevel, wMaxHP);

   switch (costType)
   {
   case kSkillCostSP:
      return (g_SkillBattle.wPlayerSP[wPlayerRole] >= wCost);
   case kSkillCostShieldHP:
      // Can always cast Qigong if Shield >= cost OR (Shield + HP > 1, leaves at least 1 HP)
      return (g_SkillBattle.wPlayerShield[wPlayerRole] >= wCost ||
              gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 1);
   case kSkillCostMP:
   default:
      return (gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] >= wCost);
   }
}

VOID
PAL_SkillDeductCost(
   SKILLID         id,
   WORD            wPlayerRole
)
{
   WORD wLevel, wMaxHP, wCost;
   SKILLCOSTTYPE costType;

   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return;
   }

   wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
   if (wLevel == 0) wLevel = 1;
   wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
   costType = PAL_SkillGetCostType(id);
   wCost = PAL_SkillGetResourceCost(id, wLevel, wMaxHP);

   switch (costType)
   {
   case kSkillCostSP:
      g_SkillBattle.wPlayerSP[wPlayerRole] =
         (g_SkillBattle.wPlayerSP[wPlayerRole] > wCost)
            ? (WORD)(g_SkillBattle.wPlayerSP[wPlayerRole] - wCost)
            : 0;
      break;

   case kSkillCostShieldHP:
   {
      WORD wRem = PAL_SkillAbsorbPlayerShield(wPlayerRole, wCost);
      if (wRem > 0)
      {
         WORD wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole];
         if (wCurHP > wRem + 1)
         {
            gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = (WORD)(wCurHP - wRem);
         }
         else if (wCurHP > 1)
         {
            gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = 1;
         }
      }
      break;
   }

   case kSkillCostMP:
   default:
      gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] =
         (gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] > wCost)
            ? (WORD)(gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] - wCost)
            : 0;
      break;
   }
}

WORD
PAL_SkillGetPlayerSP(
   WORD            wPlayerRole
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return 0;
   }
   return g_SkillBattle.wPlayerSP[wPlayerRole];
}

VOID
PAL_SkillAddPlayerSP(
   WORD            wPlayerRole,
   INT             iDelta
)
{
   INT iNext;
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return;
   }
   iNext = (INT)g_SkillBattle.wPlayerSP[wPlayerRole] + iDelta;
   if (iNext < 0) iNext = 0;
   if (iNext > SKILL_MAX_SP) iNext = SKILL_MAX_SP;
   g_SkillBattle.wPlayerSP[wPlayerRole] = (WORD)iNext;
}

WORD
PAL_SkillGetShieldCap(
   WORD            wPlayerRole
)
{
   WORD wDef, wMaxHP, wCap;
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return 999;
   }
   wDef = PAL_GetPlayerDefense(wPlayerRole);
   wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
   if (wDef == 0 && wMaxHP == 0)
   {
      return 999;
   }
   wCap = (WORD)(wDef * 1.50f + 0.5f);
   if (wCap < 80) wCap = 80;
   if (wMaxHP > 0 && wCap > wMaxHP) wCap = wMaxHP;
   return wCap;
}

VOID
PAL_SkillOnPlayerDefend(
   WORD            wPlayerRole
)
{
   WORD wMaxMP, wMPAdd, wDef, wShieldAmt;
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return;
   }
   // Recover +45 SP
   PAL_SkillAddPlayerSP(wPlayerRole, 45);

   // Recover +10% MaxMP (min 15)
   wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole];
   wMPAdd = (WORD)(wMaxMP / 10);
   if (wMPAdd < 15) wMPAdd = 15;
   if (gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] + wMPAdd > wMaxMP)
   {
      gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] = wMaxMP;
   }
   else
   {
      gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] = (WORD)(gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] + wMPAdd);
   }

   // Grant Defense-based guard shield (0.55x Defense for 3 turns)
   wDef = PAL_GetPlayerDefense(wPlayerRole);
   wShieldAmt = (WORD)(wDef * 0.55f + 0.5f);
   if (wShieldAmt < 25) wShieldAmt = 25;
   PAL_SkillGrantPlayerShield(wPlayerRole, wShieldAmt, 3);
}

BOOL
PAL_SkillIsLingerSnakeForm(
   VOID
)
{
   return g_SkillBattle.fLingerSnakeForm;
}

VOID
PAL_SkillSetLingerSnakeForm(
   BOOL            fEnable
)
{
   if (fEnable && !PAL_SkillIsLingerSnakeUnlocked())
   {
      return;
   }
   if (g_SkillBattle.fLingerSnakeForm == fEnable)
   {
      return;
   }
   g_SkillBattle.fLingerSnakeForm = fEnable;

   if (gpGlobals == NULL)
   {
      return;
   }

   if (fEnable)
   {
      // Look up Ling'er's snake battle sprite ID from vanilla MengShe script (0x0031 operand 0),
      // falling back directly to PAL98 MengShe sprite F[5].
      WORD wProxy = PAL_SkillGetProxyObjectID(kSkillLE_BuffMengShe, 99);
      WORD wSnakeSprite = 0;
      if (wProxy != 0 && wProxy < MAX_OBJECTS && gpGlobals->g.lprgScriptEntry != NULL)
      {
         WORD cur = gpGlobals->g.rgObject[wProxy].magic.wScriptOnSuccess;
         int steps;
         for (steps = 0; steps < 32 && cur > 0 && cur < (WORD)gpGlobals->g.nScriptEntry; steps++, cur++)
         {
            LPSCRIPTENTRY p = &gpGlobals->g.lprgScriptEntry[cur];
            if (p->wOperation == 0x0000) break;
            if (p->wOperation == 0x0031)
            {
               wSnakeSprite = p->rgwOperand[0];
               break;
            }
         }
      }
      if (wSnakeSprite == 0)
      {
         wSnakeSprite = 5;
      }
      gpGlobals->rgEquipmentEffect[kBodyPartExtra].rgwSpriteNumInBattle[SKILL_ROLE_LINGER] = wSnakeSprite;
   }
   else
   {
      gpGlobals->rgEquipmentEffect[kBodyPartExtra].rgwSpriteNumInBattle[SKILL_ROLE_LINGER] = 0;
   }
}

WORD
PAL_SkillGetRoleExtraAttackBonus(
   WORD            wPlayerRole,
   WORD            wBaseAttack
)
{
   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || !gpGlobals->fInBattle)
   {
      return 0;
   }
   if (wPlayerRole == SKILL_ROLE_LINGER && g_SkillBattle.fLingerSnakeForm)
   {
      return (WORD)(wBaseAttack / 4); // +25% Attack in Snake Form
   }
   return 0;
}

WORD
PAL_SkillGetRoleExtraDefenseBonus(
   WORD            wPlayerRole,
   WORD            wBaseDefense
)
{
   WORD wBonus = 0;
   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return 0;
   }
   // Li Xiaoyao Bare-Hand Stance (收剑守势): +20% Defense
   if (wPlayerRole == SKILL_ROLE_XIAOYAO &&
       gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_XIAOYAO] == 0)
   {
      wBonus = (WORD)(wBonus + wBaseDefense / 5);
   }
   // Zhao Ling'er Snake Form: +25% Defense (in battle)
   if (gpGlobals->fInBattle && wPlayerRole == SKILL_ROLE_LINGER && g_SkillBattle.fLingerSnakeForm)
   {
      wBonus = (WORD)(wBonus + wBaseDefense / 4);
   }
   return wBonus;
}

WORD
PAL_SkillGetRoleExtraDexterityBonus(
   WORD            wPlayerRole,
   WORD            wBaseDexterity
)
{
   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || !gpGlobals->fInBattle)
   {
      return 0;
   }
   if (wPlayerRole == SKILL_ROLE_LINGER && g_SkillBattle.fLingerSnakeForm)
   {
      return (WORD)(wBaseDexterity / 5); // +20% Dexterity in Snake Form
   }
   return 0;
}

BOOL
PAL_SkillIsSchoolEnabledForRole(
   WORD            wPlayerRole,
   BYTE            bSchoolSlot
)
{
   SKILLWEAPONREQ req;
   if (wPlayerRole == SKILL_ROLE_XIAOYAO &&
       (bSchoolSlot == 0 || bSchoolSlot == 1) &&
       !PAL_SkillIsXiaoyaoShushanBasicsUnlocked())
   {
      return FALSE;
   }
   req = PAL_SkillGetSchoolWeaponReq(wPlayerRole, bSchoolSlot);
   return PAL_SkillCheckWeaponReqForRole(wPlayerRole, req);
}

static INT
SKILL_GetItemBodyPart(
   WORD            wItem
)
{
   WORD wScript;
   int steps;

   if (wItem == 0 || wItem >= MAX_OBJECTS || gpGlobals == NULL)
   {
      return -1;
   }
   if (PAL_SkillRedesignEnabled())
   {
      const EQUIPSPEC *eq = PAL_EquipFindSpec(wItem);
      if (eq != NULL)
      {
         return (INT)eq->bBodyPart;
      }
   }
   if (!(gpGlobals->g.rgObject[wItem].item.wFlags & kItemFlagEquipable))
   {
      return -1;
   }

   wScript = gpGlobals->g.rgObject[wItem].item.wScriptOnEquip;
   if (gpGlobals->g.lprgScriptEntry != NULL && wScript != 0)
   {
      for (steps = 0; steps < 32 && wScript < gpGlobals->g.nScriptEntry; steps++, wScript++)
      {
         SCRIPTENTRY *p = &gpGlobals->g.lprgScriptEntry[wScript];
         if (p->wOperation == 0)
         {
            break;
         }
         if (p->wOperation == 0x0018)
         {
            return (INT)(p->rgwOperand[0] - 0x0B);
         }
      }
   }

   return -1;
}

static BOOL
SKILL_IsItemHandWeapon(
   WORD            wItem
)
{
   INT iPart = SKILL_GetItemBodyPart(wItem);
   if (iPart >= 0)
   {
      return (iPart == kBodyPartHand);
   }
   // Fallback name heuristic if script table unavailable (e.g. unit tests)
   return (PAL_SkillDetectWeaponTypeByName(PAL_GetWord(wItem)) != kWeaponReqNone);
}

WORD
PAL_SkillGetItemRequiredLevelByName(
   LPCWSTR         szItemName
)
{
   static const LPCWSTR c_rgszUltimateGear[] = {
      // Ultimate weapons (strictly 1 ultimate weapon per line)
      L"太极剑", L"太極劍", L"无尘剑", L"無塵劍",
      L"女娲双剑", L"女媧雙劍", L"白玉龙骨鞭", L"白玉龍骨鞭",
      L"天蛇杖", L"冥蛇杖",
      L"巫月神刀",
      // Ultimate headgears
      L"冲天冠", L"沖天冠", L"金凤云冠", L"金鳳雲冠",
      L"梦华天蛇冠", L"夢華天蛇冠", L"白苗银冠", L"白苗銀冠",
      // Ultimate cloaks
      L"龙纹披风", L"龍紋披風", L"玄女霓裳",
      L"圣灵披风", L"聖靈披風", L"凤纹披风", L"鳳紋披風",
      // Ultimate armors (Four Sacred Beasts)
      L"青龙宝甲", L"青龍寶甲", L"白虎之铠", L"白虎之鎧",
      L"玄武战袍", L"玄武戰袍", L"朱雀战衣", L"朱雀戰衣",
      // Ultimate boots
      L"步云靴", L"步雲靴", L"凌波神靴",
      L"莲花靴", L"蓮花靴", L"魅影神靴",
      // Ultimate accessories (including early-obtainable Shushan / Shenggu items)
      L"寿葫芦", L"壽葫蘆", L"乾坤镜", L"乾坤鏡",
      L"圣灵珠", L"聖靈珠", L"金罡珠", L"青龙碧血玉", L"青龍碧血玉"
   };
   INT i;

   if (!PAL_SkillRedesignEnabled() || szItemName == NULL || szItemName[0] == L'\0')
   {
      return 0;
   }

   for (i = 0; i < (INT)(sizeof(c_rgszUltimateGear) / sizeof(c_rgszUltimateGear[0])); i++)
   {
      if (SKILL_WcsContains(szItemName, c_rgszUltimateGear[i]))
      {
         return SKILL_ULTIMATE_EQUIP_LEVEL;
      }
   }

   return 0;
}

static BOOL
SKILL_IsTrimSpace(
   WCHAR           ch
)
{
   return (ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n' || ch == 0x3000);
}

static BOOL
SKILL_WcsEqTrimmed(
   LPCWSTR         szText,
   LPCWSTR         szTarget
)
{
   size_t lenText, lenTarget;

   if (szText == NULL || szTarget == NULL)
   {
      return FALSE;
   }

   while (*szText != L'\0' && SKILL_IsTrimSpace(*szText))
   {
      szText++;
   }

   lenText = wcslen(szText);
   while (lenText > 0 && SKILL_IsTrimSpace(szText[lenText - 1]))
   {
      lenText--;
   }

   lenTarget = wcslen(szTarget);
   if (lenText != lenTarget)
   {
      return FALSE;
   }

   return (wcsncmp(szText, szTarget, lenTarget) == 0);
}

LPCBITMAPRLE
PAL_SkillGetCustomItemBitmapByName(
   LPCWSTR         szItemName,
   INT            *piOutSize
)
{
   typedef struct tagEQUIPICONENTRY
   {
      LPCWSTR       rgszNames[4];
      LPCBITMAPRLE  lpRLE;
      INT           iSize;
   } EQUIPICONENTRY;

   static const EQUIPICONENTRY c_rgIcons[] = {
      // 10 core brand-new redesigned equipment items (equipment_redesign.md)
      { { L"桃木杖", NULL, NULL, NULL },
        c_rgbEquipIcon_Taomuzhang, (INT)sizeof(c_rgbEquipIcon_Taomuzhang) },
      { { L"灵木杖", L"靈木杖", NULL, NULL },
        c_rgbEquipIcon_Lingmuzhang, (INT)sizeof(c_rgbEquipIcon_Lingmuzhang) },
      { { L"女娲双剑", L"女媧雙劍", NULL, NULL },
        c_rgbEquipIcon_NuwaShuangjian, (INT)sizeof(c_rgbEquipIcon_NuwaShuangjian) },
      { { L"白玉龙骨鞭", L"白玉龍骨鞭", NULL, NULL },
        c_rgbEquipIcon_BaiyuLonggubian, (INT)sizeof(c_rgbEquipIcon_BaiyuLonggubian) },
      { { L"梦华天蛇冠", L"夢華天蛇冠", NULL, NULL },
        c_rgbEquipIcon_MenghuaTiansheguan, (INT)sizeof(c_rgbEquipIcon_MenghuaTiansheguan) },
      { { L"金凤云冠", L"金鳳雲冠", NULL, NULL },
        c_rgbEquipIcon_JinfengYunguan, (INT)sizeof(c_rgbEquipIcon_JinfengYunguan) },
      { { L"白苗银冠", L"白苗銀冠", NULL, NULL },
        c_rgbEquipIcon_BaimiaoYinguan, (INT)sizeof(c_rgbEquipIcon_BaimiaoYinguan) },
      { { L"玄女霓裳", NULL, NULL, NULL },
        c_rgbEquipIcon_XuannvNishang, (INT)sizeof(c_rgbEquipIcon_XuannvNishang) },
      { { L"凌波神靴", NULL, NULL, NULL },
        c_rgbEquipIcon_LingboShenxue, (INT)sizeof(c_rgbEquipIcon_LingboShenxue) },
      { { L"青龙碧血玉", L"青龍碧血玉", NULL, NULL },
        c_rgbEquipIcon_QinglongBixueyu, (INT)sizeof(c_rgbEquipIcon_QinglongBixueyu) },
      // 6 blade-to-sword / dual-sword redraws (equipment_redesign.md Section 3)
      { { L"短剑", L"短劍", L"短刀", NULL },
        c_rgbEquipIcon_Duanjian, (INT)sizeof(c_rgbEquipIcon_Duanjian) },
      { { L"重铁剑", L"重鐵劍", L"大刀", NULL },
        c_rgbEquipIcon_Zhongtiejian, (INT)sizeof(c_rgbEquipIcon_Zhongtiejian) },
      { { L"红缨剑", L"紅纓劍", L"红缨刀", L"紅纓刀" },
        c_rgbEquipIcon_Hongyingjian, (INT)sizeof(c_rgbEquipIcon_Hongyingjian) },
      { { L"芙蓉双剑", L"芙蓉雙劍", L"芙蓉刀", NULL },
        c_rgbEquipIcon_FurongShuangjian, (INT)sizeof(c_rgbEquipIcon_FurongShuangjian) },
      { { L"柳月双剑", L"柳月雙劍", L"柳月刀", NULL },
        c_rgbEquipIcon_LiuyueShuangjian, (INT)sizeof(c_rgbEquipIcon_LiuyueShuangjian) },
      { { L"凤鸣剑", L"鳳鳴劍", L"凤鸣刀", L"鳳鳴刀" },
        c_rgbEquipIcon_Fengmingjian, (INT)sizeof(c_rgbEquipIcon_Fengmingjian) },
      // 5 Batch-2 brand-new stage progression items (whips & cloaks)
      { { L"银丝软鞭", L"銀絲軟鞭", NULL, NULL },
        c_rgbEquipIcon_YinsiRuanbian, (INT)sizeof(c_rgbEquipIcon_YinsiRuanbian) },
      { { L"赤练鞭", L"赤練鞭", NULL, NULL },
        c_rgbEquipIcon_ChilianBian, (INT)sizeof(c_rgbEquipIcon_ChilianBian) },
      { { L"素纱披肩", L"素紗披肩", NULL, NULL },
        c_rgbEquipIcon_SushaPijian, (INT)sizeof(c_rgbEquipIcon_SushaPijian) },
      { { L"青莲披纱", L"青蓮披紗", NULL, NULL },
        c_rgbEquipIcon_QinglianPisha, (INT)sizeof(c_rgbEquipIcon_QinglianPisha) },
      { { L"飞燕披风", L"飛燕披風", NULL, NULL },
        c_rgbEquipIcon_FeiyanPifeng, (INT)sizeof(c_rgbEquipIcon_FeiyanPifeng) },
      // 5 Batch-2 renamed armor/cloak/boot redraws (de-Buddhist & feminine soft-armor reworks)
      { { L"锦绣衣", L"錦繡衣", L"罗汉袍", L"羅漢袍" },
        c_rgbEquipIcon_Jinxiuyi, (INT)sizeof(c_rgbEquipIcon_Jinxiuyi) },
      { { L"银鳞软甲", L"銀鱗軟甲", L"铁鳞甲", L"鐵鱗甲" },
        c_rgbEquipIcon_YinlinRuanjia, (INT)sizeof(c_rgbEquipIcon_YinlinRuanjia) },
      { { L"云纹鹤氅", L"雲紋鶴氅", L"菩提袈裟", NULL },
        c_rgbEquipIcon_YunwenHechang, (INT)sizeof(c_rgbEquipIcon_YunwenHechang) },
      { { L"青云履", L"青雲履", L"武僧靴", NULL },
        c_rgbEquipIcon_Qingyunlv, (INT)sizeof(c_rgbEquipIcon_Qingyunlv) },
      { { L"银铃履", L"銀鈴履", L"铁履", L"鐵履" },
        c_rgbEquipIcon_Yinlinglv, (INT)sizeof(c_rgbEquipIcon_Yinlinglv) }
   };

   INT i, j;

   if (piOutSize != NULL)
   {
      *piOutSize = 0;
   }

   if (!PAL_SkillRedesignEnabled() || szItemName == NULL || szItemName[0] == L'\0')
   {
      return NULL;
   }

   for (i = 0; i < (INT)(sizeof(c_rgIcons) / sizeof(c_rgIcons[0])); i++)
   {
      for (j = 0; j < 4 && c_rgIcons[i].rgszNames[j] != NULL; j++)
      {
         if (SKILL_WcsEqTrimmed(szItemName, c_rgIcons[i].rgszNames[j]))
         {
            if (piOutSize != NULL)
            {
               *piOutSize = c_rgIcons[i].iSize;
            }
            return c_rgIcons[i].lpRLE;
         }
      }
   }

   return NULL;
}

INT
PAL_SkillLoadItemBitmap(
   WORD            wObjectID,
   LPBYTE          lpBuffer,
   INT             iBufferSize
)
{
   if (lpBuffer == NULL || iBufferSize <= 0)
   {
      return -1;
   }

   if (PAL_SkillRedesignEnabled() && wObjectID != 0)
   {
      INT iCustomSize = 0;
      LPCBITMAPRLE lpCustom = PAL_SkillGetCustomItemBitmapByName(PAL_GetWord(wObjectID), &iCustomSize);
      if (lpCustom != NULL && iCustomSize > 0 && iCustomSize <= iBufferSize)
      {
         memcpy(lpBuffer, lpCustom, (size_t)iCustomSize);
         return iCustomSize;
      }
   }

   if (gpGlobals != NULL && gpGlobals->f.fpBALL != NULL && wObjectID < MAX_OBJECTS)
   {
      return PAL_MKFReadChunk(lpBuffer, iBufferSize,
         gpGlobals->g.rgObject[wObjectID].item.wBitmap, gpGlobals->f.fpBALL);
   }

   return -1;
}

BOOL
PAL_SkillIsItemFivePoisonBeadByName(
   LPCWSTR         szItemName
)
{
   return SKILL_WcsContains(szItemName, L"五毒珠");
}

WORD
PAL_SkillGetRolePoisonDamageBonusPct(
   WORD            wPlayerRole
)
{
   WORD wWear;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return 0;
   }

   wWear = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][wPlayerRole];
   if (wWear != 0 && PAL_SkillIsItemFivePoisonBeadByName(PAL_GetWord(wWear)))
   {
      return SKILL_FIVE_POISON_BEAD_DMG_PCT;
   }

   return 0;
}

INT
PAL_SkillApplyPoisonGearBonus(
   INT             iDamage,
   WORD            wBonusPct
)
{
   if (iDamage <= 0 || wBonusPct == 0)
   {
      return iDamage;
   }
   return (INT)((FLOAT)iDamage * (100.0f + (FLOAT)wBonusPct) / 100.0f + 0.5f);
}

VOID
PAL_SkillPostUpdateEquipments(
   VOID
)
{
   int i;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < MAX_PLAYER_ROLES; i++)
   {
      WORD wWear = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][i];
      WORD wHand = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][i];

      if (wWear != 0 && PAL_SkillIsItemFivePoisonBeadByName(PAL_GetWord(wWear)))
      {
         // Five-Poison Bead rework: 50 poison resistance (instead of 100 full immunity) + 35% poison skill dmg
         gpGlobals->rgEquipmentEffect[kBodyPartWear].rgwPoisonResistance[i] = SKILL_FIVE_POISON_BEAD_RES;
      }

      // Ensure all whips (including custom 白玉龙骨鞭) switch Lin Yueru to her whip battle sprite F[6],
      // all Miao blades switch A'nu to her blade battle sprite F[7], and Zhao Ling'er switches to
      // red-cloak F[9] ONLY when actually wearing 圣灵披风 (kBodyPartBody, slot 1); without 圣灵披风,
      // she remains in pre-cloak F[1] (and battle.c loads her blue-white staff sprite when holding any staff).
      if (wHand != 0)
      {
         LPCWSTR szHand = PAL_GetWord(wHand);
         SKILLWEAPONREQ wt = PAL_SkillDetectWeaponTypeByName(szHand);
         if (i == SKILL_ROLE_YUERU && wt == kWeaponReqWhip)
         {
            gpGlobals->rgEquipmentEffect[kBodyPartHand].rgwSpriteNumInBattle[i] = 6;
         }
         else if (i == SKILL_ROLE_ANU && wt == kWeaponReqBlade)
         {
            gpGlobals->rgEquipmentEffect[kBodyPartHand].rgwSpriteNumInBattle[i] = 7;
         }
      }

      if (i == SKILL_ROLE_LINGER)
      {
         WORD wCloak = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][i];
         if (wCloak != 0 &&
             (SKILL_WcsContains(PAL_GetWord(wCloak), L"圣灵披风") ||
              SKILL_WcsContains(PAL_GetWord(wCloak), L"聖靈披風")))
         {
            gpGlobals->rgEquipmentEffect[kBodyPartBody].rgwSpriteNumInBattle[i] = 9;
         }
         if (g_SkillBattle.fLingerSnakeForm)
         {
            gpGlobals->rgEquipmentEffect[kBodyPartExtra].rgwSpriteNumInBattle[i] = 5;
         }
      }
   }
}

BOOL
PAL_SkillCanRoleEquipWeaponByName(
   LPCWSTR         szWeaponName,
   WORD            wPlayerRole,
   BOOL            fVanillaAllowed
)
{
   SKILLWEAPONREQ wt;

   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (!PAL_SkillRedesignEnabled())
   {
      return fVanillaAllowed;
   }

   wt = PAL_SkillDetectWeaponTypeByName(szWeaponName);
   if (wt == kWeaponReqSword)
   {
      // Single swords: ONLY Li Xiaoyao and Lin Yueru (never Zhao Ling'er or A'nu)
      if (wPlayerRole != SKILL_ROLE_XIAOYAO && wPlayerRole != SKILL_ROLE_YUERU)
      {
         return FALSE;
      }
      // 无尘剑: Lin Yueru exclusive ultimate single sword (paired with Xiaoyao's 太极剑)
      if (SKILL_WcsContains(szWeaponName, L"无尘剑") || SKILL_WcsContains(szWeaponName, L"無塵劍"))
      {
         return (wPlayerRole == SKILL_ROLE_YUERU);
      }
      // Unlock mid/late-game single swords (七星剑/磐龙剑/凤鸣剑) for Lin Yueru
      if (wPlayerRole == SKILL_ROLE_YUERU &&
          (SKILL_WcsContains(szWeaponName, L"七星剑") || SKILL_WcsContains(szWeaponName, L"七星劍") ||
           SKILL_WcsContains(szWeaponName, L"磐龙剑") || SKILL_WcsContains(szWeaponName, L"磐龍劍") ||
           SKILL_WcsContains(szWeaponName, L"凤鸣剑") || SKILL_WcsContains(szWeaponName, L"鳳鳴劍") ||
           SKILL_WcsContains(szWeaponName, L"凤鸣刀") || SKILL_WcsContains(szWeaponName, L"鳳鳴刀")))
      {
         return TRUE;
      }
      return fVanillaAllowed;
   }

   if (wt == kWeaponReqDualSword)
   {
      // Dual swords: exclusive to Zhao Ling'er
      if (wPlayerRole != SKILL_ROLE_LINGER)
      {
         return FALSE;
      }
      return fVanillaAllowed;
   }

   if (wt == kWeaponReqStaff)
   {
      // 冥蛇杖: A'nu exclusive ultimate staff (paired with Ling'er's 天蛇杖)
      if (SKILL_WcsContains(szWeaponName, L"冥蛇杖"))
      {
         return (wPlayerRole == SKILL_ROLE_ANU);
      }
   }

   return fVanillaAllowed;
}

BOOL
PAL_SkillCanRoleEquipFootwearByName(
   LPCWSTR         szItemName,
   WORD            wPlayerRole,
   BOOL            fVanillaAllowed
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (!PAL_SkillRedesignEnabled())
   {
      return fVanillaAllowed;
   }

   // Role-exclusive boots (4-hero endgame & stage differentiation)
   if (SKILL_WcsContains(szItemName, L"魅影神靴") ||
       SKILL_WcsContains(szItemName, L"银铃履") || SKILL_WcsContains(szItemName, L"銀鈴履"))
   {
      return (wPlayerRole == SKILL_ROLE_ANU);
   }
   if (SKILL_WcsContains(szItemName, L"步云靴") || SKILL_WcsContains(szItemName, L"步雲靴") ||
       SKILL_WcsContains(szItemName, L"青云履") || SKILL_WcsContains(szItemName, L"青雲履") ||
       SKILL_WcsContains(szItemName, L"武僧靴"))
   {
      return (wPlayerRole == SKILL_ROLE_XIAOYAO);
   }
   if (SKILL_WcsContains(szItemName, L"凌波神靴"))
   {
      return (wPlayerRole == SKILL_ROLE_YUERU);
   }
   if (SKILL_WcsContains(szItemName, L"莲花靴") || SKILL_WcsContains(szItemName, L"蓮花靴"))
   {
      return (wPlayerRole == SKILL_ROLE_LINGER || wPlayerRole == 3);
   }

   // Lift vanilla barefoot restriction for A'nu on all general footwear
   // (草鞋/木鞋/布靴/绣花鞋/铁履/鹿皮靴/疾风靴/虎皮靴/龙鳞靴)
   if (wPlayerRole == SKILL_ROLE_ANU)
   {
      return TRUE;
   }

   return fVanillaAllowed;
}

BOOL
PAL_SkillCanRoleEquipItem(
   WORD            wItem,
   WORD            wPlayerRole
)
{
   BOOL fVanilla;

   if (wItem == 0 || wItem >= MAX_OBJECTS || wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return FALSE;
   }
   if (!(gpGlobals->g.rgObject[wItem].item.wFlags & kItemFlagEquipable))
   {
      return FALSE;
   }

   fVanilla = ((gpGlobals->g.rgObject[wItem].item.wFlags & (kItemFlagEquipableByPlayerRole_First << wPlayerRole)) != 0);
   if (!PAL_SkillRedesignEnabled())
   {
      return fVanilla;
   }

   {
      const EQUIPSPEC *eq = PAL_EquipFindSpec(wItem);
      if (eq != NULL)
      {
         if (eq->bReqLevel > 0 && gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole] < eq->bReqLevel)
         {
            return FALSE;
         }
         return ((eq->bRoleMask & (1 << wPlayerRole)) != 0);
      }
   }

   {
      LPCWSTR szItemName = PAL_GetWord(wItem);
      WORD wReqLevel = PAL_SkillGetItemRequiredLevelByName(szItemName);
      INT iPart = SKILL_GetItemBodyPart(wItem);
      if (wReqLevel > 0 && gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole] < wReqLevel)
      {
         return FALSE;
      }
      if (iPart == kBodyPartHand || (iPart < 0 && SKILL_IsItemHandWeapon(wItem)))
      {
         return PAL_SkillCanRoleEquipWeaponByName(szItemName, wPlayerRole, fVanilla);
      }
      if (iPart == kBodyPartFeet)
      {
         return PAL_SkillCanRoleEquipFootwearByName(szItemName, wPlayerRole, fVanilla);
      }
   }

   return fVanilla;
}

BOOL
PAL_SkillIsItemWeaponForRole(
   WORD            wItem,
   WORD            wPlayerRole
)
{
   if (!PAL_SkillCanRoleEquipItem(wItem, wPlayerRole))
   {
      return FALSE;
   }
   return SKILL_IsItemHandWeapon(wItem);
}

static BOOL
SKILL_HasStoryInheritance(
   const SKILLDEF *def
)
{
   if (def == NULL)
   {
      return FALSE;
   }
   if (!PAL_StoryRedesignEnabled())
   {
      return TRUE;
   }
   if (def->id == kSkillXY_JiuShen ||
       (def->tier == kSkillTierUltimate &&
        (def->wRole == SKILL_ROLE_XIAOYAO || def->wRole == SKILL_ROLE_YUERU)))
   {
      return (g_SkillSave.wUltimateFlags & SKILL_FLAG_ULT_SHUSHAN) != 0;
   }
   if (def->tier == kSkillTierUltimate &&
       (def->wRole == SKILL_ROLE_LINGER || def->wRole == SKILL_ROLE_ANU))
   {
      return (g_SkillSave.wUltimateFlags & SKILL_FLAG_ULT_TRIAL_CAVE) != 0;
   }
   return TRUE;
}

BOOL
PAL_SkillIsUnlocked(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   if (def == NULL)
   {
      return FALSE;
   }
   if (def->id == kSkillLE_SnakeUlt && !PAL_SkillIsLingerSnakeUnlocked())
   {
      return FALSE;
   }
   if (def->wRole == SKILL_ROLE_XIAOYAO &&
       (def->school == kSchoolSword || def->school == kSchoolTalisman) &&
       !PAL_SkillIsXiaoyaoShushanBasicsUnlocked())
   {
      return FALSE;
   }
   if (!SKILL_HasStoryInheritance(def))
   {
      return FALSE;
   }
   return (wRoleLevel >= def->wUnlockLevel);
}

BOOL
PAL_SkillIsEvolved(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   (void)wRoleLevel;
   if (def == NULL)
   {
      return FALSE;
   }
   return (def->tier == kSkillTierAdvSingle ||
           def->tier == kSkillTierAdvAll ||
           def->tier == kSkillTierUltimate);
}

WORD
PAL_SkillGetProficiency(
   SKILLID         id
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   if (def == NULL)
   {
      return 0;
   }
   if (SKILL_GetProfTierGroup(def) >= 0)
   {
      WORD wMax = g_SkillSave.wProficiency[id];
      int i;
      for (i = 0; i < kSkillCount; i++)
      {
         if (SKILL_SharesProfGroup(def, &g_rgSkillDefs[i]) &&
             g_SkillSave.wProficiency[i] > wMax)
         {
            wMax = g_SkillSave.wProficiency[i];
         }
      }
      return wMax;
   }
   return g_SkillSave.wProficiency[id];
}

BOOL
PAL_SkillCheckProfPrereqs(
   SKILLID         id
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   if (def == NULL || def->wPrereqProf == 0)
   {
      return TRUE;
   }
   if (def->sPrereqSkill1 >= 0 && def->sPrereqSkill1 < kSkillCount)
   {
      if (PAL_SkillGetProficiency((SKILLID)def->sPrereqSkill1) < def->wPrereqProf)
      {
         return FALSE;
      }
   }
   if (def->sPrereqSkill2 >= 0 && def->sPrereqSkill2 < kSkillCount)
   {
      if (PAL_SkillGetProficiency((SKILLID)def->sPrereqSkill2) < def->wPrereqProf)
      {
         return FALSE;
      }
   }
   return TRUE;
}

VOID
PAL_SkillGetPrereqHint(
   SKILLID         id,
   WCHAR          *pszOut,
   size_t          cchOut
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   if (pszOut == NULL || cchOut == 0)
   {
      return;
   }
   pszOut[0] = L'\0';
   if (def == NULL || def->wPrereqProf == 0)
   {
      return;
   }

   if (def->school == kSchoolFiveElem)
   {
      if (def->sPrereqSkill1 >= 0 && def->sPrereqSkill1 < kSkillCount &&
          def->sPrereqSkill2 >= 0 && def->sPrereqSkill2 < kSkillCount)
      {
         const SKILLDEF *p1 = PAL_SkillGetDef((SKILLID)def->sPrereqSkill1);
         PAL_swprintf(pszOut, cchOut, L"需五行高阶共享%u/%u",
            (unsigned)PAL_SkillGetProficiency(p1->id), (unsigned)def->wPrereqProf);
      }
      else if (def->sPrereqSkill1 >= 0 && def->sPrereqSkill1 < kSkillCount)
      {
         const SKILLDEF *p1 = PAL_SkillGetDef((SKILLID)def->sPrereqSkill1);
         PAL_swprintf(pszOut, cchOut, L"需%ls等五行初阶%u/%u",
            p1->szName, (unsigned)PAL_SkillGetProficiency(p1->id), (unsigned)def->wPrereqProf);
      }
      return;
   }

   if (def->sPrereqSkill1 >= 0 && def->sPrereqSkill1 < kSkillCount &&
       def->sPrereqSkill2 >= 0 && def->sPrereqSkill2 < kSkillCount)
   {
      const SKILLDEF *p1 = PAL_SkillGetDef((SKILLID)def->sPrereqSkill1);
      PAL_swprintf(pszOut, cchOut, L"需本系高阶共享%u/%u",
         (unsigned)PAL_SkillGetProficiency(p1->id), (unsigned)def->wPrereqProf);
   }
   else if (def->sPrereqSkill1 >= 0 && def->sPrereqSkill1 < kSkillCount)
   {
      const SKILLDEF *p1 = PAL_SkillGetDef((SKILLID)def->sPrereqSkill1);
      PAL_swprintf(pszOut, cchOut, L"需%ls等初阶%u/%u",
         p1->szName, (unsigned)PAL_SkillGetProficiency(p1->id), (unsigned)def->wPrereqProf);
   }
}

LPCWSTR
PAL_SkillGetDisplayName(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   (void)wRoleLevel;
   if (def == NULL)
   {
      return L"";
   }
   return def->szName;
}

WORD
PAL_SkillGetCostMP(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   (void)wRoleLevel;
   if (def == NULL)
   {
      return 0;
   }
   return def->wCostMP;
}

WORD
PAL_SkillGetProxyObjectID(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   (void)wRoleLevel;
   if (id < 0 || id >= kSkillCount)
   {
      return 0;
   }
   if (!g_fProxiesResolved)
   {
      PAL_SkillRedesignResolveProxies();
   }
   return g_rgProxyObj[id];
}

BOOL
PAL_SkillRecordCastAndCheckUnlock(
   SKILLID         id,
   WORD            wRoleLevel,
   SKILLID        *pOutUnlockedID
)
{
   int i;
   BOOL rgWasReady[kSkillCount];
   const SKILLDEF *def = PAL_SkillGetDef(id);

   if (pOutUnlockedID != NULL) *pOutUnlockedID = kSkillCount;
   if (def == NULL)
   {
      return FALSE;
   }

   for (i = 0; i < kSkillCount; i++)
   {
      rgWasReady[i] = PAL_SkillCheckProfPrereqs((SKILLID)i);
   }

   if (SKILL_GetProfTierGroup(def) >= 0)
   {
      WORD wCur = PAL_SkillGetProficiency(id);
      WORD wNext = (wCur < 65000) ? (WORD)(wCur + 1) : 65000;
      for (i = 0; i < kSkillCount; i++)
      {
         if (SKILL_SharesProfGroup(def, &g_rgSkillDefs[i]))
         {
            g_SkillSave.wProficiency[i] = wNext;
         }
      }
   }
   else if (g_SkillSave.wProficiency[id] < 65000)
   {
      g_SkillSave.wProficiency[id]++;
   }

   // Pass 1: prioritize direct successor of the cast skill (important for 5-element shared unlocks)
   for (i = 0; i < kSkillCount; i++)
   {
      if (!rgWasReady[i] &&
          (g_rgSkillDefs[i].sPrereqSkill1 == id || g_rgSkillDefs[i].sPrereqSkill2 == id) &&
          PAL_SkillIsUnlocked((SKILLID)i, wRoleLevel) &&
          PAL_SkillCheckProfPrereqs((SKILLID)i))
      {
         if (pOutUnlockedID != NULL) *pOutUnlockedID = (SKILLID)i;
         return TRUE;
      }
   }

   // Pass 2: fallback scan for any newly unlocked skill
   for (i = 0; i < kSkillCount; i++)
   {
      if (!rgWasReady[i] &&
          PAL_SkillIsUnlocked((SKILLID)i, wRoleLevel) &&
          PAL_SkillCheckProfPrereqs((SKILLID)i))
      {
         if (pOutUnlockedID != NULL) *pOutUnlockedID = (SKILLID)i;
         return TRUE;
      }
   }
   return FALSE;
}

VOID
PAL_SkillGrantHiddenStatExp(
   SKILLID         skillId,
   WORD            wPlayerRole
)
{
   const SKILLDEF *def = PAL_SkillGetDef(skillId);
   SKILLCOSTTYPE costType;

   if (gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES || def == NULL)
   {
      return;
   }

   // Resource cost track (+2): SP/Shield-HP grows Health hidden EXP; MP grows Magic hidden EXP
   costType = PAL_SkillGetCostType(skillId);
   if (costType == kSkillCostSP || costType == kSkillCostShieldHP)
   {
      gpGlobals->Exp.rgHealthExp[wPlayerRole].wCount += 2;
   }
   else
   {
      gpGlobals->Exp.rgMagicExp[wPlayerRole].wCount += 2;
   }

   // School Primary (+2) + Secondary (+1) hidden EXP allocation
   switch (def->school)
   {
   case kSchoolSword:
      gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolTalisman:
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolQigong:
      gpGlobals->Exp.rgDefenseExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolLinMartial:
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolWhip:
   case kSchoolSnakePhys:
   case kSchoolMiaoBlade:
      gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolThrow:
      gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolFiveElem:
   case kSchoolPoison:
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 3;
      break;

   case kSchoolHolyBless:
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgDefenseExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolGu:
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
      gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
      break;

   case kSchoolSupport:
      switch (skillId)
      {
      case kSkillXY_HealQi:
      case kSkillXY_HealIceHeart:
      case kSkillXY_BuffProtect:
      case kSkillLE_BuffKingkong:
         gpGlobals->Exp.rgDefenseExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgHealthExp[wPlayerRole].wCount += 1;
         break;

      case kSkillXY_BuffBravery:
         gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgHealthExp[wPlayerRole].wCount += 1;
         break;

      case kSkillXY_BuffHaste:
      case kSkillXY_BuffDual:
         gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
         break;

      case kSkillXY_Steal:
         gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 1;
         gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 2;
         break;

      case kSkillXY_JiuShen:
         gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount += 1;
         gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 1;
         gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
         break;

      case kSkillYR_HealEmergency:
         gpGlobals->Exp.rgDexterityExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgHealthExp[wPlayerRole].wCount += 1;
         break;

      case kSkillLE_HealGuanyin:
      case kSkillLE_Revive:
         gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgMagicExp[wPlayerRole].wCount += 1;
         break;

      case kSkillLE_HealYuanling:
      case kSkillLE_HealWuqi:
         gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgDefenseExp[wPlayerRole].wCount += 1;
         break;

      case kSkillAN_HealYuanling:
      case kSkillAN_HealLingxue:
      case kSkillAN_Revive:
         gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 2;
         gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 1;
         break;

      default:
         gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount += 1;
         break;
      }
      break;

   default:
      break;
   }
}

BOOL
PAL_SkillRecordCastAndCheckEvolve(
   SKILLID         id,
   WORD            wRoleLevel
)
{
   return PAL_SkillRecordCastAndCheckUnlock(id, wRoleLevel, NULL);
}

INT
PAL_SkillListForRoleSchool(
   WORD            wPlayerRole,
   INT             iSchoolSlot,
   BOOL            fInBattle,
   SKILLID        *pOutIDs,
   INT             iMaxOut
)
{
   int i, count = 0;
   WORD wLevel;

   if (pOutIDs == NULL || iMaxOut <= 0 || wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return 0;
   }

   wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
   if (wLevel == 0)
   {
      wLevel = 1;
   }

   for (i = 0; i < kSkillCount && count < iMaxOut; i++)
   {
      const SKILLDEF *def = &g_rgSkillDefs[i];
      if (def->wRole != wPlayerRole)
      {
         continue;
      }
      if (iSchoolSlot >= 0 && def->bSchoolSlot != (BYTE)iSchoolSlot)
      {
         continue;
      }
      if (!PAL_SkillIsUnlocked(def->id, wLevel))
      {
         continue;
      }
      pOutIDs[count++] = def->id;
   }

   return count;
}

HOLYRESISTTAG
PAL_SkillGetEnemyHolyTagByName(
   LPCWSTR         szEnemyName
)
{
   if (szEnemyName == NULL || szEnemyName[0] == L'\0')
   {
      return kHolyNormal;
   }

   // Anti-holy (0.6x): Divine beasts, righteous martial masters, holy guardians
   if (SKILL_WcsContains(szEnemyName, L"金翅凤凰") || SKILL_WcsContains(szEnemyName, L"金翅鳳凰") ||
       (SKILL_WcsContains(szEnemyName, L"凤凰") && !SKILL_WcsContains(szEnemyName, L"黑凤凰")) ||
       (SKILL_WcsContains(szEnemyName, L"鳳凰") && !SKILL_WcsContains(szEnemyName, L"黑鳳凰")) ||
       SKILL_WcsContains(szEnemyName, L"麒麟") ||
       SKILL_WcsContains(szEnemyName, L"月如") ||
       SKILL_WcsContains(szEnemyName, L"天南") ||
       SKILL_WcsContains(szEnemyName, L"剑圣") || SKILL_WcsContains(szEnemyName, L"劍聖") ||
       SKILL_WcsContains(szEnemyName, L"酒剑") || SKILL_WcsContains(szEnemyName, L"酒劍") ||
       SKILL_WcsContains(szEnemyName, L"仙鹤") || SKILL_WcsContains(szEnemyName, L"仙鶴") ||
       SKILL_WcsContains(szEnemyName, L"仙禽") ||
       SKILL_WcsContains(szEnemyName, L"神兽") || SKILL_WcsContains(szEnemyName, L"神獸") ||
       SKILL_WcsContains(szEnemyName, L"仙灵") || SKILL_WcsContains(szEnemyName, L"仙靈") ||
       SKILL_WcsContains(szEnemyName, L"圣卫") || SKILL_WcsContains(szEnemyName, L"聖衛") ||
       SKILL_WcsContains(szEnemyName, L"女娲") || SKILL_WcsContains(szEnemyName, L"女媧") ||
       SKILL_WcsContains(szEnemyName, L"石像"))
   {
      return kHolyResist;
   }

   // Normal humans that contain "鬼" or "毒娘" in story redesign (Five Poison Sect human Hall Masters)
   if (SKILL_WcsContains(szEnemyName, L"金蟾鬼母") ||
       (PAL_StoryRedesignEnabled() && SKILL_WcsContains(szEnemyName, L"毒娘")))
   {
      return kHolyNormal;
   }

   // Weak to holy (1.4x): Undead, ghosts, Lock Demon Tower demons, demon beasts
   if (SKILL_WcsContains(szEnemyName, L"僵") || SKILL_WcsContains(szEnemyName, L"殭") ||
       SKILL_WcsContains(szEnemyName, L"尸") || SKILL_WcsContains(szEnemyName, L"屍") ||
       SKILL_WcsContains(szEnemyName, L"鬼") ||
       SKILL_WcsContains(szEnemyName, L"魂") ||
       SKILL_WcsContains(szEnemyName, L"灵") || SKILL_WcsContains(szEnemyName, L"靈") ||
       SKILL_WcsContains(szEnemyName, L"骷髅") || SKILL_WcsContains(szEnemyName, L"骷髏") ||
       SKILL_WcsContains(szEnemyName, L"魔") ||
       SKILL_WcsContains(szEnemyName, L"明王") ||
       SKILL_WcsContains(szEnemyName, L"半人蛇") ||
       SKILL_WcsContains(szEnemyName, L"姜清") ||
       SKILL_WcsContains(szEnemyName, L"阴兵") || SKILL_WcsContains(szEnemyName, L"陰兵") ||
       SKILL_WcsContains(szEnemyName, L"地狱") || SKILL_WcsContains(szEnemyName, L"地獄") ||
       SKILL_WcsContains(szEnemyName, L"书仙") || SKILL_WcsContains(szEnemyName, L"書仙") ||
       SKILL_WcsContains(szEnemyName, L"冰妖") ||
       SKILL_WcsContains(szEnemyName, L"火妖") ||
       SKILL_WcsContains(szEnemyName, L"雷妖") ||
       SKILL_WcsContains(szEnemyName, L"风妖") || SKILL_WcsContains(szEnemyName, L"風妖") ||
       SKILL_WcsContains(szEnemyName, L"铜头") || SKILL_WcsContains(szEnemyName, L"銅頭") ||
       SKILL_WcsContains(szEnemyName, L"大飞头") || SKILL_WcsContains(szEnemyName, L"大飛頭") ||
       SKILL_WcsContains(szEnemyName, L"黑翼") ||
       SKILL_WcsContains(szEnemyName, L"蝙蝠妖") ||
       SKILL_WcsContains(szEnemyName, L"玄蛛") ||
       SKILL_WcsContains(szEnemyName, L"黑蜘蛛精") ||
       SKILL_WcsContains(szEnemyName, L"毒娘") ||
       SKILL_WcsContains(szEnemyName, L"画妖") || SKILL_WcsContains(szEnemyName, L"畫妖") ||
       SKILL_WcsContains(szEnemyName, L"树妖") || SKILL_WcsContains(szEnemyName, L"樹妖") ||
       SKILL_WcsContains(szEnemyName, L"罗刹") || SKILL_WcsContains(szEnemyName, L"羅剎") ||
       SKILL_WcsContains(szEnemyName, L"吸血"))
   {
      return kHolyWeak;
   }

   return kHolyNormal;
}

HOLYRESISTTAG
PAL_SkillGetEnemyHolyTag(
   WORD            wEnemyObjectID
)
{
   if (g_SkillBattle.fDummyBattle || wEnemyObjectID == 0 || wEnemyObjectID >= MAX_OBJECTS)
   {
      return kHolyNormal;
   }
   return PAL_SkillGetEnemyHolyTagByName(PAL_GetWord(wEnemyObjectID));
}

FLOAT
PAL_SkillGetHolyMultiplier(
   HOLYRESISTTAG   tag
)
{
   switch (tag)
   {
   case kHolyWeak:   return 1.40f;
   case kHolyResist: return 0.60f;
   default:          return 1.00f;
   }
}

ENEMYGOURDVALUES
PAL_SkillGetEnemyGourdValuesByName(
   LPCWSTR         szEnemyName,
   WORD            wOrigCollectValue
)
{
   ENEMYGOURDVALUES res = { 0, 0, 0 };
   int baseVal;
   BOOL fIsPoison, fIsGu;

   if (wOrigCollectValue == 0)
   {
      return res;
   }

   baseVal = (int)(wOrigCollectValue / 2);
   if (baseVal < 1)
   {
      baseVal = 1;
   }
   if (baseVal > 250)
   {
      baseVal = 250;
   }

   fIsPoison = (szEnemyName != NULL) && (
      SKILL_WcsContains(szEnemyName, L"毒") ||
      SKILL_WcsContains(szEnemyName, L"蛇") ||
      SKILL_WcsContains(szEnemyName, L"蝎") || SKILL_WcsContains(szEnemyName, L"蠍") ||
      SKILL_WcsContains(szEnemyName, L"蛛") ||
      SKILL_WcsContains(szEnemyName, L"蜂") ||
      SKILL_WcsContains(szEnemyName, L"蟾") ||
      SKILL_WcsContains(szEnemyName, L"蛤") ||
      SKILL_WcsContains(szEnemyName, L"瘴") ||
      SKILL_WcsContains(szEnemyName, L"蜈"));

   fIsGu = (szEnemyName != NULL) && (
      SKILL_WcsContains(szEnemyName, L"蛊") || SKILL_WcsContains(szEnemyName, L"蠱") ||
      SKILL_WcsContains(szEnemyName, L"虫") || SKILL_WcsContains(szEnemyName, L"蟲") ||
      SKILL_WcsContains(szEnemyName, L"蚕") || SKILL_WcsContains(szEnemyName, L"蠶") ||
      SKILL_WcsContains(szEnemyName, L"巫") ||
      SKILL_WcsContains(szEnemyName, L"蚁") || SKILL_WcsContains(szEnemyName, L"蟻"));

   if (fIsPoison)
   {
      res.bDu = (BYTE)baseVal;
   }
   if (fIsGu)
   {
      res.bGu = (BYTE)baseVal;
   }
   if (!fIsPoison && !fIsGu)
   {
      res.bYao = (BYTE)baseVal;
   }
   else if (SKILL_WcsContains(szEnemyName, L"妖") || SKILL_WcsContains(szEnemyName, L"魔"))
   {
      res.bYao = (BYTE)((baseVal + 1) / 2);
   }

   return res;
}

BOOL
PAL_SkillHasPurpleGourd(
   VOID
)
{
   if (gpGlobals == NULL)
   {
      return FALSE;
   }
   return (PAL_CountItem(STORY_ITEM_PURPLE_GOURD) > 0);
}

VOID
PAL_SkillOnEnemyKilled(
   WORD            wEnemyObjectID,
   WORD            wOrigCollectValue,
   BOOL            fIsBoss
)
{
   ENEMYGOURDVALUES gv;
   if (fIsBoss || wEnemyObjectID == 0 || !PAL_SkillHasPurpleGourd())
   {
      return;
   }

   gv = PAL_SkillGetEnemyGourdValuesByName(PAL_GetWord(wEnemyObjectID), wOrigCollectValue);
   if (gv.bYao == 0 && gv.bDu == 0 && gv.bGu == 0)
   {
      return;
   }
   g_SkillSave.dwGourdYao += gv.bYao;
   g_SkillSave.dwGourdDu  += gv.bDu;
   g_SkillSave.dwGourdGu  += gv.bGu;

   // Mirror total gourd gain into vanilla wCollectValue for compatibility
   if (gpGlobals != NULL)
   {
      DWORD dwTotal = (DWORD)gpGlobals->wCollectValue + gv.bYao + gv.bDu + gv.bGu;
      gpGlobals->wCollectValue = (WORD)(dwTotal > 999 ? 999 : dwTotal);
   }
}

SHORT
PAL_SkillCalcBaseDamage(
   WORD            wEffAttack,
   WORD            wEffDefense
)
{
   if (wEffAttack > wEffDefense)
   {
      return (SHORT)(wEffAttack * 2.0f - wEffDefense * 1.6f + 0.5f);
   }
   else if (wEffAttack > (WORD)(wEffDefense * 0.6f))
   {
      return (SHORT)(wEffAttack - wEffDefense * 0.6f + 0.5f);
   }
   return 0;
}

WORD
PAL_SkillGetEffectiveMainStat(
   SKILLSCHOOL     school,
   WORD            wAttack,
   WORD            wMagic,
   WORD            wDefense,
   WORD            wDexterity
)
{
   switch (school)
   {
   case kSchoolSword:
   case kSchoolWhip:
   case kSchoolSnakePhys:
      return wAttack;

   case kSchoolMiaoBlade:
      return (WORD)(wAttack * 1.32f + 0.5f);

   case kSchoolQigong:
      return (WORD)(wDefense * 0.80f + 0.5f);

   case kSchoolThrow:
      return (WORD)(wDexterity * 1.04f + 0.5f);

   case kSchoolTalisman:
      return (WORD)(wMagic * 1.08f + 0.5f);

   case kSchoolLinMartial:
      return (WORD)(wMagic * 1.12f + 0.5f);

   case kSchoolFiveElem:
   case kSchoolHolyBless:
   case kSchoolPoison:
   case kSchoolGu:
   default:
      return wMagic;
   }
}

static INT
SKILL_Roll(
   INT             iRoll0To99
)
{
   if (iRoll0To99 >= 0)
   {
      return iRoll0To99 % 100;
   }
   return RandomLong(0, 99);
}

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
   INT                iRoll0To99,
   SKILLDAMAGERESULT *pOut
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   BOOL fEvolved;
   WORD wBaseDmg;
   FLOAT flScale;
   WORD wEffStat;
   WORD wEffDef;
   FLOAT flDmg;
   FLOAT flElemMult = 1.0f;
   FLOAT flTraitMult = 1.0f;
   FLOAT flRand = (iRoll0To99 >= 0) ? 1.0f : RandomFloat(0.95f, 1.05f);
   INT roll = SKILL_Roll(iRoll0To99);

   if (pOut == NULL)
   {
      return;
   }
   memset(pOut, 0, sizeof(*pOut));
   pOut->iDualHitCount = 1;
   pOut->flCritMult = 1.0f;

   if (def == NULL)
   {
      return;
   }

   fEvolved = PAL_SkillIsEvolved(id, wRoleLevel);
   wBaseDmg = def->wBaseDmg;
   flScale  = def->flScale;

   wEffStat = PAL_SkillGetEffectiveMainStat(def->school, wAttack, wMagic, wDefense, wDexterity);

   wEffDef = wEnemyDefense;

   // --- Sword: Magic increases defense penetration (ignore def %; 0 def stays 0) ---
   if (def->school == kSchoolSword)
   {
      FLOAT flCap = (def->tier == kSkillTierUltimate) ? 65.0f : (fEvolved ? 55.0f : 35.0f);
      FLOAT flIgnorePct = 10.0f + wMagic * 0.12f;
      if (flIgnorePct > flCap)
      {
         flIgnorePct = flCap;
      }
      wEffDef = (WORD)(wEffDef * (1.0f - flIgnorePct / 100.0f));
   }

   flDmg = (FLOAT)wBaseDmg + flScale * (FLOAT)PAL_SkillCalcBaseDamage(wEffStat, wEffDef);

   // --- Element / Damage Attribute resistance multiplier ---
   switch (def->dmgAttr)
   {
   case kDmgAttrWind:
   case kDmgAttrThunder:
   case kDmgAttrWater:
   case kDmgAttrFire:
   case kDmgAttrEarth:
   {
      WORD wElemIdx = (WORD)(def->dmgAttr - kDmgAttrWind);
      WORD wRes = (rgwEnemyElemRes != NULL && wElemIdx < NUM_MAGIC_ELEMENTAL) ? rgwEnemyElemRes[wElemIdx] : 5;
      if (wRes > 10) wRes = 10;
      flElemMult = (10.0f - (FLOAT)wRes) / 10.0f;

      // Zhao Ling'er Five Elements passive: amplify 0-res weakness up to +28% (1~3 res up to +15%)
      if (def->school == kSchoolFiveElem)
      {
         if (wRes == 0)
         {
            FLOAT flBonus = 0.08f + wMagic * 0.0003f;
            if (flBonus > 0.28f) flBonus = 0.28f;
            flElemMult *= (1.0f + flBonus);
         }
         else if (wRes <= 3)
         {
            FLOAT flBonus = wMagic * 0.0003f;
            if (flBonus > 0.15f) flBonus = 0.15f;
            flElemMult *= (1.0f + flBonus);
         }
      }
      break;
   }
   case kDmgAttrPoison:
   {
      // Poison respects enemy poison resistance (0 res = 1.0x, 9 res = 0.1x, 10 res = 0x)
      WORD wRes = (wEnemyPoisonRes > 10) ? 10 : wEnemyPoisonRes;
      flElemMult = (10.0f - (FLOAT)wRes) / 10.0f;
      break;
   }
   case kDmgAttrHoly:
      flElemMult = PAL_SkillGetHolyMultiplier(holyTag);
      break;

   case kDmgAttrPhysical:
      if (wEnemyPhysRes >= 2)
      {
         flElemMult = 1.0f / (FLOAT)wEnemyPhysRes;
      }
      if (fHasBraveryBuff)
      {
         flTraitMult *= 1.50f;
      }
      break;

   case kDmgAttrNone:
   default:
      flElemMult = 1.0f;
      break;
   }

   // --- School-specific mechanics & Normal/Boss caps ---
   switch (def->school)
   {
   case kSchoolTalisman:
   {
      // Luck increases Silence probability (Single: Normal 50% / Boss 18%; All: Normal 28% / Boss 10%)
      FLOAT flCap = def->fApplyToAll
         ? (fIsBoss ? 10.0f : 28.0f)
         : (fIsBoss ? 18.0f : 50.0f);
      FLOAT flChance = 10.0f + wLuck * 0.15f + (def->tier == kSkillTierUltimate ? 5.0f : 0.0f);
      if (flChance > flCap) flChance = flCap;
      if (roll < (INT)flChance)
      {
         pOut->fInflictSilence = TRUE;
         pOut->iSilenceTurns = 2;
      }
      break;
   }

   case kSchoolQigong:
   {
      // Attack increases enemy Dexterity slow % (Normal cap 55%, Boss cap 25%)
      FLOAT flCap = fIsBoss ? 25.0f : 55.0f;
      FLOAT flSlow = 12.0f + wAttack * 0.12f + (def->tier == kSkillTierUltimate ? 8.0f : 0.0f);
      if (flSlow > flCap) flSlow = flCap;
      pOut->fInflictSlow = TRUE;
      pOut->iSlowPct = (INT)(flSlow + 0.5f);
      pOut->iSlowTurns = 3;
      break;
   }

   case kSchoolLinMartial:
   {
      // Dexterity increases low-HP execute multiplier (Normal cap 1.85x, Boss cap 1.35x)
      if (wEnemyMaxHP > 0 && wEnemyHP < wEnemyMaxHP)
      {
         FLOAT flMissingRatio = 1.0f - ((FLOAT)wEnemyHP / (FLOAT)wEnemyMaxHP);
         FLOAT flExecMult;
         if (fIsBoss)
         {
            flExecMult = 1.0f + flMissingRatio * 0.36f;
            if (flExecMult > 1.35f) flExecMult = 1.35f;
         }
         else
         {
            flExecMult = 1.0f + flMissingRatio * (0.35f + wDexterity * 0.0025f);
            if (flExecMult > 1.85f) flExecMult = 1.85f;
         }
         flTraitMult *= flExecMult;
      }
      break;
   }

   case kSchoolWhip:
   {
      // Dexterity gives skill dual-strike chance (Basic cap 35%, Adv cap 50%, Ult guaranteed)
      if (def->tier == kSkillTierUltimate)
      {
         pOut->iDualHitCount = 2;
      }
      else
      {
         FLOAT flCap = fEvolved ? 50.0f : 35.0f;
         FLOAT flChance = 10.0f + wDexterity * (fEvolved ? 0.12f : 0.10f);
         if (flChance > flCap) flChance = flCap;
         if (roll < (INT)flChance)
         {
            pOut->iDualHitCount = 2;
         }
      }
      break;
   }

   case kSchoolThrow:
   {
      // Luck increases crit rate (cap 60%, Ult guaranteed) and crit multiplier (cap 1.80x)
      FLOAT flCritRate = (def->tier == kSkillTierUltimate) ? 100.0f : (15.0f + wLuck * 0.20f);
      FLOAT flCritMult = 1.35f + wLuck * 0.0020f;
      if (def->tier != kSkillTierUltimate && flCritRate > 60.0f) flCritRate = 60.0f;
      if (flCritMult > 1.80f) flCritMult = 1.80f;

      if (roll < (INT)flCritRate)
      {
         pOut->fCritical = TRUE;
         pOut->flCritMult = flCritMult;
         flTraitMult *= flCritMult;
      }
      break;
   }

   case kSchoolSnakePhys:
   {
      // Dual-sword / MengShe always strikes twice (per-hit damage scaled down to ~50%)
      // and grants 2-turn counter stance (counter probability checked on incoming attack via Dexterity)
      pOut->iDualHitCount = 2;
      pOut->fGrantCounterStance = TRUE;
      pOut->iCounterTurns = 2;
      break;
   }

   case kSchoolHolyBless:
   {
      // Defense scales party-wide Holy Shield
      if (def->tier == kSkillTierUltimate)
      {
         pOut->iShieldGranted = (INT)(100.0f + wDefense * 1.10f + 0.5f);
      }
      else if (fEvolved)
      {
         pOut->iShieldGranted = (INT)(50.0f + wDefense * 0.70f + 0.5f);
      }
      else
      {
         pOut->iShieldGranted = (INT)(25.0f + wDefense * 0.45f + 0.5f);
      }
      break;
   }

   case kSchoolPoison:
   {
      // Pure Magic: current HP% bonus damage, scaled by flElemMult (poison res) and capped per tier
      INT iExtra = 0;
      if (fIsBoss)
      {
         FLOAT flBossPct;
         INT iBossCap;
         if (def->tier == kSkillTierUltimate)
         {
            flBossPct = 5.0f; iBossCap = 480;
         }
         else if (def->tier == kSkillTierAdvSingle)
         {
            flBossPct = 3.5f; iBossCap = 280;
         }
         else if (def->tier == kSkillTierAdvAll)
         {
            flBossPct = 3.0f; iBossCap = 220;
         }
         else
         {
            flBossPct = 2.0f; iBossCap = 150;
         }
         iExtra = (INT)((FLOAT)wEnemyHP * (flBossPct / 100.0f) + 0.5f);
         if (iExtra > iBossCap) iExtra = iBossCap;
      }
      else
      {
         FLOAT flPct, flCapPct;
         INT iFlatCap;
         if (def->tier == kSkillTierUltimate)
         {
            flCapPct = 18.0f; flPct = 9.0f + wMagic * 0.020f; iFlatCap = 520;
         }
         else if (fEvolved)
         {
            flCapPct = 14.0f; flPct = 6.0f + wMagic * 0.018f;
            iFlatCap = def->fApplyToAll ? 240 : 320;
         }
         else
         {
            flCapPct = 10.0f; flPct = 4.0f + wMagic * 0.015f;
            iFlatCap = def->fApplyToAll ? 140 : 180;
         }
         if (flPct > flCapPct) flPct = flCapPct;
         if (def->fApplyToAll && def->tier != kSkillTierUltimate)
         {
            flPct *= 0.75f;
         }
         iExtra = (INT)((FLOAT)wEnemyHP * (flPct / 100.0f) + 0.5f);
         if (iExtra > iFlatCap) iExtra = iFlatCap;
      }
      iExtra = (INT)((FLOAT)iExtra * flElemMult + 0.5f);
      if (flElemMult <= 0.0f) iExtra = 0;
      pOut->iExtraPercentDamage = iExtra;
      break;
   }

   case kSchoolGu:
   {
      // Luck increases Confuse probability (Single: Normal 40% / Boss 10%; All: Normal 22%/28% / Boss 8%)
      FLOAT flCap = fIsBoss
         ? (def->fApplyToAll ? 8.0f : 10.0f)
         : ((def->tier == kSkillTierUltimate) ? 28.0f : (def->fApplyToAll ? 22.0f : 40.0f));
      FLOAT flChance = 10.0f + wLuck * 0.08f + (def->tier == kSkillTierUltimate ? 5.0f : 0.0f);
      if (flChance > flCap) flChance = flCap;
      if (roll < (INT)flChance)
      {
         pOut->fInflictConfuse = TRUE;
         pOut->iConfuseTurns = fIsBoss ? 1 : 2;
      }
      break;
   }

   case kSchoolMiaoBlade:
   {
      // Dexterity gives chance to tear wound -> Max HP% typeless bleed (capped on both Normal & Boss)
      FLOAT flCap = fIsBoss ? 35.0f : 75.0f;
      FLOAT flChance = 20.0f + wDexterity * 0.22f + (def->tier == kSkillTierUltimate ? 15.0f : 0.0f);
      if (flChance > flCap) flChance = flCap;
      if (roll < (INT)flChance)
      {
         INT iBleed, iFlatCap;
         FLOAT flBleedPct;
         pOut->fInflictBleed = TRUE;
         pOut->iBleedTurns = 3;
         if (fIsBoss)
         {
            if (def->tier == kSkillTierUltimate)      { flBleedPct = 0.035f; iFlatCap = 450; }
            else if (fEvolved)                        { flBleedPct = 0.025f; iFlatCap = 300; }
            else                                      { flBleedPct = 0.018f; iFlatCap = 180; }
         }
         else
         {
            if (def->tier == kSkillTierUltimate)      { flBleedPct = 0.100f; iFlatCap = 480; }
            else if (fEvolved)                        { flBleedPct = 0.080f; iFlatCap = 340; }
            else                                      { flBleedPct = 0.060f; iFlatCap = 200; }
         }
         iBleed = (INT)((FLOAT)wEnemyMaxHP * flBleedPct + 0.5f);
         if (iBleed > iFlatCap) iBleed = iFlatCap;
         if (iBleed < 10) iBleed = 10;
         pOut->iBleedDmgPerTurn = iBleed;
      }
      break;
   }

   default:
      break;
   }

   flDmg = flDmg * flElemMult * flTraitMult * flRand;
   if (flDmg < 1.0f && flElemMult > 0.0f)
   {
      flDmg = 1.0f;
   }

   pOut->iDamage = (INT)(flDmg + 0.5f) + pOut->iExtraPercentDamage;
   if (pOut->iDamage < 0)
   {
      pOut->iDamage = 0;
   }
}

VOID
PAL_SkillCalcHealSkill(
   SKILLID          id,
   WORD             wMagic,
   WORD             wDefense,
   WORD             wDexterity,
   WORD             wLuck,
   WORD             wTargetHP,
   WORD             wTargetMaxHP,
   INT              iRoll0To99,
   SKILLHEALRESULT *pOut
)
{
   INT roll = SKILL_Roll(iRoll0To99);

   if (pOut == NULL)
   {
      return;
   }
   memset(pOut, 0, sizeof(*pOut));

   switch (id)
   {
   case kSkillXY_HealQi:
      pOut->iHealAmount = (INT)(50.0f + wDefense * 0.90f + 0.5f);
      break;

   case kSkillXY_HealIceHeart:
      pOut->iHealAmount = (INT)(35.0f + wDefense * 0.60f + 0.5f);
      pOut->fCleanse = TRUE;
      break;

   case kSkillYR_HealEmergency:
   {
      FLOAT flHeal = 60.0f + wDexterity * 1.35f;
      if (wTargetMaxHP > 0 && (FLOAT)wTargetHP < (FLOAT)wTargetMaxHP * 0.35f)
      {
         flHeal *= 1.60f;
      }
      pOut->iHealAmount = (INT)(flHeal + 0.5f);
      break;
   }

   case kSkillLE_HealGuanyin:
      // Zhao Ling'er: zero Luck dependency, pure Magic steady heal
      pOut->iHealAmount = (INT)(65.0f + wMagic * 0.95f + 0.5f);
      break;

   case kSkillLE_HealYuanling:
   {
      INT iHeal = (INT)(140.0f + wMagic * 2.10f + 0.5f);
      INT iOverflow = (wTargetHP + iHeal > wTargetMaxHP) ? (wTargetHP + iHeal - wTargetMaxHP) : 0;
      FLOAT flRatio = 0.40f + wDefense * 0.001f;
      if (flRatio > 0.65f) flRatio = 0.65f;
      pOut->iHealAmount = iHeal;
      pOut->fCleanse = TRUE;
      pOut->iShieldAmount = (INT)(iOverflow * flRatio + 0.5f);
      break;
   }

   case kSkillLE_HealWuqi:
   {
      INT iHeal = (INT)(120.0f + wMagic * 1.60f + 0.5f);
      INT iOverflow = (wTargetHP + iHeal > wTargetMaxHP) ? (wTargetHP + iHeal - wTargetMaxHP) : 0;
      FLOAT flRatio = 0.35f + wDefense * 0.0008f;
      if (flRatio > 0.55f) flRatio = 0.55f;
      pOut->iHealAmount = iHeal;
      pOut->iShieldAmount = (INT)(iOverflow * flRatio + 0.5f);
      break;
   }

   case kSkillLE_Revive:
   {
      FLOAT flPct = 0.30f + wMagic * 0.0015f;
      if (flPct > 0.85f) flPct = 0.85f;
      pOut->fRevive = TRUE;
      pOut->iHealAmount = (INT)(wTargetMaxHP * flPct + 0.5f);
      if (pOut->iHealAmount < 1) pOut->iHealAmount = 1;
      break;
   }

   case kSkillAN_HealYuanling:
   {
      // A'nu exclusive Luck crit heal
      FLOAT flCritRate = 15.0f + wLuck * 0.30f;
      FLOAT flHeal = 110.0f + wMagic * 1.65f;
      if (flCritRate > 70.0f) flCritRate = 70.0f;
      if (roll < (INT)flCritRate)
      {
         flHeal *= 1.90f;
         pOut->fCritical = TRUE;
         pOut->fGrantRandomBuff = TRUE;
      }
      pOut->iHealAmount = (INT)(flHeal + 0.5f);
      pOut->fCleanse = TRUE;
      break;
   }

   case kSkillAN_HealLingxue:
   {
      FLOAT flCritRate = 15.0f + wLuck * 0.30f;
      FLOAT flPerTurn = 45.0f + wMagic * 0.65f;
      FLOAT flInitHeal = flPerTurn;
      if (flCritRate > 70.0f) flCritRate = 70.0f;
      if (roll < (INT)flCritRate)
      {
         flInitHeal *= 1.80f;
         pOut->fCritical = TRUE;
      }
      pOut->iRegenPerTurn = (INT)(flPerTurn + 0.5f);
      pOut->iRegenTurns = 2; // 1 immediate crittable tick + 2 turn-end ticks = 3 total ticks
      pOut->iHealAmount = (INT)(flInitHeal + 0.5f);
      pOut->fCleanse = TRUE;
      break;
   }

   case kSkillAN_Revive:
   {
      FLOAT flCritRate = 10.0f + wLuck * 0.25f;
      if (flCritRate > 60.0f) flCritRate = 60.0f;
      pOut->fRevive = TRUE;
      if (roll < (INT)flCritRate)
      {
         pOut->fCritical = TRUE;
         pOut->fGrantReviveProtect = TRUE;
         pOut->iHealAmount = wTargetMaxHP;
      }
      else
      {
         pOut->iHealAmount = (INT)(wTargetMaxHP * 0.40f + 0.5f);
      }
      if (pOut->iHealAmount < 1) pOut->iHealAmount = 1;
      break;
   }

   default:
      break;
   }
}

WORD
PAL_SkillAbsorbPlayerShield(
   WORD            wPlayerRole,
   WORD            wIncomingDamage
)
{
   WORD wShield;
   if (wPlayerRole >= MAX_PLAYER_ROLES || wIncomingDamage == 0)
   {
      return wIncomingDamage;
   }
   wShield = g_SkillBattle.wPlayerShield[wPlayerRole];
   if (wShield == 0)
   {
      return wIncomingDamage;
   }
   if (wShield >= wIncomingDamage)
   {
      g_SkillBattle.wPlayerShield[wPlayerRole] = (WORD)(wShield - wIncomingDamage);
      if (g_SkillBattle.wPlayerShield[wPlayerRole] == 0)
      {
         g_SkillBattle.wPlayerShieldTurns[wPlayerRole] = 0;
      }
      return 0;
   }
   g_SkillBattle.wPlayerShield[wPlayerRole] = 0;
   g_SkillBattle.wPlayerShieldTurns[wPlayerRole] = 0;
   return (WORD)(wIncomingDamage - wShield);
}

VOID
PAL_SkillGrantPlayerShield(
   WORD            wPlayerRole,
   WORD            wShieldAmount,
   WORD            wTurns
)
{
   WORD wCap;
   if (wPlayerRole >= MAX_PLAYER_ROLES || wShieldAmount == 0)
   {
      return;
   }
   wCap = PAL_SkillGetShieldCap(wPlayerRole);
   if (wShieldAmount > wCap)
   {
      wShieldAmount = wCap;
   }
   // Non-stacking: refresh duration and take the higher shield value.
   if (wShieldAmount > g_SkillBattle.wPlayerShield[wPlayerRole])
   {
      g_SkillBattle.wPlayerShield[wPlayerRole] = wShieldAmount;
   }
   if (wTurns > g_SkillBattle.wPlayerShieldTurns[wPlayerRole])
   {
      g_SkillBattle.wPlayerShieldTurns[wPlayerRole] = wTurns;
   }
}

BOOL
PAL_SkillRollPlayerCounter(
   WORD            wPlayerRole,
   WORD            wDexterity,
   INT             iRoll0To99
)
{
   FLOAT flChance;
   if (wPlayerRole >= MAX_PLAYER_ROLES || g_SkillBattle.wPlayerCounterTurns[wPlayerRole] == 0)
   {
      return FALSE;
   }
   flChance = 15.0f + wDexterity * 0.20f;
   if (flChance > 65.0f)
   {
      flChance = 65.0f;
   }
   return (SKILL_Roll(iRoll0To99) < (INT)flChance);
}

BOOL
PAL_SkillRollLingerTaunt(
   WORD            wDexterity,
   INT             iRoll0To99
)
{
   FLOAT flChance = 35.0f + wDexterity * 0.08f;
   if (flChance > 60.0f)
   {
      flChance = 60.0f;
   }
   return (SKILL_Roll(iRoll0To99) < (INT)flChance);
}

BOOL
PAL_SkillRollDrunkEvade(
   WORD            wDexterity,
   BOOL            fIsMagic,
   INT             iRoll0To99
)
{
   FLOAT flChance;
   if (fIsMagic)
   {
      flChance = 18.0f + wDexterity * 0.05f;
      if (flChance > 35.0f) flChance = 35.0f;
   }
   else
   {
      flChance = 30.0f + wDexterity * 0.08f;
      if (flChance > 60.0f) flChance = 60.0f;
   }
   return (SKILL_Roll(iRoll0To99) < (INT)flChance);
}

BOOL
PAL_SkillHasWineBuff(
   WORD            wPlayerRole
)
{
   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   return (g_SkillBattle.wPlayerWineBuffTurns[wPlayerRole] > 0);
}

INT
PAL_SkillApplyWineBuffBonus(
   INT             iDamage,
   WORD            wPlayerRole
)
{
   if (iDamage <= 0 || !PAL_SkillHasWineBuff(wPlayerRole))
   {
      return iDamage;
   }
   return (INT)((FLOAT)iDamage * 1.25f + 0.5f);
}

SHORT
PAL_SkillApplyEnemySlowToDex(
   WORD            wEnemyIndex,
   SHORT           sBaseDex
)
{
   WORD wPct;
   SHORT sResult;

   if (wEnemyIndex >= MAX_ENEMIES_IN_TEAM)
   {
      return sBaseDex;
   }
   wPct = g_SkillBattle.wEnemySlowPct[wEnemyIndex];
   if (g_SkillBattle.wEnemySlowTurns[wEnemyIndex] == 0 || wPct == 0)
   {
      return sBaseDex;
   }
   if (wPct > 60) wPct = 60;
   sResult = (SHORT)((FLOAT)sBaseDex * (100.0f - (FLOAT)wPct) / 100.0f + 0.5f);
   return (sResult < 10) ? 10 : sResult;
}

VOID
PAL_SkillTickEnemyTurnEnd(
   WORD            wEnemyIndex,
   INT            *pOutBleedDamage
)
{
   if (pOutBleedDamage != NULL)
   {
      *pOutBleedDamage = 0;
   }
   if (wEnemyIndex >= MAX_ENEMIES_IN_TEAM)
   {
      return;
   }

   if (g_SkillBattle.wEnemyBleedTurns[wEnemyIndex] > 0)
   {
      if (pOutBleedDamage != NULL)
      {
         *pOutBleedDamage = g_SkillBattle.wEnemyBleedDmg[wEnemyIndex];
      }
      g_SkillBattle.wEnemyBleedTurns[wEnemyIndex]--;
      if (g_SkillBattle.wEnemyBleedTurns[wEnemyIndex] == 0)
      {
         g_SkillBattle.wEnemyBleedDmg[wEnemyIndex] = 0;
      }
   }

   if (g_SkillBattle.wEnemySlowTurns[wEnemyIndex] > 0)
   {
      g_SkillBattle.wEnemySlowTurns[wEnemyIndex]--;
      if (g_SkillBattle.wEnemySlowTurns[wEnemyIndex] == 0)
      {
         g_SkillBattle.wEnemySlowPct[wEnemyIndex] = 0;
      }
   }
}

VOID
PAL_SkillTickPlayerTurnEnd(
   WORD            wPlayerRole,
   INT            *pOutRegenHeal,
   BOOL           *pOutRegenCrit
)
{
   if (pOutRegenHeal != NULL) *pOutRegenHeal = 0;
   if (pOutRegenCrit != NULL) *pOutRegenCrit = FALSE;

   if (wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return;
   }

   if (g_SkillBattle.wPlayerRegenTurns[wPlayerRole] > 0)
   {
      INT iHeal = g_SkillBattle.wPlayerRegenAmount[wPlayerRole];
      WORD wLuck = g_SkillBattle.wPlayerRegenCasterLuck[wPlayerRole];
      FLOAT flCritRate = 15.0f + wLuck * 0.30f;
      if (flCritRate > 70.0f) flCritRate = 70.0f;
      if (RandomLong(0, 99) < (INT)flCritRate)
      {
         iHeal = (INT)(iHeal * 1.80f + 0.5f);
         if (pOutRegenCrit != NULL) *pOutRegenCrit = TRUE;
      }
      if (pOutRegenHeal != NULL) *pOutRegenHeal = iHeal;

      g_SkillBattle.wPlayerRegenTurns[wPlayerRole]--;
      if (g_SkillBattle.wPlayerRegenTurns[wPlayerRole] == 0)
      {
         g_SkillBattle.wPlayerRegenAmount[wPlayerRole] = 0;
         g_SkillBattle.wPlayerRegenCasterLuck[wPlayerRole] = 0;
      }
   }

   if (g_SkillBattle.wPlayerShieldTurns[wPlayerRole] > 0)
   {
      g_SkillBattle.wPlayerShieldTurns[wPlayerRole]--;
      if (g_SkillBattle.wPlayerShieldTurns[wPlayerRole] == 0)
      {
         g_SkillBattle.wPlayerShield[wPlayerRole] = 0;
      }
   }

   if (g_SkillBattle.wPlayerCounterTurns[wPlayerRole] > 0)
   {
      g_SkillBattle.wPlayerCounterTurns[wPlayerRole]--;
   }

   if (g_SkillBattle.wPlayerWineBuffTurns[wPlayerRole] > 0)
   {
      g_SkillBattle.wPlayerWineBuffTurns[wPlayerRole]--;
   }

   // Auto-regenerate SP each turn based on Dexterity: 12 + Dex * 0.04
   if (gpGlobals != NULL && gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
   {
      WORD wDex = PAL_GetPlayerDexterity(wPlayerRole);
      INT iRegenSP = 12 + (INT)((wDex * 4) / 100);
      PAL_SkillAddPlayerSP(wPlayerRole, iRegenSP);
   }
}

VOID
PAL_SkillApplyRoleLevelUpGrowth(
   WORD            wPlayerRole,
   WORD            wNumLevel
)
{
   WORD i;
   if (wPlayerRole >= MAX_PLAYER_ROLES || gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < wNumLevel; i++)
   {
      switch (wPlayerRole)
      {
      case SKILL_ROLE_XIAOYAO: // 偏肉战士: HP/Def higher
         gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole]          += 14 + RandomLong(0, 4);
         gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole]          += 9 + RandomLong(0, 2);
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole] += 4 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole]  += 4;
         gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole]        += 3 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole]      += 2 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole]       += 2;
         break;

      case SKILL_ROLE_YUERU: // 偏高速输出: Atk/Dex higher
         gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole]          += 10 + RandomLong(0, 4);
         gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole]          += 9 + RandomLong(0, 2);
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole] += 5;
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole]  += 4;
         gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole]        += 2;
         gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole]      += 3 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole]       += 2 + RandomLong(0, 1);
         break;

      case SKILL_ROLE_LINGER: // 偏倒霉向法师: Magic/MP highest, Luck lowest (+1)
         gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole]          += 9 + RandomLong(0, 4);
         gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole]          += 11 + RandomLong(0, 4);
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole] += 3 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole]  += 5 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole]        += 2 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole]      += 2 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole]       += 1;
         break;

      case SKILL_ROLE_ANU: // 幸运骚扰型辅助: Luck/Dex highest
         gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole]          += 10 + RandomLong(0, 4);
         gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole]          += 10 + RandomLong(0, 2);
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole] += 3 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole]  += 4 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole]        += 2;
         gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole]      += 3;
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole]       += 3 + RandomLong(0, 1);
         break;

      default:
         gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole]          += 10 + RandomLong(0, 7);
         gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole]          += 8 + RandomLong(0, 5);
         gpGlobals->g.PlayerRoles.rgwAttackStrength[wPlayerRole] += 4 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwMagicStrength[wPlayerRole]  += 4 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDefense[wPlayerRole]        += 2 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwDexterity[wPlayerRole]      += 2 + RandomLong(0, 1);
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole]       += 2;
         break;
      }
   }
}

// ============================================================================
// Smart Cast & Continuous Smart Auto-Battle Planner (v1.1)
// ============================================================================

static BOOL
SMART_IsPartyMemberActable(
   WORD            wRole
)
{
   if (gpGlobals == NULL || wRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (gpGlobals->g.PlayerRoles.rgwHP[wRole] == 0)
   {
      return FALSE;
   }
   if (gpGlobals->rgPlayerStatus[wRole][kStatusSleep] > 0 ||
       gpGlobals->rgPlayerStatus[wRole][kStatusConfused] > 0 ||
       gpGlobals->rgPlayerStatus[wRole][kStatusParalyzed] > 0)
   {
      return FALSE;
   }
   return TRUE;
}

static BOOL
SMART_IsSkillUsableNow(
   SKILLID         id,
   WORD            wRole
)
{
   const SKILLDEF *def = PAL_SkillGetDef(id);
   WORD wLevel;

   if (def == NULL || gpGlobals == NULL || wRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (id == kSkillXY_JiuShen || def->tier == kSkillTierSpecial)
   {
      return FALSE;
   }
   wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wRole];
   if (wLevel == 0) wLevel = 1;
   if (!PAL_SkillIsUnlocked(id, wLevel) ||
       !PAL_SkillCheckProfPrereqs(id) ||
       !PAL_SkillCheckWeaponReqForRole(wRole, def->weaponReq) ||
       !PAL_SkillCanAfford(id, wRole))
   {
      return FALSE;
   }
   if (gpGlobals->rgPlayerStatus[wRole][kStatusSilence] > 0 &&
       def->dmgAttr != kDmgAttrPhysical)
   {
      return FALSE;
   }
   if (PAL_SkillGetCostType(id) == kSkillCostShieldHP)
   {
      WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];
      WORD wCost = PAL_SkillGetResourceCost(id, wLevel, wMaxHP);
      DWORD dwPool = (DWORD)g_SkillBattle.wPlayerShield[wRole] + (DWORD)gpGlobals->g.PlayerRoles.rgwHP[wRole];
      if (dwPool <= (DWORD)wCost + (DWORD)(wMaxHP / 4))
      {
         return FALSE;
      }
   }
   return TRUE;
}

static WORD
SMART_GetWeaponForSkillEval(
   WORD            wRole,
   const SKILLDEF *def
)
{
   WORD wMain, wOff;
   if (gpGlobals == NULL || wRole >= MAX_PLAYER_ROLES)
   {
      return 0;
   }
   wMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wRole];
   wOff  = g_SkillSave.wOffhandWeapon[wRole];
   if (def != NULL && def->weaponReq != kWeaponReqNone)
   {
      if (SKILL_WeaponMatchesReq(wMain, def->weaponReq))
      {
         return wMain;
      }
      if (SKILL_WeaponMatchesReq(wOff, def->weaponReq))
      {
         return wOff;
      }
   }
   return wMain;
}

static BOOL
SMART_RoleHasUsableRevive(
   WORD            wRole
)
{
   if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wRole))
   {
      SKILLID rgIDs[kSkillCount];
      INT i, n = PAL_SkillListForRoleSchool(wRole, -1, TRUE, rgIDs, kSkillCount);
      for (i = 0; i < n; i++)
      {
         const SKILLDEF *def = PAL_SkillGetDef(rgIDs[i]);
         SKILLHEALRESULT hr;
         if (def == NULL || def->tier != kSkillTierHeal || !SMART_IsSkillUsableNow(rgIDs[i], wRole))
         {
            continue;
         }
         PAL_SkillCalcHealSkill(rgIDs[i], 100, 100, 100, 100, 0, 100, 50, &hr);
         if (hr.fRevive)
         {
            return TRUE;
         }
      }
      return FALSE;
   }
   return FALSE;
}

static BOOL
SMART_RoleHasUsableHeal(
   WORD            wRole
)
{
   if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wRole))
   {
      SKILLID rgIDs[kSkillCount];
      INT i, n = PAL_SkillListForRoleSchool(wRole, -1, TRUE, rgIDs, kSkillCount);
      for (i = 0; i < n; i++)
      {
         const SKILLDEF *def = PAL_SkillGetDef(rgIDs[i]);
         SKILLHEALRESULT hr;
         if (def == NULL || def->tier != kSkillTierHeal || !SMART_IsSkillUsableNow(rgIDs[i], wRole))
         {
            continue;
         }
         PAL_SkillCalcHealSkill(rgIDs[i], 100, 100, 100, 100, 50, 100, 50, &hr);
         if (!hr.fRevive && hr.iHealAmount > 0)
         {
            return TRUE;
         }
      }
      return FALSE;
   }
   if (gpGlobals->rgPlayerStatus[wRole][kStatusSilence] == 0)
   {
      INT i;
      for (i = 0; i < MAX_PLAYER_MAGICS; i++)
      {
         WORD wObj = gpGlobals->g.PlayerRoles.rgwMagic[i][wRole];
         WORD wMagNum;
         if (wObj == 0 || wObj >= MAX_OBJECTS) continue;
         wMagNum = gpGlobals->g.rgObject[wObj].magic.wMagicNumber;
         if (gpGlobals->g.lprgMagic[wMagNum].wCostMP > 1 &&
             gpGlobals->g.lprgMagic[wMagNum].wCostMP <= gpGlobals->g.PlayerRoles.rgwMP[wRole] &&
             (SHORT)gpGlobals->g.lprgMagic[wMagNum].wBaseDamage < 0)
         {
            return TRUE;
         }
      }
   }
   return FALSE;
}

VOID
PAL_SmartCastInitRoundState(
   SMARTCASTROUNDSTATE *pState
)
{
   INT e;
   if (pState == NULL)
   {
      return;
   }
   memset(pState, 0, sizeof(*pState));
   for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
   {
      if (g_Battle.rgEnemy[e].wObjectID != 0 && (SHORT)g_Battle.rgEnemy[e].e.wHealth > 0)
      {
         pState->rgiEnemyVirtualHP[e] = (INT)g_Battle.rgEnemy[e].e.wHealth;
      }
   }
}

SMARTCASTDANGER
PAL_SmartCastCheckDanger(
   LPCWSTR             *ppszOutReason
)
{
   INT i, nDowned = 0, nCritical = 0, nInjured = 0;
   BOOL fAnyoneCanRevive = FALSE, fAnyoneCanHeal = FALSE;

   if (ppszOutReason != NULL) *ppszOutReason = NULL;
   if (gpGlobals == NULL)
   {
      return kSmartDangerNone;
   }

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
   {
      WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
      WORD wHP, wMaxHP;
      if (wRole >= MAX_PLAYER_ROLES) continue;
      wHP = gpGlobals->g.PlayerRoles.rgwHP[wRole];
      wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];

      if (wHP == 0)
      {
         nDowned++;
      }
      else if (wMaxHP > 0)
      {
         if ((DWORD)wHP * 100 <= (DWORD)wMaxHP * 25)
         {
            nCritical++;
            nInjured++;
         }
         else if ((DWORD)wHP * 100 <= (DWORD)wMaxHP * 45)
         {
            nInjured++;
         }
      }

      if (SMART_IsPartyMemberActable(wRole))
      {
         if (SMART_RoleHasUsableRevive(wRole)) fAnyoneCanRevive = TRUE;
         if (SMART_RoleHasUsableHeal(wRole))   fAnyoneCanHeal = TRUE;
      }
   }

   if (nDowned >= 2)
   {
      if (ppszOutReason) *ppszOutReason = L"遇险暂停：2名以上队友倒地！";
      return kSmartDangerMultiDown;
   }
   if (nDowned == 1 && !fAnyoneCanRevive)
   {
      if (ppszOutReason) *ppszOutReason = L"遇险暂停：队友倒地且无人能复活！";
      return kSmartDangerUnrevivableDown;
   }
   if ((nCritical >= 1 || nInjured >= 2) && !fAnyoneCanHeal)
   {
      if (ppszOutReason) *ppszOutReason = L"遇险暂停：血线危急且无人可治疗！";
      return kSmartDangerCriticalNoHeal;
   }

   return kSmartDangerNone;
}

static INT
SMART_CalcNormalAttackDamageToEnemy(
   WORD            wRole,
   INT             iEnemyIdx
)
{
   WORD wAtk = PAL_GetPlayerAttackStrength(wRole);
   WORD wDef = g_Battle.rgEnemy[iEnemyIdx].e.wDefense + (g_Battle.rgEnemy[iEnemyIdx].e.wLevel + 6) * 4;
   WORD wPhysRes = g_Battle.rgEnemy[iEnemyIdx].e.wPhysicalResistance;
   INT iDmg;

   if (wPhysRes >= 100)
   {
      return 0;
   }
   iDmg = PAL_SkillCalcBaseDamage(wAtk, wDef);
   if (wPhysRes > 0)
   {
      iDmg /= (INT)wPhysRes;
   }
   if (PAL_SkillRedesignEnabled() && PAL_SkillHasWineBuff(wRole))
   {
      iDmg = PAL_SkillApplyWineBuffBonus(iDmg, wRole);
   }
   if (gpGlobals->rgPlayerStatus[wRole][kStatusBravery] > 0)
   {
      iDmg = (iDmg * 3) / 2;
   }
   return (iDmg < 1) ? 1 : iDmg;
}

static BOOL
SMART_RoleHasControlAilment(
   WORD            wRole
)
{
   return (gpGlobals->rgPlayerStatus[wRole][kStatusSleep] > 0 ||
           gpGlobals->rgPlayerStatus[wRole][kStatusConfused] > 0 ||
           gpGlobals->rgPlayerStatus[wRole][kStatusParalyzed] > 0);
}

static BOOL
SMART_SkillCanCurePoison(
   SKILLID         id
)
{
   return (id == kSkillAN_HealLingxue ||
           id == kSkillLE_HealYuanling ||
           id == kSkillAN_HealYuanling);
}

static BOOL
SMART_RoleHasCurableSeverePoison(
   WORD            wRole
)
{
   INT index, i;
   WORD wHP, wMaxHP;
   INT ratio;

   if (gpGlobals == NULL || wRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   for (index = 0; index <= gpGlobals->wMaxPartyMemberIndex && index < MAX_PLAYERS_IN_PARTY; index++)
   {
      if (gpGlobals->rgParty[index].wPlayerRole == wRole)
      {
         break;
      }
   }
   if (index > gpGlobals->wMaxPartyMemberIndex || index >= MAX_PLAYERS_IN_PARTY)
   {
      return FALSE;
   }

   wHP = gpGlobals->g.PlayerRoles.rgwHP[wRole];
   wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];
   ratio = (wMaxHP > 0) ? (INT)(((DWORD)wHP * 1000) / (DWORD)wMaxHP) : 1000;

   for (i = 0; i < MAX_POISONS; i++)
   {
      WORD wPoisonObj = gpGlobals->rgPoisonStatus[i][index].wPoisonID;
      WORD wPoisonLv;
      if (wPoisonObj == 0 || wPoisonObj >= MAX_OBJECTS)
      {
         continue;
      }
      wPoisonLv = gpGlobals->g.rgObject[wPoisonObj].poison.wPoisonLevel;
      if (wPoisonLv >= 99 || wPoisonLv > 3)
      {
         continue;
      }
      if ((wPoisonLv >= 3 && ratio <= 600) || ratio <= 450)
      {
         return TRUE;
      }
   }
   return FALSE;
}

VOID
PAL_SmartCastPlanForPlayer(
   WORD                 wPartyIndex,
   SMARTCASTROUNDSTATE *pState,
   SMARTCASTACTION     *pOutAction
)
{
   WORD wRole, wLevel;
   SKILLID rgIDs[kSkillCount];
   INT nSkills = 0;
   INT i, e;

   if (pOutAction == NULL)
   {
      return;
   }
   pOutAction->wActionType = kBattleActionAttack;
   pOutAction->wObjectID   = 0;
   pOutAction->sTarget     = 0;

   if (gpGlobals == NULL || pState == NULL || wPartyIndex > gpGlobals->wMaxPartyMemberIndex)
   {
      return;
   }

   wRole = gpGlobals->rgParty[wPartyIndex].wPlayerRole;
   if (wRole >= MAX_PLAYER_ROLES)
   {
      return;
   }
   wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wRole];
   if (wLevel == 0) wLevel = 1;

   if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wRole))
   {
      nSkills = PAL_SkillListForRoleSchool(wRole, -1, TRUE, rgIDs, kSkillCount);

      // Priority 1: Revive downed ally not yet claimed this round
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
      {
         WORD wTRole = gpGlobals->rgParty[i].wPlayerRole;
         if (wTRole < MAX_PLAYER_ROLES &&
             gpGlobals->g.PlayerRoles.rgwHP[wTRole] == 0 &&
             !pState->rgfAllyRevived[i])
         {
            SKILLID bestRev = kSkillCount;
            INT bestHeal = -1;
            INT k;
            for (k = 0; k < nSkills; k++)
            {
               const SKILLDEF *def = PAL_SkillGetDef(rgIDs[k]);
               SKILLHEALRESULT hr;
               if (def == NULL || def->tier != kSkillTierHeal || !SMART_IsSkillUsableNow(rgIDs[k], wRole))
               {
                  continue;
               }
               PAL_SkillCalcHealSkill(rgIDs[k],
                  PAL_GetPlayerMagicStrength(wRole), PAL_GetPlayerDefense(wRole),
                  PAL_GetPlayerDexterity(wRole), PAL_GetPlayerFleeRate(wRole),
                  0, gpGlobals->g.PlayerRoles.rgwMaxHP[wTRole], 50, &hr);
               if (hr.fRevive && hr.iHealAmount > bestHeal)
               {
                  bestHeal = hr.iHealAmount;
                  bestRev = rgIDs[k];
               }
            }
            if (bestRev < kSkillCount)
            {
               pState->rgfAllyRevived[i] = TRUE;
               pOutAction->wActionType = kBattleActionMagic;
               pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestRev);
               pOutAction->sTarget = (SHORT)i;
               return;
            }
         }
      }

      // Priority 2: Emergency Heal (anyone <= 25% HP OR >= 2 allies <= 45% HP)
      {
         INT nCrit = 0, nLow = 0, iLowestIdx = -1;
         INT iLowestRatio = 1001;

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
         {
            WORD wTRole = gpGlobals->rgParty[i].wPlayerRole;
            WORD wTHP, wTMaxHP;
            INT ratio;
            if (wTRole >= MAX_PLAYER_ROLES || pState->rgfAllyHealed[i]) continue;
            wTHP = gpGlobals->g.PlayerRoles.rgwHP[wTRole];
            wTMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTRole];
            if (wTHP == 0 || wTMaxHP == 0) continue;

            ratio = (INT)(((DWORD)wTHP * 1000) / (DWORD)wTMaxHP);
            if (ratio <= 250) nCrit++;
            if (ratio <= 450) nLow++;
            if (ratio < iLowestRatio)
            {
               iLowestRatio = ratio;
               iLowestIdx = i;
            }
         }

         if (nCrit >= 1 || nLow >= 2)
         {
            SKILLID bestPartyHeal = kSkillCount, bestSingleHeal = kSkillCount;
            INT bestPartyAmt = -1, bestSingleAmt = -1;
            WORD wTargetRole = (iLowestIdx >= 0) ? gpGlobals->rgParty[iLowestIdx].wPlayerRole : wRole;
            WORD wMag = PAL_GetPlayerMagicStrength(wRole);
            WORD wDef = PAL_GetPlayerDefense(wRole);
            WORD wDex = PAL_GetPlayerDexterity(wRole);
            WORD wLuck = PAL_GetPlayerFleeRate(wRole);
            INT k;

            for (k = 0; k < nSkills; k++)
            {
               const SKILLDEF *def = PAL_SkillGetDef(rgIDs[k]);
               SKILLHEALRESULT hr;
               if (def == NULL || def->tier != kSkillTierHeal || !SMART_IsSkillUsableNow(rgIDs[k], wRole))
               {
                  continue;
               }
               PAL_SkillCalcHealSkill(rgIDs[k], wMag, wDef, wDex, wLuck,
                  gpGlobals->g.PlayerRoles.rgwHP[wTargetRole],
                  gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole], 50, &hr);
               if (hr.fRevive || hr.iHealAmount <= 0)
               {
                  continue;
               }
               if (def->fApplyToAll)
               {
                  if (hr.iHealAmount > bestPartyAmt)
                  {
                     bestPartyAmt = hr.iHealAmount;
                     bestPartyHeal = rgIDs[k];
                  }
               }
               else
               {
                  if (hr.iHealAmount > bestSingleAmt)
                  {
                     bestSingleAmt = hr.iHealAmount;
                     bestSingleHeal = rgIDs[k];
                  }
               }
            }

            if (nLow >= 2 && bestPartyHeal < kSkillCount)
            {
               for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
               {
                  WORD wTR = gpGlobals->rgParty[i].wPlayerRole;
                  if (wTR < MAX_PLAYER_ROLES && gpGlobals->g.PlayerRoles.rgwHP[wTR] > 0 &&
                      gpGlobals->g.PlayerRoles.rgwHP[wTR] < gpGlobals->g.PlayerRoles.rgwMaxHP[wTR])
                  {
                     pState->rgfAllyHealed[i] = TRUE;
                  }
               }
               pOutAction->wActionType = kBattleActionMagic;
               pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestPartyHeal);
               pOutAction->sTarget = -1;
               return;
            }
            if (bestSingleHeal < kSkillCount && iLowestIdx >= 0)
            {
               pState->rgfAllyHealed[iLowestIdx] = TRUE;
               pOutAction->wActionType = kBattleActionMagic;
               pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestSingleHeal);
               pOutAction->sTarget = (SHORT)iLowestIdx;
               return;
            }
            if (bestPartyHeal < kSkillCount)
            {
               for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
               {
                  WORD wTR = gpGlobals->rgParty[i].wPlayerRole;
                  if (wTR < MAX_PLAYER_ROLES && gpGlobals->g.PlayerRoles.rgwHP[wTR] > 0 &&
                      gpGlobals->g.PlayerRoles.rgwHP[wTR] < gpGlobals->g.PlayerRoles.rgwMaxHP[wTR])
                  {
                     pState->rgfAllyHealed[i] = TRUE;
                  }
               }
               pOutAction->wActionType = kBattleActionMagic;
               pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestPartyHeal);
               pOutAction->sTarget = -1;
               return;
            }
         }
      }

      // Priority 3: Cleanse critical hard control ailments or severe curable poison
      {
         INT iCleanseTarget = -1;
         INT iCleanseScore = 0;
         BOOL fNeedControl = FALSE, fNeedPoison = FALSE;

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
         {
            WORD wTR = gpGlobals->rgParty[i].wPlayerRole;
            INT score = 0;
            BOOL fCtrl = FALSE, fPois = FALSE;
            if (wTR >= MAX_PLAYER_ROLES || pState->rgfAllyCleansed[i] ||
                gpGlobals->g.PlayerRoles.rgwHP[wTR] == 0)
            {
               continue;
            }
            if (SMART_RoleHasControlAilment(wTR))
            {
               score = 20;
               fCtrl = TRUE;
            }
            else if (SMART_RoleHasCurableSeverePoison(wTR))
            {
               score = 10;
               fPois = TRUE;
            }
            if (score > iCleanseScore)
            {
               iCleanseScore = score;
               iCleanseTarget = i;
               fNeedControl = fCtrl;
               fNeedPoison = fPois;
            }
         }

         if (iCleanseTarget >= 0)
         {
            SKILLID bestCleanse = kSkillCount;
            WORD wBestCost = 0xFFFF;
            INT k;
            for (k = 0; k < nSkills; k++)
            {
               const SKILLDEF *def = PAL_SkillGetDef(rgIDs[k]);
               SKILLHEALRESULT hr;
               WORD wCost;
               if (def == NULL || def->tier != kSkillTierHeal || !SMART_IsSkillUsableNow(rgIDs[k], wRole))
               {
                  continue;
               }
               PAL_SkillCalcHealSkill(rgIDs[k], 100, 100, 100, 100, 50, 100, 50, &hr);
               if (hr.fRevive || !hr.fCleanse)
               {
                  continue;
               }
               if (!fNeedControl && fNeedPoison && !SMART_SkillCanCurePoison(rgIDs[k]))
               {
                  continue;
               }
               wCost = PAL_SkillGetResourceCost(rgIDs[k], wLevel, gpGlobals->g.PlayerRoles.rgwMaxHP[wRole]);
               if (wCost < wBestCost)
               {
                  wBestCost = wCost;
                  bestCleanse = rgIDs[k];
               }
            }
            if (bestCleanse < kSkillCount)
            {
               const SKILLDEF *cdef = PAL_SkillGetDef(bestCleanse);
               if (cdef->fApplyToAll)
               {
                  for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
                  {
                     pState->rgfAllyCleansed[i] = TRUE;
                  }
                  pOutAction->sTarget = -1;
               }
               else
               {
                  pState->rgfAllyCleansed[iCleanseTarget] = TRUE;
                  pOutAction->sTarget = (SHORT)iCleanseTarget;
               }
               pOutAction->wActionType = kBattleActionMagic;
               pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestCleanse);
               return;
            }
         }
      }

      // Priority 4: Optimal Damage (reuse skillredesign real math + virtual enemy HP)
      {
         INT nAliveEnemies = 0;
         INT iFirstAlive = 0;
         INT iTotalVirtualHP = 0;
         INT rgiNormalDmg[MAX_ENEMIES_IN_TEAM];
         INT iNormalBestEffDmg = 0;
         SHORT sNormalBestTarget = 0;
         BOOL fNormalAttackAll = PAL_PlayerCanAttackAll(wRole);
         BOOL fNormalClearsAll = FALSE;

         SKILLID bestSkill = kSkillCount;
         SHORT sBestSkillTarget = 0;
         INT iBestSkillEffDmg = -1;
         WORD wBestSkillCost = 0xFFFF;
         INT rgiBestSkillEnemyDmg[MAX_ENEMIES_IN_TEAM];
         INT k;

         memset(rgiNormalDmg, 0, sizeof(rgiNormalDmg));
         memset(rgiBestSkillEnemyDmg, 0, sizeof(rgiBestSkillEnemyDmg));

         for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
         {
            if (g_Battle.rgEnemy[e].wObjectID != 0 && pState->rgiEnemyVirtualHP[e] > 0)
            {
               INT d = SMART_CalcNormalAttackDamageToEnemy(wRole, e);
               rgiNormalDmg[e] = d;
               if (nAliveEnemies == 0) iFirstAlive = e;
               nAliveEnemies++;
               iTotalVirtualHP += pState->rgiEnemyVirtualHP[e];
            }
         }

         if (nAliveEnemies == 0)
         {
            // All enemies already virtually killed; pick any alive enemy for normal attack cleanup
            for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
            {
               if (g_Battle.rgEnemy[e].wObjectID != 0 && (SHORT)g_Battle.rgEnemy[e].e.wHealth > 0)
               {
                  pOutAction->wActionType = kBattleActionAttack;
                  pOutAction->wObjectID = 0;
                  pOutAction->sTarget = fNormalAttackAll ? -1 : (SHORT)e;
                  return;
               }
            }
            return;
         }

         if (fNormalAttackAll)
         {
            for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
            {
               if (pState->rgiEnemyVirtualHP[e] > 0)
               {
                  INT cap = (rgiNormalDmg[e] < pState->rgiEnemyVirtualHP[e]) ? rgiNormalDmg[e] : pState->rgiEnemyVirtualHP[e];
                  iNormalBestEffDmg += cap;
               }
            }
            sNormalBestTarget = -1;
            fNormalClearsAll = (iNormalBestEffDmg >= iTotalVirtualHP);
         }
         else
         {
            INT bestTieHP = 0x7FFFFFFF;
            sNormalBestTarget = (SHORT)iFirstAlive;
            for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
            {
               if (pState->rgiEnemyVirtualHP[e] > 0)
               {
                  INT cap = (rgiNormalDmg[e] < pState->rgiEnemyVirtualHP[e]) ? rgiNormalDmg[e] : pState->rgiEnemyVirtualHP[e];
                  if (cap > iNormalBestEffDmg ||
                      (cap == iNormalBestEffDmg && pState->rgiEnemyVirtualHP[e] < bestTieHP))
                  {
                     iNormalBestEffDmg = cap;
                     bestTieHP = pState->rgiEnemyVirtualHP[e];
                     sNormalBestTarget = (SHORT)e;
                  }
               }
            }
            fNormalClearsAll = (nAliveEnemies == 1 && rgiNormalDmg[sNormalBestTarget] >= pState->rgiEnemyVirtualHP[sNormalBestTarget]);
         }

         if (!fNormalClearsAll)
         {
            BOOL fHasBravery = (gpGlobals->rgPlayerStatus[wRole][kStatusBravery] > 0);
            WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];

            for (k = 0; k < nSkills; k++)
            {
               const SKILLDEF *def = PAL_SkillGetDef(rgIDs[k]);
               WORD wEvalWep, wAtk, wMag, wDef, wDex, wLuck, wCost;
               INT rgiDmg[MAX_ENEMIES_IN_TEAM];
               INT iEffTotal = 0;
               SHORT sCandTarget = -1;

               if (def == NULL || !def->fToEnemy ||
                   def->tier == kSkillTierHeal || def->tier == kSkillTierBuff || def->tier == kSkillTierSpecial ||
                   rgIDs[k] == kSkillXY_JiuShen)
               {
                  continue;
               }
               if (!SMART_IsSkillUsableNow(rgIDs[k], wRole))
               {
                  continue;
               }

               wEvalWep = SMART_GetWeaponForSkillEval(wRole, def);
               PAL_SkillGetRoleStatsWithWeapon(wRole, wEvalWep, &wAtk, &wMag, &wDef, &wDex, &wLuck);
               wCost = PAL_SkillGetResourceCost(rgIDs[k], wLevel, wMaxHP);
               memset(rgiDmg, 0, sizeof(rgiDmg));

               for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
               {
                  SKILLDAMAGERESULT dr;
                  WORD wEnemyObj = g_Battle.rgEnemy[e].wObjectID;
                  WORD wEnemyDef, wEnemyHP, wEnemyMaxHP;
                  BOOL fEnemyBoss;
                  INT totalPerEnemy;

                  if (wEnemyObj == 0 || pState->rgiEnemyVirtualHP[e] <= 0)
                  {
                     continue;
                  }
                  wEnemyDef = g_Battle.rgEnemy[e].e.wDefense + (g_Battle.rgEnemy[e].e.wLevel + 6) * 4;
                  wEnemyHP = (WORD)pState->rgiEnemyVirtualHP[e];
                  wEnemyMaxHP = PAL_ItemGetBattleSlotMaxHP(e, wEnemyObj);
                  if (wEnemyMaxHP < wEnemyHP) wEnemyMaxHP = wEnemyHP;
                  fEnemyBoss = PAL_BattleEnemyIsBoss(e);

                  PAL_SkillCalcAttackSkill(rgIDs[k], wLevel,
                     wAtk, wMag, wDef, wDex, wLuck, fHasBravery,
                     wEnemyDef, wEnemyHP, wEnemyMaxHP,
                     g_Battle.rgEnemy[e].e.wElemResistance,
                     g_Battle.rgEnemy[e].e.wPoisonResistance,
                     g_Battle.rgEnemy[e].e.wPhysicalResistance,
                     PAL_SkillGetEnemyHolyTag(wEnemyObj),
                     fEnemyBoss, 50, &dr);

                  totalPerEnemy = dr.iDamage * dr.iDualHitCount + dr.iExtraPercentDamage;
                  if (totalPerEnemy < 0) totalPerEnemy = 0;
                  rgiDmg[e] = totalPerEnemy;
               }

               if (def->fApplyToAll)
               {
                  for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
                  {
                     if (pState->rgiEnemyVirtualHP[e] > 0)
                     {
                        INT cap = (rgiDmg[e] < pState->rgiEnemyVirtualHP[e]) ? rgiDmg[e] : pState->rgiEnemyVirtualHP[e];
                        iEffTotal += cap;
                     }
                  }
                  sCandTarget = -1;
               }
               else
               {
                  INT bestRaw = -1;
                  INT bestTieHP = 0x7FFFFFFF;
                  for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
                  {
                     if (pState->rgiEnemyVirtualHP[e] > 0)
                     {
                        INT cap = (rgiDmg[e] < pState->rgiEnemyVirtualHP[e]) ? rgiDmg[e] : pState->rgiEnemyVirtualHP[e];
                        if (cap > iEffTotal ||
                            (cap == iEffTotal && (rgiDmg[e] > bestRaw ||
                             (rgiDmg[e] == bestRaw && pState->rgiEnemyVirtualHP[e] < bestTieHP))))
                        {
                           iEffTotal = cap;
                           bestRaw = rgiDmg[e];
                           bestTieHP = pState->rgiEnemyVirtualHP[e];
                           sCandTarget = (SHORT)e;
                        }
                     }
                  }
               }

               if (iEffTotal > iBestSkillEffDmg ||
                   (iEffTotal == iBestSkillEffDmg && iEffTotal > 0 && wCost < wBestSkillCost))
               {
                  iBestSkillEffDmg = iEffTotal;
                  wBestSkillCost = wCost;
                  bestSkill = rgIDs[k];
                  sBestSkillTarget = sCandTarget;
                  memcpy(rgiBestSkillEnemyDmg, rgiDmg, sizeof(rgiDmg));
               }
            }
         }

         if (!fNormalClearsAll && bestSkill < kSkillCount && iBestSkillEffDmg > iNormalBestEffDmg)
         {
            pOutAction->wActionType = kBattleActionMagic;
            pOutAction->wObjectID = PAL_SkillObjectIDFromID(bestSkill);
            pOutAction->sTarget = sBestSkillTarget;
            if (sBestSkillTarget == -1)
            {
               for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
               {
                  pState->rgiEnemyVirtualHP[e] -= rgiBestSkillEnemyDmg[e];
                  if (pState->rgiEnemyVirtualHP[e] < 0) pState->rgiEnemyVirtualHP[e] = 0;
               }
            }
            else if (sBestSkillTarget >= 0 && sBestSkillTarget < MAX_ENEMIES_IN_TEAM)
            {
               pState->rgiEnemyVirtualHP[sBestSkillTarget] -= rgiBestSkillEnemyDmg[sBestSkillTarget];
               if (pState->rgiEnemyVirtualHP[sBestSkillTarget] < 0) pState->rgiEnemyVirtualHP[sBestSkillTarget] = 0;
            }
            return;
         }

         // Fallback to normal attack (also used when normal attack kills cleanly)
         pOutAction->wActionType = kBattleActionAttack;
         pOutAction->wObjectID = 0;
         pOutAction->sTarget = sNormalBestTarget;
         if (sNormalBestTarget == -1)
         {
            for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
            {
               pState->rgiEnemyVirtualHP[e] -= rgiNormalDmg[e];
               if (pState->rgiEnemyVirtualHP[e] < 0) pState->rgiEnemyVirtualHP[e] = 0;
            }
         }
         else if (sNormalBestTarget >= 0 && sNormalBestTarget < MAX_ENEMIES_IN_TEAM)
         {
            pState->rgiEnemyVirtualHP[sNormalBestTarget] -= rgiNormalDmg[sNormalBestTarget];
            if (pState->rgiEnemyVirtualHP[sNormalBestTarget] < 0) pState->rgiEnemyVirtualHP[sNormalBestTarget] = 0;
         }
         return;
      }
   }

   // Vanilla mode fallback: pick highest safe offensive spell (never wCostMP==1 / summon / item) or attack
   {
      WORD wBestMagic = 0;
      INT iBestScore = 0;
      SHORT sTarget = 0;

      for (e = 0; e <= (INT)g_Battle.wMaxEnemyIndex && e < MAX_ENEMIES_IN_TEAM; e++)
      {
         if (g_Battle.rgEnemy[e].wObjectID != 0 && pState->rgiEnemyVirtualHP[e] > 0)
         {
            sTarget = (SHORT)e;
            break;
         }
      }

      if (gpGlobals->rgPlayerStatus[wRole][kStatusSilence] == 0)
      {
         for (i = 0; i < MAX_PLAYER_MAGICS; i++)
         {
            WORD wObj = gpGlobals->g.PlayerRoles.rgwMagic[i][wRole];
            WORD wMagNum;
            SHORT sBase;
            if (wObj == 0 || wObj >= MAX_OBJECTS) continue;
            wMagNum = gpGlobals->g.rgObject[wObj].magic.wMagicNumber;
            sBase = (SHORT)gpGlobals->g.lprgMagic[wMagNum].wBaseDamage;
            if (gpGlobals->g.lprgMagic[wMagNum].wCostMP <= 1 ||
                gpGlobals->g.lprgMagic[wMagNum].wCostMP > gpGlobals->g.PlayerRoles.rgwMP[wRole] ||
                sBase <= 0 ||
                !(gpGlobals->g.rgObject[wObj].magic.wFlags & kMagicFlagUsableInBattle) ||
                !(gpGlobals->g.rgObject[wObj].magic.wFlags & kMagicFlagUsableToEnemy))
            {
               continue;
            }
            if (sBase > iBestScore)
            {
               iBestScore = sBase;
               wBestMagic = wObj;
            }
         }
      }

      if (wBestMagic != 0)
      {
         pOutAction->wActionType = kBattleActionMagic;
         pOutAction->wObjectID = wBestMagic;
         pOutAction->sTarget = (gpGlobals->g.rgObject[wBestMagic].magic.wFlags & kMagicFlagApplyToAll) ? -1 : sTarget;
      }
      else
      {
         pOutAction->wActionType = kBattleActionAttack;
         pOutAction->wObjectID = 0;
         pOutAction->sTarget = PAL_PlayerCanAttackAll(wRole) ? -1 : sTarget;
      }
   }
}

// ============================================================================
// Purple-Gold Gourd 3D Alchemy Recipes & Refinement (v1.1)
// ============================================================================

static const GOURDRECIPE c_rgGourdRecipes[] =
{
   // 妖灵葫 -> 炼丹药 / 补品 / 基础永久丹
   { kGourdCatYao,   3,  99, L"止血草",     L"低" },
   { kGourdCatYao,   4, 104, L"鼠儿果",     L"低" },
   { kGourdCatYao,   8, 100, L"行军丹",     L"低" },
   { kGourdCatYao,  14, 101, L"金创药",     L"中" },
   { kGourdCatYao,  16, 107, L"灵山仙芝",   L"中" },
   { kGourdCatYao,  25, 111, L"灵葫仙丹",   L"特" },
   { kGourdCatYao,  35, 103, L"紫菁玉蓉膏", L"高" },
   { kGourdCatYao,  35, 109, L"天仙玉露",   L"高" },
   { kGourdCatYao,  80, 113, L"女娲石",     L"顶" },
   { kGourdCatYao,  80, 112, L"试炼果",     L"顶" },

   // 毒灵葫 -> 炼毒物 / 毒镖 / 解毒药
   { kGourdCatDu,    4,  87, L"雄黄",       L"低" },
   { kGourdCatDu,    6, 115, L"蜂巢",       L"低" },
   { kGourdCatDu,   12, 119, L"毒蟾卵",     L"中" },
   { kGourdCatDu,   16, 130, L"腹蛇涎",     L"中" },
   { kGourdCatDu,   22, 157, L"毒龙砂",     L"中" },
   { kGourdCatDu,   28, 159, L"缠魂丝",     L"高" },
   { kGourdCatDu,   45, 278, L"毒龙胆",     L"高" },
   { kGourdCatDu,   55, 136, L"九阴散",     L"顶" },

   // 蛊灵葫 -> 炼蛊虫（含顶级高阈值兑换金蚕王）
   { kGourdCatGu,    6, 148, L"蛊",         L"低" },
   { kGourdCatGu,   15, 144, L"隐蛊",       L"中" },
   { kGourdCatGu,   18, 147, L"冰蚕蛊",     L"中" },
   { kGourdCatGu,   30, 152, L"傀儡虫",     L"中" },
   { kGourdCatGu,   65, 149, L"赤血蚕",     L"高" },
   { kGourdCatGu,   85, 145, L"灵蛊",       L"高" },
   { kGourdCatGu,  180, 150, L"金蚕王",     L"顶" },
};

DWORD
PAL_SkillGetGourdPool(
   GOURDCATEGORY   eCat
)
{
   switch (eCat)
   {
   case kGourdCatYao: return g_SkillSave.dwGourdYao;
   case kGourdCatDu:  return g_SkillSave.dwGourdDu;
   case kGourdCatGu:  return g_SkillSave.dwGourdGu;
   default:           return 0;
   }
}

INT
PAL_SkillGetGourdRecipeCount(
   GOURDCATEGORY   eCat
)
{
   INT i, count = 0;
   INT total = (INT)(sizeof(c_rgGourdRecipes) / sizeof(c_rgGourdRecipes[0]));
   for (i = 0; i < total; i++)
   {
      if (c_rgGourdRecipes[i].eCategory == eCat)
      {
         count++;
      }
   }
   return count;
}

const GOURDRECIPE *
PAL_SkillGetGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex
)
{
   INT i, seen = 0;
   INT total = (INT)(sizeof(c_rgGourdRecipes) / sizeof(c_rgGourdRecipes[0]));
   if (iIndex < 0)
   {
      return NULL;
   }
   for (i = 0; i < total; i++)
   {
      if (c_rgGourdRecipes[i].eCategory == eCat)
      {
         if (seen == iIndex)
         {
            return &c_rgGourdRecipes[i];
         }
         seen++;
      }
   }
   return NULL;
}

BOOL
PAL_SkillCanRefineGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex
)
{
   const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(eCat, iIndex);
   if (gpGlobals == NULL || r == NULL)
   {
      return FALSE;
   }
   return (PAL_SkillGetGourdPool(eCat) >= (DWORD)r->wCost);
}

BOOL
PAL_SkillRefineGourdRecipe(
   GOURDCATEGORY   eCat,
   INT             iIndex,
   WORD           *pwOutItemID
)
{
   const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(eCat, iIndex);
   if (pwOutItemID != NULL)
   {
      *pwOutItemID = 0;
   }
   if (!PAL_SkillCanRefineGourdRecipe(eCat, iIndex))
   {
      return FALSE;
   }

   switch (eCat)
   {
   case kGourdCatYao: g_SkillSave.dwGourdYao -= r->wCost; break;
   case kGourdCatDu:  g_SkillSave.dwGourdDu  -= r->wCost; break;
   case kGourdCatGu:  g_SkillSave.dwGourdGu  -= r->wCost; break;
   default:           return FALSE;
   }

   if (gpGlobals->wCollectValue > r->wCost)
   {
      gpGlobals->wCollectValue = (WORD)(gpGlobals->wCollectValue - r->wCost);
   }
   else
   {
      gpGlobals->wCollectValue = 0;
   }

   PAL_AddItemToInventory(r->wItemID, 1);
   if (pwOutItemID != NULL)
   {
      *pwOutItemID = r->wItemID;
   }
   return TRUE;
}

#ifndef UNIT_TEST

static BOOL
PAL_SkillTestSaveScriptGivesAnyName(
   WORD            wScriptEntry,
   const LPCWSTR  *rgszNames,
   INT             iCount
)
{
   INT steps;
   WORD cur = wScriptEntry;

   if (cur == 0 || gpGlobals == NULL || gpGlobals->g.lprgScriptEntry == NULL)
   {
      return FALSE;
   }

   for (steps = 0; steps < 64 && cur > 0 && cur < (WORD)gpGlobals->g.nScriptEntry; steps++)
   {
      LPSCRIPTENTRY p = &gpGlobals->g.lprgScriptEntry[cur];
      if (p->wOperation == 0x0000)
      {
         break;
      }
      if (p->wOperation == 0x001F && p->rgwOperand[0] < MAX_OBJECTS)
      {
         LPCWSTR szItem = PAL_GetWord(p->rgwOperand[0]);
         if (szItem != NULL && szItem[0] != L'\0')
         {
            INT j;
            for (j = 0; j < iCount; j++)
            {
               if (wcsstr(szItem, rgszNames[j]) != NULL)
               {
                  return TRUE;
               }
            }
         }
      }
      if (p->wOperation == 0x0002)
      {
         cur = p->rgwOperand[0];
      }
      else
      {
         cur++;
      }
   }
   return FALSE;
}

static WORD
PAL_SkillTestSaveFindSceneByTreasure(
   const LPCWSTR  *rgszNames,
   INT             iCount
)
{
   WORD s;
   if (gpGlobals == NULL || gpGlobals->g.lprgEventObject == NULL)
   {
      return 0;
   }

   for (s = 1; s <= MAX_SCENES; s++)
   {
      WORD wBegin = gpGlobals->g.rgScene[s - 1].wEventObjectIndex;
      WORD wEnd = (s < MAX_SCENES)
         ? gpGlobals->g.rgScene[s].wEventObjectIndex
         : (WORD)gpGlobals->g.nEventObject;
      WORD e;

      if (wEnd > (WORD)gpGlobals->g.nEventObject)
      {
         wEnd = (WORD)gpGlobals->g.nEventObject;
      }

      for (e = wBegin; e < wEnd; e++)
      {
         LPEVENTOBJECT pObj = &gpGlobals->g.lprgEventObject[e];
         if (pObj->wTriggerScript != 0 &&
            PAL_SkillTestSaveScriptGivesAnyName(pObj->wTriggerScript, rgszNames, iCount))
         {
            return s;
         }
      }
   }
   return 0;
}

static BOOL
PAL_SkillTestSaveFindEntranceTile(
   WORD            wTargetScene,
   INT            *piOutX,
   INT            *piOutY,
   INT            *piOutH,
   WORD           *pwOutMusic,
   WORD           *pwOutBattleMusic,
   WORD           *pwOutBattleField
)
{
   INT i, j;
   BOOL fFoundPos = FALSE;

   if (gpGlobals == NULL || gpGlobals->g.lprgScriptEntry == NULL)
   {
      return FALSE;
   }

   // Scan scene's own enter script for music / battle music / battlefield
   {
      WORD cur = gpGlobals->g.rgScene[wTargetScene - 1].wScriptOnEnter;
      INT steps;
      for (steps = 0; steps < 32 && cur > 0 && cur < (WORD)gpGlobals->g.nScriptEntry; steps++, cur++)
      {
         LPSCRIPTENTRY p = &gpGlobals->g.lprgScriptEntry[cur];
         if (p->wOperation == 0x0000) break;
         if (p->wOperation == 0x0043 && pwOutMusic != NULL && *pwOutMusic == 0)
            *pwOutMusic = p->rgwOperand[0];
         if (p->wOperation == 0x0045 && pwOutBattleMusic != NULL && *pwOutBattleMusic == 0)
            *pwOutBattleMusic = p->rgwOperand[0];
         if (p->wOperation == 0x004A && pwOutBattleField != NULL && *pwOutBattleField == 0)
            *pwOutBattleField = p->rgwOperand[0];
      }
   }

   // Find a 0x0059 (ChangeScene) targeting wTargetScene followed by 0x0046 (SetPartyPosition) in the SAME script
   for (i = 1; i < gpGlobals->g.nScriptEntry; i++)
   {
      LPSCRIPTENTRY p = &gpGlobals->g.lprgScriptEntry[i];
      if (p->wOperation == 0x0059 && p->rgwOperand[0] == wTargetScene)
      {
         for (j = 1; j <= 10; j++)
         {
            INT idx = i + j;
            if (idx <= 0 || idx >= gpGlobals->g.nScriptEntry) break;
            LPSCRIPTENTRY q = &gpGlobals->g.lprgScriptEntry[idx];
            if (q->wOperation == 0x0000) break;
            if (q->wOperation == 0x0046 && !fFoundPos)
            {
               *piOutX = (INT)q->rgwOperand[0];
               *piOutY = (INT)q->rgwOperand[1];
               *piOutH = (INT)(q->rgwOperand[2] ? 1 : 0);
               fFoundPos = TRUE;
            }
            if (q->wOperation == 0x0043 && pwOutMusic != NULL && *pwOutMusic == 0)
               *pwOutMusic = q->rgwOperand[0];
            if (q->wOperation == 0x0045 && pwOutBattleMusic != NULL && *pwOutBattleMusic == 0)
               *pwOutBattleMusic = q->rgwOperand[0];
            if (q->wOperation == 0x004A && pwOutBattleField != NULL && *pwOutBattleField == 0)
               *pwOutBattleField = q->rgwOperand[0];
         }
         if (fFoundPos) break;
      }
   }

   return fFoundPos;
}

static BOOL
PAL_SkillTestSaveIsValidFloorTile(
   INT             x,
   INT             y,
   INT             h,
   LPCPALMAP       lpMap
)
{
   DWORD d;
   WORD wBottomIdx;
   if (lpMap == NULL || x < 2 || x >= 62 || y < 4 || y >= 124 || h < 0 || h > 1)
   {
      return FALSE;
   }
   if (PAL_MapTileIsBlocked((BYTE)x, (BYTE)y, (BYTE)h, lpMap))
   {
      return FALSE;
   }
   d = lpMap->Tiles[y][x][h];
   wBottomIdx = (WORD)((d & 0xFF) | ((d >> 4) & 0x100));
   return (wBottomIdx != 0);
}

static WORD
PAL_SkillTestSaveFindItemByKeywords(
   const LPCWSTR  *rgszKeywords,
   INT             iCount
)
{
   INT k;
   WORD obj;
   for (k = 0; k < iCount; k++)
   {
      for (obj = 1; obj < MAX_OBJECTS; obj++)
      {
         LPCWSTR sz = PAL_GetWord(obj);
         if (sz != NULL && sz[0] != L'\0' && wcsstr(sz, rgszKeywords[k]) != NULL)
         {
            return obj;
         }
      }
   }
   return 0;
}

static WORD
PAL_SkillTestSaveFindEquipByKeywords(
   const LPCWSTR  *rgszKeywords,
   INT             iCount
)
{
   INT k;
   WORD obj;
   for (k = 0; k < iCount; k++)
   {
      for (obj = 1; obj < MAX_OBJECTS; obj++)
      {
         LPCWSTR sz = PAL_GetWord(obj);
         if (sz != NULL && sz[0] != L'\0' &&
             (gpGlobals->g.rgObject[obj].item.wFlags & kItemFlagEquipable) &&
             wcsstr(sz, rgszKeywords[k]) != NULL)
         {
            return obj;
         }
      }
   }
   return 0;
}

static WORD
PAL_SkillTestSaveFindEquipForRole(
   WORD            wPlayerRole,
   const LPCWSTR  *rgszKeywords,
   INT             iCount
)
{
   INT k;
   WORD obj;
   for (k = 0; k < iCount; k++)
   {
      for (obj = 1; obj < MAX_OBJECTS; obj++)
      {
         LPCWSTR sz = PAL_GetWord(obj);
         if (sz != NULL && sz[0] != L'\0' &&
             wcsstr(sz, rgszKeywords[k]) != NULL &&
             PAL_SkillCanRoleEquipItem(obj, wPlayerRole))
         {
            return obj;
         }
      }
   }
   return 0;
}

static WORD
PAL_SkillTestSaveFindWeaponForRole(
   WORD            wPlayerRole,
   SKILLWEAPONREQ  reqType,
   const LPCWSTR  *rgszPreferred,
   INT             iPrefCount
)
{
   INT k;
   WORD obj, wFallback = 0;

   for (k = 0; k < iPrefCount; k++)
   {
      for (obj = 1; obj < MAX_OBJECTS; obj++)
      {
         LPCWSTR sz = PAL_GetWord(obj);
         if (sz != NULL && sz[0] != L'\0' &&
            wcsstr(sz, rgszPreferred[k]) != NULL &&
            PAL_SkillIsItemWeaponForRole(obj, wPlayerRole))
         {
            return obj;
         }
      }
   }

   for (obj = 1; obj < MAX_OBJECTS; obj++)
   {
      LPCWSTR sz = PAL_GetWord(obj);
      if (sz != NULL && sz[0] != L'\0' &&
         PAL_SkillIsItemWeaponForRole(obj, wPlayerRole) &&
         PAL_SkillDetectWeaponTypeByName(sz) == reqType)
      {
         wFallback = obj; // prefer later-ID (stronger) weapon
      }
   }
   return wFallback;
}

BOOL
PAL_SkillRedesignGenerateTestSaves(
   WORD           *pwOutScene,
   INT            *piOutTileX,
   INT            *piOutTileY
)
{
   static const LPCWSTR c_rgszAbyssItems[] = {
      L"白虎之铠", L"白虎之鎧", L"朱雀战衣", L"朱雀戰衣",
      L"玄武战袍", L"玄武戰袍", L"巫月神刀"
   };
   static const LPCWSTR c_rgszPalaceItems[] = {
      L"太极剑", L"太極劍", L"冥蛇杖", L"青龙宝甲", L"青龍寶甲"
   };
   static const LPCWSTR c_rgszPrefSword[]     = { L"太极剑", L"太極劍", L"磐龙剑", L"磐龍劍", L"纯阳剑", L"純陽劍", L"七星剑", L"七星劍" };
   static const LPCWSTR c_rgszPrefSwordYR[]   = { L"无尘剑", L"無塵劍", L"凤鸣剑", L"鳳鳴劍", L"凤鸣刀", L"鳳鳴刀", L"七星剑", L"七星劍" };
   static const LPCWSTR c_rgszPrefDualSword[] = { L"女娲双剑", L"女媧雙劍", L"双龙剑", L"雙龍劍", L"仙女剑", L"仙女劍", L"柳月刀", L"芙蓉刀" };
   static const LPCWSTR c_rgszPrefWhip[]      = { L"白玉龙骨鞭", L"白玉龍骨鞭", L"赤练鞭", L"赤練鞭", L"金蛇鞭", L"九截鞭", L"银丝软鞭", L"銀絲軟鞭", L"长鞭", L"長鞭" };
   static const LPCWSTR c_rgszPrefStaff[]     = { L"天蛇杖", L"鬼头杖", L"鬼頭杖", L"青蛇杖" };
   static const LPCWSTR c_rgszPrefStaffAN[]   = { L"冥蛇杖", L"鬼头杖", L"鬼頭杖", L"青蛇杖" };
   static const LPCWSTR c_rgszPrefBlade[]     = { L"巫月神刀", L"玄冥宝刀", L"玄冥寶刀", L"鬼牙刀", L"苗刀" };
   static const LPCWSTR c_rgszHeadXY[]        = { L"冲天冠", L"沖天冠", L"紫金冠", L"天蚕丝带", L"天蠶絲帶" };
   static const LPCWSTR c_rgszHeadYR[]        = { L"金凤云冠", L"金鳳雲冠", L"凤凰羽毛", L"鳳凰羽毛", L"天蚕丝带", L"天蠶絲帶" };
   static const LPCWSTR c_rgszHeadLE[]        = { L"梦华天蛇冠", L"夢華天蛇冠", L"天蚕丝带", L"天蠶絲帶", L"凤凰羽毛", L"鳳凰羽毛" };
   static const LPCWSTR c_rgszHeadAN[]        = { L"白苗银冠", L"白苗銀冠", L"珍珠冠", L"凤凰羽毛", L"鳳凰羽毛" };
   static const LPCWSTR c_rgszCloakXY[]       = { L"龙纹披风", L"龍紋披風", L"虎纹披风", L"虎紋披風" };
   static const LPCWSTR c_rgszCloakYR[]       = { L"玄女霓裳", L"凤纹披风", L"鳳紋披風", L"霓虹羽衣" };
   static const LPCWSTR c_rgszCloakLE[]       = { L"圣灵披风", L"聖靈披風", L"凤纹披风", L"鳳紋披風" };
   static const LPCWSTR c_rgszCloakAN[]       = { L"凤纹披风", L"鳳紋披風", L"霓虹羽衣", L"虎纹披风", L"虎紋披風" };
   static const LPCWSTR c_rgszBodyXY[]        = { L"玄武战袍", L"玄武戰袍", L"天蚕宝衣", L"天蠶寶衣" };
   static const LPCWSTR c_rgszBodyYR[]        = { L"白虎之铠", L"白虎之鎧", L"天蚕宝衣", L"天蠶寶衣" };
   static const LPCWSTR c_rgszBodyLE[]        = { L"青龙宝甲", L"青龍寶甲", L"天蚕宝衣", L"天蠶寶衣" };
   static const LPCWSTR c_rgszBodyAN[]        = { L"朱雀战衣", L"朱雀戰衣", L"天蚕宝衣", L"天蠶寶衣" };
   static const LPCWSTR c_rgszFootXY[]        = { L"步云靴", L"步雲靴", L"龙鳞靴", L"龍鱗靴" };
   static const LPCWSTR c_rgszFootYR[]        = { L"凌波神靴", L"魅影神靴", L"龙鳞靴", L"龍鱗靴" };
   static const LPCWSTR c_rgszFootLE[]        = { L"莲花靴", L"蓮花靴", L"龙鳞靴", L"龍鱗靴" };
   static const LPCWSTR c_rgszFootAN[]        = { L"魅影神靴", L"虎皮靴", L"龙鳞靴", L"龍鱗靴", L"疾风靴", L"疾風靴" };
   static const LPCWSTR c_rgszWearXY[]        = { L"金罡珠", L"土灵珠", L"土靈珠" };
   static const LPCWSTR c_rgszWearYR[]        = { L"青龙碧血玉", L"青龍碧血玉", L"风灵珠", L"風靈珠" };
   static const LPCWSTR c_rgszWearLE[]        = { L"圣灵珠", L"聖靈珠", L"玉佛珠" };
   static const LPCWSTR c_rgszWearAN[]        = { L"五毒珠", L"火灵珠", L"火靈珠" };
   static const LPCWSTR c_rgszStockEquip[][2] = {
      // Ultimate & redesigned weapons (existing + planned virtual items)
      { L"太极剑", L"太極劍" },
      { L"无尘剑", L"無塵劍" },
      { L"磐龙剑", L"磐龍劍" },
      { L"七星剑", L"七星劍" },
      { L"凤鸣剑", L"鳳鳴劍" },
      { L"凤鸣刀", L"鳳鳴刀" },
      { L"女娲双剑", L"女媧雙劍" },
      { L"双龙剑", L"雙龍劍" },
      { L"白玉龙骨鞭", L"白玉龍骨鞭" },
      { L"赤练鞭", L"赤練鞭" },
      { L"金蛇鞭", L"金蛇鞭" },
      { L"银丝软鞭", L"銀絲軟鞭" },
      { L"天蛇杖", L"天蛇杖" },
      { L"冥蛇杖", L"冥蛇杖" },
      { L"桃木杖", L"桃木杖" },
      { L"灵木杖", L"靈木杖" },
      { L"巫月神刀", L"巫月神刀" },
      { L"玄冥宝刀", L"玄冥寶刀" },
      // Headgears
      { L"冲天冠", L"沖天冠" },
      { L"金凤云冠", L"金鳳雲冠" },
      { L"梦华天蛇冠", L"夢華天蛇冠" },
      { L"白苗银冠", L"白苗銀冠" },
      { L"凤凰羽毛", L"鳳凰羽毛" },
      { L"珍珠冠", L"珍珠冠" },
      // Cloaks
      { L"龙纹披风", L"龍紋披風" },
      { L"玄女霓裳", L"玄女霓裳" },
      { L"圣灵披风", L"聖靈披風" },
      { L"凤纹披风", L"鳳紋披風" },
      { L"霓虹羽衣", L"霓虹羽衣" },
      // Four Sacred Beast Armors
      { L"玄武战袍", L"玄武戰袍" },
      { L"白虎之铠", L"白虎之鎧" },
      { L"青龙宝甲", L"青龍寶甲" },
      { L"朱雀战衣", L"朱雀戰衣" },
      // Boots
      { L"步云靴", L"步雲靴" },
      { L"凌波神靴", L"凌波神靴" },
      { L"莲花靴", L"蓮花靴" },
      { L"魅影神靴", L"魅影神靴" },
      { L"龙鳞靴", L"龍鱗靴" },
      // Accessories (5 Elemental Beads + Five-Poison Bead + Ultimate Beads)
      { L"五毒珠", L"五毒珠" },
      { L"金罡珠", L"金罡珠" },
      { L"圣灵珠", L"聖靈珠" },
      { L"青龙碧血玉", L"青龍碧血玉" },
      { L"风灵珠", L"風靈珠" },
      { L"雷灵珠", L"雷靈珠" },
      { L"水灵珠", L"水靈珠" },
      { L"火灵珠", L"火靈珠" },
      { L"土灵珠", L"土靈珠" },
      { L"寿葫芦", L"壽葫蘆" },
      { L"玉佛珠", L"玉佛珠" },
      { L"豹牙手环", L"豹牙手環" },
      { L"乾坤镜", L"乾坤鏡" }
   };
   static const LPCWSTR c_rgszGourd[]     = { L"紫金葫芦", L"紫金葫蘆" };
   static const LPCWSTR c_rgszConsumables[][2] = {
      { L"天仙玉露", L"天仙玉露" },
      { L"鼠儿果",   L"鼠兒果" },
      { L"灵山仙芝", L"靈山仙芝" },
      { L"神仙茶",   L"神仙茶" },
      { L"还魂香",   L"還魂香" },
      { L"天香续命露", L"天香續命露" },
      { L"灵葫仙丹", L"靈葫仙丹" }
   };

   WORD wTargetScene = 0;
   WORD wStoryScene = 0;
   INT tx = 20, ty = 40, th = 0;
   WORD wMusic = 0, wBattleMusic = 0, wBattleField = 0;
   BOOL fPrevEnable, fPrevStory;
   BOOL fTileValid = FALSE;
   FILE *fpMap = NULL, *fpGop = NULL;
   LPPALMAP lpMap = NULL;
   WORD wRoles[4] = { SKILL_ROLE_XIAOYAO, SKILL_ROLE_LINGER, SKILL_ROLE_YUERU, SKILL_ROLE_ANU };
   WORD wSwordXY, wSwordYR, wSwordLE, wWhipYR, wStaffLE, wStaffAN, wBladeAN, wObj;
   INT i, px, py;

   if (gpGlobals == NULL)
   {
      return FALSE;
   }

   fPrevEnable = gConfig.fEnableSkillRedesign;
   fPrevStory  = gConfig.fEnableStoryRedesign;
   gConfig.fEnableSkillRedesign = TRUE;
   gConfig.fEnableStoryRedesign = TRUE;

   // Load authentic default DATA.MKF + SSS.MKF data
   PAL_InitGameData(0);

   // 1. Locate Black Miao Underground (无底深渊), fallback to 南诏地下宫殿
   wTargetScene = PAL_SkillTestSaveFindSceneByTreasure(c_rgszAbyssItems, (INT)(sizeof(c_rgszAbyssItems) / sizeof(c_rgszAbyssItems[0])));
   if (wTargetScene == 0)
   {
      wTargetScene = PAL_SkillTestSaveFindSceneByTreasure(c_rgszPalaceItems, (INT)(sizeof(c_rgszPalaceItems) / sizeof(c_rgszPalaceItems[0])));
   }
   if (wTargetScene == 0)
   {
      wTargetScene = 0xE5; // safe late-game dungeon fallback
   }

   // 2. Find script-driven entrance tile & music/battlefield
   fTileValid = PAL_SkillTestSaveFindEntranceTile(
      wTargetScene, &tx, &ty, &th, &wMusic, &wBattleMusic, &wBattleField);

   // Validate tile walkability against real MAP.MKF / GOP.MKF
   fpMap = UTIL_OpenRequiredFile("map.mkf");
   fpGop = UTIL_OpenRequiredFile("gop.mkf");
   if (fpMap != NULL && fpGop != NULL)
   {
      lpMap = PAL_LoadMap(gpGlobals->g.rgScene[wTargetScene - 1].wMapNum, fpMap, fpGop);
      if (lpMap != NULL)
      {
         if (!fTileValid || !PAL_SkillTestSaveIsValidFloorTile(tx, ty, th, lpMap))
         {
            // Fallback 1: spawn adjacent to an active event object (monster/chest) in this scene
            WORD wBegin = gpGlobals->g.rgScene[wTargetScene - 1].wEventObjectIndex;
            WORD wEnd = (wTargetScene < MAX_SCENES)
               ? gpGlobals->g.rgScene[wTargetScene].wEventObjectIndex
               : (WORD)gpGlobals->g.nEventObject;
            WORD e;
            fTileValid = FALSE;
            if (wEnd > (WORD)gpGlobals->g.nEventObject) wEnd = (WORD)gpGlobals->g.nEventObject;

            for (e = wBegin; e < wEnd && !fTileValid; e++)
            {
               LPEVENTOBJECT pObj = &gpGlobals->g.lprgEventObject[e];
               INT eh, ex, ey, r, dx, dy, hh;
               if (pObj->sState <= 0 || pObj->x == 0 || pObj->y == 0) continue;
               eh = ((pObj->x / 16) & 1);
               ex = ((INT)pObj->x - eh * 16) / 32;
               ey = ((INT)pObj->y - eh * 8) / 16;

               for (r = 1; r <= 4 && !fTileValid; r++)
               {
                  for (dy = -r; dy <= r && !fTileValid; dy++)
                  {
                     for (dx = -r; dx <= r && !fTileValid; dx++)
                     {
                        for (hh = 0; hh < 2 && !fTileValid; hh++)
                        {
                           if (dx == 0 && dy == 0 && hh == eh) continue;
                           if (PAL_SkillTestSaveIsValidFloorTile(ex + dx, ey + dy, hh, lpMap))
                           {
                              tx = ex + dx;
                              ty = ey + dy;
                              th = hh;
                              fTileValid = TRUE;
                           }
                        }
                     }
                  }
               }
            }

            // Fallback 2: scan map for any valid floor tile with neighbors
            if (!fTileValid)
            {
               INT x, y, h;
               for (y = 12; y < 116 && !fTileValid; y++)
               {
                  for (x = 8; x < 56 && !fTileValid; x++)
                  {
                     for (h = 0; h < 2 && !fTileValid; h++)
                     {
                        if (PAL_SkillTestSaveIsValidFloorTile(x, y, h, lpMap) &&
                           PAL_SkillTestSaveIsValidFloorTile(x + 1, y, h, lpMap) &&
                           PAL_SkillTestSaveIsValidFloorTile(x, y + 1, h, lpMap))
                        {
                           tx = x;
                           ty = y;
                           th = h;
                           fTileValid = TRUE;
                        }
                     }
                  }
               }
            }
         }
         PAL_FreeMap(lpMap);
      }
   }
   if (fpMap != NULL) fclose(fpMap);
   if (fpGop != NULL) fclose(fpGop);

   // 3. Configure all 4 protagonists at Level 99 with role-differentiated stats
   for (i = 0; i < 4; i++)
   {
      WORD r = wRoles[i];
      gpGlobals->g.PlayerRoles.rgwLevel[r] = 99;
      gpGlobals->g.PlayerRoles.rgwMaxHP[r] = 999;
      gpGlobals->g.PlayerRoles.rgwHP[r]    = 999;
      gpGlobals->g.PlayerRoles.rgwMaxMP[r] = 999;
      gpGlobals->g.PlayerRoles.rgwMP[r]    = 999;
      gpGlobals->g.PlayerRoles.rgwCoveredBy[r] = SKILL_ROLE_XIAOYAO;

      gpGlobals->Exp.rgPrimaryExp[r].wLevel    = 99;
      gpGlobals->Exp.rgHealthExp[r].wLevel     = 99;
      gpGlobals->Exp.rgMagicExp[r].wLevel      = 99;
      gpGlobals->Exp.rgAttackExp[r].wLevel     = 99;
      gpGlobals->Exp.rgMagicPowerExp[r].wLevel = 99;
      gpGlobals->Exp.rgDefenseExp[r].wLevel    = 99;
      gpGlobals->Exp.rgDexterityExp[r].wLevel  = 99;
      gpGlobals->Exp.rgFleeExp[r].wLevel       = 99;
   }

   // Xiaoyao (偏肉战士): High Atk & Def
   gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_XIAOYAO] = 480;
   gpGlobals->g.PlayerRoles.rgwMagicStrength[SKILL_ROLE_XIAOYAO]  = 340;
   gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_XIAOYAO]        = 390;
   gpGlobals->g.PlayerRoles.rgwDexterity[SKILL_ROLE_XIAOYAO]      = 270;
   gpGlobals->g.PlayerRoles.rgwFleeRate[SKILL_ROLE_XIAOYAO]       = 240;

   // Linger (偏倒霉向法师): Highest Magic, Low Luck
   gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_LINGER]  = 340;
   gpGlobals->g.PlayerRoles.rgwMagicStrength[SKILL_ROLE_LINGER]   = 560;
   gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_LINGER]         = 280;
   gpGlobals->g.PlayerRoles.rgwDexterity[SKILL_ROLE_LINGER]       = 250;
   gpGlobals->g.PlayerRoles.rgwFleeRate[SKILL_ROLE_LINGER]        = 120;

   // Yueru (偏高速输出): High Atk & Dex
   gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_YUERU]   = 460;
   gpGlobals->g.PlayerRoles.rgwMagicStrength[SKILL_ROLE_YUERU]    = 320;
   gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_YUERU]          = 260;
   gpGlobals->g.PlayerRoles.rgwDexterity[SKILL_ROLE_YUERU]        = 420;
   gpGlobals->g.PlayerRoles.rgwFleeRate[SKILL_ROLE_YUERU]         = 300;

   // A'nu (幸运骚扰型辅助): Highest Luck & high Dex/Magic
   gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_ANU]     = 310;
   gpGlobals->g.PlayerRoles.rgwMagicStrength[SKILL_ROLE_ANU]      = 410;
   gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_ANU]            = 240;
   gpGlobals->g.PlayerRoles.rgwDexterity[SKILL_ROLE_ANU]          = 340;
   gpGlobals->g.PlayerRoles.rgwFleeRate[SKILL_ROLE_ANU]           = 430;

   // 4. Equip signature weapons & stock inventory for 0-turn weapon switching + red lock testing
   memset(gpGlobals->rgInventory, 0, sizeof(gpGlobals->rgInventory));

   wSwordXY = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_XIAOYAO, kWeaponReqSword,     c_rgszPrefSword,     8);
   wSwordYR = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_YUERU,   kWeaponReqSword,     c_rgszPrefSwordYR,   8);
   wSwordLE = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_LINGER,  kWeaponReqDualSword, c_rgszPrefDualSword, 8);
   wWhipYR  = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_YUERU,   kWeaponReqWhip,      c_rgszPrefWhip,      6);
   wStaffLE = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_LINGER,  kWeaponReqStaff,     c_rgszPrefStaff,     5);
   wStaffAN = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_ANU,     kWeaponReqStaff,     c_rgszPrefStaffAN,   6);
   wBladeAN = PAL_SkillTestSaveFindWeaponForRole(SKILL_ROLE_ANU,     kWeaponReqBlade,     c_rgszPrefBlade,     5);

   // Main-hand weapons
   if (wSwordXY != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_XIAOYAO] = wSwordXY;
   if (wStaffLE != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_LINGER]  = wStaffLE;
   if (wSwordYR != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_YUERU]   = wSwordYR;
   else if (wWhipYR != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_YUERU] = wWhipYR;
   if (wStaffAN != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_ANU]     = wStaffAN;
   else if (wBladeAN != 0) gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_ANU] = wBladeAN;

   // Equip full 6-slot graduation gear (Head / Cloak / Body / Foot / Wear) on all 4 protagonists
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_XIAOYAO] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_XIAOYAO, c_rgszHeadXY,  (INT)(sizeof(c_rgszHeadXY)  / sizeof(c_rgszHeadXY[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_YUERU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_YUERU,   c_rgszHeadYR,  (INT)(sizeof(c_rgszHeadYR)  / sizeof(c_rgszHeadYR[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_LINGER] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_LINGER,  c_rgszHeadLE,  (INT)(sizeof(c_rgszHeadLE)  / sizeof(c_rgszHeadLE[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_ANU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_ANU,     c_rgszHeadAN,  (INT)(sizeof(c_rgszHeadAN)  / sizeof(c_rgszHeadAN[0])));

   // Note: In PAL1/SDLPal BODYPART enum, slot 1 (kBodyPartBody) is 披挂/Cloak (EQUIP_LABEL_SHOULDER)
   // and slot 2 (kBodyPartShoulder) is 身穿/Armor (EQUIP_LABEL_BODY).
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_XIAOYAO] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_XIAOYAO, c_rgszCloakXY, (INT)(sizeof(c_rgszCloakXY) / sizeof(c_rgszCloakXY[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_YUERU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_YUERU,   c_rgszCloakYR, (INT)(sizeof(c_rgszCloakYR) / sizeof(c_rgszCloakYR[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_LINGER] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_LINGER,  c_rgszCloakLE, (INT)(sizeof(c_rgszCloakLE) / sizeof(c_rgszCloakLE[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_ANU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_ANU,     c_rgszCloakAN, (INT)(sizeof(c_rgszCloakAN) / sizeof(c_rgszCloakAN[0])));

   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_XIAOYAO] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_XIAOYAO, c_rgszBodyXY,  (INT)(sizeof(c_rgszBodyXY)  / sizeof(c_rgszBodyXY[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_YUERU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_YUERU,   c_rgszBodyYR,  (INT)(sizeof(c_rgszBodyYR)  / sizeof(c_rgszBodyYR[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_LINGER] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_LINGER,  c_rgszBodyLE,  (INT)(sizeof(c_rgszBodyLE)  / sizeof(c_rgszBodyLE[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_ANU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_ANU,     c_rgszBodyAN,  (INT)(sizeof(c_rgszBodyAN)  / sizeof(c_rgszBodyAN[0])));

   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_XIAOYAO] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_XIAOYAO, c_rgszFootXY,  (INT)(sizeof(c_rgszFootXY)  / sizeof(c_rgszFootXY[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_YUERU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_YUERU,   c_rgszFootYR,  (INT)(sizeof(c_rgszFootYR)  / sizeof(c_rgszFootYR[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_LINGER] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_LINGER,  c_rgszFootLE,  (INT)(sizeof(c_rgszFootLE)  / sizeof(c_rgszFootLE[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_ANU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_ANU,     c_rgszFootAN,  (INT)(sizeof(c_rgszFootAN)  / sizeof(c_rgszFootAN[0])));

   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_XIAOYAO] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_XIAOYAO, c_rgszWearXY,  (INT)(sizeof(c_rgszWearXY)  / sizeof(c_rgszWearXY[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_YUERU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_YUERU,   c_rgszWearYR,  (INT)(sizeof(c_rgszWearYR)  / sizeof(c_rgszWearYR[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_LINGER] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_LINGER,  c_rgszWearLE,  (INT)(sizeof(c_rgszWearLE)  / sizeof(c_rgszWearLE[0])));
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_ANU] =
      PAL_SkillTestSaveFindEquipForRole(SKILL_ROLE_ANU,     c_rgszWearAN,  (INT)(sizeof(c_rgszWearAN)  / sizeof(c_rgszWearAN[0])));

   // Stock all redesigned & ultimate weapons, armors, boots, cloaks, headgears, Five Elemental Beads & Five-Poison Bead
   PAL_EquipApplyRedesignData();
   for (i = 0; i < (INT)(sizeof(c_rgszStockEquip) / sizeof(c_rgszStockEquip[0])); i++)
   {
      wObj = PAL_SkillTestSaveFindEquipByKeywords(c_rgszStockEquip[i], 2);
      if (wObj != 0 && PAL_GetItemAmount(wObj) == 0)
      {
         PAL_AddItemToInventory(wObj, 1);
      }
   }
   // Stock all 15 brand-new virtual equipment items & curated special armors/accessories for testing
   for (wObj = EQUIP_ID_NEW_FIRST; wObj <= EQUIP_ID_NEW_LAST; wObj++)
   {
      if (PAL_GetItemAmount(wObj) == 0)
      {
         PAL_AddItemToInventory(wObj, 1);
      }
   }
   {
      static const WORD c_rgwSpecialStock[] = {
         212, 214, 215, 219, 228, 230, 239, 240,
         248, 252, 253, 254, 256, 258, 261, 262, 269
      };
      for (i = 0; i < (INT)(sizeof(c_rgwSpecialStock) / sizeof(c_rgwSpecialStock[0])); i++)
      {
         if (PAL_GetItemAmount(c_rgwSpecialStock[i]) == 0)
         {
            PAL_AddItemToInventory(c_rgwSpecialStock[i], 1);
         }
      }
   }

   // Add alternate weapons to inventory so every hero can freely customize Main/Off-hand in battle
   if (wSwordXY != 0) PAL_AddItemToInventory(wSwordXY, 2);
   if (wSwordYR != 0 && wSwordYR != wSwordXY) PAL_AddItemToInventory(wSwordYR, 2);
   if (wSwordLE != 0 && wSwordLE != wSwordXY && wSwordLE != wSwordYR) PAL_AddItemToInventory(wSwordLE, 2);
   if (wWhipYR  != 0) PAL_AddItemToInventory(wWhipYR, 2);
   if (wStaffLE != 0) PAL_AddItemToInventory(wStaffLE, 2);
   if (wStaffAN != 0 && wStaffAN != wStaffLE) PAL_AddItemToInventory(wStaffAN, 2);
   if (wBladeAN != 0) PAL_AddItemToInventory(wBladeAN, 2);

   // Also add any other distinct equippable weapons (e.g., 木剑/长鞭/玉女剑/柳月刀/双龙剑) for switching tests
   {
      INT addedPerType[kWeaponReqCount] = { 0 };
      for (wObj = 1; wObj < MAX_OBJECTS; wObj++)
      {
         LPCWSTR sz = PAL_GetWord(wObj);
         SKILLWEAPONREQ wt;
         if (sz == NULL || sz[0] == L'\0') continue;
         wt = PAL_SkillDetectWeaponTypeByName(sz);
         if (wt != kWeaponReqNone && wt < kWeaponReqCount && addedPerType[wt] < 2)
         {
            if (PAL_SkillIsItemWeaponForRole(wObj, SKILL_ROLE_XIAOYAO) ||
               PAL_SkillIsItemWeaponForRole(wObj, SKILL_ROLE_YUERU) ||
               PAL_SkillIsItemWeaponForRole(wObj, SKILL_ROLE_LINGER) ||
               PAL_SkillIsItemWeaponForRole(wObj, SKILL_ROLE_ANU))
            {
               PAL_AddItemToInventory(wObj, 1);
               addedPerType[wt]++;
            }
         }
      }
   }

   // Add Purple-Gold Gourd (紫金葫芦) so passive 3D gourd works immediately
   wObj = PAL_SkillTestSaveFindItemByKeywords(c_rgszGourd, 2);
   if (wObj != 0)
   {
      PAL_AddItemToInventory(wObj, 1);
   }
   g_SkillSave.dwGourdYao = 120;
   g_SkillSave.dwGourdDu  = 80;
   g_SkillSave.dwGourdGu  = 220;

   // Add consumables (MP/HP/revive)
   for (i = 0; i < (INT)(sizeof(c_rgszConsumables) / sizeof(c_rgszConsumables[0])); i++)
   {
      wObj = PAL_SkillTestSaveFindItemByKeywords(c_rgszConsumables[i], 2);
      if (wObj != 0)
      {
         PAL_AddItemToInventory(wObj, 20);
      }
   }

   // Add redesigned consumables & tactical items for hands-on testing
   {
      static const WORD c_rgRedesignedTestItems[] = {
         595, 596, 62, 86, 93, 278, 149, 91, 74, 114
      };
      for (i = 0; i < (INT)(sizeof(c_rgRedesignedTestItems) / sizeof(c_rgRedesignedTestItems[0])); i++)
      {
         PAL_AddItemToInventory(c_rgRedesignedTestItems[i], 10);
      }
   }

   // 5. Scene, position, music, cash, and skill sidecar (all evolved + all ultimates unlocked)
   gpGlobals->wNumScene       = wTargetScene;
   gpGlobals->wNumMusic       = (wMusic != 0) ? wMusic : 0x20;
   gpGlobals->wNumBattleMusic = (wBattleMusic != 0) ? wBattleMusic : 0x11;
   gpGlobals->wNumBattleField = (wBattleField != 0) ? wBattleField : 0x0A;
   gpGlobals->dwCash          = 99999;
   gpGlobals->wLayer          = 0;
   gpGlobals->nFollower       = 0;
   gpGlobals->wChaseRange     = 1;
   gpGlobals->fNightPalette   = FALSE;
   gpGlobals->wPartyDirection = kDirSouth;
   gpGlobals->partyoffset     = PAL_XY(160, 112);
   memset(gpGlobals->rgPoisonStatus, 0, sizeof(gpGlobals->rgPoisonStatus));

   px = tx * 32 + th * 16;
   py = ty * 16 + th * 8;
   if (px < 160) px = 160;
   if (py < 112) py = 112;
   gpGlobals->viewport = PAL_XY(px - 160, py - 112);

   for (i = 0; i < MAX_PLAYABLE_PLAYER_ROLES; i++)
   {
      gpGlobals->rgParty[i].x = 160 + i * 16;
      gpGlobals->rgParty[i].y = 112 - i * 8;
      gpGlobals->rgTrail[i].x = px + i * 16;
      gpGlobals->rgTrail[i].y = py - i * 8;
      gpGlobals->rgTrail[i].wDirection = kDirSouth;
   }

   PAL_SkillRedesignReset();
   for (i = 0; i < kSkillCount; i++)
   {
      g_SkillSave.wProficiency[i] = SKILL_TEST_MAX_PROF; // All Single & AoE skills evolved to Advanced & Ultimate tiers
   }
   g_SkillSave.wUltimateFlags =
      SKILL_FLAG_ULT_SHUSHAN |
      SKILL_FLAG_ULT_TRIAL_CAVE |
      SKILL_FLAG_LINGER_SNAKE_UNLOCK |
      SKILL_FLAG_XY_SHUSHAN_BASICS; // Shushan + Trial Cave + Lock Demon Tower Snake awakened
   if (PAL_StoryRedesignEnabled())
   {
      PAL_StoryRedesignReset();
      PAL_StorySetFlag(
         kStoryFlag_ShushanUltUnlocked |
         kStoryFlag_TrialCaveUltUnlocked |
         kStoryFlag_LingerSnakeAwakened |
         kStoryFlag_YueruSurvivedTower |
         kStoryFlag_LingerRecovered);
   }

   // Diablo 2 dual-weapon off-hand setup for all 4 protagonists:
   // Xiaoyao: Main=Sword, Off=BareHand(0 -> +20% Def stance for Qigong)
   // Linger:  Main=Staff, Off=Sword(双剑 for SnakePhys)
   // Yueru:   Main=Sword, Off=Whip(金蛇鞭 for Whip)
   // A'nu:    Main=Staff, Off=Blade(巫月神刀 for MiaoBlade)
   g_SkillSave.wOffhandWeapon[SKILL_ROLE_XIAOYAO] = 0;
   g_SkillSave.wOffhandWeapon[SKILL_ROLE_LINGER]  = wSwordLE;
   g_SkillSave.wOffhandWeapon[SKILL_ROLE_YUERU]   = wWhipYR;
   g_SkillSave.wOffhandWeapon[SKILL_ROLE_ANU]     = wBladeAN;

   // Slot 5: New Characters Test Room (新角色测试房: 五毒五堂主 + 玄蛛精 + 白苗士兵, Lv99!)
   {
      INT scx = 20, scy = 40;
      BOOL fFoundStoryRoom = FALSE;
      FILE *fpMapS = UTIL_OpenRequiredFile("map.mkf");
      FILE *fpGopS = UTIL_OpenRequiredFile("gop.mkf");
      INT pass;

      if (fpMapS != NULL && fpGopS != NULL)
      {
         for (pass = 0; pass < 2 && !fFoundStoryRoom; pass++)
         {
            WORD s;
            for (s = 1; s <= MAX_SCENES && !fFoundStoryRoom; s++)
            {
               WORD wBegin, wEnd;
               LPPALMAP lpSMap;
               INT x, y;

               if (PAL_StoryIsTestRoomUnsafeScene(s)) continue;

               wBegin = gpGlobals->g.rgScene[s - 1].wEventObjectIndex;
               wEnd = (s < MAX_SCENES)
                  ? gpGlobals->g.rgScene[s].wEventObjectIndex
                  : (WORD)gpGlobals->g.nEventObject;
               if (wEnd > (WORD)gpGlobals->g.nEventObject) wEnd = (WORD)gpGlobals->g.nEventObject;
               if ((INT)wEnd - (INT)wBegin < 7) continue;

               lpSMap = PAL_LoadMap(gpGlobals->g.rgScene[s - 1].wMapNum, fpMapS, fpGopS);
               if (lpSMap == NULL) continue;

               for (y = 14; y < 110 && !fFoundStoryRoom; y++)
               {
                  for (x = 8; x < 54 && !fFoundStoryRoom; x++)
                  {
                     BOOL fOpen = TRUE;
                     INT ox, oy;
                     INT oyMin0 = (pass == 0) ? -3 : -2;
                     INT oxLim1 = (pass == 0) ? 2 : 1;
                     INT oyMin1 = (pass == 0) ? -2 : -1;
                     for (oy = oyMin0; oy <= 2 && fOpen; oy++)
                     {
                        for (ox = -3; ox <= 3 && fOpen; ox++)
                        {
                           if (!PAL_SkillTestSaveIsValidFloorTile(x + ox, y + oy, 0, lpSMap))
                           {
                              fOpen = FALSE;
                           }
                        }
                     }
                     for (oy = oyMin1; oy <= 1 && fOpen; oy++)
                     {
                        for (ox = -oxLim1; ox <= oxLim1 && fOpen; ox++)
                        {
                           if (!PAL_SkillTestSaveIsValidFloorTile(x + ox, y + oy, 1, lpSMap))
                           {
                              fOpen = FALSE;
                           }
                        }
                     }
                     if (fOpen)
                     {
                        wStoryScene = s;
                        scx = x;
                        scy = y;
                        fFoundStoryRoom = TRUE;
                     }
                  }
               }
               PAL_FreeMap(lpSMap);
            }
         }
      }
      if (fpMapS != NULL) fclose(fpMapS);
      if (fpGopS != NULL) fclose(fpGopS);

      if (fFoundStoryRoom && wStoryScene > 0)
      {
         INT spx = scx * 32;
         INT spy = scy * 16;
         if (PAL_StoryPopulateNewRoleTestRoom(wStoryScene, spx, spy))
         {
            gpGlobals->wNumScene       = wStoryScene;
            gpGlobals->wNumMusic       = 0x05;
            gpGlobals->wNumBattleMusic = 0x11;
            gpGlobals->wNumBattleField = gConfig.fIsWIN95 ? 20 : 10;
            gpGlobals->fNightPalette   = FALSE;
            gpGlobals->wPartyDirection = kDirNorth;
            gpGlobals->partyoffset     = PAL_XY(160, 112);
            gpGlobals->viewport        = PAL_XY(spx - 160, spy - 112);

            for (i = 0; i < MAX_PLAYABLE_PLAYER_ROLES; i++)
            {
               gpGlobals->rgParty[i].x = 160 - i * 16;
               gpGlobals->rgParty[i].y = 112 + i * 8;
               gpGlobals->rgTrail[i].x = spx - i * 16;
               gpGlobals->rgTrail[i].y = spy + i * 8;
               gpGlobals->rgTrail[i].wDirection = kDirNorth;
            }
            wTargetScene = wStoryScene;
            tx = scx;
            ty = scy;
         }
      }
   }

   gpGlobals->wMaxPartyMemberIndex = 3;
   gpGlobals->rgParty[0].wPlayerRole = SKILL_ROLE_XIAOYAO;
   gpGlobals->rgParty[1].wPlayerRole = SKILL_ROLE_LINGER;
   gpGlobals->rgParty[2].wPlayerRole = SKILL_ROLE_YUERU;
   gpGlobals->rgParty[3].wPlayerRole = SKILL_ROLE_ANU;
   PAL_UpdateEquipments();
   PAL_SaveGame(5, 1);

   // =========================================================================
   // Slot 4: Test Dummy Room (技能测试木桩地图)
   //   - Flat open floor with original NPCs/triggers cleared
   //   - Up-Right (正前方): 1x Dummy (0 Atk, 30000 HP, 0 Def/Res, Full-Heal each turn)
   //   - Down-Right (右方): 3x Dummies (AoE / Dual-Strike test)
   //   - Up-Left (左方):    Proficiency 0 <-> 50 Toggle NPC
   //   - Starts with Proficiency = 0 to test Basic -> Adv -> Ult unlock chain!
   // =========================================================================
   {
      WORD wDummyScene = 0;
      INT dcx = 20, dcy = 40;
      BOOL fFoundDummyRoom = FALSE;
      FILE *fpMapD = UTIL_OpenRequiredFile("map.mkf");
      FILE *fpGopD = UTIL_OpenRequiredFile("gop.mkf");
      WORD s;

      if (fpMapD != NULL && fpGopD != NULL)
      {
         for (s = 1; s <= MAX_SCENES && !fFoundDummyRoom; s++)
         {
            WORD wBegin = gpGlobals->g.rgScene[s - 1].wEventObjectIndex;
            WORD wEnd = (s < MAX_SCENES)
               ? gpGlobals->g.rgScene[s].wEventObjectIndex
               : (WORD)gpGlobals->g.nEventObject;
            LPPALMAP lpDMap;
            INT x, y;

            if (wEnd > (WORD)gpGlobals->g.nEventObject) wEnd = (WORD)gpGlobals->g.nEventObject;
            if (wEnd < wBegin + 3 || s == wStoryScene) continue;

            lpDMap = PAL_LoadMap(gpGlobals->g.rgScene[s - 1].wMapNum, fpMapD, fpGopD);
            if (lpDMap == NULL) continue;

            for (y = 14; y < 110 && !fFoundDummyRoom; y++)
            {
               for (x = 8; x < 54 && !fFoundDummyRoom; x++)
               {
                  BOOL fOpen = TRUE;
                  INT ox, oy;
                  for (oy = -2; oy <= 2 && fOpen; oy++)
                  {
                     for (ox = -2; ox <= 2 && fOpen; ox++)
                     {
                        if (!PAL_SkillTestSaveIsValidFloorTile(x + ox, y + oy, 0, lpDMap))
                        {
                           fOpen = FALSE;
                        }
                     }
                  }
                  for (oy = -1; oy <= 1 && fOpen; oy++)
                  {
                     for (ox = -1; ox <= 1 && fOpen; ox++)
                     {
                        if (!PAL_SkillTestSaveIsValidFloorTile(x + ox, y + oy, 1, lpDMap))
                        {
                           fOpen = FALSE;
                        }
                     }
                  }
                  if (fOpen)
                  {
                     wDummyScene = s;
                     dcx = x;
                     dcy = y;
                     fFoundDummyRoom = TRUE;
                  }
               }
            }
            PAL_FreeMap(lpDMap);
         }
      }
      if (fpMapD != NULL) fclose(fpMapD);
      if (fpGopD != NULL) fclose(fpGopD);

      if (fFoundDummyRoom && wDummyScene > 0)
      {
         WORD wBegin = gpGlobals->g.rgScene[wDummyScene - 1].wEventObjectIndex;
         WORD wEnd = (wDummyScene < MAX_SCENES)
            ? gpGlobals->g.rgScene[wDummyScene].wEventObjectIndex
            : (WORD)gpGlobals->g.nEventObject;
         WORD e;
         WORD rgSprites[3] = { 0, 0, 0 };
         USHORT rgFrames[3] = { 1, 1, 1 };
         INT nFoundSpr = 0;
         INT dpx = dcx * 32;
         INT dpy = dcy * 16;

         if (wEnd > (WORD)gpGlobals->g.nEventObject) wEnd = (WORD)gpGlobals->g.nEventObject;

         // Collect 3 distinct valid MGO sprites from existing event objects
         for (e = 0; e < (WORD)gpGlobals->g.nEventObject && nFoundSpr < 3; e++)
         {
            LPEVENTOBJECT pSrc = &gpGlobals->g.lprgEventObject[e];
            INT k;
            BOOL fDup = FALSE;
            if (pSrc->sState <= 0 || pSrc->wSpriteNum == 0 || pSrc->nSpriteFrames == 0)
            {
               continue;
            }
            if (gpGlobals->f.fpMGO != NULL &&
                PAL_MKFGetDecompressedSize(pSrc->wSpriteNum, gpGlobals->f.fpMGO) <= 0)
            {
               continue;
            }
            for (k = 0; k < nFoundSpr; k++)
            {
               if (rgSprites[k] == pSrc->wSpriteNum) { fDup = TRUE; break; }
            }
            if (!fDup)
            {
               rgSprites[nFoundSpr] = pSrc->wSpriteNum;
               rgFrames[nFoundSpr]  = pSrc->nSpriteFrames;
               nFoundSpr++;
            }
         }
         while (nFoundSpr > 0 && nFoundSpr < 3)
         {
            rgSprites[nFoundSpr] = rgSprites[0];
            rgFrames[nFoundSpr]  = rgFrames[0];
            nFoundSpr++;
         }

         // Clear enter/teleport scripts and hide all original objects in this scene
         gpGlobals->g.rgScene[wDummyScene - 1].wScriptOnEnter = 0;
         gpGlobals->g.rgScene[wDummyScene - 1].wScriptOnTeleport = 0;
         for (e = wBegin; e < wEnd; e++)
         {
            memset(&gpGlobals->g.lprgEventObject[e], 0, sizeof(EVENTOBJECT));
            gpGlobals->g.lprgEventObject[e].sState = kObjStateHidden;
         }

         // Place the 3 test objects around player (dpx, dpy)
         {
            const INT rgOffX[3] = {  32,  32, -32 }; // Front(Up-Right), Right(Down-Right), Left(Up-Left)
            const INT rgOffY[3] = { -16,  16, -16 };
            const WORD rgScripts[3] = {
               SKILL_TEST_SCRIPT_DUMMY_1,
               SKILL_TEST_SCRIPT_DUMMY_3,
               SKILL_TEST_SCRIPT_TOGGLE_PROF
            };
            const WORD rgDirs[3] = { kDirSouth, kDirWest, kDirEast };
            INT k;
            for (k = 0; k < 3; k++)
            {
               LPEVENTOBJECT pDst = &gpGlobals->g.lprgEventObject[wBegin + k];
               pDst->sVanishTime      = 0;
               pDst->x                = (WORD)(dpx + rgOffX[k]);
               pDst->y                = (WORD)(dpy + rgOffY[k]);
               pDst->sLayer           = 0;
               pDst->wTriggerScript   = rgScripts[k];
               pDst->wAutoScript      = 0;
               pDst->sState           = kObjStateBlocker;
               pDst->wTriggerMode     = kTriggerSearchNormal;
               pDst->wSpriteNum       = rgSprites[k];
               pDst->nSpriteFrames    = rgFrames[k];
               pDst->wDirection       = rgDirs[k];
               pDst->wCurrentFrameNum = 0;
            }
         }

         gpGlobals->wNumScene       = wDummyScene;
         gpGlobals->wNumMusic       = 0x05;
         gpGlobals->wNumBattleMusic = 0x11;
         gpGlobals->wNumBattleField = gConfig.fIsWIN95 ? 20 : 10;
         gpGlobals->fNightPalette   = FALSE;
         gpGlobals->wPartyDirection = kDirNorth;
         gpGlobals->partyoffset     = PAL_XY(160, 112);
         gpGlobals->viewport        = PAL_XY(dpx - 160, dpy - 112);

         for (i = 0; i < MAX_PLAYABLE_PLAYER_ROLES; i++)
         {
            gpGlobals->rgParty[i].x = 160 - i * 16;
            gpGlobals->rgParty[i].y = 112 + i * 8;
            gpGlobals->rgTrail[i].x = dpx - i * 16;
            gpGlobals->rgTrail[i].y = dpy + i * 8;
            gpGlobals->rgTrail[i].wDirection = kDirNorth;
         }

         // Start Dummy Room at Proficiency = 0 so Basic -> Adv -> Ult locks are immediately visible;
         // interact with Up-Left NPC (0xFFFC) at any time to toggle 0 <-> 50!
         for (i = 0; i < kSkillCount; i++)
         {
            g_SkillSave.wProficiency[i] = 0;
         }
         PAL_UpdateEquipments();
         PAL_SaveGame(4, 1);
      }
      else
      {
         PAL_SaveGame(4, 1);
      }
   }

   gConfig.fEnableSkillRedesign = fPrevEnable;
   gConfig.fEnableStoryRedesign = fPrevStory;

   if (pwOutScene != NULL) *pwOutScene = wTargetScene;
   if (piOutTileX != NULL) *piOutTileX = tx;
   if (piOutTileY != NULL) *piOutTileY = ty;
   return TRUE;
}

INT
PAL_SkillGetPendingDummyCount(
   VOID
)
{
   return g_iPendingDummyCount;
}

VOID
PAL_SkillStartDummyBattle(
   INT             iDummyCount
)
{
   WORD wPrevBattleField = gpGlobals->wNumBattleField;
   if (iDummyCount < 1) iDummyCount = 1;
   if (iDummyCount > MAX_ENEMIES_IN_TEAM) iDummyCount = MAX_ENEMIES_IN_TEAM;
   // FBP[0..5] are UI/title screens (e.g. FBP[1] = equip/status screen); ensure a real battlefield
   if (gpGlobals->wNumBattleField < 6)
   {
      gpGlobals->wNumBattleField = gConfig.fIsWIN95 ? 20 : 10;
   }
   g_iPendingDummyCount = iDummyCount;
   PAL_StartBattle(0, FALSE);
   g_iPendingDummyCount = 0;
   gpGlobals->wNumBattleField = wPrevBattleField;
}

VOID
PAL_SkillSetupDummyEnemies(
   VOID
)
{
   INT count = g_iPendingDummyCount;
   WORD wDummyObj = 0;
   FILE *fpAbc = NULL;
   INT i, k;

   if (gpGlobals == NULL || count <= 0)
   {
      return;
   }
   if (count > MAX_ENEMIES_IN_TEAM) count = MAX_ENEMIES_IN_TEAM;

   fpAbc = UTIL_OpenRequiredFile("abc.mkf");
   if (fpAbc != NULL)
   {
      // Prefer a real enemy referenced in lprgEnemyTeam with a valid ABC.MKF sprite
      if (gpGlobals->g.lprgEnemyTeam != NULL)
      {
         INT t, slot;
         for (t = 0; t < gpGlobals->g.nEnemyTeam && wDummyObj == 0; t++)
         {
            for (slot = 0; slot < MAX_ENEMIES_IN_TEAM && wDummyObj == 0; slot++)
            {
               WORD w = gpGlobals->g.lprgEnemyTeam[t].rgwEnemy[slot];
               if (w != 0 && w != 0xFFFF && w < MAX_OBJECTS)
               {
                  WORD wEid = gpGlobals->g.rgObject[w].enemy.wEnemyID;
                  if (wEid < (WORD)gpGlobals->g.nEnemy &&
                      PAL_MKFGetDecompressedSize(wEid, fpAbc) > 0 &&
                      gpGlobals->g.lprgEnemy[wEid].wIdleFrames > 0)
                  {
                     wDummyObj = w;
                  }
               }
            }
         }
      }
      fclose(fpAbc);
   }

   if (wDummyObj == 0)
   {
      return;
   }

   for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
   {
      memset(&g_Battle.rgEnemy[i], 0, sizeof(BATTLEENEMY));
   }

   for (i = 0; i < count; i++)
   {
      WORD wEid = gpGlobals->g.rgObject[wDummyObj].enemy.wEnemyID;
      g_Battle.rgEnemy[i].e = gpGlobals->g.lprgEnemy[wEid];
      g_Battle.rgEnemy[i].e.wHealth              = 30000;
      g_Battle.rgEnemy[i].e.wExp                 = 0;
      g_Battle.rgEnemy[i].e.wCash                = 0;
      g_Battle.rgEnemy[i].e.wLevel               = 0;
      g_Battle.rgEnemy[i].e.wMagic               = 0;
      g_Battle.rgEnemy[i].e.wMagicRate           = 0;
      g_Battle.rgEnemy[i].e.wAttackEquivItem     = 0;
      g_Battle.rgEnemy[i].e.wAttackEquivItemRate = 0;
      g_Battle.rgEnemy[i].e.wStealItem           = 0;
      g_Battle.rgEnemy[i].e.nStealItem           = 0;
      g_Battle.rgEnemy[i].e.wAttackStrength      = 0;
      g_Battle.rgEnemy[i].e.wMagicStrength       = 0;
      g_Battle.rgEnemy[i].e.wDefense             = 0;
      g_Battle.rgEnemy[i].e.wDexterity           = 1;
      g_Battle.rgEnemy[i].e.wFleeRate            = 0;
      g_Battle.rgEnemy[i].e.wPoisonResistance    = 0;
      for (k = 0; k < NUM_MAGIC_ELEMENTAL; k++)
      {
         g_Battle.rgEnemy[i].e.wElemResistance[k] = 0;
      }
      g_Battle.rgEnemy[i].e.wPhysicalResistance  = 0;
      g_Battle.rgEnemy[i].e.wDualMove            = 0;
      g_Battle.rgEnemy[i].e.wCollectValue        = 0;

      g_Battle.rgEnemy[i].wObjectID              = wDummyObj;
      g_Battle.rgEnemy[i].state                  = kFighterWait;
      g_Battle.rgEnemy[i].wScriptOnTurnStart     = 0;
      g_Battle.rgEnemy[i].wScriptOnBattleEnd     = 0;
      g_Battle.rgEnemy[i].wScriptOnReady         = 0;
      g_Battle.rgEnemy[i].iColorShift            = 0;
#ifndef PAL_CLASSIC
      g_Battle.rgEnemy[i].flTimeMeter            = 50;
#endif
   }

   g_Battle.wMaxEnemyIndex = (WORD)(count - 1);
}

VOID
PAL_SkillToggleTestProficiency(
   VOID
)
{
   INT i;
   BOOL fWasMax = (g_SkillSave.wProficiency[kSkillXY_SwordSingle] >= SKILL_PROF_REQ_ULT);
   WORD wNext = fWasMax ? 0 : SKILL_TEST_MAX_PROF;

   for (i = 0; i < kSkillCount; i++)
   {
      g_SkillSave.wProficiency[i] = wNext;
   }
   if (gpGlobals != NULL && gpGlobals->bCurrentSaveSlot > 0)
   {
      PAL_SkillRedesignSaveSidecar(gpGlobals->bCurrentSaveSlot);
   }

   PAL_StartDialog(kDialogCenterWindow, 0, 0, FALSE);
   PAL_ShowDialogText(fWasMax
      ? L"熟练度已重置为0（高级技/神技已锁定）"
      : L"熟练度已设为2000（全部高级技/神技已解锁）");
   PAL_EndDialog();
}

#else

BOOL
PAL_SkillRedesignGenerateTestSaves(
   WORD           *pwOutScene,
   INT            *piOutTileX,
   INT            *piOutTileY
)
{
   (void)pwOutScene;
   (void)piOutTileX;
   (void)piOutTileY;
   return FALSE;
}

INT
PAL_SkillGetPendingDummyCount(
   VOID
)
{
   return g_iPendingDummyCount;
}

VOID
PAL_SkillStartDummyBattle(
   INT             iDummyCount
)
{
   (void)iDummyCount;
}

VOID
PAL_SkillSetupDummyEnemies(
   VOID
)
{
}

VOID
PAL_SkillToggleTestProficiency(
   VOID
)
{
   INT i;
   WORD wNext = (g_SkillSave.wProficiency[kSkillXY_SwordSingle] >= SKILL_PROF_REQ_ULT) ? 0 : SKILL_TEST_MAX_PROF;
   for (i = 0; i < kSkillCount; i++)
   {
      g_SkillSave.wProficiency[i] = wNext;
   }
}

#endif
