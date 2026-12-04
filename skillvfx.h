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

#ifndef SKILLVFX_H
#define SKILLVFX_H

#include "common.h"
#include "skillredesign.h"

PAL_C_LINKAGE_BEGIN

typedef struct tagSKILLVFXCOLORS
{
   BYTE bWhite;
   BYTE bBrightYellow;
   BYTE bGold;
   BYTE bAmber;
   BYTE bBronze;
   BYTE bDarkBronze;
   BYTE bBrightRed;
   BYTE bCrimson;
   BYTE bDarkRed;
   BYTE bCyanWhite;
   BYTE bBrightCyan;
   BYTE bJade;
   BYTE bDeepJade;
   BYTE bDarkGreen;
   BYTE bSkyBlue;
   BYTE bRoyalBlue;
   BYTE bDeepBlue;
   BYTE bViolet;
   BYTE bPurple;
   BYTE bSilver;
   BYTE bLightGray;
   BYTE bDarkGray;
   BYTE bBlack;
   BYTE bBrown;
   BYTE bDarkBrown;
} SKILLVFXCOLORS;

BOOL
PAL_SkillVfxHasCustomOffAnim(
   SKILLID         skillId
);

BOOL
PAL_SkillVfxHasCustomDefAnim(
   SKILLID         skillId
);

VOID
PAL_SkillVfxPlayOffAnim(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj,
   SHORT           sHitTarget
);

VOID
PAL_SkillVfxPlayDefAnim(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj,
   SHORT           sTarget
);

VOID
PAL_SkillVfxBeginSummonIntro(
   SKILLID         skillId,
   WORD            wPlayerIndex,
   WORD            wProxyObj
);

LPCSTR
PAL_SkillVfxGetSummonFilename(
   SKILLID         skillId
);

VOID
PAL_SkillVfxMatchColors(
   const SDL_Color *rgPalette,
   SKILLVFXCOLORS  *lpColors
);

LPSPRITE
PAL_SkillVfxEncodeSingleFrameSprite(
   const BYTE      *lpIndexedPixels,
   INT              iWidth,
   INT              iHeight,
   BYTE             bTransparentKey
);

LPSPRITE
PAL_SkillVfxEncodeMultiFrameSprite(
   const BYTE *const *rgIndexedPixels,
   const INT       *rgWidths,
   const INT       *rgHeights,
   INT              iFrameCount,
   BYTE             bTransparentKey
);

LPSPRITE
PAL_SkillVfxBuildSpriteFromRGBA(
   const BYTE      *lpRGBA,
   INT              iSrcW,
   INT              iSrcH,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
);

LPSPRITE
PAL_SkillVfxLoadLingerStaffSprite(
   VOID
);

VOID
PAL_SkillVfxBlitYellowPaperTalismanFrame(
   LPCBITMAPRLE     lpFrame,
   LPCBITMAPRLE     lpRefFrame,
   SDL_Surface     *lpDstSurface,
   INT              dstX,
   INT              dstY
);

LPSPRITE
PAL_SkillVfxLoadStoryPngSprite(
   LPCSTR           szFilename,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
);

LPSPRITE
PAL_SkillVfxLoadStoryPngMultiFrameSprite(
   const LPCSTR    *rgszFilenames,
   INT              iFrameCount,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette
);

INT
PAL_SkillVfxLoadStoryPngRLEBitmap(
   LPCSTR           szFilename,
   INT              iMaxW,
   INT              iMaxH,
   const SDL_Color *rgPalette,
   LPBYTE           lpOutBuf,
   INT              iOutBufSize
);

PAL_C_LINKAGE_END

#endif // SKILLVFX_H
