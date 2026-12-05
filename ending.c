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

static WORD g_wCurEffectSprite = 0;
static BOOL g_fHappyEndingPlayed = FALSE;

VOID
PAL_ResetHappyEndingPlayed(
   VOID
)
{
   g_fHappyEndingPlayed = FALSE;
}

static VOID
ENDING_DrawFourHeroPortraits(
   VOID
)
{
   static const WORD c_rgRoles[4] = { 0, 1, 2, 4 };
   static const LPCWSTR c_rgszNames[4] = { L"李逍遥", L"赵灵儿", L"林月如", L"阿奴" };
   PAL_LARGE BYTE bufAvatar[PAL_RLEBUFSIZE];
   INT i;

   for (i = 0; i < 4; i++)
   {
      WORD wRole = c_rgRoles[i];
      INT cx = 46 + i * 76;
      if (gpGlobals->f.fpRGM != NULL &&
          PAL_MKFReadChunk(bufAvatar, sizeof(bufAvatar),
             gpGlobals->g.PlayerRoles.rgwAvatar[wRole], gpGlobals->f.fpRGM) > 0)
      {
         LPCBITMAPRLE bmp = (LPCBITMAPRLE)bufAvatar;
         INT bw = PAL_RLEGetWidth(bmp);
         INT bh = PAL_RLEGetHeight(bmp);
         INT px = cx - bw / 2;
         INT py = 54 - bh / 2;
         if (px < 12) px = 12;
         if (py < 18) py = 18;
         PAL_RLEBlitToSurface(bmp, gpScreen, PAL_XY(px, py));
      }
      PAL_DrawText(c_rgszNames[i], PAL_XY(cx - 24, 90),
         MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
   }
}

VOID
PAL_PlayHappyEndingSequence(
   VOID
)
/*++
  Purpose:

    Play the custom 4-hero all-survive Happy Ending sequence and credits roll,
    completely bypassing the vanilla tragedy AVIs, Ling'er death, and snow CGs.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   static const LPCWSTR c_rgszCredits[] = {
      L"《仙剑奇侠传一》",
      L"全员不死线 · 真大团圆结局",
      L"",
      L"原作致敬",
      L"大宇资讯 · 狂徒创作群",
      L"",
      L"开源引擎底座",
      L"SDLPAL Development Team",
      L"",
      L"重制企划与系统实现 (v1.1)",
      L"四系双武器流派 / 四轨补给 / 一键智能施法",
      L"五毒教五堂试炼 / 紫金葫芦三维灵葫炼化",
      L"全员存活大团圆结局",
      L"",
      L"李逍遥 · 赵灵儿 · 林月如 · 阿奴",
      L"并肩同行，再无遗憾",
      L"",
      L"感谢游玩！"
   };
   const INT nCreditLines = (INT)(sizeof(c_rgszCredits) / sizeof(c_rgszCredits[0]));
   INT yOffset, totalScroll;

   if (g_fHappyEndingPlayed)
   {
      return;
   }
   g_fHappyEndingPlayed = TRUE;

   if (gpScreen == NULL || gpGlobals == NULL)
   {
      return;
   }

   AUDIO_PlayMusic(0, FALSE, 1);
   PAL_FadeOut(1);

   PAL_SetPalette(0, FALSE);
   if (!AUDIO_PlayCDTrack(13))
   {
      AUDIO_PlayMusic(9, TRUE, 1);
   }

   // Act 1, Screen 1: Four Heroes All-Survive Reunion
   VIDEO_FillRect(gpScreen, NULL, 0x00);
   PAL_CreateBoxWithShadow(PAL_XY(8, 12), 10, 17, 0, FALSE, 0);
   ENDING_DrawFourHeroPortraits();
   PAL_DrawText(L"水魔兽魔气消散，洪水退尽见晴空。", PAL_XY(32, 118), MENUITEM_COLOR, TRUE, FALSE, FALSE);
   PAL_DrawText(L"灵儿力竭昏厥却平安生还，众人相拥而泣。", PAL_XY(24, 138), MENUITEM_COLOR, TRUE, FALSE, FALSE);
   PAL_DrawText(L"四道剑光与灵辉交映，这一世终得圆满。", PAL_XY(28, 158), MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
   PAL_DrawText(L"按 Enter / Space 继续", PAL_XY(180, 176), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
   PAL_FadeIn(0, FALSE, 1);
   PAL_WaitForKey(0);

   // Act 1, Screen 2: Epilogue Promise
   VIDEO_FillRect(gpScreen, NULL, 0x00);
   PAL_CreateBoxWithShadow(PAL_XY(8, 12), 10, 17, 0, FALSE, 0);
   ENDING_DrawFourHeroPortraits();
   PAL_DrawText(L"昔日一句『吃到老、玩到老』的约定，", PAL_XY(32, 118), MENUITEM_COLOR, TRUE, FALSE, FALSE);
   PAL_DrawText(L"自余杭客栈起笔，经锁妖塔与南诏风雨，", PAL_XY(28, 138), MENUITEM_COLOR, TRUE, FALSE, FALSE);
   PAL_DrawText(L"终化作四人不离不弃的万里同行。", PAL_XY(36, 158), MENUITEM_COLOR_CONFIRMED, TRUE, FALSE, FALSE);
   PAL_DrawText(L"按 Enter / Space 观看鸣谢", PAL_XY(164, 176), DESCTEXT_COLOR, TRUE, FALSE, FALSE);
   VIDEO_UpdateScreen(NULL);
   PAL_WaitForKey(0);

   // Act 2: Credits Roll
   totalScroll = 200 + nCreditLines * 22 + 40;
   PAL_ClearKeyState();
   for (yOffset = 0; yOffset <= totalScroll; yOffset += 2)
   {
      INT i;
      PAL_ProcessEvent();
      if (PAL_IsFastForwarding() || (g_InputState.dwKeyPress & (kKeyMenu | kKeySearch)))
      {
         break;
      }

      VIDEO_FillRect(gpScreen, NULL, 0x00);
      for (i = 0; i < nCreditLines; i++)
      {
         INT py = 200 + i * 22 - yOffset;
         if (py >= -18 && py <= 200 && c_rgszCredits[i][0] != L'\0')
         {
            INT tw = PAL_TextWidth(c_rgszCredits[i]);
            INT px = (320 - tw) / 2;
            BYTE bCol = (i <= 1 || i >= nCreditLines - 4) ? MENUITEM_COLOR_CONFIRMED : MENUITEM_COLOR;
            if (px < 4) px = 4;
            PAL_DrawText(c_rgszCredits[i], PAL_XY(px, py), bCol, TRUE, FALSE, FALSE);
         }
      }
      VIDEO_UpdateScreen(NULL);
      PAL_CutsceneDelay(45);
   }

   PAL_ClearKeyState();
   AUDIO_PlayMusic(0, FALSE, 2);
   PAL_FadeOut(2);
}

VOID
PAL_EndingSetEffectSprite(
   WORD         wSpriteNum
)
/*++
  Purpose:

    Set the effect sprite of the ending.

  Parameters:

    [IN]  wSpriteNum - the number of the sprite.

  Return value:

    None.

--*/
{
   g_wCurEffectSprite = wSpriteNum;
}

VOID
PAL_ShowFBP(
   WORD         wChunkNum,
   WORD         wFade
)
/*++
  Purpose:

    Draw an FBP picture to the screen.

  Parameters:

    [IN]  wChunkNum - number of chunk in fbp.mkf file.

    [IN]  wFade - fading speed of showing the picture.

  Return value:

    None.

--*/
{
   PAL_LARGE BYTE            buf[320 * 200];
   PAL_LARGE BYTE            bufSprite[320 * 200];
   const int                 rgIndex[6] = {0, 3, 1, 5, 2, 4};
   int                       i, j;

   if (PAL_MKFDecompressChunk(buf, 320 * 200, wChunkNum, gpGlobals->f.fpFBP) <= 0)
   {
      memset(buf, 0, sizeof(buf));
   }

   if (g_wCurEffectSprite != 0)
   {
      PAL_MKFDecompressChunk(bufSprite, 320 * 200, g_wCurEffectSprite, gpGlobals->f.fpMGO);
   }

   if (wFade)
   {
      SDL_Surface *p = VIDEO_CreateCompatibleSurface(gpScreen);

      wFade++;
      wFade *= 10;

      PAL_FBPBlitToSurface(buf, p);
      VIDEO_BackupScreen(gpScreen);

      for (i = 0; i < 16; i++)
      {
         for (j = 0; j < 6; j++)
         {
            PAL_ProcessEvent();
            if (PAL_IsFastForwarding())
            {
               i = 16;
               break;
            }

            //
            // Blend the pixels in the 2 buffers, and put the result into the
            // backup buffer
            //
            VIDEO_CrossFadeStep(p, gpScreenBak, rgIndex[j], i > 0);

			VIDEO_RestoreScreen(gpScreen);

            if (g_wCurEffectSprite != 0)
            {
               int f = SDL_GetTicks() / 150;
               PAL_RLEBlitToSurface(PAL_SpriteGetFrame(bufSprite, f % PAL_SpriteGetNumFrames(bufSprite)),
                  gpScreen, PAL_XY(0, 0));
            }

            VIDEO_UpdateScreen(NULL);
            PAL_CutsceneDelay(wFade);
         }
      }

	  VIDEO_FreeSurface(p);
   }

   //
   // HACKHACK: to make the ending show correctly
   //
   if (wChunkNum != (gConfig.fIsWIN95 ? 68 : 49))
   {
      PAL_FBPBlitToSurface(buf, gpScreen);
   }

   VIDEO_UpdateScreen(NULL);
}

VOID
PAL_ScrollFBP(
   WORD         wChunkNum,
   WORD         wScrollSpeed,
   BOOL         fScrollDown
)
/*++
  Purpose:

    Scroll up an FBP picture to the screen.

  Parameters:

    [IN]  wChunkNum - number of chunk in fbp.mkf file.

    [IN]  wScrollSpeed - scrolling speed of showing the picture.

    [IN]  fScrollDown - TRUE if scroll down, FALSE if scroll up.

  Return value:

    None.

--*/
{
   SDL_Surface          *p;
   PAL_LARGE BYTE        buf[320 * 200];
   PAL_LARGE BYTE        bufSprite[320 * 200];
   int                   i, l;
   SDL_Rect              rect, dstrect;

   if (PAL_MKFDecompressChunk(buf, 320 * 200, wChunkNum, gpGlobals->f.fpFBP) <= 0)
   {
      return;
   }

   if (g_wCurEffectSprite != 0)
   {
      PAL_MKFDecompressChunk(bufSprite, 320 * 200, g_wCurEffectSprite, gpGlobals->f.fpMGO);
   }

   p = VIDEO_CreateCompatibleSurface(gpScreen);

   if (p == NULL)
   {
      return;
   }

   VIDEO_BackupScreen(gpScreen);
   PAL_FBPBlitToSurface(buf, p);

   if (wScrollSpeed == 0)
   {
      wScrollSpeed = 1;
   }

   rect.x = 0;
   rect.w = 320;
   dstrect.x = 0;
   dstrect.w = 320;

   for (l = 0; l < 220; l++)
   {
      PAL_ProcessEvent();
      if (PAL_IsFastForwarding())
      {
         if (gpGlobals->fNeedToFadeIn)
         {
            PAL_SetPalette(gpGlobals->wNumPalette, gpGlobals->fNightPalette);
            gpGlobals->fNeedToFadeIn = FALSE;
            VIDEO_UpdateSurfacePalette(p);
         }
         break;
      }

      i = l;
      if (i > 200)
      {
         i = 200;
      }

      if (fScrollDown)
      {
         rect.y = 0;
         dstrect.y = i;
         rect.h = 200 - i;
         dstrect.h = 200 - i;
      }
      else
      {
         rect.y = i;
         dstrect.y = 0;
         rect.h = 200 - i;
         dstrect.h = 200 - i;
      }

      VIDEO_CopySurface(gpScreenBak, &rect, gpScreen, &dstrect);

      if (fScrollDown)
      {
         rect.y = 200 - i;
         dstrect.y = 0;
         rect.h = i;
         dstrect.h = i;
      }
      else
      {
         rect.y = 0;
         dstrect.y = 200 - i;
         rect.h = i;
         dstrect.h = i;
      }

	  VIDEO_CopySurface(p, &rect, gpScreen, &dstrect);

      PAL_ApplyWave(gpScreen);

      if (g_wCurEffectSprite != 0)
      {
         int f = SDL_GetTicks() / 150;
         PAL_RLEBlitToSurface(PAL_SpriteGetFrame(bufSprite, f % PAL_SpriteGetNumFrames(bufSprite)),
            gpScreen, PAL_XY(0, 0));
      }

      VIDEO_UpdateScreen(NULL);

      if (gpGlobals->fNeedToFadeIn)
      {
         PAL_FadeIn(gpGlobals->wNumPalette, gpGlobals->fNightPalette, 1);
         gpGlobals->fNeedToFadeIn = FALSE;
         VIDEO_UpdateSurfacePalette(p);
      }

      PAL_CutsceneDelay(800 / wScrollSpeed);
   }

   VIDEO_CopyEntireSurface(p, gpScreen);
   VIDEO_FreeSurface(p);
   VIDEO_UpdateScreen(NULL);
}

VOID
PAL_EndingAnimation(
   VOID
)
/*++
  Purpose:

    Show the ending animation.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   LPBYTE            buf;
   LPBYTE            bufGirl;
   SDL_Surface      *pUpper;
   SDL_Surface      *pLower;
   SDL_Rect          srcrect, dstrect;

   int               yPosGirl = 180;
   int               i;

   if (PAL_StoryShouldUseHappyEnding())
   {
      return;
   }

   buf = (LPBYTE)UTIL_calloc(1, 64000);
   bufGirl = (LPBYTE)UTIL_calloc(1, 6000);

   pUpper = VIDEO_CreateCompatibleSurface(gpScreen);
   pLower = VIDEO_CreateCompatibleSurface(gpScreen);

   PAL_MKFDecompressChunk(buf, 64000, gConfig.fIsWIN95 ? 69 : 61, gpGlobals->f.fpFBP);
   PAL_FBPBlitToSurface(buf, pUpper);

   PAL_MKFDecompressChunk(buf, 64000, gConfig.fIsWIN95 ? 70 : 62, gpGlobals->f.fpFBP);
   PAL_FBPBlitToSurface(buf, pLower);

   PAL_MKFDecompressChunk(buf, 64000, 571, gpGlobals->f.fpMGO);
   PAL_MKFDecompressChunk(bufGirl, 6000, 572, gpGlobals->f.fpMGO);

   srcrect.x = 0;
   dstrect.x = 0;
   srcrect.w = 320;
   dstrect.w = 320;

   gpGlobals->wScreenWave = 2;

   for (i = 0; i < 400; i++)
   {
      PAL_ProcessEvent();
      if (PAL_IsFastForwarding())
      {
         if (gpGlobals->fNeedToFadeIn)
         {
            PAL_SetPalette(gpGlobals->wNumPalette, gpGlobals->fNightPalette);
            gpGlobals->fNeedToFadeIn = FALSE;
         }
         break;
      }

      //
      // Draw the background
      //
      srcrect.y = 0;
      srcrect.h = 200 - i / 2;

      dstrect.y = i / 2;
      dstrect.h = 200 - i / 2;

	  VIDEO_CopySurface(pLower, &srcrect, gpScreen, &dstrect);

      srcrect.y = 200 - i / 2;
      srcrect.h = i / 2;

      dstrect.y = 0;
      dstrect.h = i / 2;

	  VIDEO_CopySurface(pUpper, &srcrect, gpScreen, &dstrect);

      PAL_ApplyWave(gpScreen);

      //
      // Draw the beast
      //
      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(buf, 0), gpScreen, PAL_XY(0, -400 + i));
	  PAL_RLEBlitToSurface(PAL_SpriteGetFrame(buf, 1), gpScreen, PAL_XY(0, -200 + i));
      //
      // Draw the girl
      //
      yPosGirl -= i & 1;
      if (yPosGirl < 80)
      {
         yPosGirl = 80;
      }

      PAL_RLEBlitToSurface(PAL_SpriteGetFrame(bufGirl, (SDL_GetTicks() / 50) % 4),
         gpScreen, PAL_XY(220, yPosGirl));

      //
      // Update the screen
      //
      VIDEO_UpdateScreen(NULL);
      if (gpGlobals->fNeedToFadeIn)
      {
         PAL_FadeIn(gpGlobals->wNumPalette, gpGlobals->fNightPalette, 1);
         gpGlobals->fNeedToFadeIn = FALSE;
         VIDEO_UpdateSurfacePalette(pUpper);
         VIDEO_UpdateSurfacePalette(pLower);
      }

      PAL_CutsceneDelay(50);
   }

   gpGlobals->wScreenWave = 0;

   VIDEO_FreeSurface(pUpper);
   VIDEO_FreeSurface(pLower);

   free(buf);
   free(bufGirl);
}

VOID
PAL_EndingScreen(
   VOID
)
/*++
 Purpose:
 
   Show the ending screen for Win95 version.

 Parameters:

   None.

 Return value:

   None.

--*/
{
   if (PAL_StoryShouldUseHappyEnding())
   {
      PAL_PlayHappyEndingSequence();
      return;
   }

    //
    // Use AVI & WIN95's music if we can
	// Otherwise, simulate the ending of DOS version
	//
	BOOL avi_played = PAL_PlayAVI("4.avi");

	if (!(avi_played = PAL_PlayAVI("5.avi")))
	{
		BOOL win_music = AUDIO_PlayCDTrack(12);

		if (!win_music) AUDIO_PlayMusic(0x1a, TRUE, 0);
		PAL_RNGPlay(gpGlobals->iCurPlayingRNG, 110, 150, 7);
		PAL_RNGPlay(gpGlobals->iCurPlayingRNG, 151, -1, 9);

		PAL_FadeOut(2);

		if (!win_music) AUDIO_PlayMusic(0x19, TRUE, 0);

		PAL_ShowFBP(75, 0);
		PAL_FadeIn(5, FALSE, 1);
		PAL_ScrollFBP(74, 0xf, TRUE);

		PAL_FadeOut(1);

		VIDEO_FillRect(gpScreen, NULL, 0);
		gpGlobals->wNumPalette = 4;
		gpGlobals->fNeedToFadeIn = TRUE;
		PAL_EndingAnimation();

		if (!win_music) AUDIO_PlayMusic(0, FALSE, 2);
		PAL_ColorFade(7, 15, FALSE);

		if (!win_music && !AUDIO_PlayCDTrack(2))
		{
			AUDIO_PlayMusic(0x11, TRUE, 0);
		}

		VIDEO_FillRect(gpScreen, NULL, 0);
		PAL_SetPalette(0, FALSE);
		PAL_RNGPlay(0xb, 0, -1, 7);

		PAL_FadeOut(2);

		VIDEO_FillRect(gpScreen, NULL, 0);
		gpGlobals->wNumPalette = 8;
		gpGlobals->fNeedToFadeIn = TRUE;
		PAL_RNGPlay(10, 0, -1, 6);

		PAL_EndingSetEffectSprite(0);
		PAL_ShowFBP(77, 10);

		VIDEO_BackupScreen(gpScreen);

		PAL_EndingSetEffectSprite(0x27b);
		PAL_ShowFBP(76, 7);

		PAL_SetPalette(5, FALSE);
		PAL_ShowFBP(73, 7);
		PAL_ScrollFBP(72, 0xf, TRUE);

		PAL_ShowFBP(71, 7);
		PAL_ShowFBP(68, 7);

		PAL_EndingSetEffectSprite(0);
		PAL_ShowFBP(68, 6);

		PAL_WaitForKey(0);
		AUDIO_PlayMusic(0, FALSE, 1);
		PAL_CutsceneDelay(500);
	}

	if (!PAL_PlayAVI("6.avi"))
	{
		if (avi_played)
		{
			gpGlobals->fNeedToFadeIn = FALSE;
			PAL_SetPalette(5, FALSE);
			PAL_EndingSetEffectSprite(0);
		}

		if (!AUDIO_PlayCDTrack(13))
		{
			AUDIO_PlayMusic(9, TRUE, 0);
		}

		PAL_ScrollFBP(67, 0xf, TRUE);
		PAL_ScrollFBP(66, 0xf, TRUE);
		PAL_ScrollFBP(65, 0xf, TRUE);
		PAL_ScrollFBP(64, 0xf, TRUE);
		PAL_ScrollFBP(63, 0xf, TRUE);
		PAL_ScrollFBP(62, 0xf, TRUE);
		PAL_ScrollFBP(61, 0xf, TRUE);
		PAL_ScrollFBP(60, 0xf, TRUE);
		PAL_ScrollFBP(59, 0xf, TRUE);

		AUDIO_PlayMusic(0, FALSE, 6);
		PAL_FadeOut(3);
	}
}
