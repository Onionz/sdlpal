#include <gtest/gtest.h>
#include <cstring>
#include <cstdio>
#include <cwchar>

extern "C" {
    #include "main.h"
}

TEST(StoryRedesign, DefaultConfigOffPreservesVanillaBehavior) {
    // Verify EnableStoryRedesign defaults to FALSE when config loads defaults
    BOOL prev = gConfig.fEnableStoryRedesign;
    PAL_LoadConfig(FALSE);
    EXPECT_FALSE(PAL_StoryRedesignEnabled());
    gConfig.fEnableStoryRedesign = prev;
}

TEST(StoryRedesign, SidecarPersistenceAndUltimateFlagSync) {
    PAL_SkillRedesignReset();
    PAL_StoryRedesignReset();

    EXPECT_EQ(0u, g_SkillSave.wUltimateFlags);
    EXPECT_FALSE(PAL_StoryIsTrialCaveUnlocked());
    EXPECT_FALSE(PAL_StoryIsPrayRainUnlocked());

    PAL_StorySetFlag(kStoryFlag_ShushanUltUnlocked | kStoryFlag_LingerRecovered | kStoryFlag_DaliChiefVisited);
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags);
    EXPECT_TRUE(PAL_StoryIsTrialCaveUnlocked());
    EXPECT_FALSE(PAL_StoryIsPrayRainUnlocked());

    const char *szTmp = "test_story_sidecar.sty";
    ASSERT_TRUE(PAL_StoryRedesignSaveSidecarFile(szTmp));

    PAL_SkillRedesignReset();
    PAL_StoryRedesignReset();
    EXPECT_EQ(0u, g_StorySave.dwFlags);
    EXPECT_EQ(0u, g_SkillSave.wUltimateFlags);

    ASSERT_TRUE(PAL_StoryRedesignLoadSidecarFile(szTmp));
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_ShushanUltUnlocked));
    EXPECT_TRUE(PAL_StoryIsTrialCaveUnlocked());
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags);

    std::remove(szTmp);
}

TEST(StoryRedesign, FivePoisonHallsHumanMastersAndBeasts) {
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    gConfig.fEnableStoryRedesign = TRUE;

    for (int h = 0; h < kHallCount; h++) {
        const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)h);
        ASSERT_NE(nullptr, pDef);
        EXPECT_EQ(STORY_SCENE_TRIAL_FLOOR_1 + h, pDef->wSceneNum);
        EXPECT_EQ(h, PAL_StoryGetHallForScene(pDef->wSceneNum));
        EXPECT_GT(pDef->wMasterHP, 0u);
        EXPECT_GT(pDef->wBeastHP, 0u);
        // Critical constraint: Du Niangzi MUST remain human (never spider monster 498)
        EXPECT_NE(STORY_ENEMY_BLACK_SPIDER, pDef->wMasterObjectID);
    }

    // Verify Holy resistance alignment with story redesign:
    // Capital spider demon (玄蛛精) is Holy Weak (1.4x), while Five Poison human masters
    // (毒娘子, 金蟾鬼母) are Normal (1.0x).
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"玄蛛精"));
    EXPECT_EQ(kHolyNormal, PAL_SkillGetEnemyHolyTagByName(L"毒娘子"));
    EXPECT_EQ(kHolyNormal, PAL_SkillGetEnemyHolyTagByName(L"金蟾鬼母"));

    // Verify battle display name overrides for Spider Hall (Du Niangzi human + Giant Spider)
    g_StoryBattle.iActiveHall = kHallSpider;
    EXPECT_EQ(0, wcscmp(L"毒娘子", PAL_StoryRewriteWord(STORY_ENEMY_FOX_SORCERESS, L"狐狸精")));
    EXPECT_EQ(0, wcscmp(L"巨型毒蛛", PAL_StoryRewriteWord(STORY_ENEMY_EARTH_SPIDER, L"土蜘蛛")));
    g_StoryBattle.iActiveHall = -1;

    gConfig.fEnableStoryRedesign = prevStory;
}

TEST(StoryRedesign, FourHeroSetPartyFilterAndFlashbackSafety) {
    PAL_StoryRedesignReset();

    WORD op0, op1, op2, op3;
    INT cnt = 0;

    // Phase 1: Post-Lock Demon Tower (before Shenmulin A'nu joins) -> keep XY + YR (2 heroes)
    PAL_StorySetFlag(kStoryFlag_YueruSurvivedTower);
    op0 = 1; op1 = 0; op2 = 0;
    PAL_StoryFilterSetPartyOperands(STORY_SCENE_SHENMULIN, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(2, cnt);
    EXPECT_EQ(1u, op0);
    EXPECT_EQ(3u, op1);

    // Phase 2: Post-Shenmulin / Fire Qilin Cave (Ling'er still resting) -> XY + YR + AN (3 heroes)
    PAL_StorySetFlag(kStoryFlag_ShenmulinAnuMet);
    op0 = 1; op1 = 5; op2 = 0;
    PAL_StoryFilterSetPartyOperands(STORY_SCENE_QILIN_CAVE, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(3, cnt);
    EXPECT_EQ(1u, op0);
    EXPECT_EQ(3u, op1);
    EXPECT_EQ(5u, op2);

    // Phase 3: Post-Ling'er recovery -> upgrade vanilla 3-hero (2,1,5) to all 4 heroes (2,1,3,5)
    PAL_StorySetFlag(kStoryFlag_LingerRecovered);
    op0 = 2; op1 = 1; op2 = 5;
    PAL_StoryFilterSetPartyOperands(STORY_SCENE_DALI_TEMPLE_PRAY, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(4, cnt);
    EXPECT_EQ(2u, op0);
    EXPECT_EQ(1u, op1);
    EXPECT_EQ(3u, op2);
    EXPECT_EQ(5u, op3);

    // Negative controls: 10-years-ago 回魂仙夢 flashback & Wu Hou solo MUST NOT be altered!
    op0 = 1; op1 = 4; op2 = 0;
    PAL_StoryFilterSetPartyOperands(STORY_SCENE_FLASHBACK_FIRST, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(2, cnt);
    EXPECT_EQ(1u, op0);
    EXPECT_EQ(4u, op1);

    // Solo A'nu talking to mother (5,0,0) MUST NOT be altered!
    op0 = 5; op1 = 0; op2 = 0;
    PAL_StoryFilterSetPartyOperands(STORY_SCENE_DALI_CITY, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(1, cnt);
    EXPECT_EQ(5u, op0);
}

TEST(StoryRedesign, StrictTrialCaveAndPrayRainProgressionGates) {
    PAL_SkillRedesignReset();
    PAL_StoryRedesignReset();

    // Backup/restore global struct directly (gpGlobals is a const pointer)
    GLOBALVARS savedGlobals = *gpGlobals;
    SCRIPTENTRY mockScripts[8];
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    memset(mockScripts, 0, sizeof(mockScripts));
    gpGlobals->g.lprgScriptEntry = mockScripts;
    gpGlobals->g.nScriptEntry = 8;

    // 1. After Shenmulin & Fire Qilin Cave (Ling'er NOT yet recovered): Trial Cave MUST be locked!
    PAL_StorySetFlag(kStoryFlag_YueruSurvivedTower | kStoryFlag_ShenmulinAnuMet);
    EXPECT_FALSE(PAL_StoryIsTrialCaveUnlocked());
    WORD wEntry = 0x8832; // Enter Trial Cave outer->front valley
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x8832u, wEntry); // Consumed/blocked without advancing

    // 2. Ling'er recovers, but party has NOT visited White Miao Chief yet: STILL locked!
    PAL_StorySetFlag(kStoryFlag_LingerRecovered);
    EXPECT_FALSE(PAL_StoryIsTrialCaveUnlocked());
    wEntry = 0x8832;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

    // 3. Party visits White Miao Chief -> Trial Cave UNLOCKED, Pray-for-Rain STILL LOCKED!
    PAL_StorySetFlag(kStoryFlag_DaliChiefVisited);
    EXPECT_TRUE(PAL_StoryIsTrialCaveUnlocked());
    EXPECT_FALSE(PAL_StoryIsPrayRainUnlocked());

    wEntry = 0x8832;
    EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0)); // Allowed into Trial Cave!

    wEntry = 0x9492; // Pray-for-Rain start
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));  // Blocked before completing 5 halls!

    // 4. Toad Mountain old 五毒珠 AddItem (0x64C2) is strictly skipped!
    wEntry = 0x64C2;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x64C3u, wEntry);

    // 5. Shushan inheritance (0x6A63) sets Shushan ultimate flag (bit 0); tower-bottom snake unlock (bit 2) already active
    wEntry = 0x6A63;
    PAL_StoryOnScriptInstruction(&wEntry, 0);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_ShushanUltUnlocked));
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags);

    // 6. Complete all 5 Five Poison Halls on shallow floors 216..220 (headless auto-win)
    const WORD rgDownEntries[5] = { 0x883A, 0x884E, 0x8862, 0x88DE, 0x889E };
    for (int h = 0; h < 5; h++) {
        wEntry = rgDownEntries[h];
        EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0));
        if (h < 4) {
            EXPECT_FALSE(PAL_StoryIsPrayRainUnlocked());
        }
    }

    // All 5 halls complete -> Five Poison Bead granted & Pray-for-Rain UNLOCKED!
    EXPECT_TRUE(PAL_StoryIsFivePoisonTrialComplete());
    EXPECT_TRUE(PAL_StoryIsPrayRainUnlocked());
    EXPECT_GE(PAL_CountItem(STORY_ITEM_FIVE_POISON_BEAD), 1);

    // 7. Bottom Nuwa Ruins (Scene 213) statue triggers Ling'er + A'nu ultimate inheritance (bit 1)
    gpGlobals->wNumScene = STORY_SCENE_TRIAL_NUWA_RUINS;
    wEntry = 0x0E24;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_TrialCaveUltUnlocked));
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_ULT_TRIAL_CAVE | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags); // Shushan + Trial Cave + Tower Snake!

    // 8. Pray-for-Rain is now allowed!
    wEntry = 0x9492;
    EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_PrayRainStarted));

    // 9. Final Boss victory triggers 4-hero HE epilogue
    wEntry = 0x8C7A;
    PAL_StoryOnScriptInstruction(&wEntry, 0);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_HappyEndingDone));

    // 3. Trial Cave battlefield palette safety (6 = Front Valley, 58 = Cave Interior)
    gpGlobals->wNumScene = STORY_SCENE_TRIAL_FRONT_VALLEY;
    gpGlobals->wNumBattleField = 0x26;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(6u, gpGlobals->wNumBattleField);

    gpGlobals->wNumScene = STORY_SCENE_TRIAL_FLOOR_1;
    gpGlobals->wNumBattleField = 0x26;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(58u, gpGlobals->wNumBattleField);

    *gpGlobals = savedGlobals;
}

TEST(StoryRedesign, ToadMountainPureBattleAndFinalBossScaling) {
    PAL_StoryRedesignReset();

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));

    // 1. Toad Mountain: Team 36 [金蟾鬼母, 金蟾] -> stripped to pure [金蟾]
    gpGlobals->wNumScene = STORY_SCENE_TOAD_CAVE;
    memset(&g_Battle, 0, sizeof(g_Battle));
    g_Battle.rgEnemy[0].wObjectID = STORY_ENEMY_TOAD_MOTHER;
    g_Battle.rgEnemy[1].wObjectID = STORY_ENEMY_GIANT_TOAD;
    g_Battle.rgEnemy[1].e.wHealth = 2500;
    g_Battle.wMaxEnemyIndex = 1;

    PAL_StoryOnBattleSetup(STORY_TEAM_TOAD_MOTHER_AND_TOAD, TRUE);
    EXPECT_TRUE(g_StoryBattle.fToadMountainPure);
    EXPECT_EQ(0u, g_Battle.wMaxEnemyIndex);
    EXPECT_EQ(STORY_ENEMY_GIANT_TOAD, g_Battle.rgEnemy[0].wObjectID);

    // 2. Final Boss scaling for 4-hero party (HP clamped <= 32000, signed PAL1 Atk/Mag offset +25)
    memset(&g_Battle, 0, sizeof(g_Battle));
    g_Battle.rgEnemy[0].wObjectID = STORY_ENEMY_BAIYUE_MERGED;
    g_Battle.rgEnemy[0].e.wHealth = 26000;
    g_Battle.rgEnemy[0].e.wAttackStrength = 35;
    g_Battle.rgEnemy[0].e.wMagicStrength = 0;
    g_Battle.wMaxEnemyIndex = 0;

    PAL_StoryOnBattleSetup(STORY_TEAM_BAIYUE_DREAM_2, TRUE);
    EXPECT_TRUE(g_StoryBattle.fFinalBossScaled);
    EXPECT_EQ(32000u, g_Battle.rgEnemy[0].e.wHealth);
    EXPECT_EQ(60u, g_Battle.rgEnemy[0].e.wAttackStrength);
    EXPECT_EQ(25u, g_Battle.rgEnemy[0].e.wMagicStrength);

    // 3. Trial Cave battlefield palette safety (6 = Front Valley, 58 = Cave Interior)
    gpGlobals->wNumScene = STORY_SCENE_TRIAL_FRONT_VALLEY;
    gpGlobals->wNumBattleField = 0x26;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(6u, gpGlobals->wNumBattleField);

    gpGlobals->wNumScene = STORY_SCENE_TRIAL_FLOOR_1;
    gpGlobals->wNumBattleField = 0x26;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(58u, gpGlobals->wNumBattleField);

    *gpGlobals = savedGlobals;
}

TEST(StoryRedesign, MsgRewritesCoverSpiderGourdFortuneAndYiru) {
    BOOL prevWin95 = gConfig.fIsWIN95;

    // 1. PAL-DOS message rewrites
    gConfig.fIsWIN95 = FALSE;
    EXPECT_EQ(0, wcscmp(L"玄蛛精：", PAL_StoryRewriteMsg(6506, L"毒娘子：")));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(4847, L"得到灵葫咒"), L"紫金葫芦"));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(9816, L""), L"死劫"));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(7981, L""), L"月如姐姐"));

    // 2. Steam PAL98 (Win95) MSG_chs.txt rewrites
    gConfig.fIsWIN95 = TRUE;
    EXPECT_EQ(0, wcscmp(L"玄蛛精：", PAL_StoryRewriteMsg(8032, L"毒娘子：")));
    EXPECT_EQ(0, wcscmp(L"玄蛛精一死，相公的毒", PAL_StoryRewriteMsg(8118, L"毒娘子一死，相公的毒")));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(5790, L"得到灵葫咒"), L"紫金葫芦"));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(12979, L"收妖炼丹"), L"自动吸取"));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(2519, L""), L"死劫"));
    EXPECT_NE(nullptr, wcsstr(PAL_StoryRewriteMsg(10038, L""), L"月如姐姐"));

    gConfig.fIsWIN95 = prevWin95;
}

TEST(StoryRedesign, SteamPal98Win95FullFlowAndBattlefields) {
    BOOL prevWin95 = gConfig.fIsWIN95;
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    gConfig.fIsWIN95 = TRUE;
    gConfig.fEnableStoryRedesign = TRUE;

    PAL_SkillRedesignReset();
    PAL_StoryRedesignReset();

    GLOBALVARS savedGlobals = *gpGlobals;
    SCRIPTENTRY mockScripts[8];
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    memset(mockScripts, 0, sizeof(mockScripts));
    gpGlobals->g.lprgScriptEntry = mockScripts;
    gpGlobals->g.nScriptEntry = 8;

    // 1. Hall scenes shift to 217..221 in PAL98
    for (int h = 0; h < kHallCount; h++) {
        const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)h);
        ASSERT_NE(nullptr, pDef);
        EXPECT_EQ(STORY_WIN95_SCENE_TRIAL_FLOOR_1 + h, pDef->wSceneNum);
        EXPECT_EQ(h, PAL_StoryGetHallForScene(pDef->wSceneNum));
    }

    // 2. PAL98 Flashback range (247..277) must not be altered by SetParty filter
    PAL_StorySetFlag(kStoryFlag_LingerRecovered);
    WORD op0 = 1, op1 = 4, op2 = 0, op3 = 0;
    INT cnt = 0;
    PAL_StoryFilterSetPartyOperands(STORY_WIN95_SCENE_FLASHBACK_FIRST, &op0, &op1, &op2, &op3, &cnt);
    EXPECT_EQ(2, cnt);
    EXPECT_EQ(1u, op0);
    EXPECT_EQ(4u, op1);

    // 3. PAL98 Toad Mountain AddItem(262) & Purple Gourd AddMagic(384) skipped
    WORD wEntry = 0x538B;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x538Cu, wEntry);

    wEntry = 0x40EE;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x40EFu, wEntry);

    // 4. PAL98 Shenggu wake-up (0x6CFC -> 0x6D2E) & Yiru cancel 36 worms (0x6EC5 -> 0x6EE2)
    PAL_StoryRedesignReset();
    wEntry = 0x6CFC;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x6D2Eu, wEntry);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_YueruSurvivedTower));

    wEntry = 0x6EC5;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ(0x6EE2u, wEntry);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_LingerRecovered));
    EXPECT_FALSE(PAL_StoryIsTrialCaveUnlocked());

    // 5. PAL98 Trial Cave locked before Dali Chief visit
    wEntry = 0x77E2;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

    // Unlock Trial Cave via Dali Chief visit, keep Pray-for-Rain locked
    PAL_StorySetFlag(kStoryFlag_DaliChiefVisited);
    wEntry = 0x77E2;
    EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    wEntry = 0x7B46;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0)); // Blocked before 5 halls!

    // 6. PAL98 Shushan (0x58A4) + all 5 Trial Cave shallow floors (217..221)
    wEntry = 0x58A4;
    PAL_StoryOnScriptInstruction(&wEntry, 0);
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags);

    // Honor guard sentinel NPC (0xFFF5) handled cleanly
    wEntry = STORY_SCRIPT_HONOR_GUARD;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

    // On PAL98, stepping on a down-stair BEFORE defeating the visible Hall Master is blocked
    // (guides player to the visible Hall Master instead of air-triggering combat),
    // while talking to the visible Hall Master (0xFFF0..0xFFF4) runs the trial and opens the stairs!
    const WORD rgPal98Down[5] = { 0x77EA, 0x77FE, 0x7812, 0x788E, 0x784E };
    for (int h = 0; h < 5; h++) {
        wEntry = rgPal98Down[h];
        EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

        g_StoryBattle.iActiveHall = h;
        const FIVEPOISONHALLDEF *pDef = PAL_StoryGetHallDef((FIVEPOISONHALL)h);
        WORD wPick0 = PAL_StorySelectHallEnemyMagic(0, 0);
        EXPECT_TRUE(wPick0 == pDef->wMasterMagic1 || wPick0 == pDef->wMasterMagic2 || wPick0 == pDef->wMasterMagic3);
        WORD wPick1 = PAL_StorySelectHallEnemyMagic(1, 0);
        EXPECT_TRUE(wPick1 == pDef->wBeastMagic1 || wPick1 == pDef->wBeastMagic2);
        g_StoryBattle.iActiveHall = -1;

        wEntry = (WORD)(STORY_SCRIPT_HALL_BASE + h);
        EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

        wEntry = rgPal98Down[h];
        EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    }
    EXPECT_TRUE(PAL_StoryIsFivePoisonTrialComplete());
    EXPECT_TRUE(PAL_StoryIsPrayRainUnlocked());
    EXPECT_GE(PAL_CountItem(STORY_ITEM_FIVE_POISON_BEAD), 1);

    // 7. PAL98 Nuwa Ruins (Scene 214, statue 0x7B25) unlocks bit 1
    gpGlobals->wNumScene = STORY_WIN95_SCENE_TRIAL_NUWA_RUINS;
    wEntry = 0x7B25;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_EQ((WORD)(SKILL_FLAG_ULT_SHUSHAN | SKILL_FLAG_ULT_TRIAL_CAVE | SKILL_FLAG_LINGER_SNAKE_UNLOCK), g_SkillSave.wUltimateFlags);

    // 8. PAL98 Pray-for-Rain allowed & Final Boss HE (0x8B25)
    wEntry = 0x7B46;
    EXPECT_FALSE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_PrayRainStarted));

    wEntry = 0x8B25;
    PAL_StoryOnScriptInstruction(&wEntry, 0);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_HappyEndingDone));

    // 9. PAL98 Trial Cave battlefield palette safety (20 = Front Valley, 34 = Interior)
    gpGlobals->wNumScene = STORY_WIN95_SCENE_TRIAL_FRONT_VALLEY;
    gpGlobals->wNumBattleField = 6;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(20u, gpGlobals->wNumBattleField);

    gpGlobals->wNumScene = STORY_WIN95_SCENE_TRIAL_FLOOR_1;
    gpGlobals->wNumBattleField = 58;
    PAL_StoryOnBattleSetup(10, FALSE);
    EXPECT_EQ(34u, gpGlobals->wNumBattleField);

    *gpGlobals = savedGlobals;
    gConfig.fIsWIN95 = prevWin95;
    gConfig.fEnableStoryRedesign = prevStory;
}

TEST(StoryRedesign, AuditFixesSceneReadySnakeAndMsgFallback)
{
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL prevWin95 = gConfig.fIsWIN95;
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    BOOL prevSkill = gConfig.fEnableSkillRedesign;

    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gConfig.fIsWIN95             = TRUE;
    gConfig.fEnableStoryRedesign = TRUE;
    gConfig.fEnableSkillRedesign = TRUE;
    PAL_StoryRedesignReset();
    PAL_SkillRedesignReset();

    // 1. Dali Chief moved out of OnEnterScene (and exterior 203 never triggers Chief)
    PAL_StorySetFlag(kStoryFlag_LingerRecovered);
    PAL_StoryOnEnterScene(203);
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_DaliChiefVisited));
    PAL_StoryOnEnterScene(204);
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_DaliChiefVisited));

    // 2. Scene-scoped fallback text rewrite for non-hardcoded MSG IDs (e.g. WIN95 msg IDs)
    gpGlobals->wNumScene = STORY_WIN95_SCENE_SPIDER_FOREST;
    LPCWSTR szSpiderRewritten = PAL_StoryRewriteMsg(0, L"毒娘子真可怕");
    EXPECT_TRUE(wcsstr(szSpiderRewritten, L"玄蛛精") != NULL);
    EXPECT_EQ(NULL, wcsstr(szSpiderRewritten, L"毒娘子"));

    gpGlobals->wNumScene = STORY_WIN95_SCENE_TOAD_CAVE;
    LPCWSTR szToadRewritten = PAL_StoryRewriteMsg(0, L"金蟾鬼母在此");
    EXPECT_TRUE(wcsstr(szToadRewritten, L"巨型毒蛤") != NULL);
    EXPECT_EQ(NULL, wcsstr(szToadRewritten, L"金蟾鬼母"));

    // 3. Dedicated Ling'er Snake awakening story flag
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_LingerSnakeAwakened));
    PAL_StorySetFlag(kStoryFlag_LingerSnakeAwakened);
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_LingerSnakeAwakened));

    *gpGlobals = savedGlobals;
    gConfig.fIsWIN95             = prevWin95;
    gConfig.fEnableStoryRedesign = prevStory;
    gConfig.fEnableSkillRedesign = prevSkill;
    PAL_StoryRedesignReset();
}

TEST(StoryRedesign, CustomNpcPortraitOverworldAndBattleAssets) {
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    BYTE faceBuf[PAL_RLEBUFSIZE];

    // 1. Negative control: disabled flag rejects all custom story asset loads
    gConfig.fEnableStoryRedesign = FALSE;
    EXPECT_EQ(0, PAL_StoryLoadCustomFace(STORY_FACE_BAIZUWENG, faceBuf, sizeof(faceBuf)));
    EXPECT_EQ(0, PAL_StoryLoadCustomFace(STORY_FACE_BILINPOPO, faceBuf, sizeof(faceBuf)));
    EXPECT_EQ(0, PAL_StoryLoadCustomFace(STORY_FACE_XUANZHUJING, faceBuf, sizeof(faceBuf)));
    EXPECT_EQ(NULL, PAL_StoryLoadCustomOverworldSprite(STORY_SPR_BAIZUWENG));
    EXPECT_EQ(NULL, PAL_StoryLoadCustomOverworldSprite(STORY_SPR_BILINPOPO));
    EXPECT_EQ(NULL, PAL_StoryLoadHallMasterBattleSprite(kHallCentipede, NULL, NULL));
    EXPECT_EQ(NULL, PAL_StoryLoadHallMasterBattleSprite(kHallSnake, NULL, NULL));
    EXPECT_EQ(NULL, PAL_StoryLoadHallMasterBattleSprite(kHallSpider, NULL, NULL));

    // 2. Positive check: custom PNGs load and encode valid PAL RLE faces, 1-frame overworlds, 3-frame battle sprites
    gConfig.fEnableStoryRedesign = TRUE;

    const WORD rgFaces[3] = { STORY_FACE_BAIZUWENG, STORY_FACE_BILINPOPO, STORY_FACE_XUANZHUJING };
    for (int i = 0; i < 3; i++) {
        memset(faceBuf, 0, sizeof(faceBuf));
        INT nBytes = PAL_StoryLoadCustomFace(rgFaces[i], faceBuf, sizeof(faceBuf));
        EXPECT_GT(nBytes, 4);
        INT w = (INT)PAL_RLEGetWidth((LPCBITMAPRLE)faceBuf);
        INT h = (INT)PAL_RLEGetHeight((LPCBITMAPRLE)faceBuf);
        EXPECT_GT(w, 0);
        EXPECT_LE(w, 80);
        EXPECT_GT(h, 0);
        EXPECT_LE(h, 96);

        // Guard against opaque background box regression on all custom portraits:
        // RLE stream must contain transparent skip tokens (0x80 bit set).
        BOOL hasTransparentSkip = FALSE;
        INT  off = 4, decoded = 0, total = w * h;
        while (decoded < total) {
            BYTE tok = faceBuf[off++];
            if (tok & 0x80) {
                hasTransparentSkip = TRUE;
                decoded += (tok & 0x7F);
            } else {
                decoded += tok;
                off += tok;
            }
        }
        EXPECT_EQ(total, decoded);
        EXPECT_TRUE(hasTransparentSkip) << "Opaque background detected on custom face " << rgFaces[i];
    }

    // Scene-scoped FACE_DUNIANGZI override: Black Spider Forest uses 玄蛛精 face; Trial Cave leaves vanilla 毒娘子 intact
    if (gpGlobals != NULL) {
        WORD prevScene = gpGlobals->wNumScene;
        gpGlobals->wNumScene = 139;
        memset(faceBuf, 0, sizeof(faceBuf));
        EXPECT_GT(PAL_StoryLoadCustomFace(53 /* FACE_DUNIANGZI */, faceBuf, sizeof(faceBuf)), 4);
        gpGlobals->wNumScene = 213;
        EXPECT_EQ(0, PAL_StoryLoadCustomFace(53 /* FACE_DUNIANGZI */, faceBuf, sizeof(faceBuf)));
        gpGlobals->wNumScene = prevScene;
    }

    const WORD rgSprs[2] = { STORY_SPR_BAIZUWENG, STORY_SPR_BILINPOPO };
    for (int i = 0; i < 2; i++) {
        LPSPRITE spr = PAL_StoryLoadCustomOverworldSprite(rgSprs[i]);
        ASSERT_NE((LPSPRITE)NULL, spr);
        EXPECT_EQ(1, PAL_SpriteGetNumFrames(spr));
        LPCBITMAPRLE frame0 = PAL_SpriteGetFrame(spr, 0);
        ASSERT_NE((LPCBITMAPRLE)NULL, frame0);
        EXPECT_GT((INT)PAL_RLEGetWidth(frame0), 0);
        EXPECT_LE((INT)PAL_RLEGetWidth(frame0), 44);
        EXPECT_GT((INT)PAL_RLEGetHeight(frame0), 0);
        EXPECT_LE((INT)PAL_RLEGetHeight(frame0), 60);
        free(spr);
    }

    const FIVEPOISONHALL rgHalls[3] = { kHallCentipede, kHallSnake, kHallSpider };
    for (int i = 0; i < 3; i++) {
        ENEMY enemyData;
        memset(&enemyData, 0, sizeof(enemyData));
        INT iColorShift = 4;
        LPSPRITE spr = PAL_StoryLoadHallMasterBattleSprite(rgHalls[i], &enemyData, &iColorShift);
        ASSERT_NE((LPSPRITE)NULL, spr);
        EXPECT_EQ(3, PAL_SpriteGetNumFrames(spr));
        EXPECT_EQ(1, enemyData.wIdleFrames);
        EXPECT_EQ(1, enemyData.wMagicFrames);
        EXPECT_EQ(1, enemyData.wAttackFrames);
        EXPECT_EQ(0, iColorShift);
        for (int f = 0; f < 3; f++) {
            LPCBITMAPRLE frame = PAL_SpriteGetFrame(spr, f);
            ASSERT_NE((LPCBITMAPRLE)NULL, frame);
            INT fw = (INT)PAL_RLEGetWidth(frame);
            INT fh = (INT)PAL_RLEGetHeight(frame);
            EXPECT_GT(fw, 0);
            EXPECT_LE(fw, 120);
            EXPECT_GT(fh, 0);
            EXPECT_LE(fh, 120);

            // Guard against 0xFF-as-opaque background rectangle regression:
            // decoded RLE stream must contain transparent skip tokens (0x80 bit set).
            BOOL hasTransparentSkip = FALSE;
            INT  off = 4, decoded = 0, total = fw * fh;
            while (decoded < total) {
                BYTE tok = frame[off++];
                if (tok & 0x80) {
                    hasTransparentSkip = TRUE;
                    decoded += (tok & 0x7F);
                } else {
                    decoded += tok;
                    off += tok;
                }
            }
            EXPECT_EQ(total, decoded);
            EXPECT_TRUE(hasTransparentSkip);
        }
        free(spr);
    }

    // Non-custom halls (e.g. 金蟾鬼母 uses vanilla battle sprite) stay NULL, falling back cleanly
    EXPECT_EQ(NULL, PAL_StoryLoadHallMasterBattleSprite(kHallToad, NULL, NULL));

    // Verify upgraded Hydra beast for 碧鳞婆婆 and non-盖罗娇 proxy for 毒娘子
    EXPECT_EQ((WORD)STORY_ENEMY_SNAKE_BEAST, PAL_StoryGetHallDef(kHallSnake)->wBeastObjectID);
    EXPECT_EQ((WORD)520, PAL_StoryGetHallDef(kHallSnake)->wBeastObjectID);
    EXPECT_EQ((WORD)STORY_ENEMY_FOX_SORCERESS, PAL_StoryGetHallDef(kHallSpider)->wMasterObjectID);
    EXPECT_EQ((WORD)469, PAL_StoryGetHallDef(kHallSpider)->wMasterObjectID);

    gConfig.fEnableStoryRedesign = prevStory;
}

TEST(StoryRedesign, NewRoleTestRoomSetupAndRepeatableDuels) {
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    BOOL prevWin95 = gConfig.fIsWIN95;
    EVENTOBJECT evs[10];
    WORD wEntry;

    memset(evs, 0, sizeof(evs));
    gpGlobals->g.lprgEventObject = evs;
    gpGlobals->g.nEventObject    = 10;
    gpGlobals->g.rgScene[1].wEventObjectIndex = 0;
    gpGlobals->g.rgScene[1].wScriptOnEnter    = 123;
    gpGlobals->g.rgScene[1].wScriptOnTeleport = 456;
    gpGlobals->g.rgScene[2].wEventObjectIndex = 10;

    gConfig.fEnableStoryRedesign = TRUE;
    gConfig.fIsWIN95             = TRUE;
    PAL_StoryRedesignReset();

    EXPECT_TRUE(PAL_StoryPopulateNewRoleTestRoom(2, 640, 320));
    EXPECT_EQ(0u, gpGlobals->g.rgScene[1].wScriptOnEnter);
    EXPECT_EQ(0u, gpGlobals->g.rgScene[1].wScriptOnTeleport);

    const WORD rgExpectedSprites[7] = {
        19, 27, STORY_SPR_BAIZUWENG, STORY_SPR_BILINPOPO, 26, 480, 443
    };
    const WORD rgExpectedScripts[7] = {
        (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallToad),
        (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallSpider),
        (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallCentipede),
        (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallSnake),
        (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallScorpion),
        STORY_SCRIPT_TEST_XUANZHUJING,
        STORY_SCRIPT_HONOR_GUARD
    };
    for (int i = 0; i < 7; i++) {
        EXPECT_EQ(rgExpectedSprites[i], evs[i].wSpriteNum);
        EXPECT_EQ(rgExpectedScripts[i], evs[i].wTriggerScript);
        EXPECT_GT(evs[i].sState, 0);
    }
    EXPECT_EQ((WORD)kDirSouth, evs[6].wDirection);
    for (int i = 7; i < 10; i++) {
        EXPECT_EQ(kObjStateHidden, evs[i].sState);
    }

    // Repeatable duel triggers execute cleanly without marking permanent hall/spider completion flags
    wEntry = (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallCentipede);
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_HallCentipedeDone));

    wEntry = (WORD)(STORY_SCRIPT_TEST_HALL_BASE + kHallSnake);
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_HallSnakeDone));

    wEntry = STORY_SCRIPT_TEST_XUANZHUJING;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_SpiderCleared));

    wEntry = STORY_SCRIPT_HONOR_GUARD;
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));

    // Forced 玄蛛精 mode activates rename outside Spider Forest scene
    gpGlobals->wNumScene = 2;
    g_StoryBattle.fForceCapitalSpider = TRUE;
    PAL_StoryOnBattleSetup(STORY_TEAM_CAPITAL_SPIDER, TRUE);
    EXPECT_TRUE(g_StoryBattle.fCapitalSpider);
    EXPECT_STREQ(L"玄蛛精", PAL_StoryRewriteWord(STORY_ENEMY_BLACK_SPIDER, L"黑蜘蛛精"));
    PAL_StoryOnBattleEnd(kBattleResultWon);
    EXPECT_FALSE(PAL_StoryHasFlag(kStoryFlag_SpiderCleared));

    *gpGlobals = savedGlobals;
    gConfig.fIsWIN95             = prevWin95;
    gConfig.fEnableStoryRedesign = prevStory;
    PAL_StoryRedesignReset();
}

TEST(StoryRedesign, TrueHappyEndingTakeoverAndNegativeControl) {
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL prevStory = gConfig.fEnableStoryRedesign;
    BOOL prevWin95 = gConfig.fIsWIN95;

    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gConfig.fEnableStoryRedesign = FALSE;
    PAL_StoryRedesignReset();
    EXPECT_FALSE(PAL_StoryShouldUseHappyEnding());

    gConfig.fEnableStoryRedesign = TRUE;
    gConfig.fIsWIN95 = TRUE;
    PAL_StoryRedesignReset();
    EXPECT_TRUE(PAL_StoryShouldUseHappyEnding());

    SCRIPTENTRY scrs[4];
    memset(scrs, 0, sizeof(scrs));
    // Simulate final ending script block starting at index 1 (0x8B25 in Win95, or test via matching entry)
    // Use PAL98 Win95 wScrFinalEnding[0] = 0x8B25 with an oversized nScriptEntry or verify index advancement:
    // Here we check that when *pwScriptEntry < nScriptEntry, it advances to the 0x0000 terminator.
    gConfig.fIsWIN95 = FALSE;
    PAL_StoryRedesignReset();
    WORD wEntry = 0x8C7A; // PAL-DOS final ending entry
    EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
    EXPECT_TRUE(PAL_StoryHasFlag(kStoryFlag_HappyEndingDone));

    // Also verify script entry advancement to 0x0000 terminator when script array covers entry
    {
        static SCRIPTENTRY bigScr[0x8C7E];
        memset(bigScr, 0, sizeof(bigScr));
        bigScr[0x8C7A].wOperation = 0x008A; // vanilla tragedy ending op
        bigScr[0x8C7B].wOperation = 0x00A0;
        bigScr[0x8C7C].wOperation = 0x0000;
        gpGlobals->g.lprgScriptEntry = bigScr;
        gpGlobals->g.nScriptEntry = 0x8C7E;

        wEntry = 0x8C7A;
        EXPECT_TRUE(PAL_StoryOnScriptInstruction(&wEntry, 0));
        EXPECT_EQ(0x8C7Cu, wEntry);
        EXPECT_EQ(0x0000u, gpGlobals->g.lprgScriptEntry[wEntry].wOperation);

        gpGlobals->g.lprgScriptEntry = nullptr;
        gpGlobals->g.nScriptEntry = 0;
    }

    *gpGlobals = savedGlobals;
    gConfig.fEnableStoryRedesign = prevStory;
    gConfig.fIsWIN95 = prevWin95;
    PAL_StoryRedesignReset();
}
