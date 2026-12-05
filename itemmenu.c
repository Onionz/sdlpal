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

static int     g_iNumInventory = 0;
static WORD    g_wItemFlags = 0;
static BOOL    g_fNoDesc = FALSE;
static int     g_rgFilteredInv[MAX_INVENTORY];
static INVENTORYCATEGORY g_eInvCategory = kInvCatAll;

INVENTORYCATEGORY
PAL_ItemClassifyCategory(
   WORD                      wItemID,
   WORD                      wItemFlags
)
{
   const ITEMSPEC *s;

   if (wItemID == 0)
   {
      return kInvCatQuest;
   }
   if (wItemFlags & kItemFlagEquipable)
   {
      return kInvCatEquip;
   }
   if (wItemFlags & kItemFlagThrowable)
   {
      return kInvCatThrow;
   }
   s = PAL_ItemFindSpec(wItemID);
   if (s != NULL)
   {
      if (s->effectKind == kItemEffTenMileGather)
      {
         return kInvCatQuest;
      }
      if (s->effectKind != kItemEffNone)
      {
         return kInvCatSupply;
      }
   }
   if (wItemID == 90 || wItemID == 91 || wItemID == 151)
   {
      return kInvCatQuest;
   }
   if (wItemID >= 260 && wItemID <= 294 && wItemID != 278)
   {
      return kInvCatQuest;
   }
   if ((wItemFlags & kItemFlagUsable) && (wItemFlags & kItemFlagConsuming))
   {
      return kInvCatSupply;
   }
   return kInvCatQuest;
}

LPCWSTR
PAL_ItemGetCategoryName(
   INVENTORYCATEGORY         eCategory
)
{
   switch (eCategory)
   {
   case kInvCatAll:    return L"全部";
   case kInvCatSupply: return L"补给";
   case kInvCatThrow:  return L"暗器";
   case kInvCatEquip:  return L"装备";
   case kInvCatQuest:  return L"杂物";
   default:            return L"全部";
   }
}

static VOID
PAL_ItemRebuildFilteredList(
   VOID
)
{
   int i;

   g_iNumInventory = 0;
   if (gpGlobals == NULL)
   {
      return;
   }

   for (i = 0; i < MAX_INVENTORY && gpGlobals->rgInventory[i].wItem != 0; i++)
   {
      WORD wObj = gpGlobals->rgInventory[i].wItem;
      WORD wObjFlags = (wObj < MAX_OBJECTS) ? gpGlobals->g.rgObject[wObj].item.wFlags : 0;

      if (gpGlobals->fInBattle && PAL_SkillRedesignEnabled())
      {
         if (!(wObjFlags & g_wItemFlags) ||
             (SHORT)gpGlobals->rgInventory[i].nAmount <= (SHORT)gpGlobals->rgInventory[i].nAmountInUse)
         {
            continue;
         }
         if ((g_wItemFlags & kItemFlagUsable) && !PAL_ItemCanUseInBattle(wObj))
         {
            continue;
         }
      }
      else if (!gpGlobals->fInBattle && g_eInvCategory != kInvCatAll)
      {
         if (PAL_ItemClassifyCategory(wObj, wObjFlags) != g_eInvCategory)
         {
            continue;
         }
      }

      g_rgFilteredInv[g_iNumInventory++] = i;
   }

   if (gpGlobals->iCurInvMenuItem >= g_iNumInventory)
   {
      gpGlobals->iCurInvMenuItem = (g_iNumInventory > 0) ? (g_iNumInventory - 1) : 0;
   }
}

VOID
PAL_ItemSelectMenuSetCategory(
   INVENTORYCATEGORY         eCategory
)
{
   if (eCategory < 0 || eCategory >= kInvCatCount)
   {
      eCategory = kInvCatAll;
   }
   g_eInvCategory = eCategory;
   PAL_ItemRebuildFilteredList();
   if (gpGlobals != NULL)
   {
      gpGlobals->iCurInvMenuItem = 0;
   }
}

INVENTORYCATEGORY
PAL_ItemSelectMenuGetCategory(
   VOID
)
{
   return g_eInvCategory;
}

static INVENTORY *
PAL_ItemMenuGetEntry(
   int iMenuIdx
)
{
   if (iMenuIdx < 0 || iMenuIdx >= g_iNumInventory)
   {
      return NULL;
   }
   {
      int idx = g_rgFilteredInv[iMenuIdx];
      if (idx < 0 || idx >= MAX_INVENTORY)
      {
         return NULL;
      }
      return &gpGlobals->rgInventory[idx];
   }
}

WORD
PAL_ItemSelectMenuUpdate(
   VOID
)
/*++
  Purpose:

    Initialize the item selection menu.

  Parameters:

    None.

  Return value:

    The object ID of the selected item. 0 if cancelled, 0xFFFF if not confirmed.

--*/
{
   int                i, j, k, line, item_delta;
   WORD               wObject, wScript;
   BYTE               bColor;
   static BYTE        bufImage[2048];
   const int          iItemsPerLine = 32 / gConfig.dwWordLength;
   const int          iItemTextWidth = 8 * gConfig.dwWordLength + 20;
   const int          iLinesPerPage = 7 - gConfig.ScreenLayout.ExtraItemDescLines;
   const int          iCursorXOffset = gConfig.dwWordLength * 5 / 2;
   const int          iAmountXOffset = gConfig.dwWordLength * 8 + 1;
   const int          iPageLineOffset = (iLinesPerPage + 1) / 2;
   const int          iPictureYOffset = (gConfig.ScreenLayout.ExtraItemDescLines > 1) ? (gConfig.ScreenLayout.ExtraItemDescLines - 1) * 16 : 0;
   PAL_POS            cursorPos = PAL_XY(15 + iCursorXOffset, 22);;

   //
   // Process input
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
      item_delta = -gpGlobals->iCurInvMenuItem;
   }
   else if (g_InputState.dwKeyPress & kKeyEnd)
   {
      item_delta = g_iNumInventory - gpGlobals->iCurInvMenuItem - 1;
   }
   else if (g_InputState.dwKeyPress & kKeyMenu)
   {
      return 0;
   }
   else if (!gpGlobals->fInBattle && (g_InputState.dwKeyPress & kKeyInspect))
   {
      g_eInvCategory = (INVENTORYCATEGORY)((g_eInvCategory + 1) % kInvCatCount);
      PAL_ItemRebuildFilteredList();
      gpGlobals->iCurInvMenuItem = 0;
      item_delta = 0;
   }
   else
   {
      item_delta = 0;
   }

   //
   // Make sure the current menu item index is in bound
   //
   if (g_iNumInventory <= 0)
   {
      gpGlobals->iCurInvMenuItem = 0;
   }
   else if (gpGlobals->iCurInvMenuItem + item_delta < 0)
      gpGlobals->iCurInvMenuItem = 0;
   else if (gpGlobals->iCurInvMenuItem + item_delta >= g_iNumInventory)
      gpGlobals->iCurInvMenuItem = g_iNumInventory-1;
   else
      gpGlobals->iCurInvMenuItem += item_delta;

   //
   // Redraw the box
   //
   PAL_CreateBoxWithShadow(PAL_XY(2, 0), iLinesPerPage - 1, 17, 1, FALSE, 0);

   //
   // Draw the texts in the current page
   //
   i = gpGlobals->iCurInvMenuItem / iItemsPerLine * iItemsPerLine - iItemsPerLine * iPageLineOffset;
   if (i < 0)
   {
      i = 0;
   }

   const int xBase = 0, yBase = 140;

   for (j = 0; j < iLinesPerPage; j++)
   {
      for (k = 0; k < iItemsPerLine; k++)
      {
         INVENTORY *pEntry = PAL_ItemMenuGetEntry(i);
         wObject = (pEntry != NULL) ? pEntry->wItem : 0;
         bColor = MENUITEM_COLOR;

         if (i >= g_iNumInventory || wObject == 0)
         {
            //
            // End of the list reached
            //
            j = iLinesPerPage;
            break;
         }

         if (i == gpGlobals->iCurInvMenuItem)
         {
            if (!(gpGlobals->g.rgObject[wObject].item.wFlags & g_wItemFlags) ||
               (SHORT)pEntry->nAmount <= (SHORT)pEntry->nAmountInUse)
            {
               //
               // This item is not selectable
               //
               bColor = MENUITEM_COLOR_SELECTED_INACTIVE;
            }
            else
            {
               //
               // This item is selectable
               //
               if (pEntry->nAmount == 0)
               {
                  bColor = MENUITEM_COLOR_EQUIPPEDITEM;
               }
               else
               {
                  bColor = MENUITEM_COLOR_SELECTED;
               }
            }
         }
         else if (!(gpGlobals->g.rgObject[wObject].item.wFlags & g_wItemFlags) ||
            (SHORT)pEntry->nAmount <= (SHORT)pEntry->nAmountInUse)
         {
            //
            // This item is not selectable
            //
            bColor = MENUITEM_COLOR_INACTIVE;
         }
         else if (pEntry->nAmount == 0)
         {
            bColor = MENUITEM_COLOR_EQUIPPEDITEM;
         }

         //
         // Draw the text
         //
         PAL_DrawText(PAL_GetWord(wObject), PAL_XY(15 + k * iItemTextWidth, 12 + j * 18), bColor, TRUE, FALSE, FALSE);

         if (i == gpGlobals->iCurInvMenuItem)
         {
            cursorPos = PAL_XY(15 + iCursorXOffset + k * iItemTextWidth, 22 + j * 18);

            //
            // Draw the picture of current selected item
            //
            PAL_RLEBlitToSurfaceWithShadow(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen,
               PAL_XY(xBase + 5, yBase + 5 - iPictureYOffset), TRUE);
            PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen,
               PAL_XY(xBase, yBase - iPictureYOffset));

            if (PAL_SkillLoadItemBitmap(wObject, bufImage, sizeof(bufImage)) > 0)
            {
               PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY(xBase + 8, yBase + 7 - iPictureYOffset));
            }
         }

         //
         // Draw the amount of this item
         //
         if ((SHORT)pEntry->nAmount - (SHORT)pEntry->nAmountInUse > 1)
         {
            PAL_DrawNumber(pEntry->nAmount - pEntry->nAmountInUse,
               2, PAL_XY(15 + iAmountXOffset + k * iItemTextWidth, 17 + j * 18), kNumColorCyan, kNumAlignRight);
         }

         i++;
      }
   }

   //
   // Draw the cursor on the current selected item
   //
   if (g_iNumInventory > 0)
   {
      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR), gpScreen, cursorPos);
   }
   else if (!gpGlobals->fInBattle)
   {
      PAL_DrawText(L"（此分类暂无物品，按Tab切换）", PAL_XY(36, 54), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
   }

   if (!gpGlobals->fInBattle)
   {
      INT c;
      PAL_DrawText(L"Tab:", PAL_XY(75, 132), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
      for (c = 0; c < kInvCatCount; c++)
      {
         BYTE bCatColor = ((INVENTORYCATEGORY)c == g_eInvCategory)
            ? MENUITEM_COLOR_CONFIRMED
            : MENUITEM_COLOR_INACTIVE;
         PAL_DrawText(PAL_ItemGetCategoryName((INVENTORYCATEGORY)c),
            PAL_XY(110 + c * 40, 132), bCatColor, TRUE, FALSE, FALSE);
      }
   }

   {
      INVENTORY *pCur = PAL_ItemMenuGetEntry(gpGlobals->iCurInvMenuItem);
      wObject = (pCur != NULL) ? pCur->wItem : 0;
   }

   //
   // Draw the description of the selected item
   //
   {
      BOOL fDrewCustomDesc = FALSE;

      if (!g_fNoDesc && PAL_SkillRedesignEnabled() && wObject != 0)
      {
         const WCHAR *d = PAL_EquipGetDesc(wObject);
         if (d == NULL)
         {
            d = PAL_ItemGetDesc(wObject);
         }
         if (d != NULL)
         {
            WCHAR szDesc[512], *next;
            k = 150 - gConfig.ScreenLayout.ExtraItemDescLines * 16;
            wcsncpy(szDesc, d, 511);
            szDesc[511] = L'\0';
            d = szDesc;

            while (TRUE)
            {
               next = wcschr(d, '*');
               if (next != NULL)
               {
                  *next++ = '\0';
               }

               PAL_DrawText(d, PAL_XY(75, k), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
               k += 16;

               if (next == NULL)
               {
                  break;
               }

               d = next;
            }
            fDrewCustomDesc = TRUE;
         }
      }

      if (!fDrewCustomDesc && !gConfig.fIsWIN95)
      {
         if (!g_fNoDesc && gpGlobals->lpObjectDesc != NULL)
         {
            WCHAR szDesc[512], *next;
            const WCHAR *d = PAL_GetObjectDesc(gpGlobals->lpObjectDesc, wObject);

            if (d != NULL)
            {
               k = 150 - gConfig.ScreenLayout.ExtraItemDescLines * 16;
               wcscpy(szDesc, d);
               d = szDesc;

               while (TRUE)
               {
                  next = wcschr(d, '*');
                  if (next != NULL)
                  {
                     *next++ = '\0';
                  }

                  PAL_DrawText(d, PAL_XY(75, k), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
                  k += 16;

                  if (next == NULL)
                  {
                     break;
                  }

                  d = next;
               }
            }
         }
      }
      else if (!fDrewCustomDesc)
      {
         if (!g_fNoDesc)
         {
            wScript = gpGlobals->g.rgObject[wObject].item.wScriptDesc;
            line = 0;
            while (wScript && gpGlobals->g.lprgScriptEntry[wScript].wOperation != 0)
            {
               if (gpGlobals->g.lprgScriptEntry[wScript].wOperation == 0xFFFF)
               {
                  int line_incr = (gpGlobals->g.lprgScriptEntry[wScript].rgwOperand[1] != 1) ? 1 : 0;
                  wScript = PAL_RunAutoScript(wScript, PAL_ITEM_DESC_BOTTOM | line);
                  line += line_incr;
               }
               else
               {
                  wScript = PAL_RunAutoScript(wScript, 0);
               }
            }
         }
      }
   }

   if (!g_fNoDesc && (g_wItemFlags & kItemFlagEquipable) && wObject != 0 &&
       (gpGlobals->g.rgObject[wObject].item.wFlags & kItemFlagEquipable))
   {
      WCHAR szEquipHint[48];
      INT iP, iFound = 0;
      wcscpy(szEquipHint, L"可装:");
      for (iP = 0; iP <= gpGlobals->wMaxPartyMemberIndex && iP < MAX_PLAYERS_IN_PARTY; iP++)
      {
         WORD wR = gpGlobals->rgParty[iP].wPlayerRole;
         if (PAL_SkillCanRoleEquipItem(wObject, wR))
         {
            static const LPCWSTR c_rgszChar[5] = { L"逍", L"灵", L"月", L"巫", L"奴" };
            if (iFound > 0) wcscat(szEquipHint, L" ");
            wcscat(szEquipHint, (wR < 5) ? c_rgszChar[wR] : L"?");
            iFound++;
         }
      }
      if (iFound == 0)
      {
         wcscpy(szEquipHint, L"当前不可装备");
      }
      PAL_DrawText(szEquipHint, PAL_XY(204, 182),
         (iFound > 0) ? 0x5F : MENUITEM_COLOR_INACTIVE, TRUE, FALSE, FALSE);
   }

   if (g_InputState.dwKeyPress & kKeySearch)
   {
      INVENTORY *pCur = PAL_ItemMenuGetEntry(gpGlobals->iCurInvMenuItem);
      if (pCur != NULL && wObject != 0 &&
         (gpGlobals->g.rgObject[wObject].item.wFlags & g_wItemFlags) &&
         (SHORT)pCur->nAmount > (SHORT)pCur->nAmountInUse)
      {
         if (pCur->nAmount > 0)
         {
            j = (gpGlobals->iCurInvMenuItem < iItemsPerLine * iPageLineOffset) ? (gpGlobals->iCurInvMenuItem / iItemsPerLine) : iPageLineOffset;
            k = gpGlobals->iCurInvMenuItem % iItemsPerLine;

            PAL_DrawText(PAL_GetWord(wObject), PAL_XY(15 + k * iItemTextWidth, 12 + j * 18), MENUITEM_COLOR_CONFIRMED, FALSE, FALSE, FALSE);

            //
            // Draw the cursor on the current selected item
            //
            PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR), gpScreen, cursorPos);
         }

         return wObject;
      }
   }

   return 0xFFFF;
}

VOID
PAL_ItemSelectMenuInit(
   WORD                      wItemFlags
)
/*++
  Purpose:

    Initialize the item selection menu.

  Parameters:

    [IN]  wItemFlags - flags for usable item.

  Return value:

    None.

--*/
{
   int           i, j;
   WORD          w;

   g_wItemFlags = wItemFlags;
   if (gpGlobals != NULL && gpGlobals->fInBattle)
   {
      g_eInvCategory = kInvCatAll;
   }
   else if (wItemFlags == kItemFlagEquipable)
   {
      g_eInvCategory = kInvCatEquip;
   }
   else
   {
      g_eInvCategory = kInvCatAll;
   }

   //
   // Compress the inventory
   //
   PAL_CompressInventory();

   //
   // Also add usable equipped items to the list before building filtered view
   //
   if ((wItemFlags & kItemFlagUsable) && !gpGlobals->fInBattle)
   {
      int iRawTail = 0;
      while (iRawTail < MAX_INVENTORY && gpGlobals->rgInventory[iRawTail].wItem != 0)
      {
         iRawTail++;
      }
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         w = gpGlobals->rgParty[i].wPlayerRole;

         for (j = 0; j < MAX_PLAYER_EQUIPMENTS; j++)
         {
            if (gpGlobals->g.rgObject[gpGlobals->g.PlayerRoles.rgwEquipment[j][w]].item.wFlags & kItemFlagUsable)
            {
               if (iRawTail < MAX_INVENTORY)
               {
                  gpGlobals->rgInventory[iRawTail].wItem = gpGlobals->g.PlayerRoles.rgwEquipment[j][w];
                  gpGlobals->rgInventory[iRawTail].nAmount = 0;
                  gpGlobals->rgInventory[iRawTail].nAmountInUse = (WORD)-1;
                  iRawTail++;
               }
            }
         }
      }
   }

   PAL_ItemRebuildFilteredList();
}

WORD
PAL_ItemSelectMenu(
   LPITEMCHANGED_CALLBACK    lpfnMenuItemChanged,
   WORD                      wItemFlags
)
/*++
  Purpose:

    Show the item selection menu.

  Parameters:

    [IN]  lpfnMenuItemChanged - Callback function which is called when user
                                changed the current menu item.

    [IN]  wItemFlags - flags for usable item.

  Return value:

    The object ID of the selected item. 0 if cancelled.

--*/
{
   int              iPrevIndex;
   WORD             wPrevItem;
   WORD             w;
   DWORD            dwTime;

   PAL_ItemSelectMenuInit(wItemFlags);
   iPrevIndex = gpGlobals->iCurInvMenuItem;
   {
      INVENTORY *pCur = PAL_ItemMenuGetEntry(gpGlobals->iCurInvMenuItem);
      wPrevItem = (pCur != NULL) ? pCur->wItem : 0;
   }

   PAL_ClearKeyState();

   if (lpfnMenuItemChanged != NULL)
   {
      g_fNoDesc = TRUE;
      (*lpfnMenuItemChanged)(wPrevItem);
   }

   dwTime = SDL_GetTicks();

   while (TRUE)
   {
      if (lpfnMenuItemChanged == NULL)
      {
         PAL_MakeScene();
      }

      w = PAL_ItemSelectMenuUpdate();
      VIDEO_UpdateScreen(NULL);

      PAL_ClearKeyState();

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

      if (w != 0xFFFF)
      {
         g_fNoDesc = FALSE;
         return w;
      }

      {
         INVENTORY *pCur = PAL_ItemMenuGetEntry(gpGlobals->iCurInvMenuItem);
         WORD wCurItem = (pCur != NULL) ? pCur->wItem : 0;
         if (iPrevIndex != gpGlobals->iCurInvMenuItem || wPrevItem != wCurItem)
         {
            if (lpfnMenuItemChanged != NULL)
            {
               (*lpfnMenuItemChanged)(wCurItem);
            }
            iPrevIndex = gpGlobals->iCurInvMenuItem;
            wPrevItem = wCurItem;
         }
      }
   }

   assert(FALSE);
   return 0; // should not really reach here
}
