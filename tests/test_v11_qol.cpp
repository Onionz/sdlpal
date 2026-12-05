#include <gtest/gtest.h>
#include <cstring>

extern "C" {
#include "main.h"
#include "battle.h"
#include "equipredesign.h"
#include "itemredesign.h"
#include "skillredesign.h"
#include "itemmenu.h"
#include "magicmenu.h"
}

namespace {

struct QoLGlobalsGuard
{
    GLOBALVARS savedGlobals;
    BATTLE     savedBattle;
    BOOL       savedSkillRedesign;
    BOOL       savedStoryRedesign;

    QoLGlobalsGuard()
    {
        savedGlobals       = *gpGlobals;
        savedBattle        = g_Battle;
        savedSkillRedesign = gConfig.fEnableSkillRedesign;
        savedStoryRedesign = gConfig.fEnableStoryRedesign;

        memset(gpGlobals, 0, sizeof(GLOBALVARS));
        memset(&g_Battle, 0, sizeof(g_Battle));
        gConfig.fEnableSkillRedesign = TRUE;
        gConfig.fEnableStoryRedesign = TRUE;

        PAL_SkillRedesignReset();
        PAL_EquipResetRuntimeState();
        PAL_ItemResetRuntimeState();

        gpGlobals->wMaxPartyMemberIndex = 3;
        gpGlobals->rgParty[0].wPlayerRole = 0; // 逍遥
        gpGlobals->rgParty[1].wPlayerRole = 1; // 灵儿
        gpGlobals->rgParty[2].wPlayerRole = 2; // 月如
        gpGlobals->rgParty[3].wPlayerRole = 4; // 阿奴

        for (int r = 0; r < MAX_PLAYER_ROLES; r++)
        {
            gpGlobals->g.PlayerRoles.rgwLevel[r]          = 40;
            gpGlobals->g.PlayerRoles.rgwMaxHP[r]          = 800;
            gpGlobals->g.PlayerRoles.rgwHP[r]             = 800;
            gpGlobals->g.PlayerRoles.rgwMaxMP[r]          = 400;
            gpGlobals->g.PlayerRoles.rgwMP[r]             = 400;
            gpGlobals->g.PlayerRoles.rgwAttackStrength[r] = 160;
            gpGlobals->g.PlayerRoles.rgwMagicStrength[r]  = 180;
            gpGlobals->g.PlayerRoles.rgwDefense[r]        = 120;
            gpGlobals->g.PlayerRoles.rgwDexterity[r]      = 140;
            gpGlobals->g.PlayerRoles.rgwFleeRate[r]       = 110;
        }
        PAL_SkillUnlockXiaoyaoShushanBasics();
        PAL_SkillUnlockLingerSnake();
        g_SkillSave.wUltimateFlags |= (SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_ULT_TRIAL_CAVE);
    }

    ~QoLGlobalsGuard()
    {
        *gpGlobals = savedGlobals;
        g_Battle   = savedBattle;
        gConfig.fEnableSkillRedesign = savedSkillRedesign;
        gConfig.fEnableStoryRedesign = savedStoryRedesign;
        PAL_ItemResetRuntimeState();
        PAL_EquipResetRuntimeState();
        PAL_SkillRedesignReset();
    }
};

} // namespace

TEST(QoL_v11, EquipCalcPreviewDeltaHandlesDualSlotsStatsAndLv36)
{
    QoLGlobalsGuard guard;
    PAL_EquipApplyRedesignData();

    // Mark two weapons for Yueru: 186 (单剑, Atk +122 Mag +55) and 180 (长鞭, Atk +118 Mag +66)
    gpGlobals->g.rgObject[186].item.wFlags = kItemFlagEquipable | kItemFlagEquipableByPlayerRole_First;
    gpGlobals->g.rgObject[180].item.wFlags = kItemFlagEquipable | (kItemFlagEquipableByPlayerRole_First << 2);
    gpGlobals->g.rgObject[EQUIP_ID_NUWA_SHUANGJIAN].item.wFlags = kItemFlagEquipable;

    // Equip Yueru with 180 (whip) in mainhand
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][2] = 180;
    PAL_EquipPostUpdateEquipments();

    // Previewing 186 (sword) for Yueru targets offhand slot (1) without touching whip
    EQUIPDELTAPREVIEW pv;
    EXPECT_TRUE(PAL_EquipCalcPreviewDelta(186, 2, &pv));
    EXPECT_TRUE(pv.fCanEquip);
    EXPECT_EQ(1, pv.iTargetSlot);
    EXPECT_EQ(0u, pv.wReplacedItem);
    EXPECT_GT(pv.rgsStatDelta[0], 0); // Attack bonus of 186

    // Previewing 女娲双剑 [584] for Xiaoyao (0) fails (dual-sword is Ling'er exclusive)
    EXPECT_FALSE(PAL_EquipCalcPreviewDelta(EQUIP_ID_NUWA_SHUANGJIAN, 0, &pv));
    EXPECT_FALSE(PAL_EquipCalcPreviewDelta(EQUIP_ID_NUWA_SHUANGJIAN, 2, &pv));

    // Previewing 女娲双剑 [584] for Ling'er (1) at Lv20 fails Lv36 gate but fRoleMatches is TRUE
    gpGlobals->g.PlayerRoles.rgwLevel[1] = 20;
    EXPECT_TRUE(PAL_EquipCalcPreviewDelta(EQUIP_ID_NUWA_SHUANGJIAN, 1, &pv));
    EXPECT_FALSE(pv.fCanEquip);
    EXPECT_TRUE(pv.fRoleMatches);
    EXPECT_EQ(36u, pv.wReqLevel);

    // At Lv40 Ling'er can equip it and sees positive Attack/HP/MP delta
    gpGlobals->g.PlayerRoles.rgwLevel[1] = 40;
    EXPECT_TRUE(PAL_EquipCalcPreviewDelta(EQUIP_ID_NUWA_SHUANGJIAN, 1, &pv));
    EXPECT_TRUE(pv.fCanEquip);
    EXPECT_GT(pv.rgsStatDelta[0], 0);
}

TEST(QoL_v11, SmartCastPriorityAvoidsDoubleHealReviveAndBansSpecialItems)
{
    QoLGlobalsGuard guard;
    PAL_SkillRedesignBattleStart();
    gpGlobals->fInBattle = TRUE;

    // Set up 2 alive enemies (1 weak-to-holy undead, 1 high-phys-res enemy)
    g_Battle.wMaxEnemyIndex = 1;
    g_Battle.rgEnemy[0].wObjectID = 420;
    g_Battle.rgEnemy[0].e.wHealth = 2000;
    g_Battle.rgEnemy[0].e.wLevel = 25;
    g_Battle.rgEnemy[0].e.wDefense = 40;
    g_Battle.rgEnemy[0].e.wPhysicalResistance = 1;
    g_Battle.rgEnemy[1].wObjectID = 421;
    g_Battle.rgEnemy[1].e.wHealth = 2000;
    g_Battle.rgEnemy[1].e.wLevel = 25;
    g_Battle.rgEnemy[1].e.wDefense = 40;
    g_Battle.rgEnemy[1].e.wPhysicalResistance = 100; // Immune to physical!

    // Give Xiaoyao a sword and SP
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][0] = 186;
    g_SkillBattle.wPlayerSP[0] = 100;
    g_SkillBattle.wPlayerSP[2] = 100;
    g_SkillBattle.wPlayerSP[4] = 100;

    // 1. Danger check when all healthy -> kSmartDangerNone
    LPCWSTR szReason = nullptr;
    EXPECT_EQ(kSmartDangerNone, PAL_SmartCastCheckDanger(&szReason));

    // 2. Down 1 ally (Yueru = party idx 2): Ling'er (idx 1) revives, A'nu (idx 3) does NOT double-revive!
    gpGlobals->g.PlayerRoles.rgwHP[2] = 0;
    EXPECT_EQ(kSmartDangerNone, PAL_SmartCastCheckDanger(&szReason));

    SMARTCASTROUNDSTATE state;
    PAL_SmartCastInitRoundState(&state);
    SMARTCASTACTION act1, act3;
    PAL_SmartCastPlanForPlayer(1, &state, &act1);
    EXPECT_EQ(kBattleActionMagic, act1.wActionType);
    EXPECT_EQ(PAL_SkillObjectIDFromID(kSkillLE_Revive), act1.wObjectID);
    EXPECT_EQ(2, act1.sTarget);

    PAL_SmartCastPlanForPlayer(3, &state, &act3);
    // A'nu must NOT waste her turn reviving Yueru again!
    EXPECT_FALSE(act3.wActionType == kBattleActionMagic &&
                 act3.wObjectID == PAL_SkillObjectIDFromID(kSkillAN_Revive));

    // 3. Hard ban: Smart Cast NEVER selects JiuShen, items, throw, or coop
    for (int p = 0; p <= 3; p++)
    {
        SMARTCASTACTION a;
        PAL_SmartCastPlanForPlayer((WORD)p, &state, &a);
        EXPECT_NE(kBattleActionUseItem, a.wActionType);
        EXPECT_NE(kBattleActionThrowItem, a.wActionType);
        EXPECT_NE(kBattleActionCoopMagic, a.wActionType);
        if (a.wActionType == kBattleActionMagic)
        {
            EXPECT_NE(PAL_SkillObjectIDFromID(kSkillXY_JiuShen), a.wObjectID);
        }
    }

    // 4. Danger checks:
    // (a) 2+ downed -> kSmartDangerMultiDown
    gpGlobals->g.PlayerRoles.rgwHP[4] = 0;
    EXPECT_EQ(kSmartDangerMultiDown, PAL_SmartCastCheckDanger(&szReason));
    EXPECT_NE(nullptr, szReason);

    // (b) 1 downed & all revivers out of MP -> kSmartDangerUnrevivableDown
    gpGlobals->g.PlayerRoles.rgwHP[4] = 800;
    gpGlobals->g.PlayerRoles.rgwMP[1] = 0;
    gpGlobals->g.PlayerRoles.rgwMP[4] = 0;
    EXPECT_EQ(kSmartDangerUnrevivableDown, PAL_SmartCastCheckDanger(&szReason));

    // (c) Critical HP (<=25%) & all healers out of MP -> kSmartDangerCriticalNoHeal
    gpGlobals->g.PlayerRoles.rgwHP[2] = 150;
    gpGlobals->g.PlayerRoles.rgwMP[0] = 0;
    gpGlobals->g.PlayerRoles.rgwMP[2] = 0;
    EXPECT_EQ(kSmartDangerCriticalNoHeal, PAL_SmartCastCheckDanger(&szReason));

    // 5. Low-HP single enemy finisher picks normal Attack to save SP/MP
    gpGlobals->g.PlayerRoles.rgwHP[2] = 800;
    gpGlobals->g.PlayerRoles.rgwMP[0] = 400;
    g_Battle.wMaxEnemyIndex = 0;
    g_Battle.rgEnemy[0].e.wHealth = 5;
    PAL_SmartCastInitRoundState(&state);
    SMARTCASTACTION act0;
    PAL_SmartCastPlanForPlayer(0, &state, &act0);
    EXPECT_EQ(kBattleActionAttack, act0.wActionType);
}

TEST(QoL_v11, InventoryAndMagicOutOfBattleCategoryFilters)
{
    QoLGlobalsGuard guard;
    PAL_ItemApplyRedesignData();
    PAL_EquipApplyRedesignData();

    // Inventory classification
    EXPECT_EQ(kInvCatSupply, PAL_ItemClassifyCategory(99, kItemFlagUsable | kItemFlagConsuming));
    EXPECT_EQ(kInvCatSupply, PAL_ItemClassifyCategory(84, kItemFlagUsable | kItemFlagConsuming));
    EXPECT_EQ(kInvCatThrow,  PAL_ItemClassifyCategory(157, kItemFlagThrowable | kItemFlagConsuming));
    EXPECT_EQ(kInvCatEquip,  PAL_ItemClassifyCategory(186, kItemFlagEquipable));
    EXPECT_EQ(kInvCatQuest,  PAL_ItemClassifyCategory(91, kItemFlagUsable | kItemFlagConsuming)); // 十里香
    EXPECT_EQ(kInvCatQuest,  PAL_ItemClassifyCategory(270, kItemFlagUsable)); // 紫金葫芦

    // Out-of-battle magic category filters
    // Filter 0 (Usable Outside) should list Xiaoyao's heals (e.g. 气疗术 / 冰心诀) and no attack spells
    PAL_MagicSelectionMenuInitWithFilter(0, FALSE, 0, 0);
    EXPECT_EQ(0, PAL_MagicMenuGetCurrentFilter());
    EXPECT_EQ(6, PAL_MagicMenuGetFilterCount(0));

    // Filter 1 (All) should have more skills than Filter 0
    PAL_MagicSelectionMenuInitWithFilter(0, FALSE, 0, 1);
    EXPECT_EQ(1, PAL_MagicMenuGetCurrentFilter());
}

TEST(QoL_v11, SmartCastAggressiveHealThresholdsAndAccuratePoisonCleanse)
{
    QoLGlobalsGuard guard;
    PAL_SkillRedesignBattleStart();
    gpGlobals->fInBattle = TRUE;

    g_Battle.wMaxEnemyIndex = 0;
    g_Battle.rgEnemy[0].wObjectID = 420;
    g_Battle.rgEnemy[0].e.wHealth = 2000;
    g_Battle.rgEnemy[0].e.wLevel = 25;
    g_Battle.rgEnemy[0].e.wDefense = 40;
    g_Battle.rgEnemy[0].e.wPhysicalResistance = 1;

    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][0] = 186;
    g_SkillBattle.wPlayerSP[0] = 100;
    g_SkillBattle.wPlayerSP[1] = 100;
    g_SkillBattle.wPlayerSP[2] = 100;
    g_SkillBattle.wPlayerSP[4] = 100;

    for (int r = 0; r < MAX_PLAYER_ROLES; r++)
    {
        gpGlobals->g.PlayerRoles.rgwMaxHP[r] = 999;
        gpGlobals->g.PlayerRoles.rgwHP[r]    = 999;
    }

    // Helper: pick two non-zero poison objects with level 2 and level 3
    const WORD wPoisonLv2Obj = 100;
    const WORD wPoisonLv3Obj = 101;
    gpGlobals->g.rgObject[wPoisonLv2Obj].poison.wPoisonLevel = 2;
    gpGlobals->g.rgObject[wPoisonLv3Obj].poison.wPoisonLevel = 3;

    // 1. 799/999 HP (lost 200 HP) + 2 allies at 500/999 HP (50%) -> NO heal! Everyone attacks/DPS!
    gpGlobals->g.PlayerRoles.rgwHP[0] = 799;
    gpGlobals->g.PlayerRoles.rgwHP[1] = 500;
    gpGlobals->g.PlayerRoles.rgwHP[2] = 500;

    SMARTCASTROUNDSTATE state;
    PAL_SmartCastInitRoundState(&state);
    for (int p = 0; p <= 3; p++)
    {
        SMARTCASTACTION act;
        PAL_SmartCastPlanForPlayer((WORD)p, &state, &act);
        bool fIsHeal = false;
        if (act.wActionType == kBattleActionMagic && PAL_SkillIsExtObjectID(act.wObjectID))
        {
            const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(act.wObjectID));
            if (def != nullptr && def->tier == kSkillTierHeal) fIsHeal = true;
        }
        EXPECT_FALSE(fIsHeal) << "Party member " << p << " healed too conservatively at 50-80% HP";
    }

    // 2. Poisoned (even Lv3) while healthy (799/999) -> NO heal/cleanse
    gpGlobals->g.PlayerRoles.rgwHP[0] = 799;
    gpGlobals->g.PlayerRoles.rgwHP[1] = 999;
    gpGlobals->g.PlayerRoles.rgwHP[2] = 999;
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = wPoisonLv3Obj;

    PAL_SmartCastInitRoundState(&state);
    for (int p = 0; p <= 3; p++)
    {
        SMARTCASTACTION act;
        PAL_SmartCastPlanForPlayer((WORD)p, &state, &act);
        bool fIsHeal = false;
        if (act.wActionType == kBattleActionMagic && PAL_SkillIsExtObjectID(act.wObjectID))
        {
            const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(act.wObjectID));
            if (def != nullptr && def->tier == kSkillTierHeal) fIsHeal = true;
        }
        EXPECT_FALSE(fIsHeal) << "Party member " << p << " cleansed poison too conservatively at 80% HP";
    }

    // 3. Low HP + poison (400/999, Lv2 poison): Xiaoyao (BingXinJue cannot cure poison!) must NOT use BingXinJue,
    //    while Ling'er (YuanLing) / Anu (LingXue) DOES cure poison!
    gpGlobals->g.PlayerRoles.rgwHP[0] = 400;
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = wPoisonLv2Obj;
    PAL_SmartCastInitRoundState(&state);
    SMARTCASTACTION actXY, actLE;
    PAL_SmartCastPlanForPlayer(0, &state, &actXY);
    EXPECT_FALSE(actXY.wActionType == kBattleActionMagic &&
                 actXY.wObjectID == PAL_SkillObjectIDFromID(kSkillXY_HealIceHeart));

    PAL_SmartCastPlanForPlayer(1, &state, &actLE);
    EXPECT_EQ(kBattleActionMagic, actLE.wActionType);
    EXPECT_EQ(PAL_SkillObjectIDFromID(kSkillLE_HealYuanling), actLE.wObjectID);
    EXPECT_EQ(0, actLE.sTarget);

    // 4. Single ally <= 25% (240/999) OR >= 2 allies <= 45% (440/999) triggers heal
    gpGlobals->rgPoisonStatus[0][0].wPoisonID = 0;
    gpGlobals->g.PlayerRoles.rgwHP[0] = 240;
    PAL_SmartCastInitRoundState(&state);
    PAL_SmartCastPlanForPlayer(1, &state, &actLE);
    EXPECT_EQ(kBattleActionMagic, actLE.wActionType);
    {
        const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(actLE.wObjectID));
        ASSERT_NE(nullptr, def);
        EXPECT_EQ(kSkillTierHeal, def->tier);
    }

    gpGlobals->g.PlayerRoles.rgwHP[0] = 440;
    gpGlobals->g.PlayerRoles.rgwHP[2] = 440;
    PAL_SmartCastInitRoundState(&state);
    PAL_SmartCastPlanForPlayer(1, &state, &actLE);
    EXPECT_EQ(kBattleActionMagic, actLE.wActionType);
    {
        const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(actLE.wObjectID));
        ASSERT_NE(nullptr, def);
        EXPECT_EQ(kSkillTierHeal, def->tier);
    }
}
