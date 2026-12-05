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



static WORD GetSavedTimes(int iSaveSlot)
{
	FILE *fp = UTIL_OpenFileAtPath(gConfig.pszSavePath, PAL_va(0, "%d.rpg", iSaveSlot));
	WORD wSavedTimes = 0;
	if (fp != NULL)
	{
		if (fread(&wSavedTimes, sizeof(WORD), 1, fp) == 1)
			wSavedTimes = SDL_SwapLE16(wSavedTimes);
		else
			wSavedTimes = 0;
		fclose(fp);
	}
	return wSavedTimes;
}

WORD
PAL_GetLatestSaveSlot(
   VOID
)
/*++
  Purpose:

    Find the most recently saved slot (1-5), or 0 if no valid save exists.

  Parameters:

    None.

  Return value:

    Save slot number (1-5) with the highest saved-times count, or 0 if none.

--*/
{
   WORD wBestSlot = 0;
   WORD wBestSavedTimes = 0;
   int i;

   for (i = 1; i <= 5; i++)
   {
      FILE *fp = UTIL_OpenFileAtPath(gConfig.pszSavePath, PAL_va(0, "%d.rpg", i));
      if (fp != NULL)
      {
         WORD wSavedTimes = 0;
         BOOL fValid = (fread(&wSavedTimes, sizeof(WORD), 1, fp) == 1);
         fclose(fp);
         if (fValid)
         {
            wSavedTimes = SDL_SwapLE16(wSavedTimes);
            if (wBestSlot == 0 || wSavedTimes > wBestSavedTimes)
            {
               wBestSlot = (WORD)i;
               wBestSavedTimes = wSavedTimes;
            }
         }
      }
   }

   return wBestSlot;
}

VOID
PAL_DrawOpeningMenuBackground(
   VOID
)
/*++
  Purpose:

    Draw the background of the main menu.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   LPBYTE        buf;

   buf = (LPBYTE)malloc(320 * 200);
   if (buf == NULL)
   {
      return;
   }

   //
   // Read the picture from fbp.mkf.
   //
   PAL_MKFDecompressChunk(buf, 320 * 200, MAINMENU_BACKGROUND_FBPNUM, gpGlobals->f.fpFBP);

   //
   // ...and blit it to the screen buffer.
   //
   PAL_FBPBlitToSurface(buf, gpScreen);
   VIDEO_UpdateScreen(NULL);

   free(buf);
}

INT
PAL_OpeningMenu(
   VOID
)
/*++
  Purpose:

    Show the opening menu.

  Parameters:

    None.

  Return value:

    Which saved slot to load from (1-5). 0 to start a new game.

--*/
{
   WORD          wItemSelected;
   WORD          wDefaultSaveSlot = PAL_GetLatestSaveSlot();
   WORD          wDefaultItem     = (wDefaultSaveSlot != 0) ? 1 : 0;
   INT           w[2] = { PAL_WordWidth(MAINMENU_LABEL_NEWGAME), PAL_WordWidth(MAINMENU_LABEL_LOADGAME) };

   MENUITEM      rgMainMenuItem[2] = {
      // value   label                     enabled   position
      {  0,      MAINMENU_LABEL_NEWGAME,   TRUE,     PAL_XY(125 - (w[0] > 4 ? (w[0] - 4) * 8 : 0), 95)  },
      {  1,      MAINMENU_LABEL_LOADGAME,  TRUE,     PAL_XY(125 - (w[1] > 4 ? (w[1] - 4) * 8 : 0), 112) }
   };

   //
   // Play the background music
   //
   AUDIO_PlayMusic(RIX_NUM_OPENINGMENU, TRUE, 1);

   //
   // Draw the background
   //
   PAL_DrawOpeningMenuBackground();
   PAL_FadeIn(0, FALSE, 1);

   while (TRUE)
   {
      //
      // Activate the menu
      //
      wItemSelected = PAL_ReadMenu(NULL, rgMainMenuItem, 2, wDefaultItem, MENUITEM_COLOR);

      if (wItemSelected == 0 || wItemSelected == MENUITEM_VALUE_CANCELLED)
      {
         //
         // Start a new game
         //
         wItemSelected = 0;
         break;
      }
      else
      {
         //
         // Load game
         //
         VIDEO_BackupScreen(gpScreen);
         wItemSelected = PAL_SaveSlotMenu(wDefaultSaveSlot != 0 ? wDefaultSaveSlot : 1);
         VIDEO_RestoreScreen(gpScreen);
         VIDEO_UpdateScreen(NULL);
         if (wItemSelected != MENUITEM_VALUE_CANCELLED)
         {
            break;
         }
         wDefaultItem = (wDefaultSaveSlot != 0) ? 1 : 0;
      }
   }

   //
   // Fade out the screen and the music
   //
   AUDIO_PlayMusic(0, FALSE, 1);
   PAL_FadeOut(1);

   if (wItemSelected == 0 && !gConfig.fSkipIntro)
   {
      PAL_PlayAVI("3.avi");
   }

   return (INT)wItemSelected;
}

INT
PAL_SaveSlotMenu(
   WORD        wDefaultSlot
)
/*++
  Purpose:

    Show the load game menu.

  Parameters:

    [IN]  wDefaultSlot - default save slot number (1-5).

  Return value:

    Which saved slot to load from (1-5). MENUITEM_VALUE_CANCELLED if cancelled.

--*/
{
   LPBOX           rgpBox[5];
   int             i, w = PAL_WordMaxWidth(LOADMENU_LABEL_SLOT_FIRST, 5);
   int             dx = (w > 4) ? (w - 4) * 16 : 0;
   WORD            wItemSelected;

   MENUITEM        rgMenuItem[5];

   const SDL_Rect  rect = { 195 - dx, 7, 120 + dx, 190 };

   //
   // Create the boxes and create the menu items
   //
   for (i = 0; i < 5; i++)
   {
      // Fix render problem with shadow
      rgpBox[i] = PAL_CreateSingleLineBox(PAL_XY(195 - dx, 7 + 38 * i), 6 + (w > 4 ? w - 4 : 0), FALSE);

      rgMenuItem[i].wValue = i + 1;
      rgMenuItem[i].fEnabled = TRUE;
      rgMenuItem[i].wNumWord = LOADMENU_LABEL_SLOT_FIRST + i;
	  rgMenuItem[i].pos = PAL_XY(210 - dx, 17 + 38 * i);
   }

   //
   // Draw the numbers of saved times
   //
   for (i = 1; i <= 5; i++)
   {
      //
      // Draw the number
      //
      PAL_DrawNumber((UINT)GetSavedTimes(i), 4, PAL_XY(270, 38 * i - 17),
         kNumColorYellow, kNumAlignRight);
   }

   //
   // Activate the menu
   //
   wItemSelected = PAL_ReadMenu(NULL, rgMenuItem, 5, wDefaultSlot - 1, MENUITEM_COLOR);

   //
   // Delete the boxes
   //
   for (i = 0; i < 5; i++)
   {
      PAL_DeleteBox(rgpBox[i]);
   }

   VIDEO_UpdateScreen(&rect);

   return wItemSelected;
}

static
WORD
PAL_SelectionMenu(
	int   nWords,
	int   nDefault,
	WORD  wItems[]
)
/*++
  Purpose:

    Show a common selection box.

  Parameters:

    [IN]  nWords - number of emnu items.
	[IN]  nDefault - index of default item.
	[IN]  wItems - item word array.

  Return value:

    User-selected index.

--*/
{
	LPBOX           rgpBox[4];
	MENUITEM        rgMenuItem[4];
	int             w[4] = {
		(nWords >= 1 && wItems[0]) ? PAL_WordWidth(wItems[0]) : 1,
		(nWords >= 2 && wItems[1]) ? PAL_WordWidth(wItems[1]) : 1,
		(nWords >= 3 && wItems[2]) ? PAL_WordWidth(wItems[2]) : 1,
		(nWords >= 4 && wItems[3]) ? PAL_WordWidth(wItems[3]) : 1 };
	int             dx[4] = { (w[0] - 1) * 16, (w[1] - 1) * 16, (w[2] - 1) * 16, (w[3] - 1) * 16 }, i;
	PAL_POS         pos[4] = { PAL_XY(145, 110), PAL_XY(220 + dx[0], 110), PAL_XY(145, 160), PAL_XY(220 + dx[2], 160) };
	WORD            wReturnValue;

	const SDL_Rect  rect = { 130, 100, 125 + max(dx[0] + dx[1], dx[2] + dx[3]), 100 };

	for (i = 0; i < nWords; i++)
		if (nWords > i && !wItems[i])
			return MENUITEM_VALUE_CANCELLED;

	//
	// Create menu items
	//
	for (i = 0; i < nWords; i++)
	{
		rgMenuItem[i].fEnabled = TRUE;
		rgMenuItem[i].pos = pos[i];
		rgMenuItem[i].wValue = i;
		rgMenuItem[i].wNumWord = wItems[i];
	}

	//
	// Create the boxes
	//
	dx[1] = dx[0]; dx[3] = dx[2]; dx[0] = dx[2] = 0;
	for (i = 0; i < nWords; i++)
	{
		rgpBox[i] = PAL_CreateSingleLineBox(PAL_XY(130 + 75 * (i % 2) + dx[i], 100 + 50 * (i / 2)), w[i] + 1, TRUE);
	}

	//
	// Activate the menu
	//
	wReturnValue = PAL_ReadMenu(NULL, rgMenuItem, nWords, nDefault, MENUITEM_COLOR);

	//
	// Delete the boxes
	//
	for (i = 0; i < nWords; i++)
	{
		PAL_DeleteBox(rgpBox[i]);
	}

	VIDEO_UpdateScreen(&rect);

	return wReturnValue;
}

WORD
PAL_TripleMenu(
   WORD  wThirdWord
)
/*++
  Purpose:

    Show a triple-selection box.

  Parameters:

    None.

  Return value:

    User-selected index.

--*/
{
   WORD wItems[3] = { CONFIRMMENU_LABEL_NO, CONFIRMMENU_LABEL_YES, wThirdWord };
   return PAL_SelectionMenu(3, 0, wItems);
}

BOOL
PAL_ConfirmMenu(
   VOID
)
/*++
  Purpose:

    Show a "Yes or No?" confirm box.

  Parameters:

    None.

  Return value:

    TRUE if user selected Yes, FALSE if selected No.

--*/
{
   WORD wItems[2] = { CONFIRMMENU_LABEL_NO, CONFIRMMENU_LABEL_YES };
   WORD wReturnValue = PAL_SelectionMenu(2, 0, wItems);

   return (wReturnValue == MENUITEM_VALUE_CANCELLED || wReturnValue == 0) ? FALSE : TRUE;
}

BOOL
PAL_SwitchMenu(
   BOOL      fEnabled
)
/*++
  Purpose:

    Show a "Enable/Disable" selection box.

  Parameters:

    [IN]  fEnabled - whether the option is originally enabled or not.

  Return value:

    TRUE if user selected "Enable", FALSE if selected "Disable".

--*/
{
   WORD wItems[2] = { SWITCHMENU_LABEL_DISABLE, SWITCHMENU_LABEL_ENABLE };
   WORD wReturnValue = PAL_SelectionMenu(2, fEnabled ? 1 : 0, wItems);
   return (wReturnValue == MENUITEM_VALUE_CANCELLED) ? fEnabled : ((wReturnValue == 0) ? FALSE : TRUE);
}

static VOID
PAL_ApplyVolumeSetting(
   BOOL      fIsMusic,
   INT       iVolume,
   BOOL      fPrevMusicEnabled
)
{
   if (fIsMusic)
   {
      AUDIO_SetMusicVolume(iVolume);
      if (gConfig.eMIDISynth == SYNTH_NATIVE && gConfig.eMusicType == MUSIC_MIDI &&
          AUDIO_MusicEnabled() != fPrevMusicEnabled)
      {
         AUDIO_PlayMusic(AUDIO_MusicEnabled() ? gpGlobals->wNumMusic : 0, AUDIO_MusicEnabled(), 0);
      }
   }
   else
   {
      AUDIO_SetSoundVolume(iVolume);
   }
}

static VOID
PAL_VolumeMenu(
   WORD      wTitleWord,
   BOOL      fIsMusic
)
/*++
  Purpose:

    Show an interactive volume slider box (0% - 100%) for music or sound effects.

  Parameters:

    [IN]  wTitleWord - Word ID for the title (Music or Sound).
    [IN]  fIsMusic   - TRUE to adjust music volume, FALSE to adjust sound volume.

  Return value:

    None.

--*/
{
   LPBOX           lpBox;
   SDL_Surface    *lpCleanBox;
   SDL_Rect        boxRect;
   INT             iOrigVolume = fIsMusic ? AUDIO_GetMusicVolume() : AUDIO_GetSoundVolume();
   INT             iVolume = iOrigVolume;
   BOOL            fDirty = TRUE;
   BOOL            fSaved = FALSE;
   PALDIRECTION    eHoldDir = kDirUnknown;
   DWORD           dwHoldNextTick = 0;

   lpBox = PAL_CreateBox(PAL_XY(131, 92), 2, 8, 0, TRUE);
   if (lpBox == NULL)
   {
      return;
   }

   if (lpBox->lpSavedArea != NULL)
   {
      boxRect.x = PAL_X(lpBox->pos);
      boxRect.y = PAL_Y(lpBox->pos);
      boxRect.w = lpBox->lpSavedArea->w;
      boxRect.h = lpBox->lpSavedArea->h;
   }
   else
   {
      boxRect.x = PAL_X(lpBox->pos);
      boxRect.y = PAL_Y(lpBox->pos);
      boxRect.w = lpBox->wHeight;
      boxRect.h = lpBox->wWidth;
   }

   lpCleanBox = VIDEO_DuplicateSurface(gpScreen, &boxRect);

   g_bRenderPaused = FALSE;
   PAL_ClearKeyState();

   while (TRUE)
   {
      INT iNewVolume = iVolume;
      DWORD dwNow = SDL_GetTicks();

      if (fDirty)
      {
         WCHAR szValue[16];
         SDL_Rect barFrame = { 146, 128, 124, 12 };
         SDL_Rect barTrack = { 147, 129, 122, 10 };
         SDL_Rect barFill  = { 148, 130, 0, 8 };
         int k;

         g_bRenderPaused = TRUE;
         if (lpCleanBox != NULL)
         {
            VIDEO_Blit(lpCleanBox, NULL, gpScreen, &boxRect);
         }

         PAL_DrawText(PAL_GetWord(wTitleWord), PAL_XY(145, 104), MENUITEM_COLOR_SELECTED, TRUE, FALSE, FALSE);

         PAL_swprintf(szValue, sizeof(szValue) / sizeof(WCHAR), L"%3d%%", iVolume);
         PAL_DrawText(szValue, PAL_XY(238, 104),
            iVolume > 0 ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR_INACTIVE,
            TRUE, FALSE, FALSE);

         VIDEO_FillRect(gpScreen, &barFrame, 0xBD);
         VIDEO_FillRect(gpScreen, &barTrack, 0x00);

         barFill.w = (iVolume * 120) / PAL_MAX_VOLUME;
         if (barFill.w > 0)
         {
            VIDEO_FillRect(gpScreen, &barFill, 0x2C);
         }

         for (k = 1; k < 10; k++)
         {
            SDL_Rect tickRect = { 148 + k * 12, 130, 1, 8 };
            VIDEO_FillRect(gpScreen, &tickRect, 0x00);
         }

         g_bRenderPaused = FALSE;
         VIDEO_UpdateScreen(&boxRect);
         fDirty = FALSE;
      }

      PAL_ProcessEvent();

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         // Cancel and restore original volume
         if (iVolume != iOrigVolume)
         {
            PAL_ApplyVolumeSetting(fIsMusic, iOrigVolume, AUDIO_MusicEnabled());
         }
         break;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         fSaved = TRUE;
         break;
      }

      if (g_InputState.dwKeyPress & (kKeyLeft | kKeyDown))
      {
         iNewVolume -= 5;
         eHoldDir = g_InputState.dir;
         dwHoldNextTick = dwNow + 300;
      }
      else if (g_InputState.dwKeyPress & (kKeyRight | kKeyUp))
      {
         iNewVolume += 5;
         eHoldDir = g_InputState.dir;
         dwHoldNextTick = dwNow + 300;
      }
      else if (g_InputState.dwKeyPress & kKeyPgDn)
      {
         iNewVolume -= 20;
      }
      else if (g_InputState.dwKeyPress & kKeyPgUp)
      {
         iNewVolume += 20;
      }
      else if (g_InputState.dwKeyPress & kKeyHome)
      {
         iNewVolume = 0;
      }
      else if (g_InputState.dwKeyPress & kKeyEnd)
      {
         iNewVolume = PAL_MAX_VOLUME;
      }
      else if (g_InputState.dir != kDirUnknown && g_InputState.dir == eHoldDir && dwNow >= dwHoldNextTick)
      {
         if (eHoldDir == kDirWest || eHoldDir == kDirSouth)
         {
            iNewVolume -= 5;
         }
         else if (eHoldDir == kDirEast || eHoldDir == kDirNorth)
         {
            iNewVolume += 5;
         }
         dwHoldNextTick = dwNow + 70;
      }
      else if (g_InputState.dir == kDirUnknown)
      {
         eHoldDir = kDirUnknown;
      }

      PAL_ClearKeyState();

      if (iNewVolume < 0)
         iNewVolume = 0;
      else if (iNewVolume > PAL_MAX_VOLUME)
         iNewVolume = PAL_MAX_VOLUME;

      if (iNewVolume != iVolume)
      {
         BOOL fPrevMusicEnabled = AUDIO_MusicEnabled();
         iVolume = iNewVolume;
         PAL_ApplyVolumeSetting(fIsMusic, iVolume, fPrevMusicEnabled);
         if (!fIsMusic && iVolume > 0)
         {
            AUDIO_PlaySound(78);
         }
         fDirty = TRUE;
      }

      SDL_Delay(15);
   }

   g_bRenderPaused = FALSE;
   PAL_ClearKeyState();

   if (fSaved && iVolume != iOrigVolume)
   {
      PAL_SaveConfig();
   }

   if (lpCleanBox != NULL)
   {
      VIDEO_FreeSurface(lpCleanBox);
   }

   PAL_DeleteBox(lpBox);
   VIDEO_UpdateScreen(&boxRect);
}

#ifndef PAL_CLASSIC

static VOID
PAL_BattleSpeedMenu(
   VOID
)
/*++
  Purpose:

    Show the Battle Speed selection box.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   LPBOX           lpBox;
   WORD            wReturnValue;
   const SDL_Rect  rect = {131, 100, 165, 50};

   MENUITEM        rgMenuItem[5] = {
      { 1,   BATTLESPEEDMENU_LABEL_1,       TRUE,   PAL_XY(145, 110) },
      { 2,   BATTLESPEEDMENU_LABEL_2,       TRUE,   PAL_XY(170, 110) },
      { 3,   BATTLESPEEDMENU_LABEL_3,       TRUE,   PAL_XY(195, 110) },
      { 4,   BATTLESPEEDMENU_LABEL_4,       TRUE,   PAL_XY(220, 110) },
      { 5,   BATTLESPEEDMENU_LABEL_5,       TRUE,   PAL_XY(245, 110) },
   };

   //
   // Create the boxes
   //
   lpBox = PAL_CreateSingleLineBox(PAL_XY(131, 100), 8, TRUE);

   //
   // Activate the menu
   //
   wReturnValue = PAL_ReadMenu(NULL, rgMenuItem, 5, gpGlobals->bBattleSpeed - 1,
      MENUITEM_COLOR);

   //
   // Delete the boxes
   //
   PAL_DeleteBox(lpBox);

   VIDEO_UpdateScreen(&rect);

   if (wReturnValue != MENUITEM_VALUE_CANCELLED)
   {
      gpGlobals->bBattleSpeed = wReturnValue;
   }
}

#endif

LPBOX
PAL_ShowCash(
   DWORD      dwCash
)
/*++
  Purpose:

    Show the cash amount at the top left corner of the screen.

  Parameters:

    [IN]  dwCash - amount of cash.

  Return value:

    pointer to the saved screen part.

--*/
{
   LPBOX     lpBox;

   //
   // Create the box.
   //
   lpBox = PAL_CreateSingleLineBox(PAL_XY(0, 0), 5, TRUE);
   if (lpBox == NULL)
   {
      return NULL;
   }

   //
   // Draw the text label.
   //
   PAL_DrawText(PAL_GetWord(CASH_LABEL), PAL_XY(10, 10), 0, FALSE, FALSE, FALSE);

   //
   // Draw the cash amount.
   //
   PAL_DrawNumber(dwCash, 6, PAL_XY(49, 14), kNumColorYellow, kNumAlignRight);

   return lpBox;
}

VOID
PAL_ShowControlsHelpMenu(
   VOID
)
/*++
  Purpose:

    Show the 3-page controls & shortcuts help overlay (accessible from System menu or F1).

  Parameters:

    None.

  Return value:

    None.

--*/
{
   static const struct
   {
      LPCWSTR szTitle;
      LPCWSTR rgszLines[8];
   } c_rgPages[3] = {
      {
         L"操作说明 (1/3) 大地图与探索",
         {
            L"方向键       移动人物",
            L"Enter/Space  确认 / 调查 / 对话",
            L"LCtrl        确认 / 调查 / 对话",
            L"Esc/Alt/Ins  系统菜单 / 取消返回",
            L"E / W        使用物品栏 / 装备栏",
            L"F / S        仙术栏 / 角色状态",
            L"M            开关小地图",
            L"Q            退出游戏确认"
         }
      },
      {
         L"操作说明 (2/3) 战斗操作",
         {
            L"R            重复上回合全员行动",
            L"F            全员一键智能施法(单回合)",
            L"A            开关持续智能自动战斗",
            L"D / Q        防御 / 逃跑",
            L"E / W        使用物品 / 投掷暗器",
            L"S            查看角色状态",
            L"Tab          切换查看敌人情报与弱点",
            L"H            开关战斗详情 HUD"
         }
      },
      {
         L"操作说明 (3/3) 通用、列表与系统",
         {
            L"LShift(按住) 对话/演出/战斗快进",
            L"PgUp / PgDn  列表上下翻页",
            L"Home / End   列表跳至首尾",
            L"F1           开关操作说明页",
            L"P            保存游戏截图",
            L"Alt+Enter    切换全屏 / 窗口",
            L"状态栏 W     切换副手/拔剑守势",
            L"物品/仙术Tab 切换分类筛选标签"
         }
      }
   };

   INT iPage = 0;
   BOOL fDirty = TRUE;
   BOOL fPrevRenderPaused = g_bRenderPaused;

   if (gpScreen == NULL)
   {
      return;
   }

   VIDEO_BackupScreen(gpScreen);
   PAL_ClearKeyState();

   while (TRUE)
   {
      if (fDirty)
      {
         INT i;
         g_bRenderPaused = TRUE;
         VIDEO_RestoreScreen(gpScreen);
         PAL_CreateBoxWithShadow(PAL_XY(4, 4), 10, 17, 0, FALSE, 0);

         PAL_DrawText(c_rgPages[iPage].szTitle, PAL_XY(18, 14),
            MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);

         for (i = 0; i < 8; i++)
         {
            PAL_DrawText(c_rgPages[iPage].rgszLines[i], PAL_XY(18, 36 + i * 16),
               MENUITEM_COLOR, TRUE, FALSE, FALSE);
         }

         PAL_DrawText(L"←/→/Tab 翻页    F1/Esc/Enter 关闭", PAL_XY(18, 172),
            DESCTEXT_COLOR, TRUE, FALSE, FALSE);

         g_bRenderPaused = FALSE;
         VIDEO_UpdateScreen(NULL);
         fDirty = FALSE;
      }

      PAL_ProcessEvent();

      if (g_InputState.dwKeyPress & (kKeyHelp | kKeyMenu | kKeySearch))
      {
         break;
      }
      else if (g_InputState.dwKeyPress & (kKeyRight | kKeyDown | kKeyPgDn | kKeyInspect))
      {
         iPage = (iPage + 1) % 3;
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyUp | kKeyPgUp))
      {
         iPage = (iPage + 2) % 3;
         fDirty = TRUE;
      }

      PAL_ClearKeyState();
      SDL_Delay(15);
   }

   g_bRenderPaused = TRUE;
   VIDEO_RestoreScreen(gpScreen);
   g_bRenderPaused = fPrevRenderPaused;
   VIDEO_UpdateScreen(NULL);
   PAL_ClearKeyState();
}

VOID
PAL_PurpleGourdAlchemyMenu(
   VOID
)
/*++
  Purpose:

    Show the Purple-Gold Gourd 3D alchemy menu (Yao / Du / Gu pools and tiered recipes).

  Parameters:

    None.

  Return value:

    None.

--*/
{
   static const LPCWSTR c_rgszCatTabs[kGourdCatCount] = {
      L"妖灵", L"毒灵", L"蛊灵"
   };
   GOURDCATEGORY eCat = kGourdCatYao;
   INT iCur = 0;
   BOOL fDirty = TRUE;
   BOOL fPrevRenderPaused = g_bRenderPaused;
   WCHAR szToast[64] = L"";
   BYTE bToastColor = 0x5F;
   BYTE bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
   DWORD dwColorChangeTime = 0;

   if (gpScreen == NULL)
   {
      return;
   }

   VIDEO_BackupScreen(gpScreen);
   PAL_ClearKeyState();

   while (TRUE)
   {
      INT nRecipes = PAL_SkillGetGourdRecipeCount(eCat);
      if (iCur < 0) iCur = 0;
      if (nRecipes > 0 && iCur >= nRecipes) iCur = nRecipes - 1;

      if (fDirty)
      {
         INT i, iStart, iVisible = 5;
         const GOURDRECIPE *pSel = (nRecipes > 0) ? PAL_SkillGetGourdRecipe(eCat, iCur) : NULL;
         SDL_Rect rDivTop = { 18, 33, 284, 1 };
         SDL_Rect rDivBot = { 18, 125, 284, 1 };

         g_bRenderPaused = TRUE;
         VIDEO_RestoreScreen(gpScreen);
         PAL_CreateBoxWithShadow(PAL_XY(6, 4), 10, 17, 0, FALSE, 0);

         // Top bar: 3D gourd pools
         for (i = 0; i < kGourdCatCount; i++)
         {
            WCHAR szTab[32];
            INT tx = 20 + i * 96;
            DWORD dwPool = PAL_SkillGetGourdPool((GOURDCATEGORY)i);
            BYTE bCol = ((GOURDCATEGORY)i == eCat) ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR;
            PAL_swprintf(szTab, sizeof(szTab) / sizeof(WCHAR), L"%ls:%u",
               c_rgszCatTabs[i], (unsigned)dwPool);
            PAL_DrawText(szTab, PAL_XY(tx, 14), bCol, TRUE, FALSE, FALSE);
            if ((GOURDCATEGORY)i == eCat)
            {
               SDL_Rect rUnder = { (Sint16)tx, 30, 82, 2 };
               VIDEO_FillRect(gpScreen, &rUnder, 0x2C);
            }
         }
         VIDEO_FillRect(gpScreen, &rDivTop, 0xBD);

         // Recipe list (5 visible rows)
         iStart = iCur - (iVisible / 2);
         if (iStart < 0) iStart = 0;
         if (iStart > nRecipes - iVisible) iStart = nRecipes - iVisible;
         if (iStart < 0) iStart = 0;

         for (i = 0; i < iVisible && (iStart + i) < nRecipes; i++)
         {
            INT idx = iStart + i;
            const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(eCat, idx);
            BOOL fCan = PAL_SkillCanRefineGourdRecipe(eCat, idx);
            LPCWSTR szName = PAL_GetWord(r->wItemID);
            WCHAR szRow[48], szCost[16];
            BYTE bCol;
            INT ry = 37 + i * 17;

            if (szName == NULL || szName[0] == L'\0')
            {
               szName = r->szFallbackName;
            }
            if (idx == iCur)
            {
               bCol = fCan ? bSelectedColor : MENUITEM_COLOR_SELECTED_INACTIVE;
            }
            else
            {
               bCol = fCan ? MENUITEM_COLOR : MENUITEM_COLOR_INACTIVE;
            }

            PAL_swprintf(szRow, sizeof(szRow) / sizeof(WCHAR), L"[%ls] %ls",
               r->szTierLabel, szName);
            PAL_swprintf(szCost, sizeof(szCost) / sizeof(WCHAR), L"耗:%u",
               (unsigned)r->wCost);

            PAL_DrawText(szRow, PAL_XY(22, ry), bCol, TRUE, FALSE, FALSE);
            PAL_DrawText(szCost, PAL_XY(236, ry),
               fCan ? (idx == iCur ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR) : MENUITEM_COLOR_INACTIVE,
               TRUE, FALSE, FALSE);
         }

         VIDEO_FillRect(gpScreen, &rDivBot, 0xBD);

         // Bottom details: item bitmap, owned count, toast / hint, description
         if (pSel != NULL)
         {
            PAL_LARGE BYTE bufImage[2048];
            INT nOwned = PAL_GetItemAmount(pSel->wItemID);
            WCHAR szMeta[64];
            LPCWSTR szDesc = PAL_ItemGetDesc(pSel->wItemID);

            if (PAL_SkillLoadItemBitmap(pSel->wItemID, bufImage, sizeof(bufImage)) > 0)
            {
               PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY(20, 130));
            }

            if (szToast[0] != L'\0')
            {
               PAL_DrawText(szToast, PAL_XY(76, 130), bToastColor, TRUE, FALSE, FALSE);
            }
            else
            {
               PAL_swprintf(szMeta, sizeof(szMeta) / sizeof(WCHAR),
                  L"持有:%d  ←/→切类  Enter炼化", nOwned);
               PAL_DrawText(szMeta, PAL_XY(76, 130), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
            }

            if (szDesc == NULL && !gConfig.fIsWIN95 && gpGlobals->lpObjectDesc != NULL)
            {
               szDesc = PAL_GetObjectDesc(gpGlobals->lpObjectDesc, pSel->wItemID);
            }
            if (szDesc != NULL)
            {
               WCHAR szBuf[256];
               WCHAR *star;
               wcsncpy(szBuf, szDesc, 255);
               szBuf[255] = L'\0';
               star = wcschr(szBuf, L'*');
               if (star != NULL)
               {
                  *star++ = L'\0';
               }
               PAL_DrawText(szBuf, PAL_XY(76, 148), MENUITEM_COLOR, TRUE, FALSE, FALSE);
               if (star != NULL && star[0] != L'\0')
               {
                  PAL_DrawText(star, PAL_XY(76, 165), MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
               }
            }
         }

         g_bRenderPaused = FALSE;
         VIDEO_UpdateScreen(NULL);
         fDirty = FALSE;
      }

      if (SDL_TICKS_PASSED(SDL_GetTicks(), dwColorChangeTime))
      {
         if ((WORD)bSelectedColor + 1 >=
            (WORD)MENUITEM_COLOR_SELECTED_FIRST + MENUITEM_COLOR_SELECTED_TOTALNUM)
         {
            bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
         }
         else
         {
            bSelectedColor++;
         }
         dwColorChangeTime = SDL_GetTicks() + (600 / MENUITEM_COLOR_SELECTED_TOTALNUM);
         fDirty = TRUE;
      }

      PAL_ProcessEvent();

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         break;
      }
      else if (g_InputState.dwKeyPress & kKeyUp)
      {
         if (nRecipes > 0)
         {
            iCur = (iCur + nRecipes - 1) % nRecipes;
            szToast[0] = L'\0';
            fDirty = TRUE;
         }
      }
      else if (g_InputState.dwKeyPress & kKeyDown)
      {
         if (nRecipes > 0)
         {
            iCur = (iCur + 1) % nRecipes;
            szToast[0] = L'\0';
            fDirty = TRUE;
         }
      }
      else if (g_InputState.dwKeyPress & kKeyHome)
      {
         iCur = 0;
         szToast[0] = L'\0';
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyEnd)
      {
         iCur = (nRecipes > 0) ? (nRecipes - 1) : 0;
         szToast[0] = L'\0';
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyLeft)
      {
         eCat = (GOURDCATEGORY)((eCat + kGourdCatCount - 1) % kGourdCatCount);
         iCur = 0;
         szToast[0] = L'\0';
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & (kKeyRight | kKeyInspect))
      {
         eCat = (GOURDCATEGORY)((eCat + 1) % kGourdCatCount);
         iCur = 0;
         szToast[0] = L'\0';
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         WORD wOut = 0;
         if (PAL_SkillRefineGourdRecipe(eCat, iCur, &wOut))
         {
            const GOURDRECIPE *r = PAL_SkillGetGourdRecipe(eCat, iCur);
            LPCWSTR szName = PAL_GetWord(wOut);
            if ((szName == NULL || szName[0] == L'\0') && r != NULL)
            {
               szName = r->szFallbackName;
            }
            AUDIO_PlaySound(59);
            PAL_swprintf(szToast, sizeof(szToast) / sizeof(WCHAR),
               L"炼化成功！获得 %ls (现有:%d)",
               szName != NULL ? szName : L"物品", PAL_GetItemAmount(wOut));
            bToastColor = 0x5F;
         }
         else
         {
            wcscpy(szToast, L"对应灵葫值不足，无法炼化！");
            bToastColor = 0x17;
         }
         fDirty = TRUE;
      }

      PAL_ClearKeyState();
      SDL_Delay(15);
   }

   g_bRenderPaused = TRUE;
   VIDEO_RestoreScreen(gpScreen);
   g_bRenderPaused = fPrevRenderPaused;
   VIDEO_UpdateScreen(NULL);
   PAL_ClearKeyState();
}

static BOOL
PAL_SystemMenu(
   VOID
)
/*++
  Purpose:

    Show the system menu with direct numeric music/sound volume controls and help entry.

  Parameters:

    None.

  Return value:

    TRUE if user made some operations in the menu, FALSE if user cancelled.

--*/
{
   enum
   {
      kSysActSave = 1,
      kSysActLoad,
      kSysActMusic,
      kSysActSound,
      kSysActHelp,
      kSysActQuit,
      kSysActBattleMode
   };

   struct
   {
      WORD        wAction;
      WORD        wWord;
      LPCWSTR     szCustomLabel;
   } rgItems[] = {
      { kSysActSave,       SYSMENU_LABEL_SAVE,       NULL },
      { kSysActLoad,       SYSMENU_LABEL_LOAD,       NULL },
      { kSysActMusic,      SYSMENU_LABEL_MUSIC,      NULL },
      { kSysActSound,      SYSMENU_LABEL_SOUND,      NULL },
      { kSysActHelp,       0,                        L"操作说明" },
      { kSysActQuit,       SYSMENU_LABEL_QUIT,       NULL },
#if !defined(PAL_CLASSIC)
      { kSysActBattleMode, SYSMENU_LABEL_BATTLEMODE, NULL },
#endif
   };
   const INT nItems = (INT)(sizeof(rgItems) / sizeof(rgItems[0]));

   LPBOX           lpMenuBox;
   SDL_Surface    *lpCleanBox = NULL;
   SDL_Rect        boxRect;
   INT             iCur = gpGlobals->iCurSystemMenuItem;
   BOOL            fDirty = TRUE;
   BOOL            fResult = FALSE;
   BOOL            fVolumeChanged = FALSE;
   PALDIRECTION    eHoldDir = kDirUnknown;
   DWORD           dwHoldNextTick = 0;

   if (iCur < 0 || iCur >= nItems)
   {
      iCur = 0;
      gpGlobals->iCurSystemMenuItem = 0;
   }

   lpMenuBox = PAL_CreateBox(PAL_XY(40, 48), nItems - 1, 8, 0, TRUE);
   if (lpMenuBox == NULL)
   {
      return FALSE;
   }

   boxRect.x = PAL_X(lpMenuBox->pos);
   boxRect.y = PAL_Y(lpMenuBox->pos);
   if (lpMenuBox->lpSavedArea != NULL)
   {
      boxRect.w = lpMenuBox->lpSavedArea->w;
      boxRect.h = lpMenuBox->lpSavedArea->h;
   }
   else
   {
      boxRect.w = 180;
      boxRect.h = 148;
   }

   lpCleanBox = VIDEO_DuplicateSurface(gpScreen, &boxRect);
   PAL_ClearKeyState();

   while (TRUE)
   {
      DWORD dwNow = SDL_GetTicks();
      INT iAct = rgItems[iCur].wAction;
      BOOL fIsVolRow = (iAct == kSysActMusic || iAct == kSysActSound);

      if (fDirty)
      {
         INT i;
         g_bRenderPaused = TRUE;
         if (lpCleanBox != NULL)
         {
            VIDEO_Blit(lpCleanBox, NULL, gpScreen, &boxRect);
         }

         for (i = 0; i < nItems; i++)
         {
            BYTE bColor = (i == iCur) ? MENUITEM_COLOR_SELECTED : MENUITEM_COLOR;
            LPCWSTR szLabel = (rgItems[i].szCustomLabel != NULL)
               ? rgItems[i].szCustomLabel
               : PAL_GetWord(rgItems[i].wWord);
            INT yRow = 60 + i * 18;

            PAL_DrawText(szLabel, PAL_XY(53, yRow), bColor, TRUE, FALSE, FALSE);

            if (rgItems[i].wAction == kSysActMusic || rgItems[i].wAction == kSysActSound)
            {
               INT iVol = (rgItems[i].wAction == kSysActMusic)
                  ? AUDIO_GetMusicVolume()
                  : AUDIO_GetSoundVolume();
               WCHAR szPct[16];
               BYTE bValColor;

               if (i == iCur)
               {
                  PAL_swprintf(szPct, sizeof(szPct) / sizeof(WCHAR), L"<%3d%%>", iVol);
                  bValColor = (iVol > 0) ? MENUITEM_COLOR_SELECTED : MENUITEM_COLOR_INACTIVE;
               }
               else
               {
                  PAL_swprintf(szPct, sizeof(szPct) / sizeof(WCHAR), L" %3d%% ", iVol);
                  bValColor = (iVol > 0) ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR_INACTIVE;
               }
               PAL_DrawText(szPct, PAL_XY(128, yRow), bValColor, TRUE, FALSE, FALSE);
            }
         }

         g_bRenderPaused = FALSE;
         VIDEO_UpdateScreen(&boxRect);
         fDirty = FALSE;
      }

      PAL_ProcessEvent();

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         fResult = FALSE;
         break;
      }
      else if (g_InputState.dwKeyPress & kKeyHelp)
      {
         PAL_ShowControlsHelpMenu();
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyUp)
      {
         iCur = (iCur + nItems - 1) % nItems;
         gpGlobals->iCurSystemMenuItem = iCur;
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyDown)
      {
         iCur = (iCur + 1) % nItems;
         gpGlobals->iCurSystemMenuItem = iCur;
         fDirty = TRUE;
      }
      else if (fIsVolRow && (g_InputState.dwKeyPress & (kKeyLeft | kKeyRight | kKeyPgUp | kKeyPgDn | kKeyHome | kKeyEnd)))
      {
         BOOL fMusic = (iAct == kSysActMusic);
         INT iOrigVol = fMusic ? AUDIO_GetMusicVolume() : AUDIO_GetSoundVolume();
         INT iNewVol = iOrigVol;

         if (g_InputState.dwKeyPress & kKeyLeft)
         {
            iNewVol -= 5;
            eHoldDir = kDirWest;
            dwHoldNextTick = dwNow + 280;
         }
         else if (g_InputState.dwKeyPress & kKeyRight)
         {
            iNewVol += 5;
            eHoldDir = kDirEast;
            dwHoldNextTick = dwNow + 280;
         }
         else if (g_InputState.dwKeyPress & kKeyPgDn)
         {
            iNewVol -= 20;
         }
         else if (g_InputState.dwKeyPress & kKeyPgUp)
         {
            iNewVol += 20;
         }
         else if (g_InputState.dwKeyPress & kKeyHome)
         {
            iNewVol = 0;
         }
         else if (g_InputState.dwKeyPress & kKeyEnd)
         {
            iNewVol = PAL_MAX_VOLUME;
         }

         if (iNewVol < 0) iNewVol = 0;
         if (iNewVol > PAL_MAX_VOLUME) iNewVol = PAL_MAX_VOLUME;
         if (iNewVol != iOrigVol)
         {
            BOOL fPrevMus = AUDIO_MusicEnabled();
            PAL_ApplyVolumeSetting(fMusic, iNewVol, fPrevMus);
            if (!fMusic && iNewVol > 0)
            {
               AUDIO_PlaySound(78);
            }
            fVolumeChanged = TRUE;
            fDirty = TRUE;
         }
      }
      else if (fIsVolRow && (g_InputState.dir == kDirWest || g_InputState.dir == kDirEast) &&
               g_InputState.dir == eHoldDir && dwNow >= dwHoldNextTick)
      {
         BOOL fMusic = (iAct == kSysActMusic);
         INT iOrigVol = fMusic ? AUDIO_GetMusicVolume() : AUDIO_GetSoundVolume();
         INT iNewVol = iOrigVol + ((eHoldDir == kDirEast) ? 5 : -5);
         if (iNewVol < 0) iNewVol = 0;
         if (iNewVol > PAL_MAX_VOLUME) iNewVol = PAL_MAX_VOLUME;
         if (iNewVol != iOrigVol)
         {
            BOOL fPrevMus = AUDIO_MusicEnabled();
            PAL_ApplyVolumeSetting(fMusic, iNewVol, fPrevMus);
            if (!fMusic && iNewVol > 0)
            {
               AUDIO_PlaySound(78);
            }
            fVolumeChanged = TRUE;
            fDirty = TRUE;
         }
         dwHoldNextTick = dwNow + 70;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         INT iSlot;
         switch (iAct)
         {
         case kSysActSave:
            iSlot = PAL_SaveSlotMenu(gpGlobals->bCurrentSaveSlot);
            if (iSlot != MENUITEM_VALUE_CANCELLED)
            {
               WORD wSavedTimes = 0;
               INT k;
               gpGlobals->bCurrentSaveSlot = (BYTE)iSlot;
               for (k = 1; k <= 5; k++)
               {
                  WORD curSavedTimes = GetSavedTimes(k);
                  if (curSavedTimes > wSavedTimes)
                  {
                     wSavedTimes = curSavedTimes;
                  }
               }
               PAL_SaveGame(iSlot, wSavedTimes + 1);
            }
            fResult = TRUE;
            goto sys_exit;

         case kSysActLoad:
            iSlot = PAL_SaveSlotMenu(gpGlobals->bCurrentSaveSlot);
            if (iSlot != MENUITEM_VALUE_CANCELLED)
            {
               AUDIO_PlayMusic(0, FALSE, 1);
               PAL_FadeOut(1);
               PAL_ReloadInNextTick(iSlot);
            }
            fResult = TRUE;
            goto sys_exit;

         case kSysActMusic:
         {
            INT iBefore = AUDIO_GetMusicVolume();
            PAL_VolumeMenu(SYSMENU_LABEL_MUSIC, TRUE);
            if (AUDIO_GetMusicVolume() != iBefore) fVolumeChanged = TRUE;
            fDirty = TRUE;
            break;
         }

         case kSysActSound:
         {
            INT iBefore = AUDIO_GetSoundVolume();
            PAL_VolumeMenu(SYSMENU_LABEL_SOUND, FALSE);
            if (AUDIO_GetSoundVolume() != iBefore) fVolumeChanged = TRUE;
            fDirty = TRUE;
            break;
         }

         case kSysActHelp:
            PAL_ShowControlsHelpMenu();
            fDirty = TRUE;
            break;

         case kSysActQuit:
            PAL_QuitGame();
            fResult = TRUE;
            goto sys_exit;

#if !defined(PAL_CLASSIC)
         case kSysActBattleMode:
            PAL_BattleSpeedMenu();
            fResult = TRUE;
            goto sys_exit;
#endif
         }
      }

      if (g_InputState.dir == kDirUnknown)
      {
         eHoldDir = kDirUnknown;
      }

      PAL_ClearKeyState();
      SDL_Delay(15);
   }

sys_exit:
   if (fVolumeChanged)
   {
      PAL_SaveConfig();
   }

   if (lpCleanBox != NULL)
   {
      VIDEO_FreeSurface(lpCleanBox);
   }

   PAL_DeleteBox(lpMenuBox);
   if (!fResult)
   {
      VIDEO_UpdateScreen(&boxRect);
   }
   PAL_ClearKeyState();
   return fResult;
}

VOID
PAL_InGameMagicMenu(
   VOID
)
/*++
  Purpose:

    Show the magic menu.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   MENUITEM         rgMenuItem[MAX_PLAYERS_IN_PARTY];
   int              i, y;
   static WORD      w;
   WORD             wMagic;

   if (gpGlobals->wMaxPartyMemberIndex == 0)
   {
      w = 0;
      goto start_magicmenu;
   }

   //
   // Draw the player info boxes
   //
   y = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 4 : 45;

   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      PAL_PlayerInfoBox(PAL_XY(y, 165), gpGlobals->rgParty[i].wPlayerRole, 100,
         TIMEMETER_COLOR_DEFAULT, TRUE);
      y += 78;
   }

   y = 75;

   //
   // Generate one menu items for each player in the party
   //
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      assert(i < MAX_PLAYERS_IN_PARTY);

      rgMenuItem[i].wValue = i;
      rgMenuItem[i].wNumWord =
         gpGlobals->g.PlayerRoles.rgwName[gpGlobals->rgParty[i].wPlayerRole];
      rgMenuItem[i].fEnabled =
         (gpGlobals->g.PlayerRoles.rgwHP[gpGlobals->rgParty[i].wPlayerRole] > 0);
      rgMenuItem[i].pos = PAL_XY(48, y);

      y += 18;
   }

   //
   // Draw the box
   //
   PAL_CreateBox(PAL_XY(35, 62), gpGlobals->wMaxPartyMemberIndex, PAL_MenuTextMaxWidth(rgMenuItem, gpGlobals->wMaxPartyMemberIndex + 1) - 1, 0, FALSE);

   w = PAL_ReadMenu(NULL, rgMenuItem, gpGlobals->wMaxPartyMemberIndex + 1, w, MENUITEM_COLOR);

   if (w == MENUITEM_VALUE_CANCELLED)
   {
      return;
   }

start_magicmenu:

   wMagic = 0;

   while (TRUE)
   {
      wMagic = PAL_MagicSelectionMenu(gpGlobals->rgParty[w].wPlayerRole, FALSE, wMagic);
      if (wMagic == 0)
      {
         break;
      }

      VIDEO_BackupScreen(gpScreen);

      if (PAL_SkillRedesignEnabled() && PAL_SkillIsExtObjectID(wMagic))
      {
         SKILLID skillId = PAL_SkillIDFromObjectID(wMagic);
         const SKILLDEF *def = PAL_SkillGetDef(skillId);
         WORD wCasterRole = gpGlobals->rgParty[w].wPlayerRole;
         WORD wCostMP = PAL_SkillGetCostMP(skillId, gpGlobals->g.PlayerRoles.rgwLevel[wCasterRole]);

         if (def != NULL && def->tier == kSkillTierHeal &&
             gpGlobals->g.PlayerRoles.rgwMP[wCasterRole] >= wCostMP)
         {
            WORD wMag = PAL_GetPlayerMagicStrength(wCasterRole);
            WORD wDef = PAL_GetPlayerDefense(wCasterRole);
            WORD wDex = PAL_GetPlayerDexterity(wCasterRole);
            WORD wLuck = PAL_GetPlayerFleeRate(wCasterRole);

            if (def->fApplyToAll)
            {
               for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
               {
                  WORD wTRole = gpGlobals->rgParty[i].wPlayerRole;
                  WORD wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wTRole];
                  WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTRole];
                  SKILLHEALRESULT hr;
                  if (wCurHP == 0) continue;
                  PAL_SkillCalcHealSkill(skillId, wMag, wDef, wDex, wLuck, wCurHP, wMaxHP, -1, &hr);
                  {
                     DWORD dwNewHP = (DWORD)wCurHP + (DWORD)hr.iHealAmount;
                     gpGlobals->g.PlayerRoles.rgwHP[wTRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
                  }
                  if (hr.fCleanse)
                  {
                     PAL_CurePoisonByLevel(wTRole, 3);
                  }
               }
               gpGlobals->g.PlayerRoles.rgwMP[wCasterRole] -= wCostMP;
               AUDIO_PlaySound(59);
            }
            else
            {
               WORD wPlayer = 0;
               SDL_Rect rect;
               while (wPlayer != MENUITEM_VALUE_CANCELLED)
               {
                  int xBase = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 4 : 45;
                  y = xBase;
                  for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
                  {
                     PAL_PlayerInfoBox(PAL_XY(y, 165), gpGlobals->rgParty[i].wPlayerRole, 100,
                        TIMEMETER_COLOR_DEFAULT, TRUE);
                     y += 78;
                  }
                  rect.x = 0; rect.y = 158; rect.w = 320; rect.h = 6;
                  VIDEO_RestoreScreen(gpScreen);
                  PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR_UP),
                     gpScreen, PAL_XY(xBase + 30 + 78 * wPlayer, rect.y));
                  VIDEO_UpdateScreen(&rect);

                  while (TRUE)
                  {
                     PAL_ClearKeyState();
                     PAL_ProcessEvent();
                     if (g_InputState.dwKeyPress & kKeyMenu)
                     {
                        wPlayer = MENUITEM_VALUE_CANCELLED;
                        break;
                     }
                     else if (g_InputState.dwKeyPress & kKeySearch)
                     {
                        WORD wTRole = gpGlobals->rgParty[wPlayer].wPlayerRole;
                        WORD wCurHP = gpGlobals->g.PlayerRoles.rgwHP[wTRole];
                        WORD wMaxHP = gpGlobals->g.PlayerRoles.rgwMaxHP[wTRole];
                        SKILLHEALRESULT hr;
                        PAL_SkillCalcHealSkill(skillId, wMag, wDef, wDex, wLuck, wCurHP, wMaxHP, -1, &hr);
                        if (hr.fRevive && wCurHP == 0)
                        {
                           gpGlobals->g.PlayerRoles.rgwHP[wTRole] = (WORD)((hr.iHealAmount > wMaxHP) ? wMaxHP : hr.iHealAmount);
                           gpGlobals->g.PlayerRoles.rgwMP[wCasterRole] -= wCostMP;
                           AUDIO_PlaySound(59);
                        }
                        else if (!hr.fRevive && wCurHP > 0 && wCurHP < wMaxHP)
                        {
                           DWORD dwNewHP = (DWORD)wCurHP + (DWORD)hr.iHealAmount;
                           gpGlobals->g.PlayerRoles.rgwHP[wTRole] = (WORD)((dwNewHP > wMaxHP) ? wMaxHP : dwNewHP);
                           if (hr.fCleanse) PAL_CurePoisonByLevel(wTRole, 3);
                           gpGlobals->g.PlayerRoles.rgwMP[wCasterRole] -= wCostMP;
                           AUDIO_PlaySound(59);
                        }
                        if (gpGlobals->g.PlayerRoles.rgwMP[wCasterRole] < wCostMP)
                        {
                           wPlayer = MENUITEM_VALUE_CANCELLED;
                        }
                        break;
                     }
                     else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyUp))
                     {
                        if (wPlayer > 0) { wPlayer--; break; }
                     }
                     else if (g_InputState.dwKeyPress & (kKeyRight | kKeyDown))
                     {
                        if (wPlayer < gpGlobals->wMaxPartyMemberIndex) { wPlayer++; break; }
                     }
                     SDL_Delay(1);
                  }
               }
            }
         }
         continue;
      }

      if (gpGlobals->g.rgObject[wMagic].magic.wFlags & kMagicFlagApplyToAll)
      {
         gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse, 0);

         if (g_fScriptSuccess)
         {
            gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess, 0);

            if(g_fScriptSuccess)
               gpGlobals->g.PlayerRoles.rgwMP[gpGlobals->rgParty[w].wPlayerRole] -=
               gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[wMagic].magic.wMagicNumber].wCostMP;
         }

         if (gpGlobals->fNeedToFadeIn)
         {
            PAL_FadeIn(gpGlobals->wNumPalette, gpGlobals->fNightPalette, 1);
            gpGlobals->fNeedToFadeIn = FALSE;
         }
      }
      else
      {
         //
         // Need to select which player to use the magic on.
         //
         WORD       wPlayer = 0;
         SDL_Rect   rect;

         while (wPlayer != MENUITEM_VALUE_CANCELLED)
         {
            int xBase = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 4 : 45;
            //
            // Redraw the player info boxes first
            //
            y = xBase;

            for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
            {
               PAL_PlayerInfoBox(PAL_XY(y, 165), gpGlobals->rgParty[i].wPlayerRole, 100,
                  TIMEMETER_COLOR_DEFAULT, TRUE);
               y += 78;
            }

            //
            // Draw the cursor on the selected item
            //
            rect.x = 0;
            rect.y = 158;
            rect.w = 320;
            rect.h = 6;

            VIDEO_RestoreScreen(gpScreen);

            PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_CURSOR_UP),
               gpScreen, PAL_XY(xBase + 30 + 78 * wPlayer, rect.y));

            VIDEO_UpdateScreen(&rect);

            while (TRUE)
            {
               PAL_ClearKeyState();
               PAL_ProcessEvent();

               if (g_InputState.dwKeyPress & kKeyMenu)
               {
                  wPlayer = MENUITEM_VALUE_CANCELLED;
                  break;
               }
               else if (g_InputState.dwKeyPress & kKeySearch)
               {
                  gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse =
                     PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnUse,
                        gpGlobals->rgParty[wPlayer].wPlayerRole);

                  if (g_fScriptSuccess)
                  {
                     gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess =
                        PAL_RunTriggerScript(gpGlobals->g.rgObject[wMagic].magic.wScriptOnSuccess,
                           gpGlobals->rgParty[wPlayer].wPlayerRole);

                     if (g_fScriptSuccess)
                     {
                        gpGlobals->g.PlayerRoles.rgwMP[gpGlobals->rgParty[w].wPlayerRole] -=
                           gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[wMagic].magic.wMagicNumber].wCostMP;

                        //
                        // Check if we have run out of MP
                        //
                        if (gpGlobals->g.PlayerRoles.rgwMP[gpGlobals->rgParty[w].wPlayerRole] <
                           gpGlobals->g.lprgMagic[gpGlobals->g.rgObject[wMagic].magic.wMagicNumber].wCostMP)
                        {
                           //
                           // Don't go further if run out of MP
                           //
                           wPlayer = MENUITEM_VALUE_CANCELLED;
                        }
                     }
                  }

                  break;
               }
               else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyUp))
               {
                  if (wPlayer > 0)
                  {
                     wPlayer--;
                     break;
                  }
               }
               else if (g_InputState.dwKeyPress & (kKeyRight | kKeyDown))
               {
                  if (wPlayer < gpGlobals->wMaxPartyMemberIndex)
                  {
                     wPlayer++;
                     break;
                  }
               }

               SDL_Delay(1);
            }
         }
      }

      //
      // Redraw the player info boxes
      //
      y = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 4 : 45;

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         PAL_PlayerInfoBox(PAL_XY(y, 165), gpGlobals->rgParty[i].wPlayerRole, 100,
            TIMEMETER_COLOR_DEFAULT, TRUE);
         y += 78;
      }
   }
}

static VOID
PAL_InventoryMenu(
   VOID
)
/*++
  Purpose:

    Show the inventory menu.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   static WORD      w = 0;

   MENUITEM        rgMenuItem[2] =
   {
      // value  label                     enabled   pos
      { 1,      INVMENU_LABEL_EQUIP,      TRUE,     PAL_XY(43, 73) },
      { 2,      INVMENU_LABEL_USE,        TRUE,     PAL_XY(43, 73 + 18) },
   };

   PAL_CreateBox(PAL_XY(30, 60), 1, PAL_MenuTextMaxWidth(rgMenuItem, sizeof(rgMenuItem)/sizeof(MENUITEM)) - 1, 0, FALSE);

   w = PAL_ReadMenu(NULL, rgMenuItem, 2, w - 1, MENUITEM_COLOR);

   switch (w)
   {
   case 1:
      PAL_GameEquipItem();
      break;

   case 2:
      PAL_GameUseItem();
      break;
   }
}

static VOID
PAL_InGameMenu_OnItemChange(
   WORD        wCurrentItem
)
/*++
  Purpose:

    Callback function when user selected another item in the in-game menu.

  Parameters:

    [IN]  wCurrentItem - current selected item.

  Return value:

    None.

--*/
{
   gpGlobals->iCurMainMenuItem = wCurrentItem - 1;
}

VOID
PAL_InGameMenu(
   VOID
)
/*++
  Purpose:

    Show the in-game main menu.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   LPBOX                lpCashBox, lpMenuBox;
   WORD                 wReturnValue;
   
   // Fix render problem with shadow
   VIDEO_BackupScreen(gpScreen);

   //
   // Create menu items
   //
   MENUITEM        rgMainMenuItem[4] =
   {
      // value  label                      enabled   pos
      { 1,      GAMEMENU_LABEL_STATUS,     TRUE,     PAL_XY(16, 50) },
      { 2,      GAMEMENU_LABEL_MAGIC,      TRUE,     PAL_XY(16, 50 + 18) },
      { 3,      GAMEMENU_LABEL_INVENTORY,  TRUE,     PAL_XY(16, 50 + 36) },
      { 4,      GAMEMENU_LABEL_SYSTEM,     TRUE,     PAL_XY(16, 50 + 54) },
   };

   //
   // Display the cash amount.
   //
   lpCashBox = PAL_ShowCash(gpGlobals->dwCash);

   //
   // Create the menu box.
   //
   // Fix render problem with shadow
   lpMenuBox = PAL_CreateBox(PAL_XY(3, 37), 3, PAL_MenuTextMaxWidth(rgMainMenuItem, 4) - 1, 0, FALSE);

   //
   // Process the menu
   //
   while (TRUE)
   {
      wReturnValue = PAL_ReadMenu(PAL_InGameMenu_OnItemChange, rgMainMenuItem, 4,
         gpGlobals->iCurMainMenuItem, MENUITEM_COLOR);

      if (wReturnValue == MENUITEM_VALUE_CANCELLED)
      {
         break;
      }

      switch (wReturnValue)
      {
      case 1:
         //
         // Status
         //
         PAL_PlayerStatus();
         goto out;

      case 2:
         //
         // Magic
         //
         PAL_InGameMagicMenu();
         goto out;

      case 3:
         //
         // Inventory
         //
         PAL_InventoryMenu();
         goto out;

      case 4:
         //
         // System
         //
         if (PAL_SystemMenu())
         {
            goto out;
         }
         break;
      }
   }

out:
   //
   // Remove the boxes.
   //
   PAL_DeleteBox(lpCashBox);
   PAL_DeleteBox(lpMenuBox);

   // Fix render problem with shadow
   VIDEO_RestoreScreen(gpScreen);
}

VOID
PAL_PlayerStatus(
   VOID
)
/*++
  Purpose:

    Show the player status.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   PAL_LARGE BYTE   bufBackground[320 * 200];
   PAL_LARGE BYTE   bufImage[PAL_RLEBUFSIZE];
   PAL_LARGE BYTE   bufImageBox[50 * 49];
   int              labels0[] = {
      STATUS_LABEL_EXP, STATUS_LABEL_LEVEL, STATUS_LABEL_HP,
      STATUS_LABEL_MP
   };
   int              labels1[] = {
      STATUS_LABEL_EXP_LAYOUT, STATUS_LABEL_LEVEL_LAYOUT, STATUS_LABEL_HP_LAYOUT,
      STATUS_LABEL_MP_LAYOUT
   };
   int              labels[] = {
      STATUS_LABEL_ATTACKPOWER, STATUS_LABEL_MAGICPOWER, STATUS_LABEL_RESISTANCE,
      STATUS_LABEL_DEXTERITY, STATUS_LABEL_FLEERATE
   };
   int              iCurrent;
   int              iPlayerRole;
   int              i, j;
   WORD             w;

   PAL_MKFDecompressChunk(bufBackground, 320 * 200, STATUS_BACKGROUND_FBPNUM, gpGlobals->f.fpFBP);
   iCurrent = 0;

   if (gConfig.fUseCustomScreenLayout)
   {
      for (i = 0; i < 49; i++)
      {
         memcpy(&bufImageBox[i * 50], &bufBackground[(i + 39) * 320 + 247], 50);
      }
      for (i = 0; i < 49; i++)
      {
         memcpy(&bufBackground[(i + 125) * 320 + 81], &bufBackground[(i + 125) * 320 + 81 - 50], 50);
         memcpy(&bufBackground[(i + 141) * 320 + 141], &bufBackground[(i + 141) * 320 + 81 - 50], 50);
         memcpy(&bufBackground[(i + 133) * 320 + 201], &bufBackground[(i + 133) * 320 + 81 - 50], 50);
         memcpy(&bufBackground[(i + 101) * 320 + 251], &bufBackground[(i + 101) * 320 + 81 - 50], 50);
         memcpy(&bufBackground[(i + 39) * 320 + 247], &bufBackground[(i + 39) * 320 + 189 - 50], 50);
         if (i > 0) memcpy(&bufBackground[(i - 1) * 320 + 189], &bufBackground[(i - 1) * 320 + 189 - 50], 50);
      }
      for(i = 0; i < MAX_PLAYER_EQUIPMENTS; i++)
      {
         short x = PAL_X(gConfig.ScreenLayout.RoleEquipImageBoxes[i]);
         short y = PAL_Y(gConfig.ScreenLayout.RoleEquipImageBoxes[i]);
         short sx = (x < 0) ? -x : 0, sy = (y < 0) ? -y : 0, d = (x > 270) ? x - 270 : 0;
         if (sx >= 50 || sy >= 49 || x >= 320 || y >= 200) continue;
         for (; sy < 49 && y + sy < 200; sy++)
         {
            memcpy(&bufBackground[(y + sy) * 320 + x + sx], &bufImageBox[sy * 50 + sx], 50 - sx - d);
         }
      }
   }

   while (iCurrent >= 0 && iCurrent <= gpGlobals->wMaxPartyMemberIndex)
   {
      iPlayerRole = gpGlobals->rgParty[iCurrent].wPlayerRole;

      //
      // Draw the background image
      //
      PAL_FBPBlitToSurface(bufBackground, gpScreen);

      //
      // Draw the image of player role
      //
      if (PAL_MKFReadChunk(bufImage, PAL_RLEBUFSIZE, gpGlobals->g.PlayerRoles.rgwAvatar[iPlayerRole], gpGlobals->f.fpRGM) > 0)
      {
         PAL_RLEBlitToSurface(bufImage, gpScreen, gConfig.ScreenLayout.RoleImage);
      }

      //
      // Draw the equipments
      //
      for (i = 0; i < MAX_PLAYER_EQUIPMENTS; i++)
      {
         int offset;

         w = gpGlobals->g.PlayerRoles.rgwEquipment[i][iPlayerRole];

         if (w == 0)
         {
            continue;
         }

         //
         // Draw the image
         //
         if (PAL_SkillLoadItemBitmap(w, bufImage, PAL_RLEBUFSIZE) > 0)
         {
            PAL_RLEBlitToSurface(bufImage, gpScreen,
               PAL_XY_OFFSET(gConfig.ScreenLayout.RoleEquipImageBoxes[i], 1, 1));
         }

         //
         // Draw the text label
         //
         offset = PAL_WordWidth(w) * 16;
         if (PAL_X(gConfig.ScreenLayout.RoleEquipNames[i]) + offset > 320)
         {
            offset = 320 - PAL_X(gConfig.ScreenLayout.RoleEquipNames[i]) - offset;
         }
         else
         {
            offset = 0;
         }
         int index = &gConfig.ScreenLayout.RoleEquipNames[i] - gConfig.ScreenLayoutArray;
         BOOL fShadow = (gConfig.ScreenLayoutFlag[index] & DISABLE_SHADOW) ? FALSE : TRUE;
         BOOL fUse8x8Font = (gConfig.ScreenLayoutFlag[index] & USE_8x8_FONT) ? TRUE : FALSE;
         PAL_DrawText(PAL_GetWord(w), PAL_XY_OFFSET(gConfig.ScreenLayout.RoleEquipNames[i], offset, 0), STATUS_COLOR_EQUIPMENT, fShadow, FALSE, fUse8x8Font);
      }

      if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole((WORD)iPlayerRole))
      {
         WORD wMainHand = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][iPlayerRole];
         WORD wOffHand  = PAL_SkillGetOffhandWeapon((WORD)iPlayerRole);
         WCHAR szLine1[32], szLine2[32];
         int xLine2;

         if (PAL_SkillRoleHasDualWeaponSlot((WORD)iPlayerRole))
         {
            wcscpy(szLine1, L"副手(W切换)");
            wcscpy(szLine2, (wOffHand != 0) ? PAL_GetWord(wOffHand) : L"空手");
         }
         else if (wMainHand == 0 && wOffHand != 0)
         {
            wcscpy(szLine1, L"佩剑(W拔剑)");
            wcscpy(szLine2, PAL_GetWord(wOffHand));
         }
         else if (wMainHand != 0)
         {
            wcscpy(szLine1, L"空手(W收剑)");
            wcscpy(szLine2, L"气功防+20%");
         }
         else
         {
            wcscpy(szLine1, L"气功守势");
            wcscpy(szLine2, L"空手防+20%");
         }

         xLine2 = 316 - (int)wcslen(szLine2) * 14;
         if (xLine2 < 236) xLine2 = 236;
         if (xLine2 > 246) xLine2 = 246;

         PAL_DrawText(szLine1, PAL_XY(234, 2), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
         PAL_DrawText(szLine2, PAL_XY(xLine2, 18), STATUS_COLOR_EQUIPMENT, TRUE, FALSE, FALSE);
      }

      //
      // Draw the text labels
      //
      for (i = 0; i < sizeof(labels0) / sizeof(int); i++)
      {
         int index = labels1[i];
         BOOL fShadow = (gConfig.ScreenLayoutFlag[index] & DISABLE_SHADOW) ? FALSE : TRUE;
         BOOL fUse8x8Font = (gConfig.ScreenLayoutFlag[index] & USE_8x8_FONT) ? TRUE : FALSE;
         PAL_DrawText(PAL_GetWord(labels0[i]), *(&gConfig.ScreenLayout.RoleExpLabel+i), MENUITEM_COLOR, fShadow, FALSE, fUse8x8Font);
      }
      for (i = 0; i < sizeof(labels) / sizeof(int); i++)
      {
         int index = &gConfig.ScreenLayout.RoleStatusLabels[i] - gConfig.ScreenLayoutArray;
         BOOL fShadow = (gConfig.ScreenLayoutFlag[index] & DISABLE_SHADOW) ? FALSE : TRUE;
         BOOL fUse8x8Font = (gConfig.ScreenLayoutFlag[index] & USE_8x8_FONT) ? TRUE : FALSE;
         PAL_DrawText(PAL_GetWord(labels[i]), gConfig.ScreenLayout.RoleStatusLabels[i], MENUITEM_COLOR, fShadow, FALSE, fUse8x8Font);
      }

      PAL_DrawText(PAL_GetWord(gpGlobals->g.PlayerRoles.rgwName[iPlayerRole]),
         gConfig.ScreenLayout.RoleName, MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);

      //
      // Draw the stats
      //
      if (gConfig.ScreenLayout.RoleExpSlash != 0)
	  {
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen, gConfig.ScreenLayout.RoleExpSlash);
      }
      if (gConfig.ScreenLayout.RoleHPSlash != 0)
	  {
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen, gConfig.ScreenLayout.RoleHPSlash);
      }
      if (gConfig.ScreenLayout.RoleMPSlash != 0)
	  {
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen, gConfig.ScreenLayout.RoleMPSlash);
      }

      PAL_DrawNumber(gpGlobals->Exp.rgPrimaryExp[iPlayerRole].wExp, 5,
         gConfig.ScreenLayout.RoleCurrExp, kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.rgLevelUpExp[gpGlobals->g.PlayerRoles.rgwLevel[iPlayerRole]], 5,
         gConfig.ScreenLayout.RoleNextExp, kNumColorCyan, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwLevel[iPlayerRole], 2,
         gConfig.ScreenLayout.RoleLevel, kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwHP[iPlayerRole], 4,
         gConfig.ScreenLayout.RoleCurHP, kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxHP[iPlayerRole], 4,
         gConfig.ScreenLayout.RoleMaxHP, kNumColorBlue, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMP[iPlayerRole], 4,
         gConfig.ScreenLayout.RoleCurMP, kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxMP[iPlayerRole], 4,
         gConfig.ScreenLayout.RoleMaxMP, kNumColorBlue, kNumAlignRight);

      if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole((WORD)iPlayerRole))
      {
         WORD wMainHand = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][iPlayerRole];
         WORD wOffHand  = PAL_SkillGetOffhandWeapon((WORD)iPlayerRole);
         WORD wAltWeapon = PAL_SkillRoleHasDualWeaponSlot((WORD)iPlayerRole)
            ? wOffHand
            : ((wMainHand != 0) ? 0 : wOffHand);
         WORD rgMainStats[5] = {
            PAL_GetPlayerAttackStrength(iPlayerRole),
            PAL_GetPlayerMagicStrength(iPlayerRole),
            PAL_GetPlayerDefense(iPlayerRole),
            PAL_GetPlayerDexterity(iPlayerRole),
            PAL_GetPlayerFleeRate(iPlayerRole)
         };
         WORD rgAltStats[5] = { 0, 0, 0, 0, 0 };

         PAL_SkillGetRoleStatsWithWeapon((WORD)iPlayerRole, wAltWeapon,
            &rgAltStats[0], &rgAltStats[1], &rgAltStats[2], &rgAltStats[3], &rgAltStats[4]);

         for (i = 0; i < 5; i++)
         {
            PAL_DrawNumber(rgMainStats[i], 4,
               PAL_XY_OFFSET(gConfig.ScreenLayout.RoleStatusValues[i], 0, -3),
               kNumColorYellow, kNumAlignRight);
            PAL_DrawNumber(rgAltStats[i], 4,
               PAL_XY_OFFSET(gConfig.ScreenLayout.RoleStatusValues[i], 0, 6),
               kNumColorCyan, kNumAlignRight);
         }
      }
      else
      {
         PAL_DrawNumber(PAL_GetPlayerAttackStrength(iPlayerRole), 4,
            gConfig.ScreenLayout.RoleStatusValues[0], kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(PAL_GetPlayerMagicStrength(iPlayerRole), 4,
            gConfig.ScreenLayout.RoleStatusValues[1], kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(PAL_GetPlayerDefense(iPlayerRole), 4,
            gConfig.ScreenLayout.RoleStatusValues[2], kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(PAL_GetPlayerDexterity(iPlayerRole), 4,
            gConfig.ScreenLayout.RoleStatusValues[3], kNumColorYellow, kNumAlignRight);
         PAL_DrawNumber(PAL_GetPlayerFleeRate(iPlayerRole), 4,
            gConfig.ScreenLayout.RoleStatusValues[4], kNumColorYellow, kNumAlignRight);
      }

      //
      // Draw all poisons
      //
      for (i = j = 0; i < MAX_POISONS; i++)
      {
         w = gpGlobals->rgPoisonStatus[i][iCurrent].wPoisonID;

         if (w != 0 && gpGlobals->g.rgObject[w].poison.wPoisonLevel <= 3)
         {
            PAL_DrawText(PAL_GetWord(w), gConfig.ScreenLayout.RolePoisonNames[j++], (BYTE)(gpGlobals->g.rgObject[w].poison.wColor + 10), TRUE, FALSE, FALSE);
         }
      }

      //
      // Update the screen
      //
      VIDEO_UpdateScreen(NULL);

      //
      // Wait for input
      //
      PAL_ClearKeyState();

      while (TRUE)
      {
         UTIL_Delay(1);

         if (g_InputState.dwKeyPress & kKeyMenu)
         {
            iCurrent = -1;
            break;
         }
         else if (g_InputState.dwKeyPress & (kKeyLeft | kKeyUp))
         {
            iCurrent--;
            break;
         }
         else if (g_InputState.dwKeyPress & (kKeyRight | kKeyDown | kKeySearch))
         {
            iCurrent++;
            break;
         }
         else if (PAL_SkillRedesignEnabled() &&
                  PAL_SkillIsRedesignedRole((WORD)iPlayerRole) &&
                  (g_InputState.dwKeyPress & kKeyThrowItem))
         {
            // W key (Diablo 2 style): swap Main <-> Offhand (or Xiaoyao Sword <-> Barehand stance)
            if (PAL_SkillSwapWeaponsForRole((WORD)iPlayerRole))
            {
               break;
            }
         }
      }
   }
}

WORD
PAL_ItemUseMenu(
   WORD           wItemToUse
)
/*++
  Purpose:

    Show the use item menu.

  Parameters:

    [IN]  wItemToUse - the object ID of the item to use.

  Return value:

    The selected player to use the item onto.
    MENUITEM_VALUE_CANCELLED if user cancelled.

--*/
{
   BYTE           bColor, bSelectedColor;
   PAL_LARGE BYTE bufImage[2048];
   DWORD          dwColorChangeTime;
   static SHORT   sSelectedPlayer = 0;
   SDL_Rect       rect = {110, 2, 200, 180};
   int            i;

   bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
   dwColorChangeTime = 0;

   while (TRUE)
   {
      if (sSelectedPlayer > gpGlobals->wMaxPartyMemberIndex)
      {
         sSelectedPlayer = 0;
      }

      //
      // Draw the box
      //
      PAL_CreateBox(PAL_XY(110, 2), 7, 9, 0, FALSE);

      //
      // Draw the stats of the selected player
      //
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_LEVEL), PAL_XY(200, 16),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_HP), PAL_XY(200, 34),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_MP), PAL_XY(200, 52),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_ATTACKPOWER), PAL_XY(200, 70),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_MAGICPOWER), PAL_XY(200, 88),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_RESISTANCE), PAL_XY(200, 106),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_DEXTERITY), PAL_XY(200, 124),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);
      PAL_DrawText(PAL_GetWord(STATUS_LABEL_FLEERATE), PAL_XY(200, 142),
         ITEMUSEMENU_COLOR_STATLABEL, TRUE, FALSE, FALSE);

      i = gpGlobals->rgParty[sSelectedPlayer].wPlayerRole;

      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwLevel[i], 4, PAL_XY(240, 20),
         kNumColorYellow, kNumAlignRight);

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
         PAL_XY(263, 38));
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxHP[i], 4,
         PAL_XY(261, 40), kNumColorBlue, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwHP[i], 4,
         PAL_XY(240, 37), kNumColorYellow, kNumAlignRight);

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_SLASH), gpScreen,
         PAL_XY(263, 56));
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMaxMP[i], 4,
         PAL_XY(261, 58), kNumColorBlue, kNumAlignRight);
      PAL_DrawNumber(gpGlobals->g.PlayerRoles.rgwMP[i], 4,
         PAL_XY(240, 55), kNumColorYellow, kNumAlignRight);

      PAL_DrawNumber(PAL_GetPlayerAttackStrength(i), 4, PAL_XY(240, 74),
         kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(PAL_GetPlayerMagicStrength(i), 4, PAL_XY(240, 92),
         kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(PAL_GetPlayerDefense(i), 4, PAL_XY(240, 110),
         kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(PAL_GetPlayerDexterity(i), 4, PAL_XY(240, 128),
         kNumColorYellow, kNumAlignRight);
      PAL_DrawNumber(PAL_GetPlayerFleeRate(i), 4, PAL_XY(240, 146),
         kNumColorYellow, kNumAlignRight);

      //
      // Draw the names of the players in the party
      //
      {
         INT iNameY0 = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 8 : 16;
         INT iNameStep = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 17 : 20;
         for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
         {
            if (i == sSelectedPlayer)
            {
               bColor = bSelectedColor;
            }
            else
            {
               bColor = MENUITEM_COLOR;
            }

            PAL_DrawText(PAL_GetWord(gpGlobals->g.PlayerRoles.rgwName[gpGlobals->rgParty[i].wPlayerRole]),
               PAL_XY(125, iNameY0 + iNameStep * i), bColor, TRUE, FALSE, FALSE);
         }
      }

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen,
         PAL_XY(120, 80));

      i = PAL_GetItemAmount(wItemToUse);

      if (i > 0)
      {
         //
         // Draw the picture of the item
         //
         if (PAL_SkillLoadItemBitmap(wItemToUse, bufImage, sizeof(bufImage)) > 0)
         {
            PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY(127, 88));
         }

         //
         // Draw the amount and label of the item
         //
         PAL_DrawText(PAL_GetWord(wItemToUse), PAL_XY(116, 143), STATUS_COLOR_EQUIPMENT, TRUE, FALSE, FALSE);
         PAL_DrawNumber(i, 2, PAL_XY(170, 133), kNumColorCyan, kNumAlignRight);
      }

      //
      // Update the screen area
      //
      VIDEO_UpdateScreen(&rect);

      //
      // Wait for key
      //
      PAL_ClearKeyState();

      while (TRUE)
      {
         //
         // See if we should change the highlight color
         //
         if (SDL_TICKS_PASSED(SDL_GetTicks(), dwColorChangeTime))
         {
            if ((WORD)bSelectedColor + 1 >=
               (WORD)MENUITEM_COLOR_SELECTED_FIRST + MENUITEM_COLOR_SELECTED_TOTALNUM)
            {
               bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
            }
            else
            {
               bSelectedColor++;
            }

            dwColorChangeTime = SDL_GetTicks() + (600 / MENUITEM_COLOR_SELECTED_TOTALNUM);

            //
            // Redraw the selected item.
            //
            {
               INT iNameY0 = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 8 : 16;
               INT iNameStep = (gpGlobals->wMaxPartyMemberIndex >= 3) ? 17 : 20;
               PAL_DrawText(
                  PAL_GetWord(gpGlobals->g.PlayerRoles.rgwName[gpGlobals->rgParty[sSelectedPlayer].wPlayerRole]),
                  PAL_XY(125, iNameY0 + iNameStep * sSelectedPlayer), bSelectedColor, FALSE, TRUE, FALSE);
            }
         }

         PAL_ProcessEvent();

         if (g_InputState.dwKeyPress != 0)
         {
            break;
         }

         SDL_Delay(1);
      }

      if (i <= 0)
      {
         return MENUITEM_VALUE_CANCELLED;
      }

      if (g_InputState.dwKeyPress & (kKeyUp | kKeyLeft))
      {
         sSelectedPlayer--;
         if (sSelectedPlayer < 0)
         {
            sSelectedPlayer = gpGlobals->wMaxPartyMemberIndex;
         }
      }
      else if (g_InputState.dwKeyPress & (kKeyDown | kKeyRight))
      {
         sSelectedPlayer++;
         if (sSelectedPlayer > gpGlobals->wMaxPartyMemberIndex)
         {
            sSelectedPlayer = 0;
         }
      }
      else if (g_InputState.dwKeyPress & kKeyMenu)
      {
         break;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         return gpGlobals->rgParty[sSelectedPlayer].wPlayerRole;
      }
   }

   return MENUITEM_VALUE_CANCELLED;
}

static SDL_Surface *g_lpBuyMenuLeftClean = NULL;
static INT g_iBuyMenuCompareIdx = 0;

static LPCWSTR
PAL_GetRoleShortChar(
   WORD            wRole
)
{
   switch (wRole)
   {
   case 0: return L"逍";
   case 1: return L"灵";
   case 2: return L"月";
   case 3: return L"巫";
   case 4: return L"奴";
   default: return L"?";
   }
}

static INT
PAL_BuyMenuPickDefaultPartyIndex(
   WORD            wItem,
   INT             iPreferredIdx
)
{
   EQUIPDELTAPREVIEW pv;
   INT i;

   if (gpGlobals == NULL || gpGlobals->wMaxPartyMemberIndex < 0)
   {
      return 0;
   }
   if (iPreferredIdx >= 0 && iPreferredIdx <= gpGlobals->wMaxPartyMemberIndex)
   {
      if (PAL_EquipCalcPreviewDelta(wItem, gpGlobals->rgParty[iPreferredIdx].wPlayerRole, &pv) && pv.fCanEquip)
      {
         return iPreferredIdx;
      }
   }
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      if (PAL_EquipCalcPreviewDelta(wItem, gpGlobals->rgParty[i].wPlayerRole, &pv) && pv.fCanEquip)
      {
         return i;
      }
   }
   for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
   {
      if (PAL_EquipCalcPreviewDelta(wItem, gpGlobals->rgParty[i].wPlayerRole, &pv) && pv.fRoleMatches)
      {
         return i;
      }
   }
   return (iPreferredIdx >= 0 && iPreferredIdx <= gpGlobals->wMaxPartyMemberIndex) ? iPreferredIdx : 0;
}

static VOID
PAL_BuyMenu_DrawLeftPanel(
   WORD           wCurrentItem
)
{
   const SDL_Rect      leftRect = {0, 0, 122, 200};
   int                 i, j, n, iPlayerID, x, y;
   PAL_LARGE BYTE      bufImage[2048];
   BOOL                fIsEquip = (wCurrentItem != 0 && wCurrentItem < MAX_OBJECTS &&
      (gpGlobals->g.rgObject[wCurrentItem].item.wFlags & kItemFlagEquipable));

   if (g_lpBuyMenuLeftClean != NULL)
   {
      VIDEO_Blit(g_lpBuyMenuLeftClean, NULL, gpScreen, (SDL_Rect *)&leftRect);
   }

   // Count owned (inventory + equipped)
   n = 0;
   for (i = 0; i < MAX_INVENTORY; i++)
   {
      if (gpGlobals->rgInventory[i].wItem == 0)
      {
         break;
      }
      else if (gpGlobals->rgInventory[i].wItem == wCurrentItem)
      {
         n = gpGlobals->rgInventory[i].nAmount;
         break;
      }
   }
   for (i = 0; i < MAX_PLAYER_EQUIPMENTS; i++)
   {
      for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
      {
         iPlayerID = gpGlobals->rgParty[j].wPlayerRole;
         if (gpGlobals->g.PlayerRoles.rgwEquipment[i][iPlayerID] == wCurrentItem) n++;
      }
   }
   for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
   {
      iPlayerID = gpGlobals->rgParty[j].wPlayerRole;
      if (PAL_SkillRedesignEnabled() && PAL_SkillGetOffhandWeapon((WORD)iPlayerID) == wCurrentItem) n++;
   }

   if (!fIsEquip)
   {
      x = 40; y = 8;
      PAL_RLEBlitToSurfaceWithShadow(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen, PAL_XY(x + 6, y + 6), TRUE);
      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen, PAL_XY(x, y));

      if (PAL_SkillLoadItemBitmap(wCurrentItem, bufImage, sizeof(bufImage)) > 0)
      {
         PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY(48, 15));
      }

      x = 20; y = 100;
      PAL_CreateSingleLineBoxWithShadow(PAL_XY(x, y), 5, FALSE, 6);
      PAL_DrawText(PAL_GetWord(BUYMENU_LABEL_CURRENT), PAL_XY(x + 10, y + 10), 0, FALSE, FALSE, FALSE);
      PAL_DrawNumber(n, 6, PAL_XY(x + 49, y + 15), kNumColorYellow, kNumAlignRight);

      x = 20; y = 141;
      PAL_CreateSingleLineBoxWithShadow(PAL_XY(x, y), 5, FALSE, 6);
      PAL_DrawText(PAL_GetWord(CASH_LABEL), PAL_XY(x + 10, y + 10), 0, FALSE, FALSE, FALSE);
      PAL_DrawNumber(gpGlobals->dwCash, 6, PAL_XY(x + 49, y + 15), kNumColorYellow, kNumAlignRight);

      VIDEO_UpdateScreen(&leftRect);
      return;
   }

   // Equipment mode: compact item box + owned/cash + live teammate delta preview
   x = 28; y = 2;
   PAL_RLEBlitToSurfaceWithShadow(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen, PAL_XY(x + 4, y + 4), TRUE);
   PAL_RLEBlitToSurface(PAL_SpriteGetFrame(gpSpriteUI, SPRITENUM_ITEMBOX), gpScreen, PAL_XY(x, y));
   if (PAL_SkillLoadItemBitmap(wCurrentItem, bufImage, sizeof(bufImage)) > 0)
   {
      PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY(x + 8, y + 7));
   }

   // Owned / Cash compact frame
   {
      SDL_Rect rFrame = { 4, 63, 115, 35 };
      SDL_Rect rInner = { 5, 64, 113, 33 };
      VIDEO_FillRect(gpScreen, &rFrame, 0xBD);
      VIDEO_FillRect(gpScreen, &rInner, 0x00);

      PAL_DrawText(PAL_GetWord(BUYMENU_LABEL_CURRENT), PAL_XY(8, 65), MENUITEM_COLOR, TRUE, FALSE, FALSE);
      PAL_DrawNumber(n, 3, PAL_XY(72, 69), kNumColorCyan, kNumAlignRight);

      PAL_DrawText(PAL_GetWord(CASH_LABEL), PAL_XY(8, 81), MENUITEM_COLOR, TRUE, FALSE, FALSE);
      PAL_DrawNumber(gpGlobals->dwCash, 6, PAL_XY(65, 85), kNumColorYellow, kNumAlignRight);
   }

   // Equipment Delta Preview frame
   {
      static const LPCWSTR c_rgszStatNames[5] = { L"武", L"灵", L"防", L"身", L"运" };
      SDL_Rect rFrame = { 4, 100, 115, 98 };
      SDL_Rect rInner = { 5, 101, 113, 96 };
      SDL_Rect rDiv   = { 7, 120, 109, 1 };
      EQUIPDELTAPREVIEW pv;
      WORD wSelRole;

      VIDEO_FillRect(gpScreen, &rFrame, 0xBD);
      VIDEO_FillRect(gpScreen, &rInner, 0x00);
      VIDEO_FillRect(gpScreen, &rDiv, 0xBD);

      if (g_iBuyMenuCompareIdx < 0 || g_iBuyMenuCompareIdx > gpGlobals->wMaxPartyMemberIndex)
      {
         g_iBuyMenuCompareIdx = 0;
      }

      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex && i < MAX_PLAYERS_IN_PARTY; i++)
      {
         WORD wR = gpGlobals->rgParty[i].wPlayerRole;
         BYTE bTabColor;
         INT iTabX = 10 + i * 26;
         PAL_EquipCalcPreviewDelta(wCurrentItem, wR, &pv);
         if (i == g_iBuyMenuCompareIdx)
         {
            SDL_Rect rBar = { (Sint16)iTabX, 118, 16, 2 };
            bTabColor = MENUITEM_COLOR_CONFIRMED;
            VIDEO_FillRect(gpScreen, &rBar, 0x2C);
         }
         else if (pv.fCanEquip)
         {
            bTabColor = MENUITEM_COLOR;
         }
         else if (pv.fRoleMatches)
         {
            bTabColor = DESCTEXT_COLOR;
         }
         else
         {
            bTabColor = MENUITEM_COLOR_INACTIVE;
         }
         PAL_DrawText(PAL_GetRoleShortChar(wR), PAL_XY(iTabX, 102), bTabColor, TRUE, FALSE, FALSE);
      }

      wSelRole = gpGlobals->rgParty[g_iBuyMenuCompareIdx].wPlayerRole;
      PAL_EquipCalcPreviewDelta(wCurrentItem, wSelRole, &pv);

      if (!pv.fRoleMatches)
      {
         PAL_DrawText(L"不可装备", PAL_XY(28, 145), MENUITEM_COLOR_INACTIVE, TRUE, FALSE, FALSE);
      }
      else if (pv.iTargetSlot < 0)
      {
         PAL_DrawText(L"需同类替换", PAL_XY(20, 145), 0x17, TRUE, FALSE, FALSE);
      }
      else
      {
         for (i = 0; i < 5; i++)
         {
            INT iDelta = pv.rgsStatDelta[i];
            WCHAR szDelta[16];
            BYTE bDeltaColor;
            INT iRowY = 122 + i * 15;

            PAL_DrawText(c_rgszStatNames[i], PAL_XY(8, iRowY), MENUITEM_COLOR, TRUE, FALSE, FALSE);

            if (iDelta > 0)
            {
               PAL_swprintf(szDelta, sizeof(szDelta) / sizeof(WCHAR), L"+%d", iDelta);
               bDeltaColor = 0x5F;
            }
            else if (iDelta < 0)
            {
               PAL_swprintf(szDelta, sizeof(szDelta) / sizeof(WCHAR), L"%d", iDelta);
               bDeltaColor = 0x17;
            }
            else
            {
               wcscpy(szDelta, L"0");
               bDeltaColor = MENUITEM_COLOR_INACTIVE;
            }
            PAL_DrawText(szDelta, PAL_XY(28, iRowY), bDeltaColor, TRUE, FALSE, FALSE);
         }

         // Right column compact notes (Lv gate / offhand / HP / MP)
         if (!pv.fCanEquip && pv.wReqLevel > 0)
         {
            WCHAR szReq[16];
            PAL_swprintf(szReq, sizeof(szReq) / sizeof(WCHAR), L"Lv%u", (unsigned)pv.wReqLevel);
            PAL_DrawText(szReq, PAL_XY(78, 122), 0x17, TRUE, FALSE, FALSE);
         }
         else if (pv.iTargetSlot == 1)
         {
            PAL_DrawText(L"副手", PAL_XY(78, 122), MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
         }

         if (pv.sMaxHPDelta != 0)
         {
            WCHAR szHP[16];
            BYTE bCol = (pv.sMaxHPDelta > 0) ? 0x5F : 0x17;
            PAL_swprintf(szHP, sizeof(szHP) / sizeof(WCHAR),
               (pv.sMaxHPDelta > 0) ? L"血+%d" : L"血%d", (int)pv.sMaxHPDelta);
            PAL_DrawText(szHP, PAL_XY(66, 152), bCol, TRUE, FALSE, FALSE);
         }
         if (pv.sMaxMPDelta != 0)
         {
            WCHAR szMP[16];
            BYTE bCol = (pv.sMaxMPDelta > 0) ? 0x5F : 0x17;
            PAL_swprintf(szMP, sizeof(szMP) / sizeof(WCHAR),
               (pv.sMaxMPDelta > 0) ? L"蓝+%d" : L"蓝%d", (int)pv.sMaxMPDelta);
            PAL_DrawText(szMP, PAL_XY(66, 167), bCol, TRUE, FALSE, FALSE);
         }
         if (gpGlobals->wMaxPartyMemberIndex > 0)
         {
            PAL_DrawText(L"Tab切人", PAL_XY(62, 182), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
         }
      }
   }

   VIDEO_UpdateScreen(&leftRect);
}

VOID
PAL_BuyMenu(
   WORD           wStoreNum
)
/*++
  Purpose:

    Show the buy item menu with live equipment compatibility & stat delta preview.

  Parameters:

    [IN]  wStoreNum - number of the store to buy items from.

  Return value:

    None.

--*/
{
   WORD            rgStoreItems[MAX_STORE_ITEM];
   int             iCount = 0, iCur = 0, i;
   const SDL_Rect  leftRect = {0, 0, 122, 200};
   BOOL            fDirty = TRUE;
   BYTE            bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
   DWORD           dwColorChangeTime = 0;

   for (i = 0; i < MAX_STORE_ITEM; i++)
   {
      if (gpGlobals->g.lprgStore[wStoreNum].rgwItems[i] == 0)
      {
         break;
      }
      rgStoreItems[iCount++] = gpGlobals->g.lprgStore[wStoreNum].rgwItems[i];
   }

   if (iCount <= 0)
   {
      return;
   }

   g_lpBuyMenuLeftClean = VIDEO_DuplicateSurface(gpScreen, &leftRect);
   g_iBuyMenuCompareIdx = PAL_BuyMenuPickDefaultPartyIndex(rgStoreItems[0], 0);

   PAL_CreateBox(PAL_XY(122, 8), 8, 8, 1, FALSE);

   for (i = 0; i < iCount; i++)
   {
      WORD wPrice = gpGlobals->g.rgObject[rgStoreItems[i]].item.wPrice;
      PAL_DrawText(PAL_GetWord(rgStoreItems[i]), PAL_XY(150, 21 + i * 18),
         MENUITEM_COLOR, TRUE, FALSE, FALSE);
      PAL_DrawNumber(wPrice, 6, PAL_XY(238, 26 + i * 18), kNumColorYellow, kNumAlignRight);
   }

   PAL_ClearKeyState();

   while (TRUE)
   {
      if (fDirty)
      {
         g_bRenderPaused = TRUE;
         for (i = 0; i < iCount; i++)
         {
            BYTE bCol = (i == iCur) ? bSelectedColor : MENUITEM_COLOR;
            PAL_DrawText(PAL_GetWord(rgStoreItems[i]), PAL_XY(150, 21 + i * 18),
               bCol, TRUE, FALSE, FALSE);
         }
         PAL_BuyMenu_DrawLeftPanel(rgStoreItems[iCur]);
         g_bRenderPaused = FALSE;
         VIDEO_UpdateScreen(NULL);
         fDirty = FALSE;
      }

      if (SDL_TICKS_PASSED(SDL_GetTicks(), dwColorChangeTime))
      {
         if ((WORD)bSelectedColor + 1 >=
            (WORD)MENUITEM_COLOR_SELECTED_FIRST + MENUITEM_COLOR_SELECTED_TOTALNUM)
         {
            bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
         }
         else
         {
            bSelectedColor++;
         }
         dwColorChangeTime = SDL_GetTicks() + (600 / MENUITEM_COLOR_SELECTED_TOTALNUM);
         PAL_DrawText(PAL_GetWord(rgStoreItems[iCur]), PAL_XY(150, 21 + iCur * 18),
            bSelectedColor, FALSE, TRUE, FALSE);
      }

      PAL_ProcessEvent();

      if (g_InputState.dwKeyPress & kKeyMenu)
      {
         break;
      }
      else if (g_InputState.dwKeyPress & kKeyUp)
      {
         iCur = (iCur + iCount - 1) % iCount;
         g_iBuyMenuCompareIdx = PAL_BuyMenuPickDefaultPartyIndex(rgStoreItems[iCur], g_iBuyMenuCompareIdx);
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyDown)
      {
         iCur = (iCur + 1) % iCount;
         g_iBuyMenuCompareIdx = PAL_BuyMenuPickDefaultPartyIndex(rgStoreItems[iCur], g_iBuyMenuCompareIdx);
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyHome)
      {
         iCur = 0;
         g_iBuyMenuCompareIdx = PAL_BuyMenuPickDefaultPartyIndex(rgStoreItems[iCur], g_iBuyMenuCompareIdx);
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeyEnd)
      {
         iCur = iCount - 1;
         g_iBuyMenuCompareIdx = PAL_BuyMenuPickDefaultPartyIndex(rgStoreItems[iCur], g_iBuyMenuCompareIdx);
         fDirty = TRUE;
      }
      else if ((g_InputState.dwKeyPress & (kKeyInspect | kKeyRight | kKeyLeft)) &&
               gpGlobals->wMaxPartyMemberIndex > 0)
      {
         INT nParty = gpGlobals->wMaxPartyMemberIndex + 1;
         if (g_InputState.dwKeyPress & kKeyLeft)
         {
            g_iBuyMenuCompareIdx = (g_iBuyMenuCompareIdx + nParty - 1) % nParty;
         }
         else
         {
            g_iBuyMenuCompareIdx = (g_iBuyMenuCompareIdx + 1) % nParty;
         }
         fDirty = TRUE;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         WORD wObj = rgStoreItems[iCur];
         if (gpGlobals->g.rgObject[wObj].item.wPrice <= gpGlobals->dwCash)
         {
            if (PAL_ConfirmMenu())
            {
               gpGlobals->dwCash -= gpGlobals->g.rgObject[wObj].item.wPrice;
               PAL_AddItemToInventory(wObj, 1);
            }
            fDirty = TRUE;
         }
      }

      PAL_ClearKeyState();
      SDL_Delay(15);
   }

   if (g_lpBuyMenuLeftClean != NULL)
   {
      VIDEO_FreeSurface(g_lpBuyMenuLeftClean);
      g_lpBuyMenuLeftClean = NULL;
   }
   PAL_ClearKeyState();
}

static VOID
PAL_SellMenu_OnItemChange(
   WORD         wCurrentItem
)
/*++
  Purpose:

    Callback function which is called when player selected another item
    in the sell item menu.

  Parameters:

    [IN]  wCurrentItem - current item on the menu, indicates the object ID of
                         the currently selected item.

  Return value:

    None.

--*/
{
   WORD x = 100, y = 150;

   //
   // Draw the cash amount
   //
   PAL_CreateSingleLineBoxWithShadow(PAL_XY(x, y), 5, FALSE, 0);
   PAL_DrawText(PAL_GetWord(CASH_LABEL), PAL_XY(x + 10, y + 10), 0, FALSE, FALSE, FALSE);
   PAL_DrawNumber(gpGlobals->dwCash, 6, PAL_XY(x + 48, y + 15), kNumColorYellow, kNumAlignRight);

   x += 124;

   //
   // Draw the price
   //
   PAL_CreateSingleLineBoxWithShadow(PAL_XY(x, y), 5, FALSE, 0);

   if (gpGlobals->g.rgObject[wCurrentItem].item.wFlags & kItemFlagSellable)
   {
      PAL_DrawText(PAL_GetWord(SELLMENU_LABEL_PRICE), PAL_XY(x + 10, y + 10), 0, FALSE, FALSE, FALSE);
      PAL_DrawNumber(gpGlobals->g.rgObject[wCurrentItem].item.wPrice / 2, 6,
         PAL_XY(x + 48, y + 15), kNumColorYellow, kNumAlignRight);
   }
}

VOID
PAL_SellMenu(
   VOID
)
/*++
  Purpose:

    Show the sell item menu.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   WORD      w;

   while (TRUE)
   {
      w = PAL_ItemSelectMenu(PAL_SellMenu_OnItemChange, kItemFlagSellable);
      if (w == 0)
      {
         break;
      }

      if (PAL_ConfirmMenu())
      {
         if (PAL_AddItemToInventory(w, -1))
         {
            gpGlobals->dwCash += gpGlobals->g.rgObject[w].item.wPrice / 2;
         }
      }
   }
}

VOID
PAL_EquipItemMenu(
   WORD        wItem
)
/*++
  Purpose:

    Show the menu which allow players to equip the specified item.

  Parameters:

    [IN]  wItem - the object ID of the item.

  Return value:

    None.

--*/
{
   PAL_LARGE BYTE   bufBackground[320 * 200];
   PAL_LARGE BYTE   bufImageBox[72 * 72];
   PAL_LARGE BYTE   bufImage[2048];
   WORD             w;
   int              iCurrentPlayer, i;
   BYTE             bColor, bSelectedColor;
   DWORD            dwColorChangeTime;
   INT              iTargetWeaponSlot = 0;

   gpGlobals->wLastUnequippedItem = wItem;

   PAL_MKFDecompressChunk(bufBackground, 320 * 200, EQUIPMENU_BACKGROUND_FBPNUM,
      gpGlobals->f.fpFBP);

   if (gConfig.fUseCustomScreenLayout)
   {
      int x = PAL_X(gConfig.ScreenLayout.EquipImageBox);
      int y = PAL_Y(gConfig.ScreenLayout.EquipImageBox);
      for (i = 8; i < 72; i++)
      {
         memcpy(&bufBackground[i * 320 + 92], &bufBackground[(i + 128) * 320 + 92], 32);
         memcpy(&bufBackground[(i + 64) * 320 + 92], &bufBackground[(i + 128) * 320 + 92], 32);
      }
      for (i = 9; i < 90; i++)
      {
         memcpy(&bufBackground[i * 320 + 226], &bufBackground[(i + 104) * 320 + 226], 32);
      }
      for (i = 99; i < 113; i++)
      {
         memcpy(&bufBackground[i * 320 + 226], &bufBackground[(i + 16) * 320 + 226], 32);
      }
      for (i = 8; i < 80; i++)
      {
         memcpy(&bufImageBox[(i - 8) * 72], &bufBackground[i * 320 + 8], 72);
         memcpy(&bufBackground[i * 320 + 8], &bufBackground[(i + 72) * 320 + 8], 72);
      }
      for (i = 0; i < 72; i++)
      {
         memcpy(&bufBackground[(i + y) * 320 + x], &bufImageBox[i * 72], 72);
      }
   }

   iCurrentPlayer = 0;
   bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
   dwColorChangeTime = SDL_GetTicks() + (600 / MENUITEM_COLOR_SELECTED_TOTALNUM);

   while (TRUE)
   {
      wItem = gpGlobals->wLastUnequippedItem;

      //
      // Draw the background
      //
      PAL_FBPBlitToSurface(bufBackground, gpScreen);

      //
      // Draw the item picture
      //
      if (PAL_SkillLoadItemBitmap(wItem, bufImage, sizeof(bufImage)) > 0)
      {
         PAL_RLEBlitToSurface(bufImage, gpScreen, PAL_XY_OFFSET(gConfig.ScreenLayout.EquipImageBox, 8, 8));
      }

      if (gConfig.fUseCustomScreenLayout)
      {
         int labels1[] = { STATUS_LABEL_ATTACKPOWER, STATUS_LABEL_MAGICPOWER, STATUS_LABEL_RESISTANCE, STATUS_LABEL_DEXTERITY, STATUS_LABEL_FLEERATE };
         int labels2[] = { EQUIP_LABEL_HEAD, EQUIP_LABEL_SHOULDER, EQUIP_LABEL_BODY, EQUIP_LABEL_HAND, EQUIP_LABEL_FOOT, EQUIP_LABEL_NECK };
		 for (i = 0; i < sizeof(labels1) / sizeof(int); i++)
         {
            int index = &gConfig.ScreenLayout.EquipStatusLabels[i] - gConfig.ScreenLayoutArray;
            BOOL fShadow = (gConfig.ScreenLayoutFlag[index] & DISABLE_SHADOW) ? FALSE : TRUE;
            BOOL fUse8x8Font = (gConfig.ScreenLayoutFlag[index] & USE_8x8_FONT) ? TRUE : FALSE;
            PAL_DrawText(PAL_GetWord(labels1[i]), gConfig.ScreenLayoutArray[index], MENUITEM_COLOR, fShadow, FALSE, fUse8x8Font);
         }
		 for (i = 0; i < sizeof(labels2) / sizeof(int); i++)
         {
            int index = &gConfig.ScreenLayout.EquipLabels[i] - gConfig.ScreenLayoutArray;
            BOOL fShadow = (gConfig.ScreenLayoutFlag[index] & DISABLE_SHADOW) ? FALSE : TRUE;
            BOOL fUse8x8Font = (gConfig.ScreenLayoutFlag[index] & USE_8x8_FONT) ? TRUE : FALSE;
            PAL_DrawText(PAL_GetWord(labels2[i]), gConfig.ScreenLayoutArray[index], MENUITEM_COLOR, fShadow, FALSE, fUse8x8Font);
         }
      }

      //
      // Draw the current equipment of the selected player
      //
      w = gpGlobals->rgParty[iCurrentPlayer].wPlayerRole;
      for (i = 0; i < MAX_PLAYER_EQUIPMENTS; i++)
      {
         if (gpGlobals->g.PlayerRoles.rgwEquipment[i][w] != 0)
         {
            PAL_DrawText(PAL_GetWord(gpGlobals->g.PlayerRoles.rgwEquipment[i][w]),
				gConfig.ScreenLayout.EquipNames[i], MENUITEM_COLOR, TRUE, FALSE, FALSE);
         }
      }

      if (PAL_SkillRedesignEnabled() && PAL_SkillIsRedesignedRole(w))
      {
         BOOL fCanDual = PAL_SkillRoleHasDualWeaponSlot(w);
         BOOL fIsHandWeapon = (wItem != 0) && PAL_SkillIsItemWeaponForRole(wItem, w);
         WORD wMainHand = gpGlobals->g.PlayerRoles.rgwEquipment[kBodyPartHand][w];
         WORD wOffHand  = PAL_SkillGetOffhandWeapon(w);
         WCHAR szOffLine[64];

         // Strict weapon-type slot matching: same weapon type ONLY replaces same weapon type;
         // missing weapon type adds into an empty slot without touching the other weapon type.
         if (fCanDual && fIsHandWeapon)
         {
            iTargetWeaponSlot = PAL_SkillChooseWeaponEquipSlot(w, wItem);
         }
         else
         {
            iTargetWeaponSlot = 0;
         }

         if (fCanDual)
         {
            PAL_swprintf(szOffLine, sizeof(szOffLine) / sizeof(WCHAR), L"副手:%ls",
               wOffHand != 0 ? PAL_GetWord(wOffHand) : L"空手");
            PAL_DrawText(szOffLine, PAL_XY(92, 145), STATUS_COLOR_EQUIPMENT, TRUE, FALSE, FALSE);
            if (fIsHandWeapon)
            {
               LPCWSTR szSlotAction;
               BYTE bSlotColor = MENUITEM_COLOR_SELECTED;
               if (iTargetWeaponSlot < 0)
               {
                  szSlotAction = L"同类武器只能替换同类";
                  bSlotColor = 0x17;
               }
               else if (iTargetWeaponSlot == 1)
               {
                  szSlotAction = (wOffHand == 0) ? L"▶新增至副手槽(不动主手)" : L"▶替换副手同类武器";
               }
               else
               {
                  szSlotAction = (wMainHand == 0) ? L"▶装入主手槽" : L"▶替换主手同类武器";
               }
               PAL_DrawText(szSlotAction, PAL_XY(92, 165), bSlotColor, TRUE, FALSE, FALSE);
            }
         }
         else
         {
            if (wMainHand == 0 && wOffHand != 0)
            {
               PAL_swprintf(szOffLine, sizeof(szOffLine) / sizeof(WCHAR), L"佩剑:%ls(已收)", PAL_GetWord(wOffHand));
            }
            else
            {
               wcscpy(szOffLine, L"副手:空手守势(防+20%)");
            }
            PAL_DrawText(szOffLine, PAL_XY(92, 145), STATUS_COLOR_EQUIPMENT, TRUE, FALSE, FALSE);
            if (fIsHandWeapon)
            {
               PAL_DrawText(L"单武器槽(气功自动空手)", PAL_XY(92, 165), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
            }
         }
      }
      else
      {
         iTargetWeaponSlot = 0;
      }

      //
      // Draw the stats of the currently selected player (+ live equip delta preview!)
      //
      {
         WORD rgBaseStats[5];
         BOOL fPreviewOffhand = PAL_SkillRedesignEnabled() &&
            PAL_SkillRoleHasDualWeaponSlot(w) &&
            wItem != 0 &&
            PAL_SkillIsItemWeaponForRole(wItem, w) &&
            (iTargetWeaponSlot == 1);

         if (fPreviewOffhand)
         {
            PAL_SkillGetRoleStatsWithWeapon(w, PAL_SkillGetOffhandWeapon(w),
               &rgBaseStats[0], &rgBaseStats[1], &rgBaseStats[2], &rgBaseStats[3], &rgBaseStats[4]);
         }
         else
         {
            rgBaseStats[0] = PAL_GetPlayerAttackStrength(w);
            rgBaseStats[1] = PAL_GetPlayerMagicStrength(w);
            rgBaseStats[2] = PAL_GetPlayerDefense(w);
            rgBaseStats[3] = PAL_GetPlayerDexterity(w);
            rgBaseStats[4] = PAL_GetPlayerFleeRate(w);
         }

         for (i = 0; i < 5; i++)
         {
            PAL_DrawNumber(rgBaseStats[i], 4, gConfig.ScreenLayout.EquipStatusValues[i],
               fPreviewOffhand ? kNumColorYellow : kNumColorCyan, kNumAlignRight);
         }

         if (wItem != 0)
         {
            EQUIPDELTAPREVIEW pv;
            if (PAL_EquipCalcPreviewDelta(wItem, w, &pv) && pv.fRoleMatches && pv.iTargetSlot >= 0)
            {
               for (i = 0; i < 5; i++)
               {
                  INT iDelta = (INT)pv.rgsStatDelta[i];
                  if (iDelta != 0)
                  {
                     WCHAR szDelta[16];
                     BYTE bDeltaColor = (iDelta > 0) ? 0x5F : 0x17;
                     int xPos = 286;
                     if (iDelta > 0)
                     {
                        PAL_swprintf(szDelta, sizeof(szDelta) / sizeof(WCHAR), L"+%d", iDelta);
                     }
                     else
                     {
                        PAL_swprintf(szDelta, sizeof(szDelta) / sizeof(WCHAR), L"%d", iDelta);
                     }
                     if (wcslen(szDelta) >= 4) xPos = 284;
                     PAL_DrawText(szDelta,
                        PAL_XY(xPos, PAL_Y(gConfig.ScreenLayout.EquipStatusValues[i]) - 4),
                        bDeltaColor, TRUE, FALSE, FALSE);
                  }
               }
               if (!pv.fCanEquip && pv.wReqLevel > 0)
               {
                  WCHAR szReq[24];
                  PAL_swprintf(szReq, sizeof(szReq) / sizeof(WCHAR), L"需Lv%u", (unsigned)pv.wReqLevel);
                  PAL_DrawText(szReq, PAL_XY(254, 165), 0x17, TRUE, FALSE, FALSE);
               }
               else if (pv.sMaxHPDelta != 0 || pv.sMaxMPDelta != 0)
               {
                  WCHAR szHpMp[32];
                  if (pv.sMaxHPDelta != 0 && pv.sMaxMPDelta != 0)
                  {
                     PAL_swprintf(szHpMp, sizeof(szHpMp) / sizeof(WCHAR), L"体%+d 真%+d",
                        (int)pv.sMaxHPDelta, (int)pv.sMaxMPDelta);
                  }
                  else if (pv.sMaxHPDelta != 0)
                  {
                     PAL_swprintf(szHpMp, sizeof(szHpMp) / sizeof(WCHAR), L"体力%+d", (int)pv.sMaxHPDelta);
                  }
                  else
                  {
                     PAL_swprintf(szHpMp, sizeof(szHpMp) / sizeof(WCHAR), L"真气%+d", (int)pv.sMaxMPDelta);
                  }
                  PAL_DrawText(szHpMp, PAL_XY(228, 165),
                     (pv.sMaxHPDelta + pv.sMaxMPDelta >= 0) ? 0x5F : 0x17,
                     TRUE, FALSE, FALSE);
               }
            }
         }
      }

      //
      // Draw a box for player selection
      //
      PAL_CreateBox(gConfig.ScreenLayout.EquipRoleListBox, gpGlobals->wMaxPartyMemberIndex, PAL_WordMaxWidth(36, 4) - 1, 0, FALSE);

      //
      // Draw the label of players
      //
      for (i = 0; i <= gpGlobals->wMaxPartyMemberIndex; i++)
      {
         w = gpGlobals->rgParty[i].wPlayerRole;

         if (iCurrentPlayer == i)
         {
            if (PAL_SkillCanRoleEquipItem(wItem, w))
            {
               bColor = bSelectedColor;
            }
            else
            {
               bColor = MENUITEM_COLOR_SELECTED_INACTIVE;
            }
         }
         else
         {
            if (PAL_SkillCanRoleEquipItem(wItem, w))
            {
               bColor = MENUITEM_COLOR;
            }
            else
            {
               bColor = MENUITEM_COLOR_INACTIVE;
            }
         }

         PAL_DrawText(PAL_GetWord(gpGlobals->g.PlayerRoles.rgwName[w]),
            PAL_XY_OFFSET(gConfig.ScreenLayout.EquipRoleListBox, 13, 13 + 18 * i), bColor, TRUE, FALSE, FALSE);
      }

      //
      // Draw the text label and amount of the item
      //
      if (wItem != 0)
      {
         PAL_DrawText(PAL_GetWord(wItem), gConfig.ScreenLayout.EquipItemName, MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
         PAL_DrawNumber(PAL_GetItemAmount(wItem), 2, gConfig.ScreenLayout.EquipItemAmount, kNumColorCyan, kNumAlignRight);
      }

      //
      // Update the screen
      //
      VIDEO_UpdateScreen(NULL);

      //
      // Accept input
      //
      PAL_ClearKeyState();

      while (TRUE)
      {
         PAL_ProcessEvent();

         //
         // See if we should change the highlight color
         //
         if (SDL_TICKS_PASSED(SDL_GetTicks(), dwColorChangeTime))
         {
            if ((WORD)bSelectedColor + 1 >=
               (WORD)MENUITEM_COLOR_SELECTED_FIRST + MENUITEM_COLOR_SELECTED_TOTALNUM)
            {
               bSelectedColor = MENUITEM_COLOR_SELECTED_FIRST;
            }
            else
            {
               bSelectedColor++;
            }

            dwColorChangeTime = SDL_GetTicks() + (600 / MENUITEM_COLOR_SELECTED_TOTALNUM);

            //
            // Redraw the selected item if needed.
            //
            w = gpGlobals->rgParty[iCurrentPlayer].wPlayerRole;

            if (PAL_SkillCanRoleEquipItem(wItem, w))
            {
               PAL_DrawText(PAL_GetWord(gpGlobals->g.PlayerRoles.rgwName[w]),
                  PAL_XY_OFFSET(gConfig.ScreenLayout.EquipRoleListBox, 13, 13 + 18 * iCurrentPlayer), bSelectedColor, TRUE, TRUE, FALSE);
            }
         }

         if (g_InputState.dwKeyPress != 0)
         {
            break;
         }

         SDL_Delay(1);
      }

      if (wItem == 0)
      {
         return;
      }

      if (g_InputState.dwKeyPress & (kKeyUp | kKeyLeft))
      {
         iCurrentPlayer--;
         if (iCurrentPlayer < 0)
         {
            iCurrentPlayer = gpGlobals->wMaxPartyMemberIndex;
         }
      }
      else if (g_InputState.dwKeyPress & (kKeyDown | kKeyRight))
      {
         iCurrentPlayer++;
         if (iCurrentPlayer > gpGlobals->wMaxPartyMemberIndex)
         {
            iCurrentPlayer = 0;
         }
      }
      else if (g_InputState.dwKeyPress & kKeyMenu)
      {
         return;
      }
      else if (g_InputState.dwKeyPress & kKeySearch)
      {
         w = gpGlobals->rgParty[iCurrentPlayer].wPlayerRole;

         if (PAL_SkillCanRoleEquipItem(wItem, w))
         {
            BOOL fDualWeapon = PAL_SkillRedesignEnabled() &&
               PAL_SkillRoleHasDualWeaponSlot(w) &&
               PAL_SkillIsItemWeaponForRole(wItem, w);
            INT iSlot = fDualWeapon ? PAL_SkillChooseWeaponEquipSlot(w, wItem) : 0;

            if (fDualWeapon && iSlot < 0)
            {
               // Strict rule: cannot overwrite a different weapon type
            }
            else if (fDualWeapon && iSlot == 1)
            {
               WORD wPrevOff = 0;
               if (PAL_SkillEquipOffhandWeaponForRole(w, wItem, &wPrevOff))
               {
                  if (wPrevOff != 0)
                  {
                     gpGlobals->wLastUnequippedItem = wPrevOff;
                  }
                  else if (PAL_GetItemAmount(wItem) <= 0)
                  {
                     gpGlobals->wLastUnequippedItem = 0;
                  }
               }
            }
            else
            {
               if (PAL_SkillRedesignEnabled() &&
                   !PAL_SkillRoleHasDualWeaponSlot(w) &&
                   PAL_SkillIsItemWeaponForRole(wItem, w))
               {
                  // Enforce Xiaoyao single-weapon invariant if his previous sword was sheathed
                  PAL_SkillClearXiaoyaoStowedWeapon();
               }

               //
               // Run the equip script (or redesigned equip table handler for vanilla + new items)
               //
               if (!PAL_EquipTryEquipItem(wItem, w))
               {
                  gpGlobals->g.rgObject[wItem].item.wScriptOnEquip =
                     PAL_RunTriggerScript(gpGlobals->g.rgObject[wItem].item.wScriptOnEquip,
                        gpGlobals->rgParty[iCurrentPlayer].wPlayerRole);
               }
            }
         }
      }
   }
}

VOID
PAL_QuitGame(
   VOID
)
{
#if PAL_HAS_CONFIG_PAGE
	WORD wReturnValue = PAL_TripleMenu(SYSMENU_LABEL_LAUNCHSETTING);
#else
	WORD wReturnValue = PAL_ConfirmMenu(); // No config menu available
#endif
	if (wReturnValue == 1 || wReturnValue == 2)
	{
		if (wReturnValue == 2) gConfig.fLaunchSetting = TRUE;
		PAL_SaveConfig();		// Keep the fullscreen state
		AUDIO_PlayMusic(0, FALSE, 2);
		PAL_FadeOut(2);
		PAL_Shutdown(0);
	}
}
