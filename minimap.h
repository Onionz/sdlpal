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

#ifndef MINIMAP_H
#define MINIMAP_H

#include "common.h"
#include "global.h"
#include "map.h"

#define MINIMAP_GRID_SIZE        128
#define MINIMAP_MAP_SIZE         64
#define MINIMAP_BORDER           2
#define MINIMAP_WIDTH            (MINIMAP_MAP_SIZE + MINIMAP_BORDER * 2)
#define MINIMAP_HEIGHT           (MINIMAP_MAP_SIZE + MINIMAP_BORDER * 2)
#define MINIMAP_MARGIN_RIGHT     4
#define MINIMAP_MARGIN_TOP       4
#define MINIMAP_POS_X            (320 - MINIMAP_WIDTH - MINIMAP_MARGIN_RIGHT)
#define MINIMAP_POS_Y            MINIMAP_MARGIN_TOP

#define MINIMAP_TILE_VOID        0
#define MINIMAP_TILE_WALL        1
#define MINIMAP_TILE_WALKABLE    2
#define MINIMAP_TILE_HIDDEN_PATH 3

typedef enum tagMINIMAPMODE
{
   kMinimapLocal = 0,
   kMinimapFull  = 1,
   kMinimapOff   = 2,
   kMinimapModeCount
} MINIMAPMODE;

typedef enum tagMINIMAPEVENTTYPE
{
   kMinimapEventNone           = 0,
   kMinimapEventNPC            = 1,
   kMinimapEventSwitch         = 2,
   kMinimapEventPortal         = 3,
   kMinimapEventChest          = 4,
   kMinimapEventHiddenTreasure = 5,
   kMinimapEventMonster        = 6,
   kMinimapEventTypeCount
} MINIMAPEVENTTYPE;

typedef struct tagMINIMAPCOLORS
{
   BYTE bBorderOuter;
   BYTE bBorderInner;
   BYTE bVoid;
   BYTE bWall;
   BYTE bWalkable;
   BYTE bHiddenPath;
   BYTE bViewport;
   BYTE bEventNPC;
   BYTE bEventSwitch;
   BYTE bEventPortal;
   BYTE bEventChest;
   BYTE bEventHidden;
   BYTE bEventMonster;
   BYTE bPlayer;
   BYTE bPlayerDir;
} MINIMAPCOLORS, *LPMINIMAPCOLORS;

PAL_C_LINKAGE_BEGIN

VOID
PAL_FreeMinimap(
   VOID
);

VOID
PAL_MinimapCycleMode(
   VOID
);

MINIMAPMODE
PAL_MinimapGetMode(
   VOID
);

VOID
PAL_MinimapSetMode(
   MINIMAPMODE          mode
);

VOID
PAL_MinimapResetFromConfig(
   VOID
);

VOID
PAL_MinimapMatchColors(
   const SDL_Color     *rgPalette,
   MINIMAPCOLORS       *lpColors
);

VOID
PAL_MinimapBuildTerrain(
   LPCPALMAP            lpMap,
   BYTE                 abTerrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE]
);

MINIMAPEVENTTYPE
PAL_MinimapClassifyEvent(
   const EVENTOBJECT   *lpEvtObj,
   WORD                 wEventObjectID,
   const SCRIPTENTRY   *lprgScriptEntry,
   INT                  nScriptEntry
);

VOID
PAL_MinimapRenderBuffer(
   const BYTE            abTerrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE],
   const MINIMAPCOLORS  *lpColors,
   MINIMAPMODE           mode,
   INT                   iPlayerX,
   INT                   iPlayerY,
   WORD                  wPartyDirection,
   PAL_POS               viewport,
   const EVENTOBJECT    *lprgEventObject,
   INT                   iEventStart,
   INT                   iEventEnd,
   const SCRIPTENTRY    *lprgScriptEntry,
   INT                   nScriptEntry,
   BYTE                  abOutPixels[MINIMAP_WIDTH * MINIMAP_HEIGHT]
);

VOID
PAL_DrawMinimap(
   VOID
);

PAL_C_LINKAGE_END

#endif
