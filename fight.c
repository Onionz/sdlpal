/* -*- mode: c; tab-width: 4; c-basic-offset: 4; c-file-style: "linux" -*- */
//
// Copyright (c) 2009-2011, Wei Mingzhi <whistler_wmz@users.sf.net>.
// Copyright (c) 2011-2026, SDLPAL development team.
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
#include "skillvfx.h"
#include <math.h>

//#define INVINCIBLE 1
extern WORD g_rgPlayerPos[MAX_PLAYERS_IN_PARTY][MAX_PLAYERS_IN_PARTY][2];

BOOL
PAL_IsPlayerDying(
   WORD        wPlayerRole
)
/*++
  Purpose:

    Check if the player is dying.

  Parameters:

    [IN]  wPlayerRole - the player role ID.

  Return value:

    TRUE if the player is dying, FALSE if not.

--*/
{
   return gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] <
      min(100, gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole] / 5);
}

BOOL
PAL_IsPlayerHealthy(
   WORD     wPlayerRole
)
/*++
 Purpose:

 Check if the player is healthy.

 Parameters:

 [IN]  wPlayerRole - the player role ID.

 Return value:

 TRUE if the player is healthy, FALSE if not.

 --*/
{
   return !PAL_IsPlayerDying(wPlayerRole) &&
           gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] == 0 &&
           gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] == 0 &&
           gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] == 0 &&
           gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] == 0 &&
           gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] == 0;
}

INT
PAL_BattleSelectAutoTarget(
   VOID
)
{
   return PAL_BattleSelectAutoTargetFrom(0);
}

INT
PAL_BattleSelectAutoTargetFrom(
   INT begin
)
/*++
  Purpose:

    Pick an enemy target automatically.

  Parameters:

    [IN]  begin - the beginning target ID.

  Return value:

    The index of enemy. -1 if failed.

--*/
{
   int          i;
   int          count;

   i = g_Battle.UI.iPrevEnemyTarget;

   if (i >= 0 && i <= g_Battle.wMaxEnemyIndex &&
      g_Battle.rgEnemy[i].wObjectID != 0 &&
      g_Battle.rgEnemy[i].e.wHealth > 0)
   {
      return i;
   }

   for (count = 0, i = (begin >=0 ? begin : 0); count < MAX_ENEMIES_IN_TEAM; count++)
   {
      if (g_Battle.rgEnemy[i].wObjectID != 0 &&
         g_Battle.rgEnemy[i].e.wHealth > 0)
      {
         return i;
      }
      i = ( i + 1 ) % (g_Battle.wMaxEnemyIndex + 1);
   }

   return -1;
}

static SHORT
PAL_CalcBaseDamage(
   WORD        wAttackStrength,
   WORD        wDefense
)
/*++
  Purpose:

    Calculate the base damage value of attacking.

  Parameters:

    [IN]  wAttackStrength - attack strength of attacker.

    [IN]  wDefense - defense value of inflictor.

  Return value:

    The base damage value of the attacking.

--*/
{
   SHORT            sDamage;

   //
   // Formula courtesy of palxex and shenyanduxing
   //
   if (wAttackStrength > wDefense)
   {
      sDamage = (SHORT)(wAttackStrength * 2 - wDefense * 1.6 + 0.5);
   }
   else if (wAttackStrength > wDefense * 0.6)
   {
      sDamage = (SHORT)(wAttackStrength - wDefense * 0.6 + 0.5);
   }
   else
   {
      sDamage = 0;
   }

   return sDamage;
}

static SHORT
PAL_CalcMagicDamage(
   WORD             wMagicStrength,
   WORD             wDefense,
   const WORD       rgwElementalResistance[NUM_MAGIC_ELEMENTAL],
   WORD             wPoisonResistance,
   WORD             wResistanceMultiplier,
   WORD             wMagicID
)
/*++
   Purpose:

     Calculate the damage of magic.

   Parameters:

     [IN]  wMagicStrength - magic strength of attacker.

     [IN]  wDefense - defense value of victim.

     [IN]  rgwElementalResistance - victim's resistance to the elemental magics.

     [IN]  wPoisonResistance - victim's resistance to poison.

     [IN]  wResistanceMultiplier - multiplier of resistance value.

     [IN]  wMagicID - object ID of the magic.

   Return value:

     The damage value of the magic attack.

--*/
{
   SHORT           sDamage;
   WORD            wElem;

   wMagicID = gpGlobals->g.rgObject[wMagicID].magic.wMagicNumber;

   //
   // Formula courtesy of palxex and shenyanduxing
   //
   wMagicStrength *= RandomFloat(10, 11);
   wMagicStrength /= 10;

   sDamage = PAL_CalcBaseDamage(wMagicStrength, wDefense);
   sDamage /= 4;

   sDamage += gpGlobals->g.lprgMagic[wMagicID].wBaseDamage;

   if (gpGlobals->g.lprgMagic[wMagicID].wElemental != 0)
   {
      wElem = gpGlobals->g.lprgMagic[wMagicID].wElemental;

      if (wElem > NUM_MAGIC_ELEMENTAL)
      {
         sDamage *= 10 - ((FLOAT)wPoisonResistance / wResistanceMultiplier);
      }
      else if (wElem == 0)
      {
         sDamage *= 5;
      }
      else
      {
         sDamage *= 10 - ((FLOAT)rgwElementalResistance[wElem - 1] / wResistanceMultiplier);
      }

      sDamage /= 5;

      if (wElem <= NUM_MAGIC_ELEMENTAL)
      {
         sDamage *= 10 + gpGlobals->g.lprgBattleField[gpGlobals->wNumBattleField].rgsMagicEffect[wElem - 1];
         sDamage /= 10;
      }
   }

   return sDamage;
}

SHORT
PAL_CalcPhysicalAttackDamage(
   WORD           wAttackStrength,
   WORD           wDefense,
   WORD           wAttackResistance
)
/*++
  Purpose:

    Calculate the damage value of physical attacking.

  Parameters:

    [IN]  wAttackStrength - attack strength of attacker.

    [IN]  wDefense - defense value of inflictor.

    [IN]  wAttackResistance - inflictor's resistance to physical attack.

  Return value:

    The damage value of the physical attacking.

--*/
{
   SHORT             sDamage;

   sDamage = PAL_CalcBaseDamage(wAttackStrength, wDefense);
   if (wAttackResistance != 0)
   {
      sDamage /= wAttackResistance;
   }

   return sDamage;
}

static SHORT
PAL_GetEnemyDexterity(
   WORD          wEnemyIndex
)
/*++
  Purpose:

    Get the dexterity value of the enemy.

  Parameters:

    [IN]  wEnemyIndex - the index of the enemy.

  Return value:

    The dexterity value of the enemy.

--*/
{
   SHORT      s;

   assert(g_Battle.rgEnemy[wEnemyIndex].wObjectID != 0);

   s = (g_Battle.rgEnemy[wEnemyIndex].e.wLevel + 6) * 3;
   s += (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wDexterity;

#ifndef PAL_CLASSIC
   if (s < 20)
   {
      s = 20;
   }

   if (g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusHaste] != 0)
   {
      s *= 6;
      s /= 5;
   }
   else if (g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusSlow] != 0)
   {
      s *= 2;
      s /= 3;
   }
#endif

   if (PAL_SkillRedesignEnabled())
   {
      s = PAL_SkillApplyEnemySlowToDex(wEnemyIndex, s);
   }

   return s;
}

static WORD
PAL_GetPlayerActualDexterity(
   WORD            wPlayerRole
)
/*++
  Purpose:

    Get player's actual dexterity value in battle.

  Parameters:

    [IN]  wPlayerRole - the player role ID.

  Return value:

    The player's actual dexterity value.

--*/
{
   WORD wDexterity = PAL_GetPlayerDexterity(wPlayerRole);

   if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusHaste] != 0)
   {
#ifdef PAL_CLASSIC
      wDexterity *= 3;
#else
      wDexterity *= 6;
      wDexterity /= 5;
#endif
   }
#ifndef PAL_CLASSIC
   else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSlow] != 0)
   {
      wDexterity *= 2;
      wDexterity /= 3;
   }

   if (PAL_IsPlayerDying(wPlayerRole))
   {
      //
      // player who is low of HP should be slower
      //
      wDexterity *= 4;
      wDexterity /= 5;
   }
#endif

#ifdef PAL_CLASSIC
   if (wDexterity > 999)
   {
      wDexterity = 999;
   }
#endif

   return wDexterity;
}

#ifndef PAL_CLASSIC

VOID
PAL_UpdateTimeChargingUnit(
   VOID
)
/*++
  Purpose:

    Update the base time unit of time-charging.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   g_Battle.flTimeChargingUnit = (FLOAT)(pow(PAL_GetPlayerDexterity(0) + 5, 0.3));
   g_Battle.flTimeChargingUnit /= PAL_GetPlayerDexterity(0);

   if (gpGlobals->bBattleSpeed > 1)
   {
      g_Battle.flTimeChargingUnit /= 1 + (gpGlobals->bBattleSpeed - 1) * 0.5;
   }
   else
   {
      g_Battle.flTimeChargingUnit /= 1.2f;
   }
}

FLOAT
PAL_GetTimeChargingSpeed(
   WORD           wDexterity
)
/*++
  Purpose:

    Calculate the time charging speed.

  Parameters:

    [IN]  wDexterity - the dexterity value of player or enemy.

  Return value:

    The time-charging speed of the player or enemy.

--*/
{
   if ((g_Battle.UI.state == kBattleUISelectMove &&
      g_Battle.UI.MenuState != kBattleMenuMain) ||
      !SDL_TICKS_PASSED(SDL_GetTicks(), g_Battle.UI.dwMsgShowTime))
   {
      //
      // Pause the time when there are submenus or text messages
      //
      return 0;
   }

   //
   // The battle should be faster when using Auto-Battle
   //
   if (gpGlobals->fAutoBattle)
   {
      wDexterity *= 3;
   }

   return g_Battle.flTimeChargingUnit * wDexterity;
}

#endif

VOID
PAL_BattleDelay(
   WORD       wDuration,
   WORD       wObjectID,
   BOOL       fUpdateGesture
)
/*++
  Purpose:

    Delay a while during battle.

  Parameters:

    [IN]  wDuration - Number of frames of the delay.

    [IN]  wObjectID - The object ID to be displayed during the delay.

    [IN]  fUpdateGesture - TRUE if update the gesture for enemies, FALSE if not.

  Return value:

    None.

--*/
{
   int    i, j;
   DWORD  dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

   for (i = 0; i < wDuration; i++)
   {
      if (fUpdateGesture)
      {
         //
         // Update the gesture of enemies.
         //
         for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
         {
            if (g_Battle.rgEnemy[j].wObjectID == 0 ||
               g_Battle.rgEnemy[j].rgwStatus[kStatusSleep] != 0 ||
               g_Battle.rgEnemy[j].rgwStatus[kStatusParalyzed] != 0)
            {
               continue;
            }

            if (--g_Battle.rgEnemy[j].e.wIdleAnimSpeed == 0)
            {
               g_Battle.rgEnemy[j].wCurrentFrame++;
               g_Battle.rgEnemy[j].e.wIdleAnimSpeed =
                  gpGlobals->g.lprgEnemy[gpGlobals->g.rgObject[g_Battle.rgEnemy[j].wObjectID].enemy.wEnemyID].wIdleAnimSpeed;
            }

            if (g_Battle.rgEnemy[j].wCurrentFrame >= g_Battle.rgEnemy[j].e.wIdleFrames)
            {
               g_Battle.rgEnemy[j].wCurrentFrame = 0;
            }
         }
      }

      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);
      PAL_BattleUIUpdate();

      if (wObjectID != 0)
      {
         if (wObjectID == BATTLE_LABEL_ESCAPEFAIL) // HACKHACK
         {
            PAL_DrawText(PAL_GetWord(wObjectID), PAL_XY(130, 75), 15, TRUE, FALSE, FALSE);
         }
         else if ((SHORT)wObjectID < 0)
         {
            PAL_DrawText(PAL_GetWord(-((SHORT)wObjectID)), PAL_XY(170, 45), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
         }
         else
         {
            PAL_DrawText(PAL_GetWord(wObjectID), PAL_XY(210, 50), 15, TRUE, FALSE, FALSE);
         }
      }

      VIDEO_UpdateScreen(NULL);
   }
}

static VOID
PAL_BattleBackupStat(
   VOID
)
/*++
  Purpose:

    Backup HP and MP values of all players and enemies.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int          i;
   WORD         wPlayerRole;

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }
      g_Battle.rgEnemy[i].wPrevHP = g_Battle.rgEnemy[i].e.wHealth;
   }

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

      g_Battle.rgPlayer[i].wPrevHP =
         gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole];
      g_Battle.rgPlayer[i].wPrevMP =
         gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole];
   }
}

static BOOL
PAL_BattleDisplayStatChange(
   VOID
)
/*++
  Purpose:

    Display the HP and MP changes of all players and enemies.

  Parameters:

    None.

  Return value:

    TRUE if there are any number displayed, FALSE if not.

--*/
{
   int      i, x, y;
   SHORT    sDamage;
   WORD     wPlayerRole;
   BOOL     f = FALSE;

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }

      if (g_Battle.rgEnemy[i].wPrevHP != g_Battle.rgEnemy[i].e.wHealth)
      {
         //
         // Show the number of damage
         //
         sDamage = g_Battle.rgEnemy[i].e.wHealth - g_Battle.rgEnemy[i].wPrevHP;

         x = PAL_X(g_Battle.rgEnemy[i].pos) - 9;
         y = PAL_Y(g_Battle.rgEnemy[i].pos) - 115;

         if (y < 10)
         {
            y = 10;
         }

         if (sDamage < 0)
         {
            PAL_BattleUIShowNum((WORD)(-sDamage), PAL_XY(x, y), kNumColorBlue);
         }
         else
         {
            PAL_BattleUIShowNum((WORD)(sDamage), PAL_XY(x, y), kNumColorYellow);
         }

         f = TRUE;
      }
   }

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

      if (g_Battle.rgPlayer[i].wPrevHP != gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole])
      {
         sDamage =
            gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] - g_Battle.rgPlayer[i].wPrevHP;

         x = PAL_X(g_Battle.rgPlayer[i].pos) - 9;
         y = PAL_Y(g_Battle.rgPlayer[i].pos) - 75;

         if (y < 10)
         {
            y = 10;
         }

         if (sDamage < 0)
         {
            PAL_BattleUIShowNum((WORD)(-sDamage), PAL_XY(x, y), kNumColorBlue);
         }
         else
         {
            PAL_BattleUIShowNum((WORD)(sDamage), PAL_XY(x, y), kNumColorYellow);
         }

         f = TRUE;
      }

      if (g_Battle.rgPlayer[i].wPrevMP != gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole])
      {
         sDamage =
            gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] - g_Battle.rgPlayer[i].wPrevMP;

         x = PAL_X(g_Battle.rgPlayer[i].pos) - 9;
         y = PAL_Y(g_Battle.rgPlayer[i].pos) - 67;

         if (y < 10)
         {
            y = 10;
         }

         //
         // Only show MP increasing
         //
         if (sDamage > 0)
         {
            PAL_BattleUIShowNum((WORD)(sDamage), PAL_XY(x, y), kNumColorCyan);
         }

         f = TRUE;
      }
   }

   return f;
}

static VOID
PAL_BattlePostActionCheck(
   BOOL      fCheckPlayers
)
/*++
  Purpose:

    Essential checks after an action is executed.

  Parameters:

    [IN]  fCheckPlayers - TRUE if check for players, FALSE if not.

  Return value:

    None.

--*/
{
   int      i, j;
   BOOL     fFade = FALSE;
   BOOL     fEnemyRemaining = FALSE;

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }

      if ((SHORT)(g_Battle.rgEnemy[i].e.wHealth) <= 0)
      {
         if (PAL_SkillRedesignEnabled() && g_SkillBattle.fDummyBattle)
         {
            // Test dummy never dies: immediately restore full HP if dropped to <= 0
            g_Battle.rgEnemy[i].e.wHealth = 30000;
            fEnemyRemaining = TRUE;
            continue;
         }

         //
         // This enemy is KO'ed
         //
         if (PAL_SkillRedesignEnabled())
         {
            WORD wMaxHP = PAL_ItemGetBattleSlotMaxHP(i, g_Battle.rgEnemy[i].wObjectID);
            BOOL fEnemyBoss = PAL_BattleEnemyIsBoss(i);
            PAL_SkillOnEnemyKilled(
               g_Battle.rgEnemy[i].wObjectID,
               g_Battle.rgEnemy[i].e.wCollectValue,
               fEnemyBoss);
            PAL_ItemRecordKilledEnemy(
               g_Battle.rgEnemy[i].wObjectID,
               g_Battle.rgEnemy[i].e.wLevel,
               wMaxHP,
               (g_Battle.rgEnemy[i].wScriptOnBattleEnd != 0),
               fEnemyBoss);
         }

         g_Battle.iExpGained += g_Battle.rgEnemy[i].e.wExp;
         g_Battle.iCashGained += g_Battle.rgEnemy[i].e.wCash;

         AUDIO_PlaySound(g_Battle.rgEnemy[i].e.wDeathSound);
         g_Battle.rgEnemy[i].wObjectID = 0;
         if (g_Battle.rgEnemy[i].lpSprite)
             free(g_Battle.rgEnemy[i].lpSprite);
         g_Battle.rgEnemy[i].lpSprite = NULL;
         fFade = TRUE;

         continue;
      }

      fEnemyRemaining = TRUE;
   }

   if (!fEnemyRemaining)
   {
      g_Battle.fEnemyCleared = TRUE;
      g_Battle.UI.state = kBattleUIWait;
   }

   if (fCheckPlayers && !gpGlobals->fAutoBattle)
   {
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         WORD w = gpGlobals->rgParty[i].wPlayerRole, wName;

         if (gpGlobals->g.PlayerRoles.rgwHP[w] < g_Battle.rgPlayer[i].wPrevHP &&
            gpGlobals->g.PlayerRoles.rgwHP[w] == 0)
         {
            w = gpGlobals->g.PlayerRoles.rgwCoveredBy[w];

            for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
            {
               if (gpGlobals->rgParty[j].wPlayerRole == w)
               {
                  break;
               }
            }

            if (gpGlobals->g.PlayerRoles.rgwHP[w] > 0 &&
               gpGlobals->rgPlayerStatus[w][kStatusSleep] == 0 &&
               gpGlobals->rgPlayerStatus[w][kStatusParalyzed] == 0 &&
               gpGlobals->rgPlayerStatus[w][kStatusConfused] == 0 &&
               j <= gpGlobals->wMaxPartyMemberIndex)
            {
               wName = gpGlobals->g.PlayerRoles.rgwName[w];

               if (gpGlobals->g.rgObject[wName].player.wScriptOnFriendDeath != 0)
               {
                  PAL_BattleDelay(10, 0, TRUE);

                  PAL_BattleMakeScene();
                  VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);
                  VIDEO_UpdateScreen(NULL);

                  g_Battle.BattleResult = kBattleResultPause;

                  gpGlobals->g.rgObject[wName].player.wScriptOnFriendDeath =
                     PAL_RunTriggerScript(gpGlobals->g.rgObject[wName].player.wScriptOnFriendDeath, w);

                  g_Battle.BattleResult = kBattleResultOnGoing;

                  PAL_ClearKeyState();
                  goto end;
               }
            }
         }
      }

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         WORD w = gpGlobals->rgParty[i].wPlayerRole, wName;

         if (gpGlobals->rgPlayerStatus[w][kStatusSleep] != 0 ||
            gpGlobals->rgPlayerStatus[w][kStatusConfused] != 0)
         {
            continue;
         }

         if (gpGlobals->g.PlayerRoles.rgwHP[w] < g_Battle.rgPlayer[i].wPrevHP)
         {
            if (gpGlobals->g.PlayerRoles.rgwHP[w] > 0 && PAL_IsPlayerDying(w) &&
               g_Battle.rgPlayer[i].wPrevHP >= gpGlobals->g.PlayerRoles.rgwMaxHP[w] / 5)
            {
               WORD wCover = gpGlobals->g.PlayerRoles.rgwCoveredBy[w];

               if (gpGlobals->rgPlayerStatus[wCover][kStatusSleep] != 0 ||
                  gpGlobals->rgPlayerStatus[wCover][kStatusParalyzed] != 0 ||
                  gpGlobals->rgPlayerStatus[wCover][kStatusConfused] != 0)
               {
                  continue;
               }

               wName = gpGlobals->g.PlayerRoles.rgwName[w];

               AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwDyingSound[w]);

               for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
               {
                  if (gpGlobals->rgParty[j].wPlayerRole == wCover)
                  {
                     break;
                  }
               }

               if (j > gpGlobals->wMaxPartyMemberIndex || gpGlobals->g.PlayerRoles.rgwHP[wCover] == 0)
               {
                  continue;
               }

               if (gpGlobals->g.rgObject[wName].player.wScriptOnDying != 0)
               {
                  PAL_BattleDelay(10, 0, TRUE);

                  PAL_BattleMakeScene();
                  VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);
                  VIDEO_UpdateScreen(NULL);

                  g_Battle.BattleResult = kBattleResultPause;

                  gpGlobals->g.rgObject[wName].player.wScriptOnDying =
                     PAL_RunTriggerScript(gpGlobals->g.rgObject[wName].player.wScriptOnDying, w);

                  g_Battle.BattleResult = kBattleResultOnGoing;
                  PAL_ClearKeyState();
               }

               goto end;
            }
         }
      }
   }

end:
   if (fFade)
   {
      VIDEO_BackupScreen(g_Battle.lpSceneBuf);
      PAL_BattleMakeScene();
      PAL_BattleFadeScene();
   }

   //
   // Fade out the summoned god
   //
   if (g_Battle.lpSummonSprite != NULL)
   {
      PAL_BattleUpdateFighters();
      PAL_BattleDelay(1, 0, FALSE);

      free(g_Battle.lpSummonSprite);
      g_Battle.lpSummonSprite = NULL;

      g_Battle.sBackgroundColorShift = 0;

      VIDEO_BackupScreen(g_Battle.lpSceneBuf);
      PAL_BattleMakeScene();
      PAL_BattleFadeScene();
   }
}

VOID
PAL_BattleUpdateFighters(
   VOID
)
/*++
  Purpose:

    Update players' and enemies' gestures and locations in battle.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int        i;
   WORD       wPlayerRole;

   //
   // Update the gesture for all players
   //
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

      if(!g_Battle.rgPlayer[i].fDefending)
         g_Battle.rgPlayer[i].pos = g_Battle.rgPlayer[i].posOriginal;
      g_Battle.rgPlayer[i].iColorShift = 0;

      if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0)
      {
         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] == 0)
         {
            g_Battle.rgPlayer[i].wCurrentFrame = 2; // dead
         }
         else
         {
            g_Battle.rgPlayer[i].wCurrentFrame = 0; // puppet
         }
      }
      else
      {
         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] != 0 ||
            PAL_IsPlayerDying(wPlayerRole))
         {
            g_Battle.rgPlayer[i].wCurrentFrame = 1;
         }
#ifndef PAL_CLASSIC
         else if (g_Battle.rgPlayer[i].state == kFighterAct &&
            g_Battle.rgPlayer[i].action.ActionType == kBattleActionMagic &&
            !g_Battle.fEnemyCleared)
         {
            //
            // Player is using a magic
            //
            g_Battle.rgPlayer[i].wCurrentFrame = 5;
         }
#endif
         else if (g_Battle.rgPlayer[i].fDefending && !g_Battle.fEnemyCleared)
         {
            g_Battle.rgPlayer[i].wCurrentFrame = 3;
         }
         else
         {
            g_Battle.rgPlayer[i].wCurrentFrame = 0;
         }
      }
   }

   //
   // Update the gesture for all enemies
   //
   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }

      g_Battle.rgEnemy[i].pos = g_Battle.rgEnemy[i].posOriginal;
      g_Battle.rgEnemy[i].iColorShift = 0;

      if (g_Battle.rgEnemy[i].rgwStatus[kStatusSleep] > 0 ||
         g_Battle.rgEnemy[i].rgwStatus[kStatusParalyzed] > 0)
      {
         g_Battle.rgEnemy[i].wCurrentFrame = 0;
         continue;
      }

      if (--g_Battle.rgEnemy[i].e.wIdleAnimSpeed == 0)
      {
         g_Battle.rgEnemy[i].wCurrentFrame++;
         g_Battle.rgEnemy[i].e.wIdleAnimSpeed =
            gpGlobals->g.lprgEnemy[gpGlobals->g.rgObject[g_Battle.rgEnemy[i].wObjectID].enemy.wEnemyID].wIdleAnimSpeed;
      }

      if (g_Battle.rgEnemy[i].wCurrentFrame >= g_Battle.rgEnemy[i].e.wIdleFrames)
      {
         g_Battle.rgEnemy[i].wCurrentFrame = 0;
      }
   }
}

VOID
PAL_BattlePlayerCheckReady(
   VOID
)
/*++
  Purpose:

    Check if there are player who is ready.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   float   flMax = 0;
   int     iMax = 0, i;

   //
   // Start the UI for the fastest and ready player
   //
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      if (g_Battle.rgPlayer[i].state == kFighterCom ||
         (g_Battle.rgPlayer[i].state == kFighterAct && g_Battle.rgPlayer[i].action.ActionType == kBattleActionCoopMagic))
      {
         flMax = 0;
         break;
      }
      else if (g_Battle.rgPlayer[i].state == kFighterWait)
      {
         if (g_Battle.rgPlayer[i].flTimeMeter > flMax)
         {
            iMax = i;
            flMax = g_Battle.rgPlayer[i].flTimeMeter;
         }
      }
   }

   if (flMax >= 100.0f)
   {
      g_Battle.rgPlayer[iMax].state = kFighterCom;
      g_Battle.rgPlayer[iMax].fDefending = FALSE;
   }
}

VOID
PAL_BattleStartFrame(
   VOID
)
/*++
  Purpose:

    Called once per video frame in battle.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int                      i, j;
   WORD                     wPlayerRole;
   WORD                     wDexterity;
   BOOL                     fOnlyPuppet = TRUE;

#ifndef PAL_CLASSIC
   FLOAT                    flMax;
   BOOL                     fMoved = FALSE;
   SHORT                    sMax, sMaxIndex;
#endif

   if (!g_Battle.fEnemyCleared)
   {
      PAL_BattleUpdateFighters();
   }

   //
   // Update the scene
   //
   PAL_BattleMakeScene();
   VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

   //
   // Check if the battle is over
   //
   if (g_Battle.fEnemyCleared)
   {
      //
      // All enemies are cleared. Won the battle.
      //
      g_Battle.BattleResult = kBattleResultWon;
      AUDIO_PlaySound(0);
      return;
   }
   else
   {
      BOOL fEnded = TRUE;

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

         if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] != 0)
         {
            fOnlyPuppet = FALSE;
            fEnded = FALSE;
            break;
         }
         else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] != 0)
         {
            fOnlyPuppet = FALSE;
         }
      }

      if (fEnded)
      {
         //
         // All players are dead. Lost the battle.
         //
         g_Battle.BattleResult = kBattleResultLost;
         return;
      }
   }

#ifndef PAL_CLASSIC
   //
   // Check for hiding status
   //
   if (g_Battle.iHidingTime > 0)
   {
      if (PAL_GetTimeChargingSpeed(9999) > 0)
      {
         g_Battle.iHidingTime--;
      }

      if (g_Battle.iHidingTime == 0)
      {
         VIDEO_BackupScreen(g_Battle.lpSceneBuf);
         PAL_BattleMakeScene();
         PAL_BattleFadeScene();
      }
   }

   //
   // Run the logic for all enemies
   //
   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }

      if (g_Battle.rgEnemy[i].fTurnStart)
      {
         g_Battle.rgEnemy[i].wScriptOnTurnStart =
            PAL_RunTriggerScript(g_Battle.rgEnemy[i].wScriptOnTurnStart, i);

         g_Battle.rgEnemy[i].fTurnStart = FALSE;
         fMoved = TRUE;
      }
   }

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      if (g_Battle.rgEnemy[i].wObjectID == 0)
      {
         continue;
      }

      switch (g_Battle.rgEnemy[i].state)
      {
      case kFighterWait:
         flMax = PAL_GetTimeChargingSpeed(PAL_GetEnemyDexterity(i));
         flMax /= (gpGlobals->fAutoBattle ? 2 : 1);

         if (flMax != 0)
         {
            g_Battle.rgEnemy[i].flTimeMeter += flMax;

            if (g_Battle.rgEnemy[i].flTimeMeter > 100 && flMax > 0)
            {
               if (g_Battle.iHidingTime == 0)
               {
                  g_Battle.rgEnemy[i].state = kFighterCom;
               }
               else
               {
                  g_Battle.rgEnemy[i].flTimeMeter = 0;
               }
            }
         }
         break;

      case kFighterCom:
         g_Battle.rgEnemy[i].wScriptOnReady =
            PAL_RunTriggerScript(g_Battle.rgEnemy[i].wScriptOnReady, i);
         g_Battle.rgEnemy[i].state = kFighterAct;
         fMoved = TRUE;
         break;

      case kFighterAct:
         if (!fMoved && (PAL_GetTimeChargingSpeed(9999) > 0 || g_Battle.rgEnemy[i].fDualMove) && !fOnlyPuppet)
         {
            fMoved = TRUE;

            g_Battle.fEnemyMoving = TRUE;

            g_Battle.rgEnemy[i].fDualMove =
               (!g_Battle.rgEnemy[i].fFirstMoveDone &&
                  (g_Battle.rgEnemy[i].e.wDualMove >= 2 ||
                     (g_Battle.rgEnemy[i].e.wDualMove != 0 && RandomLong(0, 1))));

            PAL_BattleEnemyPerformAction(i);

            g_Battle.rgEnemy[i].flTimeMeter = 0;
            g_Battle.rgEnemy[i].state = kFighterWait;
            g_Battle.fEnemyMoving = FALSE;

            if (g_Battle.rgEnemy[i].fDualMove)
            {
               g_Battle.rgEnemy[i].flTimeMeter = 100;
               g_Battle.rgEnemy[i].state = kFighterCom;
               g_Battle.rgEnemy[i].fFirstMoveDone = TRUE;
            }
            else
            {
               g_Battle.rgEnemy[i].fFirstMoveDone = FALSE;
               g_Battle.rgEnemy[i].fTurnStart = TRUE;
            }
         }
         break;
      }
   }

   //
   // Update the battle UI
   //
   PAL_BattleUIUpdate();

   //
   // Run the logic for all players
   //
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

      //
      // Skip dead players
      //
      if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 &&
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] == 0)
      {
         g_Battle.rgPlayer[i].state = kFighterWait;
         g_Battle.rgPlayer[i].flTimeMeter = 0;
         g_Battle.rgPlayer[i].flTimeSpeedModifier = 1.0f;
         g_Battle.rgPlayer[i].sTurnOrder = -1;
         continue;
      }

      switch (g_Battle.rgPlayer[i].state)
      {
      case kFighterWait:
         wDexterity = PAL_GetPlayerActualDexterity(wPlayerRole);
         g_Battle.rgPlayer[i].flTimeMeter +=
            PAL_GetTimeChargingSpeed(wDexterity) * g_Battle.rgPlayer[i].flTimeSpeedModifier;
         break;

      case kFighterCom:
         break;

      case kFighterAct:
         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] > 0)
         {
            g_Battle.rgPlayer[i].action.ActionType = kBattleActionPass;
            g_Battle.rgPlayer[i].action.flRemainingTime = 0;
         }
         else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] > 0)
         {
            g_Battle.rgPlayer[i].action.ActionType =
               (PAL_IsPlayerDying(wPlayerRole) ? kBattleActionPass : kBattleActionAttackMate);
            g_Battle.rgPlayer[i].action.flRemainingTime = 0;
         }
         else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] > 0 &&
            g_Battle.rgPlayer[i].action.ActionType == kBattleActionMagic)
         {
            g_Battle.rgPlayer[i].action.flRemainingTime = 0;
         }

         wDexterity = PAL_GetPlayerActualDexterity(wPlayerRole);
         g_Battle.rgPlayer[i].action.flRemainingTime -= PAL_GetTimeChargingSpeed(wDexterity);

         if (g_Battle.rgPlayer[i].action.flRemainingTime <= 0 &&
            g_Battle.rgPlayer[i].sTurnOrder == -1)
         {
	        sMax = -1;

	        for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
	        {
		       if (g_Battle.rgPlayer[j].sTurnOrder > sMax)
		       {
			      sMax = g_Battle.rgPlayer[j].sTurnOrder;
		       }
	        }

	        g_Battle.rgPlayer[i].sTurnOrder = sMax + 1;
         }

         break;
      }
   }

   //
   // Preform action for player
   //
   if (!fMoved)
   {
      sMax = 9999;
      sMaxIndex = -1;

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

         //
         // Skip dead players
         //
         if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 &&
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] == 0)
         {
            continue;
         }

         if (g_Battle.rgPlayer[i].state == kFighterAct &&
            g_Battle.rgPlayer[i].sTurnOrder != -1 &&
            g_Battle.rgPlayer[i].sTurnOrder < sMax)
         {
	        sMax = g_Battle.rgPlayer[i].sTurnOrder;
	        sMaxIndex = i;
         }
      }

      if (sMaxIndex != -1)
      {
         //
         // Perform the action for this player.
         //
         PAL_BattlePlayerPerformAction(sMaxIndex);

         g_Battle.rgPlayer[sMaxIndex].flTimeMeter = 0;
         g_Battle.rgPlayer[sMaxIndex].flTimeSpeedModifier = 1.0f;
         g_Battle.rgPlayer[sMaxIndex].sTurnOrder = -1;
      }
   }
#else
   if (g_Battle.Phase == kBattlePhaseSelectAction)
   {
      if (g_Battle.UI.state == kBattleUIWait)
      {
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

            //
            // Don't select action for this player if player is KO'ed,
            // sleeped, confused or paralyzed
            //
            if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 ||
               gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] ||
               gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] ||
               gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed])
            {
               continue;
            }

            //
            // Start the menu for the first player whose action is not
            // yet selected
            //
            if (g_Battle.rgPlayer[i].state == kFighterWait)
            {
               g_Battle.wMovingPlayerIndex = i;
               g_Battle.rgPlayer[i].state = kFighterCom;
               PAL_BattleUIPlayerReady(i);
               break;
            }
            else if (g_Battle.rgPlayer[i].action.ActionType == kBattleActionCoopMagic)
            {
               //
               // Skip other players if someone selected coopmagic
               //
               i = gpGlobals->wMaxPartyMemberIndex + 1;
               break;
            }
         }

         if (i > gpGlobals->wMaxPartyMemberIndex)
         {
            //
            // Backup all actions once not repeating.
            //
            if (!g_Battle.fRepeat)
            {
               for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
               {
                  g_Battle.rgPlayer[i].prevAction = g_Battle.rgPlayer[i].action;
               }
            }

            //
            // actions for all players are decided. fill in the action queue.
            //
            g_Battle.fRepeat = FALSE;
            g_Battle.fForce = FALSE;
            g_Battle.fFlee = FALSE;
            g_Battle.fPrevAutoAtk = g_Battle.UI.fAutoAttack;
            g_Battle.fPrevPlayerAutoAtk = FALSE;

            g_Battle.iCurAction = 0;

            for (i = 0; i < MAX_ACTIONQUEUE_ITEMS; i++)
            {
               g_Battle.ActionQueue[i].wIndex = 0xFFFF;
               g_Battle.ActionQueue[i].fIsSecond = FALSE;
               g_Battle.ActionQueue[i].wDexterity = 0xFFFF;
            }

            j = 0;

            //
            // Put all enemies into action queue
            //
            for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
            {
               if (g_Battle.rgEnemy[i].wObjectID == 0)
               {
                  continue;
               }

               g_Battle.ActionQueue[j].fIsEnemy = TRUE;
               g_Battle.ActionQueue[j].wIndex = i;
               g_Battle.ActionQueue[j].fIsSecond = FALSE;
               g_Battle.ActionQueue[j].wDexterity = PAL_GetEnemyDexterity(i);
               g_Battle.ActionQueue[j].wDexterity *= RandomFloat(0.9f, 1.1f);

               j++;

               if (g_Battle.rgEnemy[i].e.wDualMove)
               {
                  g_Battle.ActionQueue[j].fIsEnemy = TRUE;
                  g_Battle.ActionQueue[j].wIndex = i;
                  g_Battle.ActionQueue[j].fIsSecond = FALSE;
                  g_Battle.ActionQueue[j].wDexterity = PAL_GetEnemyDexterity(i);
                  g_Battle.ActionQueue[j].wDexterity *= RandomFloat(0.9f, 1.1f);

                  if(g_Battle.ActionQueue[j].wDexterity <= g_Battle.ActionQueue[j-1].wDexterity)
                      g_Battle.ActionQueue[j].fIsSecond = TRUE;
                  else
                      g_Battle.ActionQueue[j-1].fIsSecond = TRUE;

                  j++;
               }
            }

            //
            // Put all players into action queue
            //
            for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
            {
               wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

               g_Battle.ActionQueue[j].fIsEnemy = FALSE;
               g_Battle.ActionQueue[j].wIndex = i;

               if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 ||
                  gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] > 0 ||
                  gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] > 0)
               {
                  //
                  // players who are unable to move should attack physically if recovered
                  // in the same turn
                  //
                  g_Battle.ActionQueue[j].wDexterity = 0;
                  g_Battle.rgPlayer[i].action.ActionType = kBattleActionAttack;
                  g_Battle.rgPlayer[i].action.wActionID = 0;
                  g_Battle.rgPlayer[i].state = kFighterAct;
               }
               else
               {
                  wDexterity = PAL_GetPlayerActualDexterity(wPlayerRole);

                  if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] > 0)
                  {
                     g_Battle.rgPlayer[i].action.ActionType = kBattleActionAttack;
                     g_Battle.rgPlayer[i].action.wActionID = 0; //avoid be deduced to autoattack
                     g_Battle.rgPlayer[i].state = kFighterAct;
                  }

                  switch (g_Battle.rgPlayer[i].action.ActionType)
                  {
                  case kBattleActionCoopMagic:
                     wDexterity *= 10;
                     break;

                  case kBattleActionDefend:
                     wDexterity *= 5;
                     break;

                  case kBattleActionMagic:
                     {
                        WORD wActID = g_Battle.rgPlayer[i].action.wActionID;
                        if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wActID))
                        {
                           const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(wActID));
                           if (def != NULL && !def->fToEnemy)
                           {
                              wDexterity *= 3;
                           }
                        }
                        else if ((gpGlobals->g.rgObject[wActID].magic.wFlags & kMagicFlagUsableToEnemy) == 0)
                        {
                           wDexterity *= 3;
                        }
                     }
                     break;

                  case kBattleActionFlee:
                     wDexterity /= 2;
                     break;

                  case kBattleActionUseItem:
                     wDexterity *= 3;
                     break;

                  default:
                     break;
                  }

                  if (PAL_IsPlayerDying(wPlayerRole))
                  {
                     wDexterity /= 2;
                  }

                  wDexterity *= RandomFloat(0.9f, 1.1f);

                  g_Battle.ActionQueue[j].wDexterity = wDexterity;
               }

               j++;
            }

            //
            // Sort the action queue by dexterity value
            //
            for (i = 0; i < MAX_ACTIONQUEUE_ITEMS; i++)
            {
               for (j = i; j < MAX_ACTIONQUEUE_ITEMS; j++)
               {
                  if ((SHORT)g_Battle.ActionQueue[i].wDexterity < (SHORT)g_Battle.ActionQueue[j].wDexterity)
                  {
                     ACTIONQUEUE t = g_Battle.ActionQueue[i];
                     g_Battle.ActionQueue[i] = g_Battle.ActionQueue[j];
                     g_Battle.ActionQueue[j] = t;
                  }
               }
            }

            //
            // Perform the actions
            //
            g_Battle.Phase = kBattlePhasePerformAction;
         }
      }
   }
   else
   {
      //
      // Are all actions finished?
      //
      if (g_Battle.iCurAction >= MAX_ACTIONQUEUE_ITEMS ||
         g_Battle.ActionQueue[g_Battle.iCurAction].wDexterity == 0xFFFF)
      {
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            g_Battle.rgPlayer[i].fDefending = FALSE;
            //
            // Restore player pos from MANUAL defending
            //
            g_Battle.rgPlayer[i].pos = g_Battle.rgPlayer[i].posOriginal;
         }

         //
         // Run poison scripts
         //
         PAL_BattleBackupStat();

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

            for (j = 0; j < MAX_POISONS; j++)
            {
               if (gpGlobals->rgPoisonStatus[j][i].wPoisonID != 0)
               {
                  gpGlobals->rgPoisonStatus[j][i].wPoisonScript =
                     PAL_RunTriggerScript(gpGlobals->rgPoisonStatus[j][i].wPoisonScript, wPlayerRole);
               }
            }

            //
            // Update statuses
            //
            for (j = 0; j < kStatusAll; j++)
            {
               if (gpGlobals->rgPlayerStatus[wPlayerRole][j] > 0)
               {
                  gpGlobals->rgPlayerStatus[wPlayerRole][j]--;
               }
            }

            if (PAL_SkillRedesignEnabled())
            {
               INT iRegenHeal = 0;
               BOOL fRegenCrit = FALSE;
               PAL_ItemTickPlayerTurnEnd(wPlayerRole);
               PAL_SkillTickPlayerTurnEnd(wPlayerRole, &iRegenHeal, &fRegenCrit);
               if (iRegenHeal > 0 && gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
               {
                  WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
                  INT iScaled = PAL_EquipScaleHealReceived(wPlayerRole, iRegenHeal);
                  DWORD dwNewHP = (DWORD)gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] + (DWORD)iScaled;
                  gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
               }
               if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
               {
                  INT iGourdHP = 0, iGourdMP = 0, iGourdSP = 0;
                  WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
                  WORD wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole];
                  PAL_EquipCalcGourdTurnRegen(wPlayerRole, wMaxHP, wMaxMP, &iGourdHP, &iGourdMP, &iGourdSP);
                  if (iGourdHP > 0)
                  {
                     DWORD dwNewHP = (DWORD)gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] + (DWORD)iGourdHP;
                     gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
                  }
                  if (iGourdMP > 0)
                  {
                     DWORD dwNewMP = (DWORD)gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] + (DWORD)iGourdMP;
                     gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] = (WORD)((dwNewMP > wMaxMP) ? wMaxMP : dwNewMP);
                  }
                  if (iGourdSP > 0)
                  {
                     PAL_SkillAddPlayerSP(wPlayerRole, iGourdSP);
                  }
               }
            }
         }

         for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
         {
            for (j = 0; j < MAX_POISONS; j++)
            {
               if (g_Battle.rgEnemy[i].rgPoisons[j].wPoisonID != 0)
               {
                  g_Battle.rgEnemy[i].rgPoisons[j].wPoisonScript =
                     PAL_RunTriggerScript(g_Battle.rgEnemy[i].rgPoisons[j].wPoisonScript, (WORD)i);
               }
            }

            if (PAL_SkillRedesignEnabled() && g_Battle.rgEnemy[i].wObjectID != 0 &&
                (SHORT)g_Battle.rgEnemy[i].e.wHealth > 0)
            {
               INT iBleedDmg = 0;
               PAL_SkillTickEnemyTurnEnd((WORD)i, &iBleedDmg);
               if (iBleedDmg > 0)
               {
                  g_Battle.rgEnemy[i].e.wHealth -= (SHORT)iBleedDmg;
               }
            }

            //
            // Update statuses
            //
            for (j = 0; j < kStatusAll; j++)
            {
               if (g_Battle.rgEnemy[i].rgwStatus[j] > 0)
               {
                  g_Battle.rgEnemy[i].rgwStatus[j]--;
               }
            }
         }

         PAL_BattlePostActionCheck(FALSE);
         if (PAL_BattleDisplayStatChange())
         {
            PAL_BattleDelay(8, 0, TRUE);
         }

         if (PAL_SkillRedesignEnabled() && g_SkillBattle.fDummyBattle)
         {
            BOOL fHealed = FALSE;
            PAL_BattleBackupStat();
            for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
            {
               if (g_Battle.rgEnemy[i].wObjectID != 0 && g_Battle.rgEnemy[i].e.wHealth < 30000)
               {
                  g_Battle.rgEnemy[i].e.wHealth = 30000;
                  fHealed = TRUE;
               }
            }
            if (fHealed && PAL_BattleDisplayStatChange())
            {
               PAL_BattleDelay(5, 0, TRUE);
            }
         }

         if (g_Battle.iHidingTime > 0)
         {
            if (--g_Battle.iHidingTime == 0)
            {
               VIDEO_BackupScreen(g_Battle.lpSceneBuf);
               PAL_BattleMakeScene();
               PAL_BattleFadeScene();
            }
         }

         if (g_Battle.iHidingTime == 0)
         {
            for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
            {
               if (g_Battle.rgEnemy[i].wObjectID == 0)
               {
                  continue;
               }

               g_Battle.rgEnemy[i].wScriptOnTurnStart =
                  PAL_RunTriggerScript(g_Battle.rgEnemy[i].wScriptOnTurnStart, i);
            }
         }

         //
         // Clear all item-using records
         //
         for (i = 0; i < MAX_INVENTORY; i++)
         {
            gpGlobals->rgInventory[i].nAmountInUse = 0;
         }

         //
         // Proceed to next turn...
         //
         g_Battle.Phase = kBattlePhaseSelectAction;
#ifdef PAL_CLASSIC
         g_Battle.fThisTurnCoop = FALSE;
#endif
      }
      else
      {
         i = g_Battle.ActionQueue[g_Battle.iCurAction].wIndex;

         if (g_Battle.ActionQueue[g_Battle.iCurAction].fIsEnemy)
         {
            if (g_Battle.iHidingTime == 0 && !fOnlyPuppet &&
               g_Battle.rgEnemy[i].wObjectID != 0)
            {
               g_Battle.rgEnemy[i].wScriptOnReady =
                  PAL_RunTriggerScript(g_Battle.rgEnemy[i].wScriptOnReady, i);

               g_Battle.fEnemyMoving = TRUE;
               PAL_BattleEnemyPerformAction(i);
               g_Battle.fEnemyMoving = FALSE;
            }
         }
         else if (g_Battle.rgPlayer[i].state == kFighterAct)
         {
            wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;

            if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0)
            {
               if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] == 0)
               {
                  g_Battle.rgPlayer[i].action.ActionType = kBattleActionPass;
               }
            }
            else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] > 0 ||
               gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] > 0)
            {
               g_Battle.rgPlayer[i].action.ActionType = kBattleActionPass;
            }
            else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] > 0)
            {
               g_Battle.rgPlayer[i].action.ActionType =
                  (PAL_IsPlayerDying(wPlayerRole) ? kBattleActionPass : kBattleActionAttackMate);
            }
            else if (g_Battle.rgPlayer[i].action.ActionType == kBattleActionAttack &&
               g_Battle.rgPlayer[i].action.wActionID != 0)
            {
               g_Battle.fPrevPlayerAutoAtk = TRUE;
            }
            else if (g_Battle.fPrevPlayerAutoAtk)
            {
               g_Battle.UI.wCurPlayerIndex = i;
               g_Battle.UI.iSelectedIndex = g_Battle.rgPlayer[i].action.sTarget;
               g_Battle.UI.wActionType = kBattleActionAttack;
               PAL_BattleCommitAction(FALSE);
            }

            //
            // Perform the action for this player.
            //
            g_Battle.wMovingPlayerIndex = i;
            PAL_BattlePlayerPerformAction(i);
         }

         g_Battle.iCurAction++;
      }
   }

   //
   // The R and F keys and Fleeing should affect all players
   //
   if (g_Battle.UI.MenuState == kBattleMenuMain &&
      g_Battle.UI.state == kBattleUISelectMove)
   {
      if (g_InputState.dwKeyPress & kKeyRepeat)
      {
         g_Battle.fRepeat = TRUE;
         g_Battle.UI.fAutoAttack = g_Battle.fPrevAutoAtk;
      }
      else if ((g_InputState.dwKeyPress & kKeyForce) && !PAL_SkillRedesignEnabled())
      {
         g_Battle.fForce = TRUE;
      }
   }

   if (g_Battle.fRepeat)
   {
      g_InputState.dwKeyPress = kKeyRepeat;
   }
   else if (g_Battle.fForce)
   {
      g_InputState.dwKeyPress = kKeyForce;
   }
   else if (g_Battle.fFlee)
   {
      g_InputState.dwKeyPress = kKeyFlee;
   }

   //
   // Update the battle UI
   //
   PAL_BattleUIUpdate();

#endif
}

VOID
PAL_BattleCommitAction(
   BOOL           fRepeat
)
/*++
  Purpose:

    Commit the action which the player decided.

  Parameters:

    [IN]  fRepeat - TRUE if repeat the last action.

  Return value:

    None.

--*/
{
   WORD      w;

   if (!fRepeat)
   {
      //clear action cache first; avoid cache pollution
      memset(&g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action,0,sizeof(g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action));
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType =
         g_Battle.UI.wActionType;
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget =
         (SHORT)g_Battle.UI.iSelectedIndex;

      if (g_Battle.UI.wActionType == kBattleActionAttack)
      {
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID =
            (g_Battle.UI.fAutoAttack ? 1 : 0);
      }
      else
      {
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID =
            g_Battle.UI.wObjectID;
	  }
#ifndef PAL_CLASSIC
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].prevAction =
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action;
#endif
   }
   else
   {
      SHORT target = g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget;
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action =
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].prevAction;
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget = target;

      if (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType == kBattleActionPass)
      {
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType = kBattleActionAttack;
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID = 0;
         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget = -1;
      }
   }

   //
   // Check if the action is valid
   //
   switch (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType)
   {
   case kBattleActionMagic:
      w = g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID;
      if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(w))
      {
         WORD wRole = gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole;
         SKILLID sid = PAL_SkillIDFromObjectID(w);
         const SKILLDEF *def = PAL_SkillGetDef(sid);

         if (def == NULL || !PAL_SkillCanAfford(sid, wRole) ||
            !PAL_SkillCheckWeaponReqForRole(wRole, def->weaponReq))
         {
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType = kBattleActionDefend;
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID = 0;
         }
         break;
      }
      w = gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[w].magic.wMagicNumber].wCostMP;

      if (gpGlobals->g.PlayerRoles.rgwMP[gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole] < w)
      {
         w = g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID;
         w = gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[w].magic.wMagicNumber].wType;
         if (w == kMagicTypeApplyToPlayer || w == kMagicTypeApplyToParty ||
            w == kMagicTypeTrance)
         {
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType = kBattleActionDefend;
         }
         else
         {
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType = kBattleActionAttack;
            if (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget == -1)
            {
               g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.sTarget = 0;
            }
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID = 0;
         }
      }
      break;

#ifdef PAL_CLASSIC
   case kBattleActionUseItem:
      if ((gpGlobals->g.rgObject[g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID].item.wFlags & kItemFlagConsuming) == 0)
      {
         break;
      }

   case kBattleActionThrowItem:
      for (w = 0; w < MAX_INVENTORY; w++)
      {
         if (gpGlobals->rgInventory[w].wItem == g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID)
         {
            gpGlobals->rgInventory[w].nAmountInUse++;
            break;
         }
      }
      break;
#endif

   default:
      break;
   }

#ifndef PAL_CLASSIC
   //
   // Calculate the waiting time for the action
   //
   switch (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType)
   {
   case kBattleActionMagic:
      {
         LPMAGIC      p;
         WORD         wCostMP;

         //
         // The base casting time of magic is set to the MP costed
         //
         w = g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID;
         if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(w))
         {
            WORD wRole = gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole;
            WORD wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wRole];
            SKILLID sid = PAL_SkillIDFromObjectID(w);
            const SKILLDEF *def = PAL_SkillGetDef(sid);
            SKILLCOSTTYPE costType = PAL_SkillGetCostType(sid);
            if (wLevel == 0) wLevel = 1;
            if (costType == kSkillCostSP)
            {
               // Physical SP skills cast faster than heavy spells
               wCostMP = PAL_SkillGetResourceCost(sid, wLevel, gpGlobals->g.PlayerRoles.rgwMaxHP[wRole]) / 2;
            }
            else if (costType == kSkillCostShieldHP)
            {
               wCostMP = (def != NULL && def->tier == kSkillTierUltimate) ? 55 : 18;
            }
            else
            {
               wCostMP = PAL_SkillGetCostMP(sid, wLevel);
            }
            if (def != NULL)
            {
               if (def->tier == kSkillTierHeal || def->tier == kSkillTierBuff)
               {
                  wCostMP /= 3;
               }
               else if (def->tier == kSkillTierUltimate || def->tier == kSkillTierSpecial)
               {
                  if (wCostMP > 90) wCostMP = 90;
               }
            }
            g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.flRemainingTime = (FLOAT)(wCostMP + 5);
            break;
         }
         p = &(gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[w].magic.wMagicNumber]);
         wCostMP = p->wCostMP;

         if (wCostMP == 1)
         {
            if (p->wType == kMagicTypeSummon)
            {
               //
               // The Wine God is an ultimate move which should take long
               //
               wCostMP = 175;
            }
         }
         else if (p->wType == kMagicTypeApplyToPlayer || p->wType == kMagicTypeApplyToParty ||
            p->wType == kMagicTypeTrance)
         {
            //
            // Healing magics should take shorter
            //
            wCostMP /= 3;
         }

         g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.flRemainingTime = wCostMP + 5;
      }
      break;

   case kBattleActionAttack:
   case kBattleActionFlee:
   case kBattleActionUseItem:
   case kBattleActionThrowItem:
   default:
      //
      // Other actions take no time
      //
      g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.flRemainingTime = 0;
      break;
   }
#else
   if (g_Battle.UI.wActionType == kBattleActionFlee)
   {
      g_Battle.fFlee = TRUE;
   }
#endif

   g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].state = kFighterAct;
   g_Battle.UI.state = kBattleUIWait;

#ifndef PAL_CLASSIC
   if (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.flRemainingTime <= 0)
   {
	  SHORT sMax = -1;

	  for (w = 0; w <= gpGlobals->wMaxPartyMemberIndex; w++)
	  {
		 if (g_Battle.rgPlayer[w].sTurnOrder > sMax)
		 {
			sMax = g_Battle.rgPlayer[w].sTurnOrder;
		 }
	  }

	  g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].sTurnOrder = sMax + 1;
   }
   else
   {
	  g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].sTurnOrder = -1;
   }
#endif
}

static VOID
PAL_BattleShowPlayerAttackAnim(
   WORD        wPlayerIndex,
   BOOL        fCritical
)
/*++
  Purpose:

    Show the physical attack effect for player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  fCritical - TRUE if this is a critical hit.

  Return value:

    None.

--*/
{
   WORD wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
   SHORT sTarget = g_Battle.rgPlayer[wPlayerIndex].action.sTarget;

   int index, i, j;
   int enemy_x = 0, enemy_y = 0, enemy_h = 0, x, y, dist = 0;

   DWORD dwTime;

   if (sTarget != -1)
   {
      enemy_x = PAL_X(g_Battle.rgEnemy[sTarget].pos);
      enemy_y = PAL_Y(g_Battle.rgEnemy[sTarget].pos);

      enemy_h = PAL_RLEGetHeight(PAL_SpriteGetFrame(g_Battle.rgEnemy[sTarget].lpSprite, g_Battle.rgEnemy[sTarget].wCurrentFrame));

      if (sTarget >= 3)
      {
         dist = (sTarget - wPlayerIndex) * 8;
      }
   }
   else
   {
      enemy_x = 150;
      enemy_y = 100;
   }

   index = gpGlobals->g.rgwBattleEffectIndex[PAL_GetPlayerBattleSprite(wPlayerRole)][1];
   index *= 3;

   //
   // Play the attack voice
   //
   if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
   {
      if (!fCritical)
      {
         AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwAttackSound[wPlayerRole]);
      }
      else
      {
         AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwCriticalSound[wPlayerRole]);
      }
   }

   //
   // Show the animation
   //
   x = enemy_x - dist + 64;
   y = enemy_y + dist + 20;

   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 8;
   if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] > 0 && PAL_PlayerCanAttackAll(wPlayerRole))
   {
       x = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][wPlayerIndex][0] - 8;
       y = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][wPlayerIndex][1] - 4;

       if (g_Battle.rgPlayer[wPlayerIndex].fSecondAttack == FALSE)
       {
           g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
       }
       if (g_Battle.rgPlayer[wPlayerIndex].fSecondAttack == TRUE)
       {
           g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x - 12, y - 8);
       }
   }
   else
       g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);

   PAL_BattleDelay(2, 0, TRUE);

   x -= 10;
   y -= 2;
   if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] > 0 && PAL_PlayerCanAttackAll(wPlayerRole))
   {
       x = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][wPlayerIndex][0] - 8;
       y = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][wPlayerIndex][1] - 4;

       if (g_Battle.rgPlayer[wPlayerIndex].fSecondAttack == FALSE)
       {
           g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
       }
       if (g_Battle.rgPlayer[wPlayerIndex].fSecondAttack == TRUE)
       {
           g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x - 12, y - 8);
       }
   }
   else
       g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);

   PAL_BattleDelay(1, 0, TRUE);

   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 9;
   x -= 16;
   y -= 4;

   AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwWeaponSound[wPlayerRole]);

   x = enemy_x;
   y = enemy_y - enemy_h / 3 + 10;

   dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

   for (i = 0; i < 3; i++)
   {
      LPCBITMAPRLE b = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, index++);

      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

      //
      // Update the gesture of enemies.
      //
      for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
      {
         if (g_Battle.rgEnemy[j].wObjectID == 0 ||
            g_Battle.rgEnemy[j].rgwStatus[kStatusSleep] > 0 ||
            g_Battle.rgEnemy[j].rgwStatus[kStatusParalyzed] > 0)
         {
            continue;
         }

         if (--g_Battle.rgEnemy[j].e.wIdleAnimSpeed == 0)
         {
            g_Battle.rgEnemy[j].wCurrentFrame++;
            g_Battle.rgEnemy[j].e.wIdleAnimSpeed =
               gpGlobals->g.lprgEnemy[gpGlobals->g.rgObject[g_Battle.rgEnemy[j].wObjectID].enemy.wEnemyID].wIdleAnimSpeed;
         }

         if (g_Battle.rgEnemy[j].wCurrentFrame >= g_Battle.rgEnemy[j].e.wIdleFrames)
         {
            g_Battle.rgEnemy[j].wCurrentFrame = 0;
         }
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (PAL_PlayerCanAttackAll(wPlayerRole))
      {
          for (j = 0; j < MAX_ENEMIES_IN_TEAM; j++)
          {
              if (g_Battle.rgEnemy[j].wObjectID != 0)
              {
                  x = gpGlobals->g.EnemyPos.pos[j][g_Battle.wMaxEnemyIndex].x;
                  y = gpGlobals->g.EnemyPos.pos[j][g_Battle.wMaxEnemyIndex].y;
                  y += g_Battle.rgEnemy[j].e.wYPosOffset;

                  PAL_RLEBlitToSurface(b, gpScreen, PAL_XY(x - PAL_RLEGetWidth(b) / 2, y - PAL_RLEGetHeight(b)));
              }
          }
      }
      else
          PAL_RLEBlitToSurface(b, gpScreen, PAL_XY(x - PAL_RLEGetWidth(b) / 2, y - PAL_RLEGetHeight(b)));

      x -= 16;
      y += 16;

      PAL_BattleUIUpdate();

      if (i == 0)
      {
         if (sTarget == -1)
         {
            for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
            {
               g_Battle.rgEnemy[j].iColorShift = 6;
            }
         }
         else
         {
            g_Battle.rgEnemy[sTarget].iColorShift = 6;
         }

         PAL_BattleDisplayStatChange();
         PAL_BattleBackupStat();
      }

      VIDEO_UpdateScreen(NULL);

      if (i == 1)
      {
         g_Battle.rgPlayer[wPlayerIndex].pos =
            PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) + 2,
                   PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) + 1);
      }
   }

   dist = 8;

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      g_Battle.rgEnemy[i].iColorShift = 0;
   }

   if (sTarget == -1)
   {
      for (i = 0; i < 3; i++)
      {
         for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
         {
            x = PAL_X(g_Battle.rgEnemy[j].pos);
            y = PAL_Y(g_Battle.rgEnemy[j].pos);

            x -= dist;
//            y -= dist / 2;
            g_Battle.rgEnemy[j].pos = PAL_XY(x, y);
         }

         PAL_BattleDelay(1, 0, TRUE);
         dist /= -2;
      }
   }
   else
   {
      x = PAL_X(g_Battle.rgEnemy[sTarget].pos);
      y = PAL_Y(g_Battle.rgEnemy[sTarget].pos);

      for (i = 0; i < 3; i++)
      {
         x -= dist;
         dist /= -2;
         y += dist;
         g_Battle.rgEnemy[sTarget].pos = PAL_XY(x, y);

         PAL_BattleDelay(1, 0, TRUE);
      }
   }
}

static VOID
PAL_BattleShowPlayerUseItemAnim(
   WORD         wPlayerIndex,
   WORD         wObjectID,
   SHORT        sTarget
)
/*++
  Purpose:

    Show the "use item" effect for player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  wObjectID - the object ID of the item to be used.

    [IN]  sTarget - the target player of the action.

  Return value:

    None.

--*/
{
   int i, j;

   PAL_BattleDelay(4, 0, TRUE);

   g_Battle.rgPlayer[wPlayerIndex].pos =
      PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - 15,
             PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - 7);

   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 5;

   AUDIO_PlaySound(28);

   for (i = 0; i <= 6; i++)
   {
      if (sTarget == -1)
      {
         for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
         {
            g_Battle.rgPlayer[j].iColorShift = i;
         }
      }
      else
      {
         g_Battle.rgPlayer[sTarget].iColorShift = i;
      }

      PAL_BattleDelay(1, wObjectID, TRUE);
   }

   for (i = 5; i >= 0; i--)
   {
      if (sTarget == -1)
      {
         for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
         {
            g_Battle.rgPlayer[j].iColorShift = i;
         }
      }
      else
      {
         g_Battle.rgPlayer[sTarget].iColorShift = i;
      }

      PAL_BattleDelay(1, wObjectID, TRUE);
   }
}

VOID
PAL_BattleShowPlayerPreMagicAnim(
   WORD         wPlayerIndex,
   BOOL         fSummon
)
/*++
  Purpose:

    Show the effect for player before using a magic.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  fSummon - TRUE if player is using a summon magic.

  Return value:

    None.

--*/
{
   int   i, j;
   DWORD dwTime = SDL_GetTicks();
   WORD  wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;

   for (i = 0; i < 4; i++)
   {
      g_Battle.rgPlayer[wPlayerIndex].pos =
         PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i),
                PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i) / 2);

      PAL_BattleDelay(1, 0, TRUE);
   }

   PAL_BattleDelay(2, 0, TRUE);

   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 5;
   if (!gConfig.fIsWIN95)
   {
      AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwMagicSound[wPlayerRole]);
   }

   if (!fSummon)
   {
      int x, y, index;

      x = PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos);
      y = PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos);

      index = gpGlobals->g.rgwBattleEffectIndex[PAL_GetPlayerBattleSprite(wPlayerRole)][0];
      index *= 10;
      index += 15;
	  if (gConfig.fIsWIN95)
	  {
		  AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwMagicSound[wPlayerRole]);
	  }
	  for (i = 0; i < 10; i++)
      {
         LPCBITMAPRLE b = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, index++);

         //
         // Wait for the time of one frame. Accept input here.
         //
		 PAL_DelayUntil(dwTime);

         //
         // Set the time of the next frame.
         //
         dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

         //
         // Update the gesture of enemies.
         //
         for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
         {
            if (g_Battle.rgEnemy[j].wObjectID == 0 ||
               g_Battle.rgEnemy[j].rgwStatus[kStatusSleep] != 0 ||
               g_Battle.rgEnemy[j].rgwStatus[kStatusParalyzed] != 0)
            {
               continue;
            }

            if (--g_Battle.rgEnemy[j].e.wIdleAnimSpeed == 0)
            {
               g_Battle.rgEnemy[j].wCurrentFrame++;
               g_Battle.rgEnemy[j].e.wIdleAnimSpeed =
                  gpGlobals->g.lprgEnemy[gpGlobals->g.rgObject[g_Battle.rgEnemy[j].wObjectID].enemy.wEnemyID].wIdleAnimSpeed;
            }

            if (g_Battle.rgEnemy[j].wCurrentFrame >= g_Battle.rgEnemy[j].e.wIdleFrames)
            {
               g_Battle.rgEnemy[j].wCurrentFrame = 0;
            }
         }

         PAL_BattleMakeScene();
         VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

         PAL_RLEBlitToSurface(b, gpScreen, PAL_XY(x - PAL_RLEGetWidth(b) / 2, y - PAL_RLEGetHeight(b)));

         PAL_BattleUIUpdate();

         VIDEO_UpdateScreen(NULL);
      }
   }

   PAL_BattleDelay(1, 0, TRUE);
}

static VOID
PAL_BattleShowPlayerWeaponSkillAnim(
   WORD         wPlayerIndex,
   BOOL         fSummon
)
/*++
  Purpose:

    Show the weapon attack gesture (frames 7 -> 8 -> 9) for weapon-bound redesigned skills,
    keeping the player in their weapon strike follow-through pose while the skill effect plays.

--*/
{
   int  i;
   WORD wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
   WORD wMaxFrame = (g_Battle.rgPlayer[wPlayerIndex].lpSprite != NULL)
      ? (WORD)PAL_SpriteGetNumFrames(g_Battle.rgPlayer[wPlayerIndex].lpSprite) : 10;

   // Step forward into weapon windup (frame 7)
   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = (wMaxFrame > 7) ? 7 : 0;
   for (i = 0; i < 4; i++)
   {
      g_Battle.rgPlayer[wPlayerIndex].pos =
         PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i),
                PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i) / 2);

      PAL_BattleDelay(1, 0, TRUE);
   }

   // Play character attack shout for non-summon weapon skills (leave skill SFX clean for summons)
   if (!fSummon && gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0 &&
       gpGlobals->g.PlayerRoles.rgwAttackSound[wPlayerRole] != 0)
   {
      AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwAttackSound[wPlayerRole]);
   }

   // Weapon swing lunge (frame 8)
   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = (wMaxFrame > 8) ? 8 : ((wMaxFrame > 7) ? 7 : 0);
   g_Battle.rgPlayer[wPlayerIndex].pos =
      PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - 10,
             PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - 5);
   PAL_BattleDelay(2, 0, TRUE);

   // Weapon strike follow-through (frame 9), held while the skill VFX executes
   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = (wMaxFrame > 9) ? 9 : ((wMaxFrame > 8) ? 8 : 0);
   g_Battle.rgPlayer[wPlayerIndex].pos =
      PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - 6,
             PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - 3);
   PAL_BattleDelay(2, 0, TRUE);
}

static VOID
PAL_BattleShowPlayerMengSheTailAnim(
   WORD         wPlayerIndex,
   SHORT        sTarget
)
/*++
  Purpose:

    Show Zhao Ling'er MengShe's authentic tail-whip physical attack gesture (matching
    PAL_BattleShowPlayerAttackAnim on F[5]: leaping forward in frame 8 and whipping her
    serpent tail mid-air in frame 9), holding frame 9 while the heavy-hit VFX strikes.

--*/
{
   WORD wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
   INT  enemy_x = 150, enemy_y = 112, dist = 0, x, y;

   if (sTarget >= 0 && sTarget <= g_Battle.wMaxEnemyIndex &&
       g_Battle.rgEnemy[sTarget].wObjectID != 0)
   {
      enemy_x = PAL_X(g_Battle.rgEnemy[sTarget].pos);
      enemy_y = PAL_Y(g_Battle.rgEnemy[sTarget].pos);
      if (sTarget >= 3)
      {
         dist = (sTarget - wPlayerIndex) * 8;
      }
      x = enemy_x - dist + 64;
      y = enemy_y + dist + 20;
   }
   else
   {
      // All-enemy tail sweep: leap to center-front of the enemy formation
      x = 176;
      y = 134;
   }

   if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0 &&
       gpGlobals->g.PlayerRoles.rgwAttackSound[wPlayerRole] != 0)
   {
      AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwAttackSound[wPlayerRole]);
   }

   // Frame 8: coiled leap forward (identical to vanilla MengShe normal attack)
   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 8;
   g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
   PAL_BattleDelay(2, 0, TRUE);

   x -= 10;
   y -= 2;
   g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
   PAL_BattleDelay(1, 0, TRUE);

   // Frame 9: mid-air serpent tail whip strike (with built-in F[5] white tail-swish arc)
   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 9;
   x -= 16;
   y -= 4;
   g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
   PAL_BattleDelay(1, 0, TRUE);
}

static VOID
PAL_BattleShowPlayerDefMagicAnim(
   WORD         wPlayerIndex,
   WORD         wObjectID,
   SHORT        sTarget
)
/*++
  Purpose:

    Show the defensive magic effect for player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  wObjectID - the object ID of the magic to be used.

    [IN]  sTarget - the target player of the action.

  Return value:

    None.

--*/
{
   LPSPRITE   lpSpriteEffect;
   int        l, iMagicNum, iEffectNum, n, i, j, x, y;
   DWORD      dwTime = SDL_GetTicks();
   SHORT      sLayerOffset;

   iMagicNum = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;
   iEffectNum = gpGlobals->g.lprgMagic[iMagicNum].wEffect;

   l = PAL_MKFGetDecompressedSize(iEffectNum, gpGlobals->f.fpFIRE);
   if (l <= 0)
   {
      return;
   }

   lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);

   PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, iEffectNum, gpGlobals->f.fpFIRE);

   n = PAL_SpriteGetNumFrames(lpSpriteEffect);

   g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);

   for (i = 0; i < n; i++)
   {
      g_Battle.lpMagicBitmap = PAL_SpriteGetFrame(lpSpriteEffect, i);

      if (i == (gConfig.fIsWIN95 ? 0 : gpGlobals->g.lprgMagic[iMagicNum].wFireDelay))
      {
         AUDIO_PlaySound(gpGlobals->g.lprgMagic[iMagicNum].wSound);
      }

      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() +
         (gpGlobals->g.lprgMagic[iMagicNum].wSpeed + 5) * 10;

      //
      // Magic layers offset
      //
      sLayerOffset = (SHORT)gpGlobals->g.lprgMagic[iMagicNum].rgSpecific.sLayerOffset;
      
      //
      // Unlocks the sprite sequence to add some image objects.
      //
      PAL_BattleSpriteAddUnlock();

      if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeApplyToParty)
      {
         assert(sTarget == -1);

         for (l = 0; l <= gpGlobals->wMaxPartyMemberIndex; l++)
         {
            x = PAL_X(g_Battle.rgPlayer[l].pos);
            y = PAL_Y(g_Battle.rgPlayer[l].pos);

            x += (SHORT) gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
            y += (SHORT) gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

            //
            // Add magic sprite to the sprite drawing sequence.
            //
            PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);
         }
      }
      else if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeApplyToPlayer)
      {
         assert(sTarget != -1);

         x = PAL_X(g_Battle.rgPlayer[sTarget].pos);
         y = PAL_Y(g_Battle.rgPlayer[sTarget].pos);

         x += (SHORT) gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
         y += (SHORT) gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

         //
         // Add magic sprite to the sprite drawing sequence.
         //
         PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);
      }
      else
      {
         assert(FALSE);
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      PAL_BattleUIUpdate();

      VIDEO_UpdateScreen(NULL);
   }

   free(lpSpriteEffect);

   for (i = 0; i < 6; i++)
   {
      if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeApplyToParty)
      {
         for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
         {
            g_Battle.rgPlayer[j].iColorShift = i;
         }
      }
      else
      {
         g_Battle.rgPlayer[sTarget].iColorShift = i;
      }

      PAL_BattleDelay(1, 0, TRUE);
   }

   for (i = 6; i >= 0; i--)
   {
      if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeApplyToParty)
      {
         for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
         {
            g_Battle.rgPlayer[j].iColorShift = i;
         }
      }
      else
      {
         g_Battle.rgPlayer[sTarget].iColorShift = i;
      }

      PAL_BattleDelay(1, 0, TRUE);
   }
}

static VOID
PAL_BattleShowPlayerOffMagicAnim(
   WORD         wPlayerIndex,
   WORD         wObjectID,
   SHORT        sTarget,
   BOOL         fSummon
)
/*++
  Purpose:

    Show the offensive magic animation for player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  wObjectID - the object ID of the magic to be used.

    [IN]  sTarget - the target enemy of the action.

  Return value:

    None.

--*/
{
   LPSPRITE   lpSpriteEffect;
   int        l, iMagicNum, iEffectNum, n, i, k, x, y, wave, blow;
   DWORD      dwTime = SDL_GetTicks();
   SHORT      sLayerOffset;

   iMagicNum = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;
   iEffectNum = gpGlobals->g.lprgMagic[iMagicNum].wEffect;

   l = PAL_MKFGetDecompressedSize(iEffectNum, gpGlobals->f.fpFIRE);
   if (l <= 0)
   {
      return;
   }

   lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);

   PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, iEffectNum, gpGlobals->f.fpFIRE);

   n = PAL_SpriteGetNumFrames(lpSpriteEffect);

   if (gConfig.fIsWIN95 && wPlayerIndex != (WORD)-1)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }

   PAL_BattleDelay(1, 0, TRUE);

   l = n - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
   l *= (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wEffectTimes;
   l += n;
   l += gpGlobals->g.lprgMagic[iMagicNum].wShake;

   wave = gpGlobals->wScreenWave;
   gpGlobals->wScreenWave += gpGlobals->g.lprgMagic[iMagicNum].wWave;

   if (gConfig.fIsWIN95 && !fSummon && gpGlobals->g.lprgMagic[iMagicNum].wSound != 0)
   {
      AUDIO_PlaySound(gpGlobals->g.lprgMagic[iMagicNum].wSound);
   }

   for (i = 0; i < l; i++)
   {
      LPCBITMAPRLE *b = &g_Battle.lpMagicBitmap;
	  if (!gConfig.fIsWIN95 && i == gpGlobals->g.lprgMagic[iMagicNum].wFireDelay && wPlayerIndex != (WORD)-1)
      {
         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
      }
      blow = ((g_Battle.iBlow > 0) ? RandomLong(0, g_Battle.iBlow) : RandomLong(g_Battle.iBlow, 0));

      for (k = 0; k <= g_Battle.wMaxEnemyIndex; k++)
      {
         if (g_Battle.rgEnemy[k].wObjectID == 0)
         {
            continue;
         }

         x = PAL_X(g_Battle.rgEnemy[k].pos) + blow;
         y = PAL_Y(g_Battle.rgEnemy[k].pos) + blow / 2;

         g_Battle.rgEnemy[k].pos = PAL_XY(x, y);
      }

      if (l - i > gpGlobals->g.lprgMagic[iMagicNum].wShake)
      {
         if (i < n)
         {
            k = i;
         }
         else
         {
            k = i - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
            k %= n - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
            k += gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
         }

         *b = PAL_SpriteGetFrame(lpSpriteEffect, k);

		 if (!gConfig.fIsWIN95 && (i - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay) % n == 0)
         {
            AUDIO_PlaySound(gpGlobals->g.lprgMagic[iMagicNum].wSound);
         }
      }
      else
      {
         VIDEO_ShakeScreen(i, 3);
         *b = PAL_SpriteGetFrame(lpSpriteEffect, (l - gpGlobals->g.lprgMagic[iMagicNum].wShake - 1) % n);
      }
      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() +
         (gpGlobals->g.lprgMagic[iMagicNum].wSpeed + 5) * 10;

      //
      // Magic layers offset
      //
      sLayerOffset = (SHORT)gpGlobals->g.lprgMagic[iMagicNum].rgSpecific.sLayerOffset;
      
      //
      // Unlocks the sprite sequence to add some image objects.
      //
      PAL_BattleSpriteAddUnlock();

      if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeNormal)
      {
         assert(sTarget != -1);

         x = PAL_X(g_Battle.rgEnemy[sTarget].pos);
         y = PAL_Y(g_Battle.rgEnemy[sTarget].pos);

         x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
         y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

         //
         // Add magic sprite to the sprite drawing sequence.
         //
         PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

         if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
            gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
         {
            PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
               PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
         }
      }
      else if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackAll)
      {
         const int effectpos[MAX_BATTLE_MAGICSPRITE_ITEMS][2] = {{70, 140}, {100, 110}, {160, 100}};

         assert(sTarget == -1);

         for (k = 0; k < MAX_BATTLE_MAGICSPRITE_ITEMS; k++)
         {
            x = effectpos[k][0];
            y = effectpos[k][1];

            x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
            y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

            //
            // Add magic sprite to the sprite drawing sequence.
            //
            PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

            if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
               gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
            {
               PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
                  PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
            }
         }
      }
      else if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackWhole ||
         gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackField)
      {
         assert(sTarget == -1);

         if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackWhole)
         {
            x = 120;
            y = 100;
         }
         else
         {
            x = 160;
            y = 200;
         }

         x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
         y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

         //
         // Add magic sprite to the sprite drawing sequence.
         //
         PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

         if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
            gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
         {
            PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
               PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
         }
      }
      else
      {
         assert(FALSE);
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      PAL_BattleUIUpdate();

      VIDEO_UpdateScreen(NULL);
   }

   gpGlobals->wScreenWave = wave;
   VIDEO_ShakeScreen(0, 0);

   free(lpSpriteEffect);

   for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
   {
      g_Battle.rgEnemy[i].pos = g_Battle.rgEnemy[i].posOriginal;
   }
}

static VOID
PAL_BattleShowEnemyMagicAnim(
   WORD         wEnemyIndex,
   WORD         wObjectID,
   SHORT        sTarget
)
/*++
  Purpose:

    Show the offensive magic animation for enemy.

  Parameters:

    [IN]  wObjectID - the object ID of the magic to be used.

    [IN]  sTarget - the target player index of the action.

  Return value:

    None.

--*/
{
   LPSPRITE   lpSpriteEffect;
   int        l, iMagicNum, iEffectNum, n, i, k, x, y, wave, blow;
   DWORD      dwTime = SDL_GetTicks();
   SHORT      sLayerOffset;

   iMagicNum = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;
   iEffectNum = gpGlobals->g.lprgMagic[iMagicNum].wEffect;

   l = PAL_MKFGetDecompressedSize(iEffectNum, gpGlobals->f.fpFIRE);
   if (l <= 0)
   {
      return;
   }

   lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);

   PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, iEffectNum, gpGlobals->f.fpFIRE);

   n = PAL_SpriteGetNumFrames(lpSpriteEffect);

   l = n - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
   l *= (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wEffectTimes;
   l += n;
   l += gpGlobals->g.lprgMagic[iMagicNum].wShake;

   wave = gpGlobals->wScreenWave;
   gpGlobals->wScreenWave += gpGlobals->g.lprgMagic[iMagicNum].wWave;

   for (i = 0; i < l; i++)
   {
      LPCBITMAPRLE *b = &g_Battle.lpMagicBitmap;

      blow = ((g_Battle.iBlow > 0) ? RandomLong(0, g_Battle.iBlow) : RandomLong(g_Battle.iBlow, 0));

      for (k = 0; k <= gpGlobals->wMaxPartyMemberIndex; k++)
      {
         x = PAL_X(g_Battle.rgPlayer[k].pos) + blow;
         y = PAL_Y(g_Battle.rgPlayer[k].pos) + blow / 2;

         g_Battle.rgPlayer[k].pos = PAL_XY(x, y);
      }

      if (l - i > gpGlobals->g.lprgMagic[iMagicNum].wShake)
      {
         if (i < n)
         {
            k = i;
         }
         else
         {
            k = i - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
            k %= n - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
            k += gpGlobals->g.lprgMagic[iMagicNum].wFireDelay;
         }

         *b = PAL_SpriteGetFrame(lpSpriteEffect, k);

         if (i == (gConfig.fIsWIN95 ? 0 : gpGlobals->g.lprgMagic[iMagicNum].wFireDelay))
         {
            if(!gConfig.fIsWIN95 || g_Battle.rgEnemy[wEnemyIndex].e.wMagicSound >= 0)
            AUDIO_PlaySound(gpGlobals->g.lprgMagic[iMagicNum].wSound);
         }

         if (gpGlobals->g.lprgMagic[iMagicNum].wFireDelay > 0 &&
             i >= gpGlobals->g.lprgMagic[iMagicNum].wFireDelay &&
             i < gpGlobals->g.lprgMagic[iMagicNum].wFireDelay + g_Battle.rgEnemy[wEnemyIndex].e.wAttackFrames)
         {
             g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
                i - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay + g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames + g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames;
         }
      }
      else
      {
         VIDEO_ShakeScreen(i, 3);
         *b = PAL_SpriteGetFrame(lpSpriteEffect, (l - gpGlobals->g.lprgMagic[iMagicNum].wShake - 1) % n);
      }

      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() +
         (gpGlobals->g.lprgMagic[iMagicNum].wSpeed + 5) * 10;

      //
      // Magic layers offset
      //
      sLayerOffset = (SHORT)gpGlobals->g.lprgMagic[iMagicNum].rgSpecific.sLayerOffset;
      
      //
      // Unlocks the sprite sequence to add some image objects.
      //
      PAL_BattleSpriteAddUnlock();

      if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeNormal)
      {
         assert(sTarget != -1);

         x = PAL_X(g_Battle.rgPlayer[sTarget].pos);
         y = PAL_Y(g_Battle.rgPlayer[sTarget].pos);

         x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
         y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

         //
         // Add magic sprite to the sprite drawing sequence.
         //
         PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

         if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
            gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
         {
            PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
               PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
         }
      }
      else if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackAll)
      {
         const int effectpos[MAX_BATTLE_MAGICSPRITE_ITEMS][2] = {{180, 180}, {234, 170}, {270, 146}};

         assert(sTarget == -1);

         for (k = 0; k < MAX_BATTLE_MAGICSPRITE_ITEMS; k++)
         {
            x = effectpos[k][0];
            y = effectpos[k][1];

            x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
            y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

            //
            // Add magic sprite to the sprite drawing sequence.
            //
            PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

            if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
               gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
            {
               PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
                  PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
            }
         }
      }
      else if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackWhole ||
         gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackField)
      {
         assert(sTarget == -1);

         if (gpGlobals->g.lprgMagic[iMagicNum].wType == kMagicTypeAttackWhole)
         {
            x = 240;
            y = 150;
         }
         else
         {
            x = 160;
            y = 200;
         }

         x += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
         y += (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

         //
         // Add magic sprite to the sprite drawing sequence.
         //
         PAL_BattleAddSpriteObject(kBattleSpriteTypeMagic, iMagicNum, PAL_XY(x, y), sLayerOffset, FALSE);

         if (i == l - 1 && gpGlobals->wScreenWave < 9 &&
            gpGlobals->g.lprgMagic[iMagicNum].wKeepEffect == 0xFFFF)
         {
            PAL_RLEBlitToSurface(*b, g_Battle.lpBackground,
               PAL_XY(x - PAL_RLEGetWidth(*b) / 2, y - PAL_RLEGetHeight(*b)));
         }
      }
      else
      {
         assert(FALSE);
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      PAL_BattleUIUpdate();

      VIDEO_UpdateScreen(NULL);
   }

   gpGlobals->wScreenWave = wave;
   VIDEO_ShakeScreen(0, 0);

   free(lpSpriteEffect);

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      g_Battle.rgPlayer[i].pos = g_Battle.rgPlayer[i].posOriginal;
   }
}

static VOID
PAL_BattleShowPlayerSummonMagicAnim(
   WORD         wPlayerIndex,
   WORD         wObjectID
)
/*++
  Purpose:

    Show the summon magic animation for player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

    [IN]  wObjectID - the object ID of the magic to be used.

  Return value:

    None.

--*/
{
   int           i, j;
   WORD          wMagicNum = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;
   WORD          wEffectMagicID = 0;
   DWORD         dwTime = SDL_GetTicks();

   for (wEffectMagicID = 0; wEffectMagicID < MAX_OBJECTS; wEffectMagicID++)
   {
      if (gpGlobals->g.rgObject[wEffectMagicID].magic.wMagicNumber ==
         gpGlobals->g.lprgMagic[wMagicNum].wEffect)
      {
         break;
      }
   }

   assert(wEffectMagicID < MAX_OBJECTS);

   //
   // Sound should be played before magic begins
   //
   if (gConfig.fIsWIN95)
   {
	   AUDIO_PlaySound(gpGlobals->g.lprgMagic[wMagicNum].wSound);
   }

   //
   // Brighten the players
   //
   for (i = 1; i <= 10; i++)
   {
      for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
      {
         g_Battle.rgPlayer[j].iColorShift = i;
      }

      PAL_BattleDelay(1, wObjectID, TRUE);
   }

   VIDEO_BackupScreen(g_Battle.lpSceneBuf);

   //
   // Load the sprite of the summoned god
   //
   j = gpGlobals->g.lprgMagic[wMagicNum].rgSpecific.wSummonEffect + 10;
   i = PAL_MKFGetDecompressedSize(j, gpGlobals->f.fpF);

   g_Battle.lpSummonSprite = UTIL_malloc(i);

   PAL_MKFDecompressChunk(g_Battle.lpSummonSprite, i, j, gpGlobals->f.fpF);

   g_Battle.iSummonFrame = 0;
   g_Battle.posSummon = PAL_XY(240 + (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wXOffset),
      165 + (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wYOffset));
   g_Battle.sBackgroundColorShift = (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wEffectTimes);
   g_Battle.fSummonColorShift = TRUE;

   //
   // Fade in the summoned god
   //
   PAL_BattleMakeScene();
   PAL_BattleFadeScene();

   g_Battle.fSummonColorShift = FALSE;

   //
   // Show the animation of the summoned god
   // TODO: There is still something missing here compared to the original game.
   //
   while (g_Battle.iSummonFrame < PAL_SpriteGetNumFrames(g_Battle.lpSummonSprite) - 1)
   {
      //
      // Wait for the time of one frame. Accept input here.
      //
      PAL_DelayUntil(dwTime);

      //
      // Set the time of the next frame.
      //
      dwTime = SDL_GetTicks() +
         (gpGlobals->g.lprgMagic[wMagicNum].wSpeed + 5) * 10;

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      PAL_BattleUIUpdate();

      VIDEO_UpdateScreen(NULL);

      g_Battle.iSummonFrame++;
   }

   //
   // Show the actual magic effect
   //
   PAL_BattleShowPlayerOffMagicAnim((WORD)-1, wEffectMagicID, -1, TRUE);
}

static VOID
PAL_BattleShowPostMagicAnim(
   VOID
)
/*++
  Purpose:

    Show the post-magic animation.

  Parameters:

    None

  Return value:

    None.

--*/
{
   int         i, j, x, y, dist = 8;
   PAL_POS     rgEnemyPosBak[MAX_ENEMIES_IN_TEAM];

   for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
   {
      rgEnemyPosBak[i] = g_Battle.rgEnemy[i].pos;
   }

   for (i = 0; i < 3; i++)
   {
      for (j = 0; j <= g_Battle.wMaxEnemyIndex; j++)
      {
         if (g_Battle.rgEnemy[j].e.wHealth == g_Battle.rgEnemy[j].wPrevHP)
         {
            continue;
         }

         x = PAL_X(g_Battle.rgEnemy[j].pos);
         y = PAL_Y(g_Battle.rgEnemy[j].pos);

         x -= dist;
//         y -= dist / 2;

         g_Battle.rgEnemy[j].pos = PAL_XY(x, y);

         g_Battle.rgEnemy[j].iColorShift = ((i == 1) ? 6 : 0);
      }

      PAL_BattleDelay(1, 0, TRUE);
      dist /= -2;
   }

   for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
   {
      g_Battle.rgEnemy[i].pos = rgEnemyPosBak[i];
   }

   PAL_BattleDelay(1, 0, TRUE);
}

static VOID
PAL_BattlePlayerValidateAction(
   WORD         wPlayerIndex
)
/*++
  Purpose:

    Validate player's action, fallback to other action when needed.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

  Return value:

    None.

--*/
{
   const WORD   wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
   const WORD   wObjectID = g_Battle.rgPlayer[wPlayerIndex].action.wActionID;
   const SHORT  sTarget = g_Battle.rgPlayer[wPlayerIndex].action.sTarget;
   BOOL         fValid = TRUE, fToEnemy = FALSE;
   WORD         w;
   int          i;

   switch (g_Battle.rgPlayer[wPlayerIndex].action.ActionType)
   {
   case kBattleActionAttack:
      fToEnemy = TRUE;
      break;

   case kBattleActionPass:
      break;

   case kBattleActionDefend:
      break;

   case kBattleActionMagic:
      if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wObjectID))
      {
         SKILLID skillId = PAL_SkillIDFromObjectID(wObjectID);
         const SKILLDEF *def = PAL_SkillGetDef(skillId);
         WORD wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
         if (wLevel == 0) wLevel = 1;

         if (def == NULL ||
             !PAL_SkillIsUnlocked(skillId, wLevel) ||
             !PAL_SkillCheckProfPrereqs(skillId) ||
             !PAL_SkillCheckWeaponReqForRole(wPlayerRole, def->weaponReq) ||
             !PAL_SkillCanAfford(skillId, wPlayerRole))
         {
            fValid = FALSE;
         }

         // Silence blocks spell/support skills (physical martial/whip/throw/blade/snake/qigong still usable)
         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] > 0 && def != NULL &&
             def->dmgAttr != kDmgAttrPhysical)
         {
            fValid = FALSE;
         }

         if (!fValid)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionDefend;
            g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
         }
         else if (def->fToEnemy)
         {
            if (def->fApplyToAll)
            {
               g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
            }
            else if (sTarget == -1 || sTarget > g_Battle.wMaxEnemyIndex ||
                     g_Battle.rgEnemy[sTarget].wObjectID == 0 ||
                     (SHORT)g_Battle.rgEnemy[sTarget].e.wHealth <= 0)
            {
               g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTarget();
            }
            fToEnemy = TRUE;
         }
         else
         {
            if (def->fApplyToAll)
            {
               g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
            }
            else if (sTarget == -1)
            {
               g_Battle.rgPlayer[wPlayerIndex].action.sTarget = wPlayerIndex;
            }
         }
         break;
      }

      //
      // Make sure player actually has the magic to be used
      //
      for (i = 0; i < MAX_PLAYER_MAGICS; i++)
      {
         if (gpGlobals->g.PlayerRoles.rgwMagic[i][wPlayerRole] == wObjectID)
         {
            break; // player has this magic
         }
      }

      if (i >= MAX_PLAYER_MAGICS)
      {
         fValid = FALSE;
      }

      w = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;

      if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] > 0)
      {
         //
         // Player is silenced
         //
         fValid = FALSE;
      }

      if (gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] <
         gpGlobals->g.lprgMagic[w].wCostMP)
      {
         //
         // No enough MP
         //
         fValid = FALSE;
      }

      //
      // Fallback to physical attack if player is using an offensive magic,
      // defend if player is using a defensive or healing magic
      //
      if (gpGlobals->g.rgObject[wObjectID].magic.wFlags & kMagicFlagUsableToEnemy)
      {
         if (!fValid)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionAttack;
            g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
         }
         else if (gpGlobals->g.rgObject[wObjectID].magic.wFlags & kMagicFlagApplyToAll)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
         }
         else if (sTarget == -1)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTargetFrom(g_Battle.rgPlayer[wPlayerIndex].action.sTarget);
         }

         fToEnemy = TRUE;
      }
      else
      {
         if (!fValid)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionDefend;
         }
         else if (gpGlobals->g.rgObject[wObjectID].magic.wFlags & kMagicFlagApplyToAll)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
         }
         else if (g_Battle.rgPlayer[wPlayerIndex].action.sTarget == -1)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = wPlayerIndex;
         }
      }
      break;

   case kBattleActionCoopMagic:
      fToEnemy = TRUE;

#ifdef PAL_CLASSIC
      {
         int iTotalHealthy = 0;
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            w = gpGlobals->rgParty[i].wPlayerRole;
            g_Battle.coopContributors[i] = PAL_IsPlayerHealthy(w);
            if( g_Battle.coopContributors[i] )
               iTotalHealthy ++;
         }
         if( iTotalHealthy <= 1 )
         {
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionAttack;
            g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
         }
      }
#else
     for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         w = gpGlobals->rgParty[i].wPlayerRole;

         if (PAL_IsPlayerDying(w) ||
            gpGlobals->rgPlayerStatus[w][kStatusSilence] > 0 ||
            gpGlobals->rgPlayerStatus[w][kStatusSleep] > 0 ||
            gpGlobals->rgPlayerStatus[w][kStatusConfused] > 0 ||
            g_Battle.rgPlayer[i].flTimeMeter < 100 ||
            (g_Battle.rgPlayer[i].state == kFighterAct && i != wPlayerIndex))
         {
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionAttack;
            g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
            break;
         }
      }
#endif

      if (g_Battle.rgPlayer[wPlayerIndex].action.ActionType == kBattleActionCoopMagic)
      {
         if (gpGlobals->g.rgObject[wObjectID].magic.wFlags & kMagicFlagApplyToAll)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
         }
         else if (sTarget == -1)
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTargetFrom(g_Battle.rgPlayer[wPlayerIndex].action.sTarget);
         }
      }
      break;

   case kBattleActionFlee:
      break;

   case kBattleActionThrowItem:
      fToEnemy = TRUE;

      if (PAL_GetItemAmount(wObjectID) == 0)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionAttack;
         g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
      }
      else if (gpGlobals->g.rgObject[wObjectID].item.wFlags & kItemFlagApplyToAll)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
      }
      else if (g_Battle.rgPlayer[wPlayerIndex].action.sTarget == -1)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTargetFrom(g_Battle.rgPlayer[wPlayerIndex].action.sTarget);
      }
      break;

   case kBattleActionUseItem:
      if (PAL_GetItemAmount(wObjectID) == 0)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionDefend;
      }
      else if (gpGlobals->g.rgObject[wObjectID].item.wFlags & kItemFlagApplyToAll)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
      }
      else if (g_Battle.rgPlayer[wPlayerIndex].action.sTarget == -1)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = wPlayerIndex;
      }
      break;

   case kBattleActionAttackMate:
      if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] == 0)
      {
         //
         // Attack enemies instead if player is not confused
         //
         fToEnemy = TRUE;
         g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionAttack;
         g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0; //avoid be deduced to autoattack
      }
      else
      {
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            if (i != wPlayerIndex &&
               gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] != 0)
            {
               break;
            }
         }

         if (i > gpGlobals->wMaxPartyMemberIndex)
         {
            //
            // DISABLE Attack enemies if no one else is alive; since original version behaviour is not same
            //
//            fToEnemy = TRUE;
            g_Battle.rgPlayer[wPlayerIndex].action.ActionType = kBattleActionPass;
            g_Battle.rgPlayer[wPlayerIndex].action.wActionID = 0;
         }
      }
      break;
   }

   //
   // Check if player can attack all enemies at once, or attack one enemy
   //
   if (g_Battle.rgPlayer[wPlayerIndex].action.ActionType == kBattleActionAttack)
   {
      if (sTarget == -1)
      {
         if (!PAL_PlayerCanAttackAll(wPlayerRole))
         {
            g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTargetFrom(g_Battle.rgPlayer[wPlayerIndex].action.sTarget);
         }
      }
      else if (PAL_PlayerCanAttackAll(wPlayerRole))
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = -1;
      }
   }

   if (fToEnemy && g_Battle.rgPlayer[wPlayerIndex].action.sTarget >= 0)
   {
      if (g_Battle.rgEnemy[g_Battle.rgPlayer[wPlayerIndex].action.sTarget].wObjectID == 0)
      {
         g_Battle.rgPlayer[wPlayerIndex].action.sTarget = PAL_BattleSelectAutoTargetFrom(g_Battle.rgPlayer[wPlayerIndex].action.sTarget);
         assert(g_Battle.rgPlayer[wPlayerIndex].action.sTarget >= 0);
      }
   }
}

static VOID
PAL_BattleCheckHidingEffect(
   VOID
)
/*++
  Purpose:

    Check if we should enter hiding state after using items or magics.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   if (g_Battle.iHidingTime < 0)
   {
#ifdef PAL_CLASSIC
      g_Battle.iHidingTime = -g_Battle.iHidingTime;
#else
      g_Battle.iHidingTime = -g_Battle.iHidingTime * 20;

      if (gpGlobals->bBattleSpeed > 1)
      {
         g_Battle.iHidingTime *= 1 + (gpGlobals->bBattleSpeed - 1) * 0.5;
      }
      else
      {
         g_Battle.iHidingTime *= 1.2;
      }
#endif
      VIDEO_BackupScreen(g_Battle.lpSceneBuf);
      PAL_BattleMakeScene();
      PAL_BattleFadeScene();
   }
}

INT
FIGHT_DetectMagicTargetChange(
   WORD wMagicNum,
   INT sTarget
)
{
   if(sTarget == -1 && (
                        gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeNormal
                        || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeApplyToPlayer
                        || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeTrance
                        ))
      sTarget = 0;
   
   if( sTarget != -1 && (
                         gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeAttackAll
                         || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeAttackWhole
                         || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeAttackField
                         || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeApplyToParty
                         || gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon
                         ))
      sTarget = -1;

   return sTarget;
}

static VOID
PAL_BattlePlaySafeRedesignedDefAnim(
   WORD         wPlayerIndex,
   WORD         wProxyObj,
   SHORT        sTarget
)
{
   WORD wMagicNum, wType;
   if (wProxyObj == 0 || wProxyObj >= MAX_OBJECTS)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }
   wMagicNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
   if (wMagicNum >= (WORD)gpGlobals->g.nMagic ||
       (wMagicNum == 0 && wProxyObj < 0x0120))
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }
   wType = gpGlobals->g.lprgMagic[wMagicNum].wType;
   if (wType == kMagicTypeApplyToParty)
   {
      PAL_BattleShowPlayerDefMagicAnim(wPlayerIndex, wProxyObj, -1);
   }
   else if (wType == kMagicTypeApplyToPlayer || wType == kMagicTypeTrance)
   {
      SHORT sAnimTarget = (sTarget >= 0 && sTarget <= gpGlobals->wMaxPartyMemberIndex) ? sTarget : (SHORT)wPlayerIndex;
      PAL_BattleShowPlayerDefMagicAnim(wPlayerIndex, wProxyObj, sAnimTarget);
   }
   else
   {
      PAL_BattleDelay(4, 0, TRUE);
   }
}

static VOID
PAL_BattleShowAnuPoisonCloudAnim(
   WORD         wPlayerIndex,
   WORD         wProxyObj,
   SHORT        sTarget,
   INT          iCloudMode
)
{
   const int effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   const int extraGodPos[2][2] = { { 125, 130 }, { 85, 92 } };
   const BYTE rgGodColors[5] = { 0x60, 0x10, 0x80, 0x30, 0xC0 }; // Purple, Crimson, Cyan-Green, Toxic Yellow, Dark Green
   LPSPRITE lpSpriteEffect = NULL;
   INT iEffectNum = 25;
   INT iSound = 0;
   INT l, n, totalFrames, i, k;
   SHORT sXOff = -4, sYOff = -20;
   SHORT sPrevBgShift = g_Battle.sBackgroundColorShift;
   DWORD dwTime = SDL_GetTicks();

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      WORD wMNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
      if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic)
      {
         iEffectNum = gpGlobals->g.lprgMagic[wMNum].wEffect;
         iSound     = gpGlobals->g.lprgMagic[wMNum].wSound;
         sXOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wXOffset;
         sYOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wYOffset;
      }
   }

   l = PAL_MKFGetDecompressedSize(iEffectNum, gpGlobals->f.fpFIRE);
   if (l <= 0)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);
   PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, iEffectNum, gpGlobals->f.fpFIRE);
   n = PAL_SpriteGetNumFrames(lpSpriteEffect);
   if (n <= 0)
   {
      free(lpSpriteEffect);
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   if (wPlayerIndex != (WORD)-1)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }

   if (iCloudMode == 2)
   {
      g_Battle.sBackgroundColorShift = -5;
   }

   totalFrames = (iCloudMode == 2) ? (n * 2 + 6) : (n + 4);
   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }
   else
   {
      AUDIO_PlaySound(153);
   }

   for (i = 0; i < totalFrames; i++)
   {
      LPCBITMAPRLE frame = PAL_SpriteGetFrame(lpSpriteEffect, i % n);
      INT fw = PAL_RLEGetWidth(frame);
      INT fh = PAL_RLEGetHeight(frame);

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + 65;

      if (iCloudMode == 2 && i >= totalFrames - 6)
      {
         VIDEO_ShakeScreen(i, 3);
      }
      if (i == n && iCloudMode == 2)
      {
         AUDIO_PlaySound((iSound != 0) ? iSound : 153);
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (iCloudMode == 0)
      {
         // Single crimson/red poison cloud (瘴毒咒)
         SHORT t = (sTarget >= 0 && sTarget <= g_Battle.wMaxEnemyIndex &&
            g_Battle.rgEnemy[sTarget].wObjectID != 0) ? sTarget : (SHORT)PAL_BattleSelectAutoTarget();
         if (t >= 0)
         {
            INT x = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
            INT y = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
            PAL_RLEBlitMonoColor(frame, gpScreen, PAL_XY(x, y), 0x10, 0);
         }
      }
      else if (iCloudMode == 1)
      {
         // Triple grey poison clouds (腐尸毒)
         for (k = 0; k < 3; k++)
         {
            LPCBITMAPRLE f = PAL_SpriteGetFrame(lpSpriteEffect, (i + k * 2) % n);
            INT x = effectpos[k][0] + sXOff - PAL_RLEGetWidth(f) / 2;
            INT y = effectpos[k][1] + sYOff - PAL_RLEGetHeight(f);
            PAL_RLEBlitMonoColor(f, gpScreen, PAL_XY(x, y), 0x00, 0);
         }
      }
      else if (iCloudMode == 3)
      {
         // Triple toxic-yellow poison clouds (万毒蚀天: matches yellow cloud in 毒神 so all 4 poison tiers have unique colors)
         for (k = 0; k < 3; k++)
         {
            LPCBITMAPRLE f = PAL_SpriteGetFrame(lpSpriteEffect, (i + k * 2) % n);
            INT x = effectpos[k][0] + sXOff - PAL_RLEGetWidth(f) / 2;
            INT y = effectpos[k][1] + sYOff - PAL_RLEGetHeight(f);
            PAL_RLEBlitMonoColor(f, gpScreen, PAL_XY(x, y), 0x30, 0);
         }
      }
      else
      {
         // Multi-colored / shifting mixed toxic clouds (毒神: 3 clouds matching 万毒蚀天 layout, colorful!)
         INT shift = i / 3;
         for (k = 0; k < 3; k++)
         {
            LPCBITMAPRLE f = PAL_SpriteGetFrame(lpSpriteEffect, (i + k * 2) % n);
            INT x = effectpos[k][0] + sXOff - PAL_RLEGetWidth(f) / 2;
            INT y = effectpos[k][1] + sYOff - PAL_RLEGetHeight(f);
            BYTE col = rgGodColors[(k + shift) % 5];
            PAL_RLEBlitMonoColor(f, gpScreen, PAL_XY(x, y), col, 0);
         }
      }

      PAL_BattleUIUpdate();
      VIDEO_UpdateScreen(NULL);
   }

   g_Battle.sBackgroundColorShift = sPrevBgShift;
   VIDEO_ShakeScreen(0, 0);
   free(lpSpriteEffect);
}

// Helper: decode a PAL RLE frame, crop opaque bounds (optionally trimming detached ground shadow),
// horizontally mirror it so enemies originally facing right now face LEFT toward the enemy formation,
// and scale proportionally onto lpDstSurface centered at (centerX, centerY).
static VOID
PAL_BattleBlitRLEFlipXScaled(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          centerX,
   INT          centerY,
   FLOAT        flScale,
   INT          iMaxSrcY
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, x, y;
   UINT        uiLen, i;
   LPBYTE      decoded;
   INT         minX, maxX, minY, maxY, cropW, cropH, dstW, dstH, dx0, dy0;

   if (p == NULL || lpDstSurface == NULL || flScale <= 0.05f)
   {
      return;
   }

   if (p[0] == 0x02 && p[1] == 0x00 && p[2] == 0x00 && p[3] == 0x00)
   {
      p += 4;
   }

   srcW = p[0] | (p[1] << 8);
   srcH = p[2] | (p[3] << 8);
   if (srcW <= 0 || srcH <= 0 || srcW > 320 || srcH > 240)
   {
      return;
   }

   uiLen = (UINT)(srcW * srcH);
   decoded = (LPBYTE)UTIL_malloc(uiLen);
   if (decoded == NULL)
   {
      return;
   }
   memset(decoded, 0xFF, uiLen);

   p += 4;
   for (i = 0; i < uiLen; )
   {
      BYTE T = *p++;
      if ((T & 0x80) && T <= 0x80 + (UINT)srcW)
      {
         i += (UINT)(T - 0x80);
      }
      else
      {
         UINT copyLen = T;
         if (i + copyLen > uiLen)
         {
            copyLen = uiLen - i;
         }
         memcpy(&decoded[i], p, copyLen);
         p += T;
         i += copyLen;
      }
   }

   {
      INT yLimit = (iMaxSrcY > 0 && iMaxSrcY < srcH) ? iMaxSrcY : srcH;
      minX = srcW; maxX = -1;
      minY = yLimit; maxY = -1;
      for (y = 0; y < yLimit; y++)
      {
         for (x = 0; x < srcW; x++)
         {
            if (decoded[y * srcW + x] != 0xFF)
            {
               if (x < minX) minX = x;
               if (x > maxX) maxX = x;
               if (y < minY) minY = y;
               if (y > maxY) maxY = y;
            }
         }
      }
   }

   if (maxX < minX || maxY < minY)
   {
      free(decoded);
      return;
   }

   cropW = maxX - minX + 1;
   cropH = maxY - minY + 1;
   dstW = (INT)(cropW * flScale + 0.5f);
   dstH = (INT)(cropH * flScale + 0.5f);
   if (dstW < 1) dstW = 1;
   if (dstH < 1) dstH = 1;

   dx0 = centerX - dstW / 2;
   dy0 = centerY - dstH / 2;

   for (y = 0; y < dstH; y++)
   {
      INT py = dy0 + y;
      INT sy;
      if (py < 0 || py >= lpDstSurface->h) continue;
      sy = minY + (y * cropH) / dstH;
      if (sy > maxY) sy = maxY;

      for (x = 0; x < dstW; x++)
      {
         INT  px = dx0 + x;
         INT  sx;
         BYTE pix;
         if (px < 0 || px >= lpDstSurface->w) continue;
         // Horizontal mirror: maxX -> minX so critters face LEFT toward enemies
         sx = maxX - (x * cropW) / dstW;
         if (sx < minX) sx = minX;

         pix = decoded[sy * srcW + sx];
         if (pix != 0xFF)
         {
            ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
         }
      }
   }

   free(decoded);
}

static VOID
PAL_BattleShowAnuSwarmAnim(
   WORD         wPlayerIndex,
   WORD         wProxyObj,
   BOOL         fIsGuGod
)
{
   // Extract the EXACT (cx, cy) slot of every bee on every frame of vanilla 御蜂术 (FIRE.MKF[16]),
   // track each bee across the 8 frames so species stays consistent as it flies:
   // - 百蛊噬灵 (fIsGuGod == FALSE): replace EVERY bee slot with a flipped venomous critter facing LEFT.
   // - 蛊神 (fIsGuGod == TRUE): same exact replacement, while preserving ~25% of the original FIRE[16] bees!
   typedef struct tagCRITTERSPEC {
      LPCWSTR szCHS;
      LPCWSTR szCHT;
      FLOAT   flScale;
   } CRITTERSPEC;

   static const CRITTERSPEC c_rgCritterSpecs[] = {
      { L"小蜘蛛",   L"小蜘蛛",   0.50f },
      { L"小毒蝎",   L"小毒蠍",   0.40f },
      { L"赤蜈蚣",   L"赤蜈蚣",   0.36f },
      { L"赤色小蛇", L"赤色小蛇", 0.54f },
      { L"绿色小蛇", L"綠色小蛇", 0.54f },
      { L"血口虫",   L"血口蟲",   0.42f }
   };
   const INT nSpecCount = (INT)(sizeof(c_rgCritterSpecs) / sizeof(c_rgCritterSpecs[0]));

   typedef struct tagBEESLOT {
      INT cx, cy;
      INT minX, maxX, minY, maxY;
      INT trackId;
   } BEESLOT;

   LPSPRITE rgCritters[8];
   INT      rgCritterFrames[8];
   FLOAT    rgCritterScale[8];
   INT      nCritters = 0;

   LPSPRITE lpBeeFire = NULL;
   INT      nBeeFrames = 0;
   LPBYTE   rgBeeDecoded[12];
   INT      rgBeeW[12], rgBeeH[12];
   BEESLOT  rgSlots[12][48];
   INT      rgSlotCount[12];

   FILE    *fpAbc = NULL;
   SHORT    sPrevBgShift = g_Battle.sBackgroundColorShift;
   INT      i, f, k, totalFrames;
   DWORD    dwTime = SDL_GetTicks();

   memset(rgCritters, 0, sizeof(rgCritters));
   memset(rgCritterFrames, 0, sizeof(rgCritterFrames));
   memset(rgBeeDecoded, 0, sizeof(rgBeeDecoded));
   memset(rgBeeW, 0, sizeof(rgBeeW));
   memset(rgBeeH, 0, sizeof(rgBeeH));
   memset(rgSlotCount, 0, sizeof(rgSlotCount));

   // 1. Load flipped venomous critter sprites from ABC.MKF
   fpAbc = UTIL_OpenRequiredFile("abc.mkf");
   if (fpAbc != NULL)
   {
      INT idx;
      for (idx = 0; idx < nSpecCount && nCritters < 8; idx++)
      {
         WORD oid;
         for (oid = 398; oid < MAX_OBJECTS && nCritters < 8; oid++)
         {
            LPCWSTR sz = PAL_GetWord(oid);
            if (sz != NULL &&
                (wcsstr(sz, c_rgCritterSpecs[idx].szCHS) != NULL ||
                 wcsstr(sz, c_rgCritterSpecs[idx].szCHT) != NULL))
            {
               WORD wEid = gpGlobals->g.rgObject[oid].enemy.wEnemyID;
               INT szChunk = (wEid < (WORD)gpGlobals->g.nEnemy)
                  ? PAL_MKFGetDecompressedSize(wEid, fpAbc) : 0;
               if (szChunk > 0)
               {
                  LPSPRITE spr = (LPSPRITE)UTIL_malloc(szChunk);
                  PAL_MKFDecompressChunk((LPBYTE)spr, szChunk, wEid, fpAbc);
                  INT nf = PAL_SpriteGetNumFrames(spr);
                  LPCBITMAPRLE f0 = (nf > 0) ? PAL_SpriteGetFrame(spr, 0) : NULL;
                  if (f0 != NULL && PAL_RLEGetWidth(f0) <= 96 && PAL_RLEGetHeight(f0) <= 96)
                  {
                     rgCritters[nCritters] = spr;
                     rgCritterFrames[nCritters] = nf;
                     rgCritterScale[nCritters] = c_rgCritterSpecs[idx].flScale;
                     nCritters++;
                     break;
                  }
                  free(spr);
               }
            }
         }
      }
      fclose(fpAbc);
   }

   // 2. Load vanilla 御蜂术 (FIRE.MKF[16]) and extract exact bee positions per frame
   if (gpGlobals->f.fpFIRE != NULL)
   {
      INT lBee = PAL_MKFGetDecompressedSize(16, gpGlobals->f.fpFIRE);
      if (lBee > 0)
      {
         lpBeeFire = (LPSPRITE)UTIL_malloc(lBee);
         PAL_MKFDecompressChunk((LPBYTE)lpBeeFire, lBee, 16, gpGlobals->f.fpFIRE);
         nBeeFrames = PAL_SpriteGetNumFrames(lpBeeFire);
         if (nBeeFrames > 12) nBeeFrames = 12;
      }
   }

   if (lpBeeFire != NULL && nBeeFrames > 0)
   {
      INT nextTrack = 0;
      for (f = 0; f < nBeeFrames; f++)
      {
         LPCBITMAPRLE rle = PAL_SpriteGetFrame(lpBeeFire, f);
         const BYTE  *p = (const BYTE *)rle;
         INT          w, h, x, y;
         UINT         uiLen, pos;
         LPBYTE       buf, vis;
         INT         *qx, *qy;

         if (p == NULL) continue;
         if (p[0] == 0x02 && p[1] == 0x00 && p[2] == 0x00 && p[3] == 0x00) p += 4;
         w = p[0] | (p[1] << 8);
         h = p[2] | (p[3] << 8);
         if (w <= 0 || h <= 0 || w > 320 || h > 240) continue;

         uiLen = (UINT)(w * h);
         buf = (LPBYTE)UTIL_malloc(uiLen);
         memset(buf, 0xFF, uiLen);
         p += 4;
         for (pos = 0; pos < uiLen; )
         {
            BYTE T = *p++;
            if ((T & 0x80) && T <= 0x80 + (UINT)w)
            {
               pos += (UINT)(T - 0x80);
            }
            else
            {
               UINT copyLen = T;
               if (pos + copyLen > uiLen) copyLen = uiLen - pos;
               memcpy(&buf[pos], p, copyLen);
               p += T;
               pos += copyLen;
            }
         }

         rgBeeDecoded[f] = buf;
         rgBeeW[f] = w;
         rgBeeH[f] = h;

         // Connected-component clustering (2px radius merges each bee's wings + body cleanly)
         vis = (LPBYTE)UTIL_calloc(1, uiLen);
         qx = (INT *)UTIL_malloc(uiLen * sizeof(INT));
         qy = (INT *)UTIL_malloc(uiLen * sizeof(INT));

         for (y = 0; y < h; y++)
         {
            for (x = 0; x < w; x++)
            {
               if (buf[y * w + x] != 0xFF && !vis[y * w + x])
               {
                  INT head = 0, tail = 0;
                  INT minx = x, maxx = x, miny = y, maxy = y, area = 0;
                  qx[tail] = x; qy[tail] = y; tail++;
                  vis[y * w + x] = 1;
                  while (head < tail)
                  {
                     INT cx = qx[head], cy = qy[head];
                     INT dy, dx;
                     head++;
                     area++;
                     if (cx < minx) minx = cx;
                     if (cx > maxx) maxx = cx;
                     if (cy < miny) miny = cy;
                     if (cy > maxy) maxy = cy;
                     for (dy = -2; dy <= 2; dy++)
                     {
                        for (dx = -2; dx <= 2; dx++)
                        {
                           INT nx = cx + dx, ny = cy + dy;
                           if (nx >= 0 && nx < w && ny >= 0 && ny < h &&
                               buf[ny * w + nx] != 0xFF && !vis[ny * w + nx])
                           {
                              vis[ny * w + nx] = 1;
                              qx[tail] = nx; qy[tail] = ny; tail++;
                           }
                        }
                     }
                  }
                  if (area >= 12 && rgSlotCount[f] < 48)
                  {
                     BEESLOT *sl = &rgSlots[f][rgSlotCount[f]++];
                     sl->cx = (minx + maxx) / 2;
                     sl->cy = (miny + maxy) / 2;
                     sl->minX = minx; sl->maxX = maxx;
                     sl->minY = miny; sl->maxY = maxy;
                     sl->trackId = -1;
                  }
               }
            }
         }

         free(vis);
         free(qx);
         free(qy);

         // Track each bee slot across frames so each bug preserves its species while flying leftward
         if (f == 0)
         {
            for (k = 0; k < rgSlotCount[0]; k++)
            {
               rgSlots[0][k].trackId = nextTrack++;
            }
         }
         else
         {
            BOOL usedPrev[48];
            memset(usedPrev, 0, sizeof(usedPrev));
            for (k = 0; k < rgSlotCount[f]; k++)
            {
               INT pr, bestP = -1, bestDist = 34 * 34;
               for (pr = 0; pr < rgSlotCount[f - 1]; pr++)
               {
                  INT dx, dy, d2;
                  if (usedPrev[pr]) continue;
                  // Bees fly leftward (~10px/frame), so bias expected position slightly left
                  dx = rgSlots[f][k].cx - (rgSlots[f - 1][pr].cx - 10);
                  dy = rgSlots[f][k].cy - rgSlots[f - 1][pr].cy;
                  d2 = dx * dx + dy * dy;
                  if (d2 < bestDist)
                  {
                     bestDist = d2;
                     bestP = pr;
                  }
               }
               if (bestP >= 0)
               {
                  rgSlots[f][k].trackId = rgSlots[f - 1][bestP].trackId;
                  usedPrev[bestP] = TRUE;
               }
               else
               {
                  rgSlots[f][k].trackId = nextTrack++;
               }
            }
         }
      }
   }

   // Fallback safely to proxy if assets could not be loaded
   if (nCritters == 0 || nBeeFrames == 0)
   {
      for (i = 0; i < nCritters; i++) if (rgCritters[i] != NULL) free(rgCritters[i]);
      for (f = 0; f < 12; f++) if (rgBeeDecoded[f] != NULL) free(rgBeeDecoded[f]);
      if (lpBeeFire != NULL) free(lpBeeFire);
      PAL_BattleShowPlayerOffMagicAnim(wPlayerIndex, wProxyObj, -1, FALSE);
      return;
   }

   if (wPlayerIndex != (WORD)-1)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }
   if (fIsGuGod)
   {
      g_Battle.sBackgroundColorShift = -5;
   }

   // Match vanilla 御蜂术 cadence (50ms/frame, 3 loops for 百蛊噬灵, 4 loops for 蛊神)
   totalFrames = nBeeFrames * (fIsGuGod ? 4 : 3);
   AUDIO_PlaySound(133);

   for (i = 0; i < totalFrames; i++)
   {
      INT curF = i % nBeeFrames;
      INT beeOffX = 160 - rgBeeW[curF] / 2;
      INT beeOffY = 200 - rgBeeH[curF];

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + 50;

      if (fIsGuGod && i >= totalFrames - 8)
      {
         VIDEO_ShakeScreen(i, 3);
      }
      if (i > 0 && (i % nBeeFrames) == 0)
      {
         AUDIO_PlaySound(133);
      }

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      for (k = 0; k < rgSlotCount[curF]; k++)
      {
         const BEESLOT *sl = &rgSlots[curF][k];
         INT screenX = beeOffX + sl->cx;
         INT screenY = beeOffY + sl->cy;

         if (fIsGuGod && (sl->trackId % 4 == 0) && rgBeeDecoded[curF] != NULL)
         {
            // Gu God: preserve the actual original 御蜂术 bee pixels at ~25% of bee positions!
            INT bx, by;
            for (by = sl->minY; by <= sl->maxY; by++)
            {
               INT py = beeOffY + by;
               if (py < 0 || py >= gpScreen->h) continue;
               for (bx = sl->minX; bx <= sl->maxX; bx++)
               {
                  BYTE pix = rgBeeDecoded[curF][by * rgBeeW[curF] + bx];
                  if (pix != 0xFF)
                  {
                     INT px = beeOffX + bx;
                     if (px >= 0 && px < gpScreen->w)
                     {
                        ((LPBYTE)gpScreen->pixels)[py * gpScreen->pitch + px] = pix;
                     }
                  }
               }
            }
         }
         else
         {
            // Replace this exact bee position with a horizontally-flipped venomous critter!
            INT sIdx = sl->trackId % nCritters;
            LPCBITMAPRLE frame = PAL_SpriteGetFrame(
               rgCritters[sIdx],
               (i + sl->trackId) % rgCritterFrames[sIdx]);
            if (frame != NULL)
            {
               PAL_BattleBlitRLEFlipXScaled(
                  frame, gpScreen, screenX, screenY, rgCritterScale[sIdx], 0);
            }
         }
      }

      PAL_BattleUIUpdate();
      VIDEO_UpdateScreen(NULL);
   }

   g_Battle.sBackgroundColorShift = sPrevBgShift;
   VIDEO_ShakeScreen(0, 0);
   for (i = 0; i < nCritters; i++)
   {
      if (rgCritters[i] != NULL) free(rgCritters[i]);
   }
   for (f = 0; f < 12; f++)
   {
      if (rgBeeDecoded[f] != NULL) free(rgBeeDecoded[f]);
   }
   if (lpBeeFire != NULL) free(lpBeeFire);
}

static VOID
PAL_BattlePlaySafeRedesignedOffAnim(
   WORD         wPlayerIndex,
   WORD         wProxyObj,
   SHORT        sHitTarget
)
{
   WORD wMagicNum, wType;
   if (wProxyObj == 0 || wProxyObj >= MAX_OBJECTS)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }
   wMagicNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
   if (wMagicNum >= (WORD)gpGlobals->g.nMagic ||
       (wMagicNum == 0 && wProxyObj < 0x0120))
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }
   wType = gpGlobals->g.lprgMagic[wMagicNum].wType;
   if (wType == kMagicTypeSummon)
   {
      WORD wEffObj;
      for (wEffObj = 0; wEffObj < MAX_OBJECTS; wEffObj++)
      {
         if (gpGlobals->g.rgObject[wEffObj].magic.wMagicNumber == gpGlobals->g.lprgMagic[wMagicNum].wEffect)
         {
            break;
         }
      }
      if (wEffObj < MAX_OBJECTS)
      {
         PAL_BattleShowPlayerSummonMagicAnim(wPlayerIndex, wProxyObj);
      }
      else
      {
         PAL_BattleDelay(4, 0, TRUE);
      }
   }
   else if (wType == kMagicTypeNormal)
   {
      SHORT sAnimTarget = (sHitTarget >= 0 && sHitTarget <= g_Battle.wMaxEnemyIndex &&
         g_Battle.rgEnemy[sHitTarget].wObjectID != 0)
         ? sHitTarget
         : (SHORT)PAL_BattleSelectAutoTarget();
      if (sAnimTarget >= 0)
      {
         PAL_BattleShowPlayerOffMagicAnim(wPlayerIndex, wProxyObj, sAnimTarget, FALSE);
      }
      else
      {
         PAL_BattleDelay(4, 0, TRUE);
      }
   }
   else if (wType == kMagicTypeAttackAll || wType == kMagicTypeAttackWhole || wType == kMagicTypeAttackField)
   {
      PAL_BattleShowPlayerOffMagicAnim(wPlayerIndex, wProxyObj, -1, FALSE);
   }
   else
   {
      PAL_BattleDelay(4, 0, TRUE);
   }
}

static VOID
PAL_BattlePerformRedesignedSkill(
   WORD         wPlayerIndex,
   WORD         wPlayerRole,
   WORD         wObject,
   SHORT        sTarget
)
{
   SKILLID            skillId = PAL_SkillIDFromObjectID(wObject);
   const SKILLDEF    *def = PAL_SkillGetDef(skillId);
   WORD               wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
   WORD               wCostMP;
   WORD               wProxyObj;
   BOOL               fSummonAnim = FALSE;
   int                i, hit, hitCount;

   if (def == NULL)
   {
      return;
   }
   if (wLevel == 0)
   {
      wLevel = 1;
   }

   wCostMP = PAL_SkillGetCostMP(skillId, wLevel);
   wProxyObj = PAL_SkillGetProxyObjectID(skillId, wLevel);

   // Diablo 2 dual-weapon auto-swap: activate required weapon or best-stat weapon for universal/support skills
   {
      WORD wPrevBattleSprite = PAL_GetPlayerBattleSprite(wPlayerRole);
      WORD wPrevHand = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
      PAL_SkillAutoActivateWeaponForSkill(wPlayerRole, skillId);
      if (PAL_GetPlayerBattleSprite(wPlayerRole) != wPrevBattleSprite ||
          (wPlayerRole == SKILL_ROLE_LINGER &&
           gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole] != wPrevHand))
      {
         PAL_BattleReloadPlayerSprite(wPlayerIndex);
      }
   }

   // Zhao Ling'er automatic MengShe transform on Snake skills (only after Lock Demon Tower awakening);
   // on Five-Element & Holy skills keep current human form (only revert if currently in MengShe).
   if (wPlayerRole == SKILL_ROLE_LINGER)
   {
      if (def->school == kSchoolSnakePhys && PAL_SkillIsLingerSnakeUnlocked() && !PAL_SkillIsLingerSnakeForm())
      {
         PAL_SkillSetLingerSnakeForm(TRUE);
         PAL_BattleReloadPlayerSprite(wPlayerIndex);
         PAL_BattleDelay(2, 0, TRUE);
      }
      else if ((def->school == kSchoolFiveElem || def->school == kSchoolHolyBless) &&
               PAL_SkillIsLingerSnakeForm())
      {
         PAL_SkillSetLingerSnakeForm(FALSE);
         PAL_BattleReloadPlayerSprite(wPlayerIndex);
         PAL_BattleDelay(2, 0, TRUE);
      }
   }

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      WORD wProxyMagicNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
      if (wProxyMagicNum >= (WORD)gpGlobals->g.nMagic ||
          (wProxyMagicNum == 0 && wProxyObj < 0x0120))
      {
         wProxyObj = 0;
      }
      else if (gpGlobals->g.lprgMagic[wProxyMagicNum].wType == kMagicTypeSummon)
      {
         fSummonAnim = TRUE;
      }
   }
   else
   {
      wProxyObj = 0;
   }

   // Special case: Steal (飞龙探云手) has its own dash animation
   if (skillId == kSkillXY_Steal)
   {
      if (!gpGlobals->fAutoBattle)
      {
         PAL_SkillDeductCost(skillId, wPlayerRole);
      }
      if (sTarget >= 0 && sTarget <= g_Battle.wMaxEnemyIndex && g_Battle.rgEnemy[sTarget].wObjectID != 0)
      {
         PAL_BattleStealFromEnemy((WORD)sTarget, 5);
      }
      return;
   }

   {
      BOOL fIsSummonLike = (fSummonAnim || def->tier == kSkillTierUltimate || def->tier == kSkillTierSpecial);
      BOOL fMengSheTailSkill = (def->tier != kSkillTierUltimate) &&
         (wPlayerRole == SKILL_ROLE_LINGER && def->school == kSchoolSnakePhys && PAL_SkillIsLingerSnakeForm());
      BOOL fWeaponSkill = (def->tier != kSkillTierUltimate) &&
         ((wPlayerRole == SKILL_ROLE_YUERU && def->school == kSchoolWhip) ||
          (wPlayerRole == SKILL_ROLE_ANU && def->school == kSchoolMiaoBlade) ||
          (wPlayerRole == SKILL_ROLE_LINGER && def->school == kSchoolSnakePhys && !PAL_SkillIsLingerSnakeForm()));
      if (fMengSheTailSkill)
      {
         SHORT sAnimTarget = def->fApplyToAll ? -1 : sTarget;
         if (!def->fApplyToAll &&
             (sAnimTarget < 0 || sAnimTarget > g_Battle.wMaxEnemyIndex ||
              g_Battle.rgEnemy[sAnimTarget].wObjectID == 0 ||
              (SHORT)g_Battle.rgEnemy[sAnimTarget].e.wHealth <= 0))
         {
            sAnimTarget = (SHORT)PAL_BattleSelectAutoTarget();
         }
         PAL_BattleShowPlayerMengSheTailAnim(wPlayerIndex, sAnimTarget);
      }
      else if (fWeaponSkill)
      {
         PAL_BattleShowPlayerWeaponSkillAnim(wPlayerIndex, fIsSummonLike);
      }
      else
      {
         PAL_BattleShowPlayerPreMagicAnim(wPlayerIndex, fIsSummonLike);
      }
   }

   if (!gpGlobals->fAutoBattle)
   {
      PAL_SkillDeductCost(skillId, wPlayerRole);
   }

   // --- Buff skills ---
   if (def->tier == kSkillTierBuff)
   {
      WORD wTargetRole = (sTarget >= 0 && sTarget <= gpGlobals->wMaxPartyMemberIndex) ?
         gpGlobals->rgParty[sTarget].wPlayerRole : wPlayerRole;

      if (skillId == kSkillXY_JiuShen && fSummonAnim && wProxyObj != 0)
      {
         PAL_BattlePlaySafeRedesignedOffAnim(wPlayerIndex, wProxyObj, -1);
      }
      else
      {
         PAL_BattlePlaySafeRedesignedDefAnim(wPlayerIndex, wProxyObj, sTarget);
      }

      if (skillId == kSkillXY_JiuShen)
      {
         int p;
         if (!g_SkillBattle.fDummyBattle)
         {
            g_SkillBattle.fJiuShenUsedInBattle = TRUE;
         }
         for (p = 0; p <= gpGlobals->wMaxPartyMemberIndex; p++)
         {
            WORD wTRole = gpGlobals->rgParty[p].wPlayerRole;
            WORD wMaxMP, wMPAdd;
            if (gpGlobals->g.PlayerRoles.rgwHP[wTRole] == 0)
            {
               continue;
            }
            PAL_SkillAddPlayerSP(wTRole, 45);
            wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wTRole];
            wMPAdd = (WORD)(wMaxMP / 5);
            if (wMPAdd < 20) wMPAdd = 20;
            if (gpGlobals->g.PlayerRoles.rgwMP[wTRole] + wMPAdd > wMaxMP)
            {
               gpGlobals->g.PlayerRoles.rgwMP[wTRole] = wMaxMP;
            }
            else
            {
               gpGlobals->g.PlayerRoles.rgwMP[wTRole] = (WORD)(gpGlobals->g.PlayerRoles.rgwMP[wTRole] + wMPAdd);
            }
            gpGlobals->rgPlayerStatus[wTRole][kStatusSleep] = 0;
            gpGlobals->rgPlayerStatus[wTRole][kStatusConfused] = 0;
            gpGlobals->rgPlayerStatus[wTRole][kStatusSilence] = 0;
            g_SkillBattle.wPlayerWineBuffTurns[wTRole] = 3;
         }
         PAL_BattleUIShowText(L"酒神赐酿：全队气力真气回复，酒意豪气+25%！", 1600);
      }
      else if (skillId == kSkillXY_BuffHaste)
      {
         gpGlobals->rgPlayerStatus[wTargetRole][kStatusHaste] = 6;
      }
      else if (skillId == kSkillXY_BuffProtect || skillId == kSkillLE_BuffKingkong)
      {
         WORD wDef = PAL_GetPlayerDefense(wPlayerRole);
         WORD wShieldAmt = (WORD)(wDef * 0.70f + 0.5f);
         if (wShieldAmt < 40) wShieldAmt = 40;
         gpGlobals->rgPlayerStatus[wTargetRole][kStatusProtect] = 5;
         PAL_SkillGrantPlayerShield(wTargetRole, wShieldAmt, 4);
      }
      else if (skillId == kSkillXY_BuffBravery)
      {
         gpGlobals->rgPlayerStatus[wTargetRole][kStatusBravery] = 5;
      }
      else if (skillId == kSkillXY_BuffDual)
      {
         gpGlobals->rgPlayerStatus[wTargetRole][kStatusDualAttack] = 4;
      }
      else if (skillId == kSkillLE_BuffMengShe)
      {
         // Preserve Luck (FleeRate) so MengShe boosts Atk/Mag/Def/Dex but never Luck
         WORD wOrigLuck = gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole];
         if (wProxyObj != 0)
         {
            gpGlobals->g.rgObject[wProxyObj].magic.wScriptOnUse =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wProxyObj].magic.wScriptOnUse, wPlayerRole);
            if (g_fScriptSuccess)
            {
               gpGlobals->g.rgObject[wProxyObj].magic.wScriptOnSuccess =
                  PAL_RunTriggerScript(gpGlobals->g.rgObject[wProxyObj].magic.wScriptOnSuccess, wPlayerRole);
               if (g_fScriptSuccess)
               {
                  for (i = 0; i < 6; i++)
                  {
                     g_Battle.rgPlayer[wPlayerIndex].iColorShift = i * 2;
                     PAL_BattleDelay(1, 0, TRUE);
                  }
                  VIDEO_BackupScreen(g_Battle.lpSceneBuf);
                  PAL_LoadBattleSprites();
                  g_Battle.rgPlayer[wPlayerIndex].iColorShift = 0;
                  PAL_BattleMakeScene();
                  PAL_BattleFadeScene();
               }
            }
         }
         else
         {
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] = 6;
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusProtect] = 6;
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusHaste] = 6;
         }
         gpGlobals->g.PlayerRoles.rgwFleeRate[wPlayerRole] = wOrigLuck;
      }

      PAL_BattleDisplayStatChange();
      PAL_BattleShowPostMagicAnim();
      PAL_BattleDelay(5, 0, TRUE);
      return;
   }

   // --- Healing / Revive skills ---
   if (def->tier == kSkillTierHeal)
   {
      WORD wMag = PAL_GetPlayerMagicStrength(wPlayerRole);
      WORD wDef = PAL_GetPlayerDefense(wPlayerRole);
      WORD wDex = PAL_GetPlayerDexterity(wPlayerRole);
      WORD wLuck = PAL_GetPlayerFleeRate(wPlayerRole);

      if (PAL_SkillVfxHasCustomDefAnim(skillId))
      {
         PAL_SkillVfxPlayDefAnim(skillId, wPlayerIndex, wProxyObj, def->fApplyToAll ? -1 : sTarget);
      }
      else
      {
         PAL_BattlePlaySafeRedesignedDefAnim(wPlayerIndex, wProxyObj, def->fApplyToAll ? -1 : sTarget);
      }

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         WORD wTRole;
         SKILLHEALRESULT hr;
         WORD wCurHP, wMaxHP;

         if (!def->fApplyToAll && i != sTarget)
         {
            continue;
         }

         wTRole = gpGlobals->rgParty[i].wPlayerRole;
         wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wTRole];
         wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTRole];

         PAL_SkillCalcHealSkill(skillId, wMag, wDef, wDex, wLuck, wCurHP, wMaxHP, -1, &hr);

         if (hr.fRevive)
         {
            if (wCurHP == 0)
            {
               gpGlobals->g.PlayerRoles.rgwHP[wTRole] = (WORD)((hr.iHealAmount > wMaxHP) ? wMaxHP : hr.iHealAmount);
               if (hr.fGrantReviveProtect)
               {
                  gpGlobals->rgPlayerStatus[wTRole][kStatusProtect] = 2;
               }
            }
         }
         else if (wCurHP > 0)
         {
            INT iFinalHeal = PAL_EquipScaleHealReceived(wTRole, hr.iHealAmount);
            DWORD dwNewHP = (DWORD)wCurHP + (DWORD)iFinalHeal;
            gpGlobals->g.PlayerRoles.rgwHP[wTRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);

            if (hr.fCleanse)
            {
               gpGlobals->rgPlayerStatus[wTRole][kStatusSleep] = 0;
               gpGlobals->rgPlayerStatus[wTRole][kStatusConfused] = 0;
               gpGlobals->rgPlayerStatus[wTRole][kStatusSilence] = 0;
#ifdef PAL_CLASSIC
               gpGlobals->rgPlayerStatus[wTRole][kStatusParalyzed] = 0;
#else
               gpGlobals->rgPlayerStatus[wTRole][kStatusSlow] = 0;
#endif
               if (skillId == kSkillAN_HealLingxue || skillId == kSkillLE_HealYuanling || skillId == kSkillAN_HealYuanling)
               {
                  PAL_CurePoisonByLevel(wTRole, 3);
               }
            }

            if (hr.iShieldAmount > 0)
            {
               PAL_SkillGrantPlayerShield(wTRole, (WORD)hr.iShieldAmount, 3);
            }

            if (hr.iRegenTurns > 0 && hr.iRegenPerTurn > 0)
            {
               g_SkillBattle.wPlayerRegenAmount[wTRole] = (WORD)hr.iRegenPerTurn;
               g_SkillBattle.wPlayerRegenTurns[wTRole] = (WORD)hr.iRegenTurns;
               g_SkillBattle.wPlayerRegenCasterLuck[wTRole] = wLuck;
            }

            if (hr.fGrantRandomBuff)
            {
               int pick = RandomLong(0, 2);
               if (pick == 0) gpGlobals->rgPlayerStatus[wTRole][kStatusHaste] = 3;
               else if (pick == 1) gpGlobals->rgPlayerStatus[wTRole][kStatusProtect] = 3;
               else gpGlobals->rgPlayerStatus[wTRole][kStatusBravery] = 3;
            }
         }
      }

      PAL_BattleDisplayStatChange();
      PAL_BattleShowPostMagicAnim();
      PAL_BattleDelay(5, 0, TRUE);
      return;
   }

   // --- Offensive skills (Single / All / Ultimate / Special) ---
   {
      WORD wAtk = PAL_GetPlayerAttackStrength(wPlayerRole);
      WORD wMag = PAL_GetPlayerMagicStrength(wPlayerRole);
      WORD wDef = PAL_GetPlayerDefense(wPlayerRole);
      WORD wDex = PAL_GetPlayerDexterity(wPlayerRole);
      WORD wLuck = PAL_GetPlayerFleeRate(wPlayerRole);
      BOOL fBravery = (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] > 0);
      SKILLDAMAGERESULT probeRes;
      WORD wProbeDef = 0;

      // Determine hit count once (1 normally, 2 if Whip triggers skill dual-strike or SnakePhys dual-sword)
      PAL_SkillCalcAttackSkill(skillId, wLevel, wAtk, wMag, wDef, wDex, wLuck, fBravery,
         wProbeDef, 100, 100, NULL, 0, 1, kHolyNormal, PAL_BattleEnemyIsBoss(sTarget), -1, &probeRes);
      hitCount = (probeRes.iDualHitCount > 1) ? probeRes.iDualHitCount : 1;

      for (hit = 0; hit < hitCount; hit++)
      {
         SHORT sHitTarget = def->fApplyToAll ? -1 : sTarget;

         if (!def->fApplyToAll)
         {
            if (sHitTarget < 0 || sHitTarget > g_Battle.wMaxEnemyIndex ||
                g_Battle.rgEnemy[sHitTarget].wObjectID == 0 ||
                (SHORT)g_Battle.rgEnemy[sHitTarget].e.wHealth <= 0)
            {
               sHitTarget = (SHORT)PAL_BattleSelectAutoTarget();
               if (sHitTarget < 0)
               {
                  break;
               }
            }
         }

         PAL_BattleBackupStat();

         {
            BOOL fWeaponSkill = (def->tier != kSkillTierUltimate) &&
               ((wPlayerRole == SKILL_ROLE_YUERU && def->school == kSchoolWhip) ||
                (wPlayerRole == SKILL_ROLE_ANU && def->school == kSchoolMiaoBlade) ||
                (wPlayerRole == SKILL_ROLE_LINGER && def->school == kSchoolSnakePhys));
            WORD wAnimPlayerIdx = fWeaponSkill ? (WORD)-1 : wPlayerIndex;

            if (fWeaponSkill && hit > 0 && g_Battle.lpSummonSprite == NULL &&
                g_Battle.rgPlayer[wPlayerIndex].lpSprite != NULL)
            {
               WORD wMaxF = (WORD)PAL_SpriteGetNumFrames(g_Battle.rgPlayer[wPlayerIndex].lpSprite);
               g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = (wMaxF > 8) ? 8 : ((wMaxF > 7) ? 7 : 0);
               PAL_BattleDelay(1, 0, TRUE);
               g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = (wMaxF > 9) ? 9 : ((wMaxF > 8) ? 8 : 0);
               PAL_BattleDelay(1, 0, TRUE);
            }

            if (skillId == kSkillAN_PoisonSingle)
            {
               PAL_BattleShowAnuPoisonCloudAnim(wAnimPlayerIdx, wProxyObj, sHitTarget, 0);
            }
            else if (skillId == kSkillAN_PoisonAll)
            {
               PAL_BattleShowAnuPoisonCloudAnim(wAnimPlayerIdx, wProxyObj, -1, 1);
            }
            else if (skillId == kSkillAN_PoisonAllAdv)
            {
               PAL_BattleShowAnuPoisonCloudAnim(wAnimPlayerIdx, wProxyObj, -1, 3);
            }
            else if (skillId == kSkillAN_PoisonUlt)
            {
               PAL_SkillVfxBeginSummonIntro(kSkillAN_PoisonUlt, wPlayerIndex, wProxyObj);
               PAL_BattleShowAnuPoisonCloudAnim(wAnimPlayerIdx, wProxyObj, -1, 2);
            }
            else if (skillId == kSkillAN_GuAllAdv)
            {
               PAL_BattleShowAnuSwarmAnim(wAnimPlayerIdx, wProxyObj, FALSE);
            }
            else if (skillId == kSkillAN_GuUlt)
            {
               PAL_SkillVfxBeginSummonIntro(kSkillAN_GuUlt, wPlayerIndex, wProxyObj);
               PAL_BattleShowAnuSwarmAnim(wAnimPlayerIdx, wProxyObj, TRUE);
            }
            else if (PAL_SkillVfxHasCustomOffAnim(skillId))
            {
               PAL_SkillVfxPlayOffAnim(skillId, wAnimPlayerIdx, wProxyObj, sHitTarget);
            }
            else
            {
               PAL_BattlePlaySafeRedesignedOffAnim(wAnimPlayerIdx, wProxyObj, sHitTarget);
            }
         }

         for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
         {
            SKILLDAMAGERESULT res;
            WORD wEnemyDef, wEnemyMaxHP, wEnemyHP;
            HOLYRESISTTAG holyTag;
            INT iFinalDmg;

            if (!def->fApplyToAll && i != sHitTarget)
            {
               continue;
            }
            if (g_Battle.rgEnemy[i].wObjectID == 0 || (SHORT)g_Battle.rgEnemy[i].e.wHealth <= 0)
            {
               continue;
            }

            wEnemyDef = g_SkillBattle.fDummyBattle
               ? 0
               : (WORD)(g_Battle.rgEnemy[i].e.wDefense + (g_Battle.rgEnemy[i].e.wLevel + 6) * 4);
            wEnemyHP = g_Battle.rgEnemy[i].e.wHealth;
            wEnemyMaxHP = (g_SkillBattle.wEnemyMaxHP[i] > 0) ? g_SkillBattle.wEnemyMaxHP[i] : wEnemyHP;
            holyTag = PAL_SkillGetEnemyHolyTag(g_Battle.rgEnemy[i].wObjectID);

            PAL_SkillCalcAttackSkill(
               skillId, wLevel, wAtk, wMag, wDef, wDex, wLuck, fBravery,
               wEnemyDef, wEnemyHP, wEnemyMaxHP,
               g_Battle.rgEnemy[i].e.wElemResistance,
               g_Battle.rgEnemy[i].e.wPoisonResistance,
               g_Battle.rgEnemy[i].e.wPhysicalResistance,
               holyTag, PAL_BattleEnemyIsBoss(i), -1, &res);

            iFinalDmg = res.iDamage;
            if (def->dmgAttr == kDmgAttrPoison)
            {
               INT iDirect = res.iDamage - res.iExtraPercentDamage;
               if (iDirect < 0) iDirect = 0;
               iFinalDmg = PAL_SkillApplyPoisonGearBonus(
                  iDirect, PAL_SkillGetRolePoisonDamageBonusPct(wPlayerRole)) + res.iExtraPercentDamage;
            }
            if (hit > 0 && def->school == kSchoolWhip)
            {
               // Second hit of Whip dual-strike deals 70% damage (SnakePhys hits symmetrically)
               iFinalDmg = (INT)(iFinalDmg * 0.70f + 0.5f);
               if (iFinalDmg < 1) iFinalDmg = 1;
            }
            iFinalDmg = PAL_SkillApplyWineBuffBonus(iFinalDmg, wPlayerRole);

            g_Battle.rgEnemy[i].e.wHealth -= (SHORT)iFinalDmg;

            if (res.fInflictSilence && res.iSilenceTurns > g_Battle.rgEnemy[i].rgwStatus[kStatusSilence])
            {
               g_Battle.rgEnemy[i].rgwStatus[kStatusSilence] = (WORD)res.iSilenceTurns;
            }
            if (res.fInflictSlow)
            {
               if (res.iSlowPct > g_SkillBattle.wEnemySlowPct[i])
               {
                  g_SkillBattle.wEnemySlowPct[i] = (WORD)res.iSlowPct;
               }
               g_SkillBattle.wEnemySlowTurns[i] = (WORD)res.iSlowTurns;
#ifndef PAL_CLASSIC
               if (g_Battle.rgEnemy[i].rgwStatus[kStatusSlow] < (WORD)res.iSlowTurns)
               {
                  g_Battle.rgEnemy[i].rgwStatus[kStatusSlow] = (WORD)res.iSlowTurns;
               }
#endif
            }
            if (res.fInflictConfuse && res.iConfuseTurns > g_Battle.rgEnemy[i].rgwStatus[kStatusConfused])
            {
               g_Battle.rgEnemy[i].rgwStatus[kStatusConfused] = (WORD)res.iConfuseTurns;
            }
            if (res.fInflictBleed)
            {
               if (res.iBleedDmgPerTurn > g_SkillBattle.wEnemyBleedDmg[i])
               {
                  g_SkillBattle.wEnemyBleedDmg[i] = (WORD)res.iBleedDmgPerTurn;
               }
               g_SkillBattle.wEnemyBleedTurns[i] = (WORD)res.iBleedTurns;
            }

            if (res.iShieldGranted > 0)
            {
               int p;
               for (p = 0; p <= gpGlobals->wMaxPartyMemberIndex; p++)
               {
                  WORD wPRole = gpGlobals->rgParty[p].wPlayerRole;
                  if (gpGlobals->g.PlayerRoles.rgwHP[wPRole] > 0)
                  {
                     PAL_SkillGrantPlayerShield(wPRole, (WORD)res.iShieldGranted, 3);
                  }
               }
            }

            if (res.fGrantCounterStance)
            {
               g_SkillBattle.wPlayerCounterTurns[wPlayerRole] = (WORD)res.iCounterTurns;
            }
         }

         PAL_BattleDisplayStatChange();
         PAL_BattleShowPostMagicAnim();
         PAL_BattleDelay(4, 0, TRUE);
      }

      // Record proficiency and notify if any Advanced or Ultimate skill just unlocked!
      {
         SKILLID unlockedId = kSkillCount;
         if (PAL_SkillRecordCastAndCheckUnlock(skillId, wLevel, &unlockedId))
         {
            WCHAR szMsg[128];
            const SKILLDEF *uDef = PAL_SkillGetDef(unlockedId);
            if (uDef != NULL && uDef->school == kSchoolFiveElem)
            {
               PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(WCHAR), L"五行相通！领悟解锁：%ls等五系！",
                  PAL_SkillGetDisplayName(unlockedId, wLevel));
            }
            else
            {
               PAL_swprintf(szMsg, sizeof(szMsg) / sizeof(WCHAR), L"领悟解锁：%ls！",
                  PAL_SkillGetDisplayName(unlockedId, wLevel));
            }
            PAL_BattleUIShowText(szMsg, 2200);
         }
      }
   }

   PAL_BattleCheckHidingEffect();
   PAL_SkillGrantHiddenStatExp(skillId, wPlayerRole);
}

VOID
PAL_BattlePlayerPerformAction(
   WORD         wPlayerIndex
)
/*++
  Purpose:

    Perform the selected action for a player.

  Parameters:

    [IN]  wPlayerIndex - the index of the player.

  Return value:

    None.

--*/
{
   SHORT    sDamage;
   WORD     wPlayerRole = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
   SHORT    sTarget;
   int      x, y;
   int      i, j, t;
   WORD     str, def, res, wObject, wMagicNum;
   BOOL     fCritical;
   WORD     rgwCoopPos[4][2] = {{208, 157}, {234, 170}, {260, 183}, {182, 144}};
#ifndef PAL_CLASSIC
   BOOL     fPoisoned, fCheckPoison;
#endif

   g_Battle.wMovingPlayerIndex = wPlayerIndex;
   g_Battle.iBlow = 0;

   SHORT origTarget = g_Battle.rgPlayer[wPlayerIndex].action.sTarget;
   PAL_BattlePlayerValidateAction(wPlayerIndex);
   PAL_BattleBackupStat();

   sTarget = g_Battle.rgPlayer[wPlayerIndex].action.sTarget;

   switch (g_Battle.rgPlayer[wPlayerIndex].action.ActionType)
   {
   case kBattleActionAttack:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      if (sTarget != -1)
      {
         //
         // Attack one enemy
         //
         for (t = 0; t < (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] ? 2 : 1); t++)
         {
            str = PAL_GetPlayerAttackStrength(wPlayerRole);
            def = g_Battle.rgEnemy[sTarget].e.wDefense;
            def += (g_Battle.rgEnemy[sTarget].e.wLevel + 6) * 4;
            res = g_Battle.rgEnemy[sTarget].e.wPhysicalResistance;
            fCritical = FALSE;

            sDamage = PAL_CalcPhysicalAttackDamage(str, def, res);
            sDamage += RandomLong(1, 2);

            if (RandomLong(0, 5) == 0 ||
               gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] > 0)
            {
               //
               // Critical Hit
               //
               sDamage *= 3;
               fCritical = TRUE;
            }

            if (wPlayerRole == 0 && RandomLong(0, 11) == 0)
            {
               //
               // Bonus hit for Li Xiaoyao
               //
               sDamage *= 2;
               fCritical = TRUE;
            }

            sDamage = (SHORT)(sDamage * RandomFloat(1, 1.125));

            if (sDamage <= 0)
            {
               sDamage = 1;
            }

            g_Battle.rgEnemy[sTarget].e.wHealth -= sDamage;

            if (t == 0)
            {
               g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 7;
               PAL_BattleDelay(4, 0, TRUE);
            }

            PAL_BattleShowPlayerAttackAnim(wPlayerIndex, fCritical);
         }
      }
      else
      {
         //
         // Attack all enemies
         //
         for (t = 0; t < (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] ? 2 : 1); t++)
         {
            int division = 1;
            const int index[MAX_ENEMIES_IN_TEAM] = {2, 1, 0, 4, 3};
            int x = 1;

            fCritical =
               (RandomLong(0, 5) == 0 || gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] > 0);

            if (t == 0)
            {
               g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 7;
               PAL_BattleDelay(4, 0, TRUE);
            }

            for (i = 0; i < MAX_ENEMIES_IN_TEAM; i++)
            {
               if (g_Battle.rgEnemy[index[i]].wObjectID == 0 ||
                  index[i] > g_Battle.wMaxEnemyIndex)
               {
                  continue;
               }

               str = PAL_GetPlayerAttackStrength(wPlayerRole);
               def = g_Battle.rgEnemy[index[i]].e.wDefense;
               def += (g_Battle.rgEnemy[index[i]].e.wLevel + 6) * 4;
               res = g_Battle.rgEnemy[index[i]].e.wPhysicalResistance;

               FLOAT sDamage = PAL_CalcPhysicalAttackDamage(str, def, res);

               if (fCritical)
               {
                  //
                  // Critical Hit
                  //
                  sDamage *= 3;
               }

               sDamage /= division;

               if (sDamage <= 0)
               {
                  sDamage = 1;
               }

               g_Battle.rgEnemy[index[i]].e.wHealth -= sDamage;

               if (g_Battle.rgEnemy[index[i]].wObjectID != 0)
                    division *= 2;
            }

            if (t > 0)
            {
                if (x == 1)
                {
                    g_Battle.rgPlayer[wPlayerIndex].fSecondAttack = TRUE;
                    x--;
                }
                else
                {
                    g_Battle.rgPlayer[wPlayerIndex].fSecondAttack = FALSE;
                }
            }

            PAL_BattleShowPlayerAttackAnim(wPlayerIndex, fCritical);

            PAL_BattleDelay(4, 0, TRUE);
         }
      }

      g_Battle.rgPlayer[wPlayerIndex].fSecondAttack = FALSE;
      PAL_BattleUpdateFighters();
      PAL_BattleMakeScene();
      PAL_BattleDelay(3, 0, TRUE);

      gpGlobals->Exp.rgAttackExp[wPlayerRole].wCount++;
      gpGlobals->Exp.rgHealthExp[wPlayerRole].wCount += RandomLong(2, 3);
      break;

   case kBattleActionAttackMate:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      //
      // Check if there is someone else who is alive
      //
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (i == wPlayerIndex)
         {
            continue;
         }

         if (gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] > 0)
         {
            break;
         }
      }

      if (i <= gpGlobals->wMaxPartyMemberIndex)
      {
         //
         // Pick a target randomly
         //
         do
         {
            sTarget = RandomLong(0, gpGlobals->wMaxPartyMemberIndex);
         } while (sTarget == wPlayerIndex || gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[sTarget].wPlayerRole] == 0);

         for (j = 0; j < 2; j++)
         {
            g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 8;
            PAL_BattleDelay(1, 0, TRUE);

            g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 0;
            PAL_BattleDelay(1, 0, TRUE);
         }

         PAL_BattleDelay(2, 0, TRUE);

         x = PAL_X(g_Battle.rgPlayer[sTarget].pos) + 30;
         y = PAL_Y(g_Battle.rgPlayer[sTarget].pos) + 12;

         g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);
         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 8;
         PAL_BattleDelay(5, 0, TRUE);

         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 9;
         AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwWeaponSound[wPlayerRole]);

         str = PAL_GetPlayerAttackStrength(wPlayerRole);
         def = PAL_GetPlayerDefense(gpGlobals->rgParty[sTarget].wPlayerRole);
         if (g_Battle.rgPlayer[sTarget].fDefending)
         {
            def *= 2;
         }

         sDamage = PAL_CalcPhysicalAttackDamage(str, def, 2);
         if (gpGlobals->rgPlayerStatus[gpGlobals->rgParty[sTarget].wPlayerRole][kStatusProtect] > 0)
         {
            sDamage /= 2;
         }

         if (sDamage <= 0)
         {
            sDamage = 1;
         }

         if (sDamage > (SHORT)gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[sTarget].wPlayerRole])
         {
            sDamage = gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[sTarget].wPlayerRole];
         }

         gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[sTarget].wPlayerRole] -= sDamage;

         g_Battle.rgPlayer[sTarget].pos =
            PAL_XY(PAL_X(g_Battle.rgPlayer[sTarget].pos) - 12,
                   PAL_Y(g_Battle.rgPlayer[sTarget].pos) - 6);
         PAL_BattleDelay(1, 0, TRUE);

         g_Battle.rgPlayer[sTarget].iColorShift = 6;
         PAL_BattleDelay(1, 0, TRUE);

         PAL_BattleDisplayStatChange();

         g_Battle.rgPlayer[sTarget].iColorShift = 0;
         PAL_BattleDelay(4, 0, TRUE);

         PAL_BattleUpdateFighters();
         PAL_BattleDelay(4, 0, TRUE);
      }

      break;

   case kBattleActionCoopMagic:
#ifdef PAL_CLASSIC
      g_Battle.fThisTurnCoop = TRUE;
#endif
      wObject = PAL_GetPlayerCooperativeMagic(gpGlobals->rgParty[wPlayerIndex].wPlayerRole);
      wMagicNum = gpGlobals->g.rgObject[wObject].magic.wMagicNumber;

      sTarget = FIGHT_DetectMagicTargetChange(wMagicNum, sTarget);

      if (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon)
      {
         PAL_BattleShowPlayerPreMagicAnim(wPlayerIndex, TRUE);
         PAL_BattleShowPlayerSummonMagicAnim((WORD)-1, wObject);
      }
      else
      {
         //
         // Sound should be played before action begins
         //
         AUDIO_PlaySound(29);

         for (i = 1; i <= 6; i++)
         {
            //
            // Update the position for the player who invoked the action
            //
            x = PAL_X(g_Battle.rgPlayer[wPlayerIndex].posOriginal) * (6 - i);
            y = PAL_Y(g_Battle.rgPlayer[wPlayerIndex].posOriginal) * (6 - i);

            x += rgwCoopPos[0][0] * i;
            y += rgwCoopPos[0][1] * i;

            x /= 6;
            y /= 6;

            g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);

            //
            // Update the position for other players
            //
            t = 0;

            for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
            {
               if ((WORD)j == wPlayerIndex)
               {
                  continue;
               }

               t++;
               if (t >= 4) t = 3;

#ifdef PAL_CLASSIC
               if( g_Battle.coopContributors[j] == FALSE )
                  continue;
#endif

               x = PAL_X(g_Battle.rgPlayer[j].posOriginal) * (6 - i);
               y = PAL_Y(g_Battle.rgPlayer[j].posOriginal) * (6 - i);

               x += rgwCoopPos[t][0] * i;
               y += rgwCoopPos[t][1] * i;

               x /= 6;
               y /= 6;

               g_Battle.rgPlayer[j].pos = PAL_XY(x, y);
            }

            PAL_BattleDelay(1, 0, TRUE);
         }

         for (i = gpGlobals->wMaxPartyMemberIndex; i >= 0; i--)
         {
            if ((WORD)i == wPlayerIndex)
            {
               continue;
            }
#ifdef PAL_CLASSIC
            if( g_Battle.coopContributors[i] == FALSE )
               continue;
#endif

            g_Battle.rgPlayer[i].wCurrentFrame = 5;

            PAL_BattleDelay(3, 0, TRUE);
         }

         g_Battle.rgPlayer[wPlayerIndex].iColorShift = 6;
         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 5;
         PAL_BattleDelay(5, 0, TRUE);

         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
         g_Battle.rgPlayer[wPlayerIndex].iColorShift = 0;
         PAL_BattleDelay(3, 0, TRUE);

         PAL_BattleShowPlayerOffMagicAnim((WORD)-1, wObject, sTarget, FALSE);
      }

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
#ifdef PAL_CLASSIC
         if( g_Battle.coopContributors[i] == FALSE )
            continue;
#endif

         gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] -=
            gpGlobals->g.lprgMagic[wMagicNum].wCostMP;

         if ((SHORT)(gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole]) <= 0)
         {
            gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] = 1;
         }

         //
         // Reset the time meter for everyone when using coopmagic
         //
#ifdef PAL_CLASSIC
         g_Battle.rgPlayer[i].state = kFighterWait;
#else
         g_Battle.rgPlayer[i].flTimeMeter = 0;
         g_Battle.rgPlayer[i].flTimeSpeedModifier = 2;
#endif
      }

      PAL_BattleBackupStat(); // so that "damages" to players won't be shown

      str = 0;

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
#ifdef PAL_CLASSIC
         if( g_Battle.coopContributors[i] == FALSE )
            continue;
#endif

         str += PAL_GetPlayerAttackStrength(gpGlobals->rgParty[i].wPlayerRole);
         str += PAL_GetPlayerMagicStrength(gpGlobals->rgParty[i].wPlayerRole);
      }

      str /= 4;

      //
      // Inflict damage to enemies
      //
      if (sTarget == -1)
      {
         //
         // Attack all enemies
         //
         for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
         {
            if (g_Battle.rgEnemy[i].wObjectID == 0)
            {
               continue;
            }

            def = g_Battle.rgEnemy[i].e.wDefense;
            def += (g_Battle.rgEnemy[i].e.wLevel + 6) * 4;

            sDamage = PAL_CalcMagicDamage(str, def,
               g_Battle.rgEnemy[i].e.wElemResistance, g_Battle.rgEnemy[i].e.wPoisonResistance, 1, wObject);

            if (sDamage <= 0)
            {
               sDamage = 1;
            }

            g_Battle.rgEnemy[i].e.wHealth -= sDamage;
         }
      }
      else
      {
         //
         // Attack one enemy
         //
         def = g_Battle.rgEnemy[sTarget].e.wDefense;
         def += (g_Battle.rgEnemy[sTarget].e.wLevel + 6) * 4;

         sDamage = PAL_CalcMagicDamage(str, def,
            g_Battle.rgEnemy[sTarget].e.wElemResistance, g_Battle.rgEnemy[sTarget].e.wPoisonResistance, 1,  wObject);

         if (sDamage <= 0)
         {
            sDamage = 1;
         }

         g_Battle.rgEnemy[sTarget].e.wHealth -= sDamage;
      }

      PAL_BattleDisplayStatChange();
      PAL_BattleShowPostMagicAnim();
      PAL_BattleDelay(5, 0, TRUE);

      if (gpGlobals->g.lprgMagic[wMagicNum].wType != kMagicTypeSummon)
      {
         PAL_BattlePostActionCheck(FALSE);

         //
         // Move all players back to the original position
         //
         for (i = 1; i <= 6; i++)
         {
            //
            // Update the position for the player who invoked the action
            //
            x = PAL_X(g_Battle.rgPlayer[wPlayerIndex].posOriginal) * i;
            y = PAL_Y(g_Battle.rgPlayer[wPlayerIndex].posOriginal) * i;

            x += rgwCoopPos[0][0] * (6 - i);
            y += rgwCoopPos[0][1] * (6 - i);

            x /= 6;
            y /= 6;

            g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);

            //
            // Update the position for other players
            //
            t = 0;

            for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
            {
#ifdef PAL_CLASSIC
               if( g_Battle.coopContributors[j] == FALSE )
                  continue;
#endif

               g_Battle.rgPlayer[j].wCurrentFrame = 0;

               if ((WORD)j == wPlayerIndex)
               {
                  continue;
               }

               t++;
               if (t >= 4) t = 3;

               x = PAL_X(g_Battle.rgPlayer[j].posOriginal) * i;
               y = PAL_Y(g_Battle.rgPlayer[j].posOriginal) * i;

               x += rgwCoopPos[t][0] * (6 - i);
               y += rgwCoopPos[t][1] * (6 - i);

               x /= 6;
               y /= 6;

               g_Battle.rgPlayer[j].pos = PAL_XY(x, y);
            }

            PAL_BattleDelay(1, 0, TRUE);
         }
      }
      break;

   case kBattleActionDefend:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      g_Battle.rgPlayer[wPlayerIndex].fDefending = TRUE;
      if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wPlayerRole))
      {
         // Defend restores +45 SP, +10% MaxMP, and grants a Defense-based guard shield
         PAL_SkillOnPlayerDefend(wPlayerRole);
         PAL_BattleDisplayStatChange();
      }
      gpGlobals->Exp.rgDefenseExp[wPlayerRole].wCount += 2;
      break;

   case kBattleActionFlee:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      str = PAL_GetPlayerFleeRate(wPlayerRole);
      def = 0;

      for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
      {
         if (g_Battle.rgEnemy[i].wObjectID == 0)
         {
            continue;
         }

         def += (SHORT)(g_Battle.rgEnemy[i].e.wDexterity);
         def += (g_Battle.rgEnemy[i].e.wLevel + 6) * 4;
      }

      if ((SHORT)def < 0)
      {
         def = 0;
      }

      if ((PAL_SkillRedesignEnabled() && g_SkillBattle.fDummyBattle) ||
          (str >= RandomLong(0, def) && !g_Battle.fIsBoss))
      {
         //
         // Successful escape
         //
         PAL_BattlePlayerEscape();
      }
      else
      {
         //
         // Failed escape
         //
         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 0;

         for (i = 0; i < 3; i++)
         {
            x = PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) + 4;
            y = PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) + 2;

            g_Battle.rgPlayer[wPlayerIndex].pos = PAL_XY(x, y);

            PAL_BattleDelay(1, 0, TRUE);
         }

         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 1;
         PAL_BattleDelay(8, BATTLE_LABEL_ESCAPEFAIL, TRUE);

         gpGlobals->Exp.rgFleeExp[wPlayerRole].wCount += 2;
      }
      break;

   case kBattleActionMagic:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      wObject = g_Battle.rgPlayer[wPlayerIndex].action.wActionID;
      if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wObject))
      {
         PAL_BattlePerformRedesignedSkill(wPlayerIndex, wPlayerRole, wObject, sTarget);
         break;
      }
      wMagicNum = gpGlobals->g.rgObject[wObject].magic.wMagicNumber;

      sTarget = FIGHT_DetectMagicTargetChange(wMagicNum, sTarget);

      PAL_BattleShowPlayerPreMagicAnim(wPlayerIndex,
         (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon));

      if (!gpGlobals->fAutoBattle)
      {
         gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] -= gpGlobals->g.lprgMagic[wMagicNum].wCostMP;
         if ((SHORT)(gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole]) < 0)
         {
            gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] = 0;
         }
      }

      if (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeApplyToPlayer ||
         gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeApplyToParty ||
         gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeTrance)
      {
         //
         // Using a defensive magic
         //
         WORD w = 0;

         if (g_Battle.rgPlayer[wPlayerIndex].action.sTarget != -1)
         {
            w = gpGlobals->rgParty[g_Battle.rgPlayer[wPlayerIndex].action.sTarget].wPlayerRole;
         }
         else if (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeTrance)
         {
            w = wPlayerRole;
         }

         gpGlobals->g.rgObject[wObject].magic.wScriptOnUse =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].magic.wScriptOnUse, wPlayerRole);

         if (g_fScriptSuccess)
         {
            PAL_BattleShowPlayerDefMagicAnim(wPlayerIndex, wObject, sTarget);

            gpGlobals->g.rgObject[wObject].magic.wScriptOnSuccess =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].magic.wScriptOnSuccess, w);

            if (g_fScriptSuccess)
            {
               if (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeTrance)
               {
                  for (i = 0; i < 6; i++)
                  {
                     g_Battle.rgPlayer[wPlayerIndex].iColorShift = i * 2;
                     PAL_BattleDelay(1, 0, TRUE);
                  }

                  VIDEO_BackupScreen(g_Battle.lpSceneBuf);
                  PAL_LoadBattleSprites();

                  g_Battle.rgPlayer[wPlayerIndex].iColorShift = 0;

                  PAL_BattleMakeScene();
                  PAL_BattleFadeScene();
               }
            }
         }
      }
      else
      {
         //
         // Using an offensive magic
         //
         gpGlobals->g.rgObject[wObject].magic.wScriptOnUse =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].magic.wScriptOnUse, wPlayerRole);

         if (g_fScriptSuccess)
         {
            if (gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon)
            {
               PAL_BattleShowPlayerSummonMagicAnim(wPlayerIndex, wObject);
            }
            else
            {
               PAL_BattleShowPlayerOffMagicAnim(wPlayerIndex, wObject, sTarget, FALSE);
            }

            gpGlobals->g.rgObject[wObject].magic.wScriptOnSuccess =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].magic.wScriptOnSuccess, (WORD)sTarget);

            //
            // Inflict damage to enemies
            //
            if ((SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wBaseDamage) > 0)
            {
               if (sTarget == -1)
               {
                  //
                  // Attack all enemies
                  //
                  for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
                  {
                     if (g_Battle.rgEnemy[i].wObjectID == 0)
                     {
                        continue;
                     }

                     str = PAL_GetPlayerMagicStrength(wPlayerRole);
                     def = g_Battle.rgEnemy[i].e.wDefense;
                     def += (g_Battle.rgEnemy[i].e.wLevel + 6) * 4;

                     sDamage = PAL_CalcMagicDamage(str, def,
                        g_Battle.rgEnemy[i].e.wElemResistance, g_Battle.rgEnemy[i].e.wPoisonResistance, 1, wObject);

                     if (sDamage <= 0)
                     {
                        sDamage = 1;
                     }

                     g_Battle.rgEnemy[i].e.wHealth -= sDamage;
                  }
               }
               else
               {
                  //
                  // Attack one enemy
                  //
                  str = PAL_GetPlayerMagicStrength(wPlayerRole);
                  def = g_Battle.rgEnemy[sTarget].e.wDefense;
                  def += (g_Battle.rgEnemy[sTarget].e.wLevel + 6) * 4;

                  sDamage = PAL_CalcMagicDamage(str, def,
                     g_Battle.rgEnemy[sTarget].e.wElemResistance, g_Battle.rgEnemy[sTarget].e.wPoisonResistance, 1, wObject);

                  if (sDamage <= 0)
                  {
                     sDamage = 1;
                  }

                  g_Battle.rgEnemy[sTarget].e.wHealth -= sDamage;
               }
            }
         }
      }

      PAL_BattleDisplayStatChange();
      PAL_BattleShowPostMagicAnim();
      PAL_BattleDelay(5, 0, TRUE);

      PAL_BattleCheckHidingEffect();

      gpGlobals->Exp.rgMagicExp[wPlayerRole].wCount += RandomLong(2, 3);
      gpGlobals->Exp.rgMagicPowerExp[wPlayerRole].wCount++;
      break;

   case kBattleActionThrowItem:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      wObject = g_Battle.rgPlayer[wPlayerIndex].action.wActionID;

      for (i = 0; i < 4; i++)
      {
         g_Battle.rgPlayer[wPlayerIndex].pos =
            PAL_XY(PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i),
                   PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - (4 - i) / 2);

         PAL_BattleDelay(1, 0, TRUE);
      }

      PAL_BattleDelay(2, wObject, TRUE);

      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 5;
      AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwMagicSound[wPlayerRole]);

      PAL_BattleDelay(8, wObject, TRUE);

      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
      PAL_BattleDelay(2, wObject, TRUE);

      //
      // Run the script
      //
      gpGlobals->g.rgObject[wObject].item.wScriptOnThrow =
         PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].item.wScriptOnThrow, (WORD)sTarget);

      //
      // Remove the thrown item from inventory
      //
      PAL_AddItemToInventory(wObject, -1);

      PAL_BattleDisplayStatChange();
      PAL_BattleDelay(4, 0, TRUE);
      PAL_BattleUpdateFighters();
      PAL_BattleDelay(4, 0, TRUE);

      PAL_BattleCheckHidingEffect();

      break;

   case kBattleActionUseItem:
#ifdef PAL_CLASSIC
      if(g_Battle.fThisTurnCoop)
         break;
#endif
      wObject = g_Battle.rgPlayer[wPlayerIndex].action.wActionID;

      PAL_BattleShowPlayerUseItemAnim(wPlayerIndex, wObject, sTarget);

      //
      // Run the redesigned item handler or fallback to vanilla script
      //
      {
         BOOL fConsumed = FALSE;
         if (PAL_ItemTryUseInBattle(wObject, wPlayerIndex, sTarget, &fConsumed))
         {
            if (fConsumed)
            {
               PAL_AddItemToInventory(wObject, -1);
            }
         }
         else
         {
            gpGlobals->g.rgObject[wObject].item.wScriptOnUse =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].item.wScriptOnUse,
                  (sTarget == -1) ? 0xFFFF : gpGlobals->rgParty[sTarget].wPlayerRole);

            if (gpGlobals->g.rgObject[wObject].item.wFlags & kItemFlagConsuming)
            {
               PAL_AddItemToInventory(wObject, -1);
            }
         }
      }

      PAL_BattleCheckHidingEffect();

      PAL_BattleUpdateFighters();
      PAL_BattleDisplayStatChange();
      PAL_BattleDelay(8, 0, TRUE);
      break;

   case kBattleActionPass:
      break;
   }

   //
   // Revert this player back to waiting state.
   //
   g_Battle.rgPlayer[wPlayerIndex].state = kFighterWait;
   g_Battle.rgPlayer[wPlayerIndex].flTimeMeter = 0;

   PAL_BattlePostActionCheck(FALSE);
   
   //
   // Revert target slot of this player 
   //
   g_Battle.rgPlayer[wPlayerIndex].action.sTarget = origTarget;

#ifndef PAL_CLASSIC
   //
   // Only check for poisons when the battle is not ended
   //
   fCheckPoison = FALSE;

   if (g_Battle.BattleResult == kBattleResultOnGoing)
   {
      for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
      {
         if (g_Battle.rgEnemy[i].wObjectID != 0)
         {
            fCheckPoison = TRUE;
            break;
         }
      }
   }

   //
   // Check for poisons
   //
   if (fCheckPoison)
   {
      fPoisoned = FALSE;
      PAL_BattleBackupStat();

      for (i = 0; i < MAX_POISONS; i++)
      {
         wObject = gpGlobals->rgPoisonStatus[i][wPlayerIndex].wPoisonID;

         if (wObject != 0)
         {
            fPoisoned = TRUE;
            gpGlobals->rgPoisonStatus[i][wPlayerIndex].wPoisonScript =
               PAL_RunTriggerScript(gpGlobals->rgPoisonStatus[i][wPlayerIndex].wPoisonScript, wPlayerRole);
         }
      }

      if (fPoisoned)
      {
         PAL_BattleDelay(3, 0, TRUE);
         PAL_BattleUpdateFighters();
         if (PAL_BattleDisplayStatChange())
         {
            PAL_BattleDelay(6, 0, TRUE);
         }
      }
   }

   if (PAL_SkillRedesignEnabled() && g_Battle.BattleResult == kBattleResultOnGoing)
   {
      INT iRegenHeal = 0;
      BOOL fRegenCrit = FALSE;
      WORD wGourdHP = 0, wGourdMP = 0, wGourdSP = 0;
      PAL_ItemTickPlayerTurnEnd(wPlayerRole);
      PAL_SkillTickPlayerTurnEnd(wPlayerRole, &iRegenHeal, &fRegenCrit);
      if (iRegenHeal > 0 && gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
      {
         WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
         INT iFinalRegen = PAL_EquipScaleHealReceived(wPlayerRole, iRegenHeal);
         DWORD dwNewHP = (DWORD)gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] + (DWORD)iFinalRegen;
         PAL_BattleBackupStat();
         gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
         if (PAL_BattleDisplayStatChange())
         {
            PAL_BattleDelay(4, 0, TRUE);
         }
      }
      if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
      {
         PAL_EquipCalcGourdTurnRegen(wPlayerRole, &wGourdHP, &wGourdMP, &wGourdSP);
         if (wGourdHP > 0 || wGourdMP > 0 || wGourdSP > 0)
         {
            WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
            WORD wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole];
            DWORD dwNewHP = (DWORD)gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] + (DWORD)wGourdHP;
            DWORD dwNewMP = (DWORD)gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] + (DWORD)wGourdMP;
            PAL_BattleBackupStat();
            gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
            gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] = (WORD)((dwNewMP > wMaxMP) ? wMaxMP : dwNewMP);
            PAL_SkillRestorePlayerSP(wPlayerRole, wGourdSP);
            if (PAL_BattleDisplayStatChange())
            {
               PAL_BattleDelay(4, 0, TRUE);
            }
         }
      }
   }

   //
   // Update statuses
   //
   for (i = 0; i < kStatusAll; i++)
   {
      if (gpGlobals->rgPlayerStatus[wPlayerRole][i] > 0)
      {
         gpGlobals->rgPlayerStatus[wPlayerRole][i]--;
      }
   }
#endif
}

static INT
PAL_BattleEnemySelectEnemyTargetIndex(
   VOID
)
/*++
 Purpose:

 Select a attackable enemy randomly.

 Parameters:

 None.

 Return value:

 None.

 --*/
{
   int i;

   i = RandomLong(0, g_Battle.wMaxEnemyIndex);

   while (g_Battle.rgEnemy[i].wObjectID == 0 || g_Battle.rgEnemy[i].e.wHealth == 0)
   {
      i = RandomLong(0, g_Battle.wMaxEnemyIndex);
   }

   return i;
}

static INT
PAL_BattleEnemySelectTargetIndex(
   VOID
)
/*++
  Purpose:

    Select a attackable player randomly.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int i;

   i = RandomLong(0, gpGlobals->wMaxPartyMemberIndex);

   while (gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] == 0)
   {
      i = RandomLong(0, gpGlobals->wMaxPartyMemberIndex);
   }

   return i;
}

VOID
PAL_BattleEnemyPerformAction(
   WORD         wEnemyIndex
)
/*++
  Purpose:

    Perform the selected action for a player.

  Parameters:

    [IN]  wEnemyIndex - the index of the player.

  Return value:

    None.

--*/
{
   int        str, def, iCoverIndex, i, x, y, ex, ey, iSound;
   WORD       rgwElementalResistance[NUM_MAGIC_ELEMENTAL];
   WORD       wPlayerRole, w, wMagic, wMagicNum;
   SHORT      sTarget, sDamage;
   BOOL       fAutoDefend = FALSE, rgfMagAutoDefend[MAX_PLAYERS_IN_PARTY];

   PAL_BattleBackupStat();
   g_Battle.iBlow = 0;

   sTarget = PAL_BattleEnemySelectTargetIndex();
   wPlayerRole = gpGlobals->rgParty[sTarget].wPlayerRole;
   if (PAL_SkillRedesignEnabled() && !g_SkillBattle.fDummyBattle &&
       g_SkillBattle.fLingerSnakeForm &&
       g_SkillBattle.wPlayerCounterTurns[SKILL_ROLE_LINGER] > 0 &&
       wPlayerRole != SKILL_ROLE_LINGER &&
       gpGlobals->g.PlayerRoles.rgwHP[SKILL_ROLE_LINGER] > 0 &&
       gpGlobals->rgPlayerStatus[SKILL_ROLE_LINGER][kStatusSleep] == 0 &&
       gpGlobals->rgPlayerStatus[SKILL_ROLE_LINGER][kStatusConfused] == 0 &&
#ifdef PAL_CLASSIC
       gpGlobals->rgPlayerStatus[SKILL_ROLE_LINGER][kStatusParalyzed] == 0)
#else
       gpGlobals->rgPlayerStatus[SKILL_ROLE_LINGER][kStatusSlow] == 0)
#endif
   {
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (gpGlobals->rgParty[i].wPlayerRole == SKILL_ROLE_LINGER)
         {
            if (PAL_SkillRollLingerTaunt(PAL_GetPlayerDexterity(SKILL_ROLE_LINGER), -1))
            {
               sTarget = (SHORT)i;
               wPlayerRole = SKILL_ROLE_LINGER;
            }
            break;
         }
      }
   }
   wMagic = g_Battle.rgEnemy[wEnemyIndex].e.wMagic;
   if (PAL_StoryRedesignEnabled() && g_StoryBattle.iActiveHall >= 0)
   {
      wMagic = PAL_StorySelectHallEnemyMagic(wEnemyIndex, wMagic);
   }

   if (PAL_SkillRedesignEnabled() && g_SkillBattle.fDummyBattle)
   {
      // Test dummy has 0 attack and performs no offensive action
      goto end;
   }

   if (g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusSleep] > 0 ||
      g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusParalyzed] > 0 ||
      g_Battle.iHidingTime > 0)
   {
      //
      // Do nothing
      //
      goto end;
   }
   else if (g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusConfused] > 0)
   {
      INT  iTarget = PAL_BattleEnemySelectEnemyTargetIndex();
      if( iTarget == wEnemyIndex )
         goto end;
      INT  iX = PAL_X(g_Battle.rgEnemy[iTarget].pos);
      INT  iY = PAL_Y(g_Battle.rgEnemy[iTarget].pos);
      for (i = 0; i < 3; i++)
      {
         x = PAL_X(g_Battle.rgEnemy[wEnemyIndex].pos);
         y = PAL_Y(g_Battle.rgEnemy[wEnemyIndex].pos);

         x += iX;
         y += iY;

         x /= 2;
         y /= 2;

         g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(x, y);

         PAL_BattleDelay(1, 0, TRUE);
      }

      DWORD dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;
      x = (PAL_X(g_Battle.rgEnemy[wEnemyIndex].pos)+PAL_X(g_Battle.rgEnemy[iTarget].pos))/2;
      y = PAL_Y(g_Battle.rgEnemy[iTarget].pos)-PAL_RLEGetHeight(PAL_SpriteGetFrame(g_Battle.rgEnemy[iTarget].lpSprite,0))/3+10;
      for( i=9; i<12; i++ )
      {
         LPCBITMAPRLE b = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, i);

         PAL_DelayUntil(dwTime);
         dwTime = SDL_GetTicks() + BATTLE_FRAME_TIME;

         PAL_BattleMakeScene();
         VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

         PAL_RLEBlitToSurface(b, gpScreen, PAL_XY(x - PAL_RLEGetWidth(b) / 2, y - PAL_RLEGetHeight(b)));

         PAL_BattleUIUpdate();

         VIDEO_UpdateScreen(NULL);
      }

      int str = (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wAttackStrength;
      str += (g_Battle.rgEnemy[wEnemyIndex].e.wLevel + 6) * 6;
      int def = (SHORT)g_Battle.rgEnemy[iTarget].e.wDefense;
      def += (g_Battle.rgEnemy[iTarget].e.wLevel + 6) * 4;
      sDamage = PAL_CalcBaseDamage(str, def)*2/g_Battle.rgEnemy[iTarget].e.wPhysicalResistance;

      if (sDamage <= 0)
      {
         sDamage = 1;
      }

      g_Battle.rgEnemy[iTarget].e.wHealth -= sDamage;

      PAL_BattleDisplayStatChange();
      PAL_BattleShowPostMagicAnim();
      PAL_BattleDelay(5, 0, TRUE);

      g_Battle.rgEnemy[wEnemyIndex].pos = g_Battle.rgEnemy[wEnemyIndex].posOriginal;
      PAL_BattleDelay(2, 0, TRUE);

      PAL_BattlePostActionCheck(FALSE);
   }
   else if (wMagic != 0 &&
      RandomLong(0, 9) < g_Battle.rgEnemy[wEnemyIndex].e.wMagicRate &&
      g_Battle.rgEnemy[wEnemyIndex].rgwStatus[kStatusSilence] == 0)
   {
      //
      // Magical attack
      //
      if (wMagic == 0xFFFF)
      {
         //
         // Do nothing
         //
         goto end;
      }

      wMagicNum = gpGlobals->g.rgObject[wMagic].magic.wMagicNumber;

      str = (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wMagicStrength;
      str += (g_Battle.rgEnemy[wEnemyIndex].e.wLevel + 6) * 6;
      if (str < 0)
      {
         str = 0;
      }

      ex = PAL_X(g_Battle.rgEnemy[wEnemyIndex].pos);
      ey = PAL_Y(g_Battle.rgEnemy[wEnemyIndex].pos);

      ex += 12;
      ey += 6;

      g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(ex, ey);
      PAL_BattleDelay(1, 0, FALSE);

      ex += 4;
      ey += 2;

      g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(ex, ey);
      PAL_BattleDelay(1, 0, FALSE);

      AUDIO_PlaySound(g_Battle.rgEnemy[wEnemyIndex].e.wMagicSound);

      for (i = 0; i < g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames; i++)
      {
         g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
            g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames + i;
         PAL_BattleDelay(g_Battle.rgEnemy[wEnemyIndex].e.wActWaitFrames, 0, FALSE);
      }

      if (g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames == 0)
      {
         PAL_BattleDelay(1, 0, FALSE);
      }

      if (gpGlobals->g.lprgMagic[wMagicNum].wFireDelay == 0)
      {
         for (i = 0; i <= g_Battle.rgEnemy[wEnemyIndex].e.wAttackFrames; i++)
         {
            g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
               i - 1 + g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames + g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames;
            PAL_BattleDelay(g_Battle.rgEnemy[wEnemyIndex].e.wActWaitFrames, 0, FALSE);
         }
      }

      if (gpGlobals->g.lprgMagic[wMagicNum].wType != kMagicTypeNormal)
      {
         sTarget = -1;

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            w = gpGlobals->rgParty[i].wPlayerRole;

            if (gpGlobals->rgPlayerStatus[w][kStatusSleep] == 0 &&
#ifdef PAL_CLASSIC
               gpGlobals->rgPlayerStatus[w][kStatusParalyzed] == 0 &&
#else
               gpGlobals->rgPlayerStatus[w][kStatusSlow] == 0 &&
#endif
               gpGlobals->rgPlayerStatus[w][kStatusConfused] == 0 &&
               RandomLong(0, 2) == 0 &&
               gpGlobals->g.PlayerRoles.rgwHP[w] != 0)
            {
               rgfMagAutoDefend[i] = TRUE;
               g_Battle.rgPlayer[i].wCurrentFrame = 3;
            }
            else
            {
               rgfMagAutoDefend[i] = FALSE;
            }
         }
      }
      else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] == 0 &&
#ifdef PAL_CLASSIC
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] == 0 &&
#else
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSlow] == 0 &&
#endif
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] == 0 &&
         RandomLong(0, 2) == 0)
      {
         fAutoDefend = TRUE;
         g_Battle.rgPlayer[sTarget].wCurrentFrame = 3;
      }

//      PAL_BattleDelay(12, (WORD)(-((SHORT)wMagic)), FALSE);

      gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse =
         PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse, wPlayerRole);

      if (g_fScriptSuccess)
      {
         PAL_BattleShowEnemyMagicAnim(wEnemyIndex, wMagic, sTarget);

         gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess, wPlayerRole);
      }

      if ((SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wBaseDamage) > 0)
      {
         if (sTarget == -1)
         {
            //
            // damage all players
            //
            for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
            {
               w = gpGlobals->rgParty[i].wPlayerRole;
               if (gpGlobals->g.PlayerRoles.rgwHP[w] == 0)
               {
                  //
                  // skip dead players
                  //
                  continue;
               }

               def = PAL_GetPlayerDefense(w);

               for (x = 0; x < NUM_MAGIC_ELEMENTAL; x++)
               {
                  rgwElementalResistance[x] =
                     100 + PAL_GetPlayerElementalResistance(w, x);
               }

               sDamage = PAL_CalcMagicDamage(str, def, rgwElementalResistance,
                  100 + PAL_GetPlayerPoisonResistance(w), 20, wMagic);

               sDamage /= ((g_Battle.rgPlayer[i].fDefending ? 2 : 1) *
                  ((gpGlobals->rgPlayerStatus[w][kStatusProtect] > 0) ? 2 : 1)) +
                  (rgfMagAutoDefend[i] ? 1 : 0);

               if (PAL_SkillRedesignEnabled() && sDamage > 0 &&
                   gpGlobals->rgPlayerStatus[w][kStatusDualAttack] > 0 &&
                   gpGlobals->rgPlayerStatus[w][kStatusSleep] == 0 &&
                   gpGlobals->rgPlayerStatus[w][kStatusConfused] == 0 &&
#ifdef PAL_CLASSIC
                   gpGlobals->rgPlayerStatus[w][kStatusParalyzed] == 0 &&
#else
                   gpGlobals->rgPlayerStatus[w][kStatusSlow] == 0 &&
#endif
                   PAL_SkillRollDrunkEvade(PAL_GetPlayerDexterity(w), TRUE, -1))
               {
                  sDamage = 0;
                  g_Battle.rgPlayer[i].wCurrentFrame = 3;
               }

               if (PAL_SkillRedesignEnabled() && sDamage > 0)
               {
                  sDamage = (SHORT)PAL_EquipApplyIncomingMagicMod(w, sDamage, g_Battle.rgEnemy[wEnemyIndex].wObjectID);
                  sDamage = (SHORT)PAL_SkillAbsorbPlayerShield(w, (WORD)sDamage);
               }

               if (PAL_SkillRedesignEnabled() && sDamage > 0)
               {
                  INT iAdj = (INT)sDamage;
                  PAL_EquipTryQinglongSurvive(w, gpGlobals->g.PlayerRoles.rgwHP[w], &iAdj);
                  sDamage = (SHORT)iAdj;
               }

               if (sDamage > gpGlobals->g.PlayerRoles.rgwHP[w])
               {
                  sDamage = gpGlobals->g.PlayerRoles.rgwHP[w];
               }

#ifndef INVINCIBLE
               gpGlobals->g.PlayerRoles.rgwHP[w] -= sDamage;
#endif

               if (gpGlobals->g.PlayerRoles.rgwHP[w] == 0)
               {
                  AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwDeathSound[w]);
               }
            }
         }
         else
         {
            //
            // damage one player
            //
            def = PAL_GetPlayerDefense(wPlayerRole);

            for (x = 0; x < NUM_MAGIC_ELEMENTAL; x++)
            {
               rgwElementalResistance[x] =
                  100 + PAL_GetPlayerElementalResistance(wPlayerRole, x);
            }

            sDamage = PAL_CalcMagicDamage(str, def, rgwElementalResistance,
               100 + PAL_GetPlayerPoisonResistance(wPlayerRole), 20, wMagic);

            sDamage /= ((g_Battle.rgPlayer[sTarget].fDefending ? 2 : 1) *
               ((gpGlobals->rgPlayerStatus[wPlayerRole][kStatusProtect] > 0) ? 2 : 1)) +
               (fAutoDefend ? 1 : 0);

            if (PAL_SkillRedesignEnabled() && sDamage > 0 &&
                gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] > 0 &&
                gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] == 0 &&
                gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] == 0 &&
#ifdef PAL_CLASSIC
                gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] == 0 &&
#else
                gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSlow] == 0 &&
#endif
                PAL_SkillRollDrunkEvade(PAL_GetPlayerDexterity(wPlayerRole), TRUE, -1))
            {
               sDamage = 0;
               g_Battle.rgPlayer[sTarget].wCurrentFrame = 3;
            }

            if (PAL_SkillRedesignEnabled() && sDamage > 0)
            {
               INT iMagicRefl = PAL_EquipCalcQiankunReflect(wPlayerRole, sDamage, -1);
               if (iMagicRefl > 0 && (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > 0)
               {
                  g_Battle.rgEnemy[wEnemyIndex].e.wHealth =
                     ((SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > iMagicRefl)
                        ? (WORD)(g_Battle.rgEnemy[wEnemyIndex].e.wHealth - iMagicRefl)
                        : 0;
               }
               sDamage = (SHORT)PAL_EquipApplyIncomingMagicMod(wPlayerRole, sDamage, g_Battle.rgEnemy[wEnemyIndex].wObjectID);
               sDamage = (SHORT)PAL_SkillAbsorbPlayerShield(wPlayerRole, (WORD)sDamage);
            }

            if (PAL_SkillRedesignEnabled() && sDamage > 0)
            {
               INT iAdj = (INT)sDamage;
               PAL_EquipTryQinglongSurvive(wPlayerRole, gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole], &iAdj);
               sDamage = (SHORT)iAdj;
            }

            if (sDamage > gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole])
            {
               sDamage = gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole];
            }

#ifndef INVINCIBLE
            gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] -= sDamage;
#endif

            if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0)
            {
               AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwDeathSound[wPlayerRole]);
            }
         }
      }

      if (!gpGlobals->fAutoBattle)
      {
         PAL_BattleDisplayStatChange();
      }

      for (i = 0; i < 5; i++)
      {
         if (sTarget == -1)
         {
            for (x = 0; x <= gpGlobals->wMaxPartyMemberIndex; x++)
            {
               if (g_Battle.rgPlayer[x].wPrevHP ==
                  gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[x].wPlayerRole])
               {
                  //
                  // Skip unaffected players
                  //
                  continue;
               }

               g_Battle.rgPlayer[x].wCurrentFrame = 4;
               if (i > 0)
               {
                  g_Battle.rgPlayer[x].pos =
                     PAL_XY(PAL_X(g_Battle.rgPlayer[x].pos) + (8 >> i),
                            PAL_Y(g_Battle.rgPlayer[x].pos) + (4 >> i));
               }
               g_Battle.rgPlayer[x].iColorShift = ((i < 3) ? 6 : 0);
            }
         }
         else
         {
            g_Battle.rgPlayer[sTarget].wCurrentFrame = 4;
            if (i > 0)
            {
               g_Battle.rgPlayer[sTarget].pos =
                  PAL_XY(PAL_X(g_Battle.rgPlayer[sTarget].pos) + (8 >> i),
                         PAL_Y(g_Battle.rgPlayer[sTarget].pos) + (4 >> i));
            }
            g_Battle.rgPlayer[sTarget].iColorShift = ((i < 3) ? 6 : 0);
         }

         PAL_BattleDelay(1, 0, FALSE);
      }

      g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame = 0;
      g_Battle.rgEnemy[wEnemyIndex].pos = g_Battle.rgEnemy[wEnemyIndex].posOriginal;

      PAL_BattleDelay(1, 0, FALSE);
      PAL_BattleUpdateFighters();

      PAL_BattlePostActionCheck(TRUE);
      PAL_BattleDelay(8, 0, TRUE);
   }
   else
   {
      //
      // Physical attack
      //
      WORD wFrameBak = g_Battle.rgPlayer[sTarget].wCurrentFrame;

      str = (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wAttackStrength;
      str += (g_Battle.rgEnemy[wEnemyIndex].e.wLevel + 6) * 6;
      if (str < 0)
      {
         str = 0;
      }

      def = PAL_GetPlayerDefense(wPlayerRole);

      if (g_Battle.rgPlayer[sTarget].fDefending)
      {
         def *= 2;
      }

      if(gConfig.fIsWIN95 && g_Battle.ActionQueue[g_Battle.iCurAction].fIsSecond && g_Battle.rgEnemy[wEnemyIndex].e.wMagic == 0)
          AUDIO_PlaySound(g_Battle.rgEnemy[wEnemyIndex].e.wMagicSound);
      else
      AUDIO_PlaySound(g_Battle.rgEnemy[wEnemyIndex].e.wAttackSound);

      BOOL fJingangCover = FALSE;
      iCoverIndex = -1;

      fAutoDefend = (RandomLong(0, 16) >= 10);

      if (PAL_SkillRedesignEnabled() && !fAutoDefend &&
          gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] > 0 &&
          PAL_SkillRollDrunkEvade(PAL_GetPlayerDexterity(wPlayerRole), FALSE, -1))
      {
         fAutoDefend = TRUE;
      }

      if (PAL_SkillRedesignEnabled() && !fAutoDefend &&
          PAL_EquipRollNightCloakEvade(wPlayerRole, -1))
      {
         fAutoDefend = TRUE;
      }

      //
      // Check if the inflictor should be protected
      //
      if ((PAL_IsPlayerDying(wPlayerRole) ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] > 0 ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] > 0 ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] > 0) && fAutoDefend)
      {
         w = gpGlobals->g.PlayerRoles.rgwCoveredBy[wPlayerRole];

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            if (gpGlobals->rgParty[i].wPlayerRole == w)
            {
               iCoverIndex = i;
               break;
            }
         }

         if (iCoverIndex != -1)
         {
            if (PAL_IsPlayerDying(gpGlobals->rgParty[iCoverIndex].wPlayerRole) ||
               gpGlobals->rgPlayerStatus[gpGlobals->rgParty[iCoverIndex].wPlayerRole][kStatusConfused] > 0 ||
               gpGlobals->rgPlayerStatus[gpGlobals->rgParty[iCoverIndex].wPlayerRole][kStatusSleep] > 0 ||
               gpGlobals->rgPlayerStatus[gpGlobals->rgParty[iCoverIndex].wPlayerRole][kStatusParalyzed] > 0)
            {
               iCoverIndex = -1;
            }
         }
      }

      // [261] 金罡珠: when an ally is dying and hit by a physical attack (not evaded), wearer steps in to tank (-35% dmg)
      if (PAL_SkillRedesignEnabled() && !fAutoDefend && iCoverIndex == -1)
      {
         INT iJG = PAL_EquipFindJingangCoverPartyIndex(wPlayerRole);
         if (iJG >= 0)
         {
            iCoverIndex = iJG;
            fJingangCover = TRUE;
         }
      }

      //
      // If no one can cover the inflictor and inflictor is in a
      // bad status, don't evade
      //
      if (iCoverIndex == -1 &&
         (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] > 0 ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] > 0 ||
#ifdef PAL_CLASSIC
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] > 0))
#else
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSlow] > 0))
#endif
      {
         fAutoDefend = FALSE;
      }

      for (i = 0; i < g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames; i++)
      {
         g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
            g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames + i;
         PAL_BattleDelay(2, 0, FALSE);
      }

      for (i = 0; i < 3 - g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames; i++)
      {
         x = PAL_X(g_Battle.rgEnemy[wEnemyIndex].pos) - 2;
         y = PAL_Y(g_Battle.rgEnemy[wEnemyIndex].pos) - 1;
         g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(x, y);
         PAL_BattleDelay(1, 0, FALSE);
      }
	  if (!gConfig.fIsWIN95 || g_Battle.rgEnemy[wEnemyIndex].e.wActionSound != 0)
      {
         AUDIO_PlaySound(g_Battle.rgEnemy[wEnemyIndex].e.wActionSound);
      }
      PAL_BattleDelay(1, 0, FALSE);

      ex = PAL_X(g_Battle.rgPlayer[sTarget].pos) - 44;
      ey = PAL_Y(g_Battle.rgPlayer[sTarget].pos) - 16;

      iSound = g_Battle.rgEnemy[wEnemyIndex].e.wCallSound;

      if (iCoverIndex != -1)
      {
         iSound = gpGlobals->g.PlayerRoles.rgwCoverSound[gpGlobals->rgParty[iCoverIndex].wPlayerRole];

         g_Battle.rgPlayer[iCoverIndex].wCurrentFrame = 3;

         x = PAL_X(g_Battle.rgPlayer[sTarget].pos) - 24;
         y = PAL_Y(g_Battle.rgPlayer[sTarget].pos) - 12;

         g_Battle.rgPlayer[iCoverIndex].pos = PAL_XY(x, y);
      }
      else if (fAutoDefend)
      {
         g_Battle.rgPlayer[sTarget].wCurrentFrame = 3;
         iSound = gpGlobals->g.PlayerRoles.rgwCoverSound[wPlayerRole];
      }

      if (g_Battle.rgEnemy[wEnemyIndex].e.wAttackFrames == 0)
      {
         g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
            g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames - 1;

         g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(ex, ey);

         PAL_BattleDelay(2, 0, FALSE);
      }
      else
      {
         for (i = 0; i <= g_Battle.rgEnemy[wEnemyIndex].e.wAttackFrames; i++)
         {
            g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame =
               g_Battle.rgEnemy[wEnemyIndex].e.wIdleFrames +
               g_Battle.rgEnemy[wEnemyIndex].e.wMagicFrames + i - 1;

            g_Battle.rgEnemy[wEnemyIndex].pos = PAL_XY(ex, ey);

            PAL_BattleDelay(g_Battle.rgEnemy[wEnemyIndex].e.wActWaitFrames, 0, FALSE);
         }
      }

      {
         WORD wHitRole = (fJingangCover && iCoverIndex != -1)
            ? gpGlobals->rgParty[iCoverIndex].wPlayerRole
            : wPlayerRole;
         SHORT iHitPartyIdx = (fJingangCover && iCoverIndex != -1)
            ? (SHORT)iCoverIndex
            : sTarget;

         if (!fAutoDefend)
         {
            INT iHitDef = (fJingangCover && iCoverIndex != -1)
               ? (INT)PAL_GetPlayerDefense(wHitRole)
               : def;

            if (!fJingangCover)
            {
               g_Battle.rgPlayer[sTarget].wCurrentFrame = 4;
            }

            sDamage = PAL_CalcPhysicalAttackDamage(str + RandomLong(0, 2), iHitDef, 2);
            sDamage += RandomLong(0, 1);

            if (gpGlobals->rgPlayerStatus[wHitRole][kStatusProtect])
            {
               sDamage /= 2;
            }

            if (PAL_SkillRedesignEnabled() && sDamage > 0)
            {
               sDamage = (SHORT)PAL_EquipApplyIncomingPhysMod(
                  wHitRole, sDamage, g_Battle.rgEnemy[wEnemyIndex].wObjectID, fJingangCover);
            }

            if (PAL_SkillRedesignEnabled() && sDamage > 0)
            {
               INT iThorns = PAL_EquipCalcGhostThornsDamage(wHitRole, sDamage);
               if (iThorns > 0 && (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > 0)
               {
                  g_Battle.rgEnemy[wEnemyIndex].e.wHealth =
                     ((SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > iThorns)
                        ? (WORD)(g_Battle.rgEnemy[wEnemyIndex].e.wHealth - iThorns)
                        : 0;
               }
               sDamage = (SHORT)PAL_SkillAbsorbPlayerShield(wHitRole, (WORD)sDamage);
            }

            if (PAL_SkillRedesignEnabled() && sDamage > 0)
            {
               INT iAdj = (INT)sDamage;
               PAL_EquipTryQinglongSurvive(wHitRole, gpGlobals->g.PlayerRoles.rgwHP[wHitRole], &iAdj);
               sDamage = (SHORT)iAdj;
            }

            if ((SHORT)gpGlobals->g.PlayerRoles.rgwHP[wHitRole] < sDamage)
            {
               sDamage = gpGlobals->g.PlayerRoles.rgwHP[wHitRole];
            }

            if (sDamage <= 0 && !PAL_SkillRedesignEnabled())
            {
               sDamage = 1;
            }

#ifndef INVINCIBLE
            gpGlobals->g.PlayerRoles.rgwHP[wHitRole] -= sDamage;
#endif

            PAL_BattleDisplayStatChange();

            g_Battle.rgPlayer[iHitPartyIdx].iColorShift = 6;
         }
         if (!gConfig.fIsWIN95 || iSound != 0)
         {
            AUDIO_PlaySound(iSound);
         }
         PAL_BattleDelay(1, 0, FALSE);

         g_Battle.rgPlayer[iHitPartyIdx].iColorShift = 0;

         if (iCoverIndex != -1)
         {
            g_Battle.rgEnemy[wEnemyIndex].pos =
               PAL_XY(PAL_X(g_Battle.rgEnemy[wEnemyIndex].pos) - 10,
                      PAL_Y(g_Battle.rgEnemy[wEnemyIndex].pos) - 8);
            g_Battle.rgPlayer[iCoverIndex].pos =
               PAL_XY(PAL_X(g_Battle.rgPlayer[iCoverIndex].pos) + 4,
                      PAL_Y(g_Battle.rgPlayer[iCoverIndex].pos) + 2);
         }
         else
         {
            g_Battle.rgPlayer[sTarget].pos =
               PAL_XY(PAL_X(g_Battle.rgPlayer[sTarget].pos) + 8,
                      PAL_Y(g_Battle.rgPlayer[sTarget].pos) + 4);
         }

         PAL_BattleDelay(1, 0, FALSE);

         if (gpGlobals->g.PlayerRoles.rgwHP[wHitRole] == 0)
         {
            AUDIO_PlaySound(gpGlobals->g.PlayerRoles.rgwDeathSound[wHitRole]);
            wFrameBak = 2;
         }
         else if (PAL_IsPlayerDying(wHitRole))
         {
            wFrameBak = 1;
         }

         if (iCoverIndex == -1)
         {
            g_Battle.rgPlayer[sTarget].pos =
               PAL_XY(PAL_X(g_Battle.rgPlayer[sTarget].pos) + 2,
                      PAL_Y(g_Battle.rgPlayer[sTarget].pos) + 1);
         }

         PAL_BattleDelay(3, 0, FALSE);

         g_Battle.rgEnemy[wEnemyIndex].pos = g_Battle.rgEnemy[wEnemyIndex].posOriginal;
         g_Battle.rgEnemy[wEnemyIndex].wCurrentFrame = 0;

         PAL_BattleDelay(1, 0, FALSE);

         g_Battle.rgPlayer[iHitPartyIdx].wCurrentFrame = wFrameBak;
         PAL_BattleDelay(1, 0, TRUE);
      }

      PAL_BattleDelay(4, 0, TRUE);

      PAL_BattleUpdateFighters();

      if (iCoverIndex == -1 && !fAutoDefend &&
         g_Battle.rgEnemy[wEnemyIndex].e.wAttackEquivItemRate >= RandomLong(1, 10) &&
		 PAL_GetPlayerPoisonResistance(wPlayerRole) < RandomLong(1, 100) )
      {
         i = g_Battle.rgEnemy[wEnemyIndex].e.wAttackEquivItem;
         gpGlobals->g.rgObject[i].item.wScriptOnUse =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[i].item.wScriptOnUse, wPlayerRole);
      }

      PAL_BattlePostActionCheck(TRUE);

      // Zhao Ling'er Snake Physics counter-attack check
      if (PAL_SkillRedesignEnabled() &&
          gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0 &&
          g_Battle.rgEnemy[wEnemyIndex].wObjectID != 0 &&
          (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > 0 &&
          PAL_SkillRollPlayerCounter(wPlayerRole, PAL_GetPlayerDexterity(wPlayerRole), -1))
      {
         SKILLDAMAGERESULT ctrRes;
         WORD wLv = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
         WORD wEDef = (WORD)(g_Battle.rgEnemy[wEnemyIndex].e.wDefense + (g_Battle.rgEnemy[wEnemyIndex].e.wLevel + 6) * 4);
         WORD wEHP = g_Battle.rgEnemy[wEnemyIndex].e.wHealth;
         WORD wEMaxHP = (g_SkillBattle.wEnemyMaxHP[wEnemyIndex] > 0) ? g_SkillBattle.wEnemyMaxHP[wEnemyIndex] : wEHP;
         BOOL fAdvSnake = PAL_SkillIsUnlocked(kSkillLE_SnakeSingleAdv, (wLv > 0 ? wLv : 1)) &&
                          PAL_SkillCheckProfPrereqs(kSkillLE_SnakeSingleAdv);
         SKILLID ctrSkill = fAdvSnake ? kSkillLE_SnakeSingleAdv : kSkillLE_SnakeSingle;
         // Snake skills now split damage across 2 hits (~50% per hit), so scale single counter hit to keep 60%/80% total power
         FLOAT flCtrMult = fAdvSnake ? 1.20f : 1.60f;
         INT iCtrDmg;

         PAL_BattleBackupStat();
         PAL_SkillCalcAttackSkill(
            ctrSkill, (wLv > 0 ? wLv : 1),
            PAL_GetPlayerAttackStrength(wPlayerRole),
            PAL_GetPlayerMagicStrength(wPlayerRole),
            PAL_GetPlayerDefense(wPlayerRole),
            PAL_GetPlayerDexterity(wPlayerRole),
            PAL_GetPlayerFleeRate(wPlayerRole),
            (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] > 0),
            wEDef, wEHP, wEMaxHP,
            g_Battle.rgEnemy[wEnemyIndex].e.wElemResistance,
            g_Battle.rgEnemy[wEnemyIndex].e.wPoisonResistance,
            g_Battle.rgEnemy[wEnemyIndex].e.wPhysicalResistance,
            kHolyNormal, PAL_BattleEnemyIsBoss(wEnemyIndex), -1, &ctrRes);

         iCtrDmg = (INT)(ctrRes.iDamage * flCtrMult + 0.5f);
         iCtrDmg = PAL_SkillApplyWineBuffBonus(iCtrDmg, wPlayerRole);
         if (iCtrDmg < 1) iCtrDmg = 1;
         g_Battle.rgEnemy[wEnemyIndex].e.wHealth -= (SHORT)iCtrDmg;

         if (g_Battle.rgEnemy[wEnemyIndex].lpSprite != NULL)
         {
            SHORT sOldTarget = g_Battle.rgPlayer[sTarget].action.sTarget;
            g_Battle.rgPlayer[sTarget].action.sTarget = (SHORT)wEnemyIndex;
            PAL_BattleShowPlayerAttackAnim((WORD)sTarget, FALSE);
            g_Battle.rgPlayer[sTarget].action.sTarget = sOldTarget;
         }
         PAL_BattleDisplayStatChange();
         PAL_BattleDelay(4, 0, TRUE);
         PAL_BattlePostActionCheck(FALSE);
      }
   }

end:
#ifndef PAL_CLASSIC
   //
   // Check poisons
   //
   if (!g_Battle.rgEnemy[wEnemyIndex].fDualMove)
   {
      PAL_BattleBackupStat();

      for (i = 0; i < MAX_POISONS; i++)
      {
         if (g_Battle.rgEnemy[wEnemyIndex].rgPoisons[i].wPoisonID != 0)
         {
            g_Battle.rgEnemy[wEnemyIndex].rgPoisons[i].wPoisonScript =
               PAL_RunTriggerScript(g_Battle.rgEnemy[wEnemyIndex].rgPoisons[i].wPoisonScript, wEnemyIndex);
         }
      }

      if (PAL_SkillRedesignEnabled() && g_Battle.rgEnemy[wEnemyIndex].wObjectID != 0 &&
          (SHORT)g_Battle.rgEnemy[wEnemyIndex].e.wHealth > 0)
      {
         INT iBleedDmg = 0;
         PAL_SkillTickEnemyTurnEnd(wEnemyIndex, &iBleedDmg);
         if (iBleedDmg > 0)
         {
            g_Battle.rgEnemy[wEnemyIndex].e.wHealth -= (SHORT)iBleedDmg;
         }
      }

      if (PAL_BattleDisplayStatChange())
      {
         PAL_BattleDelay(6, 0, FALSE);
      }
   }

   PAL_BattlePostActionCheck(FALSE);

   if (PAL_SkillRedesignEnabled() && g_SkillBattle.fDummyBattle &&
       g_Battle.rgEnemy[wEnemyIndex].wObjectID != 0 &&
       g_Battle.rgEnemy[wEnemyIndex].e.wHealth < 30000)
   {
      PAL_BattleBackupStat();
      g_Battle.rgEnemy[wEnemyIndex].e.wHealth = 30000;
      if (PAL_BattleDisplayStatChange())
      {
         PAL_BattleDelay(5, 0, FALSE);
      }
   }

   //
   // Update statuses
   //
   for (i = 0; i < kStatusAll; i++)
   {
      if (g_Battle.rgEnemy[wEnemyIndex].rgwStatus[i] > 0)
      {
         g_Battle.rgEnemy[wEnemyIndex].rgwStatus[i]--;
      }
   }
#else
   i = 0; // do nothing
#endif
}

VOID
PAL_BattleStealFromEnemy(
   WORD           wTarget,
   WORD           wStealRate
)
/*++
  Purpose:

    Steal from the enemy.

  Parameters:

    [IN]  wTarget - the target enemy index.

    [IN]  wStealRate - the rate of successful theft.

  Return value:

    None.

--*/
{
   int   iPlayerIndex = g_Battle.wMovingPlayerIndex;
   int   offset, x, y, i;
   WCHAR s[256] = L"";

   g_Battle.rgPlayer[iPlayerIndex].wCurrentFrame = 10;
   offset = ((INT)wTarget - iPlayerIndex) * 8;

   x = PAL_X(g_Battle.rgEnemy[wTarget].pos) + 64 - offset;
   y = PAL_Y(g_Battle.rgEnemy[wTarget].pos) + 22 + offset;

   g_Battle.rgPlayer[iPlayerIndex].pos = PAL_XY(x, y);

   PAL_BattleDelay(1, 0, TRUE);

   for (i = 0; i < 5; i++)
   {
      x -= i + 8;
      y -= 4;

      g_Battle.rgPlayer[iPlayerIndex].pos = PAL_XY(x, y);

      if (i == 4)
      {
         g_Battle.rgEnemy[wTarget].iColorShift = 6;
      }

      PAL_BattleDelay(1, 0, TRUE);
   }

   g_Battle.rgEnemy[wTarget].iColorShift = 0;
   x--;
   g_Battle.rgPlayer[iPlayerIndex].pos = PAL_XY(x, y);
   PAL_BattleDelay(3, 0, TRUE);

   g_Battle.rgPlayer[iPlayerIndex].state = kFighterWait;
   g_Battle.rgPlayer[iPlayerIndex].flTimeMeter = 0;
   PAL_BattleUpdateFighters();
   PAL_BattleDelay(1, 0, TRUE);

   {
      BOOL fStealSuccess = FALSE;
      if (PAL_SkillRedesignEnabled())
      {
         WORD wThiefRole = gpGlobals->rgParty[iPlayerIndex].wPlayerRole;
         INT iPct = PAL_ItemCalcStealChancePct(wThiefRole, g_Battle.rgEnemy[wTarget].e.wStealItem);
         fStealSuccess = (g_Battle.rgEnemy[wTarget].e.nStealItem > 0 && RandomLong(1, 100) <= iPct);
      }
      else
      {
         fStealSuccess = (g_Battle.rgEnemy[wTarget].e.nStealItem > 0 &&
            (RandomLong(0, 10) <= wStealRate || wStealRate == 0));
      }
      if (fStealSuccess)
   {
      if (g_Battle.rgEnemy[wTarget].e.wStealItem == 0)
      {
         //
         // stolen coins
         //
         int c = g_Battle.rgEnemy[wTarget].e.nStealItem / RandomLong(2, 3);
         g_Battle.rgEnemy[wTarget].e.nStealItem -= c;
         gpGlobals->dwCash += c;

         if (c > 0)
         {
#ifdef PAL_CLASSIC
            PAL_swprintf(s, sizeof(s) / sizeof(WCHAR), L"@%ls @%d @%ls@", PAL_GetWord(34), c, PAL_GetWord(10));
#else
            PAL_swprintf(s, sizeof(s) / sizeof(WCHAR), L"%ls %d %ls", PAL_GetWord(34), c, PAL_GetWord(10));
#endif
         }
      }
      else
      {
         //
         // stolen item
         //
         g_Battle.rgEnemy[wTarget].e.nStealItem--;
         PAL_AddItemToInventory(g_Battle.rgEnemy[wTarget].e.wStealItem, 1);
#ifdef PAL_CLASSIC
         PAL_swprintf(s, sizeof(s) / sizeof(WCHAR), L"%ls@%ls@", PAL_GetWord(34), PAL_GetWord(g_Battle.rgEnemy[wTarget].e.wStealItem));
#else
         PAL_swprintf(s, sizeof(s) / sizeof(WCHAR), L"%ls %ls", PAL_GetWord(34), PAL_GetWord(g_Battle.rgEnemy[wTarget].e.wStealItem));
#endif
	  }

      if (s[0] != '\0')
      {
#ifdef PAL_CLASSIC
         PAL_StartDialog(kDialogCenterWindow, 0, 0, FALSE);
         PAL_ShowDialogText(s);
#else
         PAL_BattleUIShowText(s, 800);
#endif
      }
      }
   }
}

VOID
PAL_BattleSimulateMagic(
   SHORT      sTarget,
   WORD       wMagicObjectID,
   WORD       wBaseDamage
)
/*++
  Purpose:

    Simulate a magic for players. Mostly used in item throwing script.

  Parameters:

    [IN]  sTarget - the target enemy index. -1 = all enemies.

    [IN]  wMagicObjectID - the object ID of the magic to be simulated.

    [IN]  wBaseDamage - the base damage of the simulation.

  Return value:

    None.

--*/
{
   SHORT   sDamage;
   int     i, def;

   if (gpGlobals->g.rgObject[wMagicObjectID].magic.wFlags & kMagicFlagApplyToAll)
   {
      sTarget = -1;
   }
   else if (sTarget == -1)
   {
      sTarget = PAL_BattleSelectAutoTargetFrom(sTarget);
   }

   //
   // Show the magic animation
   //
   PAL_BattleShowPlayerOffMagicAnim(0xFFFF, wMagicObjectID, sTarget, FALSE);

   if (gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[wMagicObjectID].magic.wMagicNumber].wBaseDamage > 0 ||
      wBaseDamage > 0)
   {
      if (sTarget == -1)
      {
         //
         // Apply to all enemies
         //
         for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
         {
            if (g_Battle.rgEnemy[i].wObjectID == 0)
            {
               continue;
            }

            def = (SHORT)g_Battle.rgEnemy[i].e.wDefense;
            def += (g_Battle.rgEnemy[i].e.wLevel + 6) * 4;

            if (def < 0)
            {
               def = 0;
            }

            sDamage = PAL_CalcMagicDamage(wBaseDamage, (WORD)def, g_Battle.rgEnemy[i].e.wElemResistance,
               g_Battle.rgEnemy[i].e.wPoisonResistance, 1, wMagicObjectID);

            if (sDamage < 0)
            {
               sDamage = 0;
            }

            g_Battle.rgEnemy[i].e.wHealth -= sDamage;
         }
      }
      else
      {
         //
         // Apply to one enemy
         //
         def = (SHORT)g_Battle.rgEnemy[sTarget].e.wDefense;
         def += (g_Battle.rgEnemy[sTarget].e.wLevel + 6) * 4;

         if (def < 0)
         {
            def = 0;
         }

         sDamage = PAL_CalcMagicDamage(wBaseDamage, (WORD)def, g_Battle.rgEnemy[sTarget].e.wElemResistance,
            g_Battle.rgEnemy[sTarget].e.wPoisonResistance, 1, wMagicObjectID);

         if (sDamage < 0)
         {
            sDamage = 0;
         }

         g_Battle.rgEnemy[sTarget].e.wHealth -= sDamage;
      }
   }
}
