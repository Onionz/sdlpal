#include <gtest/gtest.h>
#include <set>
#include <string>
#include <vector>
#include <cstring>

extern "C" {
#include "main.h"
#include "equipredesign.h"
#include "skillredesign.h"
}

TEST(EquipRedesign, CatalogCompletenessNamesAndNegativeControl)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    const INT nSpecs = PAL_EquipGetSpecCount();
    EXPECT_EQ(121, nSpecs); // 106 vanilla PAL98 + 15 brand-new items (580..594)

    auto calcLineWidthPx = [](const WCHAR *p, const WCHAR *end) -> int {
        int px = 0;
        for (; p < end; ++p)
        {
            px += (*p >= 0x100) ? 16 : 8;
        }
        return px;
    };

    std::set<WORD> seenIds;
    int nNewCount = 0;
    for (INT i = 0; i < nSpecs; i++)
    {
        const EQUIPSPEC *s = PAL_EquipGetSpecByIndex(i);
        ASSERT_NE(nullptr, s);
        EXPECT_TRUE(seenIds.insert(s->wItemID).second) << "Duplicate item ID: " << s->wItemID;
        EXPECT_LT(s->bBodyPart, MAX_PLAYER_EQUIPMENTS);
        EXPECT_NE(0u, s->bRoleMask);
        ASSERT_NE(nullptr, s->szDesc);
        EXPECT_GT(wcslen(s->szDesc), 0u);

        const WCHAR *sep = wcschr(s->szDesc, L'*');
        ASSERT_NE(nullptr, sep) << "Missing '*' separator in equip " << s->wItemID;
        EXPECT_EQ(nullptr, wcschr(sep + 1, L'*')) << "Extra '*' in equip " << s->wItemID;
        EXPECT_GT(sep - s->szDesc, 0) << "Empty intro in equip " << s->wItemID;
        EXPECT_GT(wcslen(sep + 1), 0u) << "Empty stats in equip " << s->wItemID;
        EXPECT_LE(calcLineWidthPx(s->szDesc, sep), 240) << "Intro too wide for equip " << s->wItemID;
        EXPECT_LE(calcLineWidthPx(sep + 1, sep + 1 + wcslen(sep + 1)), 240) << "Stats too wide for equip " << s->wItemID;

        if (s->wItemID >= EQUIP_ID_NEW_FIRST && s->wItemID <= EQUIP_ID_NEW_LAST)
        {
            nNewCount++;
            ASSERT_NE(nullptr, s->szDisplayName);
        }
    }
    EXPECT_EQ(EQUIP_NEW_COUNT, nNewCount);

    // Renamed vanilla items
    EXPECT_STREQ(L"短剑",     PAL_EquipRewriteWord(167, L"短刀"));
    EXPECT_STREQ(L"重铁剑",   PAL_EquipRewriteWord(169, L"大刀"));
    EXPECT_STREQ(L"红缨剑",   PAL_EquipRewriteWord(172, L"红缨刀"));
    EXPECT_STREQ(L"芙蓉双剑", PAL_EquipRewriteWord(176, L"芙蓉刀"));
    EXPECT_STREQ(L"柳月双剑", PAL_EquipRewriteWord(177, L"柳月刀"));
    EXPECT_STREQ(L"凤鸣剑",   PAL_EquipRewriteWord(180, L"凤鸣刀"));
    EXPECT_STREQ(L"锦绣衣",   PAL_EquipRewriteWord(214, L"罗汉袍"));
    EXPECT_STREQ(L"银鳞软甲", PAL_EquipRewriteWord(215, L"铁鳞甲"));
    EXPECT_STREQ(L"云纹鹤氅", PAL_EquipRewriteWord(230, L"菩提袈裟"));
    EXPECT_STREQ(L"青云履",   PAL_EquipRewriteWord(240, L"武僧靴"));
    EXPECT_STREQ(L"银铃履",   PAL_EquipRewriteWord(239, L"铁履"));
    // Preserved original names
    EXPECT_STREQ(L"藤甲",     PAL_EquipRewriteWord(209, L"藤甲"));
    EXPECT_STREQ(L"木鞋",     PAL_EquipRewriteWord(236, L"木鞋"));
    EXPECT_STREQ(L"念珠",     PAL_EquipRewriteWord(254, L"念珠"));
    EXPECT_STREQ(L"玉佛珠",   PAL_EquipRewriteWord(274, L"玉佛珠"));
    // Brand-new items 580..594
    EXPECT_STREQ(L"桃木杖",     PAL_EquipRewriteWord(EQUIP_ID_TAOMUZHANG, L""));
    EXPECT_STREQ(L"银丝软鞭",   PAL_EquipRewriteWord(EQUIP_ID_YINSI_RUANBIAN, L""));
    EXPECT_STREQ(L"赤练鞭",     PAL_EquipRewriteWord(EQUIP_ID_CHILIAN_BIAN, L""));
    EXPECT_STREQ(L"青龙碧血玉", PAL_EquipRewriteWord(EQUIP_ID_QINGLONG_BIXUEYU, L""));

    // Negative control: disabled redesign preserves original strings & returns NULL desc
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_STREQ(L"菩提袈裟", PAL_EquipRewriteWord(230, L"菩提袈裟"));
    EXPECT_STREQ(L"罗汉袍",   PAL_EquipRewriteWord(214, L"罗汉袍"));
    EXPECT_EQ(nullptr, PAL_EquipGetDesc(214));
    EXPECT_EQ(nullptr, PAL_EquipGetDesc(EQUIP_ID_TAOMUZHANG));

    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(EquipRedesign, RolePermissionsStageProgressionAndLv36Gates)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();

    // Test at Lv 35 (below Lv36 gate) and Lv 36 (at gate)
    for (int r = 0; r < MAX_PLAYER_ROLES; r++)
    {
        gpGlobals->g.PlayerRoles.rgwLevel[r] = 35;
    }

    // Lv35 blocked from all ultimate Lv36 gear (strictly 1 ultimate weapon per line + 5 ultimate accessories)
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(190, SKILL_ROLE_XIAOYAO));                // 太极剑
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(191, SKILL_ROLE_YUERU));                  // 无尘剑
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(EQUIP_ID_NUWA_SHUANGJIAN, SKILL_ROLE_LINGER)); // 女娲双剑
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(EQUIP_ID_BAIYU_LONGGUBIAN, SKILL_ROLE_YUERU)); // 白玉龙骨鞭
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(195, SKILL_ROLE_LINGER));                 // 天蛇杖
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(194, SKILL_ROLE_ANU));                    // 冥蛇杖
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(188, SKILL_ROLE_ANU));                    // 巫月神刀
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(269, SKILL_ROLE_XIAOYAO));                // 寿葫芦
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(258, SKILL_ROLE_XIAOYAO));                // 乾坤镜
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(260, SKILL_ROLE_LINGER));                 // 圣灵珠
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(261, SKILL_ROLE_XIAOYAO));                // 金罡珠
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(EQUIP_ID_QINGLONG_BIXUEYU, SKILL_ROLE_YUERU)); // 青龙碧血玉

    // Stage 1-3 gear, 玄冥宝刀, 五毒珠, 五灵珠 have NO Lv36 gate
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(187, SKILL_ROLE_ANU));                     // 玄冥宝刀 (Stage 3 late)
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(262, SKILL_ROLE_ANU));                     // 五毒珠
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(263, SKILL_ROLE_XIAOYAO));                 // 风灵珠
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(EQUIP_ID_TAOMUZHANG, SKILL_ROLE_LINGER));  // 桃木杖
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(EQUIP_ID_YINSI_RUANBIAN, SKILL_ROLE_YUERU)); // 银丝软鞭
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(EQUIP_ID_CHILIAN_BIAN, SKILL_ROLE_YUERU)); // 赤练鞭
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(209, SKILL_ROLE_ANU));                     // 藤甲 (A'nu Stage 3)
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(239, SKILL_ROLE_ANU));                     // 银铃履 (A'nu Stage 3)
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(235, SKILL_ROLE_ANU));                     // 草鞋 (A'nu barefoot lifted)

    // Strict role separation checks
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(173, SKILL_ROLE_LINGER));                 // 越女剑 blocks Ling'er
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(182, SKILL_ROLE_LINGER));                 // 玉女剑 blocks Ling'er
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(183, SKILL_ROLE_XIAOYAO));                 // 金童剑 Xiaoyao
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(183, SKILL_ROLE_YUERU));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(182, SKILL_ROLE_YUERU));                   // 玉女剑 Yueru
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(214, SKILL_ROLE_YUERU));                   // 锦绣衣 Yueru
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(214, SKILL_ROLE_XIAOYAO));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(230, SKILL_ROLE_XIAOYAO));                 // 云纹鹤氅 Xiaoyao
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(240, SKILL_ROLE_XIAOYAO));                 // 青云履 Xiaoyao
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(240, SKILL_ROLE_ANU));

    // At Lv 36, ultimate gear unlocks ONLY for its designated owner
    for (int r = 0; r < MAX_PLAYER_ROLES; r++)
    {
        gpGlobals->g.PlayerRoles.rgwLevel[r] = 36;
    }
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(190, SKILL_ROLE_XIAOYAO));
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(190, SKILL_ROLE_YUERU));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(191, SKILL_ROLE_YUERU));
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(191, SKILL_ROLE_XIAOYAO));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(194, SKILL_ROLE_ANU));                     // 冥蛇杖 A'nu only
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(194, SKILL_ROLE_LINGER));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(195, SKILL_ROLE_LINGER));                  // 天蛇杖 Ling'er
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(195, SKILL_ROLE_ANU));
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(188, SKILL_ROLE_ANU));                     // 巫月神刀
    EXPECT_TRUE(PAL_SkillCanRoleEquipItem(EQUIP_ID_QINGLONG_BIXUEYU, SKILL_ROLE_YUERU));
    EXPECT_FALSE(PAL_SkillCanRoleEquipItem(EQUIP_ID_QINGLONG_BIXUEYU, SKILL_ROLE_XIAOYAO));

    *gpGlobals = savedGlobals;
    PAL_EquipResetRuntimeState();
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(EquipRedesign, StatOverridesMaxHPMPSaveSafetyEquipSwapAndStores)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));

    STORE stores[18];
    memset(stores, 0, sizeof(stores));
    // Seed key vanilla misplaced & Store 17 Lv36 items to prove cleanup removes them!
    stores[2].rgwItems[0]  = 239; // 银铃履 (原铁履)
    stores[3].rgwItems[0]  = 209; // 藤甲
    stores[6].rgwItems[0]  = 209;
    stores[6].rgwItems[1]  = 239;
    stores[10].rgwItems[0] = 215; // 银鳞软甲 (原铁鳞甲)
    stores[10].rgwItems[1] = 178; // 青锋剑
    stores[16].rgwItems[0] = 161;
    stores[16].rgwItems[1] = 162;
    stores[16].rgwItems[2] = 179;
    stores[17].rgwItems[0] = 207; // 冲天冠 (Lv36)
    stores[17].rgwItems[1] = 219; // 鬼针胄
    stores[17].rgwItems[2] = 243; // 莲花靴 (Lv36)
    stores[17].rgwItems[3] = 245; // 龙鳞靴
    stores[17].rgwItems[4] = 232; // 凤纹披风 (Lv36)
    stores[17].rgwItems[5] = 258; // 乾坤镜 (Lv36)
    gpGlobals->g.lprgStore = stores;
    gpGlobals->g.nStore = 18;

    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();

    // 1. Store injection & cleanup checks across stages 1..3 (ZERO Lv36 gear in ANY shop!)
    auto storeHas = [&](int idx, WORD id) {
        for (int k = 0; k < MAX_STORE_ITEM; k++)
            if (stores[idx].rgwItems[k] == id) return true;
        return false;
    };
    EXPECT_FALSE(storeHas(2, 239));
    EXPECT_FALSE(storeHas(3, 209));
    EXPECT_TRUE(storeHas(3, EQUIP_ID_TAOMUZHANG));
    EXPECT_TRUE(storeHas(3, EQUIP_ID_SUSHA_PIJIAN));
    EXPECT_FALSE(storeHas(6, 209));
    EXPECT_FALSE(storeHas(6, 239));
    EXPECT_TRUE(storeHas(6, EQUIP_ID_LINGMUZHANG));
    EXPECT_TRUE(storeHas(6, 214));
    EXPECT_FALSE(storeHas(10, 215));
    EXPECT_TRUE(storeHas(10, EQUIP_ID_YINSI_RUANBIAN));
    EXPECT_TRUE(storeHas(10, EQUIP_ID_FEIYAN_PIFENG));
    EXPECT_TRUE(storeHas(13, 215));
    EXPECT_TRUE(storeHas(16, EQUIP_ID_CHILIAN_BIAN));
    EXPECT_TRUE(storeHas(16, EQUIP_ID_QINGLIAN_PISHA));
    EXPECT_TRUE(storeHas(16, 215));
    // Verify ZERO Lv36 ultimate items remain in ANY store (especially Store 17!)
    EXPECT_FALSE(storeHas(17, 207));
    EXPECT_FALSE(storeHas(17, 232));
    EXPECT_FALSE(storeHas(17, 243));
    EXPECT_FALSE(storeHas(17, 258));
    EXPECT_TRUE(storeHas(17, 219));
    EXPECT_TRUE(storeHas(17, 209));
    EXPECT_TRUE(storeHas(17, 239));
    for (int st = 0; st < 18; st++)
    {
        for (int k = 0; k < MAX_STORE_ITEM; k++)
        {
            WORD it = stores[st].rgwItems[k];
            const EQUIPSPEC *sp = PAL_EquipFindSpec(it);
            if (sp != nullptr)
            {
                EXPECT_LT(sp->bReqLevel, 36u) << "Store " << st << " must not sell Lv36 item " << it;
            }
        }
    }

    // 2. Equipping redesigned + brand-new items via PAL_EquipTryEquipItem & verifying stats + MaxHP/MaxMP
    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_XIAOYAO] = 36;
    gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO] = 500;
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO]    = 500;
    gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_XIAOYAO] = 200;
    gpGlobals->g.PlayerRoles.rgwMP[SKILL_ROLE_XIAOYAO]    = 200;

    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_LINGER] = 36;
    gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_LINGER] = 400;
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_LINGER]    = 400;
    gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_LINGER] = 300;
    gpGlobals->g.PlayerRoles.rgwMP[SKILL_ROLE_LINGER]    = 300;

    PAL_AddItemToInventory(223, 1); // 玄武战袍: Def+118, MaxHP+150, Water/Earth+25
    PAL_AddItemToInventory(263, 1); // 风灵珠: Wind+50, Dex+20
    PAL_AddItemToInventory(EQUIP_ID_MENGHUA_TIANSHE, 1); // 梦华天蛇冠: Def+48, Mag+62, MaxMP+60, Dex+24
    PAL_AddItemToInventory(EQUIP_ID_TAOMUZHANG, 1);      // 桃木杖: Atk+8, Mag+18, Def+6

    EXPECT_TRUE(PAL_EquipTryEquipItem(223, SKILL_ROLE_XIAOYAO));
    EXPECT_TRUE(PAL_EquipTryEquipItem(263, SKILL_ROLE_XIAOYAO));
    EXPECT_TRUE(PAL_EquipTryEquipItem(EQUIP_ID_MENGHUA_TIANSHE, SKILL_ROLE_LINGER));
    EXPECT_TRUE(PAL_EquipTryEquipItem(EQUIP_ID_TAOMUZHANG, SKILL_ROLE_LINGER));

    EXPECT_EQ(650u, gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO]); // 500 + 150
    EXPECT_EQ(118u, gpGlobals->rgEquipmentEffect[kBodyPartShoulder].rgwDefense[SKILL_ROLE_XIAOYAO]);
    EXPECT_EQ(141u, PAL_GetPlayerDefense(SKILL_ROLE_XIAOYAO));              // 118 + 20% barehand stance (+23)
    EXPECT_EQ(25u,  PAL_GetPlayerElementalResistance(SKILL_ROLE_XIAOYAO, 2)); // Water
    EXPECT_EQ(25u,  PAL_GetPlayerElementalResistance(SKILL_ROLE_XIAOYAO, 4)); // Earth
    EXPECT_EQ(50u,  PAL_GetPlayerElementalResistance(SKILL_ROLE_XIAOYAO, 0)); // Wind
    EXPECT_EQ(20u,  PAL_GetPlayerDexterity(SKILL_ROLE_XIAOYAO));

    EXPECT_EQ(360u, gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_LINGER]); // 300 + 60
    EXPECT_EQ(80u,  PAL_GetPlayerMagicStrength(SKILL_ROLE_LINGER));        // 62 + 18
    EXPECT_EQ(54u,  PAL_GetPlayerDefense(SKILL_ROLE_LINGER));              // 48 + 6

    // 3. Save-safe MaxHP/MaxMP strip & restore prevents double-counting across repeated updates
    PAL_UpdateEquipments();
    EXPECT_EQ(650u, gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO]);
    PAL_EquipStripMaxHPMPForSave();
    EXPECT_EQ(500u, gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO]);
    EXPECT_EQ(300u, gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_LINGER]);
    PAL_EquipRestoreMaxHPMPAfterSave();
    EXPECT_EQ(650u, gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO]);
    EXPECT_EQ(360u, gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_LINGER]);

    // 4. Unequipping restores base MaxHP and clamps current HP
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO] = 650;
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_XIAOYAO] = 0;
    PAL_UpdateEquipments();
    EXPECT_EQ(500u, gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO]);
    EXPECT_EQ(500u, gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO]);

    *gpGlobals = savedGlobals;
    PAL_EquipResetRuntimeState();
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(EquipRedesign, AllSpecialArmorAndAccessoryCombatMechanics)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();
    PAL_EquipBattleStart();

    gpGlobals->wMaxPartyMemberIndex = 2;
    gpGlobals->rgParty[0].wPlayerRole = SKILL_ROLE_XIAOYAO;
    gpGlobals->rgParty[1].wPlayerRole = SKILL_ROLE_YUERU;
    gpGlobals->rgParty[2].wPlayerRole = SKILL_ROLE_LINGER;

    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_XIAOYAO] = 36;
    gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_XIAOYAO] = 600;
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO]    = 600;
    gpGlobals->g.PlayerRoles.rgwMaxMP[SKILL_ROLE_XIAOYAO] = 300;
    gpGlobals->g.PlayerRoles.rgwMP[SKILL_ROLE_XIAOYAO]    = 100;

    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_YUERU] = 36;
    gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_YUERU] = 500;
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_YUERU]    = 50; // dying (< 100)

    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_LINGER] = 36;
    gpGlobals->g.PlayerRoles.rgwMaxHP[SKILL_ROLE_LINGER] = 450;
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_LINGER]    = 450;

    // 1. 夜行衣 [212]: +22% physical evasion
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_XIAOYAO] = 212;
    EXPECT_TRUE(PAL_EquipRollNightCloakEvade(SKILL_ROLE_XIAOYAO, 21));
    EXPECT_FALSE(PAL_EquipRollNightCloakEvade(SKILL_ROLE_XIAOYAO, 22));

    // 2. 鬼针胄 [219]: 25% melee physical thorns
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_XIAOYAO] = 219;
    EXPECT_EQ(50, PAL_EquipCalcGhostThornsDamage(SKILL_ROLE_XIAOYAO, 200));

    // 3. 护心镜 [228]: -25% on heavy hit (>=30% MaxHP) or low HP (<=50% MaxHP)
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_XIAOYAO] = 228;
    EXPECT_EQ(100, PAL_EquipApplyIncomingPhysMod(SKILL_ROLE_XIAOYAO, 100, 0, FALSE)); // light hit at full HP
    EXPECT_EQ(150, PAL_EquipApplyIncomingPhysMod(SKILL_ROLE_XIAOYAO, 200, 0, FALSE)); // heavy hit (200 >= 180)
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO] = 250; // <= 50%
    EXPECT_EQ(75,  PAL_EquipApplyIncomingPhysMod(SKILL_ROLE_XIAOYAO, 100, 0, FALSE));
    gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_XIAOYAO] = 600;
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_XIAOYAO] = 0;

    // 4. 珍珠 [252]: Sleep immune only
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_LINGER] = 252;
    EXPECT_TRUE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusSleep));
    EXPECT_FALSE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusConfused));

    // 5. 圣灵珠 [260]: Confuse & Silence immune
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_LINGER] = 260;
    EXPECT_TRUE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusConfused));
    EXPECT_TRUE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusSilence));
    EXPECT_FALSE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusSleep));

    // 6. 玉镯 [253]: +15% healing received
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_LINGER] = 253;
    EXPECT_EQ(230, PAL_EquipScaleHealReceived(SKILL_ROLE_LINGER, 200));

    // 7. 寿葫芦 [269]: 8% HP, 6% MP, 10 SP turn regen
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_XIAOYAO] = 269;
    INT gHP = 0, gMP = 0, gSP = 0;
    PAL_EquipCalcGourdTurnRegen(SKILL_ROLE_XIAOYAO, 600, 300, &gHP, &gMP, &gSP);
    EXPECT_EQ(48, gHP);
    EXPECT_EQ(18, gMP);
    EXPECT_EQ(10, gSP);

    // 8. 乾坤镜 [258]: 35% chance to reflect 40% single-target magic dmg
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_XIAOYAO] = 258;
    EXPECT_EQ(80, PAL_EquipCalcQiankunReflect(SKILL_ROLE_XIAOYAO, 200, 34));
    EXPECT_EQ(0,  PAL_EquipCalcQiankunReflect(SKILL_ROLE_XIAOYAO, 200, 35));

    // 9. 金罡珠 [261]: auto-cover dying ally & -35% damage
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_XIAOYAO] = 261;
    EXPECT_EQ(0, PAL_EquipFindJingangCoverPartyIndex(SKILL_ROLE_YUERU)); // party[0] is Xiaoyao
    EXPECT_EQ(130, PAL_EquipApplyIncomingPhysMod(SKILL_ROLE_XIAOYAO, 200, 0, TRUE));

    // 10. 青龙碧血玉 [594]: survive lethal hit at 1 HP once per battle
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartWear][SKILL_ROLE_YUERU] = EQUIP_ID_QINGLONG_BIXUEYU;
    INT iLethal = 999;
    EXPECT_TRUE(PAL_EquipTryQinglongSurvive(SKILL_ROLE_YUERU, 50, &iLethal));
    EXPECT_EQ(49, iLethal); // leaves 1 HP
    // Second lethal hit in same battle does NOT trigger
    iLethal = 999;
    EXPECT_FALSE(PAL_EquipTryQinglongSurvive(SKILL_ROLE_YUERU, 50, &iLethal));
    EXPECT_EQ(999, iLethal);
    // New battle resets the once-per-battle flag
    PAL_EquipBattleStart();
    iLethal = 999;
    EXPECT_TRUE(PAL_EquipTryQinglongSurvive(SKILL_ROLE_YUERU, 50, &iLethal));
    EXPECT_EQ(49, iLethal);

    // 11. Negative control when disabled
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_FALSE(PAL_EquipRollNightCloakEvade(SKILL_ROLE_XIAOYAO, 0));
    EXPECT_EQ(0, PAL_EquipCalcGhostThornsDamage(SKILL_ROLE_XIAOYAO, 200));
    EXPECT_FALSE(PAL_EquipIsImmuneToStatus(SKILL_ROLE_LINGER, kStatusConfused));
    EXPECT_EQ(200, PAL_EquipScaleHealReceived(SKILL_ROLE_LINGER, 200));
    EXPECT_EQ(-1, PAL_EquipFindJingangCoverPartyIndex(SKILL_ROLE_YUERU));

    *gpGlobals = savedGlobals;
    PAL_EquipResetRuntimeState();
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(EquipRedesign, InitialPartyGearAndDungeonChestOverrides)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    PAL_SkillRedesignReset();
    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();

    // 1. Canonical starting gear & offhand weapons on New Game
    PAL_EquipApplyInitialPartyGear();
    EXPECT_EQ(199u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_LINGER]);
    EXPECT_EQ(EQUIP_ID_SUSHA_PIJIAN, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartBody][SKILL_ROLE_LINGER]);
    EXPECT_EQ(236u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_LINGER]);
    EXPECT_EQ(EQUIP_ID_TAOMUZHANG, PAL_SkillGetOffhandWeapon(SKILL_ROLE_LINGER));

    EXPECT_EQ(197u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHead][SKILL_ROLE_YUERU]);
    EXPECT_EQ(214u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_YUERU]);
    EXPECT_EQ(163u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_YUERU]);
    EXPECT_EQ(173u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_YUERU));

    EXPECT_EQ(209u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][SKILL_ROLE_ANU]);
    EXPECT_EQ(179u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_ANU]);
    EXPECT_EQ(239u, gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartFeet][SKILL_ROLE_ANU]); // no longer barefoot!
    EXPECT_EQ(192u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_ANU));

    // 2. Exact dungeon chest overrides (without mutating shared vanilla scripts!)
    EXPECT_EQ(EQUIP_ID_JINFENG_YUNGUAN,  PAL_EquipFindChestOverride(185, 3031)); // S185 神木林木道人洞窟
    EXPECT_EQ(EQUIP_ID_BAIYU_LONGGUBIAN, PAL_EquipFindChestOverride(224, 3913)); // S224 试炼窟深层
    EXPECT_EQ(EQUIP_ID_LINGBO_SHENXUE,   PAL_EquipFindChestOverride(227, 3995)); // S227 试炼窟深层
    EXPECT_EQ(243u,                      PAL_EquipFindChestOverride(264, 4601)); // S264 女娲神殿 -> 莲花靴
    EXPECT_EQ(EQUIP_ID_XUANNV_NISHANG,   PAL_EquipFindChestOverride(287, 4848)); // S287 黑苗地道 -> 玄女霓裳
    EXPECT_EQ(100u,                      PAL_EquipFindChestOverride(6,   141));  // S6 misplaced 藤甲 cleanup
    EXPECT_EQ(0u,                        PAL_EquipFindChestOverride(185, 3037)); // untouched vanilla 乾坤镜

    // 3. Simulate opening S185 chest (evIdx0=3030 -> eventID=3031): grants item once & marks chest opened
    std::vector<EVENTOBJECT> evs(4900);
    memset(evs.data(), 0, evs.size() * sizeof(EVENTOBJECT));
    evs[3030].sState = 1;
    evs[3030].wTriggerScript = 37674;
    evs[3030].nSpriteFrames = 2;
    gpGlobals->g.lprgEventObject = evs.data();
    gpGlobals->g.nEventObject = (int)evs.size();

    WORD wNext = 999;
    EXPECT_TRUE(PAL_EquipTryHandleChestEvent(185, 3031, &wNext));
    EXPECT_EQ(0u, wNext);
    EXPECT_EQ(1, PAL_GetItemAmount(EQUIP_ID_JINFENG_YUNGUAN));
    EXPECT_EQ(0u, evs[3030].wTriggerScript);
    EXPECT_EQ(1u, evs[3030].wCurrentFrameNum);
    // Second trigger must not duplicate
    EXPECT_FALSE(PAL_EquipTryHandleChestEvent(185, 3031, &wNext));
    EXPECT_EQ(1, PAL_GetItemAmount(EQUIP_ID_JINFENG_YUNGUAN));

    // Negative control: disabled redesign ignores chest overrides
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_EQ(0u, PAL_EquipFindChestOverride(185, 3031));

    *gpGlobals = savedGlobals;
    PAL_EquipResetRuntimeState();
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(EquipRedesign, LevelUpPreservesHighStatsAndEquipBonus)
{
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gConfig.fEnableSkillRedesign = TRUE;
    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();

    gpGlobals->g.PlayerRoles.rgwLevel[0]          = 35;
    gpGlobals->g.PlayerRoles.rgwMaxHP[0]          = 950;
    gpGlobals->g.PlayerRoles.rgwHP[0]             = 950;
    gpGlobals->g.PlayerRoles.rgwMaxMP[0]          = 950;
    gpGlobals->g.PlayerRoles.rgwMP[0]             = 950;
    gpGlobals->g.PlayerRoles.rgwAttackStrength[0] = 1200;
    gpGlobals->g.PlayerRoles.rgwDefense[0]        = 1100;
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartShoulder][0] = 223; // +150 MaxHP
    PAL_EquipPostUpdateEquipments();
    EXPECT_EQ(1100u, gpGlobals->g.PlayerRoles.rgwMaxHP[0]);

    PAL_PlayerLevelUp(0, 1);
    EXPECT_GE(gpGlobals->g.PlayerRoles.rgwMaxHP[0], 1100u);
    EXPECT_GE(gpGlobals->g.PlayerRoles.rgwAttackStrength[0], 1200u);
    EXPECT_GE(gpGlobals->g.PlayerRoles.rgwDefense[0], 1100u);

    PAL_EquipStripMaxHPMPForSave();
    EXPECT_GE(gpGlobals->g.PlayerRoles.rgwMaxHP[0], 950u);
    PAL_EquipRestoreMaxHPMPAfterSave();

    *gpGlobals = savedGlobals;
    PAL_EquipResetRuntimeState();
    gConfig.fEnableSkillRedesign = fPrev;
}
