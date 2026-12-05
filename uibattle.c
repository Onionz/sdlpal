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
#include "fight.h"
#include "skillvfx.h"

extern WORD g_rgPlayerPos[MAX_PLAYERS_IN_PARTY][MAX_PLAYERS_IN_PARTY][2];

static int g_iCurMiscMenuItem = 0;
static int g_iCurSubMenuItem = 0;
static WORD g_rgBattleWeapons[MAX_INVENTORY + 4];
static int g_iNumBattleWeapons = 0;
static int g_iCurBattleWeapon = 0;
static BOOL g_fBattleHideEnemyIntelBar = FALSE;

#define BATTLE_WEAPON_ENTRY_SWAP      0xFFFE
#define BATTLE_WEAPON_ENTRY_BAREHAND  0xFFFD

static VOID
PAL_BattleUIWeaponMenuInit(
   WORD          wPlayerRole
)
{
   int i;
   g_iNumBattleWeapons = 0;
   g_iCurBattleWeapon = 0;

   g_rgBattleWeapons[g_iNumBattleWeapons++] = BATTLE_WEAPON_ENTRY_SWAP;
   g_rgBattleWeapons[g_iNumBattleWeapons++] = BATTLE_WEAPON_ENTRY_BAREHAND;

   for (i = 0; i < MAX_INVENTORY; i++)
   {
      WORD wItem = gpGlobals->rgInventory[i].wItem;
      if (wItem != 0 && gpGlobals->rgInventory[i].nAmount > 0 &&
          PAL_SkillIsItemWeaponForRole(wItem, wPlayerRole))
      {
         g_rgBattleWeapons[g_iNumBattleWeapons++] = wItem;
      }
   }
}

static VOID
PAL_BattleUIWeaponMenuUpdate(
   WORD          wPlayerRole
)
{
   int i, iStart, iVisible = 5;
   BOOL fHasDualSlot = PAL_SkillRoleHasDualWeaponSlot(wPlayerRole);
   WORD wMain = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole];
   WORD wOff  = PAL_SkillGetOffhandWeapon(wPlayerRole);
   WCHAR szHeader1[64], szHeader2[64];

   PAL_CreateBox(PAL_XY(20, 14), iVisible + 2, 11, 0, FALSE);
   if (fHasDualSlot)
   {
      PAL_swprintf(szHeader1, sizeof(szHeader1) / sizeof(WCHAR), L"主:%ls",
         wMain != 0 ? PAL_GetWord(wMain) : L"空手");
      PAL_swprintf(szHeader2, sizeof(szHeader2) / sizeof(WCHAR), L"副:%ls (同类替换)",
         wOff != 0 ? PAL_GetWord(wOff) : L"空手");
      PAL_DrawText(szHeader1, PAL_XY(30, 22), MENUITEM_COLOR_SELECTED, TRUE, FALSE, FALSE);
      PAL_DrawText(szHeader2, PAL_XY(30, 38), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
   }
   else
   {
      // Li Xiaoyao: single weapon slot + built-in bare-hand Qigong defense stance
      if (wMain != 0)
      {
         PAL_swprintf(szHeader1, sizeof(szHeader1) / sizeof(WCHAR), L"▶武器:%ls", PAL_GetWord(wMain));
         PAL_swprintf(szHeader2, sizeof(szHeader2) / sizeof(WCHAR), L" 气功:空手守势(防+20%%)");
      }
      else if (wOff != 0)
      {
         PAL_swprintf(szHeader1, sizeof(szHeader1) / sizeof(WCHAR), L"▶空手守势(防+20%%)");
         PAL_swprintf(szHeader2, sizeof(szHeader2) / sizeof(WCHAR), L" 佩剑:%ls(已收剑)", PAL_GetWord(wOff));
      }
      else
      {
         PAL_swprintf(szHeader1, sizeof(szHeader1) / sizeof(WCHAR), L"▶武器:空手守势(防+20%%)");
         PAL_swprintf(szHeader2, sizeof(szHeader2) / sizeof(WCHAR), L" 仅限单武器(无副手槽)");
      }
      PAL_DrawText(szHeader1, PAL_XY(30, 22), MENUITEM_COLOR_SELECTED, TRUE, FALSE, FALSE);
      PAL_DrawText(szHeader2, PAL_XY(30, 38), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
   }

   if (g_InputState.dwKeyPress & kKeyUp)
   {
      g_iCurBattleWeapon--;
      if (g_iCurBattleWeapon < 0) g_iCurBattleWeapon = g_iNumBattleWeapons - 1;
   }
   else if (g_InputState.dwKeyPress & kKeyDown)
   {
      g_iCurBattleWeapon++;
      if (g_iCurBattleWeapon >= g_iNumBattleWeapons) g_iCurBattleWeapon = 0;
   }
   else if (g_InputState.dwKeyPress & kKeyMenu)
   {
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (gpGlobals->rgParty[i].wPlayerRole == wPlayerRole)
         {
            PAL_BattleReloadPlayerSprite((WORD)i);
            break;
         }
      }
      g_Battle.UI.MenuState = kBattleMenuMain;
      return;
   }
   else if (g_InputState.dwKeyPress & kKeySearch)
   {
      WORD wEntry = g_rgBattleWeapons[g_iCurBattleWeapon];
      if (wEntry == BATTLE_WEAPON_ENTRY_SWAP)
      {
         PAL_SkillSwapWeaponsForRole(wPlayerRole);
         PAL_BattleUIShowText(fHasDualSlot ? L"已切换主/副手武器！" : L"已切换拔剑/空手守势！", 1000);
      }
      else if (wEntry == BATTLE_WEAPON_ENTRY_BAREHAND)
      {
         if (!fHasDualSlot)
         {
            // Unequip Xiaoyao's single weapon (whether drawn or sheathed)
            if (wMain != 0)
            {
               PAL_AddItemToInventory(wMain, 1);
               gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole] = 0;
               PAL_UpdateEquipments();
            }
            PAL_SkillClearXiaoyaoStowedWeapon();
            PAL_BattleUIShowText(L"已卸下武器进入空手守势！", 1000);
         }
         else
         {
            if (wMain != 0)
            {
               PAL_AddItemToInventory(wMain, 1);
               gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][wPlayerRole] = 0;
               PAL_UpdateEquipments();
            }
            PAL_BattleUIShowText(L"当前主手已卸下(空手)！", 1000);
         }
      }
      else if (wEntry != 0)
      {
         INT iSlot = fHasDualSlot ? PAL_SkillChooseWeaponEquipSlot(wPlayerRole, wEntry) : 0;

         if (fHasDualSlot && iSlot < 0)
         {
            PAL_BattleUIShowText(L"同类武器只能替换同类！", 1000);
         }
         else if (fHasDualSlot && iSlot == 1)
         {
            BOOL fWasEmpty = (wOff == 0);
            if (PAL_SkillEquipOffhandWeaponForRole(wPlayerRole, wEntry, NULL))
            {
               PAL_BattleUIShowText(fWasEmpty ? L"已添加至副手武器！" : L"已替换副手同类武器！", 1000);
            }
         }
         else
         {
            if (!fHasDualSlot)
            {
               // Ensure Xiaoyao cannot end up holding two weapons if his previous sword was sheathed
               PAL_SkillClearXiaoyaoStowedWeapon();
            }
            if (wEntry != wMain)
            {
               if (!PAL_EquipTryEquipItem(wEntry, wPlayerRole))
               {
                  gpGlobals->g.rgObject[wEntry].item.wScriptOnEquip =
                     PAL_RunTriggerScript(gpGlobals->g.rgObject[wEntry].item.wScriptOnEquip, wPlayerRole);
                  PAL_UpdateEquipments();
               }
               PAL_BattleUIShowText(fHasDualSlot ? L"已替换主手同类武器！" : L"已更换武器！", 1000);
            }
         }
      }
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (gpGlobals->rgParty[i].wPlayerRole == wPlayerRole)
         {
            PAL_BattleReloadPlayerSprite((WORD)i);
            break;
         }
      }
      g_Battle.UI.MenuState = kBattleMenuMain;
      return;
   }

   iStart = g_iCurBattleWeapon - (iVisible / 2);
   if (iStart < 0) iStart = 0;
   if (iStart > g_iNumBattleWeapons - iVisible) iStart = g_iNumBattleWeapons - iVisible;
   if (iStart < 0) iStart = 0;

   for (i = 0; i < iVisible && (iStart + i) < g_iNumBattleWeapons; i++)
   {
      int idx = iStart + i;
      WORD wEntry = g_rgBattleWeapons[idx];
      BYTE bColor = (idx == g_iCurBattleWeapon) ? MENUITEM_COLOR_SELECTED : MENUITEM_COLOR;
      LPCWSTR szLabel;
      if (wEntry == BATTLE_WEAPON_ENTRY_SWAP)
      {
         szLabel = fHasDualSlot ? L"⇄ 切换主/副手" : L"⇄ 切换拔剑/空手守势";
      }
      else if (wEntry == BATTLE_WEAPON_ENTRY_BAREHAND)
      {
         szLabel = fHasDualSlot ? L"卸下主手(空手)" : L"卸下武器(纯空手)";
      }
      else
      {
         szLabel = PAL_GetWord(wEntry);
      }
      PAL_DrawText(szLabel, PAL_XY(30, 58 + i * 16), bColor, TRUE, FALSE, FALSE);
   }
}

// ============================================================================
// Custom Battle HUD Primitives & Enemy Intel Helpers
// ============================================================================

static VOID
UI_DrawRectFill(
   INT             x,
   INT             y,
   INT             w,
   INT             h,
   BYTE            bColor
)
{
   SDL_Rect rect;
   if (w <= 0 || h <= 0 || gpScreen == NULL)
   {
      return;
   }
   if (x < 0)
   {
      w += x;
      x = 0;
   }
   if (y < 0)
   {
      h += y;
      y = 0;
   }
   if (x + w > 320)
   {
      w = 320 - x;
   }
   if (y + h > 200)
   {
      h = 200 - y;
   }
   if (w <= 0 || h <= 0)
   {
      return;
   }
   rect.x = (Sint16)x;
   rect.y = (Sint16)y;
   rect.w = (Uint16)w;
   rect.h = (Uint16)h;
   VIDEO_FillRect(gpScreen, &rect, bColor);
}

static VOID
UI_DrawPanelFrame(
   INT             x,
   INT             y,
   INT             w,
   INT             h,
   BYTE            bBgColor,
   BYTE            bBorderColor,
   BYTE            bInnerColor,
   BYTE            bCornerColor
)
{
   UI_DrawRectFill(x, y, w, h, bBgColor);
   UI_DrawRectFill(x, y, w, 1, bBorderColor);
   UI_DrawRectFill(x, y + h - 1, w, 1, bBorderColor);
   UI_DrawRectFill(x, y, 1, h, bBorderColor);
   UI_DrawRectFill(x + w - 1, y, 1, h, bBorderColor);

   if (w >= 6 && h >= 6)
   {
      UI_DrawRectFill(x + 1, y + 1, w - 2, 1, bInnerColor);
      UI_DrawRectFill(x + 1, y + h - 2, w - 2, 1, bInnerColor);
      UI_DrawRectFill(x + 1, y + 1, 1, h - 2, bInnerColor);
      UI_DrawRectFill(x + w - 2, y + 1, 1, h - 2, bInnerColor);

      // Four 2x2 gilded corner rivets
      UI_DrawRectFill(x, y, 2, 2, bCornerColor);
      UI_DrawRectFill(x + w - 2, y, 2, 2, bCornerColor);
      UI_DrawRectFill(x, y + h - 2, 2, 2, bCornerColor);
      UI_DrawRectFill(x + w - 2, y + h - 2, 2, 2, bCornerColor);
   }
}

static VOID
UI_DrawBar(
   INT             x,
   INT             y,
   INT             w,
   INT             h,
   UINT            uCur,
   UINT            uMax,
   BYTE            bFillColor,
   BYTE            bHiColor,
   BYTE            bTrackColor
)
{
   INT iFillW = 0;

   UI_DrawRectFill(x, y, w, h, bTrackColor);
   if (uMax > 0 && uCur > 0)
   {
      if (uCur >= uMax)
      {
         iFillW = w;
      }
      else
      {
         iFillW = (INT)(((ULONGLONG)uCur * (ULONGLONG)w) / (ULONGLONG)uMax);
         if (iFillW < 1) iFillW = 1;
         if (iFillW > w) iFillW = w;
      }
      UI_DrawRectFill(x, y, iFillW, h, bFillColor);
      if (h >= 2)
      {
         UI_DrawRectFill(x, y, iFillW, 1, bHiColor);
      }
   }
}

static const BYTE *
UI_GetMicroGlyph3x5(
   CHAR            ch
)
{
   static const BYTE g_0[5] = { 7, 5, 5, 5, 7 };
   static const BYTE g_1[5] = { 2, 6, 2, 2, 7 };
   static const BYTE g_2[5] = { 7, 1, 7, 4, 7 };
   static const BYTE g_3[5] = { 7, 1, 7, 1, 7 };
   static const BYTE g_4[5] = { 5, 5, 7, 1, 1 };
   static const BYTE g_5[5] = { 7, 4, 7, 1, 7 };
   static const BYTE g_6[5] = { 7, 4, 7, 5, 7 };
   static const BYTE g_7[5] = { 7, 1, 1, 2, 2 };
   static const BYTE g_8[5] = { 7, 5, 7, 5, 7 };
   static const BYTE g_9[5] = { 7, 5, 7, 1, 7 };
   static const BYTE g_slash[5] = { 1, 1, 2, 4, 4 };
   static const BYTE g_dot[5]   = { 0, 0, 0, 0, 2 };
   static const BYTE g_colon[5] = { 0, 2, 0, 2, 0 };
   static const BYTE g_plus[5]  = { 0, 2, 7, 2, 0 };
   static const BYTE g_minus[5] = { 0, 0, 7, 0, 0 };
   static const BYTE g_pct[5]   = { 5, 1, 2, 4, 5 };
   static const BYTE g_lbr[5]   = { 6, 4, 4, 4, 6 };
   static const BYTE g_rbr[5]   = { 3, 1, 1, 1, 3 };
   static const BYTE g_x[5]     = { 0, 5, 2, 5, 0 };
   static const BYTE g_A[5]     = { 2, 5, 7, 5, 5 };
   static const BYTE g_B[5]     = { 6, 5, 6, 5, 6 };
   static const BYTE g_H[5]     = { 5, 5, 7, 5, 5 };
   static const BYTE g_M[5]     = { 5, 7, 7, 5, 5 };
   static const BYTE g_N[5]     = { 5, 7, 7, 7, 5 };
   static const BYTE g_P[5]     = { 6, 5, 6, 4, 4 };
   static const BYTE g_S[5]     = { 7, 4, 7, 1, 7 };
   static const BYTE g_T[5]     = { 7, 2, 2, 2, 2 };

   switch (ch)
   {
   case '0': return g_0;
   case '1': return g_1;
   case '2': return g_2;
   case '3': return g_3;
   case '4': return g_4;
   case '5': return g_5;
   case '6': return g_6;
   case '7': return g_7;
   case '8': return g_8;
   case '9': return g_9;
   case '/': return g_slash;
   case '.': return g_dot;
   case ':': return g_colon;
   case '+': return g_plus;
   case '-': return g_minus;
   case '%': return g_pct;
   case '[': return g_lbr;
   case ']': return g_rbr;
   case 'x':
   case 'X': return g_x;
   case 'A': return g_A;
   case 'B': return g_B;
   case 'H': return g_H;
   case 'M': return g_M;
   case 'N': return g_N;
   case 'P': return g_P;
   case 'S': return g_S;
   case 'T': return g_T;
   default:  return NULL;
   }
}

static INT
UI_MicroCharAdvance(
   CHAR            ch
)
{
   if (ch == ' ') return 3;
   if (ch == '.' || ch == ':' || ch == '[' || ch == ']') return 3;
   return 4;
}

static INT
UI_MeasureMicroText(
   LPCSTR          szText
)
{
   INT w = 0;
   if (szText == NULL || szText[0] == '\0')
   {
      return 0;
   }
   while (*szText)
   {
      w += UI_MicroCharAdvance(*szText);
      szText++;
   }
   return (w > 0) ? (w - 1) : 0;
}

static VOID
UI_DrawMicroText(
   LPCSTR          szText,
   INT             x,
   INT             y,
   BYTE            bColor,
   BYTE            bShadowColor,
   BOOL            fShadow
)
{
   INT cx = x;
   if (szText == NULL)
   {
      return;
   }
   while (*szText)
   {
      CHAR ch = *szText++;
      const BYTE *rows = UI_GetMicroGlyph3x5(ch);
      INT adv = UI_MicroCharAdvance(ch);
      INT drawX = cx;
      if (ch == '.' || ch == ':' || ch == ']')
      {
         drawX = cx - 1;
      }
      if (rows != NULL)
      {
         INT r;
         if (fShadow)
         {
            for (r = 0; r < 5; r++)
            {
               BYTE bits = rows[r];
               if (bits == 0) continue;
               if (bits == 7)
               {
                  UI_DrawRectFill(drawX + 1, y + r + 1, 3, 1, bShadowColor);
               }
               else
               {
                  INT col;
                  for (col = 0; col < 3; col++)
                  {
                     if (bits & (4 >> col))
                     {
                        UI_DrawRectFill(drawX + col + 1, y + r + 1, 1, 1, bShadowColor);
                     }
                  }
               }
            }
         }
         for (r = 0; r < 5; r++)
         {
            BYTE bits = rows[r];
            if (bits == 0) continue;
            if (bits == 7)
            {
               UI_DrawRectFill(drawX, y + r, 3, 1, bColor);
            }
            else
            {
               INT col;
               for (col = 0; col < 3; col++)
               {
                  if (bits & (4 >> col))
                  {
                     UI_DrawRectFill(drawX + col, y + r, 1, 1, bColor);
                  }
               }
            }
         }
      }
      cx += adv;
   }
}

static VOID
UI_TrimCopyWide(
   LPCWSTR         szSrc,
   LPWSTR          szDst,
   INT             cchDst
)
{
   INT len = 0;
   if (szDst == NULL || cchDst <= 0) return;
   szDst[0] = L'\0';
   if (szSrc == NULL) return;
   while (szSrc[len] != L'\0' && len < cchDst - 1)
   {
      szDst[len] = szSrc[len];
      len++;
   }
   while (len > 0 && (szDst[len - 1] == L' ' || szDst[len - 1] == L'\x3000'))
   {
      len--;
   }
   szDst[len] = L'\0';
}

static VOID
UI_ClipWideToPixelWidth(
   LPWSTR          szBuf,
   INT             iMaxWidth
)
{
   INT len, w = 0, i;
   if (szBuf == NULL || iMaxWidth <= 0)
   {
      if (szBuf != NULL) szBuf[0] = L'\0';
      return;
   }
   len = (INT)wcslen(szBuf);
   for (i = 0; i < len; i++)
   {
      INT cw = PAL_CharWidth(szBuf[i]);
      if (w + cw > iMaxWidth)
      {
         szBuf[i] = L'\0';
         return;
      }
      w += cw;
   }
}

static WORD s_rgTrackedEnemyObjID[MAX_ENEMIES_IN_TEAM] = {0};
static WORD s_rgTrackedEnemyMaxHP[MAX_ENEMIES_IN_TEAM] = {0};

VOID
PAL_BattleUIResetEnemyTrackers(
   VOID
)
{
   memset(s_rgTrackedEnemyObjID, 0, sizeof(s_rgTrackedEnemyObjID));
   memset(s_rgTrackedEnemyMaxHP, 0, sizeof(s_rgTrackedEnemyMaxHP));
}

static WORD
PAL_BattleGetEnemyMaxHP(
   WORD            wEnemyIndex
)
{
   WORD wObj, wHP, wMax;
   if (wEnemyIndex >= MAX_ENEMIES_IN_TEAM)
   {
      return 1;
   }
   wObj = g_Battle.rgEnemy[wEnemyIndex].wObjectID;
   wHP  = g_Battle.rgEnemy[wEnemyIndex].e.wHealth;
   if (wObj == 0)
   {
      s_rgTrackedEnemyObjID[wEnemyIndex] = 0;
      s_rgTrackedEnemyMaxHP[wEnemyIndex] = 0;
      return 1;
   }
   if (s_rgTrackedEnemyObjID[wEnemyIndex] != wObj)
   {
      s_rgTrackedEnemyObjID[wEnemyIndex] = wObj;
      s_rgTrackedEnemyMaxHP[wEnemyIndex] = wHP;
   }
   wMax = s_rgTrackedEnemyMaxHP[wEnemyIndex];
   if (g_SkillBattle.wEnemyMaxHP[wEnemyIndex] > wMax)
   {
      wMax = g_SkillBattle.wEnemyMaxHP[wEnemyIndex];
   }
   if ((SHORT)wHP > 0 && wHP > wMax)
   {
      wMax = wHP;
   }
   s_rgTrackedEnemyMaxHP[wEnemyIndex] = wMax;
   return (wMax > 0) ? wMax : 1;
}

static VOID
UI_AppendResEntry(
   BATTLEENEMYRESLIST *pList,
   LPCWSTR             szName,
   WORD                wTenths,
   BOOL                fIsWeak,
   BOOL                fImmune
)
{
   BATTLEENEMYRESENTRY *pEntry;
   if (fIsWeak)
   {
      if (pList->iWeakCount >= 8) return;
      pEntry = &pList->weak[pList->iWeakCount++];
   }
   else
   {
      if (pList->iResistCount >= 8) return;
      pEntry = &pList->resist[pList->iResistCount++];
   }
   pEntry->szName = szName;
   pEntry->fImmune = fImmune;
   if (fImmune)
   {
      strcpy(pEntry->szMult, "0");
   }
   else
   {
      snprintf(pEntry->szMult, sizeof(pEntry->szMult), "%u.%ux",
         (unsigned)(wTenths / 10), (unsigned)(wTenths % 10));
   }
}

VOID
PAL_BattleFormatEnemyResistances(
   const WORD            rgwElemRes[NUM_MAGIC_ELEMENTAL],
   WORD                  wPoisonRes,
   WORD                  wPhysRes,
   HOLYRESISTTAG         holyTag,
   BATTLEENEMYRESLIST   *pOut
)
{
   static const LPCWSTR kElemNames[NUM_MAGIC_ELEMENTAL] = {
      L"风", L"雷", L"水", L"火", L"土"
   };
   BOOL fAllElemSame = TRUE;
   WORD wFirstElem;
   INT i;

   if (pOut == NULL)
   {
      return;
   }
   memset(pOut, 0, sizeof(*pOut));

   wFirstElem = (rgwElemRes != NULL) ? ((rgwElemRes[0] > 10) ? 10 : rgwElemRes[0]) : 0;
   for (i = 1; i < NUM_MAGIC_ELEMENTAL; i++)
   {
      WORD wR = (rgwElemRes != NULL) ? ((rgwElemRes[i] > 10) ? 10 : rgwElemRes[i]) : 0;
      if (wR != wFirstElem)
      {
         fAllElemSame = FALSE;
         break;
      }
   }

   if (fAllElemSame)
   {
      if (wFirstElem >= 10)
      {
         UI_AppendResEntry(pOut, L"五灵", 0, FALSE, TRUE);
      }
      else if (wFirstElem > 0)
      {
         WORD wTenths = (WORD)(10 - wFirstElem);
         UI_AppendResEntry(pOut, L"五灵", wTenths, FALSE, FALSE);
      }
   }
   else
   {
      for (i = 0; i < NUM_MAGIC_ELEMENTAL; i++)
      {
         WORD wR = (rgwElemRes != NULL) ? ((rgwElemRes[i] > 10) ? 10 : rgwElemRes[i]) : 0;
         if (wR >= 10)
         {
            UI_AppendResEntry(pOut, kElemNames[i], 0, FALSE, TRUE);
         }
         else if (wR > 0)
         {
            WORD wTenths = (WORD)(10 - wR);
            UI_AppendResEntry(pOut, kElemNames[i], wTenths, FALSE, FALSE);
         }
      }
   }

   if (wPoisonRes > 10) wPoisonRes = 10;
   if (wPoisonRes >= 10)
   {
      UI_AppendResEntry(pOut, L"毒", 0, FALSE, TRUE);
   }
   else if (wPoisonRes > 0)
   {
      WORD wTenths = (WORD)(10 - wPoisonRes);
      UI_AppendResEntry(pOut, L"毒", wTenths, FALSE, FALSE);
   }

   if (holyTag == kHolyWeak)
   {
      UI_AppendResEntry(pOut, L"圣", 14, TRUE, FALSE);
   }
   else if (holyTag == kHolyResist)
   {
      UI_AppendResEntry(pOut, L"圣", 6, FALSE, FALSE);
   }

   if (wPhysRes >= 100)
   {
      UI_AppendResEntry(pOut, L"物", 0, FALSE, TRUE);
   }
   else if (wPhysRes >= 2)
   {
      WORD wTenths = (WORD)((10 + wPhysRes / 2) / wPhysRes);
      if (wTenths < 1) wTenths = 1;
      if (wTenths > 9) wTenths = 9;
      UI_AppendResEntry(pOut, L"物", wTenths, FALSE, FALSE);
   }
}

VOID
PAL_BattleFormatEnemyStealInfo(
   WORD                  wStealItem,
   WORD                  nStealItem,
   LPCWSTR               szItemName,
   BATTLEENEMYSTEALINFO *pOut
)
{
   if (pOut == NULL)
   {
      return;
   }
   memset(pOut, 0, sizeof(*pOut));
   if (nStealItem == 0)
   {
      pOut->fHasSteal = FALSE;
      pOut->szLabel = L"无";
      return;
   }
   pOut->fHasSteal = TRUE;
   pOut->wCount = nStealItem;
   if (wStealItem == 0)
   {
      pOut->fIsCash = TRUE;
      pOut->szLabel = L"文";
   }
   else
   {
      pOut->fIsCash = FALSE;
      pOut->szLabel = (szItemName != NULL && szItemName[0] != L'\0') ? szItemName : L"物品";
   }
}

static BOOL
PAL_BattleIsEnemyAlive(
   INT             iIdx
)
{
   return (iIdx >= 0 && iIdx <= (INT)g_Battle.wMaxEnemyIndex &&
           iIdx < MAX_ENEMIES_IN_TEAM &&
           g_Battle.rgEnemy[iIdx].wObjectID != 0 &&
           (SHORT)g_Battle.rgEnemy[iIdx].e.wHealth > 0);
}

static INT
PAL_BattleUIResolveInspectEnemy(
   BOOL            fAllowCycleInput,
   INT            *pOutAliveRank,
   INT            *pOutAliveCount
)
{
   INT rgAlive[MAX_ENEMIES_IN_TEAM];
   INT nAlive = 0;
   INT i, iCurPos = -1;

   for (i = 0; i <= (INT)g_Battle.wMaxEnemyIndex && i < MAX_ENEMIES_IN_TEAM; i++)
   {
      if (PAL_BattleIsEnemyAlive(i))
      {
         rgAlive[nAlive++] = i;
      }
   }

   if (pOutAliveCount != NULL) *pOutAliveCount = nAlive;
   if (nAlive == 0)
   {
      if (pOutAliveRank != NULL) *pOutAliveRank = 0;
      g_Battle.UI.iInspectEnemyIndex = -1;
      return -1;
   }

   if (g_Battle.UI.state == kBattleUISelectTargetEnemy &&
       PAL_BattleIsEnemyAlive(g_Battle.UI.iSelectedIndex))
   {
      g_Battle.UI.iInspectEnemyIndex = g_Battle.UI.iSelectedIndex;
   }

   for (i = 0; i < nAlive; i++)
   {
      if (rgAlive[i] == g_Battle.UI.iInspectEnemyIndex)
      {
         iCurPos = i;
         break;
      }
   }
   if (iCurPos < 0)
   {
      iCurPos = 0;
      g_Battle.UI.iInspectEnemyIndex = rgAlive[0];
   }

   if (fAllowCycleInput && nAlive > 1 &&
       g_Battle.UI.MenuState == kBattleMenuMain &&
       (g_Battle.UI.state == kBattleUISelectMove ||
        g_Battle.UI.state == kBattleUISelectTargetEnemyAll))
   {
      if (g_InputState.dwKeyPress & (kKeyInspect | kKeyPgDn))
      {
         iCurPos = (iCurPos + 1) % nAlive;
         g_Battle.UI.iInspectEnemyIndex = rgAlive[iCurPos];
      }
      else if (g_InputState.dwKeyPress & kKeyPgUp)
      {
         iCurPos = (iCurPos + nAlive - 1) % nAlive;
         g_Battle.UI.iInspectEnemyIndex = rgAlive[iCurPos];
      }
   }

   if (pOutAliveRank != NULL) *pOutAliveRank = iCurPos + 1;
   return g_Battle.UI.iInspectEnemyIndex;
}

static VOID
PAL_BattleUIDrawEnemyMiniHPBars(
   INT             iInspectedIdx
)
{
   SKILLVFXCOLORS c;
   INT i;

   PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);

   for (i = 0; i <= (INT)g_Battle.wMaxEnemyIndex && i < MAX_ENEMIES_IN_TEAM; i++)
   {
      WORD wHP, wMaxHP;
      INT bx, by;
      BYTE bBorder, bFill, bHi;

      if (!PAL_BattleIsEnemyAlive(i))
      {
         continue;
      }

      wHP = g_Battle.rgEnemy[i].e.wHealth;
      wMaxHP = PAL_BattleGetEnemyMaxHP((WORD)i);

      bx = PAL_X(g_Battle.rgEnemy[i].pos) - 15;
      by = PAL_Y(g_Battle.rgEnemy[i].pos) + 2;
      if (bx < 2) bx = 2;
      if (bx > 288) bx = 288;
      if (by < 40) by = 40;
      if (by > 148) by = 148;

      bBorder = (i == iInspectedIdx) ? c.bGold : c.bBlack;
      UI_DrawRectFill(bx, by, 30, 4, bBorder);

      if ((DWORD)wHP * 4 <= (DWORD)wMaxHP)
      {
         bFill = c.bCrimson;
         bHi   = c.bBrightRed;
      }
      else if ((DWORD)wHP * 2 <= (DWORD)wMaxHP)
      {
         bFill = c.bAmber;
         bHi   = c.bGold;
      }
      else
      {
         bFill = c.bCrimson;
         bHi   = c.bBrightRed;
      }
      UI_DrawBar(bx + 1, by + 1, 28, 2, wHP, wMaxHP, bFill, bHi, c.bDarkRed);
   }
}

static VOID
PAL_BattleUIDrawEnemyIntelBar(
   INT             iEnemyIdx,
   INT             iAliveRank,
   INT             iAliveCount
)
{
   SKILLVFXCOLORS c;
   const BATTLEENEMY *pE;
   WCHAR szName[32], szItem[32];
   CHAR szHP[24], szTab[16], szCount[16];
   BATTLEENEMYRESLIST resList;
   BATTLEENEMYSTEALINFO stealInfo;
   HOLYRESISTTAG holyTag;
   WORD wHP, wMaxHP;
   INT iNameW, iBarX, iBarW, iStealX, iStealW, iTabW = 0, iCountW = 0;
   INT iAvailStealTextW, cx, k;

   if (!PAL_BattleIsEnemyAlive(iEnemyIdx))
   {
      return;
   }

   PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);
   pE = &g_Battle.rgEnemy[iEnemyIdx];
   wHP = pE->e.wHealth;
   wMaxHP = PAL_BattleGetEnemyMaxHP((WORD)iEnemyIdx);

   UI_DrawPanelFrame(2, 1, 316, 38,
      c.bBlack,
      g_Battle.fIsBoss ? c.bGold : c.bBronze,
      c.bDarkBrown,
      g_Battle.fIsBoss ? c.bBrightYellow : c.bGold);

   // Row 1 (y = 3..18): Name | HP Bar + [rank/count TAB] | Steal Info
   UI_TrimCopyWide(PAL_GetWord(pE->wObjectID), szName, sizeof(szName) / sizeof(WCHAR));
   UI_ClipWideToPixelWidth(szName, 84);
   PAL_DrawText(szName, PAL_XY(6, 3),
      g_Battle.fIsBoss ? c.bBrightYellow : c.bWhite, TRUE, FALSE, FALSE);
   iNameW = PAL_TextWidth(szName);

   PAL_BattleFormatEnemyStealInfo(
      pE->e.wStealItem,
      pE->e.nStealItem,
      (pE->e.wStealItem != 0) ? PAL_GetWord(pE->e.wStealItem) : NULL,
      &stealInfo);

   if (!stealInfo.fHasSteal)
   {
      iStealW = 16 + 4 + PAL_TextWidth(L"无");
   }
   else if (stealInfo.fIsCash)
   {
      snprintf(szCount, sizeof(szCount), "%u", (unsigned)stealInfo.wCount);
      iCountW = UI_MeasureMicroText(szCount);
      iStealW = 16 + 4 + iCountW + 1 + PAL_TextWidth(L"文");
   }
   else
   {
      UI_TrimCopyWide(stealInfo.szLabel, szItem, sizeof(szItem) / sizeof(WCHAR));
      snprintf(szCount, sizeof(szCount), "x%u", (unsigned)stealInfo.wCount);
      iCountW = UI_MeasureMicroText(szCount);
      iStealW = 16 + 4 + PAL_TextWidth(szItem) + 2 + iCountW;
      if (iStealW > 118) iStealW = 118;
   }

   iBarX = 6 + iNameW + 5;
   if (iBarX < 84) iBarX = 84;
   iStealX = 314 - iStealW;
   if (iStealX < iBarX + 74)
   {
      iStealX = iBarX + 74;
   }
   if (iStealX > 314 - 36)
   {
      iStealX = 314 - 36;
   }
   iBarW = iStealX - 6 - iBarX;
   if (iBarW < 54) iBarW = 54;

   snprintf(szHP, sizeof(szHP), "%u/%u", (unsigned)wHP, (unsigned)wMaxHP);
   UI_DrawMicroText(szHP, iBarX, 4, c.bWhite, c.bBlack, FALSE);

   if (iAliveCount > 1)
   {
      snprintf(szTab, sizeof(szTab), "[%d/%d TAB]", iAliveRank, iAliveCount);
      iTabW = UI_MeasureMicroText(szTab);
      if (UI_MeasureMicroText(szHP) + 4 + iTabW > iBarW)
      {
         snprintf(szTab, sizeof(szTab), "[%d/%d]", iAliveRank, iAliveCount);
         iTabW = UI_MeasureMicroText(szTab);
      }
      if (UI_MeasureMicroText(szHP) + 2 + iTabW <= iBarW)
      {
         UI_DrawMicroText(szTab, iBarX + iBarW - iTabW, 4, c.bGold, c.bBlack, FALSE);
      }
   }

   UI_DrawBar(iBarX, 11, iBarW, 5, wHP, wMaxHP, c.bCrimson, c.bBrightRed, c.bDarkRed);

   // Steal block on right of Row 1
   PAL_DrawText(L"偷", PAL_XY(iStealX, 3), c.bGold, TRUE, FALSE, FALSE);
   UI_DrawMicroText(":", iStealX + 16, 8, c.bGold, c.bBlack, FALSE);
   if (!stealInfo.fHasSteal)
   {
      PAL_DrawText(L"无", PAL_XY(iStealX + 20, 3), c.bDarkGray, TRUE, FALSE, FALSE);
   }
   else if (stealInfo.fIsCash)
   {
      UI_DrawMicroText(szCount, iStealX + 20, 8, c.bBrightYellow, c.bBlack, FALSE);
      PAL_DrawText(L"文", PAL_XY(iStealX + 20 + iCountW + 1, 3), c.bGold, TRUE, FALSE, FALSE);
   }
   else
   {
      iAvailStealTextW = 314 - (iStealX + 20) - iCountW - 2;
      UI_ClipWideToPixelWidth(szItem, iAvailStealTextW);
      PAL_DrawText(szItem, PAL_XY(iStealX + 20, 3), c.bBrightYellow, TRUE, FALSE, FALSE);
      UI_DrawMicroText(szCount, 314 - iCountW, 8, c.bJade, c.bBlack, FALSE);
   }

   // Divider line
   UI_DrawRectFill(5, 19, 310, 1, c.bDarkBronze);

   // Row 2 (y = 20..36): Weak & Resist multipliers (hide neutral 1.0x)
   holyTag = PAL_SkillGetEnemyHolyTag(pE->wObjectID);
   PAL_BattleFormatEnemyResistances(
      pE->e.wElemResistance,
      pE->e.wPoisonResistance,
      pE->e.wPhysicalResistance,
      holyTag,
      &resList);

   cx = 6;
   if (resList.iWeakCount == 0 && resList.iResistCount == 0)
   {
      PAL_DrawText(L"抗性", PAL_XY(cx, 20), c.bLightGray, TRUE, FALSE, FALSE);
      UI_DrawMicroText(":", cx + 33, 25, c.bLightGray, c.bBlack, FALSE);
      PAL_DrawText(L"无特殊弱抗", PAL_XY(cx + 38, 20), c.bLightGray, TRUE, FALSE, FALSE);
      UI_DrawMicroText("1.0x", cx + 120, 26, c.bDarkGray, c.bBlack, FALSE);
   }
   else
   {
      if (resList.iWeakCount > 0)
      {
         PAL_DrawText(L"弱", PAL_XY(cx, 20), c.bBrightRed, TRUE, FALSE, FALSE);
         UI_DrawMicroText(":", cx + 16, 25, c.bBrightRed, c.bBlack, FALSE);
         cx += 20;

         for (k = 0; k < resList.iWeakCount; k++)
         {
            INT nw = PAL_TextWidth(resList.weak[k].szName);
            INT mw = UI_MeasureMicroText(resList.weak[k].szMult);
            BYTE bMultColor = (resList.weak[k].szMult[0] >= '2' ||
                               strncmp(resList.weak[k].szMult, "1.8", 3) >= 0)
                              ? c.bBrightRed : c.bAmber;
            if (cx + nw + 1 + mw > 314)
            {
               break;
            }
            PAL_DrawText(resList.weak[k].szName, PAL_XY(cx, 20), c.bBrightYellow, TRUE, FALSE, FALSE);
            UI_DrawMicroText(resList.weak[k].szMult, cx + nw + 1, 27, bMultColor, c.bBlack, FALSE);
            cx += nw + 1 + mw + 4;
         }
      }

      if (resList.iResistCount > 0 && cx + 24 < 314)
      {
         if (resList.iWeakCount > 0) cx += 2;
         PAL_DrawText(L"抗", PAL_XY(cx, 20), c.bSkyBlue, TRUE, FALSE, FALSE);
         UI_DrawMicroText(":", cx + 16, 25, c.bSkyBlue, c.bBlack, FALSE);
         cx += 20;

         for (k = 0; k < resList.iResistCount; k++)
         {
            INT nw = PAL_TextWidth(resList.resist[k].szName);
            INT mw = resList.resist[k].fImmune
                     ? PAL_TextWidth(L"免")
                     : UI_MeasureMicroText(resList.resist[k].szMult);
            if (cx + nw + 1 + mw > 314)
            {
               break;
            }
            PAL_DrawText(resList.resist[k].szName, PAL_XY(cx, 20), c.bSkyBlue, TRUE, FALSE, FALSE);
            if (resList.resist[k].fImmune)
            {
               PAL_DrawText(L"免", PAL_XY(cx + nw + 1, 20), c.bViolet, TRUE, FALSE, FALSE);
            }
            else
            {
               UI_DrawMicroText(resList.resist[k].szMult, cx + nw + 1, 27, c.bCyanWhite, c.bBlack, FALSE);
            }
            cx += nw + 1 + mw + 4;
         }
      }
   }
}

static VOID
UI_ApplyPortraitRosyBlush(
   INT             fx,
   INT             fy,
   INT             fw,
   INT             fh
)
{
   SDL_Color *pal;
   BYTE *pixels;
   INT x0, y0, x1, y1, px, py, k;

   if (gpScreen == NULL || gpScreen->pixels == NULL || fw <= 0 || fh <= 0)
   {
      return;
   }
   pal = VIDEO_GetPalette();
   if (pal == NULL)
   {
      return;
   }

   x0 = (fx < 0) ? 0 : fx;
   y0 = (fy < 0) ? 0 : fy;
   x1 = (fx + fw > gpScreen->w) ? gpScreen->w : (fx + fw);
   y1 = (fy + fh > gpScreen->h) ? gpScreen->h : (fy + fh);
   pixels = (BYTE *)gpScreen->pixels;

   for (py = y0; py < y1; py++)
   {
      BYTE *row = pixels + py * gpScreen->pitch;
      for (px = x0; px < x1; px++)
      {
         BYTE idx = row[px];
         INT r, g, b;
         if (idx >= 255) continue;
         r = pal[idx].r;
         g = pal[idx].g;
         b = pal[idx].b;
         // Shift only warm skin-tone pixels so hair, eyes, and clothes keep their original colors
         if (r > 130 && g > 70 && b > 50 && r >= g && g >= b - 25 && (r - b) >= 12)
         {
            INT tr = (r + 42 > 255) ? 255 : (r + 42);
            INT tg = (g - 26 < 0) ? 0 : (g - 26);
            INT tb = (b - 20 < 0) ? 0 : (b - 20);
            INT bestDist = 0x7FFFFFFF;
            BYTE bestIdx = idx;
            for (k = 0; k < 255; k++)
            {
               INT dr = (INT)pal[k].r - tr;
               INT dg = (INT)pal[k].g - tg;
               INT db = (INT)pal[k].b - tb;
               INT dist = dr * dr + dg * dg + db * db;
               if (dist < bestDist)
               {
                  bestDist = dist;
                  bestIdx = (BYTE)k;
               }
            }
            row[px] = bestIdx;
         }
      }
   }
}

VOID
PAL_PlayerInfoBox(
   PAL_POS         pos,
   WORD            wPlayerRole,
   INT             iTimeMeter,
   BYTE            bTimeMeterColor,
   BOOL            fUpdate
)
/*++
  Purpose:

    Show the player info box.

  Parameters:

    [IN]  pos - the top-left corner position of the box.

    [IN]  wPlayerRole - the player role ID to be shown.

    [IN]  iTimeMeter - the value of time meter. 0 = empty, 100 = full.

    [IN]  bTimeMeterColor - the color of time meter.

    [IN]  fUpdate - whether to update the screen area or not.

  Return value:

    None.

--*/
{
   SDL_Rect        rect;
   BYTE            bPoisonColor;
   int             i, iPartyIndex;
   WORD            wMaxLevel, w;

   const BYTE      rgStatusPos[kStatusAll][2] =
   {
      {35, 19},  // confused
      {44, 12},  // slow
      {54, 1},   // sleep
      {55, 20},  // silence
      {0, 0},    // puppet
      {0, 0},    // bravery
      {0, 0},    // protect
      {0, 0},    // haste
      {0, 0},    // dualattack
   };

   const WORD      rgwStatusWord[kStatusAll] =
   {
      0x1D,  // confused
      0x1B,  // slow
      0x1C,  // sleep
      0x1A,  // silence
      0x00,  // puppet
      0x00,  // bravery
      0x00,  // protect
      0x00,  // haste
      0x00,  // dualattack
   };

   const BYTE      rgbStatusColor[kStatusAll] =
   {
      0x5F,  // confused
      0xBF,  // slow
      0x0E,  // sleep
      0x3C,  // silence
      0x00,  // puppet
      0x00,  // bravery
      0x00,  // protect
      0x00,  // haste
      0x00,  // dualattack
   };

   //
   // Redesigned antique dark-lacquer card when Skill Redesign is enabled
   //
   if (PAL_SkillRedesignEnabled())
   {
      SKILLVFXCOLORS c;
      INT x = PAL_X(pos);
      INT y = PAL_Y(pos);
      BOOL fInBattle = gpGlobals->fInBattle ? TRUE : FALSE;
      INT cardW = 76;
      INT cardH = fInBattle ? 44 : 33;
      WORD wHP = gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole];
      WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole];
      WORD wMP = gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole];
      WORD wMaxMP = gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole];
      BOOL fDead = (wHP == 0);
      BOOL fActive = FALSE;
      WORD wSP = 0;
      WORD wShield = 0;
      WORD wShieldCap = 0;
      WORD wShieldTurns = 0;
      LPCBITMAPRLE lpFace;
      INT fw, fh, fx, fy;
      INT rx, rw;
      CHAR szVal[24];
      BYTE bBorder, bInner, bCorner;
      BYTE bHpFill, bHpHi, bHpText;
      INT iActiveStatus = 0;

      PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);

      wMaxLevel = 0;
      bPoisonColor = 0xFF;

      for (iPartyIndex = 0; iPartyIndex <= gpGlobals->wMaxPartyMemberIndex; iPartyIndex++)
      {
         if (gpGlobals->rgParty[iPartyIndex].wPlayerRole == wPlayerRole)
         {
            break;
         }
      }

      if (fInBattle && g_Battle.UI.state != kBattleUIWait &&
          iPartyIndex == (INT)g_Battle.UI.wCurPlayerIndex)
      {
         fActive = TRUE;
      }

      if (iPartyIndex <= gpGlobals->wMaxPartyMemberIndex)
      {
         for (i = 0; i < MAX_POISONS; i++)
         {
            w = gpGlobals->rgPoisonStatus[i][iPartyIndex].wPoisonID;
            if (w != 0 && gpGlobals->g.rgObject[w].poison.wPoisonLevel <= 3)
            {
               if (gpGlobals->g.rgObject[w].poison.wPoisonLevel >= wMaxLevel)
               {
                  wMaxLevel = gpGlobals->g.rgObject[w].poison.wPoisonLevel;
                  bPoisonColor = (BYTE)(gpGlobals->g.rgObject[w].poison.wColor);
               }
            }
         }
      }

      if (fDead)
      {
         bPoisonColor = 0;
         iTimeMeter = 0;
      }

      if (fInBattle && !fDead)
      {
         wSP = PAL_SkillGetPlayerSP(wPlayerRole);
         wShield = g_SkillBattle.wPlayerShield[wPlayerRole];
         wShieldCap = PAL_SkillGetShieldCap(wPlayerRole);
         wShieldTurns = g_SkillBattle.wPlayerShieldTurns[wPlayerRole];
      }

      bBorder = fDead ? c.bDarkGray : (fActive ? c.bGold : c.bBronze);
      bInner  = fDead ? c.bBlack    : (fActive ? c.bBronze : c.bDarkBrown);
      bCorner = fDead ? c.bDarkGray : (fActive ? c.bBrightYellow : c.bGold);

      UI_DrawPanelFrame(x, y, cardW, cardH, c.bBlack, bBorder, bInner, bCorner);

      // Left portrait area
      lpFace = PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_PLAYERFACE_FIRST + wPlayerRole);
      fw = PAL_RLEGetWidth(lpFace);
      fh = PAL_RLEGetHeight(lpFace);
      fx = x + 2 + (27 - fw) / 2;
      fy = y + 2 + ((cardH - 4) - fh) / 2;

      if (bPoisonColor == 0xFF)
      {
         PAL_RLEBlitToSurface(lpFace, gpScreen, PAL_XY(fx, fy));
         if (fInBattle && !fDead && PAL_SkillHasWineBuff(wPlayerRole))
         {
            UI_ApplyPortraitRosyBlush(fx, fy, fw, fh);
         }
      }
      else
      {
         PAL_RLEBlitMonoColor(lpFace, gpScreen, PAL_XY(fx, fy), bPoisonColor, 0);
      }

      // Shield golden portrait rim in battle
      if (fInBattle && !fDead && wShield > 0)
      {
         UI_DrawRectFill(x + 1, y + 1, 28, 1, c.bGold);
         UI_DrawRectFill(x + 1, y + cardH - 2, 28, 1, c.bGold);
         UI_DrawRectFill(x + 1, y + 1, 1, cardH - 2, c.bGold);
      }

      // Clear right track area & draw vertical divider so portrait never bleeds over bars
      UI_DrawRectFill(x + 29, y + 2, cardW - 31, cardH - 4, c.bBlack);
      UI_DrawRectFill(x + 29, y + 2, 1, cardH - 4, fActive ? c.bGold : c.bDarkBronze);

      // Buff pips at top-left of portrait & debuff tags at bottom-left
      if (!fDead)
      {
         if (fInBattle)
         {
            INT pipX = x + 3;
            if (g_SkillBattle.wPlayerCounterTurns[wPlayerRole] > 0)
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bBrightCyan);
               pipX += 3;
            }
            if (g_SkillBattle.wPlayerRegenTurns[wPlayerRole] > 0)
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bJade);
               pipX += 3;
            }
            if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusBravery] > 0)
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bBrightRed);
               pipX += 3;
            }
            if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusProtect] > 0)
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bGold);
               pipX += 3;
            }
            if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusDualAttack] > 0)
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bCyanWhite);
               pipX += 3;
            }
            if (PAL_SkillHasWineBuff(wPlayerRole))
            {
               UI_DrawRectFill(pipX, y + 3, 2, 2, c.bCrimson);
            }
         }

         for (i = 0; i < kStatusAll; i++)
         {
            if (gpGlobals->rgPlayerStatus[wPlayerRole][i] > 0 && rgwStatusWord[i] != 0)
            {
               PAL_DrawText(PAL_GetWord(rgwStatusWord[i]),
                  PAL_XY(x + 2 + (iActiveStatus % 2) * 12, y + cardH - 18 - (iActiveStatus / 2) * 12),
                  rgbStatusColor[i], TRUE, FALSE, FALSE);
               iActiveStatus++;
            }
         }
      }

      // Right resource tracks
      rx = x + 31;
      rw = 42;

      if (fDead)
      {
         bHpFill = c.bDarkGray;
         bHpHi   = c.bLightGray;
         bHpText = c.bDarkGray;
      }
      else if (wMaxHP > 0 && (DWORD)wHP * 4 <= (DWORD)wMaxHP)
      {
         bHpFill = c.bCrimson;
         bHpHi   = c.bBrightRed;
         bHpText = c.bBrightRed;
      }
      else if (wMaxHP > 0 && (DWORD)wHP * 2 <= (DWORD)wMaxHP)
      {
         bHpFill = c.bAmber;
         bHpHi   = c.bBrightYellow;
         bHpText = c.bBrightYellow;
      }
      else
      {
         bHpFill = c.bDeepJade;
         bHpHi   = c.bJade;
         bHpText = c.bWhite;
      }

      if (fInBattle)
      {
         // Track 1: HP
         UI_DrawMicroText("H", rx, y + 3, fDead ? c.bDarkGray : bHpHi, c.bBlack, FALSE);
         snprintf(szVal, sizeof(szVal), "%u/%u", (unsigned)wHP, (unsigned)wMaxHP);
         UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 3, bHpText, c.bBlack, FALSE);
         UI_DrawBar(rx, y + 9, rw, 3, wHP, wMaxHP, bHpFill, bHpHi, c.bDarkRed);

         // Track 2: MP
         UI_DrawMicroText("M", rx, y + 14, fDead ? c.bDarkGray : c.bSkyBlue, c.bBlack, FALSE);
         snprintf(szVal, sizeof(szVal), "%u/%u", (unsigned)wMP, (unsigned)wMaxMP);
         UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 14,
            fDead ? c.bDarkGray : c.bCyanWhite, c.bBlack, FALSE);
         UI_DrawBar(rx, y + 20, rw, 3, wMP, wMaxMP,
            fDead ? c.bDarkGray : c.bRoyalBlue,
            fDead ? c.bLightGray : c.bSkyBlue,
            c.bDeepBlue);

         // Track 3: SP (气力, max 100)
         UI_DrawMicroText("P", rx, y + 25, fDead ? c.bDarkGray : c.bAmber, c.bBlack, FALSE);
         snprintf(szVal, sizeof(szVal), "%u/100", (unsigned)wSP);
         UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 25,
            fDead ? c.bDarkGray : ((wSP >= SKILL_MAX_SP) ? c.bBrightYellow : c.bAmber),
            c.bBlack, FALSE);
         UI_DrawBar(rx, y + 31, rw, 2, wSP, SKILL_MAX_SP,
            fDead ? c.bDarkGray : c.bAmber,
            fDead ? c.bLightGray : ((wSP >= SKILL_MAX_SP) ? c.bBrightYellow : c.bGold),
            c.bDarkBrown);

         // Track 4: Shield (护盾)
         UI_DrawMicroText("S", rx, y + 34,
            (!fDead && wShield > 0) ? c.bGold : c.bDarkGray, c.bBlack, FALSE);
         if (!fDead && wShield > 0)
         {
            UINT uMaxShield = (wShieldCap > wShield) ? wShieldCap : wShield;
            if (wShieldTurns > 0)
            {
               snprintf(szVal, sizeof(szVal), "%u %uT", (unsigned)wShield, (unsigned)wShieldTurns);
               if (UI_MeasureMicroText(szVal) > rw - 6)
               {
                  snprintf(szVal, sizeof(szVal), "+%u", (unsigned)wShield);
               }
            }
            else
            {
               snprintf(szVal, sizeof(szVal), "+%u", (unsigned)wShield);
            }
            UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 34,
               c.bBrightYellow, c.bBlack, FALSE);
            UI_DrawBar(rx, y + 40, rw, 2, wShield, uMaxShield, c.bGold, c.bBrightYellow, c.bDarkBrown);
         }
         else
         {
            UI_DrawMicroText("-", rx + rw - UI_MeasureMicroText("-"), y + 34, c.bDarkGray, c.bBlack, FALSE);
            UI_DrawBar(rx, y + 40, rw, 2, 0, 1, c.bDarkGray, c.bDarkGray, c.bDarkGray);
         }
      }
      else
      {
         // Compact 2-track card out of battle (76x33 at y = 165..197)
         UI_DrawMicroText("H", rx, y + 4, fDead ? c.bDarkGray : bHpHi, c.bBlack, FALSE);
         snprintf(szVal, sizeof(szVal), "%u/%u", (unsigned)wHP, (unsigned)wMaxHP);
         UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 4, bHpText, c.bBlack, FALSE);
         UI_DrawBar(rx, y + 11, rw, 3, wHP, wMaxHP, bHpFill, bHpHi, c.bDarkRed);

         UI_DrawMicroText("M", rx, y + 18, fDead ? c.bDarkGray : c.bSkyBlue, c.bBlack, FALSE);
         snprintf(szVal, sizeof(szVal), "%u/%u", (unsigned)wMP, (unsigned)wMaxMP);
         UI_DrawMicroText(szVal, rx + rw - UI_MeasureMicroText(szVal), y + 18,
            fDead ? c.bDarkGray : c.bCyanWhite, c.bBlack, FALSE);
         UI_DrawBar(rx, y + 25, rw, 3, wMP, wMaxMP,
            fDead ? c.bDarkGray : c.bRoyalBlue,
            fDead ? c.bLightGray : c.bSkyBlue,
            c.bDeepBlue);
      }

      // Re-stroke outer frame & corner rivets cleanly after portrait blit
      UI_DrawRectFill(x, y, cardW, 1, bBorder);
      UI_DrawRectFill(x, y + cardH - 1, cardW, 1, bBorder);
      UI_DrawRectFill(x, y, 1, cardH, bBorder);
      UI_DrawRectFill(x + cardW - 1, y, 1, cardH, bBorder);
      UI_DrawRectFill(x, y, 2, 2, bCorner);
      UI_DrawRectFill(x + cardW - 2, y, 2, 2, bCorner);
      UI_DrawRectFill(x, y + cardH - 2, 2, 2, bCorner);
      UI_DrawRectFill(x + cardW - 2, y + cardH - 2, 2, 2, bCorner);

      if (fUpdate)
      {
         rect.x = (Sint16)((x < 0) ? 0 : x);
         rect.y = (Sint16)((y < 0) ? 0 : y);
         rect.w = (Uint16)((rect.x + cardW > 320) ? (320 - rect.x) : cardW);
         rect.h = (Uint16)((rect.y + cardH > 200) ? (200 - rect.y) : cardH);
         VIDEO_UpdateScreen(&rect);
      }
      return;
   }

   //
   // Draw the box
   //
   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_PLAYERINFOBOX),
      gpScreen, pos);

   //
   // Draw the player face
   //
   wMaxLevel = 0;
   bPoisonColor = 0xFF;

   for (iPartyIndex = 0; iPartyIndex <= gpGlobals->wMaxPartyMemberIndex; iPartyIndex++)
   {
      if (gpGlobals->rgParty[iPartyIndex].wPlayerRole == wPlayerRole)
      {
         break;
      }
   }

   if (iPartyIndex <= gpGlobals->wMaxPartyMemberIndex)
   {
      for (i = 0; i < MAX_POISONS; i++)
      {
         w = gpGlobals->rgPoisonStatus[i][iPartyIndex].wPoisonID;

         if (w != 0 &&
            gpGlobals->g.rgObject[w].poison.wPoisonLevel <= 3)
         {
            if (gpGlobals->g.rgObject[w].poison.wPoisonLevel >= wMaxLevel)
            {
               wMaxLevel = gpGlobals->g.rgObject[w].poison.wPoisonLevel;
               bPoisonColor = (BYTE)(gpGlobals->g.rgObject[w].poison.wColor);
            }
         }
      }
   }

   if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0)
   {
      //
      // Always use the black/white color for dead players
      // and do not use the time meter
      //
      bPoisonColor = 0;
      iTimeMeter = 0;
   }

   if (bPoisonColor == 0xFF)
   {
      LPCBITMAPRLE lpClassicFace = PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_PLAYERFACE_FIRST + wPlayerRole);
      INT cfx = PAL_X(pos) - 2;
      INT cfy = PAL_Y(pos) - 4;
      PAL_RLEBlitToSurface(lpClassicFace, gpScreen, PAL_XY(cfx, cfy));
      if (gpGlobals->fInBattle && gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0 && PAL_SkillHasWineBuff(wPlayerRole))
      {
         UI_ApplyPortraitRosyBlush(cfx, cfy, PAL_RLEGetWidth(lpClassicFace), PAL_RLEGetHeight(lpClassicFace));
      }
   }
   else
   {
      PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_PLAYERFACE_FIRST + wPlayerRole),
         gpScreen, PAL_XY(PAL_X(pos) - 2, PAL_Y(pos) - 4), bPoisonColor, 0);
   }

#ifndef PAL_CLASSIC
   //
   // Draw a border for the Time Meter
   //
   rect.x = PAL_X(pos) + 31;
   rect.y = PAL_Y(pos) + 4;
   rect.w = 1;
   rect.h = 6;
   VIDEO_FillRect(gpScreen, &rect, 0xBD);

   rect.x += 39;
   VIDEO_FillRect(gpScreen, &rect, 0xBD);

   rect.x = PAL_X(pos) + 32;
   rect.y = PAL_Y(pos) + 3;
   rect.w = 38;
   rect.h = 1;
   VIDEO_FillRect(gpScreen, &rect, 0xBD);

   rect.y += 7;
   VIDEO_FillRect(gpScreen, &rect, 0xBD);

   //
   // Draw the Time meter bar
   //
   if (iTimeMeter >= 100)
   {
      rect.x = PAL_X(pos) + 33;
      rect.y = PAL_Y(pos) + 6;
      rect.w = 36;
      rect.h = 2;
      VIDEO_FillRect(gpScreen, &rect, 0x2C);
   }
   else if (iTimeMeter > 0)
   {
      rect.x = PAL_X(pos) + 33;
      rect.y = PAL_Y(pos) + 5;
      rect.w = iTimeMeter * 36 / 100;
      rect.h = 4;
      VIDEO_FillRect(gpScreen, &rect, bTimeMeterColor);
   }
#endif

   //
   // Draw the HP and MP value
   //
#ifdef PAL_CLASSIC
   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
      PAL_XY(PAL_X(pos) + 49, PAL_Y(pos) + 6));
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 47, PAL_Y(pos) + 8), kNumColorYellow, kNumAlignRight);
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 26, PAL_Y(pos) + 5), kNumColorYellow, kNumAlignRight);

   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
      PAL_XY(PAL_X(pos) + 49, PAL_Y(pos) + 22));
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 47, PAL_Y(pos) + 24), kNumColorCyan, kNumAlignRight);
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 26, PAL_Y(pos) + 21), kNumColorCyan, kNumAlignRight);
#else
   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
      PAL_XY(PAL_X(pos) + 49, PAL_Y(pos) + 14));
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxHP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 47, PAL_Y(pos) + 16), kNumColorYellow, kNumAlignRight);
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 26, PAL_Y(pos) + 13), kNumColorYellow, kNumAlignRight);

   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
      PAL_XY(PAL_X(pos) + 49, PAL_Y(pos) + 24));
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxMP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 47, PAL_Y(pos) + 26), kNumColorCyan, kNumAlignRight);
   PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole], 4,
      PAL_XY(PAL_X(pos) + 26, PAL_Y(pos) + 23), kNumColorCyan, kNumAlignRight);
#endif

   //
   // Draw Shield & SP bars in Skill Redesign battle mode
   //
   if (PAL_SkillRedesignEnabled() && gpGlobals->fInBattle &&
       gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
   {
      WORD wSP = PAL_SkillGetPlayerSP(wPlayerRole);
      WORD wShield = g_SkillBattle.wPlayerShield[wPlayerRole];

      // Orange SP (气力) gauge along bottom edge of card
      rect.x = PAL_X(pos) + 31;
      rect.y = PAL_Y(pos) + 32;
      rect.w = 40;
      rect.h = 3;
      VIDEO_FillRect(gpScreen, &rect, 0x00);
      if (wSP > 0)
      {
         rect.x = PAL_X(pos) + 32;
         rect.y = PAL_Y(pos) + 33;
         rect.w = (wSP * 38) / SKILL_MAX_SP;
         if (rect.w < 1) rect.w = 1;
         rect.h = 2;
         VIDEO_FillRect(gpScreen, &rect, 0x2A);
      }

      // Golden Shield bar & numeric badge when Shield > 0
      if (wShield > 0)
      {
         WORD wCap = PAL_SkillGetShieldCap(wPlayerRole);
         int sw = (wCap > 0) ? ((int)wShield * 38 / (int)wCap) : 38;
         if (sw > 38) sw = 38;
         if (sw < 2) sw = 2;

         // Place Shield bar cleanly in the gap between HP and MP (never overlapping HP digits)
         rect.x = PAL_X(pos) + 31;
#ifdef PAL_CLASSIC
         rect.y = PAL_Y(pos) + 17;
#else
         rect.y = PAL_Y(pos) + 11;
#endif
         rect.w = 40;
         rect.h = 2;
         VIDEO_FillRect(gpScreen, &rect, 0x00);

         rect.x = PAL_X(pos) + 32;
         rect.w = sw;
         VIDEO_FillRect(gpScreen, &rect, 0x4F);

         // Compact golden shield value badge above top-right of card (clear of cross menu)
         rect.x = PAL_X(pos) + 38;
         rect.y = PAL_Y(pos) - 9;
         rect.w = 34;
         rect.h = 9;
         VIDEO_FillRect(gpScreen, &rect, 0x00);
         PAL_DrawNumber(wShield, 4, PAL_XY(PAL_X(pos) + 41, PAL_Y(pos) - 8),
            kNumColorYellow, kNumAlignRight);
      }
   }

   //
   // Draw Statuses
   //
   if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] > 0)
   {
      for (i = 0; i < kStatusAll; i++)
      {
         if (gpGlobals->rgPlayerStatus[wPlayerRole][i] > 0 &&
            rgwStatusWord[i] != 0)
         {
            PAL_DrawText(PAL_GetWord(rgwStatusWord[i]),
               PAL_XY(PAL_X(pos) + rgStatusPos[i][0], PAL_Y(pos) + rgStatusPos[i][1]),
               rgbStatusColor[i], TRUE, FALSE, FALSE);
         }
      }
   }

   //
   // Update the screen area if needed
   //
   if (fUpdate)
   {
      rect.x = PAL_X(pos) - 2;
      rect.y = PAL_Y(pos) - 4;
      rect.w = 77;
      rect.h = 39;

      VIDEO_UpdateScreen(&rect);
   }
}

static BOOL
PAL_BattleUIIsActionValid(
   BATTLEUIACTION         ActionType
)
/*++
  Purpose:

    Check if the specified action is valid.

  Parameters:

    [IN]  ActionType - the type of the action.

  Return value:

    TRUE if the action is valid, FALSE if not.

--*/
{
   WORD     wPlayerRole, w;
   int      i;

   wPlayerRole = gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole;

   switch (ActionType)
   {
   case kBattleUIActionAttack:
   case kBattleUIActionMisc:
      break;

   case kBattleUIActionMagic:
      if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] != 0)
      {
         return FALSE;
      }
      break;

   case kBattleUIActionCoopMagic:
      if (gpGlobals->wMaxPartyMemberIndex == 0)
      {
         return FALSE;
      }
#ifndef PAL_CLASSIC
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         w = gpGlobals->rgParty[i].wPlayerRole;

         if (gpGlobals->g.PlayerRoles.rgwHP[w] < gpGlobals->g.PlayerRoles.rgwMaxHP[w] / 5 ||
            gpGlobals->rgPlayerStatus[w][kStatusSleep] != 0 ||
            gpGlobals->rgPlayerStatus[w][kStatusConfused] != 0 ||
            gpGlobals->rgPlayerStatus[w][kStatusSilence] != 0 ||
            g_Battle.rgPlayer[i].flTimeMeter < 100 ||
            g_Battle.rgPlayer[i].state == kFighterAct)
         {
            return FALSE;
         }
      }
#else
      {
         int healthyNumber = 0;
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
            if (PAL_IsPlayerHealthy(gpGlobals->rgParty[i].wPlayerRole))
               healthyNumber++;
         return PAL_IsPlayerHealthy(wPlayerRole) && healthyNumber > 1;
      }
#endif
      break;
   }

   return TRUE;
}

static VOID
PAL_BattleUIDrawMiscMenu(
   WORD       wCurrentItem,
   BOOL       fConfirmed
)
/*++
  Purpose:

    Draw the misc menu.

  Parameters:

    [IN]  wCurrentItem - the current selected menu item.

    [IN]  fConfirmed - TRUE if confirmed, FALSE if not.

  Return value:

    None.

--*/
{
   int           i;
   BYTE          bColor;

   if (PAL_SkillRedesignEnabled())
   {
      static const LPCWSTR c_rgszRedesignMisc[6] = {
         L"辅助", L"武器", L"道具", L"防御", L"逃跑", L"状态"
      };
      PAL_CreateBox(PAL_XY(2, 10), 5, 2, 0, FALSE);
      for (i = 0; i < 6; i++)
      {
         bColor = MENUITEM_COLOR;
         if (i == wCurrentItem)
         {
            bColor = fConfirmed ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR_SELECTED;
         }
         PAL_DrawText(c_rgszRedesignMisc[i], PAL_XY(16, 20 + i * 18), bColor, TRUE, FALSE, FALSE);
      }
      return;
   }

#ifdef PAL_CLASSIC
   MENUITEM rgMenuItem[] = {
      // value   label                     enabled   position
      {  0,      BATTLEUI_LABEL_AUTO,      TRUE,     PAL_XY(16, 32)  },
      {  1,      BATTLEUI_LABEL_INVENTORY, TRUE,     PAL_XY(16, 50)  },
      {  2,      BATTLEUI_LABEL_DEFEND,    TRUE,     PAL_XY(16, 68)  },
      {  3,      BATTLEUI_LABEL_FLEE,      TRUE,     PAL_XY(16, 86)  },
      {  4,      BATTLEUI_LABEL_STATUS,    TRUE,     PAL_XY(16, 104) }
   };
#else
   MENUITEM rgMenuItem[] = {
      // value   label                   enabled   position
      {  0,      BATTLEUI_LABEL_ITEM,    TRUE,     PAL_XY(16, 32)  },
      {  1,      BATTLEUI_LABEL_DEFEND,  TRUE,     PAL_XY(16, 50)  },
      {  2,      BATTLEUI_LABEL_AUTO,    TRUE,     PAL_XY(16, 68)  },
      {  3,      BATTLEUI_LABEL_FLEE,    TRUE,     PAL_XY(16, 86)  },
      {  4,      BATTLEUI_LABEL_STATUS,  TRUE,     PAL_XY(16, 104) }
   };
#endif

   //
   // Draw the box
   //
   PAL_CreateBox(PAL_XY(2, 20), 4, PAL_MenuTextMaxWidth(rgMenuItem, sizeof(rgMenuItem)/sizeof(MENUITEM)) - 1, 0, FALSE);

   //
   // Draw the menu items
   //
   for (i = 0; i < 5; i++)
   {
      bColor = MENUITEM_COLOR;

      if (i == wCurrentItem)
      {
         if (fConfirmed)
         {
            bColor = MENUITEM_COLOR_CONFIRMED;
         }
         else
         {
            bColor = MENUITEM_COLOR_SELECTED;
         }
      }

      if (PAL_SkillRedesignEnabled() && rgMenuItem[i].wNumWord == BATTLEUI_LABEL_AUTO)
      {
         PAL_DrawText(L"武器", rgMenuItem[i].pos, bColor, TRUE, FALSE, FALSE);
      }
      else
      {
         PAL_DrawText(PAL_GetWord(rgMenuItem[i].wNumWord), rgMenuItem[i].pos, bColor, TRUE, FALSE, FALSE);
      }
   }
}

static WORD
PAL_BattleUIMiscMenuUpdate(
   VOID
)
/*++
  Purpose:

    Update the misc menu.

  Parameters:

    None.

  Return value:

    The selected item number. 0 if cancelled, 0xFFFF if not confirmed.

--*/
{
   int iMaxItem = PAL_SkillRedesignEnabled() ? 5 : 4;

   //
   // Draw the menu
   //
   if (g_iCurMiscMenuItem > iMaxItem)
   {
      g_iCurMiscMenuItem = 0;
   }
   PAL_BattleUIDrawMiscMenu(g_iCurMiscMenuItem, FALSE);

   //
   // Process inputs
   //
   if (g_InputState.dwKeyPress & (kKeyUp | kKeyLeft))
   {
      g_iCurMiscMenuItem--;
      if (g_iCurMiscMenuItem < 0)
      {
         g_iCurMiscMenuItem = iMaxItem;
      }
   }
   else if (g_InputState.dwKeyPress & (kKeyDown | kKeyRight))
   {
      g_iCurMiscMenuItem++;
      if (g_iCurMiscMenuItem > iMaxItem)
      {
         g_iCurMiscMenuItem = 0;
      }
   }
   else if (g_InputState.dwKeyPress & kKeySearch)
   {
      return g_iCurMiscMenuItem + 1;
   }
   else if (g_InputState.dwKeyPress & kKeyMenu)
   {
      return 0;
   }

   return 0xFFFF;
}

static WORD
PAL_BattleUIMiscItemSubMenuUpdate(
   VOID
)
/*++
  Purpose:

    Update the item sub menu of the misc menu.

  Parameters:

    None.

  Return value:

    The selected item number. 0 if cancelled, 0xFFFF if not confirmed.

--*/
{
   int             i;
   BYTE            bColor;

   MENUITEM rgMenuItem[] = {
      // value   label                      enabled   position
      {  0,      BATTLEUI_LABEL_USEITEM,    TRUE,     PAL_XY(44, 62)  },
      {  1,      BATTLEUI_LABEL_THROWITEM,  TRUE,     PAL_XY(44, 80)  },
   };

   //
   // Draw the menu
   //
   if (PAL_SkillRedesignEnabled())
   {
      PAL_BattleUIDrawMiscMenu(2, TRUE);
   }
   else
   {
#ifdef PAL_CLASSIC
      PAL_BattleUIDrawMiscMenu(1, TRUE);
#else
      PAL_BattleUIDrawMiscMenu(0, TRUE);
#endif
   }
   PAL_CreateBox(PAL_XY(30, 50), 1, PAL_MenuTextMaxWidth(rgMenuItem, 2) - 1, 0, FALSE);

   //
   // Draw the menu items
   //
   for (i = 0; i < 2; i++)
   {
      bColor = MENUITEM_COLOR;

      if (i == g_iCurSubMenuItem)
      {
         bColor = MENUITEM_COLOR_SELECTED;
      }

      if (PAL_SkillRedesignEnabled() && rgMenuItem[i].wNumWord == BATTLEUI_LABEL_AUTO)
      {
         PAL_DrawText(L"武器", rgMenuItem[i].pos, bColor, TRUE, FALSE, FALSE);
      }
      else
      {
         PAL_DrawText(PAL_GetWord(rgMenuItem[i].wNumWord), rgMenuItem[i].pos, bColor, TRUE, FALSE, FALSE);
      }
   }

   //
   // Process inputs
   //
   if (g_InputState.dwKeyPress & (kKeyUp | kKeyLeft))
   {
      g_iCurSubMenuItem = 0;
   }
   else if (g_InputState.dwKeyPress & (kKeyDown | kKeyRight))
   {
      g_iCurSubMenuItem = 1;
   }
   else if (g_InputState.dwKeyPress & kKeySearch)
   {
      return g_iCurSubMenuItem + 1;
   }
   else if (g_InputState.dwKeyPress & kKeyMenu)
   {
      return 0;
   }

   return 0xFFFF;
}

VOID
PAL_BattleUIShowText(
   LPCWSTR       lpszText,
   WORD          wDuration
)
/*++
  Purpose:

    Show a text message in the battle.

  Parameters:

    [IN]  lpszText - the text message to be shown.

    [IN]  wDuration - the duration of the message, in milliseconds.

  Return value:

    None.

--*/
{
   if (!SDL_TICKS_PASSED(SDL_GetTicks(), g_Battle.UI.dwMsgShowTime))
   {
      wcscpy(g_Battle.UI.szNextMsg, lpszText);
      g_Battle.UI.wNextMsgDuration = wDuration;
   }
   else
   {
      wcscpy(g_Battle.UI.szMsg, lpszText);
      g_Battle.UI.dwMsgShowTime = SDL_GetTicks() + wDuration;
   }
}

VOID
PAL_BattleUIPlayerReady(
   WORD          wPlayerIndex
)
/*++
  Purpose:

    Start the action selection menu of the specified player.

  Parameters:

    [IN]  wPlayerIndex - the player index.

  Return value:

    None.

--*/
{
#ifndef PAL_CLASSIC
   WORD w = gpGlobals->rgParty[wPlayerIndex].wPlayerRole;
#endif

   g_Battle.UI.wCurPlayerIndex = wPlayerIndex;
   g_Battle.UI.state = kBattleUISelectMove;
   g_Battle.UI.wSelectedAction = 0;
   if (PAL_SkillRedesignEnabled() &&
       gpGlobals->rgParty[wPlayerIndex].wPlayerRole == SKILL_ROLE_XIAOYAO &&
       !PAL_SkillIsXiaoyaoShushanBasicsUnlocked())
   {
      g_Battle.UI.wSelectedAction = 2;
   }
   g_Battle.UI.MenuState = kBattleMenuMain;

#ifndef PAL_CLASSIC
   //
   // Play a sound which indicates the player is ready
   //
   if (gpGlobals->rgPlayerStatus[w][kStatusPuppet] == 0 &&
      gpGlobals->rgPlayerStatus[w][kStatusSleep] == 0 &&
      gpGlobals->rgPlayerStatus[w][kStatusConfused] == 0 &&
      !g_Battle.UI.fAutoAttack && !gpGlobals->fAutoBattle)
   {
      AUDIO_PlaySound(78);
   }
#endif
}

static VOID
PAL_BattleUIUseItem(
   VOID
)
/*++
  Purpose:

    Use an item in the battle UI.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   WORD       wSelectedItem;

   wSelectedItem = PAL_ItemSelectMenuUpdate();

   if (wSelectedItem != 0xFFFF)
   {
      if (wSelectedItem != 0)
      {
         g_Battle.UI.wActionType = kBattleActionUseItem;
         g_Battle.UI.wObjectID = wSelectedItem;

         if (gpGlobals->g.rgObject[wSelectedItem].item.wFlags & kItemFlagApplyToAll)
         {
            g_Battle.UI.state = kBattleUISelectTargetPlayerAll;
         }
         else
         {
#ifdef PAL_CLASSIC
            g_Battle.UI.iSelectedIndex = 0;
#else
            g_Battle.UI.iSelectedIndex = g_Battle.UI.wCurPlayerIndex;
#endif
            g_Battle.UI.state = kBattleUISelectTargetPlayer;
         }
      }
      else
      {
         g_Battle.UI.MenuState = kBattleMenuMain;
      }
   }
}

static VOID
PAL_BattleUIThrowItem(
   VOID
)
/*++
  Purpose:

    Throw an item in the battle UI.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   WORD wSelectedItem = PAL_ItemSelectMenuUpdate();

   if (wSelectedItem != 0xFFFF)
   {
      if (wSelectedItem != 0)
      {
         g_Battle.UI.wActionType = kBattleActionThrowItem;
         g_Battle.UI.wObjectID = wSelectedItem;

         if (gpGlobals->g.rgObject[wSelectedItem].item.wFlags & kItemFlagApplyToAll)
         {
            g_Battle.UI.state = kBattleUISelectTargetEnemyAll;
         }
         else
         {
            if(g_Battle.UI.iPrevEnemyTarget != -1)
               g_Battle.UI.iSelectedIndex = g_Battle.UI.iPrevEnemyTarget;
            g_Battle.UI.state = kBattleUISelectTargetEnemy;
            g_Battle.UI.iSelectedIndex = 0;
         }
      }
      else
      {
         g_Battle.UI.MenuState = kBattleMenuMain;
      }
   }
}

static WORD
PAL_BattleUIPickAutoMagic(
   WORD          wPlayerRole,
   WORD          wRandomRange
)
/*++
  Purpose:

    Pick a magic for the specified player for automatic usage.

  Parameters:

    [IN]  wPlayerRole - the player role ID.

    [IN]  wRandomRange - the range of the magic power.

  Return value:

    The object ID of the selected magic. 0 for physical attack.

--*/
{
   WORD             wMagic = 0, w, wMagicNum;
   int              i, iMaxPower = 0, iPower;

   if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSilence] != 0)
   {
      return 0;
   }

   for (i = 0; i < MAX_PLAYER_MAGICS; i++)
   {
      w = gpGlobals->g.PlayerRoles.rgwMagic[i][wPlayerRole];
      if (w == 0)
      {
         continue;
      }

      wMagicNum = gpGlobals->g.rgObject[w].magic.wMagicNumber;

      //
      // skip if the magic is an ultimate move or not enough MP
      //
      if (gpGlobals->g.lprgMagic[wMagicNum].wCostMP == 1 ||
         gpGlobals->g.lprgMagic[wMagicNum].wCostMP > gpGlobals->g.PlayerRoles.rgwMP[wPlayerRole] ||
         (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wBaseDamage) <= 0)
      {
         continue;
      }

      iPower = (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wBaseDamage) +
         RandomLong(0, wRandomRange);

      if (iPower > iMaxPower)
      {
         iMaxPower = iPower;
         wMagic = w;
      }
   }

   return wMagic;
}

static VOID
PAL_BattleCommitSmartCastRound(
   WORD            wStartPartyIndex
)
{
   SMARTCASTROUNDSTATE state;
   INT p;

   PAL_SmartCastInitRoundState(&state);

   // Account for any teammates before wStartPartyIndex who already committed heals/revives manually
   for (p = 0; p < (INT)wStartPartyIndex && p <= gpGlobals->wMaxPartyMemberIndex; p++)
   {
      if (g_Battle.rgPlayer[p].state == kFighterAct &&
          g_Battle.rgPlayer[p].action.ActionType == kBattleActionMagic &&
          PAL_SkillRedesignEnabled() &&
          PAL_SkillIsExtObjectID(g_Battle.rgPlayer[p].action.wActionID))
      {
         SKILLID sid = PAL_SkillIDFromObjectID(g_Battle.rgPlayer[p].action.wActionID);
         const SKILLDEF *def = PAL_SkillGetDef(sid);
         SHORT sTgt = g_Battle.rgPlayer[p].action.sTarget;
         if (def != NULL && def->tier == kSkillTierHeal)
         {
            SKILLHEALRESULT hr;
            PAL_SkillCalcHealSkill(sid, 100, 100, 100, 100, 50, 100, 50, &hr);
            if (hr.fRevive && sTgt >= 0 && sTgt < MAX_PLAYERS_IN_PARTY)
            {
               state.rgfAllyRevived[sTgt] = TRUE;
            }
            else if (def->fApplyToAll)
            {
               INT t;
               for (t = 0; t <= gpGlobals->wMaxPartyMemberIndex && t < MAX_PLAYERS_IN_PARTY; t++)
               {
                  state.rgfAllyHealed[t] = TRUE;
                  if (hr.fCleanse) state.rgfAllyCleansed[t] = TRUE;
               }
            }
            else if (sTgt >= 0 && sTgt < MAX_PLAYERS_IN_PARTY)
            {
               state.rgfAllyHealed[sTgt] = TRUE;
               if (hr.fCleanse) state.rgfAllyCleansed[sTgt] = TRUE;
            }
         }
      }
   }

   for (p = (INT)wStartPartyIndex; p <= gpGlobals->wMaxPartyMemberIndex; p++)
   {
      WORD wRole = gpGlobals->rgParty[p].wPlayerRole;
      g_Battle.UI.wCurPlayerIndex = (WORD)p;

      if (gpGlobals->g.PlayerRoles.rgwHP[wRole] == 0 &&
          gpGlobals->rgPlayerStatus[wRole][kStatusPuppet])
      {
         g_Battle.UI.wActionType = kBattleActionAttack;
         g_Battle.UI.wObjectID = 0;
         g_Battle.UI.iSelectedIndex = PAL_PlayerCanAttackAll(wRole) ? -1 : PAL_BattleSelectAutoTarget();
         PAL_BattleCommitAction(FALSE);
      }
      else if (gpGlobals->g.PlayerRoles.rgwHP[wRole] == 0 ||
               gpGlobals->rgPlayerStatus[wRole][kStatusSleep] != 0 ||
               gpGlobals->rgPlayerStatus[wRole][kStatusParalyzed] != 0)
      {
         g_Battle.UI.wActionType = kBattleActionPass;
         g_Battle.UI.wObjectID = 0;
         g_Battle.UI.iSelectedIndex = 0;
         PAL_BattleCommitAction(FALSE);
      }
      else if (gpGlobals->rgPlayerStatus[wRole][kStatusConfused] != 0)
      {
         g_Battle.UI.wActionType = kBattleActionAttackMate;
         g_Battle.UI.wObjectID = 0;
         g_Battle.UI.iSelectedIndex = 0;
         PAL_BattleCommitAction(FALSE);
      }
      else
      {
         SMARTCASTACTION act;
         PAL_SmartCastPlanForPlayer((WORD)p, &state, &act);
         g_Battle.UI.wActionType = act.wActionType;
         g_Battle.UI.wObjectID = act.wObjectID;
         g_Battle.UI.iSelectedIndex = act.sTarget;
         PAL_BattleCommitAction(FALSE);
      }
   }

   g_Battle.fForce = FALSE;
}

VOID
PAL_BattleUIUpdate(
   VOID
)
/*++
  Purpose:

    Update the status of battle UI.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int              i, j, x, y;
   WORD             wPlayerRole, w;
   static int       s_iFrame = 0;

   int              iCrossYShift = (gpGlobals->wMaxPartyMemberIndex >= 3) ? (PAL_SkillRedesignEnabled() ? -48 : -44) : 0;
   INT              iInspectedEnemy = -1, iAliveRank = 0, iAliveCount = 0;
   BOOL             fShowEnemyIntel = FALSE;

   struct {
      int               iSpriteNum;
      PAL_POS           pos;
      BATTLEUIACTION    action;
   } rgItems[] =
   {
      {SPRITENUM_BATTLEICON_ATTACK,    PAL_XY(27, 140 + iCrossYShift), kBattleUIActionAttack},
      {SPRITENUM_BATTLEICON_MAGIC,     PAL_XY(0,  155 + iCrossYShift), kBattleUIActionMagic},
      {SPRITENUM_BATTLEICON_COOPMAGIC, PAL_XY(54, 155 + iCrossYShift), kBattleUIActionCoopMagic},
      {SPRITENUM_BATTLEICON_MISCMENU,  PAL_XY(27, 170 + iCrossYShift), kBattleUIActionMisc}
   };


   s_iFrame++;

   if (g_Battle.UI.fAutoAttack && !gpGlobals->fAutoBattle)
   {
      //
      // Draw the "auto attack" message if in the autoattack mode.
      //
      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         g_Battle.UI.fAutoAttack = FALSE;
      }
      else
      {
         LPCWSTR itemText = PAL_GetWord(BATTLEUI_LABEL_AUTO);
         PAL_DrawText(itemText, PAL_XY(312-PAL_TextWidth(itemText), 10),
            MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
      }
   }

   if (gpGlobals->fAutoBattle)
   {
      PAL_BattlePlayerCheckReady();

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (g_Battle.rgPlayer[i].state == kFighterCom)
         {
            PAL_BattleUIPlayerReady(i);
            break;
         }
      }

      if (g_Battle.UI.state != kBattleUIWait)
      {
         w = PAL_BattleUIPickAutoMagic(gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole, 9999);

         if (w == 0)
         {
            g_Battle.UI.wActionType = kBattleActionAttack;
            g_Battle.UI.iSelectedIndex = PAL_BattleSelectAutoTarget();
         }
         else
         {
            g_Battle.UI.wActionType = kBattleActionMagic;
            g_Battle.UI.wObjectID = w;

            if (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagApplyToAll)
            {
               g_Battle.UI.iSelectedIndex = -1;
            }
            else
            {
               g_Battle.UI.iSelectedIndex = PAL_BattleSelectAutoTarget();
            }
         }

         PAL_BattleCommitAction(FALSE);
      }

      goto end;
   }

   if (g_InputState.dwKeyPress & kKeyHelp)
   {
      PAL_ShowControlsHelpMenu();
      goto end;
   }

   if ((g_InputState.dwKeyPress & kKeyAuto) && !PAL_SkillRedesignEnabled())
   {
      g_Battle.UI.fAutoAttack = !g_Battle.UI.fAutoAttack;
      g_Battle.UI.MenuState = kBattleMenuMain;
   }
   else if ((g_InputState.dwKeyPress & kKeyAuto) && PAL_SkillRedesignEnabled())
   {
      g_Battle.UI.fSmartAutoBattle = !g_Battle.UI.fSmartAutoBattle;
      g_Battle.UI.MenuState = kBattleMenuMain;
      if (g_Battle.UI.fSmartAutoBattle)
      {
         PAL_BattleUIShowText(L"已开启智能自动战斗 (A/Esc暂停)", 1200);
      }
      else
      {
         PAL_BattleUIShowText(L"已暂停智能自动战斗", 1200);
      }
   }
   else if (g_Battle.UI.fSmartAutoBattle && (g_InputState.dwKeyPress & kKeyMenu))
   {
      g_Battle.UI.fSmartAutoBattle = FALSE;
      PAL_BattleUIShowText(L"已暂停智能自动战斗", 1200);
   }

   if (g_Battle.UI.fSmartAutoBattle)
   {
      LPCWSTR szBadge = L"智能自动(A/Esc停)";
      PAL_DrawText(szBadge, PAL_XY(314 - PAL_TextWidth(szBadge), 42),
         MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
   }

   fShowEnemyIntel = PAL_SkillRedesignEnabled() &&
      g_Battle.BattleResult == kBattleResultOnGoing &&
      !g_Battle.fEnemyCleared &&
      g_Battle.lpSummonSprite == NULL &&
      !gpGlobals->fAutoBattle &&
      !g_Battle.UI.fAutoAttack &&
      g_Battle.UI.MenuState == kBattleMenuMain;

#ifdef PAL_CLASSIC
   if (g_Battle.Phase == kBattlePhasePerformAction)
   {
      if (fShowEnemyIntel)
      {
         iInspectedEnemy = PAL_BattleUIResolveInspectEnemy(FALSE, &iAliveRank, &iAliveCount);
         PAL_BattleUIDrawEnemyMiniHPBars(iInspectedEnemy);
      }
      goto end;
   }

   if (!g_Battle.UI.fAutoAttack)
#endif
   {
      //
      // Draw the player info boxes.
      //
      INT iCardY = PAL_SkillRedesignEnabled() ? 154 : 165;
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         wPlayerRole = gpGlobals->rgParty[i].wPlayerRole;
         w = (WORD)(g_Battle.rgPlayer[i].flTimeMeter);

         j = TIMEMETER_COLOR_DEFAULT;

#ifndef PAL_CLASSIC
         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusHaste] > 0)
         {
            j = TIMEMETER_COLOR_HASTE;
         }
         else if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSlow] > 0)
         {
            j = TIMEMETER_COLOR_SLOW;
         }
#endif

         if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] != 0 ||
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] != 0 ||
            gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet] != 0)
         {
            w = 0;
         }

         if (gpGlobals->wMaxPartyMemberIndex >= 3)
         {
            PAL_PlayerInfoBox(PAL_XY(4 + 78 * i, iCardY), wPlayerRole, w, j, FALSE);
         }
         else
         {
            INT iBaseX = PAL_SkillRedesignEnabled() ? 88 : 91;
            PAL_PlayerInfoBox(PAL_XY(iBaseX + 77 * i, iCardY), wPlayerRole, w, j, FALSE);
         }
      }
   }

   if (g_InputState.dwKeyPress & kKeyStatus)
   {
      PAL_PlayerStatus();
      goto end;
   }

   if (g_Battle.UI.state != kBattleUIWait)
   {
      wPlayerRole = gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole;

      if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 &&
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusPuppet])
      {
         g_Battle.UI.wActionType = kBattleActionAttack;

         if (PAL_PlayerCanAttackAll(gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole))
         {
            g_Battle.UI.iSelectedIndex = -1;
         }
         else
         {
            g_Battle.UI.iSelectedIndex = PAL_BattleSelectAutoTarget();
         }

         PAL_BattleCommitAction(FALSE);
         goto end; // don't go further
      }

      //
      // Cancel any actions if player is dead or sleeping.
      //
      if (gpGlobals->g.PlayerRoles.rgwHP[wPlayerRole] == 0 ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusSleep] != 0 ||
         gpGlobals->rgPlayerStatus[wPlayerRole][kStatusParalyzed] != 0)
      {
         g_Battle.UI.wActionType = kBattleActionPass;
         PAL_BattleCommitAction(FALSE);
         goto end; // don't go further
      }

      if (gpGlobals->rgPlayerStatus[wPlayerRole][kStatusConfused] != 0)
      {
         g_Battle.UI.wActionType = kBattleActionAttackMate;
         PAL_BattleCommitAction(FALSE);
         goto end; // don't go further
      }

      if (g_Battle.UI.fAutoAttack)
      {
         g_Battle.UI.wActionType = kBattleActionAttack;

         if (PAL_PlayerCanAttackAll(gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole))
         {
            g_Battle.UI.iSelectedIndex = -1;
         }
         else
         {
            g_Battle.UI.iSelectedIndex = PAL_BattleSelectAutoTarget();
         }

         PAL_BattleCommitAction(FALSE);
         goto end; // don't go further
      }

      if (g_Battle.UI.fSmartAutoBattle)
      {
         LPCWSTR szDangerReason = NULL;
         if (PAL_SmartCastCheckDanger(&szDangerReason) != kSmartDangerNone)
         {
            g_Battle.UI.fSmartAutoBattle = FALSE;
            PAL_BattleUIShowText(szDangerReason != NULL ? szDangerReason : L"遇险暂停：请手动操作！", 2400);
         }
         else
         {
            PAL_BattleCommitSmartCastRound(g_Battle.UI.wCurPlayerIndex);
            goto end;
         }
      }

      //
      // Draw the arrow on the player's head.
      //
      i = SPRITENUM_BATTLE_ARROW_CURRENTPLAYER_RED;
      if (s_iFrame & 1)
      {
         i = SPRITENUM_BATTLE_ARROW_CURRENTPLAYER;
      }

      x = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][g_Battle.UI.wCurPlayerIndex][0] - 8;
      y = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][g_Battle.UI.wCurPlayerIndex][1] - 74;

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, i), gpScreen, PAL_XY(x, y));
   }

   switch (g_Battle.UI.state)
   {
   case kBattleUIWait:
      if (!g_Battle.fEnemyCleared)
      {
         PAL_BattlePlayerCheckReady();

         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            if (g_Battle.rgPlayer[i].state == kFighterCom)
            {
               PAL_BattleUIPlayerReady(i);
               break;
            }
         }
      }
      break;

   case kBattleUISelectMove:
      //
      // Draw the icons
      //
      {
         BOOL fRedesignedRole = PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(wPlayerRole);

         if (g_Battle.UI.MenuState == kBattleMenuMain)
         {
            if (g_InputState.dir == kDirNorth)
            {
               g_Battle.UI.wSelectedAction = 0;
            }
            else if (g_InputState.dir == kDirSouth)
            {
               g_Battle.UI.wSelectedAction = 3;
            }
            else if (g_InputState.dir == kDirWest)
            {
               if (fRedesignedRole || PAL_BattleUIIsActionValid(kBattleUIActionMagic))
               {
                  g_Battle.UI.wSelectedAction = 1;
               }
            }
            else if (g_InputState.dir == kDirEast)
            {
               if (fRedesignedRole || PAL_BattleUIIsActionValid(kBattleUIActionCoopMagic))
               {
                  g_Battle.UI.wSelectedAction = 2;
               }
            }
         }

         if (!fRedesignedRole && !PAL_BattleUIIsActionValid(rgItems[g_Battle.UI.wSelectedAction].action))
         {
            g_Battle.UI.wSelectedAction = 0;
         }

         for (i = 0; i < 4; i++)
         {
            if (fRedesignedRole && i < 3)
            {
               BOOL fSchoolOk = PAL_SkillIsSchoolEnabledForRole(wPlayerRole, (BYTE)i);
               BYTE bTextColor;
               if (!fSchoolOk)
               {
                  PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                     gpScreen, rgItems[i].pos, 0x17, 0);
                  bTextColor = 0x17;
               }
               else if (g_Battle.UI.wSelectedAction == i)
               {
                  PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                     gpScreen, rgItems[i].pos);
                  bTextColor = MENUITEM_COLOR_SELECTED;
               }
               else
               {
                  PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                     gpScreen, rgItems[i].pos, 0, -4);
                  bTextColor = MENUITEM_COLOR;
               }
               PAL_DrawText(PAL_SkillGetSchoolShortName(wPlayerRole, (BYTE)i),
                  PAL_XY(PAL_X(rgItems[i].pos) + 1, PAL_Y(rgItems[i].pos) + 4),
                  bTextColor, TRUE, FALSE, FALSE);
            }
            else if (g_Battle.UI.wSelectedAction == i)
            {
               PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                  gpScreen, rgItems[i].pos);
            }
            else if (PAL_BattleUIIsActionValid(rgItems[i].action))
            {
               PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                  gpScreen, rgItems[i].pos, 0, -4);
            }
            else
            {
               PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
                  gpScreen, rgItems[i].pos, 0x10, -4);
            }
         }

         switch (g_Battle.UI.MenuState)
         {
         case kBattleMenuMain:
            if (g_InputState.dwKeyPress & kKeySearch)
            {
               if (fRedesignedRole && g_Battle.UI.wSelectedAction < 3)
               {
                  if (wPlayerRole == SKILL_ROLE_XIAOYAO &&
                      g_Battle.UI.wSelectedAction < 2 &&
                      !PAL_SkillIsXiaoyaoShushanBasicsUnlocked())
                  {
                     PAL_BattleUIShowText(L"需破庙拜师酒剑仙后解锁", 1400);
                     break;
                  }
                  g_Battle.UI.MenuState = kBattleMenuMagicSelect;
                  PAL_MagicSelectionMenuInitForSchool(wPlayerRole, TRUE, 0, (INT)g_Battle.UI.wSelectedAction);
                  break;
               }
               switch (g_Battle.UI.wSelectedAction)
               {
               case 0:
                  //
                  // Attack
                  //
                  g_Battle.UI.wActionType = kBattleActionAttack;
                  if (PAL_PlayerCanAttackAll(gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole))
                  {
                     g_Battle.UI.state = kBattleUISelectTargetEnemyAll;
                  }
                  else
                  {
                     if(g_Battle.UI.iPrevEnemyTarget != -1)
                        g_Battle.UI.iSelectedIndex = g_Battle.UI.iPrevEnemyTarget;
                     g_Battle.UI.state = kBattleUISelectTargetEnemy;
                     g_Battle.UI.iSelectedIndex = 0;
                  }
                  break;

               case 1:
                  //
                  // Magic
                  //
                  g_Battle.UI.MenuState = kBattleMenuMagicSelect;
                  PAL_MagicSelectionMenuInit(wPlayerRole, TRUE, 0);
                  break;

               case 2:
                  //
                  // Cooperative magic
                  //
                  w = gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole;
                  w = PAL_GetPlayerCooperativeMagic(w);

                  g_Battle.UI.wActionType = kBattleActionCoopMagic;
                  g_Battle.UI.wObjectID = w;

                  if (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagUsableToEnemy)
                  {
                     if (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagApplyToAll)
                     {
                        g_Battle.UI.state = kBattleUISelectTargetEnemyAll;
                     }
                     else
                     {
                        if(g_Battle.UI.iPrevEnemyTarget != -1)
                           g_Battle.UI.iSelectedIndex = g_Battle.UI.iPrevEnemyTarget;
                        g_Battle.UI.state = kBattleUISelectTargetEnemy;
                        g_Battle.UI.iSelectedIndex = 0;
                     }
                  }
                  else
                  {
                     if (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagApplyToAll)
                     {
                        g_Battle.UI.state = kBattleUISelectTargetPlayerAll;
                     }
                     else
                     {
#ifdef PAL_CLASSIC
                        g_Battle.UI.iSelectedIndex = 0;
#else
                        g_Battle.UI.iSelectedIndex = g_Battle.UI.wCurPlayerIndex;
#endif
                        g_Battle.UI.state = kBattleUISelectTargetPlayer;
                     }
                  }
                  break;

               case 3:
                  //
                  // Misc menu
                  //
                  g_Battle.UI.MenuState = kBattleMenuMisc;
//                  g_iCurMiscMenuItem = 0; //disabled due to not same as both original version
                  break;
               }
            }
            else if (g_InputState.dwKeyPress & kKeyDefend)
            {
               g_Battle.UI.wActionType = kBattleActionDefend;
               PAL_BattleCommitAction(FALSE);
            }
            else if (g_InputState.dwKeyPress & kKeyForce)
            {
               PAL_BattleCommitSmartCastRound(g_Battle.UI.wCurPlayerIndex);
               goto end;
            }
            else if (g_InputState.dwKeyPress & kKeyFlee)
            {
               g_Battle.UI.wActionType = kBattleActionFlee;
               PAL_BattleCommitAction(FALSE);
            }
            else if (g_InputState.dwKeyPress & kKeyUseItem)
            {
               g_Battle.UI.MenuState = kBattleMenuUseItemSelect;
               PAL_ItemSelectMenuInit(kItemFlagUsable);
            }
            else if (g_InputState.dwKeyPress & kKeyThrowItem)
            {
               g_Battle.UI.MenuState = kBattleMenuThrowItemSelect;
               PAL_ItemSelectMenuInit(kItemFlagThrowable);
            }
            else if (g_InputState.dwKeyPress & kKeyRepeat)
            {
               PAL_BattleCommitAction(TRUE);
            }
#ifdef PAL_CLASSIC
            else if (g_InputState.dwKeyPress & kKeyMenu)
            {
               g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].state = kFighterWait;
               g_Battle.UI.state = kBattleUIWait;

               if (g_Battle.UI.wCurPlayerIndex > 0)
               {
                  //
                  // Revert to the previous player
                  //
                  do
                  {
                     g_Battle.rgPlayer[--g_Battle.UI.wCurPlayerIndex].state = kFighterWait;

                     if (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType == kBattleActionThrowItem)
                     {
                        for (i = 0; i < MAX_INVENTORY; i++)
                        {
                           if (gpGlobals->rgInventory[i].wItem ==
                              g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID)
                           {
                              gpGlobals->rgInventory[i].nAmountInUse--;
                              break;
                           }
                        }
                     }
                     else if (g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.ActionType == kBattleActionUseItem)
                     {
                        if (gpGlobals->g.rgObject[g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID].item.wFlags & kItemFlagConsuming)
                        {
                           for (i = 0; i < MAX_INVENTORY; i++)
                           {
                              if (gpGlobals->rgInventory[i].wItem ==
                                 g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].action.wActionID)
                              {
                                 gpGlobals->rgInventory[i].nAmountInUse--;
                                 break;
                              }
                           }
                        }
                     }
                  } while (g_Battle.UI.wCurPlayerIndex > 0 &&
                     (gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole] == 0 ||
                      gpGlobals->rgPlayerStatus[gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole][kStatusConfused] > 0 ||
                      gpGlobals->rgPlayerStatus[gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole][kStatusSleep] > 0 ||
                      gpGlobals->rgPlayerStatus[gpGlobals->rgParty[g_Battle.UI.wCurPlayerIndex].wPlayerRole][kStatusParalyzed] > 0));
               }
            }
#else
            else if (g_InputState.dwKeyPress & kKeyMenu)
            {
               float flMin = -1;
               j = -1;

               for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
               {
                  if (g_Battle.rgPlayer[i].flTimeMeter >= 100)
                  {
                     g_Battle.rgPlayer[i].flTimeMeter += 100; // HACKHACK: Prevent the time meter from going below 100

                     if ((g_Battle.rgPlayer[i].flTimeMeter < flMin || flMin < 0) &&
                        i != (int)g_Battle.UI.wCurPlayerIndex &&
                        g_Battle.rgPlayer[i].state == kFighterWait)
                     {
                        flMin = g_Battle.rgPlayer[i].flTimeMeter;
                        j = i;
                     }
                  }
               }

               if (j != -1)
               {
                  g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].flTimeMeter = flMin - 99;
                  g_Battle.rgPlayer[g_Battle.UI.wCurPlayerIndex].state = kFighterWait;
                  g_Battle.UI.state = kBattleUIWait;
               }
            }
#endif
            break;

         case kBattleMenuMagicSelect:
            w = PAL_MagicSelectionMenuUpdate();

            if (w != 0xFFFF)
            {
               g_Battle.UI.MenuState = kBattleMenuMain;

               if (w != 0)
               {
                  BOOL fToEnemy, fApplyToAll;
                  g_Battle.UI.wActionType = kBattleActionMagic;
                  g_Battle.UI.wObjectID = w;

                  if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(w))
                  {
                     const SKILLDEF *def = PAL_SkillGetDef(PAL_SkillIDFromObjectID(w));
                     fToEnemy = (def != NULL) ? def->fToEnemy : TRUE;
                     fApplyToAll = (def != NULL) ? def->fApplyToAll : FALSE;
                  }
                  else
                  {
                     fToEnemy = (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagUsableToEnemy) != 0;
                     fApplyToAll = (gpGlobals->g.rgObject[w].magic.wFlags & kMagicFlagApplyToAll) != 0;
                  }

                  if (fToEnemy)
                  {
                     if (fApplyToAll)
                     {
                        g_Battle.UI.state = kBattleUISelectTargetEnemyAll;
                     }
                     else
                     {
                        if(g_Battle.UI.iPrevEnemyTarget != -1)
                           g_Battle.UI.iSelectedIndex = g_Battle.UI.iPrevEnemyTarget;
                        g_Battle.UI.state = kBattleUISelectTargetEnemy;
                        g_Battle.UI.iSelectedIndex = 0;
                     }
                  }
                  else
                  {
                     if (fApplyToAll)
                     {
                        g_Battle.UI.state = kBattleUISelectTargetPlayerAll;
                     }
                     else
                     {
#ifdef PAL_CLASSIC
                        g_Battle.UI.iSelectedIndex = 0;
#else
                        g_Battle.UI.iSelectedIndex = g_Battle.UI.wCurPlayerIndex;
#endif
                        g_Battle.UI.state = kBattleUISelectTargetPlayer;
                     }
                  }
               }
            }
            break;

         case kBattleMenuUseItemSelect:
            PAL_BattleUIUseItem();
            break;

         case kBattleMenuThrowItemSelect:
            PAL_BattleUIThrowItem();
            break;

         case kBattleMenuMisc:
            w = PAL_BattleUIMiscMenuUpdate();

            if (w != 0xFFFF)
            {
               g_Battle.UI.MenuState = kBattleMenuMain;

               if (PAL_SkillRedesignEnabled())
               {
                  switch (w)
                  {
                  case 1: // 辅助 (Support / Healing / Buffs)
                     g_Battle.UI.MenuState = kBattleMenuMagicSelect;
                     PAL_MagicSelectionMenuInitForSchool(wPlayerRole, TRUE, 0, SKILL_SCHOOL_SLOT_SUPPORT);
                     break;

                  case 2: // 武器 (Diablo 2 Dual-Weapon Swap / Equip, 0-turn cost)
                     g_Battle.UI.MenuState = kBattleMenuWeaponSwitch;
                     PAL_BattleUIWeaponMenuInit(wPlayerRole);
                     break;

                  case 3: // 道具
                     g_Battle.UI.MenuState = kBattleMenuMiscItemSubMenu;
                     break;

                  case 4: // 防御 (+45 SP, +10% MP, Guard Shield)
                     g_Battle.UI.wActionType = kBattleActionDefend;
                     PAL_BattleCommitAction(FALSE);
                     break;

                  case 5: // 逃跑
                     g_Battle.UI.wActionType = kBattleActionFlee;
                     PAL_BattleCommitAction(FALSE);
                     break;

                  case 6: // 状态
                     PAL_PlayerStatus();
                     break;
                  }
               }
               else
               {
                  switch (w)
                  {
#ifdef PAL_CLASSIC
                  case 2: // item
#else
                  case 1: // item
#endif
                     g_Battle.UI.MenuState = kBattleMenuMiscItemSubMenu;
                     break;

#ifdef PAL_CLASSIC
                  case 3: // defend
#else
                  case 2: // defend
#endif
                     g_Battle.UI.wActionType = kBattleActionDefend;
                     PAL_BattleCommitAction(FALSE);
                     break;

#ifdef PAL_CLASSIC
                  case 1: // auto
#else
                  case 3: // auto
#endif
                     g_Battle.UI.fAutoAttack = TRUE;
                     break;

                  case 4: // flee
                     g_Battle.UI.wActionType = kBattleActionFlee;
                     PAL_BattleCommitAction(FALSE);
                     break;

                  case 5: // status
                     PAL_PlayerStatus();
                     break;
                  }
               }
            }
            break;

         case kBattleMenuWeaponSwitch:
            PAL_BattleUIWeaponMenuUpdate(wPlayerRole);
            break;

         case kBattleMenuMiscItemSubMenu:
            w = PAL_BattleUIMiscItemSubMenuUpdate();

            if (w != 0xFFFF)
            {
               g_Battle.UI.MenuState = kBattleMenuMain;

               switch (w)
               {
               case 1: // use
                  g_Battle.UI.MenuState = kBattleMenuUseItemSelect;
                  PAL_ItemSelectMenuInit(kItemFlagUsable);
                  break;

               case 2: // throw
                  g_Battle.UI.MenuState = kBattleMenuThrowItemSelect;
                  PAL_ItemSelectMenuInit(kItemFlagThrowable);
                  break;
               }
            }
            break;
         }
      }
      break;

   case kBattleUISelectTargetEnemy:
      x = -1;
      y = 0;

      for (i = 0; i <= g_Battle.wMaxEnemyIndex; i++)
      {
         if (g_Battle.rgEnemy[i].wObjectID != 0)
         {
            x = i;
            y++;
         }
      }

      if (x == -1)
      {
         g_Battle.UI.state = kBattleUISelectMove;
         break;
      }

      if (g_Battle.UI.wActionType == kBattleActionCoopMagic)
      {
         if (!PAL_BattleUIIsActionValid(kBattleUIActionCoopMagic))
         {
            g_Battle.UI.state = kBattleUISelectMove;
            break;
         }
      }

#ifdef PAL_CLASSIC
      //
      // Don't bother selecting when only 1 enemy left
      //
      if (y == 1)
      {
//         g_Battle.UI.iPrevEnemyTarget = x;  //disabled due to not same as both original version
         if( g_Battle.UI.iSelectedIndex == -1 )
            g_Battle.UI.iSelectedIndex = x;
         else
             for (g_Battle.UI.iSelectedIndex = 0; g_Battle.UI.iSelectedIndex < MAX_ENEMIES_IN_TEAM; g_Battle.UI.iSelectedIndex++)
                 if (g_Battle.rgEnemy[g_Battle.UI.iSelectedIndex].wObjectID != 0)
                     break;
         PAL_BattleCommitAction(FALSE);
         break;
      }
#endif
      if (g_Battle.UI.iSelectedIndex > x)
      {
         g_Battle.UI.iSelectedIndex = x;
      }
      else if (g_Battle.UI.iSelectedIndex < 0)
      {
         g_Battle.UI.iSelectedIndex = 0;
      }

      for (i = 0; i <= x; i++)
      {
         if (g_Battle.rgEnemy[g_Battle.UI.iSelectedIndex].wObjectID != 0)
         {
            break;
         }
         g_Battle.UI.iSelectedIndex++;
         g_Battle.UI.iSelectedIndex %= x + 1;
      }

      //
      // Highlight the selected enemy
      //
      if (s_iFrame & 1)
      {
         i = g_Battle.UI.iSelectedIndex;

         x = PAL_X(g_Battle.rgEnemy[i].pos);
         y = PAL_Y(g_Battle.rgEnemy[i].pos);

         x -= PAL_RLEGetWidth(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame)) / 2;
         y -= PAL_RLEGetHeight(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame));

         PAL_RLEBlitWithColorShift(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame),
            gpScreen, PAL_XY(x, y), 7);
      }

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         g_Battle.UI.state = kBattleUISelectMove;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
//         g_Battle.UI.iPrevEnemyTarget = g_Battle.UI.iSelectedIndex; //disabled due to not same as both original version
         PAL_BattleCommitAction(FALSE);
      }
      else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyDown))
      {
         g_Battle.UI.iSelectedIndex--;
         if( g_Battle.UI.iSelectedIndex < 0 ) g_Battle.UI.iSelectedIndex = MAX_ENEMIES_IN_TEAM-1;
         while (g_Battle.UI.iSelectedIndex != 0 &&
            g_Battle.rgEnemy[g_Battle.UI.iSelectedIndex].wObjectID == 0)
         {
            g_Battle.UI.iSelectedIndex--;
            if( g_Battle.UI.iSelectedIndex < 0 ) g_Battle.UI.iSelectedIndex = MAX_ENEMIES_IN_TEAM-1;
         }
      }
      else if (g_InputState.dwKeyPress & (kKeyRight | kKeyUp))
      {
         g_Battle.UI.iSelectedIndex++;
         if( g_Battle.UI.iSelectedIndex >= MAX_ENEMIES_IN_TEAM ) g_Battle.UI.iSelectedIndex = 0;
         while (g_Battle.UI.iSelectedIndex < MAX_ENEMIES_IN_TEAM &&
            g_Battle.rgEnemy[g_Battle.UI.iSelectedIndex].wObjectID == 0)
         {
            g_Battle.UI.iSelectedIndex++;
            if( g_Battle.UI.iSelectedIndex >= MAX_ENEMIES_IN_TEAM ) g_Battle.UI.iSelectedIndex = 0;
         }
      }
      break;

   case kBattleUISelectTargetPlayer:
#ifdef PAL_CLASSIC
      //
      // Don't bother selecting when only 1 player is in the party
      //
      if (gpGlobals->wMaxPartyMemberIndex == 0)
      {
         g_Battle.UI.iSelectedIndex = 0;
         PAL_BattleCommitAction(FALSE);
      }
#endif

      for (i = 0; i < 4; i++)
      {
         PAL_RLEBlitMonoColor(PAL_SpriteGetFrame(gpSpriteUI, rgItems[i].iSpriteNum),
            gpScreen, rgItems[i].pos, 0, -4);
      }


      j = SPRITENUM_BATTLE_ARROW_SELECTEDPLAYER;
      if (s_iFrame & 1)
      {
         j = SPRITENUM_BATTLE_ARROW_SELECTEDPLAYER_RED;
      }

      //
      // Draw arrows on the selected player
      //
      x = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][g_Battle.UI.iSelectedIndex][0] - 8;
      y = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][g_Battle.UI.iSelectedIndex][1] - 67;

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, j), gpScreen, PAL_XY(x, y));

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         g_Battle.UI.state = kBattleUISelectMove;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         PAL_BattleCommitAction(FALSE);
      }
      else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyDown))
      {
         if (g_Battle.UI.iSelectedIndex != 0)
         {
            g_Battle.UI.iSelectedIndex--;
         }
         else
         {
            g_Battle.UI.iSelectedIndex = gpGlobals->wMaxPartyMemberIndex;
         }
      }
      else if (g_InputState.dwKeyPress & (kKeyRight | kKeyUp))
      {
         if (g_Battle.UI.iSelectedIndex < gpGlobals->wMaxPartyMemberIndex)
         {
            g_Battle.UI.iSelectedIndex++;
         }
         else
         {
            g_Battle.UI.iSelectedIndex = 0;
         }
      }

      break;

   case kBattleUISelectTargetEnemyAll:
#ifdef PAL_CLASSIC
      //
      // Don't bother selecting
      //
      g_Battle.UI.iSelectedIndex = (WORD)-1;
      PAL_BattleCommitAction(FALSE);
#else
      if (g_Battle.UI.wActionType == kBattleActionCoopMagic)
      {
         if (!PAL_BattleUIIsActionValid(kBattleActionCoopMagic))
         {
            g_Battle.UI.state = kBattleUISelectMove;
            break;
         }
      }

      if (s_iFrame & 1)
      {
         //
         // Highlight all enemies
         //
         for (i = g_Battle.wMaxEnemyIndex; i >= 0; i--)
         {
            if (g_Battle.rgEnemy[i].wObjectID == 0)
            {
               continue;
            }

            x = PAL_X(g_Battle.rgEnemy[i].pos);
            y = PAL_Y(g_Battle.rgEnemy[i].pos);

            x -= PAL_RLEGetWidth(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame)) / 2;
            y -= PAL_RLEGetHeight(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame));

            PAL_RLEBlitWithColorShift(PAL_SpriteGetFrame(g_Battle.rgEnemy[i].lpSprite, g_Battle.rgEnemy[i].wCurrentFrame),
               gpScreen, PAL_XY(x, y), 7);
         }
      }
      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         g_Battle.UI.state = kBattleUISelectMove;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         g_Battle.UI.iSelectedIndex = -1;
         PAL_BattleCommitAction(FALSE);
      }
#endif
      break;

   case kBattleUISelectTargetPlayerAll:
#ifdef PAL_CLASSIC
      //
      // Don't bother selecting
      //
      g_Battle.UI.iSelectedIndex = (WORD)-1;
      PAL_BattleCommitAction(FALSE);
#else
      j = SPRITENUM_BATTLE_ARROW_SELECTEDPLAYER;
      if (s_iFrame & 1)
      {
         j = SPRITENUM_BATTLE_ARROW_SELECTEDPLAYER_RED;
      }
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         if (g_Battle.UI.wActionType == kBattleActionMagic)
         {
            if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(g_Battle.UI.wObjectID))
            {
               SKILLID sid = PAL_SkillIDFromObjectID(g_Battle.UI.wObjectID);
               if (sid == kSkillLE_BuffMengShe && i != g_Battle.UI.wCurPlayerIndex)
               {
                  continue;
               }
            }
            else
            {
               w = gpGlobals->g.rgObject[g_Battle.UI.wObjectID].magic.wMagicNumber;

               if (gpGlobals->g.lprgMagic[w].wType == kMagicTypeTrance)
               {
                  if (i != g_Battle.UI.wCurPlayerIndex)
                     continue;
               }
            }
         }

         //
         // Draw arrows on all players, despite of dead or not
         //
         x = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][i][0] - 8;
         y = g_rgPlayerPos[gpGlobals->wMaxPartyMemberIndex][i][1] - 67;

         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, j), gpScreen, PAL_XY(x, y));
      }

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         g_Battle.UI.state = kBattleUISelectMove;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         g_Battle.UI.iSelectedIndex = -1;
         PAL_BattleCommitAction(FALSE);
      }
#endif
      break;
   }

   if (fShowEnemyIntel && (g_InputState.dwKeyPress & (kKeyBattleHud | kKeyMinimap)))
   {
      g_fBattleHideEnemyIntelBar = !g_fBattleHideEnemyIntelBar;
   }

   if (fShowEnemyIntel && g_Battle.UI.MenuState == kBattleMenuMain)
   {
      iInspectedEnemy = PAL_BattleUIResolveInspectEnemy(TRUE, &iAliveRank, &iAliveCount);
      if (iInspectedEnemy >= 0)
      {
         PAL_BattleUIDrawEnemyMiniHPBars(iInspectedEnemy);
         if (!g_fBattleHideEnemyIntelBar &&
             (g_Battle.UI.state == kBattleUISelectMove ||
              g_Battle.UI.state == kBattleUISelectTargetEnemy ||
              g_Battle.UI.state == kBattleUISelectTargetEnemyAll))
         {
            PAL_BattleUIDrawEnemyIntelBar(iInspectedEnemy, iAliveRank, iAliveCount);
         }
      }
   }

end:
   //
   // Show the text message if there is one.
   //
   //
   // Show the text message if there is one.
   //
   if (!SDL_TICKS_PASSED(SDL_GetTicks(), g_Battle.UI.dwMsgShowTime))
   {
      //
      // The text should be shown in a small window at the center of the screen
      //
      PAL_POS    pos;
	  int        i, w = wcslen(g_Battle.UI.szMsg), len = 0;
      int        msgY = PAL_SkillRedesignEnabled() ? 58 : 40;

	  for (i = 0; i < w; i++)
		  len += PAL_CharWidth(g_Battle.UI.szMsg[i]) >> 3;

      //
      // Create the window box
      //
      pos = PAL_XY(160 - len * 4, msgY);
      PAL_CreateSingleLineBox(pos, (len + 1) / 2, FALSE);

      //
      // Show the text on the screen
      //
      pos = PAL_XY(PAL_X(pos) + 8 + ((len & 1) << 2), PAL_Y(pos) + 10);
      PAL_DrawText(g_Battle.UI.szMsg, pos, 0, FALSE, FALSE, FALSE);
   }
   else if (g_Battle.UI.szNextMsg[0] != '\0')
   {
      wcscpy(g_Battle.UI.szMsg, g_Battle.UI.szNextMsg);
      g_Battle.UI.dwMsgShowTime = SDL_GetTicks() + g_Battle.UI.wNextMsgDuration;
      g_Battle.UI.szNextMsg[0] = '\0';
   }

   //
   // Draw the numbers
   //
   for (i = 0; i < BATTLEUI_MAX_SHOWNUM; i++)
   {
      if (g_Battle.UI.rgShowNum[i].wNum > 0)
      {
         if ((SDL_GetTicks() - g_Battle.UI.rgShowNum[i].dwTime) / BATTLE_FRAME_TIME > 10)
         {
            g_Battle.UI.rgShowNum[i].wNum = 0;
         }
         else
         {
            PAL_DrawNumber(g_Battle.UI.rgShowNum[i].wNum, 5,
               PAL_XY(PAL_X(g_Battle.UI.rgShowNum[i].pos), PAL_Y(g_Battle.UI.rgShowNum[i].pos) - (SDL_GetTicks() - g_Battle.UI.rgShowNum[i].dwTime) / BATTLE_FRAME_TIME),
               g_Battle.UI.rgShowNum[i].color, kNumAlignRight);
         }
      }
   }

   PAL_ClearKeyState();
}

VOID
PAL_BattleUIShowNum(
   WORD           wNum,
   PAL_POS        pos,
   NUMCOLOR       color
)
/*++
  Purpose:

    Show a number on battle screen (indicates HP/MP change).

  Parameters:

    [IN]  wNum - number to be shown.

    [IN]  pos - position of the number on the screen.

    [IN]  color - color of the number.

  Return value:

    None.

--*/
{
   int     i;

   for (i = 0; i < BATTLEUI_MAX_SHOWNUM; i++)
   {
      if (g_Battle.UI.rgShowNum[i].wNum == 0)
      {
         g_Battle.UI.rgShowNum[i].wNum = wNum;
         g_Battle.UI.rgShowNum[i].pos = PAL_XY(PAL_X(pos) - 15, PAL_Y(pos));
         g_Battle.UI.rgShowNum[i].color = color;
         g_Battle.UI.rgShowNum[i].dwTime = SDL_GetTicks();

         break;
      }
   }
}
