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

static struct MAGICITEM
{
   WORD         wMagic;
   WORD         wMP;
   BOOL         fEnabled;
   BOOL         fWeaponMismatch;
   BOOL         fProfLocked;
} rgMagicItem[64];

static int     g_iNumMagic = 0;
static int     g_iCurrentItem = 0;
static WORD    g_wPlayerMP = 0;
static WORD    g_wMagicMenuRole = 0;
static BOOL    g_fMagicInBattle = TRUE;
static INT     g_iMagicFilterIndex = 1;

INT
PAL_MagicMenuGetFilterCount(
   WORD         wPlayerRole
)
{
   return (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wPlayerRole)) ? 6 : 2;
}

LPCWSTR
PAL_MagicMenuGetFilterLabel(
   WORD         wPlayerRole,
   INT          iFilterIndex
)
{
   switch (iFilterIndex)
   {
   case 0: return L"可用";
   case 1: return L"全部";
   case 2: return PAL_SkillGetSchoolShortName(wPlayerRole, 0);
   case 3: return PAL_SkillGetSchoolShortName(wPlayerRole, 1);
   case 4: return PAL_SkillGetSchoolShortName(wPlayerRole, 2);
   case 5: return PAL_SkillGetSchoolShortName(wPlayerRole, 3);
   default: return L"全部";
   }
}

INT
PAL_MagicMenuGetCurrentFilter(
   VOID
)
{
   return g_iMagicFilterIndex;
}

static LPCWSTR
PAL_MagicMenuGetItemName(
   WORD         wMagic
)
{
   if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wMagic))
   {
      WORD wLevel = (gpGlobals != NULL) ? gpGlobals->g.PlayerRoles.rgwLevel[g_wMagicMenuRole] : 1;
      if (wLevel == 0) wLevel = 1;
      return PAL_SkillGetDisplayName(PAL_SkillIDFromObjectID(wMagic), wLevel);
   }
   return PAL_GetWord(wMagic);
}

static INT
PAL_MagicCalcTextWidthPx(
   LPCWSTR         pszText
)
{
   INT w = 0;
   if (pszText == NULL) return 0;
   while (*pszText != L'\0')
   {
      w += (*pszText < 0x100) ? 8 : 16;
      pszText++;
   }
   return w;
}

static VOID
PAL_MagicCopyClippedByWidth(
   LPCWSTR         pszSrc,
   WCHAR          *pszOut,
   size_t          cchOut,
   INT             iMaxPx
)
{
   size_t i = 0;
   INT w = 0;
   if (pszOut == NULL || cchOut == 0) return;
   pszOut[0] = L'\0';
   if (pszSrc == NULL) return;
   while (pszSrc[i] != L'\0' && pszSrc[i] != L'*' && i + 1 < cchOut)
   {
      INT cw = (pszSrc[i] < 0x100) ? 8 : 16;
      if (w + cw > iMaxPx) break;
      pszOut[i] = pszSrc[i];
      w += cw;
      i++;
   }
   pszOut[i] = L'\0';
}

WORD
PAL_MagicSelectionMenuUpdate(
   VOID
)
/*++
  Purpose:

    Update the magic selection menu.

  Parameters:

    None.

  Return value:

    The selected magic. 0 if cancelled, 0xFFFF if not confirmed.

--*/
{
   int         i, j, k, line, item_delta;
   BYTE        bColor;
   WORD        wScript;
   const int   iItemsPerLine = 32 / gConfig.dwWordLength;
   const int   iItemTextWidth = 8 * gConfig.dwWordLength + 7;
   const int   iLinesPerPage = 5 - gConfig.ScreenLayout.ExtraMagicDescLines;
   const int   iBoxYOffset = gConfig.ScreenLayout.ExtraMagicDescLines * 16;
   const int   iCursorXOffset = gConfig.dwWordLength * 5 / 2;
   const int   iPageLineOffset = iLinesPerPage / 2;

   //
   // Check for inputs
   //
   if (g_InputState.dwKeyPress & kKeyUp)
   {
      item_delta = -iItemsPerLine;
   }
   else if (g_InputState.dwKeyPress & kKeyDown)
   {
      item_delta = iItemsPerLine;
   }
   else if (g_InputState.dwKeyPress & kKeyLeft)
   {
      item_delta = -1;
   }
   else if (g_InputState.dwKeyPress & kKeyRight)
   {
      item_delta = 1;
   }
   else if (g_InputState.dwKeyPress & kKeyPgUp)
   {
      item_delta = -(iItemsPerLine * iLinesPerPage);
   }
   else if (g_InputState.dwKeyPress & kKeyPgDn)
   {
      item_delta = iItemsPerLine * iLinesPerPage;
   }
   else if (g_InputState.dwKeyPress & kKeyHome)
   {
      item_delta = -g_iCurrentItem;
   }
   else if (g_InputState.dwKeyPress & kKeyEnd)
   {
      item_delta = g_iNumMagic - g_iCurrentItem - 1;
   }
   else if (g_InputState.dwKeyPress & kKeyMenu)
   {
      return 0;
   }
   else if (!g_fMagicInBattle && (g_InputState.dwKeyPress & kKeyInspect))
   {
      INT nFilters = PAL_MagicMenuGetFilterCount(g_wMagicMenuRole);
      INT iNext = (g_iMagicFilterIndex + 1) % nFilters;
      PAL_MagicSelectionMenuInitWithFilter(g_wMagicMenuRole, FALSE, 0, iNext);
      item_delta = 0;
   }
   else
   {
      item_delta = 0;
   }

   //
   // Make sure the current menu item index is in bound
   //
   if (g_iNumMagic <= 0)
   {
      PAL_CreateBoxWithShadow(PAL_XY(10, 42 + iBoxYOffset), iLinesPerPage - 1, 16, 1, FALSE, 0);
      PAL_DrawText(L"（此分类暂无仙术，按Tab切换）", PAL_XY(38, 72 + iBoxYOffset),
         DESCTEXT_COLOR, TRUE, FALSE, FALSE);
      if (!g_fMagicInBattle)
      {
         INT t, nFilters = PAL_MagicMenuGetFilterCount(g_wMagicMenuRole);
         PAL_DrawText(L"Tab:", PAL_XY(12, 148), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
         for (t = 0; t < nFilters; t++)
         {
            BYTE bTabCol = (t == g_iMagicFilterIndex) ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR_INACTIVE;
            PAL_DrawText(PAL_MagicMenuGetFilterLabel(g_wMagicMenuRole, t),
               PAL_XY(52 + t * 44, 148), bTabCol, TRUE, FALSE, FALSE);
         }
      }
      if (g_InputState.dwKeyPress & (kKeyMenu | kKeySearch))
      {
         return 0;
      }
      return 0xFFFF;
   }

   if (g_iCurrentItem + item_delta < 0)
      g_iCurrentItem = 0;
   else if (g_iCurrentItem + item_delta >= g_iNumMagic)
      g_iCurrentItem = g_iNumMagic-1;
   else
      g_iCurrentItem += item_delta;

   //
   // Create the box.
   //
   PAL_CreateBoxWithShadow(PAL_XY(10, 42 + iBoxYOffset), iLinesPerPage - 1, 16, 1, FALSE, 0);

   if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(rgMagicItem[g_iCurrentItem].wMagic))
   {
      SKILLID skillId = PAL_SkillIDFromObjectID(rgMagicItem[g_iCurrentItem].wMagic);
      const SKILLDEF *def = PAL_SkillGetDef(skillId);
      WORD wLevel = (gpGlobals != NULL) ? gpGlobals->g.PlayerRoles.rgwLevel[g_wMagicMenuRole] : 1;
      if (wLevel == 0) wLevel = 1;

      if (def != NULL)
      {
         BOOL fHasSecondLine = FALSE;
         if (rgMagicItem[g_iCurrentItem].fWeaponMismatch)
         {
            PAL_DrawText(L"武器不合适（下菜单可切换）", PAL_XY(100, 19), 0x17, TRUE, FALSE, FALSE);
            fHasSecondLine = TRUE;
         }
         else if (rgMagicItem[g_iCurrentItem].fProfLocked)
         {
            WCHAR szProg[96];
            szProg[0] = L'\0';
            PAL_SkillGetPrereqHint(skillId, szProg, sizeof(szProg) / sizeof(WCHAR));
            if (szProg[0] != L'\0')
            {
               PAL_DrawText(szProg, PAL_XY(100, 19), 0x2C, TRUE, FALSE, FALSE);
               fHasSecondLine = TRUE;
            }
         }
         else if (def->wMasterProf > 0)
         {
            WCHAR szProg[96];
            WORD wCurProf = PAL_SkillGetProficiency(skillId);
            BOOL fAdvTier = (def->tier == kSkillTierAdvSingle || def->tier == kSkillTierAdvAll);
            LPCWSTR szFmt;
            if (def->school == kSchoolFiveElem)
            {
               szFmt = fAdvTier
                  ? ((wCurProf >= def->wMasterProf) ? L"五行高阶:%u/%u (已满)" : L"五行高阶:%u/%u")
                  : ((wCurProf >= def->wMasterProf) ? L"五行初阶:%u/%u (已满)" : L"五行初阶:%u/%u");
            }
            else
            {
               szFmt = fAdvTier
                  ? ((wCurProf >= def->wMasterProf) ? L"高阶共享:%u/%u (已满)" : L"高阶共享:%u/%u")
                  : ((wCurProf >= def->wMasterProf) ? L"初阶共享:%u/%u (已满)" : L"初阶共享:%u/%u");
            }
            PAL_swprintf(szProg, sizeof(szProg) / sizeof(WCHAR), szFmt,
               (unsigned)wCurProf, (unsigned)def->wMasterProf);
            PAL_DrawText(szProg, PAL_XY(100, 19), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
            fHasSecondLine = TRUE;
         }

         if (def->szDesc != NULL)
         {
            const WCHAR *star = wcschr(def->szDesc, L'*');
            WCHAR szLine1[64], szLine2[64];
            if (star != NULL)
            {
               PAL_MagicCopyClippedByWidth(def->szDesc, szLine1, sizeof(szLine1) / sizeof(WCHAR), 216);
               PAL_DrawText(szLine1, PAL_XY(100, 3), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
               if (!fHasSecondLine)
               {
                  PAL_MagicCopyClippedByWidth(star + 1, szLine2, sizeof(szLine2) / sizeof(WCHAR), 216);
                  if (szLine2[0] != L'\0')
                  {
                     PAL_DrawText(szLine2, PAL_XY(100, 19), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
                  }
               }
            }
            else if (!fHasSecondLine && PAL_MagicCalcTextWidthPx(def->szDesc) > 216)
            {
               size_t split = 0;
               INT w = 0;
               while (def->szDesc[split] != L'\0')
               {
                  INT cw = (def->szDesc[split] < 0x100) ? 8 : 16;
                  if (w + cw > 216) break;
                  w += cw;
                  split++;
               }
               PAL_MagicCopyClippedByWidth(def->szDesc, szLine1, sizeof(szLine1) / sizeof(WCHAR), 216);
               PAL_MagicCopyClippedByWidth(def->szDesc + split, szLine2, sizeof(szLine2) / sizeof(WCHAR), 216);
               PAL_DrawText(szLine1, PAL_XY(100, 3), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
               if (szLine2[0] != L'\0')
               {
                  PAL_DrawText(szLine2, PAL_XY(100, 19), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
               }
            }
            else
            {
               PAL_MagicCopyClippedByWidth(def->szDesc, szLine1, sizeof(szLine1) / sizeof(WCHAR), 216);
               PAL_DrawText(szLine1, PAL_XY(100, 3), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
            }
         }
      }

      // Draw Resource Cost box (MP / SP / Shield-HP)
      {
         SKILLCOSTTYPE costType = PAL_SkillGetCostType(skillId);
         PAL_CreateSingleLineBox(PAL_XY(0, 0), 5, FALSE);
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH),
            gpScreen, PAL_XY(45, 14));
         if (costType == kSkillCostSP)
         {
            PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 3, PAL_XY(20, 14),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawNumber(PAL_SkillGetPlayerSP(g_wMagicMenuRole), 3, PAL_XY(56, 14),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawText(L"气", PAL_XY(4, 10), 0x2C, TRUE, FALSE, FALSE);
         }
         else if (costType == kSkillCostShieldHP)
         {
            PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 3, PAL_XY(20, 14),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawNumber(g_SkillBattle.wPlayerShield[g_wMagicMenuRole], 4, PAL_XY(50, 14),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawText(L"盾", PAL_XY(4, 10), 0x4F, TRUE, FALSE, FALSE);
         }
         else
         {
            PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 4, PAL_XY(15, 14),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawNumber(g_wPlayerMP, 4, PAL_XY(50, 14), kNumColorCyan, kNumAlignRight);
         }
      }
   }
   else if (!gConfig.fIsWIN95)
   {
      if (gpGlobals->lpObjectDesc == NULL)
      {
         //
         // Draw the cash amount.
         //
         PAL_CreateSingleLineBox(PAL_XY(0, 0), 5, FALSE);
         PAL_DrawText(PAL_GetWord(CASH_LABEL), PAL_XY(10, 10), 0, FALSE, FALSE, FALSE);
         PAL_DrawNumber(gpGlobals->dwCash, 6, PAL_XY(49, 14), kNumColorYellow, kNumAlignRight);

         //
         // Draw the MP of the selected magic.
         //
         PAL_CreateSingleLineBox(PAL_XY(215, 0), 5, FALSE);
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH),
            gpScreen, PAL_XY(260, 14));
         PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 4, PAL_XY(230, 14),
            kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(g_wPlayerMP, 4, PAL_XY(265, 14), kNumColorCyan, kNumAlignRight);
      }
      else
      {
         WCHAR szDesc[512], *next;
         const WCHAR *d = PAL_GetObjectDesc(gpGlobals->lpObjectDesc, rgMagicItem[g_iCurrentItem].wMagic);

         //
         // Draw the magic description.
         //
         if (d != NULL)
         {
            k = 3;
		    wcscpy(szDesc, d);
            d = szDesc;

            while (TRUE)
            {
               next = wcschr(d, '*');
               if (next != NULL)
               {
                  *next++ = '\0';
               }

               PAL_DrawText(d, PAL_XY(102, k), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
               k += 16;

               if (next == NULL)
               {
                  break;
               }

               d = next;
            }
         }

         //
         // Draw the MP of the selected magic.
         //
         PAL_CreateSingleLineBox(PAL_XY(0, 0), 5, FALSE);
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH),
            gpScreen, PAL_XY(45, 14));
         PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 4, PAL_XY(15, 14),
            kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(g_wPlayerMP, 4, PAL_XY(50, 14), kNumColorCyan, kNumAlignRight);
      }
   }
   else
   {
      wScript = gpGlobals->g.rgObject[rgMagicItem[g_iCurrentItem].wMagic].item.wScriptDesc;
      line = 0;
      while (wScript && gpGlobals->g.lprgScriptEntry[wScript].wOperation != 0)
      {
         if (gpGlobals->g.lprgScriptEntry[wScript].wOperation == 0xFFFF)
         {
            int line_incr = (gpGlobals->g.lprgScriptEntry[wScript].rgwOperand[1] != 1) ? 1 : 0;
            wScript = PAL_RunAutoScript(wScript, line);
            line += line_incr;
	     }
         else
         {
            wScript = PAL_RunAutoScript(wScript, 0);
         }
      }

      //
      // Draw the MP of the selected magic.
      //
      PAL_CreateSingleLineBox(PAL_XY(0, 0), PAL_X(gConfig.ScreenLayout.MagicMPDescLines), FALSE);
      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH),
          gpScreen, gConfig.ScreenLayout.MagicMPSlashPos);
      PAL_DrawNumber(rgMagicItem[g_iCurrentItem].wMP, 4, gConfig.ScreenLayout.MagicMPNeededPos,
          kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(g_wPlayerMP, 4, gConfig.ScreenLayout.MagicMPCurrentPos, kNumColorCyan, kNumAlignRight);
   }


   //
   // Draw the texts of the current page
   //
   i = g_iCurrentItem / iItemsPerLine * iItemsPerLine - iItemsPerLine * iPageLineOffset;
   if (i < 0)
   {
      i = 0;
   }

   for (j = 0; j < iLinesPerPage; j++)
   {
      for (k = 0; k < iItemsPerLine; k++)
      {
         bColor = MENUITEM_COLOR;

         if (i >= g_iNumMagic)
         {
            //
            // End of the list reached
            //
            j = iLinesPerPage;
            break;
         }

         if (i == g_iCurrentItem)
         {
            if (rgMagicItem[i].fEnabled)
            {
               bColor = MENUITEM_COLOR_SELECTED;
            }
            else if (rgMagicItem[i].fWeaponMismatch)
            {
               bColor = 0x17;
            }
            else
            {
               bColor = MENUITEM_COLOR_SELECTED_INACTIVE;
            }
         }
         else if (rgMagicItem[i].fWeaponMismatch)
         {
            bColor = 0x17;
         }
         else if (!rgMagicItem[i].fEnabled)
         {
            bColor = MENUITEM_COLOR_INACTIVE;
         }

         //
         // Draw the text
         //
         PAL_DrawText(PAL_MagicMenuGetItemName(rgMagicItem[i].wMagic), PAL_XY(35 + k * iItemTextWidth, 54 + j * 18 + iBoxYOffset), bColor, TRUE, FALSE, FALSE);

         //
         // Draw the cursor on the current selected item
         //
         if (i == g_iCurrentItem)
         {
            PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR),
               gpScreen, PAL_XY(35 + iCursorXOffset + k * iItemTextWidth, 64 + j * 18 + iBoxYOffset));
         }

         i++;
      }
   }

   if (!g_fMagicInBattle)
   {
      INT t, nFilters = PAL_MagicMenuGetFilterCount(g_wMagicMenuRole);
      PAL_DrawText(L"Tab:", PAL_XY(12, 148), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
      for (t = 0; t < nFilters; t++)
      {
         BYTE bTabCol = (t == g_iMagicFilterIndex) ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR_INACTIVE;
         PAL_DrawText(PAL_MagicMenuGetFilterLabel(g_wMagicMenuRole, t),
            PAL_XY(52 + t * 44, 148), bTabCol, TRUE, FALSE, FALSE);
      }
   }

   if (g_InputState.dwKeyPress & kKeySearch)
   {
      if (rgMagicItem[g_iCurrentItem].fEnabled)
      {
         j = g_iCurrentItem % iItemsPerLine;
         k = (g_iCurrentItem < iItemsPerLine * iPageLineOffset) ? (g_iCurrentItem / iItemsPerLine) : iPageLineOffset;

         j = 35 + j * iItemTextWidth;
         k = 54 + k * 18 + iBoxYOffset;

         PAL_DrawText(PAL_MagicMenuGetItemName(rgMagicItem[g_iCurrentItem].wMagic), PAL_XY(j, k), MENUITEM_COLOR_CONFIRMED, FALSE, TRUE, FALSE);

         //
         // Draw the cursor on the current selected item
         //
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR), gpScreen, PAL_XY(j + iCursorXOffset, k + 10));

         return rgMagicItem[g_iCurrentItem].wMagic;
      }
   }

   return 0xFFFF;
}

VOID
PAL_MagicSelectionMenuInit(
   WORD         wPlayerRole,
   BOOL         fInBattle,
   WORD         wDefaultMagic
)
{
   PAL_MagicSelectionMenuInitForSchool(wPlayerRole, fInBattle, wDefaultMagic, -1);
}

VOID
PAL_MagicSelectionMenuInitForSchool(
   WORD         wPlayerRole,
   BOOL         fInBattle,
   WORD         wDefaultMagic,
   INT          iSchoolSlot
)
/*++
  Purpose:

    Initialize the magic selection menu.

  Parameters:

    [IN]  wPlayerRole - the player ID.

    [IN]  fInBattle - TRUE if in battle, FALSE if not.

    [IN]  wDefaultMagic - the default magic item.

    [IN]  iSchoolSlot - -1 for all schools, 0/1/2 for a specific redesigned school.

  Return value:

    None.

--*/
{
   WORD       w;
   int        i, j;

   g_iCurrentItem = 0;
   g_iNumMagic = 0;
   g_wMagicMenuRole = wPlayerRole;
   g_fMagicInBattle = fInBattle;
   if (iSchoolSlot >= 0)
   {
      g_iMagicFilterIndex = iSchoolSlot + 2;
   }
   else if (fInBattle)
   {
      g_iMagicFilterIndex = 1;
   }

   g_wPlayerMP = gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole];

   if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wPlayerRole))
   {
      SKILLID rgSkillIDs[64];
      WORD wLevel = gpGlobals->g.PlayerRoles.rgwLevel[wPlayerRole];
      int count;
      if (wLevel == 0) wLevel = 1;

      count = PAL_SkillListForRoleSchool(wPlayerRole, iSchoolSlot, fInBattle, rgSkillIDs, 64);
      for (i = 0; i < count; i++)
      {
         SKILLID id = rgSkillIDs[i];
         const SKILLDEF *def = PAL_SkillGetDef(id);
         BOOL fWeaponOk = PAL_SkillCheckWeaponReqForRole(wPlayerRole, def->weaponReq);
         BOOL fProfOk = PAL_SkillCheckProfPrereqs(id);
         WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
         WORD wCost = PAL_SkillGetResourceCost(id, wLevel, wMaxHP);
         BOOL fCanAfford = fInBattle
            ? PAL_SkillCanAfford(id, wPlayerRole)
            : (PAL_SkillGetCostType(id) != kSkillCostMP || wCost <= g_wPlayerMP);

         rgMagicItem[g_iNumMagic].wMagic = PAL_SkillObjectIDFromID(id);
         rgMagicItem[g_iNumMagic].wMP = wCost;
         rgMagicItem[g_iNumMagic].fWeaponMismatch = !fWeaponOk;
         rgMagicItem[g_iNumMagic].fProfLocked = !fProfOk;
         rgMagicItem[g_iNumMagic].fEnabled = fCanAfford && fWeaponOk && fProfOk;

         if (!fInBattle && !def->fUsableOutside)
         {
            rgMagicItem[g_iNumMagic].fEnabled = FALSE;
         }

         g_iNumMagic++;
      }

      for (i = 0; i < g_iNumMagic; i++)
      {
         if (rgMagicItem[i].wMagic == wDefaultMagic)
         {
            g_iCurrentItem = i;
            break;
         }
      }
      return;
   }

   //
   // Put all magics of this player to the array
   //
   for (i = 0; i < MAX_PLAYER_MAGICS; i++)
   {
      w = gpGlobals->g.PlayerRoles.rgwMagic[i][wPlayerRole];
      if (w != 0)
      {
         rgMagicItem[g_iNumMagic].wMagic = w;
         rgMagicItem[g_iNumMagic].fWeaponMismatch = FALSE;
         rgMagicItem[g_iNumMagic].fProfLocked = FALSE;

         w = gpGlobals->g.rgObject[w].magic.wMagicNumber;
         rgMagicItem[g_iNumMagic].wMP = gpGlobals->g.lprgMagic[w].wCostMP;

         rgMagicItem[g_iNumMagic].fEnabled = TRUE;

         if (rgMagicItem[g_iNumMagic].wMP > g_wPlayerMP)
         {
            rgMagicItem[g_iNumMagic].fEnabled = FALSE;
         }

         w = gpGlobals->g.rgObject[rgMagicItem[g_iNumMagic].wMagic].magic.wFlags;
         if (fInBattle)
         {
            if (!(w & kMagicFlagUsableInBattle))
            {
               rgMagicItem[g_iNumMagic].fEnabled = FALSE;
            }
         }
         else
         {
            if (!(w & kMagicFlagUsableOutsideBattle))
            {
               rgMagicItem[g_iNumMagic].fEnabled = FALSE;
            }
         }

         g_iNumMagic++;
      }
   }

   //
   // Sort the array
   //
   for (i = 0; i < g_iNumMagic - 1; i++)
   {
      BOOL fCompleted = TRUE;

      for (j = 0; j < g_iNumMagic - 1 - i; j++)
      {
         if (rgMagicItem[j].wMagic > rgMagicItem[j + 1].wMagic)
         {
            struct MAGICITEM t = rgMagicItem[j];
            rgMagicItem[j] = rgMagicItem[j + 1];
            rgMagicItem[j + 1] = t;

            fCompleted = FALSE;
         }
      }

      if (fCompleted)
      {
         break;
      }
   }

   //
   // Place the cursor to the default item
   //
   for (i = 0; i < g_iNumMagic; i++)
   {
      if (rgMagicItem[i].wMagic == wDefaultMagic)
      {
         g_iCurrentItem = i;
         break;
      }
   }
}

VOID
PAL_MagicSelectionMenuInitWithFilter(
   WORD         wPlayerRole,
   BOOL         fInBattle,
   WORD         wDefaultMagic,
   INT          iFilterIndex
)
{
   INT nFilters = PAL_MagicMenuGetFilterCount(wPlayerRole);
   if (iFilterIndex < 0 || iFilterIndex >= nFilters)
   {
      iFilterIndex = 1;
   }
   g_iMagicFilterIndex = iFilterIndex;
   g_fMagicInBattle = fInBattle;

   if (iFilterIndex >= 2)
   {
      PAL_MagicSelectionMenuInitForSchool(wPlayerRole, fInBattle, wDefaultMagic, iFilterIndex - 2);
      return;
   }

   PAL_MagicSelectionMenuInitForSchool(wPlayerRole, fInBattle, wDefaultMagic, -1);

   if (!fInBattle && iFilterIndex == 0)
   {
      INT i, out = 0;
      for (i = 0; i < g_iNumMagic; i++)
      {
         WORD wObj = rgMagicItem[i].wMagic;
         BOOL fUsableOutside = FALSE;
         if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wObj))
         {
            const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(wObj));
            fUsableOutside = (def != NULL && def->fUsableOutside);
         }
         else if (wObj < MAX_OBJECTS)
         {
            fUsableOutside = ((gpGlobals->g.rgObject[wObj].magic.wFlags & kMagicFlagUsableOutsideBattle) != 0);
         }
         if (fUsableOutside)
         {
            rgMagicItem[out++] = rgMagicItem[i];
         }
      }
      g_iNumMagic = out;
      g_iCurrentItem = 0;
      for (i = 0; i < g_iNumMagic; i++)
      {
         if (rgMagicItem[i].wMagic == wDefaultMagic)
         {
            g_iCurrentItem = i;
            break;
         }
      }
   }
}

WORD
PAL_MagicSelectionMenu(
   WORD         wPlayerRole,
   BOOL         fInBattle,
   WORD         wDefaultMagic
)
/*++
  Purpose:

    Show the magic selection menu.

  Parameters:

    [IN]  wPlayerRole - the player ID.

    [IN]  fInBattle - TRUE if in battle, FALSE if not.

    [IN]  wDefaultMagic - the default magic item.

  Return value:

    The selected magic. 0 if cancelled.

--*/
{
   WORD            w;
   int             i;
   DWORD           dwTime;

   if (!fInBattle)
   {
      PAL_MagicSelectionMenuInitWithFilter(wPlayerRole, FALSE, wDefaultMagic, 0);
      if (g_iNumMagic == 0)
      {
         PAL_MagicSelectionMenuInitWithFilter(wPlayerRole, FALSE, wDefaultMagic, 1);
      }
   }
   else
   {
      PAL_MagicSelectionMenuInit(wPlayerRole, TRUE, wDefaultMagic);
   }
   PAL_ClearKeyState();

   dwTime = SDL_GetTicks();

   while (TRUE)
   {
      PAL_MakeScene();

      w = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 4 : 45;

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         PAL_PlayerInfoBox(PAL_XY(w, 165), gpGlobals->rgParty[i].wPlayerRole, 100,
            TIMEMETER_COLOR_DEFAULT, FALSE);
         w += 78;
      }

      w = PAL_MagicSelectionMenuUpdate();
      VIDEO_UpdateScreen(NULL);

      PAL_ClearKeyState();

      if (w != 0xFFFF)
      {
         return w;
      }

      PAL_ProcessEvent();
      while (!SDL_TICKS_PASSED(SDL_GetTicks(), dwTime))
      {
         PAL_ProcessEvent();
         if (g_InputState.dwKeyPress != 0)
         {
            break;
         }
         SDL_Delay(5);
      }

      dwTime = SDL_GetTicks() + FRAME_TIME;
   }

   return 0; // should not really reach here
}
