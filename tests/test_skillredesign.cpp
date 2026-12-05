#include <gtest/gtest.h>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <vector>

extern "C" {
    #include "main.h"
}

namespace {

static const WORD kNeutralRes[NUM_MAGIC_ELEMENTAL] = { 5, 5, 5, 5, 5 };
static const WORD kZeroElemRes[NUM_MAGIC_ELEMENTAL] = { 0, 0, 0, 0, 0 };
static const WORD kThunderWeakRes[NUM_MAGIC_ELEMENTAL] = { 5, 0, 5, 5, 5 };

} // namespace

TEST(SkillRedesign, EffectiveMainStatScalesDefenseAndDexterity) {
    EXPECT_EQ(300, PAL_SkillGetEffectiveMainStat(kSchoolSword, 300, 200, 100, 100));
    EXPECT_EQ(216, PAL_SkillGetEffectiveMainStat(kSchoolTalisman, 300, 200, 100, 100));
    EXPECT_EQ(160, PAL_SkillGetEffectiveMainStat(kSchoolQigong, 300, 200, 200, 100));
    EXPECT_EQ(208, PAL_SkillGetEffectiveMainStat(kSchoolThrow, 300, 200, 100, 200));
    EXPECT_EQ(224, PAL_SkillGetEffectiveMainStat(kSchoolLinMartial, 300, 200, 100, 100));
    EXPECT_EQ(396, PAL_SkillGetEffectiveMainStat(kSchoolMiaoBlade, 300, 200, 100, 100));
}

TEST(SkillRedesign, LiXiaoyaoThreeSchoolsMechanicsAndCaps) {
    PAL_SkillRedesignReset();
    SKILLDAMAGERESULT res;

    // 1. Sword: Magic increases defense penetration; higher magic deals more damage against high defense; 0-def stays >= 0
    SKILLDAMAGERESULT lowMag, highMag, zeroDef;
    PAL_SkillCalcAttackSkill(kSkillXY_SwordSingle, 20, 300, 50, 200, 150, 80, FALSE,
        350, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &lowMag);
    PAL_SkillCalcAttackSkill(kSkillXY_SwordSingle, 20, 300, 300, 200, 150, 80, FALSE,
        350, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &highMag);
    PAL_SkillCalcAttackSkill(kSkillXY_SwordSingle, 20, 300, 300, 200, 150, 80, FALSE,
        0, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &zeroDef);
    EXPECT_GT(highMag.iDamage, lowMag.iDamage);
    EXPECT_EQ(60 + 600 * 65 / 100, zeroDef.iDamage);

    // 2. Talisman (Holy): Luck raises Silence rate; Single capped at 50% (normal) / 18% (boss); All at 28% / 10%
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 49, &res);
    EXPECT_TRUE(res.fInflictSilence);

    SKILLDAMAGERESULT resCapNormal;
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 50, &resCapNormal);
    EXPECT_FALSE(resCapNormal.fInflictSilence);

    SKILLDAMAGERESULT resBossHit, resBossMiss;
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, TRUE, 17, &resBossHit);
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, TRUE, 18, &resBossMiss);
    EXPECT_TRUE(resBossHit.fInflictSilence);
    EXPECT_FALSE(resBossMiss.fInflictSilence);

    SKILLDAMAGERESULT resAllHit, resAllMiss;
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanAll, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 27, &resAllHit);
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanAll, 20, 200, 250, 200, 150, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 28, &resAllMiss);
    EXPECT_TRUE(resAllHit.fInflictSilence);
    EXPECT_FALSE(resAllMiss.fInflictSilence);

    // Holy 3-tier multipliers: Weak (1.4x) > Normal (1.0x) > Resist (0.6x)
    SKILLDAMAGERESULT holyWeak, holyNorm, holyRes;
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 80, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 99, &holyWeak);
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 80, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &holyNorm);
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 20, 200, 250, 200, 150, 80, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyResist, FALSE, 99, &holyRes);
    EXPECT_GT(holyWeak.iDamage, holyNorm.iDamage);
    EXPECT_GT(holyNorm.iDamage, holyRes.iDamage);

    // Early-game Talisman sanity check: stays comparable to Qigong/Sword (~45-75, not 100-120 spike)
    SKILLDAMAGERESULT earlyTal, earlyQigong;
    PAL_SkillCalcAttackSkill(kSkillXY_TalismanSingle, 5, 45, 48, 55, 45, 30, FALSE,
        45, 200, 200, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &earlyTal);
    PAL_SkillCalcAttackSkill(kSkillXY_QigongSingle, 5, 45, 48, 55, 45, 30, FALSE,
        45, 200, 200, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &earlyQigong);
    EXPECT_GE(earlyTal.iDamage, 45);
    EXPECT_LE(earlyTal.iDamage, 75);
    EXPECT_LE(earlyTal.iDamage, earlyQigong.iDamage);

    // 3. Qigong: Defense scales damage, Attack scales enemy Dex slow% (Normal cap 55%, Boss cap 25%)
    SKILLDAMAGERESULT qiNorm, qiBoss;
    PAL_SkillCalcAttackSkill(kSkillXY_QigongSingle, 20, 900, 100, 300, 150, 80, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &qiNorm);
    PAL_SkillCalcAttackSkill(kSkillXY_QigongSingle, 20, 900, 100, 300, 150, 80, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, TRUE, 0, &qiBoss);
    EXPECT_TRUE(qiNorm.fInflictSlow);
    EXPECT_EQ(55, qiNorm.iSlowPct);
    EXPECT_EQ(25, qiBoss.iSlowPct);
}

TEST(SkillRedesign, LinYueruThreeSchoolsMechanicsAndCaps) {
    PAL_SkillRedesignReset();
    SKILLDAMAGERESULT fullHP, lowHP, bossLowHP;

    // 1. Lin Martial: Magic scales damage; Dex scales low-HP execute (Normal cap 1.85x, Boss cap 1.35x)
    PAL_SkillCalcAttackSkill(kSkillYR_LinSingle, 20, 200, 300, 150, 250, 100, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &fullHP);
    PAL_SkillCalcAttackSkill(kSkillYR_LinSingle, 20, 200, 300, 150, 250, 100, FALSE,
        150, 100, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &lowHP);
    PAL_SkillCalcAttackSkill(kSkillYR_LinSingle, 20, 200, 300, 150, 250, 100, FALSE,
        150, 100, 1000, kNeutralRes, 0, 1, kHolyNormal, TRUE, 99, &bossLowHP);
    EXPECT_GT(lowHP.iDamage, bossLowHP.iDamage);
    EXPECT_GT(bossLowHP.iDamage, fullHP.iDamage);

    // 2. Whip: Attack scales damage; Dex gives dual-hit chance (basic cap 35%, ult guaranteed)
    SKILLDAMAGERESULT whipHit, whipMiss, whipUlt;
    PAL_SkillCalcAttackSkill(kSkillYR_WhipSingle, 15, 300, 100, 150, 500, 100, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 34, &whipHit);
    PAL_SkillCalcAttackSkill(kSkillYR_WhipSingle, 15, 300, 100, 150, 500, 100, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 35, &whipMiss);
    PAL_SkillCalcAttackSkill(kSkillYR_WhipUlt, 36, 300, 100, 150, 100, 100, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &whipUlt);
    EXPECT_EQ(2, whipHit.iDualHitCount);
    EXPECT_EQ(1, whipMiss.iDualHitCount);
    EXPECT_EQ(2, whipUlt.iDualHitCount);

    // 3. Throw: Dex scales damage, Luck raises crit rate (cap 60%) and crit mult (cap 1.80x)
    SKILLDAMAGERESULT thrCrit, thrNoCrit, thrUlt;
    PAL_SkillCalcAttackSkill(kSkillYR_ThrowSingle, 20, 150, 100, 150, 250, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 59, &thrCrit);
    PAL_SkillCalcAttackSkill(kSkillYR_ThrowSingle, 20, 150, 100, 150, 250, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 60, &thrNoCrit);
    PAL_SkillCalcAttackSkill(kSkillYR_ThrowUlt, 36, 150, 100, 150, 250, 50, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &thrUlt);
    EXPECT_TRUE(thrCrit.fCritical);
    EXPECT_FLOAT_EQ(1.80f, thrCrit.flCritMult);
    EXPECT_FALSE(thrNoCrit.fCritical);
    EXPECT_TRUE(thrUlt.fCritical);
}

TEST(SkillRedesign, ZhaoLingerAndAnuSchoolsAndCaps) {
    PAL_SkillRedesignReset();
    SKILLDAMAGERESULT res;

    // Ling'er Five Elements 1.0x baseline + 0-res weakness amplification
    SKILLDAMAGERESULT neutralThunder, weakThunder;
    PAL_SkillCalcAttackSkill(kSkillLE_ThunderSingle, 25, 150, 350, 200, 150, 50, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &neutralThunder);
    PAL_SkillCalcAttackSkill(kSkillLE_ThunderSingle, 25, 150, 350, 200, 150, 50, FALSE,
        150, 1000, 1000, kThunderWeakRes, 0, 1, kHolyNormal, FALSE, 0, &weakThunder);
    EXPECT_GT(weakThunder.iDamage, neutralThunder.iDamage * 2);

    // Ling'er Snake Physics always hits twice (lowered per-hit damage) + grants counter stance; Holy Bless grants shield scaled by Defense
    static const SKILLID rgSnakeSkills[5] = {
        kSkillLE_SnakeSingle, kSkillLE_SnakeSingleAdv, kSkillLE_SnakeAll,
        kSkillLE_SnakeAllAdv, kSkillLE_SnakeUlt
    };
    for (int s = 0; s < 5; s++) {
        SKILLDAMAGERESULT snakeRes;
        PAL_SkillCalcAttackSkill(rgSnakeSkills[s], 36, 300, 300, 250, 200, 40, FALSE,
            150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 99, &snakeRes);
        EXPECT_EQ(2, snakeRes.iDualHitCount) << "Snake skill " << rgSnakeSkills[s];
        EXPECT_TRUE(snakeRes.fGrantCounterStance);
        EXPECT_EQ(2, snakeRes.iCounterTurns);
    }
    SKILLDAMAGERESULT snakeSingleRes, swordSingleRes;
    PAL_SkillCalcAttackSkill(kSkillLE_SnakeSingle, 20, 300, 100, 250, 200, 40, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &snakeSingleRes);
    PAL_SkillCalcAttackSkill(kSkillXY_SwordSingle, 20, 300, 100, 250, 200, 40, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &swordSingleRes);
    EXPECT_LT(snakeSingleRes.iDamage, swordSingleRes.iDamage);
    EXPECT_EQ(1, swordSingleRes.iDualHitCount);
    EXPECT_EQ(1, neutralThunder.iDualHitCount);

    PAL_SkillCalcAttackSkill(kSkillLE_HolySingle, 20, 200, 300, 200, 150, 40, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyWeak, FALSE, 0, &res);
    EXPECT_EQ(115, res.iShieldGranted); // 25 + 200 * 0.45

    // Shield absorption
    PAL_SkillRedesignBattleStart();
    PAL_SkillGrantPlayerShield(SKILL_ROLE_LINGER, 100, 3);
    EXPECT_EQ(0, PAL_SkillAbsorbPlayerShield(SKILL_ROLE_LINGER, 60));
    EXPECT_EQ(40, g_SkillBattle.wPlayerShield[SKILL_ROLE_LINGER]);
    EXPECT_EQ(50, PAL_SkillAbsorbPlayerShield(SKILL_ROLE_LINGER, 90));
    EXPECT_EQ(0, g_SkillBattle.wPlayerShield[SKILL_ROLE_LINGER]);

    // A'nu Poison: pure Magic current HP% bonus (0-res 1.0x, 90%-res 0.1x, 100%-res 0x; capped for Normal & Boss)
    SKILLDAMAGERESULT poisNorm, poisBoss, pois90, poisImm;
    PAL_SkillCalcAttackSkill(kSkillAN_PoisonSingle, 25, 150, 300, 150, 200, 200, FALSE,
        150, 1000, 1000, kZeroElemRes, 0, 1, kHolyNormal, FALSE, 0, &poisNorm);
    PAL_SkillCalcAttackSkill(kSkillAN_PoisonSingle, 25, 150, 300, 150, 200, 200, FALSE,
        150, 30000, 30000, kZeroElemRes, 0, 1, kHolyNormal, TRUE, 0, &poisBoss);
    PAL_SkillCalcAttackSkill(kSkillAN_PoisonSingle, 25, 150, 300, 150, 200, 200, FALSE,
        150, 1000, 1000, kZeroElemRes, 9, 1, kHolyNormal, FALSE, 0, &pois90);
    PAL_SkillCalcAttackSkill(kSkillAN_PoisonSingle, 25, 150, 300, 150, 200, 200, FALSE,
        150, 1000, 1000, kZeroElemRes, 10, 1, kHolyNormal, FALSE, 0, &poisImm);
    EXPECT_EQ(85, poisNorm.iExtraPercentDamage);  // 4% + 300*0.015% = 8.5% of 1000
    EXPECT_EQ(150, poisBoss.iExtraPercentDamage); // capped at 150 on Boss
    EXPECT_EQ(9, pois90.iExtraPercentDamage);     // 10% of 85 = 9
    EXPECT_LT(pois90.iDamage, poisNorm.iDamage / 5);
    EXPECT_EQ(0, poisImm.iExtraPercentDamage);
    EXPECT_EQ(0, poisImm.iDamage);

    // A'nu Gu: Luck raises Confuse rate (Single: Normal 40%, Boss 10%; All: Normal 22%, Boss 8%)
    SKILLDAMAGERESULT guNormHit, guNormMiss, guBossHit, guBossMiss, guAllHit, guAllMiss;
    PAL_SkillCalcAttackSkill(kSkillAN_GuSingle, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 39, &guNormHit);
    PAL_SkillCalcAttackSkill(kSkillAN_GuSingle, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 40, &guNormMiss);
    PAL_SkillCalcAttackSkill(kSkillAN_GuSingle, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, TRUE, 9, &guBossHit);
    PAL_SkillCalcAttackSkill(kSkillAN_GuSingle, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, TRUE, 10, &guBossMiss);
    PAL_SkillCalcAttackSkill(kSkillAN_GuAll, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 21, &guAllHit);
    PAL_SkillCalcAttackSkill(kSkillAN_GuAll, 25, 150, 300, 150, 200, 500, FALSE,
        150, 1000, 1000, kNeutralRes, 0, 1, kHolyNormal, FALSE, 22, &guAllMiss);
    EXPECT_TRUE(guNormHit.fInflictConfuse);
    EXPECT_FALSE(guNormMiss.fInflictConfuse);
    EXPECT_TRUE(guBossHit.fInflictConfuse);
    EXPECT_FALSE(guBossMiss.fInflictConfuse);
    EXPECT_TRUE(guAllHit.fInflictConfuse);
    EXPECT_FALSE(guAllMiss.fInflictConfuse);

    // A'nu Miao Blade: Max HP% typeless bleed (normal 6% capped 200, Boss 1.8% capped 180)
    SKILLDAMAGERESULT bleedNorm, bleedBoss;
    PAL_SkillCalcAttackSkill(kSkillAN_BladeSingle, 25, 250, 150, 150, 300, 200, FALSE,
        150, 1000, 1200, kNeutralRes, 0, 1, kHolyNormal, FALSE, 0, &bleedNorm);
    PAL_SkillCalcAttackSkill(kSkillAN_BladeSingle, 25, 250, 150, 150, 300, 200, FALSE,
        150, 30000, 30000, kNeutralRes, 0, 1, kHolyNormal, TRUE, 0, &bleedBoss);
    EXPECT_TRUE(bleedNorm.fInflictBleed);
    EXPECT_EQ(72, bleedNorm.iBleedDmgPerTurn);
    EXPECT_TRUE(bleedBoss.fInflictBleed);
    EXPECT_EQ(180, bleedBoss.iBleedDmgPerTurn);
}

TEST(SkillRedesign, HealingSpecializationsAndNoLuckForLinger) {
    SKILLHEALRESULT hr;

    // Li Xiaoyao Qi Heal scales with Defense
    PAL_SkillCalcHealSkill(kSkillXY_HealQi, 100, 200, 100, 50, 100, 500, 0, &hr);
    EXPECT_EQ(230, hr.iHealAmount); // 50 + 200 * 0.9

    // Lin Yueru Emergency Heal scales with Dexterity and boosts x1.6 below 35% HP
    SKILLHEALRESULT yrHealthy, yrCritical;
    PAL_SkillCalcHealSkill(kSkillYR_HealEmergency, 100, 100, 200, 100, 300, 500, 0, &yrHealthy);
    PAL_SkillCalcHealSkill(kSkillYR_HealEmergency, 100, 100, 200, 100, 100, 500, 0, &yrCritical);
    EXPECT_EQ(330, yrHealthy.iHealAmount);
    EXPECT_EQ(528, yrCritical.iHealAmount);

    // Zhao Ling'er Yuanling: zero Luck crit, overflow converts into Holy Shield by Defense
    PAL_SkillCalcHealSkill(kSkillLE_HealYuanling, 300, 200, 100, 999, 450, 500, 0, &hr);
    EXPECT_FALSE(hr.fCritical);
    EXPECT_EQ(770, hr.iHealAmount); // 140 + 300 * 2.1
    EXPECT_GT(hr.iShieldAmount, 0);

    // A'nu Yuanling: exclusive Luck crit heal + random buff
    SKILLHEALRESULT anCrit, anNormal;
    PAL_SkillCalcHealSkill(kSkillAN_HealYuanling, 200, 100, 100, 200, 100, 600, 0, &anCrit);
    PAL_SkillCalcHealSkill(kSkillAN_HealYuanling, 200, 100, 100, 200, 100, 600, 99, &anNormal);
    EXPECT_TRUE(anCrit.fCritical);
    EXPECT_TRUE(anCrit.fGrantRandomBuff);
    EXPECT_FALSE(anNormal.fCritical);
    EXPECT_GT(anCrit.iHealAmount, anNormal.iHealAmount);
}

TEST(SkillRedesign, EvolutionThresholdsWeaponsHolyAndGourdAndSidecar) {
    PAL_SkillRedesignReset();

    // 0. Full 95-skill catalog 1:1 index integrity check + A'nu Poison/Gu thematic split
    for (int i = 0; i < kSkillCount; i++) {
        const SKILLDEF *d = PAL_SkillGetDef((SKILLID)i);
        ASSERT_NE(nullptr, d);
        EXPECT_EQ((SKILLID)i, d->id);
    }
    EXPECT_STREQ(L"瘴毒咒",   PAL_SkillGetDisplayName(kSkillAN_PoisonSingle, 99));
    EXPECT_STREQ(L"三尸咒",   PAL_SkillGetDisplayName(kSkillAN_PoisonSingleAdv, 99));
    EXPECT_STREQ(L"腐尸毒",   PAL_SkillGetDisplayName(kSkillAN_PoisonAll, 99));
    EXPECT_STREQ(L"万毒蚀天", PAL_SkillGetDisplayName(kSkillAN_PoisonAllAdv, 99));
    EXPECT_STREQ(L"毒神",     PAL_SkillGetDisplayName(kSkillAN_PoisonUlt, 99));
    EXPECT_STREQ(L"道尊",     PAL_SkillGetDisplayName(kSkillXY_TalismanUlt, 99));
    EXPECT_STREQ(L"玄女",     PAL_SkillGetDisplayName(kSkillYR_WhipUlt, 99));
    EXPECT_STREQ(L"女娲",     PAL_SkillGetDisplayName(kSkillLE_SnakeUlt, 99));
    EXPECT_STREQ(L"圣灵",     PAL_SkillGetDisplayName(kSkillLE_HolyUlt, 99));
    EXPECT_STREQ(L"苗祖",     PAL_SkillGetDisplayName(kSkillAN_BladeUlt, 99));
    EXPECT_STREQ(L"万蚁蚀象", PAL_SkillGetDisplayName(kSkillAN_GuSingle, 99));
    EXPECT_STREQ(L"赤练咒蛇", PAL_SkillGetDisplayName(kSkillAN_GuSingleAdv, 99));
    EXPECT_STREQ(L"御蜂术",   PAL_SkillGetDisplayName(kSkillAN_GuAll, 99));
    EXPECT_STREQ(L"百蛊噬灵", PAL_SkillGetDisplayName(kSkillAN_GuAllAdv, 99));
    EXPECT_STREQ(L"蛊神",     PAL_SkillGetDisplayName(kSkillAN_GuUlt, 99));

    // 1. Coexisting Basic / Adv / Ult skills + 3-tier proficiency gating
    // Thunder Spell (Basic) -> Tian Lei Po (Adv Single, needs Thunder Spell >= 10)
    // Thunder Storm (Basic All) -> Kuang Lei (Adv All, needs Thunder Storm >= 10)
    // Thunder God (Ult, needs BOTH Tian Lei Po >= 15 AND Kuang Lei >= 15)
    EXPECT_STREQ(L"雷咒",   PAL_SkillGetDisplayName(kSkillLE_ThunderSingle, 20));
    EXPECT_STREQ(L"天雷破", PAL_SkillGetDisplayName(kSkillLE_ThunderSingleAdv, 20));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_ThunderSingleAdv, 20));
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderSingleAdv));

    WCHAR szHint[96];
    szHint[0] = L'\0';
    PAL_SkillGetPrereqHint(kSkillLE_ThunderSingleAdv, szHint, 96);
    EXPECT_TRUE(wcsstr(szHint, L"雷咒") != NULL);

    const WORD wNeedAdv = PAL_SkillGetDef(kSkillLE_ThunderSingleAdv)->wPrereqProf;
    const WORD wNeedUlt = PAL_SkillGetDef(kSkillLE_ThunderUlt)->wPrereqProf;
    ASSERT_GT(wNeedAdv, 0u);
    ASSERT_GT(wNeedUlt, 0u);

    SKILLID unlockedId = kSkillCount;
    for (WORD i = 0; i + 1 < wNeedAdv; i++) {
        EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_ThunderSingle, 20, &unlockedId));
        EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderSingleAdv));
    }
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_ThunderSingle, 20, &unlockedId));
    EXPECT_EQ(kSkillLE_ThunderSingleAdv, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderSingleAdv));
    // Low-tier skill stays intact as "雷咒"
    EXPECT_STREQ(L"雷咒", PAL_SkillGetDisplayName(kSkillLE_ThunderSingle, 99));

    // Ultimate checks same-school Adv tier shared proficiency (wNeedUlt = 1500)
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_ThunderUlt, 36));
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderUlt));
    g_SkillSave.wProficiency[kSkillLE_ThunderSingleAdv] = (WORD)(wNeedUlt - 1);
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderUlt));
    unlockedId = kSkillCount;
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_ThunderAllAdv, 36, &unlockedId));
    EXPECT_EQ(kSkillLE_ThunderUlt, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderUlt));

    // 2. Ultimate unified level unlock at Lv36 (Xiaoyao Sword/Talisman require Broken Temple unlock first)
    PAL_SkillUnlockXiaoyaoShushanBasics();
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillXY_SwordUlt, 35));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_SwordUlt, 36));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillYR_ThrowUlt, 36));

    // 3. Weapon type detection (Single Sword vs Dual Sword vs Whip/Staff/Blade)
    EXPECT_EQ(kWeaponReqSword,     PAL_SkillDetectWeaponTypeByName(L"太极剑"));
    EXPECT_EQ(kWeaponReqSword,     PAL_SkillDetectWeaponTypeByName(L"越女剑"));
    EXPECT_EQ(kWeaponReqSword,     PAL_SkillDetectWeaponTypeByName(L"玉女剑"));
    EXPECT_EQ(kWeaponReqSword,     PAL_SkillDetectWeaponTypeByName(L"凤鸣刀"));
    EXPECT_EQ(kWeaponReqSword,     PAL_SkillDetectWeaponTypeByName(L"凤鸣剑"));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillDetectWeaponTypeByName(L"双龙剑"));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillDetectWeaponTypeByName(L"仙女剑"));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillDetectWeaponTypeByName(L"女娲双剑"));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillDetectWeaponTypeByName(L"芙蓉刀"));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillDetectWeaponTypeByName(L"柳月刀"));
    EXPECT_EQ(kWeaponReqWhip,      PAL_SkillDetectWeaponTypeByName(L"金蛇鞭"));
    EXPECT_EQ(kWeaponReqStaff,     PAL_SkillDetectWeaponTypeByName(L"天蛇杖"));
    EXPECT_EQ(kWeaponReqBlade,     PAL_SkillDetectWeaponTypeByName(L"巫月神刀"));
    EXPECT_EQ(kWeaponReqNone,      PAL_SkillDetectWeaponTypeByName(L""));

    // 4. Holy 3-tier classification
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"赤鬼王"));
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"镇狱明王"));
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"地魔兽"));
    EXPECT_EQ(kHolyResist, PAL_SkillGetEnemyHolyTagByName(L"金翅凤凰"));
    EXPECT_EQ(kHolyResist, PAL_SkillGetEnemyHolyTagByName(L"火麒麟"));
    EXPECT_EQ(kHolyNormal, PAL_SkillGetEnemyHolyTagByName(L"苗人兵"));

    // 5. 3D passive gourd values
    ENEMYGOURDVALUES gvPoison = PAL_SkillGetEnemyGourdValuesByName(L"赤血毒蝎", 10);
    EXPECT_EQ(5, gvPoison.bDu);
    EXPECT_EQ(0, gvPoison.bGu);

    ENEMYGOURDVALUES gvGu = PAL_SkillGetEnemyGourdValuesByName(L"金蚕蛊", 12);
    EXPECT_EQ(6, gvGu.bGu);

    ENEMYGOURDVALUES gvYao = PAL_SkillGetEnemyGourdValuesByName(L"黑僵尸", 8);
    EXPECT_EQ(4, gvYao.bYao);

    // 6. Test proficiency toggle helper (0 <-> 2000)
    PAL_SkillToggleTestProficiency();
    EXPECT_EQ(2000u, g_SkillSave.wProficiency[kSkillXY_SwordSingle]);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillXY_SwordUlt));
    PAL_SkillToggleTestProficiency();
    EXPECT_EQ(0u, g_SkillSave.wProficiency[kSkillXY_SwordSingle]);
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillXY_SwordUlt));

    // 7. v3 Sidecar save/load round-trip (95 skills + gourd + offhand)
    g_SkillSave.dwGourdYao = 123;
    g_SkillSave.dwGourdDu  = 45;
    g_SkillSave.dwGourdGu  = 67;
    g_SkillSave.wProficiency[kSkillLE_ThunderSingle] = 10;
    g_SkillSave.wProficiency[kSkillLE_ThunderSingleAdv] = 15;
    const char *szTmpPath = "test_skill_sidecar.skl";
    ASSERT_TRUE(PAL_SkillRedesignSaveSidecarFile(szTmpPath));

    PAL_SkillRedesignReset();
    EXPECT_EQ(0u, g_SkillSave.dwGourdYao);
    EXPECT_EQ(0u, g_SkillSave.wProficiency[kSkillLE_ThunderSingle]);

    ASSERT_TRUE(PAL_SkillRedesignLoadSidecarFile(szTmpPath));
    EXPECT_EQ(123u, g_SkillSave.dwGourdYao);
    EXPECT_EQ(45u,  g_SkillSave.dwGourdDu);
    EXPECT_EQ(67u,  g_SkillSave.dwGourdGu);
    EXPECT_EQ(10u,  g_SkillSave.wProficiency[kSkillLE_ThunderSingle]);
    EXPECT_EQ(15u,  g_SkillSave.wProficiency[kSkillLE_ThunderSingleAdv]);
    std::remove(szTmpPath);
}

TEST(SkillRedesign, V2ThreeTrackCostsDualWeaponAndAutoMengShe)
{
    PAL_SkillRedesignReset();

    // 1. Three-track resource cost classification
    EXPECT_EQ(kSkillCostSP,       PAL_SkillGetCostType(kSkillXY_SwordSingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillXY_TalismanSingle));
    EXPECT_EQ(kSkillCostShieldHP, PAL_SkillGetCostType(kSkillXY_QigongSingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillYR_LinSingle));
    EXPECT_EQ(kSkillCostSP,       PAL_SkillGetCostType(kSkillYR_WhipSingle));
    EXPECT_EQ(kSkillCostSP,       PAL_SkillGetCostType(kSkillYR_ThrowSingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillLE_WindSingle));
    EXPECT_EQ(kSkillCostSP,       PAL_SkillGetCostType(kSkillLE_SnakeSingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillLE_HolySingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillAN_PoisonSingle));
    EXPECT_EQ(kSkillCostMP,       PAL_SkillGetCostType(kSkillAN_GuSingle));
    EXPECT_EQ(kSkillCostSP,       PAL_SkillGetCostType(kSkillAN_BladeSingle));

    // 2. SP & Shield-HP cost amounts
    EXPECT_EQ(20u, PAL_SkillGetResourceCost(kSkillXY_SwordSingle, 10, 500));
    EXPECT_EQ(75u, PAL_SkillGetResourceCost(kSkillXY_SwordUlt, 36, 999));
    EXPECT_GE(PAL_SkillGetResourceCost(kSkillXY_QigongSingle, 10, 500), 25u);

    // 3. School weapon requirements (symmetric dual-weapon + universal)
    EXPECT_EQ(kWeaponReqSword,    PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_XIAOYAO, 0));
    EXPECT_EQ(kWeaponReqNone,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_XIAOYAO, 1));
    EXPECT_EQ(kWeaponReqBareHand, PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_XIAOYAO, 2));
    EXPECT_EQ(kWeaponReqNone,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_XIAOYAO, SKILL_SCHOOL_SLOT_SUPPORT));

    EXPECT_EQ(kWeaponReqSword,    PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_YUERU, 0));
    EXPECT_EQ(kWeaponReqWhip,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_YUERU, 1));
    EXPECT_EQ(kWeaponReqNone,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_YUERU, 2));

    EXPECT_EQ(kWeaponReqNone,      PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_LINGER, 0));
    EXPECT_EQ(kWeaponReqDualSword, PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_LINGER, 1));
    EXPECT_EQ(kWeaponReqStaff,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_LINGER, 2));

    EXPECT_EQ(kWeaponReqNone,     PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_ANU, 0));
    EXPECT_EQ(kWeaponReqStaff,    PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_ANU, 1));
    EXPECT_EQ(kWeaponReqBlade,    PAL_SkillGetSchoolWeaponReq(SKILL_ROLE_ANU, 2));

    // 4. Support skills moved to Support slot 3; standalone MengShe hidden
    EXPECT_EQ(SKILL_SCHOOL_SLOT_SUPPORT, PAL_SkillGetDef(kSkillXY_HealQi)->bSchoolSlot);
    EXPECT_EQ(SKILL_SCHOOL_SLOT_SUPPORT, PAL_SkillGetDef(kSkillYR_HealEmergency)->bSchoolSlot);
    EXPECT_EQ(SKILL_SCHOOL_SLOT_SUPPORT, PAL_SkillGetDef(kSkillLE_HealWuqi)->bSchoolSlot);
    EXPECT_EQ(SKILL_SCHOOL_SLOT_SUPPORT, PAL_SkillGetDef(kSkillAN_Revive)->bSchoolSlot);
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillLE_BuffMengShe, 99));

    // 5. SP clamping & Offhand sidecar v2 persistence
    PAL_SkillAddPlayerSP(SKILL_ROLE_XIAOYAO, 150);
    EXPECT_EQ((WORD)SKILL_MAX_SP, PAL_SkillGetPlayerSP(SKILL_ROLE_XIAOYAO));
    PAL_SkillAddPlayerSP(SKILL_ROLE_XIAOYAO, -35);
    EXPECT_EQ(65u, PAL_SkillGetPlayerSP(SKILL_ROLE_XIAOYAO));

    PAL_SkillSetOffhandWeapon(SKILL_ROLE_YUERU, 123);
    PAL_SkillSetOffhandWeapon(SKILL_ROLE_ANU,   234);
    const char *szTmpPath = "test_skill_sidecar_v2.skl";
    ASSERT_TRUE(PAL_SkillRedesignSaveSidecarFile(szTmpPath));
    PAL_SkillRedesignReset();
    EXPECT_EQ(0u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_YUERU));
    ASSERT_TRUE(PAL_SkillRedesignLoadSidecarFile(szTmpPath));
    EXPECT_EQ(123u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_YUERU));
    EXPECT_EQ(234u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_ANU));
    std::remove(szTmpPath);
}

TEST(SkillRedesign, SingleSwordVsDualSwordEquipRules) {
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    // Single swords: ONLY Xiaoyao and Yueru; Zhao Ling'er & A'nu are strictly blocked even if vanilla allowed
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"越女剑", SKILL_ROLE_LINGER, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"玉女剑", SKILL_ROLE_LINGER, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"太极剑", SKILL_ROLE_LINGER, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"木剑",   SKILL_ROLE_ANU,    TRUE));

    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"越女剑", SKILL_ROLE_YUERU,   TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"玉女剑", SKILL_ROLE_YUERU,   TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"太极剑", SKILL_ROLE_XIAOYAO, TRUE));
    // 无尘剑: Lin Yueru exclusive ultimate single sword (Xiaoyao/Ling'er/A'nu blocked)
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑",  SKILL_ROLE_YUERU,   FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑", SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑", SKILL_ROLE_LINGER,  TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑", SKILL_ROLE_ANU,     TRUE));
    // Mid/late-game single swords unlocked for Yueru
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"七星剑", SKILL_ROLE_YUERU,   FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"磐龙剑", SKILL_ROLE_YUERU,   FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"凤鸣刀", SKILL_ROLE_YUERU,   TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"凤鸣刀", SKILL_ROLE_LINGER, TRUE));

    // Dual swords: ONLY Zhao Ling'er
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"双龙剑", SKILL_ROLE_LINGER,  TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"仙女剑", SKILL_ROLE_LINGER,  TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"芙蓉刀", SKILL_ROLE_LINGER,  TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"女娲双剑", SKILL_ROLE_LINGER, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"双龙剑", SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"双龙剑", SKILL_ROLE_YUERU,   TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"双龙剑", SKILL_ROLE_ANU,     TRUE));

    // Negative control: when skill redesign is disabled, vanilla flags are strictly preserved
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"越女剑", SKILL_ROLE_LINGER,  TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑", SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"无尘剑", SKILL_ROLE_YUERU,  FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"七星剑", SKILL_ROLE_YUERU,  FALSE));

    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, XiaoyaoSingleWeaponAndLingerTowerSnakeUnlock) {
    PAL_SkillRedesignReset();

    // 1. Li Xiaoyao is strictly single-weapon; Yueru / Ling'er / A'nu have dual weapon slots
    EXPECT_FALSE(PAL_SkillRoleHasDualWeaponSlot(SKILL_ROLE_XIAOYAO));
    EXPECT_TRUE(PAL_SkillRoleHasDualWeaponSlot(SKILL_ROLE_YUERU));
    EXPECT_TRUE(PAL_SkillRoleHasDualWeaponSlot(SKILL_ROLE_LINGER));
    EXPECT_TRUE(PAL_SkillRoleHasDualWeaponSlot(SKILL_ROLE_ANU));

    PAL_SkillSetOffhandWeapon(SKILL_ROLE_XIAOYAO, 190);
    EXPECT_EQ(0u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_XIAOYAO));
    PAL_SkillSetOffhandWeapon(SKILL_ROLE_YUERU, 165);
    EXPECT_EQ(165u, PAL_SkillGetOffhandWeapon(SKILL_ROLE_YUERU));

    // 2. Before Lock Demon Tower bottom awakening:
    //    Dual-sword physical skills are usable in human form, but Snake transformation,
    //    Snake-form stat bonuses, and Ultimate "女娲" remain locked.
    EXPECT_FALSE(PAL_SkillIsLingerSnakeUnlocked());
    EXPECT_STREQ(L"双剑", PAL_SkillGetSchoolShortName(SKILL_ROLE_LINGER, 1));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeSingle, 1));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillLE_SnakeAll, 10));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeAll, 11));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeSingleAdv, 20));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeAllAdv, 28));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillLE_SnakeUlt, 99));

    // Attempting to enter Snake form before Tower awakening must be blocked
    PAL_SkillRedesignBattleStart();
    PAL_SkillSetLingerSnakeForm(TRUE);
    EXPECT_FALSE(PAL_SkillIsLingerSnakeForm());
    EXPECT_EQ(0u, PAL_SkillGetRoleExtraAttackBonus(SKILL_ROLE_LINGER, 200));
    EXPECT_EQ(0u, PAL_SkillGetRoleExtraDefenseBonus(SKILL_ROLE_LINGER, 200));
    EXPECT_EQ(0u, PAL_SkillGetRoleExtraDexterityBonus(SKILL_ROLE_LINGER, 200));

    // Five Elements & Holy Bless remain unlocked before tower
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_WindSingle, 1));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_HolySingle, 1));

    // 3. Unlocking at Lock Demon Tower bottom enables MengShe transform, bonuses, and Lv36 Ultimate
    PAL_SkillUnlockLingerSnake();
    EXPECT_TRUE(PAL_SkillIsLingerSnakeUnlocked());
    EXPECT_STREQ(L"梦蛇", PAL_SkillGetSchoolShortName(SKILL_ROLE_LINGER, 1));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeSingle, 20));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeAll, 20));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeSingleAdv, 20));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeAllAdv, 28));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_SnakeUlt, 36));
    EXPECT_EQ(1000u, PAL_SkillGetDef(kSkillLE_SnakeSingleAdv)->wPrereqProf);
    EXPECT_EQ(1000u, PAL_SkillGetDef(kSkillLE_SnakeAllAdv)->wPrereqProf);

    PAL_SkillSetLingerSnakeForm(TRUE);
    EXPECT_TRUE(PAL_SkillIsLingerSnakeForm());
    PAL_SkillSetLingerSnakeForm(FALSE);
    EXPECT_FALSE(PAL_SkillIsLingerSnakeForm());

    // 4. Persists through sidecar v3 round-trip
    const char *szTmpPath = "test_skill_tower_unlock.skl";
    ASSERT_TRUE(PAL_SkillRedesignSaveSidecarFile(szTmpPath));
    PAL_SkillRedesignReset();
    EXPECT_FALSE(PAL_SkillIsLingerSnakeUnlocked());
    ASSERT_TRUE(PAL_SkillRedesignLoadSidecarFile(szTmpPath));
    EXPECT_TRUE(PAL_SkillIsLingerSnakeUnlocked());
    std::remove(szTmpPath);
}

TEST(SkillRedesign, UltimateEquipLevelGateAndFivePoisonBead) {
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    // 1. Ultimate gear (including mid-game obtainable Shushan / Dali / Shenggu items) requires Lv 36
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"青龙碧血玉"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"太极剑"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"无尘剑"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"女娲双剑"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"天蛇杖"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"冥蛇杖"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"巫月神刀"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"冲天冠"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"玄女霓裳"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"玄武战袍"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"凌波神靴"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"金罡珠"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"圣灵珠"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"乾坤镜"));
    EXPECT_EQ(36u, PAL_SkillGetItemRequiredLevelByName(L"寿葫芦"));

    // Mid-game gear (including Stage 3 玄冥宝刀), Five Elemental Beads, and Five-Poison Bead have no Lv36 gate
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"玄冥宝刀"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"五毒珠"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"风灵珠"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"凤鸣剑"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"双龙剑"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"七星剑"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"木剑"));

    // 冥蛇杖 is A'nu exclusive ultimate staff
    EXPECT_TRUE(PAL_SkillCanRoleEquipWeaponByName(L"冥蛇杖", SKILL_ROLE_ANU, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipWeaponByName(L"冥蛇杖", SKILL_ROLE_LINGER, TRUE));

    // 2. Five-Poison Bead detection & +20% poison skill direct damage scaling
    EXPECT_TRUE(PAL_SkillIsItemFivePoisonBeadByName(L"五毒珠"));
    EXPECT_FALSE(PAL_SkillIsItemFivePoisonBeadByName(L"圣灵珠"));
    EXPECT_EQ(240, PAL_SkillApplyPoisonGearBonus(200, SKILL_FIVE_POISON_BEAD_DMG_PCT));
    EXPECT_EQ(200, PAL_SkillApplyPoisonGearBonus(200, 0));
    EXPECT_EQ(0,   PAL_SkillApplyPoisonGearBonus(0, SKILL_FIVE_POISON_BEAD_DMG_PCT));

    // 3. A'nu footwear permission (lift vanilla barefoot restriction + 4-hero exclusive boots)
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"草鞋",     SKILL_ROLE_ANU, FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"疾风靴",   SKILL_ROLE_ANU, FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"虎皮靴",   SKILL_ROLE_ANU, FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"龙鳞靴",   SKILL_ROLE_ANU, FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"魅影神靴", SKILL_ROLE_ANU, FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"魅影神靴", SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"银铃履",   SKILL_ROLE_ANU, FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"银铃履",  SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"步云靴",   SKILL_ROLE_ANU, FALSE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"步云靴",    SKILL_ROLE_XIAOYAO, TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"青云履",    SKILL_ROLE_XIAOYAO, FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"青云履",   SKILL_ROLE_ANU, TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"莲花靴",    SKILL_ROLE_LINGER, TRUE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"莲花靴",   SKILL_ROLE_YUERU, TRUE));
    EXPECT_TRUE(PAL_SkillCanRoleEquipFootwearByName(L"凌波神靴",  SKILL_ROLE_YUERU, FALSE));

    // 4. Negative control: when skill redesign is disabled, vanilla behavior is preserved
    gConfig.fEnableSkillRedesign = FALSE;
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"青龙碧血玉"));
    EXPECT_EQ(0u, PAL_SkillGetItemRequiredLevelByName(L"太极剑"));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"虎皮靴",   SKILL_ROLE_ANU, FALSE));
    EXPECT_FALSE(PAL_SkillCanRoleEquipFootwearByName(L"魅影神靴", SKILL_ROLE_ANU, FALSE));

    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, SmartWeaponSlotAndRoleAltStats) {
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;
    PAL_SkillRedesignReset();

    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));

    // Minimal equip scripts:
    // Script 1..2: Sword (+100 Atk, +20 Def)
    // Script 4..5: Whip (+60 Atk, +80 Dex)
    SCRIPTENTRY rgScripts[8];
    memset(rgScripts, 0, sizeof(rgScripts));
    rgScripts[1].wOperation = 0x0017; rgScripts[1].rgwOperand[1] = 0x11; rgScripts[1].rgwOperand[2] = 100;
    rgScripts[2].wOperation = 0x0017; rgScripts[2].rgwOperand[1] = 0x13; rgScripts[2].rgwOperand[2] = 20;
    rgScripts[4].wOperation = 0x0017; rgScripts[4].rgwOperand[1] = 0x11; rgScripts[4].rgwOperand[2] = 60;
    rgScripts[5].wOperation = 0x0017; rgScripts[5].rgwOperand[1] = 0x14; rgScripts[5].rgwOperand[2] = 80;
    gpGlobals->g.lprgScriptEntry = rgScripts;
    gpGlobals->g.nScriptEntry = 8;

    gpGlobals->g.rgObject[10].item.wScriptOnEquip = 1; // sword
    gpGlobals->g.rgObject[11].item.wScriptOnEquip = 4; // whip

    // 1. Li Xiaoyao stats with Sword vs Barehand (+20% Def stance)
    gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_XIAOYAO] = 300;
    gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_XIAOYAO]        = 250;
    gpGlobals->rgEquipmentEffect[kBodyPartShoulder].rgwDefense[SKILL_ROLE_XIAOYAO] = 50; // armor +50 Def

    WORD atk, mag, def, dex, luck;
    PAL_SkillGetRoleStatsWithWeapon(SKILL_ROLE_XIAOYAO, 10, &atk, &mag, &def, &dex, &luck);
    EXPECT_EQ(400u, atk); // 300 + 100
    EXPECT_EQ(320u, def); // 250 + 50 + 20

    PAL_SkillGetRoleStatsWithWeapon(SKILL_ROLE_XIAOYAO, 0, &atk, &mag, &def, &dex, &luck);
    EXPECT_EQ(300u, atk); // barehand
    EXPECT_EQ(360u, def); // (250 + 50) * 1.20 = 360!

    // 2. Lin Yueru stats with Sword vs Whip (no barehand bonus)
    gpGlobals->g.PlayerRoles.rgwAttackStrength[SKILL_ROLE_YUERU] = 200;
    gpGlobals->g.PlayerRoles.rgwDefense[SKILL_ROLE_YUERU]        = 150;
    gpGlobals->g.PlayerRoles.rgwDexterity[SKILL_ROLE_YUERU]      = 180;
    PAL_SkillGetRoleStatsWithWeapon(SKILL_ROLE_YUERU, 10, &atk, &mag, &def, &dex, &luck);
    EXPECT_EQ(300u, atk);
    EXPECT_EQ(170u, def);
    EXPECT_EQ(180u, dex);

    PAL_SkillGetRoleStatsWithWeapon(SKILL_ROLE_YUERU, 11, &atk, &mag, &def, &dex, &luck);
    EXPECT_EQ(260u, atk);
    EXPECT_EQ(150u, def);
    EXPECT_EQ(260u, dex);

    // 3. Xiaoyao always chooses slot 0 (single weapon)
    EXPECT_EQ(0, PAL_SkillChooseWeaponEquipSlot(SKILL_ROLE_XIAOYAO, 10));

    *gpGlobals = savedGlobals;
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, CustomEquipIconsLookupDimensionsAndRLEBlit)
{
    const BOOL fPrev = gConfig.fEnableSkillRedesign;
    static const LPCWSTR c_rgszExpectedNames[] = {
        // 10 Batch-1 brand-new items
        L"桃木杖", L"灵木杖", L"靈木杖",
        L"女娲双剑", L"女媧雙劍", L"白玉龙骨鞭", L"白玉龍骨鞭",
        L"梦华天蛇冠", L"夢華天蛇冠",
        L"金凤云冠", L"金鳳雲冠", L"白苗银冠", L"白苗銀冠",
        L"玄女霓裳", L"凌波神靴", L"青龙碧血玉", L"青龍碧血玉",
        // 6 blade-to-sword redraws (new + original PAL98 names, including space-padded entries)
        L"短剑", L"短刀 ", L"重铁剑", L"大刀 ",
        L"红缨剑", L"红缨刀", L"紅纓刀",
        L"芙蓉双剑", L"芙蓉刀", L"柳月双剑", L"柳月刀",
        L"凤鸣剑", L"凤鸣刀", L"鳳鳴刀",
        // 5 Batch-2 brand-new items (whips & cloaks)
        L"银丝软鞭", L"銀絲軟鞭", L"赤练鞭", L"赤練鞭",
        L"素纱披肩", L"素紗披肩", L"青莲披纱", L"青蓮披紗",
        L"飞燕披风", L"飛燕披風",
        // 5 Batch-2 renamed armor/cloak/boot redraws (new + original PAL98 names)
        L"锦绣衣", L"罗汉袍", L"羅漢袍",
        L"银鳞软甲", L"铁鳞甲", L"鐵鱗甲",
        L"云纹鹤氅", L"菩提袈裟",
        L"青云履", L"武僧靴",
        L"银铃履", L"铁履", L"鐵履"
    };

    // Negative control: disabled redesign preserves vanilla BALL.MKF lookup
    gConfig.fEnableSkillRedesign = FALSE;
    for (LPCWSTR szName : c_rgszExpectedNames)
    {
        INT iSize = -1;
        EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(szName, &iSize));
        EXPECT_EQ(0, iSize);
    }

    // Enabled redesign returns valid 48x47 RLE icons for all 17 items and blits cleanly
    gConfig.fEnableSkillRedesign = TRUE;
    std::vector<BYTE> surfacePixels(64 * 64, 0xFE);
    SDL_Surface surf{};
    surf.w = 64;
    surf.h = 64;
    surf.pitch = 64;
    surf.pixels = surfacePixels.data();

    for (LPCWSTR szName : c_rgszExpectedNames)
    {
        INT iSize = 0;
        LPCBITMAPRLE lpRLE = PAL_SkillGetCustomItemBitmapByName(szName, &iSize);
        ASSERT_NE(nullptr, lpRLE);
        EXPECT_GT(iSize, 4);
        EXPECT_LE(iSize, 2048);
        EXPECT_EQ(48u, PAL_RLEGetWidth(lpRLE));
        EXPECT_EQ(47u, PAL_RLEGetHeight(lpRLE));

        std::fill(surfacePixels.begin(), surfacePixels.end(), (BYTE)0xFE);
        EXPECT_EQ(0, PAL_RLEBlitToSurface(lpRLE, &surf, PAL_XY(8, 7)));

        int iDrawn = 0;
        for (BYTE px : surfacePixels)
        {
            if (px != 0xFE)
            {
                iDrawn++;
            }
        }
        EXPECT_GT(iDrawn, 100);
    }

    // Unrelated vanilla items & scrapped 圣巫骨杖 must not be overridden
    EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(L"圣巫骨杖", nullptr));
    EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(L"太极剑", nullptr));
    EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(L"木剑", nullptr));
    EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(L"青蛇杖", nullptr));
    EXPECT_EQ(nullptr, PAL_SkillGetCustomItemBitmapByName(L"珍珠冠", nullptr));

    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, BattleUIPanelHelpers)
{
    BATTLEENEMYRESLIST resList;

    // 1. All neutral resistances (0 = 1.0x) should be hidden (weak=0, resist=0)
    const WORD neutralElem[NUM_MAGIC_ELEMENTAL] = { 0, 0, 0, 0, 0 };
    PAL_BattleFormatEnemyResistances(neutralElem, 0, 1, kHolyNormal, &resList);
    EXPECT_EQ(0, resList.iWeakCount);
    EXPECT_EQ(0, resList.iResistCount);

    // Physical res 0 also counts as neutral (1.0x)
    PAL_BattleFormatEnemyResistances(neutralElem, 0, 0, kHolyNormal, &resList);
    EXPECT_EQ(0, resList.iWeakCount);
    EXPECT_EQ(0, resList.iResistCount);

    // 2. Mixed resist, immune, holy weak, and physical resistance
    const WORD mixedElem[NUM_MAGIC_ELEMENTAL] = { 0, 2, 8, 0, 0 }; // Thunder=0.8x, Water=0.2x
    PAL_BattleFormatEnemyResistances(mixedElem, 10, 2, kHolyWeak, &resList);
    ASSERT_EQ(1, resList.iWeakCount);
    EXPECT_STREQ(L"圣", resList.weak[0].szName);
    EXPECT_STREQ("1.4x", resList.weak[0].szMult);

    ASSERT_EQ(4, resList.iResistCount);
    EXPECT_STREQ(L"雷", resList.resist[0].szName);
    EXPECT_STREQ("0.8x", resList.resist[0].szMult);
    EXPECT_FALSE(resList.resist[0].fImmune);
    EXPECT_STREQ(L"水", resList.resist[1].szName);
    EXPECT_STREQ("0.2x", resList.resist[1].szMult);
    EXPECT_FALSE(resList.resist[1].fImmune);
    EXPECT_STREQ(L"毒", resList.resist[2].szName);
    EXPECT_TRUE(resList.resist[2].fImmune);
    EXPECT_STREQ(L"物", resList.resist[3].szName);
    EXPECT_STREQ("0.5x", resList.resist[3].szMult);
    EXPECT_FALSE(resList.resist[3].fImmune);

    // 3. Uniform five-elemental neutral vs immunity collapses to "五灵"
    const WORD allNeutralElem[NUM_MAGIC_ELEMENTAL] = { 0, 0, 0, 0, 0 };
    PAL_BattleFormatEnemyResistances(allNeutralElem, 0, 1, kHolyNormal, &resList);
    EXPECT_EQ(0, resList.iWeakCount);
    EXPECT_EQ(0, resList.iResistCount);

    const WORD allImmElem[NUM_MAGIC_ELEMENTAL] = { 10, 10, 10, 10, 10 };
    PAL_BattleFormatEnemyResistances(allImmElem, 0, 100, kHolyResist, &resList);
    EXPECT_EQ(0, resList.iWeakCount);
    ASSERT_EQ(3, resList.iResistCount);
    EXPECT_STREQ(L"五灵", resList.resist[0].szName);
    EXPECT_TRUE(resList.resist[0].fImmune);
    EXPECT_STREQ(L"圣", resList.resist[1].szName);
    EXPECT_STREQ("0.6x", resList.resist[1].szMult);
    EXPECT_STREQ(L"物", resList.resist[2].szName);
    EXPECT_TRUE(resList.resist[2].fImmune);

    // 4. Physical res 3 -> 0.3x
    PAL_BattleFormatEnemyResistances(neutralElem, 0, 3, kHolyNormal, &resList);
    EXPECT_EQ(0, resList.iWeakCount);
    ASSERT_EQ(1, resList.iResistCount);
    EXPECT_STREQ(L"物", resList.resist[0].szName);
    EXPECT_STREQ("0.3x", resList.resist[0].szMult);

    // 5. Steal formatting: none / cash / item with remaining count
    BATTLEENEMYSTEALINFO stealInfo;
    PAL_BattleFormatEnemyStealInfo(123, 0, L"天仙玉露", &stealInfo);
    EXPECT_FALSE(stealInfo.fHasSteal);
    EXPECT_STREQ(L"无", stealInfo.szLabel);

    PAL_BattleFormatEnemyStealInfo(0, 500, nullptr, &stealInfo);
    EXPECT_TRUE(stealInfo.fHasSteal);
    EXPECT_TRUE(stealInfo.fIsCash);
    EXPECT_EQ(500u, stealInfo.wCount);
    EXPECT_STREQ(L"文", stealInfo.szLabel);

    PAL_BattleFormatEnemyStealInfo(123, 2, L"天仙玉露", &stealInfo);
    EXPECT_TRUE(stealInfo.fHasSteal);
    EXPECT_FALSE(stealInfo.fIsCash);
    EXPECT_EQ(2u, stealInfo.wCount);
    EXPECT_STREQ(L"天仙玉露", stealInfo.szLabel);
}

TEST(SkillRedesign, BalanceV3SupportJiuShenDrunkEvadeAndTaunt) {
    PAL_SkillRedesignReset();

    // 1. JiuShen moved to Support slot 3 as party buff
    const SKILLDEF *jiu = PAL_SkillGetDef(kSkillXY_JiuShen);
    ASSERT_NE(nullptr, jiu);
    EXPECT_EQ(SKILL_SCHOOL_SLOT_SUPPORT, jiu->bSchoolSlot);
    EXPECT_EQ(kSchoolSupport, jiu->school);
    EXPECT_EQ(kSkillTierBuff, jiu->tier);
    EXPECT_FALSE(jiu->fToEnemy);
    EXPECT_TRUE(jiu->fApplyToAll);
    EXPECT_EQ(75u, jiu->wCostMP);

    // Single-use per normal battle, unlimited in dummy battle
    GLOBALVARS savedGlobals = *gpGlobals;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gpGlobals->g.PlayerRoles.rgwLevel[SKILL_ROLE_XIAOYAO] = 30;
    gpGlobals->g.PlayerRoles.rgwMP[SKILL_ROLE_XIAOYAO] = 200;

    PAL_SkillRedesignBattleStart();
    g_SkillBattle.fDummyBattle = FALSE;
    EXPECT_TRUE(PAL_SkillCanAfford(kSkillXY_JiuShen, SKILL_ROLE_XIAOYAO));
    g_SkillBattle.fJiuShenUsedInBattle = TRUE;
    EXPECT_FALSE(PAL_SkillCanAfford(kSkillXY_JiuShen, SKILL_ROLE_XIAOYAO));
    g_SkillBattle.fDummyBattle = TRUE;
    EXPECT_TRUE(PAL_SkillCanAfford(kSkillXY_JiuShen, SKILL_ROLE_XIAOYAO));

    // Wine Buff (+25%) and turn-end decay
    g_SkillBattle.wPlayerWineBuffTurns[SKILL_ROLE_XIAOYAO] = 2;
    EXPECT_TRUE(PAL_SkillHasWineBuff(SKILL_ROLE_XIAOYAO));
    EXPECT_EQ(1250, PAL_SkillApplyWineBuffBonus(1000, SKILL_ROLE_XIAOYAO));
    EXPECT_EQ(1000, PAL_SkillApplyWineBuffBonus(1000, SKILL_ROLE_LINGER));

    INT regen = 0; BOOL crit = FALSE;
    PAL_SkillTickPlayerTurnEnd(SKILL_ROLE_XIAOYAO, &regen, &crit);
    EXPECT_EQ(1u, g_SkillBattle.wPlayerWineBuffTurns[SKILL_ROLE_XIAOYAO]);
    PAL_SkillTickPlayerTurnEnd(SKILL_ROLE_XIAOYAO, &regen, &crit);
    EXPECT_FALSE(PAL_SkillHasWineBuff(SKILL_ROLE_XIAOYAO));
    EXPECT_EQ(1000, PAL_SkillApplyWineBuffBonus(1000, SKILL_ROLE_XIAOYAO));

    *gpGlobals = savedGlobals;

    // 2. MengShe probability taunt (non-100%, capped at 60%)
    EXPECT_TRUE(PAL_SkillRollLingerTaunt(500, 59));
    EXPECT_FALSE(PAL_SkillRollLingerTaunt(500, 60));
    EXPECT_TRUE(PAL_SkillRollLingerTaunt(0, 34));
    EXPECT_FALSE(PAL_SkillRollLingerTaunt(0, 35));

    // 3. Drunk Evade (ZuiXianWangYueBu): physical capped 60%, magic capped 35%
    EXPECT_TRUE(PAL_SkillRollDrunkEvade(500, FALSE, 59));
    EXPECT_FALSE(PAL_SkillRollDrunkEvade(500, FALSE, 60));
    EXPECT_TRUE(PAL_SkillRollDrunkEvade(500, TRUE, 34));
    EXPECT_FALSE(PAL_SkillRollDrunkEvade(500, TRUE, 35));
}

TEST(SkillRedesign, AuditFixesGatingFormulasLingxueAndHoly)
{
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL fPrevSkill = gConfig.fEnableSkillRedesign;
    BOOL fPrevStory = gConfig.fEnableStoryRedesign;

    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gConfig.fEnableSkillRedesign = TRUE;
    gConfig.fEnableStoryRedesign = TRUE;
    PAL_SkillRedesignReset();
    PAL_EquipResetRuntimeState();
    PAL_EquipApplyRedesignData();

    // 1. Shushan / Trial Cave dual-line inheritance gating at Lv36
    g_SkillSave.wUltimateFlags = 0;
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillXY_SwordUlt, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillYR_ThrowUlt, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillXY_JiuShen, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillLE_ThunderUlt, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillAN_GuUlt, 36));

    g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_SHUSHAN;
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_SwordUlt, 36));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillYR_ThrowUlt, 36));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_JiuShen, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillLE_ThunderUlt, 36));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillAN_GuUlt, 36));

    g_SkillSave.wUltimateFlags |= SKILL_FLAG_ULT_TRIAL_CAVE;
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillLE_ThunderUlt, 36));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillAN_GuUlt, 36));

    // 2. PAL_SkillGetItemBodyPart for custom redesign equipment 584..594
    EXPECT_EQ(kBodyPartHand,   PAL_SkillGetItemBodyPart(EQUIP_ID_NUWA_SHUANGJIAN));
    EXPECT_EQ(kBodyPartHead,   PAL_SkillGetItemBodyPart(EQUIP_ID_MENGHUA_TIANSHE));
    EXPECT_EQ(kBodyPartBody,   PAL_SkillGetItemBodyPart(EQUIP_ID_XUANNV_NISHANG));
    EXPECT_EQ(kBodyPartFeet,   PAL_SkillGetItemBodyPart(EQUIP_ID_LINGBO_SHENXUE));
    EXPECT_EQ(kBodyPartWear,   PAL_SkillGetItemBodyPart(EQUIP_ID_QINGLONG_BIXUEYU));

    // 3. Lingxue (灵血咒): immediate tick crittable by Luck (roll=0 crits, roll=99 does not)
    SKILLHEALRESULT hrCrit, hrNorm;
    PAL_SkillCalcHealSkill(kSkillAN_HealLingxue, 200, 100, 100, 300, 100, 500, 0, &hrCrit);
    PAL_SkillCalcHealSkill(kSkillAN_HealLingxue, 200, 100, 100, 300, 100, 500, 99, &hrNorm);
    EXPECT_GT(hrNorm.iHealAmount, 0);
    EXPECT_FALSE(hrNorm.fCritical);
    EXPECT_TRUE(hrCrit.fCritical);
    EXPECT_GT(hrCrit.iHealAmount, hrNorm.iHealAmount);

    // 4. Monster Holy table updates
    EXPECT_NE(kHolyResist, PAL_SkillGetEnemyHolyTagByName(L"黑凤凰"));
    EXPECT_EQ(kHolyResist, PAL_SkillGetEnemyHolyTagByName(L"金凤凰"));
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"半人蛇"));
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"姜清"));
    EXPECT_EQ(kHolyWeak,   PAL_SkillGetEnemyHolyTagByName(L"阴兵"));

    // 5. All skills have non-empty formula descriptions
    for (int id = 0; id < kSkillCount; id++)
    {
        const SKILLDEF *d = PAL_SkillGetDef((SKILLID)id);
        ASSERT_NE(nullptr, d);
        ASSERT_NE(nullptr, d->szDesc);
        EXPECT_GT(wcslen(d->szDesc), 0u) << "Empty szDesc for skill " << id;
    }

    *gpGlobals = savedGlobals;
    gConfig.fEnableSkillRedesign = fPrevSkill;
    gConfig.fEnableStoryRedesign = fPrevStory;
    PAL_EquipResetRuntimeState();
    PAL_SkillRedesignReset();
}

TEST(SkillRedesign, XiaoyaoStartsWithQigongOnlyUntilBrokenTemple) {
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL fPrevSkill = gConfig.fEnableSkillRedesign;
    BOOL fPrevStory = gConfig.fEnableStoryRedesign;

    gConfig.fEnableSkillRedesign = TRUE;
    gConfig.fEnableStoryRedesign = TRUE;
    PAL_SkillRedesignReset();
    memset(gpGlobals->g.PlayerRoles.rgwMagic, 0, sizeof(gpGlobals->g.PlayerRoles.rgwMagic));
    gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][SKILL_ROLE_XIAOYAO] = 180; // 凤鸣剑 (has name override in headless test)

    // Fresh game start: only Qigong Wave is unlocked; Sword & Talisman schools stay locked until Broken Temple
    EXPECT_FALSE(PAL_SkillIsXiaoyaoShushanBasicsUnlocked());
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_QigongSingle, 1));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillXY_SwordSingle, 1));
    EXPECT_FALSE(PAL_SkillIsUnlocked(kSkillXY_TalismanSingle, 1));
    EXPECT_FALSE(PAL_SkillIsSchoolEnabledForRole(SKILL_ROLE_XIAOYAO, 0));
    EXPECT_FALSE(PAL_SkillIsSchoolEnabledForRole(SKILL_ROLE_XIAOYAO, 1));
    EXPECT_TRUE(PAL_SkillIsSchoolEnabledForRole(SKILL_ROLE_XIAOYAO, 2));

    // Broken Temple event: Jiu Jianxian teaches 御剑术 (345) -> unlocks both Sword & Talisman schools
    EXPECT_TRUE(PAL_AddMagic(SKILL_ROLE_XIAOYAO, 345));
    EXPECT_TRUE(PAL_SkillIsXiaoyaoShushanBasicsUnlocked());
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_SwordSingle, 1));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_TalismanSingle, 1));
    EXPECT_TRUE(PAL_SkillIsSchoolEnabledForRole(SKILL_ROLE_XIAOYAO, 0));
    EXPECT_TRUE(PAL_SkillIsSchoolEnabledForRole(SKILL_ROLE_XIAOYAO, 1));

    // Backward-compat save without sidecar bit: having 345 in rgwMagic unlocks automatically
    PAL_SkillRedesignReset();
    EXPECT_TRUE(PAL_SkillIsXiaoyaoShushanBasicsUnlocked());
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_SwordSingle, 1));
    EXPECT_TRUE(PAL_SkillIsUnlocked(kSkillXY_TalismanSingle, 1));

    *gpGlobals = savedGlobals;
    gConfig.fEnableSkillRedesign = fPrevSkill;
    gConfig.fEnableStoryRedesign = fPrevStory;
    PAL_SkillRedesignReset();
}

TEST(SkillRedesign, Proficiency1000And1500WithFiveElemSharing) {
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;
    PAL_SkillRedesignReset();

    // 1. All 12 schools use unified 1000 (Basic->Adv) & 1500 (Adv->Ult) thresholds
    for (int id = 0; id < kSkillCount; id++) {
        const SKILLDEF *d = PAL_SkillGetDef((SKILLID)id);
        ASSERT_NE(nullptr, d);
        if (d->school == kSchoolSupport) {
            EXPECT_EQ(0u, d->wPrereqProf);
            EXPECT_EQ(0u, d->wMasterProf);
        } else if (d->tier == kSkillTierSingle || d->tier == kSkillTierAll) {
            EXPECT_EQ(0u, d->wPrereqProf);
            EXPECT_EQ(1000u, d->wMasterProf) << "skill " << id;
        } else if (d->tier == kSkillTierAdvSingle || d->tier == kSkillTierAdvAll) {
            EXPECT_EQ(1000u, d->wPrereqProf) << "skill " << id;
            EXPECT_EQ(1500u, d->wMasterProf) << "skill " << id;
        } else if (d->tier == kSkillTierUltimate) {
            EXPECT_EQ(1500u, d->wPrereqProf) << "skill " << id;
            EXPECT_EQ(0u, d->wMasterProf);
        }
    }

    // 2. Non-FiveElem schools also share Single+All within each tier (1000 Basic, 1500 Adv)
    SKILLID unlockedId = kSkillCount;
    PAL_SkillUnlockXiaoyaoShushanBasics();
    EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(kSkillXY_SwordSingle, 28, &unlockedId));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillXY_SwordSingle));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillXY_SwordAll));
    EXPECT_EQ(0u, PAL_SkillGetProficiency(kSkillXY_SwordSingleAdv));
    EXPECT_EQ(0u, PAL_SkillGetProficiency(kSkillXY_TalismanSingle));
    for (int c = 1; c < 999; c++) {
        SKILLID s = (c % 2 == 0) ? kSkillXY_SwordSingle : kSkillXY_SwordAll;
        EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(s, 28, &unlockedId));
    }
    EXPECT_EQ(999u, PAL_SkillGetProficiency(kSkillXY_SwordSingle));
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillXY_SwordAll, 28, &unlockedId));
    EXPECT_EQ(kSkillXY_SwordAllAdv, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillXY_SwordSingleAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillXY_SwordAllAdv));

    for (int c = 0; c < 1499; c++) {
        SKILLID s = (c % 2 == 0) ? kSkillXY_SwordSingleAdv : kSkillXY_SwordAllAdv;
        EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(s, 36, &unlockedId));
    }
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillXY_SwordSingleAdv, 36, &unlockedId));
    EXPECT_EQ(kSkillXY_SwordUlt, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillXY_SwordUlt));

    // 3. Zhao Ling'er 5-element proficiency shares across ALL 5 elements + Single & All per tier
    PAL_SkillRedesignReset();
    unlockedId = kSkillCount;
    EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_WindSingle, 28, &unlockedId));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_WindSingle));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_WindAll));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_ThunderSingle));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_ThunderAll));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_IceSingle));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_FireAll));
    EXPECT_EQ(1u, PAL_SkillGetProficiency(kSkillLE_EarthSingle));
    EXPECT_EQ(0u, PAL_SkillGetProficiency(kSkillLE_WindSingleAdv));
    EXPECT_EQ(0u, PAL_SkillGetProficiency(kSkillLE_SnakeSingle));

    // Cast mixed Single & All across all 5 elements up to 999 total
    const SKILLID rgBasicFiveElem[10] = {
        kSkillLE_WindSingle, kSkillLE_WindAll,
        kSkillLE_ThunderSingle, kSkillLE_ThunderAll,
        kSkillLE_IceSingle, kSkillLE_IceAll,
        kSkillLE_FireSingle, kSkillLE_FireAll,
        kSkillLE_EarthSingle, kSkillLE_EarthAll
    };
    for (int c = 1; c < 999; c++) {
        EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(rgBasicFiveElem[c % 10], 28, &unlockedId));
    }
    EXPECT_EQ(999u, PAL_SkillGetProficiency(kSkillLE_FireSingle));
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_FireSingleAdv));

    // 1000th cast with Fire unlocks all 10 Adv elemental skills and returns FireSingleAdv
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_FireSingle, 28, &unlockedId));
    EXPECT_EQ(kSkillLE_FireSingleAdv, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_WindSingleAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_WindAllAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_ThunderSingleAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_IceAllAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_FireSingleAdv));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_EarthAllAdv));

    // 4. Adv Single + Adv All via mixed elements shares 1500 and unlocks all 5 Ultimates
    for (int c = 0; c < 1499; c++) {
        SKILLID s = (c % 2 == 0) ? kSkillLE_IceSingleAdv : kSkillLE_WindAllAdv;
        EXPECT_FALSE(PAL_SkillRecordCastAndCheckUnlock(s, 36, &unlockedId));
    }
    EXPECT_FALSE(PAL_SkillCheckProfPrereqs(kSkillLE_EarthUlt));
    EXPECT_TRUE(PAL_SkillRecordCastAndCheckUnlock(kSkillLE_EarthAllAdv, 36, &unlockedId));
    EXPECT_EQ(kSkillLE_EarthUlt, unlockedId);
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_WindUlt));
    EXPECT_TRUE(PAL_SkillCheckProfPrereqs(kSkillLE_EarthUlt));

    PAL_SkillRedesignReset();
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, HiddenStatExpFollowsPrimaryAndSecondaryStats) {
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    gConfig.fEnableSkillRedesign = TRUE;

    auto resetExp = []() {
        memset(&gpGlobals->Exp, 0, sizeof(gpGlobals->Exp));
    };

    // 1. Xiaoyao Sword (SP + Atk/Mag)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillXY_SwordSingle, SKILL_ROLE_XIAOYAO);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(0u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgAttackExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(0u, gpGlobals->Exp.rgDefenseExp[SKILL_ROLE_XIAOYAO].wCount);

    // 2. Xiaoyao Qigong (ShieldHP + Def/Atk)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillXY_QigongSingle, SKILL_ROLE_XIAOYAO);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgDefenseExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgAttackExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(0u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_XIAOYAO].wCount);

    // 3. Xiaoyao Talisman (MP + Mag/Flee)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillXY_TalismanSingle, SKILL_ROLE_XIAOYAO);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgFleeExp[SKILL_ROLE_XIAOYAO].wCount);

    // 4. Yueru Throw (SP + Dex/Flee) & Whip (SP + Atk/Dex)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillYR_ThrowSingle, SKILL_ROLE_YUERU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgFleeExp[SKILL_ROLE_YUERU].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillYR_WhipSingle, SKILL_ROLE_YUERU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgAttackExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_YUERU].wCount);

    // 5. Ling'er FiveElem (MP + Mag*3), SnakePhys (SP + Atk/Dex), HolyBless (MP + Mag/Def)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillLE_ThunderSingle, SKILL_ROLE_LINGER);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_LINGER].wCount);
    EXPECT_EQ(3u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_LINGER].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillLE_SnakeSingle, SKILL_ROLE_LINGER);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_LINGER].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgAttackExp[SKILL_ROLE_LINGER].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_LINGER].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillLE_HolySingle, SKILL_ROLE_LINGER);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_LINGER].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_LINGER].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgDefenseExp[SKILL_ROLE_LINGER].wCount);

    // 6. A'nu Poison (MP + Mag*3), Gu (MP + Mag/Flee), MiaoBlade (SP + Atk/Dex)
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillAN_PoisonSingle, SKILL_ROLE_ANU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_ANU].wCount);
    EXPECT_EQ(3u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_ANU].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillAN_GuSingle, SKILL_ROLE_ANU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_ANU].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicPowerExp[SKILL_ROLE_ANU].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgFleeExp[SKILL_ROLE_ANU].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillAN_BladeSingle, SKILL_ROLE_ANU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_ANU].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgAttackExp[SKILL_ROLE_ANU].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_ANU].wCount);

    // 7. Support / Heal skills
    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillXY_Steal, SKILL_ROLE_XIAOYAO);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_XIAOYAO].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgFleeExp[SKILL_ROLE_XIAOYAO].wCount);

    resetExp();
    PAL_SkillGrantHiddenStatExp(kSkillYR_HealEmergency, SKILL_ROLE_YUERU);
    EXPECT_EQ(2u, gpGlobals->Exp.rgMagicExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(2u, gpGlobals->Exp.rgDexterityExp[SKILL_ROLE_YUERU].wCount);
    EXPECT_EQ(1u, gpGlobals->Exp.rgHealthExp[SKILL_ROLE_YUERU].wCount);

    *gpGlobals = savedGlobals;
    gConfig.fEnableSkillRedesign = fPrev;
}

TEST(SkillRedesign, PurpleGourdOwnershipGateZeroCollectAnd3DAlchemy) {
    GLOBALVARS savedGlobals = *gpGlobals;
    BOOL fPrev = gConfig.fEnableSkillRedesign;
    memset(gpGlobals, 0, sizeof(GLOBALVARS));
    gConfig.fEnableSkillRedesign = TRUE;
    PAL_SkillRedesignReset();

    // 1. Enemies with wOrigCollectValue == 0 produce zero gourd values
    ENEMYGOURDVALUES gvZero = PAL_SkillGetEnemyGourdValuesByName(L"扬州官兵", 0);
    EXPECT_EQ(0, gvZero.bYao);
    EXPECT_EQ(0, gvZero.bDu);
    EXPECT_EQ(0, gvZero.bGu);

    // 2. Without Purple Gourd in inventory, killing enemies absorbs nothing
    EXPECT_FALSE(PAL_SkillHasPurpleGourd());
    PAL_SkillOnEnemyKilled(400, 10, FALSE);
    EXPECT_EQ(0u, g_SkillSave.dwGourdYao);
    EXPECT_EQ(0u, g_SkillSave.dwGourdDu);
    EXPECT_EQ(0u, g_SkillSave.dwGourdGu);

    // 3. With Purple Gourd, non-boss enemies with collect > 0 absorb, while collect == 0 & bosses do not
    PAL_AddItemToInventory(STORY_ITEM_PURPLE_GOURD, 1);
    EXPECT_TRUE(PAL_SkillHasPurpleGourd());
    PAL_SkillOnEnemyKilled(400, 0, FALSE);
    EXPECT_EQ(0u, g_SkillSave.dwGourdYao);
    PAL_SkillOnEnemyKilled(400, 10, TRUE); // Boss
    EXPECT_EQ(0u, g_SkillSave.dwGourdYao);
    PAL_SkillOnEnemyKilled(400, 10, FALSE);
    EXPECT_EQ(5u, g_SkillSave.dwGourdYao);

    // 4. 3D Alchemy recipes: query, insufficient rejection, and refining 金蚕王 [150]
    EXPECT_GT(PAL_SkillGetGourdRecipeCount(kGourdCatYao), 5);
    EXPECT_GT(PAL_SkillGetGourdRecipeCount(kGourdCatDu), 4);
    EXPECT_GT(PAL_SkillGetGourdRecipeCount(kGourdCatGu), 4);

    g_SkillSave.dwGourdYao = 30;
    g_SkillSave.dwGourdDu  = 10;
    g_SkillSave.dwGourdGu  = 185;
    gpGlobals->wCollectValue = 225;

    WORD wOut = 0;
    // Refine 灵葫仙丹 [111] (cost 25 Yao)
    INT idxLinghu = -1;
    for (INT i = 0; i < PAL_SkillGetGourdRecipeCount(kGourdCatYao); i++) {
        const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(kGourdCatYao, i);
        if (r && r->wItemID == 111) { idxLinghu = i; break; }
    }
    ASSERT_GE(idxLinghu, 0);
    EXPECT_TRUE(PAL_SkillCanRefineGourdRecipe(kGourdCatYao, idxLinghu));
    EXPECT_TRUE(PAL_SkillRefineGourdRecipe(kGourdCatYao, idxLinghu, &wOut));
    EXPECT_EQ(111u, wOut);
    EXPECT_EQ(5u, g_SkillSave.dwGourdYao);
    EXPECT_GE(PAL_GetItemAmount(111), 1);
    EXPECT_FALSE(PAL_SkillCanRefineGourdRecipe(kGourdCatYao, idxLinghu));

    // Refine 金蚕王 [150] (cost 180 Gu)
    INT idxJincan = -1;
    for (INT i = 0; i < PAL_SkillGetGourdRecipeCount(kGourdCatGu); i++) {
        const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(kGourdCatGu, i);
        if (r && r->wItemID == 150) { idxJincan = i; break; }
    }
    ASSERT_GE(idxJincan, 0);
    EXPECT_TRUE(PAL_SkillRefineGourdRecipe(kGourdCatGu, idxJincan, &wOut));
    EXPECT_EQ(150u, wOut);
    EXPECT_EQ(5u, g_SkillSave.dwGourdGu);
    EXPECT_GE(PAL_GetItemAmount(150), 1);
    EXPECT_FALSE(PAL_SkillRefineGourdRecipe(kGourdCatGu, idxJincan, &wOut));

    *gpGlobals = savedGlobals;
    gConfig.fEnableSkillRedesign = fPrev;
}
