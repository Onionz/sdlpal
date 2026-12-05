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

#include "equipredesign.h"
#include "skillredesign.h"
#include "storyredesign.h"
#include "palcfg.h"
#include "text.h"
#include "util.h"
#include "audio.h"
#include "video.h"
#include <string.h>

#define EQ_NO_ELEM   { 0, 0, 0, 0, 0 }
#define EQ_ALL10     { 10, 10, 10, 10, 10 }
#define EQ_ALL20     { 20, 20, 20, 20, 20 }

// Complete 121-item equipment table (106 vanilla PAL98 + 15 brand-new items 580..594)
// Strictly synchronized with docs/equipment_redesign.md (v3 final spec).
static const EQUIPSPEC g_rgEquipSpecs[] = {
   // =========================================================================
   // WEAPONS (33 vanilla [163..195] + 6 new [580..585] = 39)
   // =========================================================================
   // ID,   Part,          Roles,           Lv, Price, Atk, Mag, Def, Dex, Luk,  HP,  MP, Poi, {W, T, Wa, F, E}, Special, NameOverride, Desc
   { 163, kBodyPartHand, EQUIP_ROLE_YR,     0,  1700,  30,   0,   0,  24,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"柔韧耐用的江湖长鞭*武+30 身+24 [月如]" },
   { 164, kBodyPartHand, EQUIP_ROLE_YR,     0,  4800,  84,   0,   0,  42,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"九节精铁连环长鞭*武+84 身+42 [月如]" },
   { 165, kBodyPartHand, EQUIP_ROLE_YR,     0, 10100, 112,   0,   0,  56,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"形如金蛇的奇门长鞭*武+112 身+56 [月如]" },
   { 166, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,    50,   2,   0,   0,   3,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"练武入门用的轻便木剑*武+2 身+3 [逍/月]" },
   { 167, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,   200,   6,   0,   0,  -3,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"短剑",
     L"贴身携带的锋利短单剑*武+6 身-3 [逍/月]" },
   { 168, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,   850,  10,   0,   3,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"精铁锻造的趁手直剑*武+10 防+3 [逍/月]" },
   { 169, kBodyPartHand, EQUIP_ROLE_XY,     0,   900,  18,   0,   6,  -4,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"重铁剑",
     L"沉重厚实的玄钢铁剑*武+18 防+6 身-4 [逍遥]" },
   { 170, kBodyPartHand, EQUIP_ROLE_LE_WH,  0,  2000,  20,   0,   6,  12,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"清逸灵动的双股配剑*武+20 防+6 身+12 [灵儿]" },
   { 171, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,  1500,  25,   5,   0,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"江湖侠客常用的三尺长剑*武+25 灵+5 [逍/月]" },
   { 172, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,  1950,  38,   0,   0,   6,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"红缨剑",
     L"剑柄系朱红剑穗的单剑*武+38 身+6 [逍/月]" },
   { 173, kBodyPartHand, EQUIP_ROLE_YR,     0,  1400,  26,  14,   0,  12,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"清冷轻灵的越地名剑*武+26 灵+14 身+12 [月如]" },
   { 174, kBodyPartHand, EQUIP_ROLE_XY,     0,  2500,  45,  42,  20,   0,  22,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"颇具禅意的道修过渡剑*武45灵42防20吉22 [逍遥]" },
   { 175, kBodyPartHand, EQUIP_ROLE_XY,     0,  4800,  75, -15,  22, -20,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"深山玄铁铸就的重型单剑*武75防22灵-15身-20 [逍]" },
   { 176, kBodyPartHand, EQUIP_ROLE_LE_WH,  0,  1800,  42,   0,   6,  20,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"芙蓉双剑",
     L"双刃如芙蓉并蒂的双剑*武+42 防+6 身+20 [灵儿]" },
   { 177, kBodyPartHand, EQUIP_ROLE_LE_WH,  0,  4200,  76,   0,  12,  32,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"柳月双剑",
     L"弧度如新月的成对双剑*武+76 防+12 身+32 [灵儿]" },
   { 178, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,  5100,  75,  20,   0,  15,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"剑刃泛青的锋锐轻剑*武75 灵20 身15 [逍/月]" },
   { 179, kBodyPartHand, EQUIP_ROLE_AN,     0,  5000,  76,   0,   0,  34,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"苗疆匠师锻造的弯刃长刀*武+76 身+34 [阿奴]" },
   { 180, kBodyPartHand, EQUIP_ROLE_YR,     0, 16000, 118,  66,  12,  44,  24,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"凤鸣剑",
     L"挥舞时隐隐凤鸣的名剑*武118灵66防12身44吉24[月]" },
   { 181, kBodyPartHand, EQUIP_ROLE_LE_WH,  0, 15000, 128,   0,  18,  46,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"双龙盘绕的古传成对双剑*武+128 防+18 身+46 [灵]" },
   { 182, kBodyPartHand, EQUIP_ROLE_YR,     0, 12000,  96,  48,   0,  26,  25,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"与金童剑成对的闺秀佩剑*武96灵48身26吉25 [月如]" },
   { 183, kBodyPartHand, EQUIP_ROLE_XY,     0, 12000, 102,  28,  16,  20,  32,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"与玉女剑相映的名门佩剑*武102灵28防16身20吉32[逍]" },
   { 184, kBodyPartHand, EQUIP_ROLE_XY_YR,  0,  9000,  88,  26,   0,  22,  24,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"龙泉名匠千锤百炼的好剑*武88灵26身22吉24 [逍/月]" },
   { 185, kBodyPartHand, EQUIP_ROLE_AN,     0, 13000, 104,   0,   0,  42, -10,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"煞气森森的锯齿苗疆弯刀*武+104 身+42 吉-10 [阿奴]" },
   { 186, kBodyPartHand, EQUIP_ROLE_XY_YR,  0, 16000, 122,  55,  14,  32,  33,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"镶有北斗七星铜钉的道剑*武122灵55防14身32吉33" },
   { 187, kBodyPartHand, EQUIP_ROLE_AN,     0, 20000, 126,   0,   0,  72,  48,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"寒气逼人的南疆秘传宝刀*武+126 身+72 吉+48 [阿奴]" },
   { 188, kBodyPartHand, EQUIP_ROLE_AN,    36, 28000, 166,  62,  34,  78,  48,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"白苗圣巫代代相传的神刀*Lv36 武166灵62防34身78吉48" },
   { 189, kBodyPartHand, EQUIP_ROLE_XY_YR,  0, 24000, 136,  48,  18,  40,  32,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"剑身盘旋蛟龙浮雕的名剑*武136灵48防18身40吉32" },
   { 190, kBodyPartHand, EQUIP_ROLE_XY,    36, 30000, 168,  98,  42,  50,  38,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"蜀山蕴含阴阳二气的道剑*Lv36 武168灵98防42身50吉38" },
   { 191, kBodyPartHand, EQUIP_ROLE_YR,    36, 32000, 155, 128,  22,  82,  38,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"出鞘纤尘不染的林家神剑*Lv36 武155灵128防22身82吉38" },
   { 192, kBodyPartHand, EQUIP_ROLE_LE_AN,  0,  6500,  50,  68,  16,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"蛇首雕饰的苗疆灵木法杖*武+50 灵+68 防+16 [灵/奴]" },
   { 193, kBodyPartHand, EQUIP_ROLE_LE_AN,  0, 14000,  70,  96,  18,   0,  28,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"镶嵌骷髅铜饰的巫祝手杖*武70 灵96 防18 吉28 [灵/奴]" },
   { 194, kBodyPartHand, EQUIP_ROLE_AN,    36, 27000,  92, 152,  30,   0,  68,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"蕴含九幽蛇灵之力的巫杖*Lv36 武92 灵152 防30 吉68" },
   { 195, kBodyPartHand, EQUIP_ROLE_LE_WH, 36, 31000, 100, 168,  58,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"女娲一族至高圣灵法杖*Lv36 武100 灵168 防58 0吉" },

   // 6 Brand-new weapons [580..585]
   { EQUIP_ID_TAOMUZHANG,       kBodyPartHand, EQUIP_ROLE_LE_WH,  0,   350,   8,  18,   6,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"桃木杖",
     L"百年桃木雕琢的驱邪法杖*灵+18 武+8 防+6 [灵儿]" },
   { EQUIP_ID_LINGMUZHANG,      kBodyPartHand, EQUIP_ROLE_LE_WH,  0,  1600,  26,  42,  12,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"灵木杖",
     L"吸纳山川灵气的古木法杖*灵+42 武+26 防+12 [灵儿]" },
   { EQUIP_ID_YINSI_RUANBIAN,   kBodyPartHand, EQUIP_ROLE_YR,     0,  3400,  56,   0,   0,  32,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"银丝软鞭",
     L"银丝编绞而成的灵巧软鞭*武+56 身+32 [月如]" },
   { EQUIP_ID_CHILIAN_BIAN,     kBodyPartHand, EQUIP_ROLE_YR,     0, 16800, 136,   0,   0,  70,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"赤练鞭",
     L"赤鳞染制、抽击迅猛的长鞭*武+136 身+70 [月如]" },
   { EQUIP_ID_NUWA_SHUANGJIAN,  kBodyPartHand, EQUIP_ROLE_LE_WH, 36, 31000, 178,   0,  28,  68,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"女娲双剑",
     L"相传女娲圣血凝成的双剑*Lv36 武178 身68 防28 0吉" },
   { EQUIP_ID_BAIYU_LONGGUBIAN, kBodyPartHand, EQUIP_ROLE_YR,    36, 30000, 168,   0,  18,  86,  20,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"白玉龙骨鞭",
     L"白玉与灵兽脊骨制的长鞭*Lv36 武168 身86 防18 吉20" },

   // =========================================================================
   // HEADGEAR (12 vanilla [196..207] + 3 new [586..588] = 15)
   // =========================================================================
   { 196, kBodyPartHead, EQUIP_ROLE_XY,     0,    40,   0,   0,   3,   0,   0,  15,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"寻常百姓束发防尘的布巾*防+3 HP+15 [逍遥]" },
   { 197, kBodyPartHead, EQUIP_ROLE_YR,     0,   180,   0,   0,   4,   8,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"女儿家系发的轻柔青色丝巾*防+4 身+8 [月如]" },
   { 198, kBodyPartHead, EQUIP_ROLE_ALL,    0,    60,   0,   0,   3,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"小巧别致的常见束发饰品*防+3 [全员]" },
   { 199, kBodyPartHead, EQUIP_ROLE_LE_WH,  0,   420,   0,   8,   4,   0,   0,   0,  15,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"素雅精致的纯银发钗*防+4 灵+8 MP+15 [灵儿]" },
   { 200, kBodyPartHead, EQUIP_ROLE_YR,     0,  1800,   0,  14,  12,  14,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"镶嵌翡翠宝石的名贵金钗*防+12 灵+14 身+14 [月如]" },
   { 201, kBodyPartHead, EQUIP_ROLE_XY,     0,   390,   0,   0,   6,   0,   0,  20,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"御风保暖的厚实兽皮帽*防+6 HP+20 [逍遥]" },
   { 202, kBodyPartHead, EQUIP_ROLE_AN,     0,  4800,   0,  22,  22,   0,  28,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"缀满东海明珠的苗族头冠*防+22 灵+22 吉+28 [阿奴]" },
   { 203, kBodyPartHead, EQUIP_ROLE_XY,     0,  3300,   0,  14,  14,   0,  10,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"蜀山道门弟子戴的星冠帽*防+14 灵+14 吉+10 [逍遥]" },
   { 204, kBodyPartHead, EQUIP_ROLE_XY,     0,  6600,  14,   0,  26,   0,   0,  40,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"紫金铸就的高贵武者发冠*防+26 武+14 HP+40 [逍遥]" },
   { 205, kBodyPartHead, EQUIP_ROLE_LE_WH,  0, 11000,   0,  24,  26,   0,   0,   0,  35,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"坚韧透亮的天蚕丝束发带*防+26 灵+24 MP+35 [灵儿]" },
   { 206, kBodyPartHead, EQUIP_ROLE_YR,     0,  7800,   0,   0,  22,  28,  24,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"采自神鸟尾羽的华美头饰*防+22 身+28 吉+24 [月如]" },
   { 207, kBodyPartHead, EQUIP_ROLE_XY,    36, 19800,  18,  20,  44,  14,  16,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"龙首束发的绝代仙侠头冠*Lv36 防44武18灵20身14吉16" },

   // 3 Brand-new ultimate headgears [586..588]
   { EQUIP_ID_MENGHUA_TIANSHE, kBodyPartHead, EQUIP_ROLE_LE_WH, 36, 22000,   0,  62,  48,  24,   0,   0,  60,   0, EQ_NO_ELEM, kEquipSpecNone, L"梦华天蛇冠",
     L"缀灵蛇宝玉的圣女发冠*Lv36 防48 灵62 MP+60 身24" },
   { EQUIP_ID_JINFENG_YUNGUAN, kBodyPartHead, EQUIP_ROLE_YR,    36, 21000,   0,  32,  40,  38,  24,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"金凤云冠",
     L"流金镂凤的林家宝冠*Lv36 防40 灵32 身38 吉24" },
   { EQUIP_ID_BAIMIAO_YINGUAN, kBodyPartHead, EQUIP_ROLE_AN,    36, 20000,   0,  36,  38,  24,  48,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"白苗银冠",
     L"白苗圣姑赐予的纯银宝冠*Lv36 防38 灵36 身24 吉48" },

   // =========================================================================
   // BODY ARMOR (17 vanilla [208..224], 0 new!)
   // =========================================================================
   { 208, kBodyPartShoulder, EQUIP_ROLE_ALL,    0,   100,   0,   0,   3,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"粗布缝制的日常防寒长袍*防+3 [全员]" },
   { 209, kBodyPartShoulder, EQUIP_ROLE_AN,     0,  8600,   0,  22,  46,  18,  28,   0,   0,  20, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"山藤浸油编织的南疆护甲*防46灵22身18吉28毒20 [阿奴]" },
   { 210, kBodyPartShoulder, EQUIP_ROLE_LE_WH,  0,   750,   0,   8,   8,   4,   0,   0,  20,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"轻柔飘逸的江南蚕丝长裙*防+8 灵+8 MP+20 身+4 [灵]" },
   { 211, kBodyPartShoulder, EQUIP_ROLE_XY,     0,  1230,   0,   0,  16,  -6,   0,  30,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"连环铁扣护住要害的劲装*防+16 HP+30 身-6 [逍遥]" },
   { 212, kBodyPartShoulder, EQUIP_ROLE_ALL,    0,  2400,   0,   0,  14,  12,  10,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNightCloakEvade, NULL,
     L"利落轻便的夜行黑衣*防14身12吉10 物理闪避+22%" },
   { 213, kBodyPartShoulder, EQUIP_ROLE_ALL,    0,  3200,   0,   0,  30, -12,   0,  55,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"青铜甲片缀合的沉重战甲*防+30 HP+55 身-12 [全员]" },
   { 214, kBodyPartShoulder, EQUIP_ROLE_YR,     0,  1600,   6,   0,  14,  10,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"锦绣衣",
     L"苏绣云纹锦缎制成的劲装*防+14 武+6 身+10 [月如]" },
   { 215, kBodyPartShoulder, EQUIP_ROLE_YR,     0, 13800,  22,  20,  50,  24,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"银鳞软甲",
     L"林家女侠贴身护体的软甲*防+50 武+22 灵+20 身+24" },
   { 216, kBodyPartShoulder, EQUIP_ROLE_XY,     0,  8000,   0,  26,  32,   0,   0,   0,  30,   0, { 0, 10, 0, 10, 0 }, kEquipSpecNone, NULL,
     L"绘有八卦太极纹的道家法袍*防32灵26MP30 雷火抗10[逍]" },
   { 217, kBodyPartShoulder, EQUIP_ROLE_XY,     0, 13200,  16,   0,  54,   0,   0,  80,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"千锤百炼的百战精铁重甲*防+54 HP+80 武+16 [逍遥]" },
   { 218, kBodyPartShoulder, EQUIP_ROLE_YR,     0,  9200,  14,  14,  32,  16,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"金线穿织而成的名贵华服*防+32 武+14 灵+14 身+16" },
   { 219, kBodyPartShoulder, EQUIP_ROLE_ALL,    0, 14800,  14,   0,  44,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecGhostThorns, NULL,
     L"外缀倒刺暗针的诡异战甲*防44武14 受近战物攻反伤25%" },
   { 220, kBodyPartShoulder, EQUIP_ROLE_LE_WH,  0, 16800,   0,  26,  60,   0,   0,   0,  55,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"水火难侵的珍稀天蚕法衣*防+60 灵+26 MP+55 [灵儿]" },
   { 221, kBodyPartShoulder, EQUIP_ROLE_LE_WH, 36, 29500,  28,  48,  96,  16,   0,   0,  90,   0, { 25, 25, 0, 0, 0 }, kEquipSpecNone, NULL,
     L"蕴含青龙木灵之气的神甲*Lv36 防96灵48MP90武28风雷25" },
   { 222, kBodyPartShoulder, EQUIP_ROLE_YR,    36, 24000,  34,  28,  82,  42,  18,   0,   0,   0, { 20, 0, 0, 0, 20 }, kEquipSpecNone, NULL,
     L"凝结白虎杀伐之气的神铠*Lv36 防82武34灵28身42风土20" },
   { 223, kBodyPartShoulder, EQUIP_ROLE_XY,    36, 26000,  28,  22, 118,   0,   0, 150,   0,   0, { 0, 0, 25, 0, 25 }, kEquipSpecNone, NULL,
     L"龟蛇守护如山岳般的玄袍*Lv36 防118HP150武28水土25" },
   { 224, kBodyPartShoulder, EQUIP_ROLE_AN,    36, 24000,   0,  40,  80,  28,  50,   0,   0,  25, { 0, 0, 0, 25, 0 }, kEquipSpecNone, NULL,
     L"织入朱雀火羽的南疆神衣*Lv36 防80灵40身28吉50火毒25" },

   // =========================================================================
   // CLOAKS (10 vanilla [225..234] + 4 new [589..592] = 14)
   // =========================================================================
   { 225, kBodyPartBody, EQUIP_ROLE_XY,     0,   160,   0,   0,   4,   0,   0,  10,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"侠客御寒挡风的简朴披风*防+4 HP+10 [逍遥]" },
   { 226, kBodyPartBody, EQUIP_ROLE_YR,     0,   400,   0,   0,   6,   6,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"以熟皮加厚的轻便肩甲*防+6 身+6 [月如]" },
   { 227, kBodyPartBody, EQUIP_ROLE_XY,     0,  1800,   8,   0,  16,   0,   0,   0,   0,   0, { 0, 10, 0, 10, 0 }, kEquipSpecNone, NULL,
     L"游侠常备的加厚护身披风*防+16 武+8 雷火抗+10 [逍]" },
   { 228, kBodyPartBody, EQUIP_ROLE_ALL,    0,  2200,   0,   0,  16,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecHeartMirrorCritGuard, NULL,
     L"护住心脉要害的铜制宝镜*防16 重击/半血受物伤-25%" },
   { 229, kBodyPartBody, EQUIP_ROLE_YR,     0,  6800,   0,   0,  34,  28,  24,   0,   0,   0, { 15, 15, 0, 0, 0 }, kEquipSpecNone, NULL,
     L"五彩锦羽织就的华丽披衣*防34身28吉24 风雷抗15 [月]" },
   { 230, kBodyPartBody, EQUIP_ROLE_XY,     0,  7200,   0,  24,  36,   0,   0,   0,   0,   0, { 0, 0, 15, 0, 15 }, kEquipSpecNone, L"云纹鹤氅",
     L"绣仙鹤祥云的道家披氅*防+36 灵+24 水土抗+15 [逍]" },
   { 231, kBodyPartBody, EQUIP_ROLE_AN,     0,  9000,   0,  18,  36,  16,  24,   0,   0,  20, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"猛虎皮毛制成的苗疆披风*防36灵18身16吉24毒抗20[奴]" },
   { 232, kBodyPartBody, EQUIP_ROLE_AN,    36, 18000,   0,  30,  52,  26,  44,   0,   0,  20, { 0, 0, 0, 20, 0 }, kEquipSpecNone, NULL,
     L"神凤火羽织成的避毒披风*Lv36 防52灵30身26吉44火毒20" },
   { 233, kBodyPartBody, EQUIP_ROLE_XY,    36, 20000,  26,   0,  76,  16,   0,   0,   0,   0, EQ_ALL10, kEquipSpecNone, NULL,
     L"腾龙暗纹护身的镇岳披风*Lv36 防76武26身16 全五抗10" },
   { 234, kBodyPartBody, EQUIP_ROLE_LE_WH, 36, 30000,   0,  48,  68,   0,   0,   0,  60,   0, EQ_ALL20, kEquipSpecNone, NULL,
     L"女娲祭司传承的圣灵法袍*Lv36 防68灵48MP60 全五抗20" },

   // 4 Brand-new cloaks [589..592]
   { EQUIP_ID_SUSHA_PIJIAN,   kBodyPartBody, EQUIP_ROLE_LE_WH,  0,   380,   0,   6,   6,   0,   0,   0,  15,   0, { 0, 0, 15, 0, 0 }, kEquipSpecNone, L"素纱披肩",
     L"白纱轻笼的仙灵岛小披肩*防+6 灵+6 MP+15 水抗+15 [灵]" },
   { EQUIP_ID_QINGLIAN_PISHA, kBodyPartBody, EQUIP_ROLE_LE_WH,  0,  8600,   0,  24,  40,   0,   0,   0,  35,   0, { 20, 0, 20, 0, 0 }, kEquipSpecNone, L"青莲披纱",
     L"青莲水光流转的仙家轻纱*防+40 灵+24 MP+35 水风抗20" },
   { EQUIP_ID_FEIYAN_PIFENG,  kBodyPartBody, EQUIP_ROLE_YR,     0,  2600,  10,   0,  18,  14,   0,   0,   0,   0, { 15, 0, 0, 0, 0 }, kEquipSpecNone, L"飞燕披风",
     L"剪裁如飞燕掠影的披风*防+18 武+10 身+14 风抗+15 [月]" },
   { EQUIP_ID_XUANNV_NISHANG, kBodyPartBody, EQUIP_ROLE_YR,    36, 22000,  24,  26,  62,  38,  18,   0,   0,   0, { 20, 20, 0, 0, 0 }, kEquipSpecNone, L"玄女霓裳",
     L"传说玄女遗落的九天霞衣*Lv36 防62武24灵26身38风雷20" },

   // =========================================================================
   // FOOTWEAR (13 vanilla [235..247] + 1 new [593] = 14)
   // =========================================================================
   { 235, kBodyPartFeet, EQUIP_ROLE_ALL,    0,    30,   0,   0,   1,   1,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"乡间农夫与旅人穿的草履*防+1 身+1 [全员]" },
   { 236, kBodyPartFeet, EQUIP_ROLE_LE_WH,  0,   120,   0,   5,   3,   4,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"白苗闺中少女常穿的木屐*防+3 灵+5 身+4 [灵儿]" },
   { 237, kBodyPartFeet, EQUIP_ROLE_XY,     0,   160,   0,   0,   4,   3,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"耐磨防滑的粗布江湖快靴*防+4 身+3 [逍遥]" },
   { 238, kBodyPartFeet, EQUIP_ROLE_YR,     0,   450,   0,   0,   4,   8,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"苏州名门千金的精致绣鞋*防+4 身+8 [月如]" },
   { 239, kBodyPartFeet, EQUIP_ROLE_AN,     0,  6200,   0,   0,  20,  24,  16,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"银铃履",
     L"缀有银铃的轻快苗族软靴*防+20 身+24 吉+16 [阿奴]" },
   { 240, kBodyPartFeet, EQUIP_ROLE_XY,     0,  2200,   6,   0,  12,   8,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"青云履",
     L"道家御风步云的青布快靴*防+12 武+6 身+8 [逍遥]" },
   { 241, kBodyPartFeet, EQUIP_ROLE_YR,     0,  3900,   0,   0,  13,  16,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"柔韧贴脚的上等鹿皮长靴*防+13 身+16 [月如]" },
   { 242, kBodyPartFeet, EQUIP_ROLE_YR,     0,  6800,   0,   0,  22,  30,  10,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"行如风掣的轻功练武快靴*防+22 身+30 吉+10 [月如]" },
   { 243, kBodyPartFeet, EQUIP_ROLE_LE_WH, 36, 16000,   0,  32,  36,  18,   0,   0,  40,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"踏步如踩青莲的灵修圣靴*Lv36 防36 灵32 MP+40 身18" },
   { 244, kBodyPartFeet, EQUIP_ROLE_XY,     0,  9000,  12,   0,  24,  18,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"猛虎皮缝制的高帮征战靴*防+24 武+12 身+18 [逍遥]" },
   { 245, kBodyPartFeet, EQUIP_ROLE_LE_WH,  0, 10000,  14,   0,  28,  20,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"嵌有异兽鳞片的坚韧战靴*防+28 武+14 身+20 [灵儿]" },
   { 246, kBodyPartFeet, EQUIP_ROLE_XY,    36, 18000,  12,   0,  40,  36,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"传说可御风踏云的仙家靴*Lv36 防+40 武+12 身+36 [逍]" },
   { 247, kBodyPartFeet, EQUIP_ROLE_AN,    36, 24000,   0,   0,  34,  52,  30,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"无声无息如鬼魅的苗疆靴*Lv36 防+34 身+52 吉+30 [奴]" },

   // 1 Brand-new ultimate boot [593]
   { EQUIP_ID_LINGBO_SHENXUE, kBodyPartFeet, EQUIP_ROLE_YR, 36, 24000,   0,   0,  36,  62,  20,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, L"凌波神靴",
     L"步履轻若凌波踏水的神靴*Lv36 防+36 身+62 吉+20 [月]" },

   // =========================================================================
   // ACCESSORIES (21 vanilla + 1 new [594] = 22)
   // =========================================================================
   // Tier 1: Zero-stat low-level utility charms (5)
   { 248, kBodyPartWear, EQUIP_ROLE_ALL,    0,   120,   0,   0,   0,   0,   0,   0,   0,  30, EQ_NO_ELEM, kEquipSpecSachetPoisonRes, NULL,
     L"内装驱毒草药的随身香囊*0五维 毒抗+30 [全员]" },
   { 252, kBodyPartWear, EQUIP_ROLE_ALL,    0,   400,   0,   0,   0,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecPearlSleepImmune, NULL,
     L"圆润安神的东海夜明珍珠*0五维 免疫昏睡 [全员]" },
   { 253, kBodyPartWear, EQUIP_ROLE_ALL,    0,   950,   0,   0,   0,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecJadeBangleHealUp, NULL,
     L"温润养气的羊脂白玉手镯*0五维 受治疗回血量+15%" },
   { 254, kBodyPartWear, EQUIP_ROLE_ALL,    0,   300,   0,   0,   0,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecBeadsHolyWeakDR, NULL,
     L"蕴含浩然禅意的开光念珠*0五维 对弱圣妖鬼减伤10%" },
   { 256, kBodyPartWear, EQUIP_ROLE_ALL,    0,   800,   0,   0,   0,   0,   0,   0,   0,   0, EQ_ALL10, kEquipSpecBronzeMirrorAllRes, NULL,
     L"可折返五行法力的护身铜镜*0五维 全五行抗+10 [全员]" },

   // Tier 2: Basic restrained pure-stat accessories + Five Elemental Beads (11)
   { 249, kBodyPartWear, EQUIP_ROLE_ALL,    0,   200,  10,   0,   0,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"侠客练武用的护力皮护腕*武+10 [全员]" },
   { 250, kBodyPartWear, EQUIP_ROLE_ALL,    0,   480,   0,   0,  12,   0,   0,  20,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"加嵌铁片的稳重守御护腕*防+12 HP+20 [全员]" },
   { 251, kBodyPartWear, EQUIP_ROLE_ALL,    0,   600,   0,   0,   0,  10,  12,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"青竹削制的轻盈伴身短笛*身+10 吉+12 [全员]" },
   { 257, kBodyPartWear, EQUIP_ROLE_ALL,    0,  3100,   0,  20,  16,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"刻有先天八卦的道家法镜*灵+20 防+16 [全员]" },
   { 259, kBodyPartWear, EQUIP_ROLE_ALL,    0,  4400,  22,   0,   0,  16,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"串以猛豹利齿的勇武手环*武+22 身+16 [全员]" },
   { 274, kBodyPartWear, EQUIP_ROLE_LE_WH,  0,     0,   0,  32,  16,   0,   0,   0,   0,  25, EQ_NO_ELEM, kEquipSpecNone, NULL,
     L"白玉串就的宁心护体灵珠*灵+32 防+16 毒抗+25 [灵]" },
   { 263, kBodyPartWear, EQUIP_ROLE_ALL,    0,     0,   0,   0,   0,  20,   0,   0,   0,   0, { 50, 0, 0, 0, 0 }, kEquipSpecNone, NULL,
     L"聚天地风灵之力的五灵珠*风抗+50 身法+20 [全员]" },
   { 264, kBodyPartWear, EQUIP_ROLE_ALL,    0,     0,  22,   0,   0,   0,   0,   0,   0,   0, { 0, 50, 0, 0, 0 }, kEquipSpecNone, NULL,
     L"聚九霄雷霆之力的五灵珠*雷抗+50 武术+22 [全员]" },
   { 265, kBodyPartWear, EQUIP_ROLE_ALL,    0,     0,   0,  22,   0,   0,   0,   0,   0,   0, { 0, 0, 50, 0, 0 }, kEquipSpecNone, NULL,
     L"聚四海水脉之力的五灵珠*水抗+50 灵力+22 [全员]" },
   { 266, kBodyPartWear, EQUIP_ROLE_ALL,    0,     0,   0,   0,   0,   0,  20,   0,   0,   0, { 0, 0, 0, 50, 0 }, kEquipSpecNone, NULL,
     L"聚地心赤焰之力的五灵珠*火抗+50 吉运+20 [全员]" },
   { 267, kBodyPartWear, EQUIP_ROLE_ALL,    0,     0,   0,   0,  22,   0,   0,   0,   0,   0, { 0, 0, 0, 0, 50 }, kEquipSpecNone, NULL,
     L"聚厚土山岳之力的五灵珠*土抗+50 防御+22 [全员]" },

   // Tier 3: Ultimate restrained-stat unique-effect relics (6)
   { 258, kBodyPartWear, EQUIP_ROLE_ALL,   36, 12000,   0,  12,  12,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecQiankunReflect, NULL,
     L"可逆转法力的上古阴阳宝镜*Lv36 灵12防12 35%反40%法" },
   { 260, kBodyPartWear, EQUIP_ROLE_LE_WH, 36,     0,   0,  25,  15,   0,   0,   0,   0,  25, EQ_NO_ELEM, kEquipSpecHolyBeadCtrlImmune, NULL,
     L"凝聚女娲圣气的护神宝珠*Lv36 灵25防15毒25 免疯魔封" },
   { 261, kBodyPartWear, EQUIP_ROLE_ALL,   36, 15000,   0,   0,  25,   0,   0,  40,   0,   0, EQ_NO_ELEM, kEquipSpecJingangGuard, NULL,
     L"佛道至坚护体生生金罡宝珠*Lv36 防25HP40 替残血挡刀-35%" },
   { 262, kBodyPartWear, EQUIP_ROLE_ALL,    0, 10000,   0,   0,   0,   0,   0,   0,   0,  50, EQ_NO_ELEM, kEquipSpecFivePoisonBead, NULL,
     L"聚集百毒至宝的五毒教圣珠*毒抗+50 毒系技能直伤+20%" },
   { 269, kBodyPartWear, EQUIP_ROLE_ALL,   36, 16000,   0,   0,  10,   0,   0,   0,   0,   0, EQ_NO_ELEM, kEquipSpecGourdTurnRegen, NULL,
     L"隐士延年聚气的仙家寿葫芦*Lv36 防10 每回8%体6%蓝10气" },
   { EQUIP_ID_QINGLONG_BIXUEYU, kBodyPartWear, EQUIP_ROLE_YR, 36, 20000,  12,  12,  12,  12,  12,   0,   0,   0, EQ_NO_ELEM, kEquipSpecQinglongGuts, L"青龙碧血玉",
     L"剑圣温养多年的林家碧血玉*Lv36 全+12 每战1次留1HP免死" }
};

#define EQUIP_SPEC_COUNT  ((INT)(sizeof(g_rgEquipSpecs) / sizeof(g_rgEquipSpecs[0])))

// Runtime tracking for save-safe equipment MaxHP/MaxMP deltas and per-battle triggers
static WORD g_rgwAppliedEquipMaxHP[MAX_PLAYER_ROLES];
static WORD g_rgwAppliedEquipMaxMP[MAX_PLAYER_ROLES];
static BOOL g_fMaxHPMPTempStripped = FALSE;
static BOOL g_rgfQinglongGutsUsed[MAX_PLAYER_ROLES];

const EQUIPSPEC *
PAL_EquipFindSpec(
   WORD            wItemID
)
{
   INT i;

   if (wItemID == 0)
   {
      return NULL;
   }

   for (i = 0; i < EQUIP_SPEC_COUNT; i++)
   {
      if (g_rgEquipSpecs[i].wItemID == wItemID)
      {
         return &g_rgEquipSpecs[i];
      }
   }

   return NULL;
}

INT
PAL_EquipGetSpecCount(
   VOID
)
{
   return EQUIP_SPEC_COUNT;
}

const EQUIPSPEC *
PAL_EquipGetSpecByIndex(
   INT             iIndex
)
{
   if (iIndex < 0 || iIndex >= EQUIP_SPEC_COUNT)
   {
      return NULL;
   }
   return &g_rgEquipSpecs[iIndex];
}

LPCWSTR
PAL_EquipRewriteWord(
   int             iNumWord,
   LPCWSTR         szOriginal
)
{
   const EQUIPSPEC *spec;

   if (!PAL_SkillRedesignEnabled() || iNumWord <= 0 || iNumWord >= MAX_OBJECTS)
   {
      return szOriginal;
   }

   spec = PAL_EquipFindSpec((WORD)iNumWord);
   if (spec != NULL && spec->szDisplayName != NULL)
   {
      return spec->szDisplayName;
   }

   return szOriginal;
}

LPCWSTR
PAL_EquipGetDesc(
   WORD            wItemID
)
{
   const EQUIPSPEC *spec;

   if (!PAL_SkillRedesignEnabled())
   {
      return NULL;
   }

   spec = PAL_EquipFindSpec(wItemID);
   return (spec != NULL) ? spec->szDesc : NULL;
}

VOID
PAL_EquipResetRuntimeState(
   VOID
)
{
   memset(g_rgwAppliedEquipMaxHP, 0, sizeof(g_rgwAppliedEquipMaxHP));
   memset(g_rgwAppliedEquipMaxMP, 0, sizeof(g_rgwAppliedEquipMaxMP));
   g_fMaxHPMPTempStripped = FALSE;
   memset(g_rgfQinglongGutsUsed, 0, sizeof(g_rgfQinglongGutsUsed));
}

VOID
PAL_EquipBattleStart(
   VOID
)
{
   memset(g_rgfQinglongGutsUsed, 0, sizeof(g_rgfQinglongGutsUsed));
}

static VOID
EQUIP_StoreAddItem(
   INT             iStoreIndex,
   WORD            wItemID,
   WORD            wReplaceIfFull
)
{
   STORE *pStore;
   INT i;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 0 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];

   // Already stocked?
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (pStore->rgwItems[i] == wItemID)
      {
         return;
      }
   }

   // Fill first empty slot
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (pStore->rgwItems[i] == 0)
      {
         pStore->rgwItems[i] = wItemID;
         return;
      }
   }

   // Otherwise replace designated fallback item if present
   if (wReplaceIfFull != 0)
   {
      for (i = 0; i < MAX_STORE_ITEM; i++)
      {
         if (pStore->rgwItems[i] == wReplaceIfFull)
         {
            pStore->rgwItems[i] = wItemID;
            return;
         }
      }
   }
}

static VOID
EQUIP_StoreRemoveItem(
   INT             iStoreIndex,
   WORD            wItemID
)
{
   STORE *pStore;
   INT i, out = 0;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 0 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (pStore->rgwItems[i] != 0 && pStore->rgwItems[i] != wItemID)
      {
         pStore->rgwItems[out++] = pStore->rgwItems[i];
      }
   }
   while (out < MAX_STORE_ITEM)
   {
      pStore->rgwItems[out++] = 0;
   }
}

static VOID
EQUIP_StoreDedupeItem(
   INT             iStoreIndex,
   WORD            wItemID
)
{
   STORE *pStore;
   BOOL fSeen = FALSE;
   INT i, out = 0;

   if (gpGlobals == NULL || gpGlobals->g.lprgStore == NULL ||
       iStoreIndex < 0 || iStoreIndex >= gpGlobals->g.nStore)
   {
      return;
   }

   pStore = &gpGlobals->g.lprgStore[iStoreIndex];
   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      WORD w = pStore->rgwItems[i];
      if (w == 0)
      {
         continue;
      }
      if (w == wItemID)
      {
         if (fSeen)
         {
            continue;
         }
         fSeen = TRUE;
      }
      pStore->rgwItems[out++] = w;
   }
   while (out < MAX_STORE_ITEM)
   {
      pStore->rgwItems[out++] = 0;
   }
}

VOID
PAL_EquipApplyInitialPartyGear(
   VOID
)
{
   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   // Zhao Ling'er (role 1): Stage 1 exclusive starting gear + offhand 桃木杖
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_LINGER]     = 199; // 银钗
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_LINGER]     = EQUIP_ID_SUSHA_PIJIAN; // 素纱披肩
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_LINGER] = 210; // 丝衣
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_LINGER]     = 170; // 仙女剑
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_LINGER]     = 236; // 木鞋
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_LINGER]     = 248; // 香袋
   PAL_SkillSetOffhandWeapon(SKILL_ROLE_LINGER, EQUIP_ID_TAOMUZHANG);                 // 副手: 桃木杖

   // Lin Yueru (role 2): Stage 1 mid-game starting gear + offhand 越女剑
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_YUERU]      = 197; // 青丝巾
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_YUERU]      = 226; // 护肩
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_YUERU]  = 214; // 锦绣衣
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_YUERU]      = 163; // 长鞭
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_YUERU]      = 238; // 绣花鞋
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_YUERU]      = 253; // 玉镯
   PAL_SkillSetOffhandWeapon(SKILL_ROLE_YUERU, 173);                                  // 副手: 越女剑

   // A'nu (role 4): Stage 3 arrival gear (2-stage late 苗刀 + 银铃履, no longer barefoot!) + offhand 青蛇杖
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_ANU]        = 202; // 珍珠冠
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_ANU]        = 231; // 虎纹披风
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_ANU]    = 209; // 藤甲
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_ANU]        = 179; // 苗刀
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_ANU]        = 239; // 银铃履
   gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_ANU]        = 251; // 竹笛
   PAL_SkillSetOffhandWeapon(SKILL_ROLE_ANU, 192);                                    // 副手: 青蛇杖
}

VOID
PAL_EquipApplyRedesignData(
   VOID
)
{
   INT i;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   // 1. Register 15 new virtual items and patch all 106 vanilla item flags & prices
   for (i = 0; i < EQUIP_SPEC_COUNT; i++)
   {
      const EQUIPSPEC *s = &g_rgEquipSpecs[i];
      WORD wID = s->wItemID;
      WORD wRoleBits = (WORD)((WORD)s->bRoleMask << 6); // kItemFlagEquipableByPlayerRole_First = 1 << 6

      if (wID >= MAX_OBJECTS)
      {
         continue;
      }

      if (wID >= EQUIP_ID_NEW_FIRST && wID <= EQUIP_ID_NEW_LAST)
      {
         memset(&gpGlobals->g.rgObject[wID], 0, sizeof(OBJECT));
         gpGlobals->g.rgObject[wID].item.wPrice = s->wPrice;
         gpGlobals->g.rgObject[wID].item.wFlags = (WORD)(kItemFlagEquipable | kItemFlagSellable | wRoleBits);
      }
      else
      {
         WORD wOrigFlags = gpGlobals->g.rgObject[wID].item.wFlags;
         // Preserve non-role flags (e.g. kItemFlagUsable on Five Elemental Beads for overworld utility)
         WORD wKeepMask = (WORD)~(0x1F << 6);
         gpGlobals->g.rgObject[wID].item.wFlags = (WORD)((wOrigFlags & wKeepMask) | kItemFlagEquipable | wRoleBits);
         if (s->wPrice > 0 || wID == 260 || wID == 274)
         {
            gpGlobals->g.rgObject[wID].item.wPrice = s->wPrice;
         }
      }
   }

   // 2. Overhaul shops strictly by Stage 1..3 (ZERO Lv36 ultimate gear sold in any shop!)
   // Store 2 (Yuhang weapon/armor): remove Stage 3 银铃履 [239]
   EQUIP_StoreRemoveItem(2, 239);

   // Store 3 (Yuhang general): remove Stage 3 藤甲 [209]; add 桃木杖, 素纱披肩 (backup)
   EQUIP_StoreRemoveItem(3, 209);
   EQUIP_StoreAddItem(3, EQUIP_ID_TAOMUZHANG, 0);
   EQUIP_StoreAddItem(3, EQUIP_ID_SUSHA_PIJIAN, 0);

   // Store 6 (Suzhou weapon/armor): remove Stage 3 藤甲 [209] & 银铃履 [239]; stock 灵木杖 & 锦绣衣 [214]
   EQUIP_StoreRemoveItem(6, 209);
   EQUIP_StoreRemoveItem(6, 239);
   EQUIP_StoreAddItem(6, EQUIP_ID_LINGMUZHANG, 0);
   EQUIP_StoreAddItem(6, 214, 0);

   // Store 7 (Suzhou jewelry): dedupe 255 and stock 素纱披肩
   EQUIP_StoreDedupeItem(7, 255);
   EQUIP_StoreAddItem(7, EQUIP_ID_SUSHA_PIJIAN, 0);

   // Store 10 (Yangzhou Stage 2): remove Stage 3 银鳞软甲 [215] & optional 青锋剑 [178]; stock 银丝软鞭 & 飞燕披风
   EQUIP_StoreRemoveItem(10, 215);
   EQUIP_StoreRemoveItem(10, 178);
   EQUIP_StoreAddItem(10, EQUIP_ID_YINSI_RUANBIAN, 0);
   EQUIP_StoreAddItem(10, EQUIP_ID_FEIYAN_PIFENG, 0);

   // Store 13 (Jingcheng Stage 2 late / Stage 3 bridge): replace duplicate 鹿皮靴 [241] with 银鳞软甲 [215]
   EQUIP_StoreRemoveItem(13, 241);
   EQUIP_StoreAddItem(13, 215, 0);

   // Store 16 (Dali Stage 3 standard): replace redundant throwing darts (161,162) & 苗刀 (179) with 赤练鞭, 青莲披纱, 银鳞软甲
   EQUIP_StoreRemoveItem(16, 161);
   EQUIP_StoreRemoveItem(16, 162);
   EQUIP_StoreRemoveItem(16, 179);
   EQUIP_StoreAddItem(16, EQUIP_ID_CHILIAN_BIAN, 0);
   EQUIP_StoreAddItem(16, EQUIP_ID_QINGLIAN_PISHA, 0);
   EQUIP_StoreAddItem(16, 215, 0);

   // Store 17 (Dali boutique): REMOVE ALL 4 vanilla Lv36 ultimate items (冲天冠 207, 凤纹披风 232, 莲花靴 243, 乾坤镜 258)!
   // Keep only non-ultimate Stage 3 late gear so ALL Lv36 gear is earned via dungeons & story milestones.
   EQUIP_StoreRemoveItem(17, 207);
   EQUIP_StoreRemoveItem(17, 232);
   EQUIP_StoreRemoveItem(17, 243);
   EQUIP_StoreRemoveItem(17, 258);
   EQUIP_StoreAddItem(17, EQUIP_ID_CHILIAN_BIAN, 0);
   EQUIP_StoreAddItem(17, EQUIP_ID_QINGLIAN_PISHA, 0);
   EQUIP_StoreAddItem(17, 209, 0); // 藤甲
   EQUIP_StoreAddItem(17, 239, 0); // 银铃履
   EQUIP_StoreAddItem(17, 202, 0); // 珍珠冠
}

typedef struct tagEQUIPCHESTOVERRIDE
{
   WORD            wScene;        // 1-based scene number (Steam PAL98 / Win95)
   WORD            wEventIdx0;    // 0-based event index (wEventObjectID - 1)
   WORD            wNewItemID;    // Replacement item ID
} EQUIPCHESTOVERRIDE;

// Exact Steam PAL98 per-chest overrides (intercepted by scene+event so shared scripts like 37674 are never mutated)
static const EQUIPCHESTOVERRIDE g_rgChestOverrides[] = {
   // Endgame Lv36 dungeon placements (replacing cancelled 傀儡虫 chests, ZERO Lv36 gear in shops!)
   { 185, 3030, EQUIP_ID_JINFENG_YUNGUAN  }, // 神木林·木道人洞窟 -> 金凤云冠 (月·头)
   { 224, 3912, EQUIP_ID_BAIYU_LONGGUBIAN }, // 试炼窟中下层传送迷宫 -> 白玉龙骨鞭 (月·鞭)
   { 227, 3994, EQUIP_ID_LINGBO_SHENXUE   }, // 试炼窟深层传送迷宫 -> 凌波神靴 (月·靴)
   { 264, 4600, 243                       }, // 女娲神殿前殿 -> 莲花靴 (灵·靴, 移出大理商店17)
   { 287, 4847, EQUIP_ID_XUANNV_NISHANG   }, // 黑苗地牢/密道 -> 玄女霓裳 (月·披风)
   // Early/late misplaced Stage 3 藤甲(209) & 铁履->银铃履(239) chest cleanups
   {   6,  140, 100                       }, // 十里坡 S6 (原藤甲) -> 行军丹
   {  46,  743, 201                       }, // 苏州 S46 (原藤甲) -> 皮帽
   {  48,  778, 250                       }, // 苏州/林家堡 S48 (原铁履) -> 铁护腕
   {  61, 1173, 101                       }, // 白河/隐龙窟 S61 (原铁履) -> 金创药
   { 294, 5070, 109                       }  // 无底深渊底 S294 (原多余藤甲) -> 天仙玉露
};

WORD
PAL_EquipFindChestOverride(
   WORD            wScene,
   WORD            wEventObjectID
)
{
   INT i;

   if (!PAL_SkillRedesignEnabled() || wEventObjectID == 0)
   {
      return 0;
   }

   // Skip Win95 scene/event overrides when clearly running PAL-DOS data
   if (gpGlobals != NULL && gpGlobals->g.nScriptEntry > 0 &&
       !gConfig.fIsWIN95 && gpGlobals->g.nScriptEntry != 43557)
   {
      return 0;
   }

   for (i = 0; i < (INT)(sizeof(g_rgChestOverrides) / sizeof(g_rgChestOverrides[0])); i++)
   {
      if (g_rgChestOverrides[i].wScene == wScene &&
          (WORD)(g_rgChestOverrides[i].wEventIdx0 + 1) == wEventObjectID)
      {
         return g_rgChestOverrides[i].wNewItemID;
      }
   }

   return 0;
}

BOOL
PAL_EquipTryHandleChestEvent(
   WORD            wScene,
   WORD            wEventObjectID,
   WORD           *pwNextScriptEntry
)
{
   WORD wNewItem;
   LPEVENTOBJECT pEvtObj;
   WCHAR szMsg[128];
   WORD wExtraItem1 = 0, wExtraItem2 = 0;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL ||
       gpGlobals->g.lprgEventObject == NULL || wEventObjectID == 0 ||
       (INT)(wEventObjectID - 1) >= gpGlobals->g.nEventObject)
   {
      return FALSE;
   }

   wNewItem = PAL_EquipFindChestOverride(wScene, wEventObjectID);
   if (wNewItem == 0)
   {
      return FALSE;
   }

   pEvtObj = &gpGlobals->g.lprgEventObject[wEventObjectID - 1];
   if (pEvtObj->wTriggerScript == 0 || pEvtObj->sState == 0)
   {
      return FALSE;
   }

   // Fallback route for StoryRedesign-only gifts when EnableSkillRedesign=1 && EnableStoryRedesign=0
   if (!PAL_StoryRedesignEnabled())
   {
      if (wScene == 185 && wEventObjectID == 3031)
      {
         wExtraItem1 = EQUIP_ID_QINGLONG_BIXUEYU;
      }
      else if (wScene == 224 && wEventObjectID == 3913)
      {
         wExtraItem1 = EQUIP_ID_BAIMIAO_YINGUAN;
      }
      else if (wScene == 227 && wEventObjectID == 3995)
      {
         wExtraItem1 = EQUIP_ID_NUWA_SHUANGJIAN;
         wExtraItem2 = EQUIP_ID_MENGHUA_TIANSHE;
      }
   }

   // Grant redesigned item and mark this specific chest opened cleanly
   PAL_AddItemToInventory(wNewItem, 1);
   if (wExtraItem1 != 0) PAL_AddItemToInventory(wExtraItem1, 1);
   if (wExtraItem2 != 0) PAL_AddItemToInventory(wExtraItem2, 1);
   pEvtObj->wTriggerScript = 0;
   if (pEvtObj->nSpriteFrames > 1)
   {
      pEvtObj->wCurrentFrameNum = 1; // Visually open the chest lid
   }
   else
   {
      pEvtObj->sState = 0;           // Pickup object vanishes
   }

   if (pwNextScriptEntry != NULL)
   {
      *pwNextScriptEntry = 0;
   }

#ifndef UNIT_TEST
   if (gpScreen != NULL)
   {
      AUDIO_PlaySound(78);
      if (wExtraItem1 != 0 && wExtraItem2 != 0)
      {
         PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(szMsg[0]), L"得到 %ls、%ls、%ls！",
            PAL_GetWord(wNewItem), PAL_GetWord(wExtraItem1), PAL_GetWord(wExtraItem2));
      }
      else if (wExtraItem1 != 0)
      {
         PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(szMsg[0]), L"得到 %ls、%ls！",
            PAL_GetWord(wNewItem), PAL_GetWord(wExtraItem1));
      }
      else
      {
         PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(szMsg[0]), L"得到 %ls！", PAL_GetWord(wNewItem));
      }
      PAL_StartDialog(kDialogCenterWindow, 0, 0, FALSE);
      PAL_ShowDialogText(szMsg);
      PAL_EndDialog();
   }
#else
   (void)szMsg;
#endif

   return TRUE;
}

BOOL
PAL_EquipTryEquipItem(
   WORD            wItem,
   WORD            wPlayerRole
)
{
   const EQUIPSPEC *spec;
   WORD wPrev;
   int iInv = 0, jInv = 0;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }

   spec = PAL_EquipFindSpec(wItem);
   if (spec == NULL)
   {
      return FALSE;
   }

   if (!PAL_SkillCanRoleEquipItem(wItem, wPlayerRole))
   {
      return TRUE; // handled (blocked)
   }

   if (gpGlobals->g.PlayerRoles.rgwEquipment[spec->bBodyPart][wPlayerRole] != wItem)
   {
      wPrev = gpGlobals->g.PlayerRoles.rgwEquipment[spec->bBodyPart][wPlayerRole];
      gpGlobals->g.PlayerRoles.rgwEquipment[spec->bBodyPart][wPlayerRole] = wItem;

      if (PAL_GetItemIndexToInventory(wItem, &iInv) &&
          iInv < MAX_INVENTORY &&
          gpGlobals->rgInventory[iInv].nAmount == 1 &&
          wPrev != 0 &&
          !PAL_GetItemIndexToInventory(wPrev, &jInv))
      {
         gpGlobals->rgInventory[iInv].wItem = wPrev;
      }
      else
      {
         PAL_AddItemToInventory(wItem, -1);
         if (wPrev != 0)
         {
            PAL_AddItemToInventory(wPrev, 1);
         }
      }

      gpGlobals->wLastUnequippedItem = wPrev;
   }

   PAL_UpdateEquipments();
   return TRUE;
}

static VOID
EQUIP_ApplyMaxHPMPDeltaForRole(
   WORD            wRole,
   WORD            wNewBonusHP,
   WORD            wNewBonusMP
)
{
   INT iBaseHP, iBaseMP, iFinalHP, iFinalMP;

   if (gpGlobals == NULL || wRole >= MAX_PLAYER_ROLES)
   {
      return;
   }

   iBaseHP = (INT)gpGlobals->g.PlayerRoles.rgwMaxHP[wRole] - (INT)g_rgwAppliedEquipMaxHP[wRole];
   iBaseMP = (INT)gpGlobals->g.PlayerRoles.rgwMaxMP[wRole] - (INT)g_rgwAppliedEquipMaxMP[wRole];
   if (iBaseHP < 1) iBaseHP = 1;
   if (iBaseMP < 0) iBaseMP = 0;

   iFinalHP = iBaseHP + (INT)wNewBonusHP;
   iFinalMP = iBaseMP + (INT)wNewBonusMP;
   if (iFinalHP > 9999) iFinalHP = 9999;
   if (iFinalMP > 9999) iFinalMP = 9999;

   gpGlobals->g.PlayerRoles.rgwMaxHP[wRole] = (WORD)iFinalHP;
   gpGlobals->g.PlayerRoles.rgwMaxMP[wRole] = (WORD)iFinalMP;

   if (gpGlobals->g.PlayerRoles.rgwHP[wRole] > gpGlobals->g.PlayerRoles.rgwMaxHP[wRole])
   {
      gpGlobals->g.PlayerRoles.rgwHP[wRole] = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];
   }
   if (gpGlobals->g.PlayerRoles.rgwMP[wRole] > gpGlobals->g.PlayerRoles.rgwMaxMP[wRole])
   {
      gpGlobals->g.PlayerRoles.rgwMP[wRole] = gpGlobals->g.PlayerRoles.rgwMaxMP[wRole];
   }

   g_rgwAppliedEquipMaxHP[wRole] = (WORD)(iFinalHP - iBaseHP);
   g_rgwAppliedEquipMaxMP[wRole] = (WORD)(iFinalMP - iBaseMP);
}

static WORD g_rgwStrippedEquipMaxHP[MAX_PLAYER_ROLES];
static WORD g_rgwStrippedEquipMaxMP[MAX_PLAYER_ROLES];

VOID
PAL_EquipStripMaxHPMPForSave(
   VOID
)
{
   int i;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || g_fMaxHPMPTempStripped)
   {
      return;
   }

   for (i = 0; i < MAX_PLAYER_ROLES; i++)
   {
      WORD wSubHP = g_rgwAppliedEquipMaxHP[i];
      WORD wSubMP = g_rgwAppliedEquipMaxMP[i];
      if (wSubHP >= gpGlobals->g.PlayerRoles.rgwMaxHP[i])
      {
         wSubHP = (gpGlobals->g.PlayerRoles.rgwMaxHP[i] > 1)
            ? (WORD)(gpGlobals->g.PlayerRoles.rgwMaxHP[i] - 1)
            : 0;
      }
      if (wSubMP > gpGlobals->g.PlayerRoles.rgwMaxMP[i])
      {
         wSubMP = gpGlobals->g.PlayerRoles.rgwMaxMP[i];
      }
      g_rgwStrippedEquipMaxHP[i] = wSubHP;
      g_rgwStrippedEquipMaxMP[i] = wSubMP;
      gpGlobals->g.PlayerRoles.rgwMaxHP[i] = (WORD)(gpGlobals->g.PlayerRoles.rgwMaxHP[i] - wSubHP);
      gpGlobals->g.PlayerRoles.rgwMaxMP[i] = (WORD)(gpGlobals->g.PlayerRoles.rgwMaxMP[i] - wSubMP);
   }

   g_fMaxHPMPTempStripped = TRUE;
}

VOID
PAL_EquipRestoreMaxHPMPAfterSave(
   VOID
)
{
   int i;

   if (!g_fMaxHPMPTempStripped || gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < MAX_PLAYER_ROLES; i++)
   {
      DWORD dwHP = (DWORD)gpGlobals->g.PlayerRoles.rgwMaxHP[i] + (DWORD)g_rgwStrippedEquipMaxHP[i];
      DWORD dwMP = (DWORD)gpGlobals->g.PlayerRoles.rgwMaxMP[i] + (DWORD)g_rgwStrippedEquipMaxMP[i];
      gpGlobals->g.PlayerRoles.rgwMaxHP[i] = (dwHP > 9999) ? 9999 : (WORD)dwHP;
      gpGlobals->g.PlayerRoles.rgwMaxMP[i] = (dwMP > 9999) ? 9999 : (WORD)dwMP;
      g_rgwStrippedEquipMaxHP[i] = 0;
      g_rgwStrippedEquipMaxMP[i] = 0;
   }

   g_fMaxHPMPTempStripped = FALSE;
}

VOID
PAL_EquipPostUpdateEquipments(
   VOID
)
{
   int i, j, e;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < MAX_PLAYER_ROLES; i++)
   {
      INT iBonusMaxHP = 0;
      INT iBonusMaxMP = 0;

      for (j = 0; j < MAX_PLAYER_EQUIPMENTS; j++)
      {
         WORD wItem = gpGlobals->g.PlayerRoles.rgwEquipment[j][i];
         const EQUIPSPEC *s;

         if (wItem == 0)
         {
            continue;
         }

         s = PAL_EquipFindSpec(wItem);
         if (s == NULL)
         {
            continue;
         }

         // Overwrite vanilla equip script stats with exact v3 redesigned numbers
         gpGlobals->rgEquipmentEffect[j].rgwAttackStrength[i] = (WORD)s->sAttack;
         gpGlobals->rgEquipmentEffect[j].rgwMagicStrength[i]  = (WORD)s->sMagic;
         gpGlobals->rgEquipmentEffect[j].rgwDefense[i]        = (WORD)s->sDefense;
         gpGlobals->rgEquipmentEffect[j].rgwDexterity[i]      = (WORD)s->sDexterity;
         gpGlobals->rgEquipmentEffect[j].rgwFleeRate[i]       = (WORD)s->sFleeRate;
         gpGlobals->rgEquipmentEffect[j].rgwPoisonResistance[i] = (WORD)s->sPoisonRes;

         for (e = 0; e < NUM_MAGIC_ELEMENTAL; e++)
         {
            gpGlobals->rgEquipmentEffect[j].rgwElementalResistance[e][i] = (WORD)s->rgsElemRes[e];
         }

         // Remove vanilla Five-Bead / Holy-Bead / Jade-Buddha summon overrides if any script set them
         if (wItem == 260 || wItem == 274 || (wItem >= 263 && wItem <= 267))
         {
            gpGlobals->rgEquipmentEffect[j].rgwCooperativeMagic[i] = 0;
         }

         iBonusMaxHP += s->sMaxHP;
         iBonusMaxMP += s->sMaxMP;
      }

      if (iBonusMaxHP < 0) iBonusMaxHP = 0;
      if (iBonusMaxMP < 0) iBonusMaxMP = 0;
      EQUIP_ApplyMaxHPMPDeltaForRole((WORD)i, (WORD)iBonusMaxHP, (WORD)iBonusMaxMP);
   }
}

// ============================================================================
// Special Armor & Accessory Combat Mechanics
// ============================================================================

BOOL
PAL_EquipRoleHasSpecial(
   WORD            wPlayerRole,
   EQUIPSPECIAL    special
)
{
   int j;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }

   for (j = 0; j < MAX_PLAYER_EQUIPMENTS; j++)
   {
      WORD wItem = gpGlobals->g.PlayerRoles.rgwEquipment[j][wPlayerRole];
      const EQUIPSPEC *s = PAL_EquipFindSpec(wItem);
      if (s != NULL && s->special == special)
      {
         return TRUE;
      }
   }

   return FALSE;
}

BOOL
PAL_EquipRollNightCloakEvade(
   WORD            wPlayerRole,
   INT             iFixedRoll100
)
{
   INT roll;

   if (!PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecNightCloakEvade))
   {
      return FALSE;
   }

   roll = (iFixedRoll100 >= 0) ? iFixedRoll100 : (INT)RandomLong(0, 99);
   return (roll < 22); // +22% physical evasion
}

INT
PAL_EquipCalcGhostThornsDamage(
   WORD            wPlayerRole,
   INT             iIncomingPhysDmg
)
{
   INT iRefl;

   if (iIncomingPhysDmg <= 0 || !PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecGhostThorns))
   {
      return 0;
   }

   iRefl = (iIncomingPhysDmg * 25 + 50) / 100;
   return (iRefl < 1) ? 1 : iRefl;
}

INT
PAL_EquipApplyIncomingPhysMod(
   WORD            wPlayerRole,
   INT             iDamage,
   WORD            wEnemyObjectID,
   BOOL            fIsJingangCover
)
{
   INT iDmg = iDamage;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || iDmg <= 0 || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return iDmg;
   }

   // [254] 念珠: -10% damage from Holy-Weak demons/undead
   if (wEnemyObjectID != 0 &&
       PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecBeadsHolyWeakDR) &&
       PAL_SkillGetEnemyHolyTag(wEnemyObjectID) == kHolyWeak)
   {
      iDmg = (iDmg * 90 + 50) / 100;
   }

   // [228] 护心镜: -25% physical damage when heavy hit (>= 30% MaxHP) or wearer HP <= 50%
   if (PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecHeartMirrorCritGuard))
   {
      WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
      WORD wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole];
      if (wMaxHP > 0 && ((DWORD)iDmg * 10 >= (DWORD)wMaxHP * 3 || (DWORD)wCurHP * 2 <= (DWORD)wMaxHP))
      {
         iDmg = (iDmg * 75 + 50) / 100;
      }
   }

   // [261] 金罡珠 cover hit: -35% damage taken when stepping in for a dying ally
   if (fIsJingangCover)
   {
      iDmg = (iDmg * 65 + 50) / 100;
   }

   return (iDmg < 1) ? 1 : iDmg;
}

INT
PAL_EquipApplyIncomingMagicMod(
   WORD            wPlayerRole,
   INT             iDamage,
   WORD            wEnemyObjectID
)
{
   INT iDmg = iDamage;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || iDmg <= 0 || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return iDmg;
   }

   // [254] 念珠: -10% magic damage from Holy-Weak demons/undead
   if (wEnemyObjectID != 0 &&
       PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecBeadsHolyWeakDR) &&
       PAL_SkillGetEnemyHolyTag(wEnemyObjectID) == kHolyWeak)
   {
      iDmg = (iDmg * 90 + 50) / 100;
   }

   return (iDmg < 1) ? 1 : iDmg;
}

INT
PAL_EquipCalcQiankunReflect(
   WORD            wPlayerRole,
   INT             iIncomingMagicDmg,
   INT             iFixedRoll100
)
{
   INT roll, iRefl;

   if (iIncomingMagicDmg <= 0 || !PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecQiankunReflect))
   {
      return 0;
   }

   roll = (iFixedRoll100 >= 0) ? iFixedRoll100 : (INT)RandomLong(0, 99);
   if (roll >= 35) // 35% trigger chance
   {
      return 0;
   }

   iRefl = (iIncomingMagicDmg * 40 + 50) / 100;
   return (iRefl < 1) ? 1 : iRefl;
}

BOOL
PAL_EquipIsImmuneToStatus(
   WORD            wPlayerRole,
   WORD            wStatusID
)
{
   if (!PAL_SkillRedesignEnabled() || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }

   // [252] 珍珠: immune to Sleep
   if (wStatusID == kStatusSleep && PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecPearlSleepImmune))
   {
      return TRUE;
   }

   // [260] 圣灵珠: immune to Confuse & Silence
   if ((wStatusID == kStatusConfused || wStatusID == kStatusSilence) &&
       PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecHolyBeadCtrlImmune))
   {
      return TRUE;
   }

   return FALSE;
}

INT
PAL_EquipScaleHealReceived(
   WORD            wPlayerRole,
   INT             iHealAmount
)
{
   if (iHealAmount <= 0 || !PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecJadeBangleHealUp))
   {
      return iHealAmount;
   }

   // [253] 玉镯: +15% healing received
   return (iHealAmount * 115 + 50) / 100;
}

VOID
PAL_EquipCalcGourdTurnRegen(
   WORD            wPlayerRole,
   WORD            wMaxHP,
   WORD            wMaxMP,
   INT            *piOutHP,
   INT            *piOutMP,
   INT            *piOutSP
)
{
   if (piOutHP != NULL) *piOutHP = 0;
   if (piOutMP != NULL) *piOutMP = 0;
   if (piOutSP != NULL) *piOutSP = 0;

   if (!PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecGourdTurnRegen))
   {
      return;
   }

   if (piOutHP != NULL)
   {
      INT hp = ((INT)wMaxHP * 8 + 50) / 100;
      *piOutHP = (hp < 15) ? 15 : hp;
   }
   if (piOutMP != NULL)
   {
      INT mp = ((INT)wMaxMP * 6 + 50) / 100;
      *piOutMP = (mp < 10) ? 10 : mp;
   }
   if (piOutSP != NULL)
   {
      *piOutSP = 10;
   }
}

INT
PAL_EquipFindJingangCoverPartyIndex(
   WORD            wTargetRole
)
{
   int i;

   if (!PAL_SkillRedesignEnabled() || gpGlobals == NULL || wTargetRole >= MAX_PLAYER_ROLES)
   {
      return -1;
   }

   // Only triggers when target is dying (low HP)
   if (gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] == 0)
   {
      return -1;
   }
   {
      WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTargetRole];
      WORD wThreshold = (WORD)((wMaxHP / 5 < 100) ? (wMaxHP / 5) : 100);
      if (wMaxHP == 0 || gpGlobals->g.PlayerRoles.rgwHP[wTargetRole] >= wThreshold)
      {
         return -1;
      }
   }

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      WORD wRole = gpGlobals->rgParty[i].wPlayerRole;
      if (wRole == wTargetRole || wRole >= MAX_PLAYER_ROLES)
      {
         continue;
      }
      if (!PAL_EquipRoleHasSpecial(wRole, kEquipSpecJingangGuard))
      {
         continue;
      }
      if (gpGlobals->g.PlayerRoles.rgwHP[wRole] == 0 ||
          gpGlobals->rgPlayerStatus[wRole][kStatusConfused] > 0 ||
          gpGlobals->rgPlayerStatus[wRole][kStatusSleep] > 0 ||
          gpGlobals->rgPlayerStatus[wRole][kStatusParalyzed] > 0)
      {
         continue;
      }
      // Coverer must not be dying themselves
      {
         WORD wCMax = gpGlobals->g.PlayerRoles.rgwMaxHP[wRole];
         WORD wCThr = (WORD)((wCMax / 5 < 100) ? (wCMax / 5) : 100);
         if (wCMax > 0 && gpGlobals->g.PlayerRoles.rgwHP[wRole] < wCThr)
         {
            continue;
         }
      }
      return i;
   }

   return -1;
}

BOOL
PAL_EquipTryQinglongSurvive(
   WORD            wPlayerRole,
   WORD            wCurrentHP,
   INT            *piDamageInOut
)
{
   if (!PAL_SkillRedesignEnabled() || piDamageInOut == NULL ||
       wPlayerRole >= MAX_PLAYER_ROLES || wCurrentHP == 0)
   {
      return FALSE;
   }

   if (g_rgfQinglongGutsUsed[wPlayerRole] ||
       !PAL_EquipRoleHasSpecial(wPlayerRole, kEquipSpecQinglongGuts))
   {
      return FALSE;
   }

   if (*piDamageInOut >= (INT)wCurrentHP)
   {
      g_rgfQinglongGutsUsed[wPlayerRole] = TRUE;
      *piDamageInOut = (INT)(wCurrentHP - 1);
      return TRUE;
   }

   return FALSE;
}

static VOID
EQUIP_GetItemHPMPBonuses(
   WORD            wItem,
   SHORT          *psMaxHP,
   SHORT          *psMaxMP
)
{
   const EQUIPSPEC *s;
   if (psMaxHP) *psMaxHP = 0;
   if (psMaxMP) *psMaxMP = 0;
   if (wItem == 0 || !PAL_SkillRedesignEnabled())
   {
      return;
   }
   s = PAL_EquipFindSpec(wItem);
   if (s != NULL)
   {
      if (psMaxHP) *psMaxHP = s->sMaxHP;
      if (psMaxMP) *psMaxMP = s->sMaxMP;
   }
}

BOOL
PAL_EquipCalcPreviewDelta(
   WORD               wItem,
   WORD               wPlayerRole,
   EQUIPDELTAPREVIEW *pOut
)
{
   BOOL fCanEquip;
   BOOL fIsHandWeapon = FALSE;
   WORD wOldItem = 0;
   SHORT sNew[5] = { 0, 0, 0, 0, 0 };
   SHORT sOld[5] = { 0, 0, 0, 0, 0 };
   SHORT sNewHP = 0, sNewMP = 0, sOldHP = 0, sOldMP = 0;
   INT i;

   if (pOut == NULL)
   {
      return FALSE;
   }
   memset(pOut, 0, sizeof(*pOut));

   if (gpGlobals == NULL || wItem == 0 || wItem >= MAX_OBJECTS || wPlayerRole >= MAX_PLAYER_ROLES)
   {
      return FALSE;
   }
   if (!(gpGlobals->g.rgObject[wItem].item.wFlags & kItemFlagEquipable))
   {
      return FALSE;
   }

   fCanEquip = PAL_SkillCanRoleEquipItem(wItem, wPlayerRole);
   pOut->fCanEquip = fCanEquip;
   pOut->fRoleMatches = fCanEquip;

   if (PAL_SkillRedesignEnabled())
   {
      const EQUIPSPEC *eq = PAL_EquipFindSpec(wItem);
      if (eq != NULL)
      {
         pOut->wReqLevel = eq->bReqLevel;
         pOut->fRoleMatches = ((eq->bRoleMask & (1 << wPlayerRole)) != 0);
      }
      else
      {
         pOut->wReqLevel = PAL_SkillGetItemRequiredLevelByName(PAL_GetWord(wItem));
         if (!fCanEquip && pOut->wReqLevel > 0 &&
             gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole] < pOut->wReqLevel)
         {
            // Temporarily check if role matches ignoring level gate
            BOOL fVanilla = ((gpGlobals->g.rgObject[wItem].item.wFlags & (kItemFlagEquipableByPlayerRole_First << wPlayerRole)) != 0);
            INT iPart = PAL_SkillGetItemBodyPart(wItem);
            if (iPart == kBodyPartHand)
            {
               pOut->fRoleMatches = PAL_SkillCanRoleEquipWeaponByName(PAL_GetWord(wItem), wPlayerRole, fVanilla);
            }
            else if (iPart == kBodyPartFeet)
            {
               pOut->fRoleMatches = PAL_SkillCanRoleEquipFootwearByName(PAL_GetWord(wItem), wPlayerRole, fVanilla);
            }
            else
            {
               pOut->fRoleMatches = fVanilla;
            }
         }
      }
   }

   if (!pOut->fRoleMatches)
   {
      return FALSE;
   }

   if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wPlayerRole))
   {
      // Check hand weapon type against role's main/offhand slot
      INT iPart = PAL_SkillGetItemBodyPart(wItem);
      fIsHandWeapon = (iPart == kBodyPartHand) || PAL_SkillIsItemWeaponForRole(wItem, wPlayerRole);
      if (fIsHandWeapon && PAL_SkillRoleHasDualWeaponSlot(wPlayerRole))
      {
         pOut->iTargetSlot = PAL_SkillChooseWeaponEquipSlot(wPlayerRole, wItem);
         if (pOut->iTargetSlot < 0)
         {
            return TRUE;
         }
         wOldItem = (pOut->iTargetSlot == 1)
            ? PAL_SkillGetOffhandWeapon(wPlayerRole)
            : gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
      }
      else if (fIsHandWeapon)
      {
         pOut->iTargetSlot = 0;
         if (gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole] == 0 &&
             PAL_SkillGetOffhandWeapon(wPlayerRole) != 0)
         {
            wOldItem = PAL_SkillGetOffhandWeapon(wPlayerRole);
         }
         else
         {
            wOldItem = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
         }
      }
      else
      {
         pOut->iTargetSlot = 0;
         if (iPart >= 0 && iPart < MAX_PLAYER_EQUIPMENTS)
         {
            wOldItem = gpGlobals->g.PlayerRoles.rgwEquipment[iPart][wPlayerRole];
         }
      }
   }
   else
   {
      INT iPart = PAL_SkillGetItemBodyPart(wItem);
      pOut->iTargetSlot = 0;
      if (iPart >= 0 && iPart < MAX_PLAYER_EQUIPMENTS)
      {
         wOldItem = gpGlobals->g.PlayerRoles.rgwEquipment[iPart][wPlayerRole];
      }
   }

   pOut->wReplacedItem = wOldItem;
   PAL_SkillGetItemStatBonuses(wItem,    &sNew[0], &sNew[1], &sNew[2], &sNew[3], &sNew[4]);
   PAL_SkillGetItemStatBonuses(wOldItem, &sOld[0], &sOld[1], &sOld[2], &sOld[3], &sOld[4]);
   EQUIP_GetItemHPMPBonuses(wItem,    &sNewHP, &sNewMP);
   EQUIP_GetItemHPMPBonuses(wOldItem, &sOldHP, &sOldMP);

   for (i = 0; i < 5; i++)
   {
      pOut->rgsStatDelta[i] = (SHORT)((INT)sNew[i] - (INT)sOld[i]);
   }
   pOut->sMaxHPDelta = (SHORT)((INT)sNewHP - (INT)sOldHP);
   pOut->sMaxMPDelta = (SHORT)((INT)sNewMP - (INT)sOldMP);

   return TRUE;
}
