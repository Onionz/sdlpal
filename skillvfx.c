/* -*- mode: c; tab-width: 4; c-basic-offset: 4; c-file-style: "linux" -*- */
//
// Copyright (c) 2026, SDLPAL contributors.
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

#if !PAL_HAS_GLSL
#define SDL_STBIMAGE_IMPLEMENTATION
#endif
#include "SDL_stbimage.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define VFX_SCREEN_W           320
#define VFX_SCREEN_H           200
#define VFX_TRANSPARENT_KEY    0xFF
#define VFX_SUMMON_MAX_W       138
#define VFX_SUMMON_MAX_H       148

// =========================================================================
// Palette Matching & Color Resolution
// =========================================================================

static BYTE
VFX_FindNearestPaletteColor(
   const SDL_Color *rgPalette,
   INT              r,
   INT              g,
   INT              b
)
{
   INT i;
   INT iBest = 0;
   INT iBestDist = INT_MAX;

   for (i = 0; i < 255; i++)
   {
      INT dr = (INT)rgPalette[i].r - r;
      INT dg = (INT)rgPalette[i].g - g;
      INT db = (INT)rgPalette[i].b - b;
      INT iDist = dr * dr * 2 + dg * dg * 4 + db * db * 3;
      if (iDist < iBestDist)
      {
         iBestDist = iDist;
         iBest = i;
      }
   }
   return (BYTE)iBest;
}

VOID
PAL_SkillVfxMatchColors(
   const SDL_Color *rgPalette,
   SKILLVFXCOLORS  *lpColors
)
{
   if (lpColors == NULL)
   {
      return;
   }

   if (rgPalette == NULL)
   {
      lpColors->bWhite        = 0x4F;
      lpColors->bBrightYellow = 0x2F;
      lpColors->bGold         = 0x2D;
      lpColors->bAmber        = 0x2A;
      lpColors->bBronze       = 0x27;
      lpColors->bDarkBronze   = 0x24;
      lpColors->bBrightRed    = 0x1F;
      lpColors->bCrimson      = 0x1B;
      lpColors->bDarkRed      = 0x16;
      lpColors->bCyanWhite    = 0x8F;
      lpColors->bBrightCyan   = 0x8D;
      lpColors->bJade         = 0x8A;
      lpColors->bDeepJade     = 0x87;
      lpColors->bDarkGreen    = 0x84;
      lpColors->bSkyBlue      = 0x7D;
      lpColors->bRoyalBlue    = 0x79;
      lpColors->bDeepBlue     = 0x75;
      lpColors->bViolet       = 0x6C;
      lpColors->bPurple       = 0x68;
      lpColors->bSilver       = 0x4D;
      lpColors->bLightGray    = 0x4A;
      lpColors->bDarkGray     = 0x45;
      lpColors->bBlack        = 0x00;
      lpColors->bBrown        = 0x36;
      lpColors->bDarkBrown    = 0x33;
      return;
   }

   lpColors->bWhite        = VFX_FindNearestPaletteColor(rgPalette, 250, 250, 245);
   lpColors->bBrightYellow = VFX_FindNearestPaletteColor(rgPalette, 255, 245, 160);
   lpColors->bGold         = VFX_FindNearestPaletteColor(rgPalette, 245, 200, 65);
   lpColors->bAmber        = VFX_FindNearestPaletteColor(rgPalette, 215, 145, 35);
   lpColors->bBronze       = VFX_FindNearestPaletteColor(rgPalette, 175, 118, 52);
   lpColors->bDarkBronze   = VFX_FindNearestPaletteColor(rgPalette, 115, 72, 28);
   lpColors->bBrightRed    = VFX_FindNearestPaletteColor(rgPalette, 250, 95, 75);
   lpColors->bCrimson      = VFX_FindNearestPaletteColor(rgPalette, 205, 35, 30);
   lpColors->bDarkRed      = VFX_FindNearestPaletteColor(rgPalette, 125, 18, 18);
   lpColors->bCyanWhite    = VFX_FindNearestPaletteColor(rgPalette, 210, 252, 238);
   lpColors->bBrightCyan   = VFX_FindNearestPaletteColor(rgPalette, 115, 235, 195);
   lpColors->bJade         = VFX_FindNearestPaletteColor(rgPalette, 52, 188, 128);
   lpColors->bDeepJade     = VFX_FindNearestPaletteColor(rgPalette, 28, 132, 88);
   lpColors->bDarkGreen    = VFX_FindNearestPaletteColor(rgPalette, 18, 78, 52);
   lpColors->bSkyBlue      = VFX_FindNearestPaletteColor(rgPalette, 135, 210, 250);
   lpColors->bRoyalBlue    = VFX_FindNearestPaletteColor(rgPalette, 55, 118, 220);
   lpColors->bDeepBlue     = VFX_FindNearestPaletteColor(rgPalette, 28, 58, 135);
   lpColors->bViolet       = VFX_FindNearestPaletteColor(rgPalette, 190, 120, 230);
   lpColors->bPurple       = VFX_FindNearestPaletteColor(rgPalette, 125, 55, 165);
   lpColors->bSilver       = VFX_FindNearestPaletteColor(rgPalette, 212, 220, 228);
   lpColors->bLightGray    = VFX_FindNearestPaletteColor(rgPalette, 152, 158, 166);
   lpColors->bDarkGray     = VFX_FindNearestPaletteColor(rgPalette, 82, 84, 88);
   lpColors->bBlack        = VFX_FindNearestPaletteColor(rgPalette, 14, 14, 16);
   lpColors->bBrown        = VFX_FindNearestPaletteColor(rgPalette, 142, 92, 48);
   lpColors->bDarkBrown    = VFX_FindNearestPaletteColor(rgPalette, 82, 48, 24);
}

// =========================================================================
// PAL Native RLE Sprite Encoder & RGBA Summon Loader
// =========================================================================

LPCSTR
PAL_SkillVfxGetSummonFilename(
   SKILLID         skillId
)
{
   switch (skillId)
   {
   case kSkillXY_TalismanUlt: return "summon_daozun.png";
   case kSkillXY_QigongUlt:   return "summon_douzun.png";
   case kSkillYR_WhipUlt:     return "summon_xuannv.png";
   case kSkillYR_ThrowUlt:    return "summon_caishen.png";
   case kSkillLE_SnakeUlt:    return "summon_nvwa.png";
   case kSkillLE_HolyUlt:     return "summon_shengling.png";
   case kSkillAN_PoisonUlt:   return "summon_dushen.png";
   case kSkillAN_GuUlt:       return "summon_gushen.png";
   case kSkillAN_BladeUlt:    return "summon_miaozu.png";
   default:                   return NULL;
   }
}

LPSPRITE
PAL_SkillVfxEncodeMultiFrameSprite(
   const BYTE *const *rgIndexedPixels,
   const INT       *rgWidths,
   const INT       *rgHeights,
   INT              iFrameCount,
   BYTE             bTransparentKey
)
{
   size_t maxOutSize;
   LPBYTE lpOut;
   size_t pos;
   INT    f;

   if (rgIndexedPixels == NULL || rgWidths == NULL || rgHeights == NULL ||
       iFrameCount <= 0 || iFrameCount > 16)
   {
      return NULL;
   }

   maxOutSize = (size_t)(iFrameCount + 1) * 2 + 32;
   for (f = 0; f < iFrameCount; f++)
   {
      if (rgIndexedPixels[f] == NULL || rgWidths[f] <= 0 || rgHeights[f] <= 0 ||
          rgWidths[f] > 320 || rgHeights[f] > 200)
      {
         return NULL;
      }
      maxOutSize += 6 + (size_t)rgWidths[f] * (size_t)rgHeights[f] * 2;
   }

   lpOut = (LPBYTE)UTIL_malloc(maxOutSize);
   if (lpOut == NULL)
   {
      return NULL;
   }
   memset(lpOut, 0, (size_t)(iFrameCount + 1) * 2);

   // Header occupies (iFrameCount + 1) WORDs so WORD[0] = iFrameCount + 1,
   // PAL_SpriteGetNumFrames(lpOut) == WORD[0] - 1 == iFrameCount, and frame 0 starts at 2*(iFrameCount+1).
   pos = (size_t)(iFrameCount + 1) * 2;

   for (f = 0; f < iFrameCount; f++)
   {
      const BYTE *pix = rgIndexedPixels[f];
      INT         w = rgWidths[f];
      INT         h = rgHeights[f];
      INT         totalPixels = w * h;
      INT         maxTransRun = (w < 127) ? w : 127;
      INT         idx = 0;
      WORD        wOff;

      if (maxTransRun < 1) maxTransRun = 1;
      if (pos & 1) lpOut[pos++] = 0; // PAL sprite offsets are stored in WORDs (2-byte aligned)

      // Guard against 16-bit WORD offset overflow (> 131070 bytes)
      if ((pos >> 1) > 0xFFFF)
      {
         free(lpOut);
         return NULL;
      }
      wOff = (WORD)(pos >> 1);
      lpOut[f * 2]     = (BYTE)(wOff & 0xFF);
      lpOut[f * 2 + 1] = (BYTE)((wOff >> 8) & 0xFF);

      // Frame RLE header: width, height
      lpOut[pos++] = (BYTE)(w & 0xFF);
      lpOut[pos++] = (BYTE)((w >> 8) & 0xFF);
      lpOut[pos++] = (BYTE)(h & 0xFF);
      lpOut[pos++] = (BYTE)((h >> 8) & 0xFF);

      while (idx < totalPixels)
      {
         if (pix[idx] == bTransparentKey)
         {
            INT run = 0;
            while (idx + run < totalPixels &&
                   pix[idx + run] == bTransparentKey &&
                   run < maxTransRun)
            {
               run++;
            }
            lpOut[pos++] = (BYTE)(0x80 | run);
            idx += run;
         }
         else
         {
            INT run = 0;
            while (idx + run < totalPixels &&
                   pix[idx + run] != bTransparentKey &&
                   run < 127)
            {
               run++;
            }
            lpOut[pos++] = (BYTE)run;
            memcpy(&lpOut[pos], &pix[idx], (size_t)run);
            pos += (size_t)run;
            idx += run;
         }
      }
   }

   if (pos & 1) lpOut[pos++] = 0;
   if ((pos >> 1) <= 0xFFFF)
   {
      WORD wEnd = (WORD)(pos >> 1);
      lpOut[iFrameCount * 2]     = (BYTE)(wEnd & 0xFF);
      lpOut[iFrameCount * 2 + 1] = (BYTE)((wEnd >> 8) & 0xFF);
   }

   return (LPSPRITE)lpOut;
}

LPSPRITE
PAL_SkillVfxEncodeSingleFrameSprite(
   const BYTE      *lpIndexedPixels,
   INT              iWidth,
   INT              iHeight,
   BYTE             bTransparentKey
)
{
   return PAL_SkillVfxEncodeMultiFrameSprite(
      &lpIndexedPixels, &iWidth, &iHeight, 1, bTransparentKey);
}

static BOOL
VFX_QuantizeRGBAFrame(
   const BYTE      *lpRGBA,
   INT              iSrcW,
   INT              iSrcH,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette,
   LPBYTE          *pOutIndexed,
   INT             *pOutW,
   INT             *pOutH
)
{
   INT    minX, minY, maxX, maxY;
   INT    x, y, cropW, cropH, outW, outH;
   DOUBLE scale;
   LPBYTE indexed;

   if (lpRGBA == NULL || iSrcW <= 0 || iSrcH <= 0 || iMaxW <= 0 || iMaxH <= 0)
   {
      return FALSE;
   }

   minX = iSrcW; minY = iSrcH; maxX = -1; maxY = -1;
   for (y = 0; y < iSrcH; y++)
   {
      for (x = 0; x < iSrcW; x++)
      {
         if (lpRGBA[(y * iSrcW + x) * 4 + 3] >= 128)
         {
            if (x < minX) minX = x;
            if (x > maxX) maxX = x;
            if (y < minY) minY = y;
            if (y > maxY) maxY = y;
         }
      }
   }
   if (maxX < minX || maxY < minY)
   {
      return FALSE;
   }

   cropW = maxX - minX + 1;
   cropH = maxY - minY + 1;
   scale = (DOUBLE)iMaxW / (DOUBLE)cropW;
   if ((DOUBLE)iMaxH / (DOUBLE)cropH < scale) scale = (DOUBLE)iMaxH / (DOUBLE)cropH;
   if (scale > 1.0) scale = 1.0;

   outW = (INT)(cropW * scale + 0.5);
   outH = (INT)(cropH * scale + 0.5);
   if (outW < 1) outW = 1;
   if (outH < 1) outH = 1;
   if (outW > iMaxW) outW = iMaxW;
   if (outH > iMaxH) outH = iMaxH;

   indexed = (LPBYTE)UTIL_malloc((size_t)outW * (size_t)outH);
   if (indexed == NULL)
   {
      return FALSE;
   }

   for (y = 0; y < outH; y++)
   {
      INT sy0 = minY + (INT)floor((DOUBLE)y / scale);
      INT sy1 = minY + (INT)ceil((DOUBLE)(y + 1) / scale);
      if (sy1 <= sy0) sy1 = sy0 + 1;
      if (sy1 > maxY + 1) sy1 = maxY + 1;

      for (x = 0; x < outW; x++)
      {
         INT sx0 = minX + (INT)floor((DOUBLE)x / scale);
         INT sx1 = minX + (INT)ceil((DOUBLE)(x + 1) / scale);
         INT sy, sx;
         INT sumR = 0, sumG = 0, sumB = 0, opaque = 0, total = 0;

         if (sx1 <= sx0) sx1 = sx0 + 1;
         if (sx1 > maxX + 1) sx1 = maxX + 1;

         for (sy = sy0; sy < sy1; sy++)
         {
            for (sx = sx0; sx < sx1; sx++)
            {
               const BYTE *p = &lpRGBA[(sy * iSrcW + sx) * 4];
               total++;
               if (p[3] >= 128)
               {
                  sumR += p[0]; sumG += p[1]; sumB += p[2];
                  opaque++;
               }
            }
         }

         if (opaque > 0 && opaque * 2 >= total)
         {
            INT r = sumR / opaque;
            INT g = sumG / opaque;
            INT b = sumB / opaque;
            indexed[y * outW + x] = (rgPalette != NULL)
               ? VFX_FindNearestPaletteColor(rgPalette, r, g, b)
               : (BYTE)((r + g + b) / 48 + 1);
         }
         else
         {
            indexed[y * outW + x] = VFX_TRANSPARENT_KEY;
         }
      }
   }

   *pOutIndexed = indexed;
   *pOutW = outW;
   *pOutH = outH;
   return TRUE;
}

LPSPRITE
PAL_SkillVfxBuildSpriteFromRGBA(
   const BYTE      *lpRGBA,
   INT              iSrcW,
   INT              iSrcH,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
)
{
   LPBYTE   indexed = NULL;
   INT      outW = 0, outH = 0;
   LPSPRITE spr;

   if (!VFX_QuantizeRGBAFrame(lpRGBA, iSrcW, iSrcH, iMaxW, iMaxH, rgPalette, &indexed, &outW, &outH))
   {
      return NULL;
   }

   spr = PAL_SkillVfxEncodeSingleFrameSprite(indexed, outW, outH, VFX_TRANSPARENT_KEY);
   free(indexed);
   return spr;
}

static FILE *
VFX_OpenSubdirAssetFile(
   LPCSTR          szSubdir,
   LPCSTR          szRelFile
)
{
   char  szPath[512];
   FILE *fp = NULL;

   if (szSubdir == NULL || szRelFile == NULL)
   {
      return NULL;
   }

   // 1. <ExecutableDir>/<subdir>/<name>
   if (gExecutablePath[0] != '\0')
   {
      char szExeDir[PAL_MAX_PATH];
      char *pSlash;
      strncpy(szExeDir, gExecutablePath, sizeof(szExeDir) - 1);
      szExeDir[sizeof(szExeDir) - 1] = '\0';
      pSlash = strrchr(szExeDir, '\\');
      {
         char *pSlash2 = strrchr(szExeDir, '/');
         if (pSlash2 != NULL && (pSlash == NULL || pSlash2 > pSlash))
         {
            pSlash = pSlash2;
         }
      }
      if (pSlash != NULL)
      {
         *pSlash = '\0';
         snprintf(szPath, sizeof(szPath), "%s/%s/%s", szExeDir, szSubdir, szRelFile);
         fp = fopen(szPath, "rb");
         if (fp != NULL) return fp;
      }
   }

   // 2. ./<subdir>/<name>
   snprintf(szPath, sizeof(szPath), "%s/%s", szSubdir, szRelFile);
   fp = fopen(szPath, "rb");
   if (fp != NULL) return fp;

   // 2b. ./assets/<subdir>/<name> and ../assets/<subdir>/<name>
   snprintf(szPath, sizeof(szPath), "assets/%s/%s", szSubdir, szRelFile);
   fp = fopen(szPath, "rb");
   if (fp != NULL) return fp;

   snprintf(szPath, sizeof(szPath), "../assets/%s/%s", szSubdir, szRelFile);
   fp = fopen(szPath, "rb");
   if (fp != NULL) return fp;

   if (gExecutablePath[0] != '\0')
   {
      char szExeDir[PAL_MAX_PATH];
      char *pSlash;
      strncpy(szExeDir, gExecutablePath, sizeof(szExeDir) - 1);
      szExeDir[sizeof(szExeDir) - 1] = '\0';
      pSlash = strrchr(szExeDir, '\\');
      {
         char *pSlash2 = strrchr(szExeDir, '/');
         if (pSlash2 != NULL && (pSlash == NULL || pSlash2 > pSlash))
         {
            pSlash = pSlash2;
         }
      }
      if (pSlash != NULL)
      {
         *pSlash = '\0';
         snprintf(szPath, sizeof(szPath), "%s/../assets/%s/%s", szExeDir, szSubdir, szRelFile);
         fp = fopen(szPath, "rb");
         if (fp != NULL) return fp;
      }
   }

   // 2. ./build/<subdir>/<name>
   snprintf(szPath, sizeof(szPath), "build/%s/%s", szSubdir, szRelFile);
   fp = fopen(szPath, "rb");
   if (fp != NULL) return fp;

   // 3. <GamePath>/<subdir>/<name>
   if (gConfig.pszGamePath != NULL && gConfig.pszGamePath[0] != '\0')
   {
      snprintf(szPath, sizeof(szPath), "%s/%s/%s", gConfig.pszGamePath, szSubdir, szRelFile);
      fp = fopen(szPath, "rb");
      if (fp != NULL) return fp;
   }

   // 4. <SavePath>/../<subdir>/<name>
   if (gConfig.pszSavePath != NULL && gConfig.pszSavePath[0] != '\0')
   {
      snprintf(szPath, sizeof(szPath), "%s/../%s/%s", gConfig.pszSavePath, szSubdir, szRelFile);
      fp = fopen(szPath, "rb");
      if (fp != NULL) return fp;
   }

   return NULL;
}

static LPSPRITE
VFX_BuildProceduralFallbackSummon(
   SKILLID         skillId,
   const SKILLVFXCOLORS *c
)
{
   const INT w = 96, h = 112;
   LPBYTE buf = (LPBYTE)UTIL_malloc((size_t)w * (size_t)h);
   BYTE primary = c->bGold, secondary = c->bWhite, accent = c->bAmber;
   INT x, y;
   LPSPRITE spr;

   if (buf == NULL) return NULL;
   memset(buf, VFX_TRANSPARENT_KEY, (size_t)w * (size_t)h);

   switch (skillId)
   {
   case kSkillXY_TalismanUlt: primary = c->bViolet; secondary = c->bGold; accent = c->bSkyBlue; break;
   case kSkillXY_QigongUlt:   primary = c->bRoyalBlue; secondary = c->bGold; accent = c->bWhite; break;
   case kSkillYR_WhipUlt:     primary = c->bCrimson; secondary = c->bGold; accent = c->bWhite; break;
   case kSkillYR_ThrowUlt:    primary = c->bCrimson; secondary = c->bBrightYellow; accent = c->bGold; break;
   case kSkillLE_SnakeUlt:    primary = c->bJade; secondary = c->bCyanWhite; accent = c->bDeepJade; break;
   case kSkillLE_HolyUlt:     primary = c->bCrimson; secondary = c->bBrightCyan; accent = c->bWhite; break;
   case kSkillAN_PoisonUlt:   primary = c->bPurple; secondary = c->bJade; accent = c->bCrimson; break;
   case kSkillAN_GuUlt:       primary = c->bViolet; secondary = c->bGold; accent = c->bCrimson; break;
   case kSkillAN_BladeUlt:    primary = c->bSilver; secondary = c->bWhite; accent = c->bSkyBlue; break;
   default: break;
   }

   for (y = 0; y < h; y++)
   {
      for (x = 0; x < w; x++)
      {
         INT dx = x - w / 2;
         INT dyHead = y - 28;
         INT dyBody = y - 68;
         INT dHalo = dx * dx + dyHead * dyHead;

         if (dHalo >= 28 * 28 && dHalo <= 32 * 32)
         {
            buf[y * w + x] = secondary;
         }
         else if (dx * dx + dyHead * dyHead <= 14 * 14)
         {
            buf[y * w + x] = ((dx + dyHead) < 0) ? secondary : accent;
         }
         else if (y >= 42 && y <= 104 && abs(dx) <= 14 + (y - 42) / 3)
         {
            buf[y * w + x] = ((abs(dx) < 6) ? accent : primary);
         }
         else if (dyBody > 24 && abs(dx) <= 40 && ((x + y) & 3) == 0)
         {
            buf[y * w + x] = secondary;
         }
      }
   }

   spr = PAL_SkillVfxEncodeSingleFrameSprite(buf, w, h, VFX_TRANSPARENT_KEY);
   free(buf);
   return spr;
}

static BYTE *
VFX_LoadSubdirPNGFileRGBA(
   LPCSTR  szSubdir,
   LPCSTR  szName,
   int    *pW,
   int    *pH
)
{
   FILE   *fp = VFX_OpenSubdirAssetFile(szSubdir, szName);
   long    fsize;
   LPBYTE  fileBuf = NULL;
   BYTE   *rgba = NULL;
   int     comp = 0;

   if (fp == NULL)
   {
      return NULL;
   }

   fseek(fp, 0, SEEK_END);
   fsize = ftell(fp);
   fseek(fp, 0, SEEK_SET);
   if (fsize > 0 && fsize < 8 * 1024 * 1024)
   {
      fileBuf = (LPBYTE)UTIL_malloc((size_t)fsize);
      if (fileBuf != NULL && fread(fileBuf, 1, (size_t)fsize, fp) == (size_t)fsize)
      {
         rgba = stbi_load_from_memory(fileBuf, (int)fsize, pW, pH, &comp, 4);
      }
      free(fileBuf);
   }
   fclose(fp);
   return rgba;
}

static BYTE *
VFX_LoadPNGFileRGBA(
   LPCSTR  szName,
   int    *pW,
   int    *pH
)
{
   return VFX_LoadSubdirPNGFileRGBA("vfx", szName, pW, pH);
}

static BOOL
VFX_PaletteHasColor(
   const SDL_Color *rgPalette
)
{
   INT i;
   if (rgPalette == NULL)
   {
      return FALSE;
   }
   for (i = 1; i < 255; i++)
   {
      if ((rgPalette[i].r | rgPalette[i].g | rgPalette[i].b) != 0)
      {
         return TRUE;
      }
   }
   return FALSE;
}

static const SDL_Color *
VFX_ResolveStoryPalette(
   const SDL_Color *rgPalette
)
{
   if (VFX_PaletteHasColor(rgPalette))
   {
      return rgPalette;
   }
   // During PAL_FadeOut (save load / scene transition), VIDEO_GetPalette() is all zero;
   // read the target scene palette directly from PAT.MKF so sprites never quantize to grayscale.
   if (gpGlobals != NULL && gpGlobals->f.fpDATA != NULL)
   {
      FILE *fpPat = UTIL_OpenFile("pat.mkf");
      if (fpPat != NULL)
      {
         const SDL_Color *pat;
         fclose(fpPat);
         pat = PAL_GetPalette(gpGlobals->wNumPalette, gpGlobals->fNightPalette);
         if (VFX_PaletteHasColor(pat))
         {
            return pat;
         }
      }
   }
   return NULL;
}

LPSPRITE
PAL_SkillVfxLoadStoryPngSprite(
   LPCSTR           szFilename,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
)
{
   return PAL_SkillVfxLoadStoryPngMultiFrameSprite(
      &szFilename, 1, iMaxW, iMaxH, rgPalette);
}

LPSPRITE
PAL_SkillVfxLoadStoryPngMultiFrameSprite(
   const LPCSTR    *rgszFilenames,
   INT              iFrameCount,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
)
{
   LPBYTE           rgIndexed[16];
   INT              rgW[16];
   INT              rgH[16];
   const SDL_Color *pal;
   LPSPRITE         spr = NULL;
   INT              i;
   INT              loaded = 0;

   if (rgszFilenames == NULL || iFrameCount <= 0 || iFrameCount > 16 ||
       iMaxW <= 0 || iMaxH <= 0)
   {
      return NULL;
   }

   pal = VFX_ResolveStoryPalette(
      rgPalette != NULL ? rgPalette : ((gpScreen != NULL) ? VIDEO_GetPalette() : NULL));
   memset(rgIndexed, 0, sizeof(rgIndexed));
   memset(rgW, 0, sizeof(rgW));
   memset(rgH, 0, sizeof(rgH));

   for (i = 0; i < iFrameCount; i++)
   {
      int   imgW = 0, imgH = 0;
      BYTE *rgba;
      if (rgszFilenames[i] == NULL)
      {
         break;
      }
      rgba = VFX_LoadSubdirPNGFileRGBA("story", rgszFilenames[i], &imgW, &imgH);
      if (rgba == NULL)
      {
         break;
      }
      if (!VFX_QuantizeRGBAFrame(rgba, imgW, imgH, iMaxW, iMaxH, pal,
             &rgIndexed[loaded], &rgW[loaded], &rgH[loaded]))
      {
         stbi_image_free(rgba);
         break;
      }
      stbi_image_free(rgba);
      loaded++;
   }

   if (loaded == iFrameCount)
   {
      spr = PAL_SkillVfxEncodeMultiFrameSprite(
         (const BYTE *const *)rgIndexed, rgW, rgH, loaded, VFX_TRANSPARENT_KEY);
   }

   for (i = 0; i < loaded; i++)
   {
      free(rgIndexed[i]);
   }
   return spr;
}

INT
PAL_SkillVfxLoadStoryPngRLEBitmap(
   LPCSTR           szFilename,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette,
   LPBYTE           lpOutBuf,
   INT              iOutBufSize
)
{
   LPSPRITE spr;
   WORD     wStartWords, wEndWords;
   size_t   startOff, byteLen;

   if (szFilename == NULL || lpOutBuf == NULL || iOutBufSize <= 4)
   {
      return 0;
   }

   spr = PAL_SkillVfxLoadStoryPngSprite(szFilename, iMaxW, iMaxH, rgPalette);
   if (spr == NULL)
   {
      return 0;
   }

   wStartWords = (WORD)(spr[0] | ((WORD)spr[1] << 8));
   wEndWords   = (WORD)(spr[2] | ((WORD)spr[3] << 8));
   startOff    = (size_t)wStartWords * 2;
   byteLen     = (wEndWords > wStartWords) ? ((size_t)(wEndWords - wStartWords) * 2) : 0;

   if (byteLen == 0 || byteLen > (size_t)iOutBufSize)
   {
      free(spr);
      return 0;
   }

   memcpy(lpOutBuf, spr + startOff, byteLen);
   free(spr);
   return (INT)byteLen;
}

static LPSPRITE
VFX_LoadSummonSprite(
   SKILLID               skillId,
   const SKILLVFXCOLORS *c
)
{
   LPCSTR           szName = PAL_SkillVfxGetSummonFilename(skillId);
   const SDL_Color *rgPal = VIDEO_GetPalette();
   LPSPRITE         spr = NULL;

   if (szName != NULL)
   {
      // 1. Prefer multi-frame animation sequence: summon_<name>_f0.png .. _f5.png
      char     szBase[128];
      char     szFrameName[160];
      LPBYTE   rgIndexed[6];
      INT      rgW[6], rgH[6];
      INT      nFrames = 0, f;
      LPCSTR   pDot = strrchr(szName, '.');
      size_t   baseLen = (pDot != NULL) ? (size_t)(pDot - szName) : strlen(szName);

      if (baseLen >= sizeof(szBase)) baseLen = sizeof(szBase) - 1;
      memcpy(szBase, szName, baseLen);
      szBase[baseLen] = '\0';

      for (f = 0; f < 6; f++)
      {
         int   imgW = 0, imgH = 0;
         BYTE *rgba;
         snprintf(szFrameName, sizeof(szFrameName), "%s_f%d.png", szBase, f);
         rgba = VFX_LoadPNGFileRGBA(szFrameName, &imgW, &imgH);
         if (rgba == NULL)
         {
            break;
         }
         if (VFX_QuantizeRGBAFrame(rgba, imgW, imgH, VFX_SUMMON_MAX_W, VFX_SUMMON_MAX_H,
                rgPal, &rgIndexed[nFrames], &rgW[nFrames], &rgH[nFrames]))
         {
            nFrames++;
         }
         stbi_image_free(rgba);
      }

      if (nFrames > 0)
      {
         spr = PAL_SkillVfxEncodeMultiFrameSprite(
            (const BYTE *const *)rgIndexed, rgW, rgH, nFrames, VFX_TRANSPARENT_KEY);
         for (f = 0; f < nFrames; f++)
         {
            free(rgIndexed[f]);
         }
      }

      // 2. Fallback to single-frame summon_<name>.png
      if (spr == NULL)
      {
         int   imgW = 0, imgH = 0;
         BYTE *rgba = VFX_LoadPNGFileRGBA(szName, &imgW, &imgH);
         if (rgba != NULL)
         {
            spr = PAL_SkillVfxBuildSpriteFromRGBA(
               rgba, imgW, imgH, VFX_SUMMON_MAX_W, VFX_SUMMON_MAX_H, rgPal);
            stbi_image_free(rgba);
         }
      }
   }

   if (spr == NULL)
   {
      spr = VFX_BuildProceduralFallbackSummon(skillId, c);
   }

   return spr;
}

LPSPRITE
PAL_SkillVfxLoadLingerStaffSprite(
   VOID
)
{
   const SDL_Color *rgPal = VIDEO_GetPalette();
   LPBYTE           rgIndexed[10];
   INT              rgW[10], rgH[10];
   INT              f, nFrames = 0;
   LPSPRITE         spr = NULL;

   if (rgPal == NULL)
   {
      return NULL;
   }

   for (f = 0; f < 10; f++)
   {
      char  szName[64];
      int   imgW = 0, imgH = 0;
      BYTE *rgba;
      snprintf(szName, sizeof(szName), "linger_staff_f%d.png", f);
      rgba = VFX_LoadPNGFileRGBA(szName, &imgW, &imgH);
      if (rgba == NULL)
      {
         break;
      }
      if (VFX_QuantizeRGBAFrame(rgba, imgW, imgH, 80, 80, rgPal,
             &rgIndexed[nFrames], &rgW[nFrames], &rgH[nFrames]))
      {
         nFrames++;
      }
      stbi_image_free(rgba);
   }

   if (nFrames == 10)
   {
      spr = PAL_SkillVfxEncodeMultiFrameSprite(
         (const BYTE *const *)rgIndexed, rgW, rgH, nFrames, VFX_TRANSPARENT_KEY);
   }

   for (f = 0; f < nFrames; f++)
   {
      free(rgIndexed[f]);
   }

   return spr;
}

// =========================================================================
// Low-Level 320x200 Pixel-Art Drawing Primitives
// =========================================================================

PAL_FORCE_INLINE VOID
VFX_PutPixel(
   SDL_Surface *surf,
   INT          x,
   INT          y,
   BYTE         col
)
{
   if (x < 0 || y < 0 || x >= surf->w || y >= surf->h)
   {
      return;
   }
   ((LPBYTE)surf->pixels)[y * surf->pitch + x] = col;
}

static VOID
VFX_FillCircle(
   SDL_Surface *surf,
   INT          cx,
   INT          cy,
   INT          r,
   BYTE         col
)
{
   INT dx, dy;
   INT r2 = r * r;
   for (dy = -r; dy <= r; dy++)
   {
      INT py = cy + dy;
      if (py < 0 || py >= surf->h) continue;
      for (dx = -r; dx <= r; dx++)
      {
         if (dx * dx + dy * dy <= r2)
         {
            VFX_PutPixel(surf, cx + dx, py, col);
         }
      }
   }
}

static VOID
VFX_DrawLine(
   SDL_Surface *surf,
   INT          x0,
   INT          y0,
   INT          x1,
   INT          y1,
   BYTE         col
)
{
   INT dx = abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
   INT dy = -abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
   INT err = dx + dy, e2;

   for (;;)
   {
      VFX_PutPixel(surf, x0, y0, col);
      if (x0 == x1 && y0 == y1) break;
      e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
   }
}

static VOID
VFX_DrawEllipseRing(
   SDL_Surface *surf,
   INT          cx,
   INT          cy,
   INT          rx,
   INT          ry,
   INT          thickness,
   BYTE         col
)
{
   INT steps = (rx + ry) * 2;
   INT s;
   if (steps < 24) steps = 24;
   if (steps > 160) steps = 160;

   for (s = 0; s < steps; s++)
   {
      DOUBLE a = (2.0 * M_PI * s) / (DOUBLE)steps;
      INT px = cx + (INT)(cos(a) * rx + 0.5);
      INT py = cy + (INT)(sin(a) * ry + 0.5);
      if (thickness <= 1)
      {
         VFX_PutPixel(surf, px, py, col);
      }
      else
      {
         VFX_FillCircle(surf, px, py, thickness - 1, col);
      }
   }
}

static BOOL
VFX_DecodeRLEFrame(
   LPCBITMAPRLE lpBitmapRLE,
   LPBYTE      *ppOutDecoded,
   INT         *pOutW,
   INT         *pOutH
)
{
   LPCBITMAPRLE p = lpBitmapRLE;
   INT          srcW, srcH;
   UINT         uiLen, i;
   LPBYTE       decoded;

   if (p == NULL || ppOutDecoded == NULL || pOutW == NULL || pOutH == NULL)
   {
      return FALSE;
   }

   if (p[0] == 0x02 && p[1] == 0x00 && p[2] == 0x00 && p[3] == 0x00)
   {
      p += 4;
   }

   srcW = p[0] | (p[1] << 8);
   srcH = p[2] | (p[3] << 8);
   if (srcW <= 0 || srcH <= 0 || srcW > 320 || srcH > 240)
   {
      return FALSE;
   }

   uiLen = (UINT)(srcW * srcH);
   decoded = (LPBYTE)UTIL_malloc(uiLen);
   if (decoded == NULL)
   {
      return FALSE;
   }
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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

   *ppOutDecoded = decoded;
   *pOutW = srcW;
   *pOutH = srcH;
   return TRUE;
}

static VOID
VFX_BlitRLEWithYellowPaperRef(
   LPCBITMAPRLE lpFrame,
   const BYTE  *lpRefDecoded,
   INT          refW,
   INT          refH,
   SDL_Surface *lpDstSurface,
   INT          dstX,
   INT          dstY
)
{
   LPBYTE decoded = NULL;
   INT    srcW = 0, srcH = 0;
   INT    x, y;

   if (lpFrame == NULL || lpDstSurface == NULL)
   {
      return;
   }

   if (!VFX_DecodeRLEFrame(lpFrame, &decoded, &srcW, &srcH))
   {
      return;
   }

   for (y = 0; y < srcH; y++)
   {
      INT py = dstY + y;
      if (py < 0 || py >= lpDstSurface->h) continue;

      for (x = 0; x < srcW; x++)
      {
         INT  px = dstX + x;
         BYTE pix, ramp;
         if (px < 0 || px >= lpDstSurface->w) continue;

         pix = decoded[y * srcW + x];
         if (pix == VFX_TRANSPARENT_KEY) continue;

         ramp = pix & 0xF0;
         if (ramp == 0x20 || ramp == 0x30 || ramp == 0xA0)
         {
            // Remap central talisman to weathered aged yellow-brown parchment (0xB0)
            // with dark dried cinnabar runes (0x10) using Frame 0 as reference.
            BYTE refPix = (lpRefDecoded != NULL && x < refW && y < refH &&
                           lpRefDecoded[y * refW + x] != VFX_TRANSPARENT_KEY)
               ? lpRefDecoded[y * refW + x]
               : pix;
            if ((refPix & 0xF0) == 0x30)
            {
               INT lvl = (refPix & 0x0F) + 1;
               if (lvl > 15) lvl = 15;
               pix = (BYTE)(0xB0 | lvl);
            }
            else
            {
               INT lvl = (refPix & 0x0F) - 2;
               if (lvl < 1) lvl = 1;
               pix = (BYTE)(0x10 | lvl);
            }
         }
         else
         {
            // Much weaker golden glow on outer expanding ring: 50% stipple + darkened -4
            INT lvl;
            if (((x + y) & 1) != 0) continue;
            lvl = (pix & 0x0F) - 4;
            if (lvl < 1) lvl = 1;
            pix = (BYTE)(ramp | lvl);
         }

         ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
      }
   }

   free(decoded);
}

VOID
PAL_SkillVfxBlitYellowPaperTalismanFrame(
   LPCBITMAPRLE lpFrame,
   LPCBITMAPRLE lpRefFrame,
   SDL_Surface *lpDstSurface,
   INT          dstX,
   INT          dstY
)
{
   LPBYTE refDecoded = NULL;
   INT    refW = 0, refH = 0;

   if (lpRefFrame != NULL)
   {
      VFX_DecodeRLEFrame(lpRefFrame, &refDecoded, &refW, &refH);
   }

   VFX_BlitRLEWithYellowPaperRef(lpFrame, refDecoded, refW, refH, lpDstSurface, dstX, dstY);

   if (refDecoded != NULL)
   {
      free(refDecoded);
   }
}

static VOID
VFX_DrawScaledRLE(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          centerX,
   INT          bottomY,
   FLOAT        flScale,
   BOOL         fMono,
   BYTE         bMonoColor
)
{
   INT          srcW, srcH, dstW, dstH;
   LPBYTE       decoded;
   UINT         uiLen, i, sx, sy;
   LPCBITMAPRLE p = lpBitmapRLE;
   INT          dx0, dy0, x, y;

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
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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

   dstW = (INT)(srcW * flScale + 0.5f);
   dstH = (INT)(srcH * flScale + 0.5f);
   if (dstW < 1) dstW = 1;
   if (dstH < 1) dstH = 1;

   dx0 = centerX - dstW / 2;
   dy0 = bottomY - dstH;

   for (y = 0; y < dstH; y++)
   {
      INT py = dy0 + y;
      if (py < 0 || py >= lpDstSurface->h) continue;
      sy = (UINT)((y * srcH) / dstH);
      if ((INT)sy >= srcH) sy = (UINT)(srcH - 1);

      for (x = 0; x < dstW; x++)
      {
         INT  px = dx0 + x;
         BYTE pix;
         if (px < 0 || px >= lpDstSurface->w) continue;
         sx = (UINT)((x * srcW) / dstW);
         if ((INT)sx >= srcW) sx = (UINT)(srcW - 1);

         pix = decoded[sy * (UINT)srcW + sx];
         if (pix != VFX_TRANSPARENT_KEY)
         {
            if (fMono)
            {
               pix = (BYTE)((bMonoColor & 0xF0) | (pix & 0x0F));
            }
            ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
         }
      }
   }

   free(decoded);
}

// =========================================================================
// Vanilla Asset & Battle Target Helpers
// =========================================================================

static LPSPRITE
VFX_LoadMagicSpriteByName(
   LPCWSTR  szCHS,
   LPCWSTR  szCHT,
   INT     *pOutSound,
   SHORT   *pOutXOff,
   SHORT   *pOutYOff
)
{
   WORD wObj;
   if (gpGlobals == NULL || gpGlobals->f.fpFIRE == NULL)
   {
      return NULL;
   }

   for (wObj = 1; wObj < MAX_OBJECTS; wObj++)
   {
      LPCWSTR sz = PAL_GetWord(wObj);
      if (sz == NULL) continue;
      if ((szCHS != NULL && wcscmp(sz, szCHS) == 0) ||
          (szCHT != NULL && wcscmp(sz, szCHT) == 0))
      {
         WORD wMNum = gpGlobals->g.rgObject[wObj].magic.wMagicNumber;
         if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic)
         {
            INT iEff = gpGlobals->g.lprgMagic[wMNum].wEffect;
            INT l = PAL_MKFGetDecompressedSize(iEff, gpGlobals->f.fpFIRE);
            if (l > 0)
            {
               LPSPRITE spr = (LPSPRITE)UTIL_malloc(l);
               PAL_MKFDecompressChunk((LPBYTE)spr, l, iEff, gpGlobals->f.fpFIRE);
               if (pOutSound != NULL) *pOutSound = gpGlobals->g.lprgMagic[wMNum].wSound;
               if (pOutXOff != NULL)  *pOutXOff  = (SHORT)gpGlobals->g.lprgMagic[wMNum].wXOffset;
               if (pOutYOff != NULL)  *pOutYOff  = (SHORT)gpGlobals->g.lprgMagic[wMNum].wYOffset;
               return spr;
            }
         }
      }
   }
   return NULL;
}

static INT
VFX_GetProxySound(
   WORD wProxyObj,
   INT  iFallbackSound
)
{
   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      WORD wMNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
      if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic &&
          gpGlobals->g.lprgMagic[wMNum].wSound != 0)
      {
         return gpGlobals->g.lprgMagic[wMNum].wSound;
      }
   }
   return iFallbackSound;
}

static SHORT
VFX_ResolveTargetEnemy(
   SHORT sHitTarget
)
{
   if (sHitTarget >= 0 && sHitTarget <= g_Battle.wMaxEnemyIndex &&
       g_Battle.rgEnemy[sHitTarget].wObjectID != 0 &&
       (SHORT)g_Battle.rgEnemy[sHitTarget].e.wHealth > 0)
   {
      return sHitTarget;
   }
   return (SHORT)PAL_BattleSelectAutoTarget();
}

static VOID
VFX_GetEnemyCenter(
   SHORT sEnemyIdx,
   INT  *pX,
   INT  *pY,
   INT  *pBottomY
)
{
   INT ex = 110, ey = 118;
   INT eh = 48;

   if (sEnemyIdx >= 0 && sEnemyIdx <= g_Battle.wMaxEnemyIndex &&
       g_Battle.rgEnemy[sEnemyIdx].wObjectID != 0)
   {
      ex = PAL_X(g_Battle.rgEnemy[sEnemyIdx].pos);
      ey = PAL_Y(g_Battle.rgEnemy[sEnemyIdx].pos);
      if (g_Battle.rgEnemy[sEnemyIdx].lpSprite != NULL)
      {
         LPCBITMAPRLE fr = PAL_SpriteGetFrame(
            g_Battle.rgEnemy[sEnemyIdx].lpSprite,
            g_Battle.rgEnemy[sEnemyIdx].wCurrentFrame);
         if (fr != NULL)
         {
            eh = PAL_RLEGetHeight(fr);
            if (eh < 24) eh = 24;
         }
      }
   }

   if (pX != NULL) *pX = ex;
   if (pY != NULL) *pY = ey - eh / 2;
   if (pBottomY != NULL) *pBottomY = ey;
}

static VOID
VFX_BeginFrame(
   DWORD *pdwTime,
   DWORD  dwFrameMs
)
{
   PAL_DelayUntil(*pdwTime);
   *pdwTime = SDL_GetTicks() + dwFrameMs;
   PAL_BattleMakeScene();
   VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);
}

static VOID
VFX_EndFrame(
   VOID
)
{
   PAL_BattleUIUpdate();
   VIDEO_UpdateScreen(NULL);
}

static INT
VFX_FindVanillaSummonSoundByName(
   LPCWSTR szCHS,
   LPCWSTR szCHT
)
{
   WORD wObj;
   if (gpGlobals == NULL)
   {
      return 0;
   }
   for (wObj = 1; wObj < MAX_OBJECTS; wObj++)
   {
      LPCWSTR sz = PAL_GetWord(wObj);
      if (sz == NULL) continue;
      if ((szCHS != NULL && wcscmp(sz, szCHS) == 0) ||
          (szCHT != NULL && wcscmp(sz, szCHT) == 0))
      {
         WORD wMNum = gpGlobals->g.rgObject[wObj].magic.wMagicNumber;
         if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic &&
             gpGlobals->g.lprgMagic[wMNum].wType == kMagicTypeSummon &&
             gpGlobals->g.lprgMagic[wMNum].wSound != 0)
         {
            return gpGlobals->g.lprgMagic[wMNum].wSound;
         }
      }
   }
   return 0;
}

static INT
VFX_GetSummonIntroSound(
   SKILLID skillId
)
{
   INT iSound = 0;
   switch (skillId)
   {
   case kSkillXY_TalismanUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"剑神", L"劍神");
      break;
   case kSkillXY_QigongUlt:
   case kSkillYR_WhipUlt:
   case kSkillAN_BladeUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"武神", L"武神");
      break;
   case kSkillYR_ThrowUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"山神", L"山神");
      break;
   case kSkillLE_SnakeUlt:
   case kSkillLE_HolyUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"雪妖", L"雪妖");
      break;
   case kSkillAN_PoisonUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"火神", L"火神");
      break;
   case kSkillAN_GuUlt:
      iSound = VFX_FindVanillaSummonSoundByName(L"风神", L"風神");
      break;
   default:
      break;
   }
   if (iSound == 0)
   {
      iSound = VFX_FindVanillaSummonSoundByName(L"武神", L"武神");
   }
   return (iSound != 0) ? iSound : 141;
}

static VOID
VFX_BeginCustomSummonIntro(
   SKILLID               skillId,
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c,
   BYTE                  bAuraColor
)
{
   LPSPRITE lpSummon = VFX_LoadSummonSprite(skillId, c);
   INT      i, j;
   DWORD    dwTime;

   if (lpSummon == NULL)
   {
      return;
   }

   (void)wProxyObj;
   AUDIO_PlaySound(VFX_GetSummonIntroSound(skillId));

   // Brighten party just like vanilla PAL_BattleShowPlayerSummonMagicAnim
   for (i = 1; i <= 10; i++)
   {
      for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
      {
         g_Battle.rgPlayer[j].iColorShift = i;
      }
      PAL_BattleDelay(1, 0, TRUE);
   }

   VIDEO_BackupScreen(g_Battle.lpSceneBuf);

   if (g_Battle.lpSummonSprite != NULL)
   {
      free(g_Battle.lpSummonSprite);
   }
   g_Battle.lpSummonSprite = lpSummon;
   g_Battle.iSummonFrame = 0;
   g_Battle.posSummon = PAL_XY(240, 168);
   g_Battle.sBackgroundColorShift = -5;
   g_Battle.fSummonColorShift = TRUE;

   PAL_BattleMakeScene();
   PAL_BattleFadeScene();
   g_Battle.fSummonColorShift = FALSE;

   // Play multi-frame deity action animation (just like vanilla 武神/雷神/风神/酒神!)
   {
      INT nFrames = PAL_SpriteGetNumFrames(g_Battle.lpSummonSprite);
      dwTime = SDL_GetTicks();

      if (nFrames > 1)
      {
         INT f;
         for (f = 0; f < nFrames; f++)
         {
            INT subFrames = (f == nFrames - 1) ? 5 : 4;
            g_Battle.iSummonFrame = f;
            for (i = 0; i < subFrames; i++)
            {
               INT lungeX = (f == nFrames - 1) ? (240 - 6) : ((f == 1) ? 243 : 240);
               INT floatY = 168 - ((f == 1) ? 3 : ((f == nFrames - 1) ? 1 : 0));
               g_Battle.posSummon = PAL_XY(lungeX, floatY);
               VFX_BeginFrame(&dwTime, 55);
               if (f == 1 && i < 3)
               {
                  VFX_DrawEllipseRing(gpScreen, lungeX, floatY - 62, 34 + i * 7, 14 + i * 3, 1, bAuraColor);
               }
               VFX_EndFrame();
            }
         }
         g_Battle.iSummonFrame = nFrames - 1;
         g_Battle.posSummon = PAL_XY(236, 166);
      }
      else
      {
         for (i = 0; i < 10; i++)
         {
            INT floatY = 168 - (i < 5 ? i : (10 - i)) / 2;
            g_Battle.posSummon = PAL_XY(240, floatY);
            VFX_BeginFrame(&dwTime, 55);
            if (i < 8)
            {
               VFX_DrawEllipseRing(gpScreen, 240, floatY - 62, 42 + i * 5, 16 + i * 2, 1, bAuraColor);
            }
            VFX_EndFrame();
         }
         g_Battle.posSummon = PAL_XY(240, 166);
      }
   }
   (void)wPlayerIndex;
}

// =========================================================================
// 1. Li Xiaoyao VFX (剑术 / 符法 / 气功)
// =========================================================================

static VOID VFX_PlayVanillaMagicRecolored(
   WORD  wPlayerIndex,
   WORD  wObjectID,
   SHORT sTarget,
   BOOL  fSummon,
   BYTE  bMonoColor,
   INT   iColorShift
);

static VOID VFX_BlitRLEFissureTowardEnemies(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          anchorX,
   INT          anchorY,
   FLOAT        flSlope
);

// 斩妖剑 (高单): 原版御剑术 (FIRE.MKF[5]) 改纯金色飞剑 (0x30, -1)
static VOID
VFX_PlayXY_ZhanYaoJian(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   VFX_PlayVanillaMagicRecolored(wPlayerIndex, wProxyObj, sHitTarget, FALSE, 0x30, -1);
}

// 天剑 (高全): 原版天剑巨剑凝形 (F.MKF[11]) + 飞剑横扫敌阵 (FIRE.MKF[14])，
// 不执行全员发光消失合体前摇，队友保持原位正常显示。
static VOID
VFX_PlayXY_TianJian(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   WORD     wMagicNum = 0;
   INT      iSound = 304;
   SHORT    sSumXOff = 8, sSumYOff = -5;
   INT      iSumSpeed = 0;
   INT      iSumChunk = 11;
   WORD     wEffMagicNum = 20;
   INT      iEffChunk = 14;
   SHORT    sEffXOff = 27, sEffYOff = 60;
   INT      iEffSpeed = 0;
   LPSPRITE lpSumSpr = NULL;
   LPSPRITE lpEffSpr = NULL;
   INT      i, l;
   DWORD    dwTime;

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      wMagicNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
   }

   if (wMagicNum > 0 && wMagicNum < (WORD)gpGlobals->g.nMagic &&
       gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon)
   {
      iSound       = gpGlobals->g.lprgMagic[wMagicNum].wSound;
      sSumXOff     = (SHORT)gpGlobals->g.lprgMagic[wMagicNum].wXOffset;
      sSumYOff     = (SHORT)gpGlobals->g.lprgMagic[wMagicNum].wYOffset;
      iSumSpeed    = gpGlobals->g.lprgMagic[wMagicNum].wSpeed;
      iSumChunk    = gpGlobals->g.lprgMagic[wMagicNum].rgSpecific.wSummonEffect + 10;
      wEffMagicNum = gpGlobals->g.lprgMagic[wMagicNum].wEffect;
   }

   if (wEffMagicNum > 0 && wEffMagicNum < (WORD)gpGlobals->g.nMagic)
   {
      iEffChunk = gpGlobals->g.lprgMagic[wEffMagicNum].wEffect;
      sEffXOff  = (SHORT)gpGlobals->g.lprgMagic[wEffMagicNum].wXOffset;
      sEffYOff  = (SHORT)gpGlobals->g.lprgMagic[wEffMagicNum].wYOffset;
      iEffSpeed = gpGlobals->g.lprgMagic[wEffMagicNum].wSpeed;
   }

   if (gpGlobals != NULL && gpGlobals->f.fpF != NULL)
   {
      l = PAL_MKFGetDecompressedSize(iSumChunk, gpGlobals->f.fpF);
      if (l > 0)
      {
         lpSumSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSumSpr, l, iSumChunk, gpGlobals->f.fpF);
      }
   }

   if (gpGlobals != NULL && gpGlobals->f.fpFIRE != NULL)
   {
      l = PAL_MKFGetDecompressedSize(iEffChunk, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpEffSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpEffSpr, l, iEffChunk, gpGlobals->f.fpFIRE);
      }
   }

   if (lpSumSpr == NULL && lpEffSpr == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   if (wPlayerIndex != (WORD)-1)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   dwTime = SDL_GetTicks();
   if (lpSumSpr != NULL)
   {
      INT nSum = PAL_SpriteGetNumFrames(lpSumSpr);
      for (i = 0; i < nSum; i++)
      {
         LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpSumSpr, i);
         VFX_BeginFrame(&dwTime, (DWORD)((iSumSpeed + 5) * 10));
         if (fr != NULL)
         {
            INT x = 240 + sSumXOff - PAL_RLEGetWidth(fr) / 2;
            INT y = 165 + sSumYOff - PAL_RLEGetHeight(fr);
            PAL_RLEBlitToSurface(fr, gpScreen, PAL_XY(x, y));
         }
         VFX_EndFrame();
      }
   }

   if (lpEffSpr != NULL)
   {
      INT nEff = PAL_SpriteGetNumFrames(lpEffSpr);
      for (i = 0; i < nEff; i++)
      {
         LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpEffSpr, i);
         VFX_BeginFrame(&dwTime, (DWORD)((iEffSpeed + 5) * 10));
         if (fr != NULL)
         {
            INT x = 120 + sEffXOff - PAL_RLEGetWidth(fr) / 2;
            INT y = 100 + sEffYOff - PAL_RLEGetHeight(fr);
            PAL_RLEBlitToSurface(fr, gpScreen, PAL_XY(x, y));
         }
         VFX_EndFrame();
      }
   }

   if (lpSumSpr != NULL) free(lpSumSpr);
   if (lpEffSpr != NULL) free(lpEffSpr);
}

// 天师符法 / 五雷天师符 / 封魔符 / 八卦伏魔阵 / 道尊后续共用：
// 全部复用原版「天师符法」(FIRE.MKF[32]) 16 帧动画；
// - fYellowPaper=TRUE: 将中间符箓像素锁定为前几帧的黄纸朱砂样式，去掉金光泛白（保留外圈旋转符环）；
// - fYellowPaper=FALSE: 100% 原版天师符法特效（含金光）；
// - fAllThree=TRUE: 标准全体三锚点同时播放 3 个。
static VOID
VFX_PlayXY_TianShiFuAnim(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree,
   BOOL  fYellowPaper,
   BOOL  fSummon
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   INT       iSound = 0;
   SHORT     sXOff = -10, sYOff = 15;
   LPSPRITE  lpSpriteEffect = VFX_LoadMagicSpriteByName(L"天师符法", L"天師符法", &iSound, &sXOff, &sYOff);
   INT       n, i, k;
   LPBYTE    refDecoded = NULL;
   INT       refW = 0, refH = 0;
   DWORD     dwTime = SDL_GetTicks();

   if (lpSpriteEffect == NULL && gpGlobals != NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(32, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, 32, gpGlobals->f.fpFIRE);
         sXOff = -10;
         sYOff = 15;
         iSound = 159;
      }
   }

   if (lpSpriteEffect == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   n = PAL_SpriteGetNumFrames(lpSpriteEffect);
   if (n <= 0)
   {
      free(lpSpriteEffect);
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   if (wPlayerIndex != (WORD)-1 && !fSummon)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound == 0)
   {
      iSound = VFX_GetProxySound(wProxyObj, 159);
   }
   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   if (fYellowPaper)
   {
      LPCBITMAPRLE lpRef = PAL_SpriteGetFrame(lpSpriteEffect, 0);
      if (lpRef != NULL)
      {
         VFX_DecodeRLEFrame(lpRef, &refDecoded, &refW, &refH);
      }
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);
      INT          fw = (lpFrame != NULL) ? PAL_RLEGetWidth(lpFrame) : 0;
      INT          fh = (lpFrame != NULL) ? PAL_RLEGetHeight(lpFrame) : 0;

      if (fSummon && i >= n - 4)
      {
         VIDEO_ShakeScreen(i, 2);
      }

      VFX_BeginFrame(&dwTime, 50);

      if (lpFrame != NULL)
      {
         if (!fAllThree)
         {
            SHORT t = VFX_ResolveTargetEnemy(sHitTarget);
            if (t >= 0)
            {
               INT x = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
               INT y = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
               if (fYellowPaper && refDecoded != NULL)
               {
                  VFX_BlitRLEWithYellowPaperRef(lpFrame, refDecoded, refW, refH, gpScreen, x, y);
               }
               else
               {
                  PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
               }
            }
         }
         else
         {
            for (k = 0; k < 3; k++)
            {
               INT x = effectpos[k][0] + sXOff - fw / 2;
               INT y = effectpos[k][1] + sYOff - fh;
               if (fYellowPaper && refDecoded != NULL)
               {
                  VFX_BlitRLEWithYellowPaperRef(lpFrame, refDecoded, refW, refH, gpScreen, x, y);
               }
               else
               {
                  PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
               }
            }
         }
      }

      VFX_EndFrame();
   }

   VIDEO_ShakeScreen(0, 0);
   if (refDecoded != NULL) free(refDecoded);
   free(lpSpriteEffect);
}

// 道尊 (神技): 三清道尊法相 + 与高级全体(八卦伏魔阵)相同的 3 个原版天师符法特效
static VOID
VFX_PlayXY_DaoZunUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   VFX_BeginCustomSummonIntro(kSkillXY_TalismanUlt, wPlayerIndex, wProxyObj, c, c->bViolet);
   VFX_PlayXY_TianShiFuAnim((WORD)-1, wProxyObj, -1, TRUE, FALSE, TRUE);
}

// 气功波 (弱单: 1个) / 罡气震 (弱全: 3个): 复用原版合体技「合体气功」(FIRE.MKF[50])
static VOID
VFX_PlayXY_HeTiQiGongAnim(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   INT       iSound = 0;
   SHORT     sXOff = 32, sYOff = 20;
   LPSPRITE  lpSpriteEffect = VFX_LoadMagicSpriteByName(L"合体气功", L"合體氣功", &iSound, &sXOff, &sYOff);
   INT       n, i, k;
   DWORD     dwTime = SDL_GetTicks();

   if (lpSpriteEffect == NULL && gpGlobals != NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(50, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, 50, gpGlobals->f.fpFIRE);
         sXOff = 32;
         sYOff = 20;
         iSound = 129;
      }
   }

   if (lpSpriteEffect == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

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
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound == 0)
   {
      iSound = VFX_GetProxySound(wProxyObj, 129);
   }
   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);
      INT          fw = (lpFrame != NULL) ? PAL_RLEGetWidth(lpFrame) : 0;
      INT          fh = (lpFrame != NULL) ? PAL_RLEGetHeight(lpFrame) : 0;

      VFX_BeginFrame(&dwTime, 50);

      if (lpFrame != NULL)
      {
         if (!fAllThree)
         {
            SHORT t = VFX_ResolveTargetEnemy(sHitTarget);
            if (t >= 0)
            {
               INT x = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
               INT y = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
               PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
            }
         }
         else
         {
            for (k = 0; k < 3; k++)
            {
               INT x = effectpos[k][0] + sXOff - fw / 2;
               INT y = effectpos[k][1] + sYOff - fh;
               PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
            }
         }
      }

      VFX_EndFrame();
   }

   free(lpSpriteEffect);
}

// 混元掌 (高单: 1个) / 气吞山河 (高全: 3个) / 斗尊 (神技后续: 3个):
// 复用原版「火龙掌」(FIRE.MKF[45]) 并沿对角斜率 0.3376 水平反转，
// 使火龙从我方(右下)向敌方(左上)轰击，同时火焰保持向上喷涌并在地面留痕。
static VOID
VFX_PlayXY_HuoLongZhangAnim(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree,
   BOOL  fSummon
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   INT       iSound = 0;
   LPSPRITE  lpSpriteEffect = VFX_LoadMagicSpriteByName(L"火龙掌", L"火龍掌", &iSound, NULL, NULL);
   SHORT     sResolvedTarget = fAllThree ? -1 : VFX_ResolveTargetEnemy(sHitTarget);
   INT       n, i, k;
   DWORD     dwTime = SDL_GetTicks();

   if (lpSpriteEffect == NULL && gpGlobals != NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(45, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpriteEffect = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpriteEffect, l, 45, gpGlobals->f.fpFIRE);
         iSound = 175;
      }
   }

   if (lpSpriteEffect == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   n = PAL_SpriteGetNumFrames(lpSpriteEffect);
   if (n <= 0)
   {
      free(lpSpriteEffect);
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   if (wPlayerIndex != (WORD)-1 && !fSummon)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound == 0)
   {
      iSound = VFX_GetProxySound(wProxyObj, 175);
   }
   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);

      if (i >= 1 && i <= 4)
      {
         VIDEO_ShakeScreen(i, fSummon ? 3 : (fAllThree ? 2 : 1));
      }

      VFX_BeginFrame(&dwTime, 90);

      if (lpFrame != NULL)
      {
         if (!fAllThree)
         {
            if (sResolvedTarget >= 0)
            {
               INT anchorX = PAL_X(g_Battle.rgEnemy[sResolvedTarget].pos) - 42;
               INT anchorY = PAL_Y(g_Battle.rgEnemy[sResolvedTarget].pos) - 28;
               VFX_BlitRLEFissureTowardEnemies(lpFrame, gpScreen, anchorX, anchorY, 0.3376f);
            }
         }
         else
         {
            for (k = 2; k >= 0; k--)
            {
               VFX_BlitRLEFissureTowardEnemies(
                  lpFrame, gpScreen, effectpos[k][0] - 42, effectpos[k][1] - 28, 0.3376f);
            }
         }
      }

      VFX_EndFrame();
   }

   // Bake final scorched-earth track onto battlefield floor just like vanilla 火龙掌
   if (gpGlobals != NULL && gpGlobals->wScreenWave < 9 && g_Battle.lpBackground != NULL)
   {
      LPCBITMAPRLE lpLast = PAL_SpriteGetFrame(lpSpriteEffect, n - 1);
      if (lpLast != NULL)
      {
         if (!fAllThree)
         {
            if (sResolvedTarget >= 0)
            {
               INT anchorX = PAL_X(g_Battle.rgEnemy[sResolvedTarget].pos) - 42;
               INT anchorY = PAL_Y(g_Battle.rgEnemy[sResolvedTarget].pos) - 28;
               VFX_BlitRLEFissureTowardEnemies(
                  lpLast, g_Battle.lpBackground, anchorX, anchorY, 0.3376f);
            }
         }
         else
         {
            for (k = 2; k >= 0; k--)
            {
               VFX_BlitRLEFissureTowardEnemies(
                  lpLast, g_Battle.lpBackground, effectpos[k][0] - 42, effectpos[k][1] - 28, 0.3376f);
            }
         }
      }
   }

   VIDEO_ShakeScreen(0, 0);
   free(lpSpriteEffect);
}

// 斗尊 (神技): 唐风精炼武者宗师法相 + 与高级全体(气吞山河)相同的 3 个反转火龙掌特效
static VOID
VFX_PlayXY_DouZunUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   VFX_BeginCustomSummonIntro(kSkillXY_QigongUlt, wPlayerIndex, wProxyObj, c, c->bGold);
   VFX_PlayXY_HuoLongZhangAnim((WORD)-1, wProxyObj, -1, TRUE, TRUE);
}

// =========================================================================
// 2. Lin Yueru VFX (林家武学 / 鞭法 / 投掷 / 凝神归元)
// =========================================================================

// Helper: blit vanilla 灭绝一击 (FIRE.MKF[47]) reversed along the isometric battle diagonal
// so the ground chasm rips from bottom-right (player/WuShen side) toward top-left (enemies),
// while keeping dust plumes erupting straight upward!
static VOID
VFX_BlitRLEFissureTowardEnemies(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          anchorX,
   INT          anchorY,
   FLOAT        flSlope
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, x, y;
   UINT        uiLen, i;
   LPBYTE      decoded;

   if (p == NULL || lpDstSurface == NULL)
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
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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

   for (y = 0; y < srcH; y++)
   {
      for (x = 0; x < srcW; x++)
      {
         BYTE pix = decoded[y * srcW + x];
         if (pix != VFX_TRANSPARENT_KEY)
         {
            INT   nx = (srcW - 1) - x;
            FLOAT fdy = (FLOAT)(nx - x) * flSlope;
            INT   dy = (INT)(fdy + ((fdy >= 0.0f) ? 0.5f : -0.5f));
            INT   px = anchorX + nx;
            INT   py = anchorY + y + dy;
            if (px >= 0 && px < lpDstSurface->w && py >= 0 && py < lpDstSurface->h)
            {
               ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
            }
         }
      }
   }

   free(decoded);
}

// 气剑指 (单体化): 100% 原版气剑指 (FIRE.MKF[6])，由全体三道精简为单体目标单条红线
static VOID
VFX_PlayYR_QiJianZhi(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   SHORT                 sHitTarget,
   const SKILLVFXCOLORS *c
)
{
   LPSPRITE lpSpriteEffect = NULL;
   INT      iEffectNum = 6; // Vanilla 气剑指 FIRE.MKF[6]
   SHORT    sXOff = 0, sYOff = 0;
   INT      iSound = 129;
   INT      iSpeed = 0;
   INT      l, n, i;
   DWORD    dwTime = SDL_GetTicks();

   (void)c;

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      WORD wMNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
      if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic)
      {
         iEffectNum = gpGlobals->g.lprgMagic[wMNum].wEffect;
         sXOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wXOffset;
         sYOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wYOffset;
         iSound     = gpGlobals->g.lprgMagic[wMNum].wSound;
         iSpeed     = gpGlobals->g.lprgMagic[wMNum].wSpeed;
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
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);
      SHORT t = VFX_ResolveTargetEnemy(sHitTarget);

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + (iSpeed + 5) * 10;

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (lpFrame != NULL && t >= 0)
      {
         INT fw = PAL_RLEGetWidth(lpFrame);
         INT fh = PAL_RLEGetHeight(lpFrame);
         INT x  = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
         INT y  = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
         PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
      }

      PAL_BattleUIUpdate();
      VIDEO_UpdateScreen(NULL);
   }

   free(lpSpriteEffect);
}

// 武神 (增强): 原版武神法相与冲击 + 3 条朝向敌人的原版「灭绝一击」(FIRE.MKF[47]) 裂地特效
static VOID
VFX_PlayYR_WuShenUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   const INT fissureAnchors[3][2] = { { 12, 26 }, { 52, 8 }, { -18, 48 } };
   WORD      wMagicNum = 0;
   WORD      wEffectMagicID = 0;
   LPSPRITE  lpEffSpr = NULL;
   LPSPRITE  lpCrackSpr = NULL;
   INT       nEffFrames = 0;
   INT       nCrackFrames = 0;
   INT       iCrackSound = 151;
   SHORT     sEffXOff = 0, sEffYOff = 46;
   INT       iEffSpeed = 0;
   INT       i, j, k;
   DWORD     dwTime;

   (void)c;

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      wMagicNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
   }

   if (wMagicNum > 0 && wMagicNum < (WORD)gpGlobals->g.nMagic &&
       gpGlobals->g.lprgMagic[wMagicNum].wType == kMagicTypeSummon)
   {
      INT sumChunk = gpGlobals->g.lprgMagic[wMagicNum].rgSpecific.wSummonEffect + 10;
      INT sumSize  = PAL_MKFGetDecompressedSize(sumChunk, gpGlobals->f.fpF);

      for (wEffectMagicID = 0; wEffectMagicID < MAX_OBJECTS; wEffectMagicID++)
      {
         if (gpGlobals->g.rgObject[wEffectMagicID].magic.wMagicNumber ==
             gpGlobals->g.lprgMagic[wMagicNum].wEffect)
         {
            break;
         }
      }

      AUDIO_PlaySound(gpGlobals->g.lprgMagic[wMagicNum].wSound);

      for (i = 1; i <= 10; i++)
      {
         for (j = 0; j <= gpGlobals->wMaxPartyMemberIndex; j++)
         {
            g_Battle.rgPlayer[j].iColorShift = i;
         }
         PAL_BattleDelay(1, wProxyObj, TRUE);
      }

      VIDEO_BackupScreen(g_Battle.lpSceneBuf);

      if (sumSize > 0)
      {
         if (g_Battle.lpSummonSprite != NULL) free(g_Battle.lpSummonSprite);
         g_Battle.lpSummonSprite = (LPSPRITE)UTIL_malloc(sumSize);
         PAL_MKFDecompressChunk((LPBYTE)g_Battle.lpSummonSprite, sumSize, sumChunk, gpGlobals->f.fpF);
         g_Battle.iSummonFrame = 0;
         g_Battle.posSummon = PAL_XY(240 + (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wXOffset),
            165 + (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wYOffset));
         g_Battle.sBackgroundColorShift = (SHORT)(gpGlobals->g.lprgMagic[wMagicNum].wEffectTimes);
         g_Battle.fSummonColorShift = TRUE;

         PAL_BattleMakeScene();
         PAL_BattleFadeScene();
         g_Battle.fSummonColorShift = FALSE;

         dwTime = SDL_GetTicks();
         while (g_Battle.iSummonFrame < PAL_SpriteGetNumFrames(g_Battle.lpSummonSprite) - 1)
         {
            PAL_DelayUntil(dwTime);
            dwTime = SDL_GetTicks() + (gpGlobals->g.lprgMagic[wMagicNum].wSpeed + 5) * 10;
            PAL_BattleMakeScene();
            VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);
            PAL_BattleUIUpdate();
            VIDEO_UpdateScreen(NULL);
            g_Battle.iSummonFrame++;
         }
      }

      if (wEffectMagicID < MAX_OBJECTS)
      {
         WORD wEffM = gpGlobals->g.rgObject[wEffectMagicID].magic.wMagicNumber;
         INT  iEff  = gpGlobals->g.lprgMagic[wEffM].wEffect;
         INT  l     = PAL_MKFGetDecompressedSize(iEff, gpGlobals->f.fpFIRE);
         sEffXOff   = (SHORT)gpGlobals->g.lprgMagic[wEffM].wXOffset;
         sEffYOff   = (SHORT)gpGlobals->g.lprgMagic[wEffM].wYOffset;
         iEffSpeed  = gpGlobals->g.lprgMagic[wEffM].wSpeed;
         if (l > 0)
         {
            lpEffSpr = (LPSPRITE)UTIL_malloc(l);
            PAL_MKFDecompressChunk((LPBYTE)lpEffSpr, l, iEff, gpGlobals->f.fpFIRE);
            nEffFrames = PAL_SpriteGetNumFrames(lpEffSpr);
         }
      }
   }

   // Load vanilla 灭绝一击 (FIRE.MKF[47]) for the 3 enemy-facing ground fissures
   lpCrackSpr = VFX_LoadMagicSpriteByName(L"灭绝一击", L"滅絕一擊", &iCrackSound, NULL, NULL);
   if (lpCrackSpr == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(47, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpCrackSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpCrackSpr, l, 47, gpGlobals->f.fpFIRE);
      }
   }
   if (lpCrackSpr != NULL)
   {
      nCrackFrames = PAL_SpriteGetNumFrames(lpCrackSpr);
   }

   // Play vanilla WuShen impact + 3 enemy-facing 灭绝一击 ground fissures
   {
      INT total = nEffFrames;
      if (nCrackFrames + 3 > total) total = nCrackFrames + 3;
      if (total < 14) total = 14;

      if (iCrackSound != 0)
      {
         AUDIO_PlaySound(iCrackSound);
      }

      dwTime = SDL_GetTicks();
      for (i = 0; i < total; i++)
      {
         if (i >= 2 && i <= total - 2)
         {
            VIDEO_ShakeScreen(i, 3);
         }

         VFX_BeginFrame(&dwTime, (DWORD)((iEffSpeed + 5) * 10));

         // 3 authentic 灭绝一击 fissures tearing from bottom-right toward top-left (enemies)
         if (lpCrackSpr != NULL && nCrackFrames > 0)
         {
            INT cf = (i < nCrackFrames) ? i : (nCrackFrames - 1);
            LPCBITMAPRLE cfr = PAL_SpriteGetFrame(lpCrackSpr, cf);
            if (cfr != NULL)
            {
               for (k = 0; k < 3; k++)
               {
                  VFX_BlitRLEFissureTowardEnemies(
                     cfr, gpScreen, fissureAnchors[k][0], fissureAnchors[k][1], 0.4915f);
               }
            }
         }

         // Original WuShen impact effect centered on enemy formation
         if (lpEffSpr != NULL && nEffFrames > 0 && i < nEffFrames)
         {
            LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpEffSpr, i);
            if (fr != NULL)
            {
               INT x = 120 + sEffXOff - PAL_RLEGetWidth(fr) / 2;
               INT y = 100 + sEffYOff - PAL_RLEGetHeight(fr);
               PAL_RLEBlitToSurface(fr, gpScreen, PAL_XY(x, y));
            }
         }

         VFX_EndFrame();
      }

      // Bake the 3 final carved fissures onto the battlefield floor (just like vanilla 灭绝一击/斩龙诀)
      if (lpCrackSpr != NULL && nCrackFrames > 0 && gpGlobals->wScreenWave < 9 && g_Battle.lpBackground != NULL)
      {
         LPCBITMAPRLE cfr = PAL_SpriteGetFrame(lpCrackSpr, nCrackFrames - 1);
         if (cfr != NULL)
         {
            for (k = 0; k < 3; k++)
            {
               VFX_BlitRLEFissureTowardEnemies(
                  cfr, g_Battle.lpBackground, fissureAnchors[k][0], fissureAnchors[k][1], 0.4915f);
            }
         }
      }
   }

   VIDEO_ShakeScreen(0, 0);
   if (lpEffSpr != NULL) free(lpEffSpr);
   if (lpCrackSpr != NULL) free(lpCrackSpr);
   (void)wPlayerIndex;
}

// Helper: play vanilla 鞭击 (长鞭苗女 FIRE.MKF[19]) in single or 3-position all-enemy mode,
// with original / gold / crimson / gold-crimson-alternating palette recoloring!
// iColorMode: 0=original, 1=gold(0x30,+2), 2=crimson(0x10,+1), 3=gold/crimson alt(hit1:G/R/G), 4=red/gold alt(hit2:R/G/R)
static VOID
VFX_PlayVanillaWhipAnim(
   WORD  wPlayerIndex,
   WORD  wWhipObjID,
   SHORT sHitTarget,
   BOOL  fAllThree,
   INT   iColorMode,
   BOOL  fSummon
)
{
   const int effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   LPSPRITE  lpSpriteEffect = NULL;
   INT       iEffectNum = 19; // Vanilla 鞭击 FIRE.MKF[19]
   SHORT     sXOff = -10, sYOff = -16;
   INT       iSound = 3;
   INT       iSpeed = 0;
   INT       l, n, i, k;
   DWORD     dwTime = SDL_GetTicks();

   if (wWhipObjID != 0 && wWhipObjID < MAX_OBJECTS)
   {
      WORD wMNum = gpGlobals->g.rgObject[wWhipObjID].magic.wMagicNumber;
      if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic)
      {
         iEffectNum = gpGlobals->g.lprgMagic[wMNum].wEffect;
         sXOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wXOffset;
         sYOff      = (SHORT)gpGlobals->g.lprgMagic[wMNum].wYOffset;
         iSound     = gpGlobals->g.lprgMagic[wMNum].wSound;
         iSpeed     = gpGlobals->g.lprgMagic[wMNum].wSpeed;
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

   if (wPlayerIndex != (WORD)-1 && !fSummon)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }
   PAL_BattleDelay(1, 0, TRUE);

   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);
      INT fw = (lpFrame != NULL) ? PAL_RLEGetWidth(lpFrame) : 0;
      INT fh = (lpFrame != NULL) ? PAL_RLEGetHeight(lpFrame) : 0;

      if (fSummon && i >= n - 4)
      {
         VIDEO_ShakeScreen(i, 2);
      }

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + (iSpeed + 5) * 10;

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (lpFrame != NULL)
      {
         if (!fAllThree)
         {
            SHORT t = VFX_ResolveTargetEnemy(sHitTarget);
            if (t >= 0)
            {
               INT x = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
               INT y = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
               if (iColorMode == 1)
               {
                  PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x30, 2);
               }
               else if (iColorMode == 2)
               {
                  PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x10, 1);
               }
               else
               {
                  PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
               }
            }
         }
         else
         {
            for (k = 0; k < 3; k++)
            {
               INT x = effectpos[k][0] + sXOff - fw / 2;
               INT y = effectpos[k][1] + sYOff - fh;
               if (iColorMode == 1)
               {
                  PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x30, 2);
               }
               else if (iColorMode == 2)
               {
                  PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x10, 1);
               }
               else if (iColorMode == 3 || iColorMode == 4)
               {
                  // Gold & Crimson alternating across the 3 whips (Hit 1: Gold/Red/Gold, Hit 2: Red/Gold/Red)
                  BOOL fGoldSlot = ((k + (iColorMode == 4 ? 1 : 0)) & 1) == 0;
                  if (fGoldSlot)
                  {
                     PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x30, 2);
                  }
                  else
                  {
                     PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), 0x10, 1);
                  }
               }
               else
               {
                  PAL_RLEBlitToSurface(lpFrame, gpScreen, PAL_XY(x, y));
               }
            }
         }
      }

      PAL_BattleUIUpdate();
      VIDEO_UpdateScreen(NULL);
   }

   VIDEO_ShakeScreen(0, 0);
   free(lpSpriteEffect);
}

// 灵蛇鞭: 100% 原版长鞭苗女单体鞭击特效
static VOID
VFX_PlayYR_LingSheBian(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   VFX_PlayVanillaWhipAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE, 0, FALSE);
}

// 金蛇缠丝: 原版长鞭苗女单体鞭击特效改金色 (0x30,+2)
static VOID
VFX_PlayYR_JinSheChanSi(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   VFX_PlayVanillaWhipAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE, 1, FALSE);
}

// 旋风鞭: 3 个原版长鞭苗女鞭击特效
static VOID
VFX_PlayYR_XuanFengBian(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   VFX_PlayVanillaWhipAnim(wPlayerIndex, wProxyObj, -1, TRUE, 0, FALSE);
}

// 乱红鞭影: 3 个绯红色长鞭苗女鞭击特效 (0x10,+1)
static VOID
VFX_PlayYR_LuanHongBianYing(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   VFX_PlayVanillaWhipAnim(wPlayerIndex, wProxyObj, -1, TRUE, 2, FALSE);
}

// 玄女 (神技): 九天玄女 3 帧全屏法相 + 3 个金红相间的原版鞭击特效 (一击金红金、二击红金红)
static VOID
VFX_PlayYR_XuanNvUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   BOOL fFollowUp = (g_Battle.lpSummonSprite != NULL);
   if (!fFollowUp)
   {
      VFX_BeginCustomSummonIntro(kSkillYR_WhipUlt, wPlayerIndex, wProxyObj, c, c->bBrightRed);
   }
   VFX_PlayVanillaWhipAnim((WORD)-1, wProxyObj, -1, TRUE, fFollowUp ? 4 : 3, TRUE);
}

// Helper: play any vanilla FIRE.MKF offensive magic animation identically to
// PAL_BattleShowPlayerOffMagicAnim, but recolored onto a target PAL 16-color ramp!
static VOID
VFX_PlayVanillaMagicRecolored(
   WORD  wPlayerIndex,
   WORD  wObjectID,
   SHORT sTarget,
   BOOL  fSummon,
   BYTE  bMonoColor,
   INT   iColorShift
)
{
   LPSPRITE lpSpriteEffect;
   INT      l, iMagicNum, iEffectNum, n, i, k, x, y, wave, blow;
   DWORD    dwTime = SDL_GetTicks();

   if (wObjectID == 0 || wObjectID >= MAX_OBJECTS)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   iMagicNum = gpGlobals->g.rgObject[wObjectID].magic.wMagicNumber;
   if (iMagicNum <= 0 || iMagicNum >= gpGlobals->g.nMagic)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   iEffectNum = gpGlobals->g.lprgMagic[iMagicNum].wEffect;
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
      LPCBITMAPRLE lpFrame;
      WORD         wType = gpGlobals->g.lprgMagic[iMagicNum].wType;
      SHORT        sXOff = (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wXOffset;
      SHORT        sYOff = (SHORT)gpGlobals->g.lprgMagic[iMagicNum].wYOffset;

      if (!gConfig.fIsWIN95 && i == gpGlobals->g.lprgMagic[iMagicNum].wFireDelay && wPlayerIndex != (WORD)-1)
      {
         g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
      }

      blow = ((g_Battle.iBlow > 0) ? RandomLong(0, g_Battle.iBlow) : RandomLong(g_Battle.iBlow, 0));
      for (k = 0; k <= g_Battle.wMaxEnemyIndex; k++)
      {
         if (g_Battle.rgEnemy[k].wObjectID == 0) continue;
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
         lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, k);
         if (!gConfig.fIsWIN95 && (i - gpGlobals->g.lprgMagic[iMagicNum].wFireDelay) % n == 0)
         {
            AUDIO_PlaySound(gpGlobals->g.lprgMagic[iMagicNum].wSound);
         }
      }
      else
      {
         VIDEO_ShakeScreen(i, 3);
         lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, (l - gpGlobals->g.lprgMagic[iMagicNum].wShake - 1) % n);
      }

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + (gpGlobals->g.lprgMagic[iMagicNum].wSpeed + 5) * 10;

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (lpFrame != NULL)
      {
         INT fw = PAL_RLEGetWidth(lpFrame);
         INT fh = PAL_RLEGetHeight(lpFrame);

         if (wType == kMagicTypeNormal)
         {
            SHORT t = VFX_ResolveTargetEnemy(sTarget);
            if (t >= 0)
            {
               x = PAL_X(g_Battle.rgEnemy[t].pos) + sXOff - fw / 2;
               y = PAL_Y(g_Battle.rgEnemy[t].pos) + sYOff - fh;
               PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), bMonoColor, iColorShift);
            }
         }
         else if (wType == kMagicTypeAttackAll)
         {
            const int effectpos[MAX_BATTLE_MAGICSPRITE_ITEMS][2] = {{70, 140}, {100, 110}, {160, 100}};
            for (k = 0; k < MAX_BATTLE_MAGICSPRITE_ITEMS; k++)
            {
               x = effectpos[k][0] + sXOff - fw / 2;
               y = effectpos[k][1] + sYOff - fh;
               PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), bMonoColor, iColorShift);
            }
         }
         else if (wType == kMagicTypeAttackWhole || wType == kMagicTypeAttackField)
         {
            x = ((wType == kMagicTypeAttackWhole) ? 120 : 160) + sXOff - fw / 2;
            y = ((wType == kMagicTypeAttackWhole) ? 100 : 200) + sYOff - fh;
            PAL_RLEBlitMonoColor(lpFrame, gpScreen, PAL_XY(x, y), bMonoColor, iColorShift);
         }
      }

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

// 铜钱镖 (初单): 原版铜钱镖改古铜/红铜色 (0xA0,-1)，与耀眼金钱拉开鲜明质感对比
static VOID
VFX_PlayYR_TongQianBiao(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   VFX_PlayVanillaMagicRecolored(wPlayerIndex, wProxyObj, sHitTarget, FALSE, 0xA0, -1);
}

// 穿心金镖 (高单): 与原版铜钱镖完全一致，改色为耀眼纯金色 (0x30,+2)
static VOID
VFX_PlayYR_ChuanXinJinBiao(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   VFX_PlayVanillaMagicRecolored(wPlayerIndex, wProxyObj, sHitTarget, FALSE, 0x30, 2);
}

// 天女散花 (初全): 原版乾坤一掷(3个铜钱)改古铜/红铜色 (0xA0,-1)
static VOID
VFX_PlayYR_TianNvSanHua(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   VFX_PlayVanillaMagicRecolored(wPlayerIndex, wProxyObj, -1, FALSE, 0xA0, -1);
}

// 乾坤一掷 (高全): 与原版乾坤一掷(3个铜钱)完全一致，改为3个耀眼纯金钱 (0x30,+2)
static VOID
VFX_PlayYR_QianKunGold(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   VFX_PlayVanillaMagicRecolored(wPlayerIndex, wProxyObj, -1, FALSE, 0x30, 2);
}

// 财神 (神技): 财神 3 帧全屏法相召唤 + 掷出 3 个耀眼纯金钱 (0x30,+2)
static VOID
VFX_PlayYR_CaiShenUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   VFX_BeginCustomSummonIntro(kSkillYR_ThrowUlt, wPlayerIndex, wProxyObj, c, c->bBrightYellow);
   VFX_PlayVanillaMagicRecolored((WORD)-1, wProxyObj, -1, TRUE, 0x30, 2);
}

// 凝神归元 (林月如专属改造): 几道简洁光线汇聚到目标角色头部
static VOID
VFX_PlayYR_NingShenGuiYuan(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   SHORT                 sTarget,
   const SKILLVFXCOLORS *c
)
{
   SHORT sT = (sTarget >= 0 && sTarget <= gpGlobals->wMaxPartyMemberIndex) ? sTarget : (SHORT)wPlayerIndex;
   INT   hx = PAL_X(g_Battle.rgPlayer[sT].pos);
   INT   hy = PAL_Y(g_Battle.rgPlayer[sT].pos) - 42;
   INT   i, k;
   DWORD dwTime = SDL_GetTicks();

   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   AUDIO_PlaySound(VFX_GetProxySound(wProxyObj, 162));

   for (i = 0; i < 16; i++)
   {
      VFX_BeginFrame(&dwTime, 52);

      // 5 clean slender pale-cyan/white rays converging smoothly onto target's head
      for (k = 0; k < 5; k++)
      {
         DOUBLE ang = -M_PI * 0.85 + k * (M_PI * 0.70 / 4.0);
         FLOAT  distOuter = 44.0f - (FLOAT)i * 2.4f;
         FLOAT  distInner = distOuter - 16.0f;
         if (distOuter < 2.0f) distOuter = 2.0f;
         if (distInner < 0.0f) distInner = 0.0f;
         {
            INT x0 = hx + (INT)(cos(ang) * distOuter);
            INT y0 = hy + (INT)(sin(ang) * distOuter);
            INT x1 = hx + (INT)(cos(ang) * distInner);
            INT y1 = hy + (INT)(sin(ang) * distInner);
            VFX_DrawLine(gpScreen, x0, y0, x1, y1, (k & 1) ? c->bWhite : c->bCyanWhite);
         }
      }

      // Gentle focused halo pulse right at crown of head
      if (i >= 7)
      {
         INT r = (i < 12) ? (i - 6) * 2 : (17 - i) * 2;
         if (r > 0)
         {
            VFX_DrawEllipseRing(gpScreen, hx, hy, r + 2, r / 2 + 1, 1, c->bBrightCyan);
            VFX_FillCircle(gpScreen, hx, hy, (r > 3) ? 2 : 1, c->bWhite);
         }
      }

      VFX_EndFrame();
   }

   for (i = 0; i < 5; i++)
   {
      g_Battle.rgPlayer[sT].iColorShift = i;
      PAL_BattleDelay(1, 0, TRUE);
   }
   for (i = 4; i >= 0; i--)
   {
      g_Battle.rgPlayer[sT].iColorShift = i;
      PAL_BattleDelay(1, 0, TRUE);
   }
}

// =========================================================================
// 3. Zhao Ling'er VFX (五行精修 / 女娲物理梦蛇 / 圣灵祝祷)
// =========================================================================

// Helper: decode a full-screen 320x200 RLE frame and blit either horizontally mirrored (for enemy side)
// or scaled & centered tightly on a single target enemy!
static VOID
VFX_BlitRLEFlipXOrFocus(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   BOOL         fFocusSingle,
   INT          focusX,
   INT          focusBottomY,
   FLOAT        flScale,
   INT          shiftY
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, x, y;
   UINT        uiLen, i;
   LPBYTE      decoded;

   if (p == NULL || lpDstSurface == NULL)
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
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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
         if (i + copyLen > uiLen) copyLen = uiLen - i;
         memcpy(&decoded[i], p, copyLen);
         p += T;
         i += copyLen;
      }
   }

   if (!fFocusSingle)
   {
      // Mirror 320x200 enemy-cast feather storm horizontally so the dense right-side vortex
      // lands squarely on the enemy formation (left half of screen) instead of our party!
      for (y = 0; y < srcH; y++)
      {
         INT py = y + shiftY;
         if (py < 0 || py >= lpDstSurface->h) continue;
         for (x = 0; x < srcW; x++)
         {
            BYTE pix = decoded[y * srcW + x];
            if (pix != VFX_TRANSPARENT_KEY)
            {
               INT px = (srcW - 1) - x;
               if (px >= 0 && px < lpDstSurface->w)
               {
                  ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
               }
            }
         }
      }
   }
   else
   {
      // Focus the swirling feather vortex tightly onto a single target enemy!
      // Concentrate pixels around the main vortex center (src cx ~ 225, bottom ~ 185)
      // scaled cleanly down around (focusX, focusBottomY).
      for (y = 0; y < srcH; y++)
      {
         for (x = 0; x < srcW; x++)
         {
            BYTE pix = decoded[y * srcW + x];
            if (pix != VFX_TRANSPARENT_KEY)
            {
               INT rx = (srcW - 1) - x; // mirror so spiral flows enemy-side
               INT px = focusX + (INT)((FLOAT)(rx - 95) * flScale);
               INT py = focusBottomY + (INT)((FLOAT)(y - 180) * flScale);
               if (px >= 0 && px < lpDstSurface->w && py >= 0 && py < lpDstSurface->h)
               {
                  ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
               }
            }
         }
      }
   }

   free(decoded);
}

// 狂风术 (风系高单): 复用原版狂风术 (FIRE.MKF[26]) 鹅毛旋风素材，浓缩聚焦于目标单体敌人身上
static VOID
VFX_PlayLE_KuangFengSingle(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   LPSPRITE lpWind = NULL;
   INT      iSound = 156;
   INT      nFrames, i;
   INT      tx = 110, ty = 100, tb = 120;
   DWORD    dwTime = SDL_GetTicks();

   lpWind = VFX_LoadMagicSpriteByName(L"狂风术", L"狂風術", &iSound, NULL, NULL);
   if (lpWind == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(26, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpWind = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpWind, l, 26, gpGlobals->f.fpFIRE);
      }
   }
   if (lpWind == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   nFrames = PAL_SpriteGetNumFrames(lpWind);
   VFX_GetEnemyCenter(VFX_ResolveTargetEnemy(sHitTarget), &tx, &ty, &tb);
   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);
   AUDIO_PlaySound((iSound != 0) ? iSound : VFX_GetProxySound(wProxyObj, 156));

   for (i = 0; i < nFrames; i++)
   {
      LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpWind, i);
      VFX_BeginFrame(&dwTime, 48);
      if (fr != NULL)
      {
         VFX_BlitRLEFlipXOrFocus(fr, gpScreen, TRUE, tx, tb + 8, 0.38f, 0);
      }
      VFX_EndFrame();
   }

   free(lpWind);
}

// 龙卷风 (风系高全): 复用原版狂风术 (FIRE.MKF[26]) 鹅毛风暴素材，水平镜像到敌方全体阵地
static VOID
VFX_PlayLE_LongJuanFengAll(
   WORD wPlayerIndex,
   WORD wProxyObj
)
{
   LPSPRITE lpWind = NULL;
   INT      iSound = 156;
   INT      nFrames, i;
   DWORD    dwTime = SDL_GetTicks();

   lpWind = VFX_LoadMagicSpriteByName(L"狂风术", L"狂風術", &iSound, NULL, NULL);
   if (lpWind == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(26, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpWind = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpWind, l, 26, gpGlobals->f.fpFIRE);
      }
   }
   if (lpWind == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   nFrames = PAL_SpriteGetNumFrames(lpWind);
   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);
   AUDIO_PlaySound((iSound != 0) ? iSound : VFX_GetProxySound(wProxyObj, 156));

   for (i = 0; i < nFrames; i++)
   {
      LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpWind, i);
      if (i >= 6 && i <= nFrames - 4)
      {
         VIDEO_ShakeScreen(i, 2);
      }
      VFX_BeginFrame(&dwTime, 48);
      if (fr != NULL)
      {
         VFX_BlitRLEFlipXOrFocus(fr, gpScreen, FALSE, 0, 0, 1.0f, -14);
      }
      VFX_EndFrame();
   }

   VIDEO_ShakeScreen(0, 0);
   free(lpWind);
}

// Helper: crop a crisp 1:1 native-pixel vertical shower column from Caiyi's 天女散花 (FIRE.MKF[18], 320x200)
// and drop it strictly onto a single target enemy (no full-screen spread, zero scaling blur!)
static VOID
VFX_BlitRLEColumnOnTarget(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          targetX,
   INT          targetBottomY,
   INT          colHalfW
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, x, y;
   UINT        uiLen, i;
   LPBYTE      decoded;
   INT         srcX0, srcX1, dstYShift;

   if (p == NULL || lpDstSurface == NULL)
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
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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
         if (i + copyLen > uiLen) copyLen = uiLen - i;
         memcpy(&decoded[i], p, copyLen);
         p += T;
         i += copyLen;
      }
   }

   srcX0 = (srcW / 2) - colHalfW;
   srcX1 = (srcW / 2) + colHalfW;
   if (srcX0 < 0) srcX0 = 0;
   if (srcX1 > srcW) srcX1 = srcW;
   dstYShift = (targetBottomY + 6) - srcH;

   for (y = 0; y < srcH; y++)
   {
      INT py = y + dstYShift;
      if (py < 0 || py >= lpDstSurface->h || py > targetBottomY + 8) continue;
      for (x = srcX0; x < srcX1; x++)
      {
         BYTE pix = decoded[y * srcW + x];
         if (pix != VFX_TRANSPARENT_KEY)
         {
            INT px = targetX + (x - srcW / 2);
            if (px >= 0 && px < lpDstSurface->w)
            {
               ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = pix;
            }
         }
      }
   }

   free(decoded);
}

// 冰雹 (冰系高单): 复用彩依原版「天女散花」(FIRE.MKF[18])，精简聚焦为落在目标单体上的冰晶花雨
static VOID
VFX_PlayLE_IceHailSingle(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   LPSPRITE lpHail = NULL;
   INT      iSound = 274;
   INT      nFrames, i, total;
   INT      tx = 110, ty = 100, tb = 120;
   DWORD    dwTime = SDL_GetTicks();

   lpHail = VFX_LoadMagicSpriteByName(L"天女散花", L"天女散花", &iSound, NULL, NULL);
   if (lpHail == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(18, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpHail = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpHail, l, 18, gpGlobals->f.fpFIRE);
      }
   }
   if (lpHail == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   nFrames = PAL_SpriteGetNumFrames(lpHail);
   VFX_GetEnemyCenter(VFX_ResolveTargetEnemy(sHitTarget), &tx, &ty, &tb);
   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);
   AUDIO_PlaySound((iSound != 0) ? iSound : VFX_GetProxySound(wProxyObj, 274));

   total = (nFrames > 0) ? (nFrames * 2) : 24;
   for (i = 0; i < total; i++)
   {
      LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpHail, i % nFrames);
      VFX_BeginFrame(&dwTime, 50);
      if (fr != NULL)
      {
         VFX_BlitRLEColumnOnTarget(fr, gpScreen, tx, tb, 42);
      }
      VFX_EndFrame();
   }

   free(lpHail);
}

// 地裂 (土系高单): 复用原版「地裂天崩」(FIRE.MKF[20])，等比缩小聚焦至单个敌人脚下
static VOID
VFX_PlayLE_EarthCrackSingle(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   LPSPRITE lpCrack = NULL;
   INT      iSound = 120;
   INT      nFrames, i;
   INT      tx = 110, ty = 100, tb = 120;
   DWORD    dwTime = SDL_GetTicks();

   lpCrack = VFX_LoadMagicSpriteByName(L"地裂天崩", L"地裂天崩", &iSound, NULL, NULL);
   if (lpCrack == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(20, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpCrack = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpCrack, l, 20, gpGlobals->f.fpFIRE);
      }
   }
   if (lpCrack == NULL)
   {
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   nFrames = PAL_SpriteGetNumFrames(lpCrack);
   VFX_GetEnemyCenter(VFX_ResolveTargetEnemy(sHitTarget), &tx, &ty, &tb);
   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);
   AUDIO_PlaySound((iSound != 0) ? iSound : VFX_GetProxySound(wProxyObj, 120));

   for (i = 0; i < nFrames; i++)
   {
      LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpCrack, i);
      if (i >= 1 && i <= nFrames - 2)
      {
         VIDEO_ShakeScreen(i, 2);
      }
      VFX_BeginFrame(&dwTime, 95);
      if (fr != NULL)
      {
         VFX_DrawScaledRLE(fr, gpScreen, tx, tb + 12, 0.52f, FALSE, 0);
      }
      VFX_EndFrame();
   }

   // Leave the shrunk single-target fissure mark on the battlefield floor (matching vanilla 地裂天崩)
   if (nFrames > 0 && gpGlobals->wScreenWave < 9 && g_Battle.lpBackground != NULL)
   {
      LPCBITMAPRLE frLast = PAL_SpriteGetFrame(lpCrack, nFrames - 1);
      if (frLast != NULL)
      {
         VFX_DrawScaledRLE(frLast, g_Battle.lpBackground, tx, tb + 12, 0.52f, FALSE, 0);
      }
   }

   VIDEO_ShakeScreen(0, 0);
   free(lpCrack);
}

// Helper: load a FIRE.MKF chunk directly (e.g. FIRE[40] shockwave rings, FIRE[20] earth crack)
static LPSPRITE
VFX_LoadFireChunkSprite(
   INT  iChunk,
   INT *pOutFrames
)
{
   LPSPRITE lpSpr = NULL;
   if (gpGlobals != NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(iChunk, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpr, l, iChunk, gpGlobals->f.fpFIRE);
      }
   }
   if (pOutFrames != NULL)
   {
      *pOutFrames = (lpSpr != NULL) ? PAL_SpriteGetNumFrames(lpSpr) : 0;
   }
   return lpSpr;
}

// Helper: blit one MengShe heavy-hit impact burst at (anchorX, anchorY, footY).
// - Low tier (fStrengthened=FALSE): enlarged original MengShe starburst (DATA[10] fr 9..11 @ 1.55x) + crisp radial shock ring.
// - High tier & Nuwa Ult (fStrengthened=TRUE): giant original starburst (DATA[10] fr 9..11 @ 2.05x) +
//   authentic FIRE[40] concentric shockwave rings + shrunk FIRE[20] earth-shatter fissure!
static VOID
VFX_BlitMengSheHeavyImpactAt(
   INT                   anchorX,
   INT                   anchorY,
   INT                   footY,
   INT                   subStep,
   BOOL                  fStrengthened,
   LPSPRITE              lpRingSpr,
   INT                   nRingFrames,
   LPSPRITE              lpCrackSpr,
   INT                   nCrackFrames,
   const SKILLVFXCOLORS *c
)
{
   INT maxSteps = fStrengthened ? 12 : 8;
   INT baseIdx = (gpGlobals != NULL) ? (gpGlobals->g.rgwBattleEffectIndex[5][1] * 3) : 9;

   if (subStep < 0 || subStep >= maxSteps)
   {
      return;
   }

   // Strengthened Layer 1: shrunk vanilla 地裂天崩 (FIRE[20]) earth-crack under impact point
   if (fStrengthened && lpCrackSpr != NULL && nCrackFrames > 0 && subStep >= 1)
   {
      INT cf = (subStep - 1) / 2;
      if (cf >= nCrackFrames) cf = nCrackFrames - 1;
      {
         LPCBITMAPRLE cfr = PAL_SpriteGetFrame(lpCrackSpr, cf);
         if (cfr != NULL)
         {
            VFX_DrawScaledRLE(cfr, gpScreen, anchorX, footY + 8, 0.36f, FALSE, 0);
         }
      }
   }

   // Strengthened Layer 2: authentic vanilla FIRE[40] concentric shockwave rings expanding fast
   if (fStrengthened && lpRingSpr != NULL && nRingFrames > 0 && subStep < 10)
   {
      INT rf = (subStep * nRingFrames) / 10;
      if (rf >= nRingFrames) rf = nRingFrames - 1;
      {
         LPCBITMAPRLE rfr = PAL_SpriteGetFrame(lpRingSpr, rf);
         if (rfr != NULL)
         {
            INT rh = PAL_RLEGetHeight(rfr);
            FLOAT rScale = 0.78f;
            VFX_DrawScaledRLE(rfr, gpScreen, anchorX,
               anchorY + (INT)((FLOAT)rh * rScale * 0.5f), rScale, FALSE, 0);
         }
      }
   }

   // Crisp golden impact shock ring (clean & snappy for low tier, extra punch for strengthened)
   if (!fStrengthened && subStep <= 4)
   {
      INT r = 10 + subStep * 7;
      VFX_DrawEllipseRing(gpScreen, anchorX, anchorY, r, (INT)(r * 0.65f), 1,
         (subStep <= 1) ? c->bWhite : c->bGold);
   }
   else if (fStrengthened && subStep <= 3)
   {
      INT r = 14 + subStep * 9;
      VFX_DrawEllipseRing(gpScreen, anchorX, anchorY, r, (INT)(r * 0.62f), 2,
         (subStep <= 1) ? c->bWhite : c->bBrightYellow);
   }

   // Core Layer: authentic original MengShe hit starburst (DATA[10] frames 9..11), enlarged for heavy-hit weight!
   if (g_Battle.lpEffectSprite != NULL)
   {
      INT starSteps = fStrengthened ? 8 : 6;
      if (subStep < starSteps)
      {
         INT frOff = (subStep * 3) / starSteps;
         if (frOff > 2) frOff = 2;
         {
            LPCBITMAPRLE sfr = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, baseIdx + frOff);
            if (sfr != NULL)
            {
               FLOAT flScale = fStrengthened ? 2.05f : 1.55f;
               INT   sh = PAL_RLEGetHeight(sfr);
               INT   bottomY = anchorY + (INT)((FLOAT)sh * flScale * 0.5f);
               // Bright white-gold core flash on initial impact frame for strengthened heavy hit
               if (fStrengthened && subStep == 0)
               {
                  VFX_DrawScaledRLE(sfr, gpScreen, anchorX, bottomY, flScale * 1.12f, TRUE, c->bWhite);
               }
               VFX_DrawScaledRLE(sfr, gpScreen, anchorX, bottomY, flScale, FALSE, 0);
            }
         }
      }
   }
}

// Shared heavy-hit runner for 灵蛇摆尾 (初单1) / 蛇尾重抽 (高单1) / 蛇尾横扫 (初全3) / 腾蛇翻浪 (高全3) / 女娲 (神技3)
static VOID
VFX_PlayLE_SnakeHeavyHit(
   WORD                  wPlayerIndex,
   SHORT                 sHitTarget,
   BOOL                  fAllThree,
   BOOL                  fStrengthened,
   BOOL                  fFromSummon,
   const SKILLVFXCOLORS *c
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   LPSPRITE  lpRingSpr = NULL;
   LPSPRITE  lpCrackSpr = NULL;
   INT       nRingFrames = 0, nCrackFrames = 0;
   INT       stepLen = fStrengthened ? 12 : 8;
   INT       totalFrames = fAllThree ? (stepLen + 6) : stepLen;
   INT       tx = 110, ty = 100, tb = 120;
   INT       i, k;
   DWORD     dwTime = SDL_GetTicks();

   (void)wPlayerIndex;

   if (fStrengthened)
   {
      lpRingSpr  = VFX_LoadFireChunkSprite(40, &nRingFrames);  // Vanilla FIRE[40] concentric shockwave rings
      lpCrackSpr = VFX_LoadFireChunkSprite(20, &nCrackFrames); // Vanilla FIRE[20] 地裂天崩 earth shatter
   }

   if (!fAllThree)
   {
      VFX_GetEnemyCenter(VFX_ResolveTargetEnemy(sHitTarget), &tx, &ty, &tb);
   }

   for (i = 0; i < totalFrames; i++)
   {
      // Crisp heavy impact sounds (staggered on all-enemy 3-hit bursts)
      if (!fAllThree)
      {
         if (i == 0)
         {
            AUDIO_PlaySound(146);
            if (fStrengthened) AUDIO_PlaySound(120);
         }
      }
      else
      {
         if (i == 0 || i == 3 || i == 6)
         {
            AUDIO_PlaySound(146);
            if (fStrengthened && i == 0) AUDIO_PlaySound(120);
         }
      }

      if (i <= totalFrames - 2)
      {
         INT shake = fFromSummon ? 4 : (fStrengthened ? 3 : (fAllThree ? 2 : 1));
         VIDEO_ShakeScreen(i, shake);
      }

      VFX_BeginFrame(&dwTime, fStrengthened ? 48 : 44);

      if (!fAllThree)
      {
         VFX_BlitMengSheHeavyImpactAt(tx, ty, tb, i, fStrengthened,
            lpRingSpr, nRingFrames, lpCrackSpr, nCrackFrames, c);
      }
      else
      {
         for (k = 0; k < 3; k++)
         {
            INT sub = i - k * 3;
            if (sub >= 0 && sub < stepLen)
            {
               VFX_BlitMengSheHeavyImpactAt(
                  effectpos[k][0], effectpos[k][1] - 22, effectpos[k][1],
                  sub, fStrengthened, lpRingSpr, nRingFrames, lpCrackSpr, nCrackFrames, c);
            }
         }
      }

      VFX_EndFrame();
   }

   VIDEO_ShakeScreen(0, 0);
   if (lpRingSpr != NULL) free(lpRingSpr);
   if (lpCrackSpr != NULL) free(lpCrackSpr);
}

// 灵蛇摆尾 (初单: 1个重击) / 蛇尾重抽 (高单: 1个加强重击)
static VOID
VFX_PlayLE_SnakeSingle(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   SHORT                 sHitTarget,
   BOOL                  fHeavyCrack,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   VFX_PlayLE_SnakeHeavyHit(wPlayerIndex, sHitTarget, FALSE, fHeavyCrack, FALSE, c);
}

// 蛇尾横扫 (初全: 3个重击) / 腾蛇翻浪 (高全: 3个加强重击)
static VOID
VFX_PlayLE_SnakeAll(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   BOOL                  fHeavyCrack,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   VFX_PlayLE_SnakeHeavyHit(wPlayerIndex, -1, TRUE, fHeavyCrack, FALSE, c);
}

// 女娲 (神技): 女性神音(雪妖) + 3 帧人首蛇身女娲法相甩尾攻击 + 敌阵全体 3 处加强重击
static VOID
VFX_PlayLE_NuWaUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   BOOL fFollowUp = (g_Battle.lpSummonSprite != NULL);
   if (!fFollowUp)
   {
      VFX_BeginCustomSummonIntro(kSkillLE_SnakeUlt, wPlayerIndex, wProxyObj, c, c->bJade);
   }
   VFX_PlayLE_SnakeHeavyHit(wPlayerIndex, -1, TRUE, TRUE, TRUE, c);
}

// =========================================================================
// Holy Blessing Ice-Celadon White-Jade Palette & Lotus Helpers
// (Strictly matching the luminous pale ice-celadon / white-jade lotus palette,
//  avoiding murky dark toxic greens!)
// =========================================================================

// Build a 16-level luminous ice-celadon / white-jade LUT matched to live palette:
// low lum -> soft cool celadon-teal; mid -> translucent mint-jade; high -> radiant white-jade/pure white.
static VOID
VFX_BuildCeladonHolyLut(
   const SDL_Color *rgPal,
   BYTE             rgLut[16]
)
{
   static const BYTE c_rgTargetRGB[16][3] = {
      {  44, 118, 118 },
      {  54, 138, 134 },
      {  66, 158, 148 },
      {  80, 178, 164 },
      {  98, 198, 180 },
      { 118, 214, 196 },
      { 138, 228, 210 },
      { 158, 238, 220 },
      { 178, 246, 228 },
      { 196, 250, 236 },
      { 212, 252, 242 },
      { 226, 252, 246 },
      { 238, 254, 250 },
      { 246, 255, 252 },
      { 252, 255, 254 },
      { 255, 255, 255 }
   };
   INT i;

   if (rgPal == NULL)
   {
      for (i = 0; i < 16; i++)
      {
         rgLut[i] = (i < 10) ? (BYTE)(0x88 + (i * 7) / 10) : (BYTE)(0x7D + ((i - 10) * 2) / 5);
      }
      return;
   }

   for (i = 0; i < 16; i++)
   {
      rgLut[i] = VFX_FindNearestPaletteColor(rgPal, c_rgTargetRGB[i][0], c_rgTargetRGB[i][1], c_rgTargetRGB[i][2]);
   }
}

// Blit a PAL RLE frame (such as vanilla 炎咒 FIRE.MKF[7]) remapped by pixel luminance onto
// our luminous ice-celadon / white-jade 16-level LUT!
static VOID
VFX_BlitRLECeladonRemapped(
   LPCBITMAPRLE     lpBitmapRLE,
   SDL_Surface     *lpDstSurface,
   INT              dstX,
   INT              dstY,
   const SDL_Color *rgPal,
   const BYTE       rgCeladonLut[16]
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, i, total;

   if (p == NULL || lpDstSurface == NULL)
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

   p += 4;
   total = srcW * srcH;
   for (i = 0; i < total; )
   {
      BYTE T = *p++;
      if ((T & 0x80) && T <= 0x80 + (UINT)srcW)
      {
         i += (INT)(T - 0x80);
      }
      else
      {
         INT j;
         for (j = 0; j < T && i < total; j++, i++)
         {
            BYTE pix = *p++;
            INT  px = dstX + (i % srcW);
            INT  py = dstY + (i / srcW);
            if (px >= 0 && px < lpDstSurface->w && py >= 0 && py < lpDstSurface->h)
            {
               INT lum;
               if (rgPal != NULL)
               {
                  // Perceived luminance 0..15 boosted slightly so holy light stays radiant white-celadon
                  INT lval = (rgPal[pix].r * 30 + rgPal[pix].g * 59 + rgPal[pix].b * 11) / 100;
                  lum = (lval * 15) / 230;
                  if (lum > 15) lum = 15;
               }
               else
               {
                  lum = pix & 0x0F;
               }
               ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + px] = rgCeladonLut[lum];
            }
         }
      }
   }
}

// Helper: minimal pale ice-celadon / white-jade holy shield dome shimmer in front of party
static VOID
VFX_DrawPartyJadeShieldFlash(
   SDL_Surface *surf,
   INT          phase,
   const BYTE   rgCeladonLut[16]
)
{
   INT p;
   for (p = 0; p <= gpGlobals->wMaxPartyMemberIndex; p++)
   {
      WORD wRole = gpGlobals->rgParty[p].wPlayerRole;
      if (gpGlobals->g.PlayerRoles.rgwHP[wRole] == 0) continue;
      {
         INT px = PAL_X(g_Battle.rgPlayer[p].pos);
         INT py = PAL_Y(g_Battle.rgPlayer[p].pos) - 22;
         INT r  = 16 + (phase & 3);
         VFX_DrawEllipseRing(surf, px, py, r, r + 6, 1, rgCeladonLut[9]);
         if ((phase & 1) == 0)
         {
            VFX_DrawEllipseRing(surf, px, py, r - 2, r + 4, 1, rgCeladonLut[14]);
         }
      }
   }
}

// Helper: load vanilla 炎咒 (FIRE.MKF[7]) for celadon falling-orb / lotus detonation explosion
static LPSPRITE
VFX_LoadYanZhouSprite(
   INT *pOutSound,
   INT *pOutFrames
)
{
   INT      iSound = 115;
   LPSPRITE lpSpr = VFX_LoadMagicSpriteByName(L"炎咒", L"炎咒", &iSound, NULL, NULL);
   if (lpSpr == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(7, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpr, l, 7, gpGlobals->f.fpFIRE);
      }
   }
   if (pOutSound != NULL) *pOutSound = (iSound != 0) ? iSound : 115;
   if (pOutFrames != NULL) *pOutFrames = (lpSpr != NULL) ? PAL_SpriteGetNumFrames(lpSpr) : 0;
   return lpSpr;
}

// Helper: load vanilla 炼狱真火 (FIRE.MKF[12]) for grand ice-celadon lotus detonation explosion
static LPSPRITE
VFX_LoadLianYuZhenHuoSprite(
   INT   *pOutSound,
   INT   *pOutFrames,
   SHORT *pOutXOff,
   SHORT *pOutYOff
)
{
   INT      iSound = 117;
   SHORT    sXOff = -2, sYOff = -10;
   LPSPRITE lpSpr = VFX_LoadMagicSpriteByName(L"炼狱真火", L"煉獄真火", &iSound, &sXOff, &sYOff);
   if (lpSpr == NULL && gpGlobals->f.fpFIRE != NULL)
   {
      INT l = PAL_MKFGetDecompressedSize(12, gpGlobals->f.fpFIRE);
      if (l > 0)
      {
         lpSpr = (LPSPRITE)UTIL_malloc(l);
         PAL_MKFDecompressChunk((LPBYTE)lpSpr, l, 12, gpGlobals->f.fpFIRE);
      }
   }
   if (pOutSound != NULL)  *pOutSound  = (iSound != 0) ? iSound : 117;
   if (pOutFrames != NULL) *pOutFrames = (lpSpr != NULL) ? PAL_SpriteGetNumFrames(lpSpr) : 0;
   if (pOutXOff != NULL)   *pOutXOff   = sXOff;
   if (pOutYOff != NULL)   *pOutYOff   = sYOff;
   return lpSpr;
}

// 圣灵咒 (初单: 1个) / 灵光普照 (初全: 3个):
// 类似原版「炎咒」(FIRE.MKF[7]) 从上往下砸落并在落地后爆炸，改为清冽冰青白玉圣光配色！
static VOID
VFX_PlayLE_HolyOrbDrop(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree
)
{
   const INT        effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   const SDL_Color *rgPal = VIDEO_GetPalette();
   BYTE             rgCeladonLut[16];
   INT              iSound = 115, nFrames = 0, i, k;
   LPSPRITE         lpOrb = VFX_LoadYanZhouSprite(&iSound, &nFrames);
   DWORD            dwTime = SDL_GetTicks();

   (void)wProxyObj;
   VFX_BuildCeladonHolyLut(rgPal, rgCeladonLut);

   if (lpOrb == NULL || nFrames <= 0)
   {
      if (lpOrb != NULL) free(lpOrb);
      PAL_BattleDelay(4, 0, TRUE);
      return;
   }

   if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   PAL_BattleDelay(1, 0, TRUE);
   AUDIO_PlaySound(iSound);

   for (i = 0; i < nFrames; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpOrb, i);
      VFX_BeginFrame(&dwTime, 55);

      if (lpFrame != NULL)
      {
         INT fw = PAL_RLEGetWidth(lpFrame);
         INT fh = PAL_RLEGetHeight(lpFrame);
         if (!fAllThree)
         {
            SHORT t = VFX_ResolveTargetEnemy(sHitTarget);
            if (t >= 0)
            {
               INT x = PAL_X(g_Battle.rgEnemy[t].pos) - fw / 2;
               INT y = PAL_Y(g_Battle.rgEnemy[t].pos) - fh;
               VFX_BlitRLECeladonRemapped(lpFrame, gpScreen, x, y, rgPal, rgCeladonLut);
            }
         }
         else
         {
            for (k = 0; k < 3; k++)
            {
               INT x = effectpos[k][0] - fw / 2;
               INT y = effectpos[k][1] - fh;
               VFX_BlitRLECeladonRemapped(lpFrame, gpScreen, x, y, rgPal, rgCeladonLut);
            }
         }
      }

      if (i >= nFrames - 4)
      {
         VFX_DrawPartyJadeShieldFlash(gpScreen, i, rgCeladonLut);
      }

      VFX_EndFrame();
   }

   free(lpOrb);
}

// 圣灵镇压 (高单: 1朵) / 净世莲华 (高全: 3朵) / 圣灵神技 (法相后3朵):
// 敌人身上浮现冰青白玉青莲 (holy_lotus_f0..f3.png)，从花苞 → 半绽 → 盛开 → 蓄爆，
// 随后以青莲色原版「炼狱真火」(FIRE.MKF[12]) 爆裂！
static VOID
VFX_PlayLE_HolyLotusBloomCore(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree,
   BOOL  fFromSummon
)
{
   const INT        effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   const SDL_Color *rgPal = VIDEO_GetPalette();
   BYTE             rgCeladonLut[16];
   LPSPRITE         lpLotus = NULL;
   INT              nLotusFrames = 0;
   INT              iExplSnd = 117, nExplFrames = 0;
   SHORT            sExplXOff = -2, sExplYOff = -10;
   LPSPRITE         lpExpl = VFX_LoadLianYuZhenHuoSprite(&iExplSnd, &nExplFrames, &sExplXOff, &sExplYOff);
   INT              i, k, f, totalFrames;
   INT              tx = 110, ty = 100, tb = 120;
   DWORD            dwTime;

   (void)wProxyObj;
   VFX_BuildCeladonHolyLut(rgPal, rgCeladonLut);

   // Load 4-frame blooming ice-celadon white-jade lotus (holy_lotus_f0..f3.png)
   if (rgPal != NULL)
   {
      LPBYTE rgIdx[4];
      INT    rgW[4], rgH[4];
      INT    loaded = 0;
      for (f = 0; f < 4; f++)
      {
         char  szName[64];
         int   imgW = 0, imgH = 0;
         BYTE *rgba;
         snprintf(szName, sizeof(szName), "holy_lotus_f%d.png", f);
         rgba = VFX_LoadPNGFileRGBA(szName, &imgW, &imgH);
         if (rgba == NULL) break;
         if (VFX_QuantizeRGBAFrame(rgba, imgW, imgH, 76, 76, rgPal,
                &rgIdx[loaded], &rgW[loaded], &rgH[loaded]))
         {
            loaded++;
         }
         stbi_image_free(rgba);
      }
      if (loaded > 0)
      {
         lpLotus = PAL_SkillVfxEncodeMultiFrameSprite(
            (const BYTE *const *)rgIdx, rgW, rgH, loaded, VFX_TRANSPARENT_KEY);
         nLotusFrames = loaded;
         for (f = 0; f < loaded; f++) free(rgIdx[f]);
      }
   }

   if (!fAllThree)
   {
      VFX_GetEnemyCenter(VFX_ResolveTargetEnemy(sHitTarget), &tx, &ty, &tb);
   }

   if (!fFromSummon)
   {
      if (wPlayerIndex != (WORD)-1) g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
      PAL_BattleDelay(1, 0, TRUE);
   }
   AUDIO_PlaySound(162); // Sacred chime as the lotus bud manifests & blooms
   dwTime = SDL_GetTicks();

   // Phase 1 (frames 0..14): bud -> half-open -> full bloom -> radiant flare
   // Phase 2 (frames 15..15+nExplFrames): celadon-lotus 炼狱真火 detonation!
   totalFrames = 15 + ((nExplFrames > 0) ? nExplFrames : 10);
   for (i = 0; i < totalFrames; i++)
   {
      if (i == 15)
      {
         AUDIO_PlaySound(iExplSnd);
      }
      if (i >= 15 && i <= totalFrames - 3)
      {
         VIDEO_ShakeScreen(i, fFromSummon ? 3 : (fAllThree ? 2 : 1));
      }

      VFX_BeginFrame(&dwTime, 55);

      if (i < 15)
      {
         INT lf = 0;
         if (i < 4) lf = 0;
         else if (i < 8) lf = 1;
         else if (i < 12) lf = 2;
         else lf = 3;
         if (nLotusFrames > 0 && lf >= nLotusFrames) lf = nLotusFrames - 1;

         if (lpLotus != NULL && nLotusFrames > 0)
         {
            LPCBITMAPRLE fr = PAL_SpriteGetFrame(lpLotus, lf);
            if (fr != NULL)
            {
               INT fw = PAL_RLEGetWidth(fr);
               INT fh = PAL_RLEGetHeight(fr);
               if (!fAllThree)
               {
                  PAL_RLEBlitToSurface(fr, gpScreen, PAL_XY(tx - fw / 2, tb - fh + 4));
               }
               else
               {
                  for (k = 0; k < 3; k++)
                  {
                     PAL_RLEBlitToSurface(fr, gpScreen,
                        PAL_XY(effectpos[k][0] - fw / 2, effectpos[k][1] - fh + 4));
                  }
               }
            }
         }
      }
      else
      {
         INT ei = i - 15;
         if (lpExpl != NULL && ei < nExplFrames)
         {
            LPCBITMAPRLE efr = PAL_SpriteGetFrame(lpExpl, ei);
            if (efr != NULL)
            {
               INT fw = PAL_RLEGetWidth(efr);
               INT fh = PAL_RLEGetHeight(efr);
               if (!fAllThree)
               {
                  VFX_BlitRLECeladonRemapped(efr, gpScreen,
                     tx + sExplXOff - fw / 2, tb + sExplYOff - fh, rgPal, rgCeladonLut);
               }
               else
               {
                  for (k = 0; k < 3; k++)
                  {
                     VFX_BlitRLECeladonRemapped(efr, gpScreen,
                        effectpos[k][0] + sExplXOff - fw / 2,
                        effectpos[k][1] + sExplYOff - fh,
                        rgPal, rgCeladonLut);
                  }
               }
            }
         }
      }

      if (i >= totalFrames - 5)
      {
         VFX_DrawPartyJadeShieldFlash(gpScreen, i, rgCeladonLut);
      }

      VFX_EndFrame();
   }

   VIDEO_ShakeScreen(0, 0);
   if (lpLotus != NULL) free(lpLotus);
   if (lpExpl != NULL) free(lpExpl);
}

static VOID
VFX_PlayLE_HolyLotusBloom(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget,
   BOOL  fAllThree
)
{
   VFX_PlayLE_HolyLotusBloomCore(wPlayerIndex, wProxyObj, sHitTarget, fAllThree, FALSE);
}

// 圣灵 (神技): 圣灵 3 帧法相降临 + 与高级全体「净世莲华」相同的 3 朵盛开青莲与青莲色「炼狱真火」连环爆裂 + 全队圣灵护盾
static VOID
VFX_PlayLE_ShengLingUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   const SDL_Color *rgPal = VIDEO_GetPalette();
   BYTE             rgCeladonLut[16];

   VFX_BuildCeladonHolyLut(rgPal, rgCeladonLut);
   VFX_BeginCustomSummonIntro(kSkillLE_HolyUlt, wPlayerIndex, wProxyObj, c, rgCeladonLut[11]);
   VFX_PlayLE_HolyLotusBloomCore(wPlayerIndex, wProxyObj, -1, TRUE, TRUE);
}

// =========================================================================
// 4. A'nu VFX (赤练咒蛇反转对位 + 苗刀系原版巫月神刀攻击特效)
// =========================================================================

// Helper: horizontally mirror vanilla 咒蛇 (FIRE.MKF[42], 228x93) and align its trajectory
// so frame 0 emerges directly from A'nu's staff tip (staffX, staffY) and frames 28..36 bite
// directly onto the target enemy's face (faceX, faceY).
static VOID
VFX_BlitFlippedZhouShe(
   LPCBITMAPRLE lpBitmapRLE,
   SDL_Surface *lpDstSurface,
   INT          staffX,
   INT          staffY,
   INT          faceX,
   INT          faceY
)
{
   const BYTE *p = (const BYTE *)lpBitmapRLE;
   INT         srcW, srcH, dx, y;
   UINT        uiLen, i;
   LPBYTE      decoded;
   INT         spanX, xMin, xMax;

   if (p == NULL || lpDstSurface == NULL)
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
   memset(decoded, VFX_TRANSPARENT_KEY, uiLen);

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

   // In original 228x93 FIRE[42], snake emerges at (x=12, y=45) and strikes at (x=216, y=75).
   // After horizontal mirror, u=0 maps to staff tip (staffX, staffY) and u=1 maps to enemy face (faceX, faceY).
   spanX = staffX - faceX;
   if (spanX < 64) spanX = 64;
   xMin = faceX - 18;
   xMax = staffX + 18;
   if (xMin < 0) xMin = 0;
   if (xMax >= lpDstSurface->w) xMax = lpDstSurface->w - 1;

   for (dx = xMin; dx <= xMax; dx++)
   {
      FLOAT u = (FLOAT)(staffX - dx) / (FLOAT)spanX;
      // Map u in [0..1] back to original unflipped x in [12..216]
      INT sx = (INT)(12.0f + u * 204.0f + 0.5f);
      FLOAT baseY_src, baseY_dst;
      INT   yOff;

      if (sx < 0 || sx >= srcW) continue;
      baseY_src = 45.0f + u * 30.0f;
      baseY_dst = (FLOAT)staffY + u * (FLOAT)(faceY - staffY);
      yOff = (INT)(baseY_dst - baseY_src + ((baseY_dst >= baseY_src) ? 0.5f : -0.5f));

      for (y = 0; y < srcH; y++)
      {
         BYTE pix = decoded[y * srcW + sx];
         if (pix != VFX_TRANSPARENT_KEY)
         {
            INT py = y + yOff;
            if (py >= 0 && py < lpDstSurface->h)
            {
               ((LPBYTE)lpDstSurface->pixels)[py * lpDstSurface->pitch + dx] = pix;
            }
         }
      }
   }

   free(decoded);
}

// 赤练咒蛇 (蛊术高单): 原版咒蛇 (FIRE.MKF[42]) 水平反转并精准对位，从阿奴杖尖飞扑至敌人脸上
static VOID
VFX_PlayAN_ChiLianZhouShe(
   WORD  wPlayerIndex,
   WORD  wProxyObj,
   SHORT sHitTarget
)
{
   LPSPRITE lpSpriteEffect = NULL;
   INT      iEffectNum = 42; // Vanilla 咒蛇 FIRE.MKF[42]
   INT      iSound = 173;
   INT      iSpeed = 0;
   INT      l, n, i;
   INT      staffX = 228, staffY = 126;
   INT      faceX = 110, faceY = 86;
   SHORT    t;
   DWORD    dwTime = SDL_GetTicks();

   if (wProxyObj != 0 && wProxyObj < MAX_OBJECTS)
   {
      WORD wMNum = gpGlobals->g.rgObject[wProxyObj].magic.wMagicNumber;
      if (wMNum > 0 && wMNum < (WORD)gpGlobals->g.nMagic)
      {
         iEffectNum = gpGlobals->g.lprgMagic[wMNum].wEffect;
         iSound     = gpGlobals->g.lprgMagic[wMNum].wSound;
         iSpeed     = gpGlobals->g.lprgMagic[wMNum].wSpeed;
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

   if (wPlayerIndex != (WORD)-1 && wPlayerIndex <= gpGlobals->wMaxPartyMemberIndex)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
      // Frame 6 of A'nu's staff sprite F[4] extends the staff tip ~34px left, ~32px up from feet
      staffX = PAL_X(g_Battle.rgPlayer[wPlayerIndex].pos) - 34;
      staffY = PAL_Y(g_Battle.rgPlayer[wPlayerIndex].pos) - 32;
   }

   t = VFX_ResolveTargetEnemy(sHitTarget);
   if (t >= 0)
   {
      INT eh = 48;
      faceX = PAL_X(g_Battle.rgEnemy[t].pos);
      faceY = PAL_Y(g_Battle.rgEnemy[t].pos);
      if (g_Battle.rgEnemy[t].lpSprite != NULL)
      {
         LPCBITMAPRLE ef = PAL_SpriteGetFrame(
            g_Battle.rgEnemy[t].lpSprite, g_Battle.rgEnemy[t].wCurrentFrame);
         if (ef != NULL) eh = PAL_RLEGetHeight(ef);
      }
      faceY -= (eh * 2) / 3;
   }

   PAL_BattleDelay(1, 0, TRUE);
   if (iSound != 0)
   {
      AUDIO_PlaySound(iSound);
   }

   for (i = 0; i < n; i++)
   {
      LPCBITMAPRLE lpFrame = PAL_SpriteGetFrame(lpSpriteEffect, i);

      PAL_DelayUntil(dwTime);
      dwTime = SDL_GetTicks() + (DWORD)((iSpeed + 4) * 10);

      PAL_BattleMakeScene();
      VIDEO_CopyEntireSurface(g_Battle.lpSceneBuf, gpScreen);

      if (lpFrame != NULL)
      {
         VFX_BlitFlippedZhouShe(lpFrame, gpScreen, staffX, staffY, faceX, faceY);
      }

      PAL_BattleUIUpdate();
      VIDEO_UpdateScreen(NULL);
   }

   free(lpSpriteEffect);
}

// Helper: blit one 巫月神刀 attack slash (g_Battle.lpEffectSprite frames baseIdx..baseIdx+2)
// sweeping diagonally down-left just like vanilla PAL_BattleShowPlayerAttackAnim,
// with optional blood-crimson glow halo & trailing shadow for Advanced/Ultimate skills!
static VOID
VFX_BlitWuYueSlashAt(
   INT  baseIdx,
   INT  anchorX,
   INT  anchorY,
   INT  subStep,
   BOOL fBloodAura
)
{
   INT maxSteps = fBloodAura ? 8 : 6;
   INT frIdx;
   LPCBITMAPRLE fr;
   INT sx, sy, bx, by;

   if (g_Battle.lpEffectSprite == NULL || subStep < 0 || subStep >= maxSteps)
   {
      return;
   }

   if (subStep < 6)
   {
      frIdx = baseIdx + (subStep / 2);
      fr = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, frIdx);
      if (fr == NULL)
      {
         return;
      }

      sx = anchorX - subStep * 6;
      sy = anchorY + subStep * 6;
      bx = sx - PAL_RLEGetWidth(fr) / 2;
      by = sy - PAL_RLEGetHeight(fr);

      if (fBloodAura)
      {
         // Trailing deep-crimson motion afterimage from previous step
         if (subStep > 0)
         {
            LPCBITMAPRLE prevFr = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, baseIdx + ((subStep - 1) / 2));
            if (prevFr != NULL)
            {
               INT psx = anchorX - (subStep - 1) * 6;
               INT psy = anchorY + (subStep - 1) * 6;
               INT pbx = psx - PAL_RLEGetWidth(prevFr) / 2;
               INT pby = psy - PAL_RLEGetHeight(prevFr);
               PAL_RLEBlitMonoColor(prevFr, gpScreen, PAL_XY(pbx + 3, pby - 2), 0x10, -1);
            }
         }

         // Glowing blood-crimson aura hugging the exact hand-drawn blade contour
         PAL_RLEBlitMonoColor(fr, gpScreen, PAL_XY(bx - 3, by + 2), 0x10, 1);
         PAL_RLEBlitMonoColor(fr, gpScreen, PAL_XY(bx + 3, by - 2), 0x10, 0);
         PAL_RLEBlitMonoColor(fr, gpScreen, PAL_XY(bx - 1, by - 1), 0x10, 1);
      }

      // Crisp original 巫月神刀 steel slash right on top
      PAL_RLEBlitToSurface(fr, gpScreen, PAL_XY(bx, by));
   }
   else if (fBloodAura)
   {
      // Lingering blood-crimson light afterimage fading out after the slash passes
      fr = PAL_SpriteGetFrame(g_Battle.lpEffectSprite, baseIdx + 2);
      if (fr != NULL)
      {
         INT shift = (subStep == 6) ? 0 : -2;
         sx = anchorX - 5 * 6 - (subStep - 5) * 4;
         sy = anchorY + 5 * 6 + (subStep - 5) * 4;
         bx = sx - PAL_RLEGetWidth(fr) / 2;
         by = sy - PAL_RLEGetHeight(fr);
         PAL_RLEBlitMonoColor(fr, gpScreen, PAL_XY(bx, by), 0x10, shift);
      }
   }
}

static INT
VFX_GetWuYueAttackEffectBaseIndex(
   VOID
)
{
   // Sprite F[7] is A'nu wielding Miao Blade / 巫月神刀 (rgwBattleEffectIndex[7][1] * 3 == 0)
   if (gpGlobals != NULL)
   {
      return gpGlobals->g.rgwBattleEffectIndex[7][1] * 3;
   }
   return 0;
}

static INT
VFX_GetWuYueWeaponSound(
   VOID
)
{
   if (gpGlobals != NULL && gpGlobals->g.PlayerRoles.rgwWeaponSound[SKILL_ROLE_ANU] != 0)
   {
      return gpGlobals->g.PlayerRoles.rgwWeaponSound[SKILL_ROLE_ANU];
   }
   return 145;
}

static VOID
VFX_PlayWuYueBladeAnim(
   WORD  wPlayerIndex,
   SHORT sHitTarget,
   BOOL  fAllThree,
   BOOL  fBloodAura
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   INT       baseIdx = VFX_GetWuYueAttackEffectBaseIndex();
   INT       iSnd = VFX_GetWuYueWeaponSound();
   INT       stepLen = fBloodAura ? 8 : 6;
   INT       totalFrames = fAllThree ? (stepLen + 4) : stepLen;
   INT       i, k;
   DWORD     dwTime = SDL_GetTicks();

   if (wPlayerIndex != (WORD)-1)
   {
      g_Battle.rgPlayer[wPlayerIndex].wCurrentFrame = 6;
   }

   if (!fAllThree)
   {
      SHORT t = VFX_ResolveTargetEnemy(sHitTarget);
      INT   ax = 110, ay = 100;
      if (t >= 0)
      {
         INT eh = 48;
         ax = PAL_X(g_Battle.rgEnemy[t].pos);
         ay = PAL_Y(g_Battle.rgEnemy[t].pos);
         if (g_Battle.rgEnemy[t].lpSprite != NULL)
         {
            LPCBITMAPRLE ef = PAL_SpriteGetFrame(
               g_Battle.rgEnemy[t].lpSprite, g_Battle.rgEnemy[t].wCurrentFrame);
            if (ef != NULL) eh = PAL_RLEGetHeight(ef);
         }
         ay = ay - eh / 3 + 10;
      }

      AUDIO_PlaySound(iSnd);
      for (i = 0; i < totalFrames; i++)
      {
         VFX_BeginFrame(&dwTime, 44);
         VFX_BlitWuYueSlashAt(baseIdx, ax, ay, i, fBloodAura);
         VFX_EndFrame();
      }
   }
   else
   {
      for (i = 0; i < totalFrames; i++)
      {
         if (i == 0 || i == 2 || i == 4)
         {
            AUDIO_PlaySound(iSnd);
         }
         VFX_BeginFrame(&dwTime, 44);
         for (k = 0; k < 3; k++)
         {
            INT sub = i - k * 2;
            if (sub >= 0 && sub < stepLen)
            {
               VFX_BlitWuYueSlashAt(baseIdx, effectpos[k][0] + 12, effectpos[k][1] - 12, sub, fBloodAura);
            }
         }
         VFX_EndFrame();
      }
   }
}

// 鬼影斩 (初单): 1 个原版巫月神刀攻击特效
static VOID
VFX_PlayAN_GuiYingZhan(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   SHORT                 sHitTarget,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   (void)c;
   VFX_PlayWuYueBladeAnim(wPlayerIndex, sHitTarget, FALSE, FALSE);
}

// 裂魂斩 (高单): 1 个原版巫月神刀攻击特效 + 血色光影特效
static VOID
VFX_PlayAN_LieHunZhan(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   SHORT                 sHitTarget,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   (void)c;
   VFX_PlayWuYueBladeAnim(wPlayerIndex, sHitTarget, FALSE, TRUE);
}

// 落英刀舞 (初全): 3 个原版巫月神刀攻击特效
static VOID
VFX_PlayAN_LuoYingDaoWu(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   (void)c;
   VFX_PlayWuYueBladeAnim(wPlayerIndex, -1, TRUE, FALSE);
}

// 鬼影乱舞 (高全): 3 个原版巫月神刀攻击特效 + 血色光影特效
static VOID
VFX_PlayAN_GuiYingLuanWu(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   (void)wProxyObj;
   (void)c;
   VFX_PlayWuYueBladeAnim(wPlayerIndex, -1, TRUE, TRUE);
}

// 苗祖 (神技): 白苗女战神先祖 3 帧全屏法相 + 两轮疾速巫月神刀血色光影连斩全屏
static VOID
VFX_PlayAN_MiaoZuUlt(
   WORD                  wPlayerIndex,
   WORD                  wProxyObj,
   const SKILLVFXCOLORS *c
)
{
   const INT effectpos[3][2] = { { 70, 140 }, { 100, 110 }, { 160, 100 } };
   INT       baseIdx = VFX_GetWuYueAttackEffectBaseIndex();
   INT       iSnd = VFX_GetWuYueWeaponSound();
   INT       i, k;
   DWORD     dwTime;

   VFX_BeginCustomSummonIntro(kSkillAN_BladeUlt, wPlayerIndex, wProxyObj, c, c->bSilver);
   dwTime = SDL_GetTicks();

   for (i = 0; i < 20; i++)
   {
      if (i == 0 || i == 2 || i == 4 || i == 8 || i == 10 || i == 12)
      {
         AUDIO_PlaySound(iSnd);
      }
      if (i >= 8 && i <= 17)
      {
         VIDEO_ShakeScreen(i, 3);
      }
      VFX_BeginFrame(&dwTime, 44);

      // Wave 1: 3 razor-sharp 巫月神刀 slashes with blood-crimson aura
      for (k = 0; k < 3; k++)
      {
         INT sub1 = i - k * 2;
         if (sub1 >= 0 && sub1 < 8)
         {
            VFX_BlitWuYueSlashAt(baseIdx, effectpos[k][0] + 12, effectpos[k][1] - 12, sub1, TRUE);
         }
      }

      // Wave 2: swift follow-up cross-offset 3 slashes with blood-crimson aura
      for (k = 0; k < 3; k++)
      {
         INT sub2 = i - (8 + (2 - k) * 2);
         if (sub2 >= 0 && sub2 < 8)
         {
            VFX_BlitWuYueSlashAt(baseIdx, effectpos[k][0] + 22, effectpos[k][1] - 20, sub2, TRUE);
         }
      }

      VFX_EndFrame();
   }

   VIDEO_ShakeScreen(0, 0);
}

// =========================================================================
// Public Skill VFX Dispatchers
// =========================================================================

BOOL
PAL_SkillVfxHasCustomOffAnim(
   SKILLID         skillId
)
{
   switch (skillId)
   {
   // Li Xiaoyao
   case kSkillXY_SwordSingleAdv:
   case kSkillXY_SwordAllAdv:
   case kSkillXY_TalismanSingle:
   case kSkillXY_TalismanSingleAdv:
   case kSkillXY_TalismanAll:
   case kSkillXY_TalismanAllAdv:
   case kSkillXY_TalismanUlt:
   case kSkillXY_QigongSingle:
   case kSkillXY_QigongSingleAdv:
   case kSkillXY_QigongAll:
   case kSkillXY_QigongAllAdv:
   case kSkillXY_QigongUlt:
   // Lin Yueru
   case kSkillYR_LinSingle:
   case kSkillYR_LinUlt:
   case kSkillYR_WhipSingle:
   case kSkillYR_WhipSingleAdv:
   case kSkillYR_WhipAll:
   case kSkillYR_WhipAllAdv:
   case kSkillYR_WhipUlt:
   case kSkillYR_ThrowSingle:
   case kSkillYR_ThrowSingleAdv:
   case kSkillYR_ThrowAll:
   case kSkillYR_ThrowAllAdv:
   case kSkillYR_ThrowUlt:
   // Zhao Ling'er
   case kSkillLE_WindSingleAdv:
   case kSkillLE_WindAll:
   case kSkillLE_IceSingleAdv:
   case kSkillLE_EarthSingleAdv:
   case kSkillLE_SnakeSingle:
   case kSkillLE_SnakeSingleAdv:
   case kSkillLE_SnakeAll:
   case kSkillLE_SnakeAllAdv:
   case kSkillLE_SnakeUlt:
   case kSkillLE_HolySingle:
   case kSkillLE_HolySingleAdv:
   case kSkillLE_HolyAll:
   case kSkillLE_HolyAllAdv:
   case kSkillLE_HolyUlt:
   // A'nu: 赤练咒蛇 (flipped 咒蛇) & Miao Blade (Poison/Gu swarms remain in fight.c)
   case kSkillAN_GuSingleAdv:
   case kSkillAN_BladeSingle:
   case kSkillAN_BladeSingleAdv:
   case kSkillAN_BladeAll:
   case kSkillAN_BladeAllAdv:
   case kSkillAN_BladeUlt:
      return TRUE;
   default:
      return FALSE;
   }
}

BOOL
PAL_SkillVfxHasCustomDefAnim(
   SKILLID         skillId
)
{
   return (skillId == kSkillYR_HealEmergency);
}

VOID
PAL_SkillVfxPlayOffAnim(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj,
   SHORT           sHitTarget
)
{
   SKILLVFXCOLORS c;
   PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);

   switch (skillId)
   {
   // Li Xiaoyao
   case kSkillXY_SwordSingleAdv:    VFX_PlayXY_ZhanYaoJian(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillXY_SwordAllAdv:       VFX_PlayXY_TianJian(wPlayerIndex, wProxyObj); break;
   case kSkillXY_TalismanSingle:    VFX_PlayXY_TianShiFuAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE, TRUE, FALSE); break;
   case kSkillXY_TalismanSingleAdv: VFX_PlayXY_TianShiFuAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE, FALSE, FALSE); break;
   case kSkillXY_TalismanAll:       VFX_PlayXY_TianShiFuAnim(wPlayerIndex, wProxyObj, -1, TRUE, TRUE, FALSE); break;
   case kSkillXY_TalismanAllAdv:    VFX_PlayXY_TianShiFuAnim(wPlayerIndex, wProxyObj, -1, TRUE, FALSE, FALSE); break;
   case kSkillXY_TalismanUlt:       VFX_PlayXY_DaoZunUlt(wPlayerIndex, wProxyObj, &c); break;
   case kSkillXY_QigongSingle:      VFX_PlayXY_HeTiQiGongAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE); break;
   case kSkillXY_QigongSingleAdv:   VFX_PlayXY_HuoLongZhangAnim(wPlayerIndex, wProxyObj, sHitTarget, FALSE, FALSE); break;
   case kSkillXY_QigongAll:         VFX_PlayXY_HeTiQiGongAnim(wPlayerIndex, wProxyObj, -1, TRUE); break;
   case kSkillXY_QigongAllAdv:      VFX_PlayXY_HuoLongZhangAnim(wPlayerIndex, wProxyObj, -1, TRUE, FALSE); break;
   case kSkillXY_QigongUlt:         VFX_PlayXY_DouZunUlt(wPlayerIndex, wProxyObj, &c); break;

   // Lin Yueru
   case kSkillYR_LinSingle:         VFX_PlayYR_QiJianZhi(wPlayerIndex, wProxyObj, sHitTarget, &c); break;
   case kSkillYR_LinUlt:            VFX_PlayYR_WuShenUlt(wPlayerIndex, wProxyObj, &c); break;
   case kSkillYR_WhipSingle:        VFX_PlayYR_LingSheBian(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillYR_WhipSingleAdv:     VFX_PlayYR_JinSheChanSi(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillYR_WhipAll:           VFX_PlayYR_XuanFengBian(wPlayerIndex, wProxyObj); break;
   case kSkillYR_WhipAllAdv:        VFX_PlayYR_LuanHongBianYing(wPlayerIndex, wProxyObj); break;
   case kSkillYR_WhipUlt:           VFX_PlayYR_XuanNvUlt(wPlayerIndex, wProxyObj, &c); break;
   case kSkillYR_ThrowSingle:       VFX_PlayYR_TongQianBiao(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillYR_ThrowSingleAdv:    VFX_PlayYR_ChuanXinJinBiao(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillYR_ThrowAll:          VFX_PlayYR_TianNvSanHua(wPlayerIndex, wProxyObj); break;
   case kSkillYR_ThrowAllAdv:       VFX_PlayYR_QianKunGold(wPlayerIndex, wProxyObj); break;
   case kSkillYR_ThrowUlt:          VFX_PlayYR_CaiShenUlt(wPlayerIndex, wProxyObj, &c); break;

   // Zhao Ling'er
   case kSkillLE_WindSingleAdv:     VFX_PlayLE_KuangFengSingle(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillLE_WindAll:           VFX_PlayLE_LongJuanFengAll(wPlayerIndex, wProxyObj); break;
   case kSkillLE_IceSingleAdv:      VFX_PlayLE_IceHailSingle(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillLE_EarthSingleAdv:    VFX_PlayLE_EarthCrackSingle(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillLE_SnakeSingle:       VFX_PlayLE_SnakeSingle(wPlayerIndex, wProxyObj, sHitTarget, FALSE, &c); break;
   case kSkillLE_SnakeSingleAdv:    VFX_PlayLE_SnakeSingle(wPlayerIndex, wProxyObj, sHitTarget, TRUE, &c); break;
   case kSkillLE_SnakeAll:          VFX_PlayLE_SnakeAll(wPlayerIndex, wProxyObj, FALSE, &c); break;
   case kSkillLE_SnakeAllAdv:       VFX_PlayLE_SnakeAll(wPlayerIndex, wProxyObj, TRUE, &c); break;
   case kSkillLE_SnakeUlt:          VFX_PlayLE_NuWaUlt(wPlayerIndex, wProxyObj, &c); break;
   case kSkillLE_HolySingle:        VFX_PlayLE_HolyOrbDrop(wPlayerIndex, wProxyObj, sHitTarget, FALSE); break;
   case kSkillLE_HolySingleAdv:     VFX_PlayLE_HolyLotusBloom(wPlayerIndex, wProxyObj, sHitTarget, FALSE); break;
   case kSkillLE_HolyAll:           VFX_PlayLE_HolyOrbDrop(wPlayerIndex, wProxyObj, -1, TRUE); break;
   case kSkillLE_HolyAllAdv:        VFX_PlayLE_HolyLotusBloom(wPlayerIndex, wProxyObj, -1, TRUE); break;
   case kSkillLE_HolyUlt:           VFX_PlayLE_ShengLingUlt(wPlayerIndex, wProxyObj, &c); break;

   // A'nu Gu (赤练咒蛇) & Miao Blade
   case kSkillAN_GuSingleAdv:       VFX_PlayAN_ChiLianZhouShe(wPlayerIndex, wProxyObj, sHitTarget); break;
   case kSkillAN_BladeSingle:       VFX_PlayAN_GuiYingZhan(wPlayerIndex, wProxyObj, sHitTarget, &c); break;
   case kSkillAN_BladeSingleAdv:    VFX_PlayAN_LieHunZhan(wPlayerIndex, wProxyObj, sHitTarget, &c); break;
   case kSkillAN_BladeAll:          VFX_PlayAN_LuoYingDaoWu(wPlayerIndex, wProxyObj, &c); break;
   case kSkillAN_BladeAllAdv:       VFX_PlayAN_GuiYingLuanWu(wPlayerIndex, wProxyObj, &c); break;
   case kSkillAN_BladeUlt:          VFX_PlayAN_MiaoZuUlt(wPlayerIndex, wProxyObj, &c); break;

   default:
      PAL_BattleDelay(4, 0, TRUE);
      break;
   }
}

VOID
PAL_SkillVfxPlayDefAnim(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj,
   SHORT           sTarget
)
{
   SKILLVFXCOLORS c;
   PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);

   if (skillId == kSkillYR_HealEmergency)
   {
      VFX_PlayYR_NingShenGuiYuan(wPlayerIndex, wProxyObj, sTarget, &c);
      return;
   }

   PAL_BattleDelay(4, 0, TRUE);
}

VOID
PAL_SkillVfxBeginSummonIntro(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj
)
{
   SKILLVFXCOLORS c;
   BYTE bAura;
   PAL_SkillVfxMatchColors(VIDEO_GetPalette(), &c);

   switch (skillId)
   {
   case kSkillAN_PoisonUlt: bAura = c.bJade; break;
   case kSkillAN_GuUlt:     bAura = c.bViolet; break;
   default:                 bAura = c.bGold; break;
   }

   VFX_BeginCustomSummonIntro(skillId, wPlayerIndex, wProxyObj, &c, bAura);
}
