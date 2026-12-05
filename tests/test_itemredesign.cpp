#include <gtest/gtest.h>
#include <set>
#include <vector>
#include <cstring>

extern "C" {
#include "main.h"
#include "itemredesign.h"
#include "equipredesign.h"
#include "skillredesign.h"
#include "storyredesign.h"
}

namespace {

struct GlobalsGuard
{
    GLOBALVARS savedGlobals;
    BOOL       savedSkillRedesign;
    BOOL       savedStoryRedesign;

    explicit GlobalsGuard(BOOL fEnableSkill = TRUE)
    {
        savedGlobals       = *gpGlobals;
        savedSkillRedesign = gConfig.fEnableSkillRedesign;
        savedStoryRedesign = gConfig.fEnableStoryRedesign;

        memset(gpGlobals, 0, sizeof(GLOBALVARS));
        gConfig.fEnableSkillRedesign = fEnableSkill;
        gConfig.fEnableStoryRedesign = TRUE;

        PAL_SkillRedesignReset();
        PAL_StoryRedesignReset();
        PAL_EquipResetRuntimeState();
        PAL_ItemResetRuntimeState();

        gpGlobals->wMaxPartyMemberIndex = 3;
        gpGlobals->rgParty[0].wPlayerRole = 0; // 逍遥
        gpGlobals->rgParty[1].wPlayerRole = 1; // 灵儿
        gpGlobals->rgParty[2].wPlayerRole = 2; // 月如
        gpGlobals->rgParty[3].wPlayerRole = 4; // 阿奴

        for (int r = 0; r < MAX_PLAYER_ROLES; r++)
        {
            gpGlobals->g.PlayerRoles.rgwLevel[r]          = 25;
            gpGlobals->g.PlayerRoles.rgwMaxHP[r]          = 500;
            gpGlobals->g.PlayerRoles.rgwHP[r]             = 500;
            gpGlobals->g.PlayerRoles.rgwMaxMP[r]          = 300;
            gpGlobals->g.PlayerRoles.rgwMP[r]             = 300;
            gpGlobals->g.PlayerRoles.rgwAttackStrength[r] = 100;
            gpGlobals->g.PlayerRoles.rgwMagicStrength[r]  = 100;
            gpGlobals->g.PlayerRoles.rgwDefense[r]        = 100;
            gpGlobals->g.PlayerRoles.rgwDexterity[r]      = 100;
            gpGlobals->g.PlayerRoles.rgwFleeRate[r]       = 100;
        }
    }

    ~GlobalsGuard()
    {
        *gpGlobals = savedGlobals;
        gConfig.fEnableSkillRedesign = savedSkillRedesign;
        gConfig.fEnableStoryRedesign = savedStoryRedesign;
        PAL_ItemResetRuntimeState();
        PAL_EquipResetRuntimeState();
    }
};

} // namespace

TEST(ItemRedesign, CatalogNamesDescriptionsAndNegativeControl)
{
    GlobalsGuard guard(TRUE);
    PAL_ItemApplyRedesignData();

    const INT nSpecs = PAL_ItemGetSpecCount();
    EXPECT_GT(nSpecs, 40);

    auto calcLineWidthPx = [](const WCHAR *p, const WCHAR *end) -> int {
        int px = 0;
        for (; p < end; ++p)
        {
            px += (*p >= 0x100) ? 16 : 8;
        }
        return px;
    };

    std::set<WORD> seenIds;
    for (INT i = 0; i < nSpecs; i++)
    {
        const ITEMSPEC *s = PAL_ItemGetSpecByIndex(i);
        ASSERT_NE(nullptr, s);
        EXPECT_TRUE(seenIds.insert(s->wItemID).second) << "Duplicate item ID: " << s->wItemID;
        ASSERT_NE(nullptr, s->szDesc);
        EXPECT_GT(wcslen(s->szDesc), 0u);

        const WCHAR *sep = wcschr(s->szDesc, L'*');
        ASSERT_NE(nullptr, sep) << "Missing '*' separator in item " << s->wItemID;
        EXPECT_EQ(nullptr, wcschr(sep + 1, L'*')) << "Extra '*' in item " << s->wItemID;
        EXPECT_GT(sep - s->szDesc, 0) << "Empty intro in item " << s->wItemID;
        EXPECT_GT(wcslen(sep + 1), 0u) << "Empty effect in item " << s->wItemID;
        EXPECT_LE(calcLineWidthPx(s->szDesc, sep), 240) << "Intro too wide for item " << s->wItemID;
        EXPECT_LE(calcLineWidthPx(sep + 1, sep + 1 + wcslen(sep + 1)), 240) << "Effect too wide for item " << s->wItemID;
    }

    EXPECT_STREQ(L"真元符", PAL_ItemRewriteWord(ITEM_ID_ZHENYUANFU, L""));
    EXPECT_STREQ(L"金罡符", PAL_ItemRewriteWord(ITEM_ID_JINGANGFU_4, L""));
    EXPECT_NE(nullptr, PAL_ItemGetDesc(ITEM_ID_ZHENYUANFU));
    EXPECT_NE(nullptr, PAL_ItemGetDesc(ITEM_ID_JINGANGFU_4));
    EXPECT_NE(nullptr, PAL_ItemGetDesc(278)); // 毒龙胆
    EXPECT_NE(nullptr, PAL_ItemGetDesc(91));  // 十里香

    // Reserved items for future heroes remain untouched
    EXPECT_EQ(nullptr, PAL_ItemFindSpec(90));  // 驱魔香
    EXPECT_EQ(nullptr, PAL_ItemFindSpec(151)); // 引路蜂
    EXPECT_EQ(nullptr, PAL_ItemFindSpec(153)); // 梅花镖

    // Negative control when redesign is disabled
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_STREQ(L"orig", PAL_ItemRewriteWord(ITEM_ID_ZHENYUANFU, L"orig"));
    EXPECT_EQ(nullptr, PAL_ItemGetDesc(99));
    EXPECT_EQ(nullptr, PAL_ItemGetDesc(ITEM_ID_JINGANGFU_4));

    BOOL fConsumed = TRUE;
    EXPECT_FALSE(PAL_ItemTryUseInBattle(99, 0, 0, &fConsumed));
    BOOL fSucceeded = TRUE;
    EXPECT_FALSE(PAL_ItemTryUseOutOfBattle(91, 0xFFFF, &fSucceeded));
}

TEST(ItemRedesign, FourTrackConsumablesHPMPShieldSPAndDual)
{
    GlobalsGuard guard(TRUE);
    PAL_ItemApplyRedesignData();
    PAL_SkillRedesignBattleStart();
    PAL_ItemBattleStart();

    // 1. HP track: [99] 止血草 (50 + 15% of 500 = 125)
    gpGlobals->g.PlayerRoles.rgwHP[0] = 100;
    BOOL fConsumed = FALSE;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(99, 0, 0, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(225, gpGlobals->g.PlayerRoles.rgwHP[0]);

    // [149] 赤血蚕: 100% full HP
    gpGlobals->g.PlayerRoles.rgwHP[0] = 12;
    fConsumed = FALSE;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(149, 0, 0, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(500, gpGlobals->g.PlayerRoles.rgwHP[0]);

    // [136] 九阴散: fails without consuming if not poisoned; cures + full-heals if poisoned
    gpGlobals->g.PlayerRoles.rgwHP[0] = 50;
    fConsumed = TRUE;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(136, 0, 0, &fConsumed));
    EXPECT_FALSE(fConsumed);
    EXPECT_EQ(50, gpGlobals->g.PlayerRoles.rgwHP[0]);

    gpGlobals->g.rgObject[551].poison.wPoisonLevel = 2;
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = 551;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(136, 0, 0, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(500, gpGlobals->g.PlayerRoles.rgwHP[0]);
    EXPECT_EQ(0, gpGlobals->rgPoisonStatus[0][0].wPoisonID);

    // 2. MP track: [104] 鼠儿果 (25 + 12% of 300 = 61) & [145] 灵蛊 (AoE 120 + 40% = 240)
    gpGlobals->g.PlayerRoles.rgwMP[0] = 50;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(104, 0, 0, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(111, gpGlobals->g.PlayerRoles.rgwMP[0]);

    for (int i = 0; i < 4; i++)
    {
        WORD r = gpGlobals->rgParty[i].wPlayerRole;
        gpGlobals->g.PlayerRoles.rgwMP[r] = 10;
    }
    EXPECT_TRUE(PAL_ItemTryUseInBattle(145, 0, -1, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(250, gpGlobals->g.PlayerRoles.rgwMP[0]);
    EXPECT_EQ(250, gpGlobals->g.PlayerRoles.rgwMP[1]);
    EXPECT_EQ(250, gpGlobals->g.PlayerRoles.rgwMP[2]);
    EXPECT_EQ(250, gpGlobals->g.PlayerRoles.rgwMP[4]);

    // 3. SP track: foods restore SP, [76] 糯米糕 heals HP+SP+cures 552, [86] 酒 gives +45 SP to all
    g_SkillBattle.wPlayerSP[0] = 10;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(80, 0, 0, &fConsumed)); // 糖葫芦 +30
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(40, PAL_SkillGetPlayerSP(0));

    gpGlobals->g.PlayerRoles.rgwHP[0] = 200;
    gpGlobals->g.rgObject[552].poison.wPoisonLevel = 1;
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = 552;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(76, 0, 0, &fConsumed)); // 糯米糕 25% HP (125) + 40 SP + cure 552
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(325, gpGlobals->g.PlayerRoles.rgwHP[0]);
    EXPECT_EQ(80, PAL_SkillGetPlayerSP(0));
    EXPECT_EQ(0, gpGlobals->rgPoisonStatus[0][0].wPoisonID);

    g_SkillBattle.wPlayerSP[0] = 0;
    g_SkillBattle.wPlayerSP[1] = 20;
    g_SkillBattle.wPlayerSP[2] = 60;
    g_SkillBattle.wPlayerSP[4] = 80;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(86, 0, -1, &fConsumed)); // 酒 全队 +45 SP
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(45, PAL_SkillGetPlayerSP(0));
    EXPECT_EQ(65, PAL_SkillGetPlayerSP(1));
    EXPECT_EQ(100, PAL_SkillGetPlayerSP(2)); // clamped at 100
    EXPECT_EQ(100, PAL_SkillGetPlayerSP(4));

    // 4. Shield track: capped by PAL_SkillGetShieldCap (Xiaoyao barehand Def=120 -> cap=180; Def=400 -> cap=500)
    g_SkillBattle.wPlayerShield[0] = 0;
    g_SkillBattle.wPlayerShieldTurns[0] = 0;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(ITEM_ID_ZHENYUANFU, 0, 0, &fConsumed)); // 280 capped to 180
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(180, g_SkillBattle.wPlayerShield[0]);
    EXPECT_EQ(3, g_SkillBattle.wPlayerShieldTurns[0]);

    gpGlobals->g.PlayerRoles.rgwDefense[0] = 400; // cap = min(500, 600) = 500
    EXPECT_TRUE(PAL_ItemTryUseInBattle(ITEM_ID_JINGANGFU_4, 0, 0, &fConsumed)); // 450 shield
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(450, g_SkillBattle.wPlayerShield[0]);

    // [62] 圣灵符 AoE shield 300 (capped per role)
    g_SkillBattle.wPlayerShield[1] = 0;
    g_SkillBattle.wPlayerShield[2] = 0;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(62, 0, -1, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(450, g_SkillBattle.wPlayerShield[0]); // non-stacking keeps higher 450
    EXPECT_EQ(150, g_SkillBattle.wPlayerShield[1]); // Def=100 -> cap=150
    EXPECT_EQ(150, g_SkillBattle.wPlayerShield[2]);

    // 5. Dual HP+MP: [131] 蜂王蜜 (90+22% => +200 HP, +156 MP)
    gpGlobals->g.PlayerRoles.rgwHP[1] = 100;
    gpGlobals->g.PlayerRoles.rgwMP[1] = 50;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(131, 0, 1, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(300, gpGlobals->g.PlayerRoles.rgwHP[1]);
    EXPECT_EQ(206, gpGlobals->g.PlayerRoles.rgwMP[1]);
}

TEST(ItemRedesign, ReviveAntidoteVaccinesAndPermStats)
{
    GlobalsGuard guard(TRUE);
    PAL_ItemApplyRedesignData();
    PAL_SkillRedesignBattleStart();
    PAL_ItemBattleStart();

    // 1. Revive fails without consuming on alive target
    BOOL fConsumed = TRUE;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(95, 0, 1, &fConsumed));
    EXPECT_FALSE(fConsumed);

    // [96] 赎魂灯 revives at 55% HP (275) + 1-turn guard shield
    gpGlobals->g.PlayerRoles.rgwHP[1] = 0;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(96, 0, 1, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(275, gpGlobals->g.PlayerRoles.rgwHP[1]);
    EXPECT_GT(g_SkillBattle.wPlayerShield[1], 0);
    EXPECT_EQ(1, g_SkillBattle.wPlayerShieldTurns[1]);

    // [98] 天香续命露 revives at 100% HP/MP/SP + 3-turn shield
    gpGlobals->g.PlayerRoles.rgwHP[2] = 0;
    gpGlobals->g.PlayerRoles.rgwMP[2] = 0;
    g_SkillBattle.wPlayerSP[2] = 0;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(98, 0, 2, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(500, gpGlobals->g.PlayerRoles.rgwHP[2]);
    EXPECT_EQ(300, gpGlobals->g.PlayerRoles.rgwMP[2]);
    EXPECT_EQ(100, PAL_SkillGetPlayerSP(2));
    EXPECT_GT(g_SkillBattle.wPlayerShield[2], 0);
    EXPECT_EQ(3, g_SkillBattle.wPlayerShieldTurns[2]);

    // 2. Antidote + Poison Ward Vaccine: [278] 毒龙胆 cures, heals 50%, grants +80 res & lvl<=2 immunity for 5 turns
    gpGlobals->g.rgObject[551].poison.wPoisonLevel = 1;
    gpGlobals->g.rgObject[553].poison.wPoisonLevel = 2;
    gpGlobals->g.rgObject[555].poison.wPoisonLevel = 99; // Equipment poison must never be wiped
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = 553;
    gpGlobals->rgPoisonStatus[1][0].wPoisonID = 555;
    gpGlobals->g.PlayerRoles.rgwHP[0] = 100;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(278, 0, 0, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(0, gpGlobals->rgPoisonStatus[0][0].wPoisonID);
    EXPECT_EQ(555, gpGlobals->rgPoisonStatus[1][0].wPoisonID);
    EXPECT_EQ(350, gpGlobals->g.PlayerRoles.rgwHP[0]);
    EXPECT_EQ(80, PAL_GetPlayerPoisonResistance(0));
    EXPECT_TRUE(PAL_ItemIsImmuneToPoison(0, 553));

    // Tick 5 turns -> vaccine expires cleanly
    for (int t = 0; t < 5; t++)
    {
        PAL_ItemTickPlayerTurnEnd(0);
    }
    EXPECT_EQ(0, PAL_GetPlayerPoisonResistance(0));
    EXPECT_FALSE(PAL_ItemIsImmuneToPoison(0, 553));

    // 3. Control cure + immunity: [65] 灵心符 & [64] 净衣符
    gpGlobals->rgPlayerStatus[1][kStatusConfused] = 2;
    gpGlobals->rgPlayerStatus[1][kStatusSilence]  = 2;
    EXPECT_TRUE(PAL_ItemTryUseInBattle(65, 0, 1, &fConsumed));
    EXPECT_TRUE(fConsumed);
    EXPECT_EQ(0, gpGlobals->rgPlayerStatus[1][kStatusConfused]);
    EXPECT_EQ(0, gpGlobals->rgPlayerStatus[1][kStatusSilence]);
    EXPECT_FALSE(PAL_SetPlayerStatus(1, kStatusConfused, 2)); // Blocked by 2-turn immunity
    PAL_ItemTickPlayerTurnEnd(1);
    PAL_ItemTickPlayerTurnEnd(1);
    EXPECT_TRUE(PAL_SetPlayerStatus(1, kStatusConfused, 2));

    // 4. Permanent stat pills (exact +5/+5/+2/+2/+2/+2/+2)
    BOOL fOutOk = FALSE;
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(74, 0, &fOutOk));  EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(73, 0, &fOutOk));  EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(114, 0, &fOutOk)); EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(112, 0, &fOutOk)); EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(113, 0, &fOutOk)); EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(132, 0, &fOutOk)); EXPECT_TRUE(fOutOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(72, 0, &fOutOk));  EXPECT_TRUE(fOutOk);
    EXPECT_EQ(505, gpGlobals->g.PlayerRoles.rgwMaxHP[0]);
    EXPECT_EQ(305, gpGlobals->g.PlayerRoles.rgwMaxMP[0]);
    EXPECT_EQ(102, gpGlobals->g.PlayerRoles.rgwAttackStrength[0]);
    EXPECT_EQ(102, gpGlobals->g.PlayerRoles.rgwMagicStrength[0]);
    EXPECT_EQ(102, gpGlobals->g.PlayerRoles.rgwDefense[0]);
    EXPECT_EQ(102, gpGlobals->g.PlayerRoles.rgwDexterity[0]);
    EXPECT_EQ(102, gpGlobals->g.PlayerRoles.rgwFleeRate[0]);
}

TEST(ItemRedesign, TenMileGatherAndBattleMenuFilter)
{
    GlobalsGuard guard(TRUE);
    PAL_ItemApplyRedesignData();

    // Ten-Mile Fragrance [91] activates overworld map-wide gather
    EXPECT_FALSE(PAL_ItemIsTenMileGatherActive());
    BOOL fOk = FALSE;
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(91, 0xFFFF, &fOk));
    EXPECT_TRUE(fOk);
    EXPECT_TRUE(PAL_ItemIsTenMileGatherActive());
    EXPECT_EQ(3, gpGlobals->wChaseRange);
    EXPECT_EQ(900, gpGlobals->wChasespeedChangeCycles);

    PAL_ItemClearTenMileGather();
    EXPECT_FALSE(PAL_ItemIsTenMileGatherActive());

    // Battle menu filtering: hides 十里香/驱魔香/引路蜂/剧情道具, keeps 毒龙胆 & battle supplies
    EXPECT_FALSE(PAL_ItemCanUseInBattle(91));  // 十里香
    EXPECT_FALSE(PAL_ItemCanUseInBattle(90));  // 驱魔香
    EXPECT_FALSE(PAL_ItemCanUseInBattle(151)); // 引路蜂
    EXPECT_FALSE(PAL_ItemCanUseInBattle(263)); // 风灵珠
    EXPECT_FALSE(PAL_ItemCanUseInBattle(270)); // 紫金葫芦
    EXPECT_FALSE(PAL_ItemCanUseInBattle(150)); // 金蚕王
    EXPECT_TRUE(PAL_ItemCanUseInBattle(278));  // 毒龙胆
    EXPECT_TRUE(PAL_ItemCanUseInBattle(595));  // 真元符
    EXPECT_TRUE(PAL_ItemCanUseInBattle(86));   // 酒
    EXPECT_TRUE(PAL_ItemCanUseInBattle(99));   // 止血草
}

TEST(ItemRedesign, StoreStageGatingAntiExploitStealsAndDrops)
{
    GlobalsGuard guard(TRUE);

    // Prepare 21 mock stores and seed vanilla exploit items (150 in Store 18, 64 in Store 20, 103/109/98 in Store 14)
    STORE rgStores[21];
    memset(rgStores, 0, sizeof(rgStores));
    rgStores[14].rgwItems[0] = 103;
    rgStores[14].rgwItems[1] = 109;
    rgStores[14].rgwItems[2] = 98;
    rgStores[18].rgwItems[0] = 150; // 金蚕王
    rgStores[20].rgwItems[0] = 64;  // 净衣符
    gpGlobals->g.lprgStore = rgStores;
    gpGlobals->g.nStore    = 21;

    PAL_ItemApplyRedesignData();

    auto storeHas = [&](int sIdx, WORD item) -> bool {
        for (int j = 0; j < MAX_STORE_ITEM; j++)
        {
            if (rgStores[sIdx].rgwItems[j] == item) return true;
        }
        return false;
    };

    // Global ban across all shops Store[1..20]
    static const WORD c_rgBanned[] = { 150, 62, 145, 64, 149, 72, 73, 74, 112, 113, 114, 132 };
    for (int s = 1; s < 21; s++)
    {
        for (WORD banned : c_rgBanned)
        {
            EXPECT_FALSE(storeHas(s, banned)) << "Store " << s << " still stocks banned item " << banned;
        }
    }

    // Store[14] Stage 2 must not stock Stage 4 items
    EXPECT_FALSE(storeHas(14, 103));
    EXPECT_FALSE(storeHas(14, 109));
    EXPECT_FALSE(storeHas(14, 98));
    EXPECT_TRUE(storeHas(14, 91)); // 十里香

    // Before Trial Cave: Stage 3 Store[19]/[20]
    EXPECT_FALSE(PAL_ItemIsStage4Unlocked());
    EXPECT_FALSE(storeHas(19, 103));
    EXPECT_TRUE(storeHas(20, ITEM_ID_ZHENYUANFU));
    EXPECT_FALSE(storeHas(20, ITEM_ID_JINGANGFU_4));

    // Unlock Trial Cave (Five Poison Trial complete across all 5 halls) -> Stage 4 unlocks
    PAL_StorySetFlag(
        kStoryFlag_HallToadDone |
        kStoryFlag_HallSpiderDone |
        kStoryFlag_HallCentipedeDone |
        kStoryFlag_HallSnakeDone |
        kStoryFlag_HallScorpionDone);
    PAL_ItemRefreshStageStores();
    EXPECT_TRUE(PAL_ItemIsStage4Unlocked());
    EXPECT_TRUE(storeHas(19, 103));
    EXPECT_TRUE(storeHas(19, 109));
    EXPECT_TRUE(storeHas(20, ITEM_ID_JINGANGFU_4));

    // Verify all 22 high-difficulty perm-stat steal overrides + 524 cap + regular mob no-150 rule
    struct StealCheck { WORD enemyObj; WORD expectedItem; WORD expectedCount; };
    static const StealCheck c_rgChecks[] = {
        {509, 74, 1}, {507, 74, 1}, {484, 74, 1},
        {512, 73, 1}, {523, 73, 1},
        {532, 114, 1}, {440, 114, 1}, {438, 114, 1}, {511, 114, 1},
        {521, 112, 1}, {531, 112, 1}, {461, 112, 1},
        {413, 113, 1}, {429, 113, 1}, {536, 113, 1}, {528, 113, 1},
        {420, 132, 1}, {533, 132, 1}, {510, 132, 1},
        {444, 72, 1}, {437, 72, 1}, {522, 72, 1}, {524, 72, 2}
    };
    for (const auto &c : c_rgChecks)
    {
        ENEMY e;
        memset(&e, 0, sizeof(e));
        e.wLevel = 35;
        PAL_ItemApplyBattleEnemyOverride(c.enemyObj, &e);
        EXPECT_EQ(c.expectedItem, e.wStealItem) << "Enemy " << c.enemyObj;
        EXPECT_EQ(c.expectedCount, e.nStealItem) << "Enemy " << c.enemyObj;
    }

    // Regular mob trying to carry 金蚕王 [150] is stripped
    ENEMY mob;
    memset(&mob, 0, sizeof(mob));
    mob.wLevel = 30;
    mob.wStealItem = 150;
    mob.nStealItem = 1;
    PAL_ItemApplyBattleEnemyOverride(405, &mob);
    EXPECT_NE(150, mob.wStealItem);

    // Steal chance 40..60% for permanent stats & rare items
    gpGlobals->g.PlayerRoles.rgwDexterity[0] = 0;
    gpGlobals->g.PlayerRoles.rgwFleeRate[0]  = 0;
    EXPECT_EQ(40, PAL_ItemCalcStealChancePct(0, 114));
    gpGlobals->g.PlayerRoles.rgwDexterity[0] = 300;
    gpGlobals->g.PlayerRoles.rgwFleeRate[0]  = 300;
    EXPECT_EQ(60, PAL_ItemCalcStealChancePct(0, 114));

    // Drops: Ten-Li Slope preserved, 6 puppet beasts suppressed/replaced, standard/elite/boss drops
    EXPECT_FALSE(PAL_ItemShouldSuppressVanillaBattleEndScript(403)); // 蜜蜂 preserved
    EXPECT_TRUE(PAL_ItemShouldSuppressVanillaBattleEndScript(465));  // 金蟾 replaced
    EXPECT_TRUE(PAL_ItemShouldSuppressVanillaBattleEndScript(536));  // 土蜘蛛 replaced

    PAL_ItemBattleStart();
    PAL_ItemRecordKilledEnemy(403, 2, 50, TRUE, FALSE);   // Ten-Li Slope preserved -> skipped
    PAL_ItemRecordKilledEnemy(405, 10, 200, FALSE, FALSE); // Standard mob -> drops at roll=10
    PAL_ItemRecordKilledEnemy(465, 35, 2500, FALSE, FALSE);// Former puppet beast -> drops at roll=10
    PAL_ItemRecordKilledEnemy(438, 44, 4000, FALSE, FALSE);// High-HP regular/elite mob -> drops at roll=10, NOT 100% Boss rare
    WORD drops[8] = {0};
    INT nDrops = 0;
    PAL_ItemRollPostBattleDrops(drops, &nDrops, 8, 10);
    EXPECT_EQ(3, nDrops);
    for (int i = 0; i < nDrops; i++)
    {
        EXPECT_NE(0, drops[i]);
        EXPECT_NE(152, drops[i]); // Never drops 傀儡虫
    }

    // Regular high-HP mob (even 4000 HP) must NOT force 100% Boss rare drop at roll=99
    PAL_ItemBattleStart();
    PAL_ItemRecordKilledEnemy(438, 44, 4000, FALSE, FALSE);
    nDrops = 0;
    PAL_ItemRollPostBattleDrops(drops, &nDrops, 8, 99);
    EXPECT_EQ(0, nDrops);

    // Unified Boss flag guarantees 100% Boss rare drop at roll=99
    PAL_ItemBattleStart();
    PAL_ItemRecordKilledEnemy(438, 44, 4000, FALSE, TRUE);
    nDrops = 0;
    PAL_ItemRollPostBattleDrops(drops, &nDrops, 8, 99);
    EXPECT_EQ(1, nDrops);

    // Lowered elite threshold (Lv >= 20 && HP >= 700) drops at roll < 35
    PAL_ItemBattleStart();
    PAL_ItemRecordKilledEnemy(444, 24, 750, FALSE, FALSE);
    nDrops = 0;
    PAL_ItemRollPostBattleDrops(drops, &nDrops, 8, 34);
    EXPECT_EQ(1, nDrops);

    // Dungeon junk chest upgrade in late-game maps vs early-game passthrough
    {
        BOOL prevWin95 = gConfig.fIsWIN95;
        gConfig.fIsWIN95 = FALSE;

        EVENTOBJECT evs[1];
        SCRIPTENTRY scrs[3];
        memset(evs, 0, sizeof(evs));
        memset(scrs, 0, sizeof(scrs));
        evs[0].sState         = 1;
        evs[0].wTriggerScript = 1;
        evs[0].nSpriteFrames  = 2;
        scrs[1].wOperation     = 0x001F;
        scrs[1].rgwOperand[0]  = 99; // Stage 1 止血草
        scrs[1].rgwOperand[1]  = 1;
        scrs[2].wOperation     = 0x0000;
        gpGlobals->g.lprgEventObject = evs;
        gpGlobals->g.nEventObject    = 1;
        gpGlobals->g.lprgScriptEntry = scrs;
        gpGlobals->g.nScriptEntry    = 3;

        WORD wNext = 999;
        EXPECT_FALSE(PAL_ItemTryUpgradeDungeonJunkChest(1, 1, &wNext));   // Early map untouched
        EXPECT_TRUE(PAL_ItemTryUpgradeDungeonJunkChest(185, 1, &wNext)); // Stage 3 map upgrades 99 -> 101
        EXPECT_EQ(0u, wNext);
        EXPECT_EQ(0u, evs[0].wTriggerScript);
        EXPECT_GE(PAL_GetItemAmount(101), 1);

        gpGlobals->g.lprgEventObject = nullptr;
        gpGlobals->g.nEventObject    = 0;
        gpGlobals->g.lprgScriptEntry = nullptr;
        gpGlobals->g.nScriptEntry    = 0;
        gConfig.fIsWIN95 = prevWin95;
    }

    // Eating 银杏子 [74] / 玉菩提 [73] when equipment + base > 999 must never shave base stats
    PAL_EquipApplyRedesignData();
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][0] = 223; // +150 MaxHP
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][1] = EQUIP_ID_MENGHUA_TIANSHE; // +60 MaxMP
    gpGlobals->g.PlayerRoles.rgwMaxHP[0] = 950;
    gpGlobals->g.PlayerRoles.rgwMaxMP[1] = 950;
    PAL_EquipPostUpdateEquipments();
    EXPECT_EQ(1100, gpGlobals->g.PlayerRoles.rgwMaxHP[0]);
    EXPECT_EQ(1010, gpGlobals->g.PlayerRoles.rgwMaxMP[1]);

    BOOL fPermOk = FALSE;
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(74, 0, &fPermOk));
    EXPECT_TRUE(fPermOk);
    EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(73, 1, &fPermOk));
    EXPECT_TRUE(fPermOk);
    EXPECT_EQ(1105, gpGlobals->g.PlayerRoles.rgwMaxHP[0]);
    EXPECT_EQ(1015, gpGlobals->g.PlayerRoles.rgwMaxMP[1]);

    PAL_EquipStripMaxHPMPForSave();
    EXPECT_EQ(955, gpGlobals->g.PlayerRoles.rgwMaxHP[0]);
    EXPECT_EQ(955, gpGlobals->g.PlayerRoles.rgwMaxMP[1]);
    PAL_EquipRestoreMaxHPMPAfterSave();

    // Folk poison remedies: [84] 大蒜 & [85] 黑狗血
    {
        OBJECT rgObj[MAX_OBJECTS];
        memset(rgObj, 0, sizeof(rgObj));
        memcpy(rgObj, gpGlobals->g.rgObject, sizeof(rgObj));
        rgObj[1].poison.wPoisonLevel = 1;
        gpGlobals->g.rgObject[1].poison.wPoisonLevel = 1;

        BOOL fOk = FALSE, fConsumed = FALSE;
        // Out of battle when NOT poisoned: fails and does not consume
        EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(84, 0, &fOk));
        EXPECT_FALSE(fOk);
        EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(85, 0, &fOk));
        EXPECT_FALSE(fOk);

        // Out of battle when poisoned: cures level-1 poison
        gpGlobals->rgPoisonStatus[0][0].wPoisonID = 1;
        EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(84, 0, &fOk));
        EXPECT_TRUE(fOk);
        EXPECT_EQ(0u, gpGlobals->rgPoisonStatus[0][0].wPoisonID);

        gpGlobals->rgPoisonStatus[0][0].wPoisonID = 1;
        EXPECT_TRUE(PAL_ItemTryUseOutOfBattle(85, 0, &fOk));
        EXPECT_TRUE(fOk);
        EXPECT_EQ(0u, gpGlobals->rgPoisonStatus[0][0].wPoisonID);

        // In battle: cures level-1 poison and grants 2-turn +35 poison ward
        PAL_ItemBattleStart();
        gpGlobals->rgPoisonStatus[0][0].wPoisonID = 1;
        EXPECT_TRUE(PAL_ItemTryUseInBattle(84, 0, 0, &fConsumed));
        EXPECT_TRUE(fConsumed);
        EXPECT_EQ(0u, gpGlobals->rgPoisonStatus[0][0].wPoisonID);
        EXPECT_EQ(35u, PAL_ItemGetPoisonWardBonus(0));
        EXPECT_TRUE(PAL_ItemIsImmuneToPoison(0, 1));

        PAL_ItemBattleStart();
        gpGlobals->rgPoisonStatus[0][1].wPoisonID = 1;
        EXPECT_TRUE(PAL_ItemTryUseInBattle(85, 0, 1, &fConsumed));
        EXPECT_TRUE(fConsumed);
        EXPECT_EQ(0u, gpGlobals->rgPoisonStatus[0][1].wPoisonID);
        EXPECT_EQ(35u, PAL_ItemGetPoisonWardBonus(1));
        EXPECT_TRUE(PAL_ItemIsImmuneToPoison(1, 1));
    }
}
