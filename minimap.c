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

#define MINIMAP_SCRIPT_SCAN_LIMIT   64
#define MINIMAP_SCRIPT_QUEUE_SIZE   32

#define MINIMAP_FLAG_BATTLE         (1u << 0)
#define MINIMAP_FLAG_LOOT           (1u << 1)
#define MINIMAP_FLAG_PORTAL         (1u << 2)
#define MINIMAP_FLAG_SWITCH         (1u << 3)
#define MINIMAP_FLAG_CHASE          (1u << 4)
#define MINIMAP_FLAG_NONEMPTY       (1u << 5)

static MINIMAPMODE       g_eMinimapMode     = kMinimapOff;
static SDL_Surface      *g_lpMinimapSurface = NULL;

static BYTE              g_abTerrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE];
static LPCPALMAP         g_lpCachedMap      = NULL;
static INT               g_iCachedMapNum    = -1;
static WORD              g_wCachedScene     = 0xFFFF;

static MINIMAPCOLORS     g_MinimapColors;
static WORD              g_wCachedPalette   = 0xFFFF;
static BOOL              g_fCachedNight     = FALSE;
static BOOL              g_fColorsValid     = FALSE;

static INT
PAL_MinimapClamp(
   INT               iVal,
   INT               iMin,
   INT               iMax
)
{
   if (iVal < iMin)
   {
      return iMin;
   }
   if (iVal > iMax)
   {
      return iMax;
   }
   return iVal;
}

static BYTE
PAL_MinimapFindColor(
   const SDL_Color  *rgPalette,
   INT               r,
   INT               g,
   INT               b,
   INT               iExclude1,
   INT               iExclude2
)
{
   INT      i;
   INT      iBestIdx = 0;
   INT      iBestDist = INT_MAX;

   //
   // Search palette indices 0..254 (index 255 is reserved as transparent key).
   //
   for (i = 0; i < 255; i++)
   {
      INT dr, dg, db, iDist;

      if (i == iExclude1 || i == iExclude2)
      {
         continue;
      }

      dr = (INT)rgPalette[i].r - r;
      dg = (INT)rgPalette[i].g - g;
      db = (INT)rgPalette[i].b - b;
      iDist = dr * dr * 2 + dg * dg * 4 + db * db * 3;

      if (iDist < iBestDist)
      {
         iBestDist = iDist;
         iBestIdx = i;
      }
   }

   return (BYTE)iBestIdx;
}

VOID
PAL_MinimapMatchColors(
   const SDL_Color  *rgPalette,
   MINIMAPCOLORS    *lpColors
)
/*++
  Purpose:

    Resolve the best palette indices for minimap elements from the given
    256-color palette, or populate fallback PAL UI indices when NULL.

  Parameters:

    [IN]  rgPalette - pointer to 256-entry palette, or NULL for fallback.

    [OUT] lpColors  - resolved palette indices.

  Return value:

    None.

--*/
{
   if (lpColors == NULL)
   {
      return;
   }

   if (rgPalette == NULL)
   {
      lpColors->bBorderOuter  = 0x00;
      lpColors->bBorderInner  = 0x0A;
      lpColors->bVoid         = 0x05;
      lpColors->bWall         = 0x04;
      lpColors->bWalkable     = 0x01;
      lpColors->bHiddenPath   = 0x02;
      lpColors->bViewport     = 0x07;
      lpColors->bEventNPC     = 0x0B;
      lpColors->bEventSwitch  = 0x29;
      lpColors->bEventPortal  = 0x8D;
      lpColors->bEventChest   = 0x2D;
      lpColors->bEventHidden  = 0x2D;
      lpColors->bEventMonster = 0x1A;
      lpColors->bPlayer       = 0x4F;
      lpColors->bPlayerDir    = 0x8D;
      return;
   }

   lpColors->bBorderOuter  = PAL_MinimapFindColor(rgPalette, 0, 0, 0, -1, -1);
   lpColors->bWalkable     = PAL_MinimapFindColor(rgPalette, 24, 24, 28, -1, -1);
   lpColors->bVoid         = PAL_MinimapFindColor(rgPalette, 92, 92, 96, lpColors->bWalkable, -1);
   lpColors->bWall         = PAL_MinimapFindColor(rgPalette, 72, 72, 76, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bHiddenPath   = PAL_MinimapFindColor(rgPalette, 44, 48, 52, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bBorderInner  = PAL_MinimapFindColor(rgPalette, 168, 168, 168, lpColors->bBorderOuter, lpColors->bWalkable);
   lpColors->bViewport     = PAL_MinimapFindColor(rgPalette, 128, 128, 128, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bEventNPC     = PAL_MinimapFindColor(rgPalette, 168, 184, 208, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bEventSwitch  = PAL_MinimapFindColor(rgPalette, 232, 144, 48, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bEventPortal  = PAL_MinimapFindColor(rgPalette, 88, 172, 240, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bEventChest   = PAL_MinimapFindColor(rgPalette, 252, 232, 72, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bEventHidden  = lpColors->bEventChest;
   lpColors->bEventMonster = PAL_MinimapFindColor(rgPalette, 224, 56, 44, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bPlayer       = PAL_MinimapFindColor(rgPalette, 255, 255, 255, lpColors->bWalkable, lpColors->bVoid);
   lpColors->bPlayerDir    = PAL_MinimapFindColor(rgPalette, 80, 224, 96, lpColors->bPlayer, lpColors->bWalkable);
}

static BOOL
PAL_MinimapTileIsCovered(
   BYTE       x,
   BYTE       y,
   BYTE       h,
   LPCPALMAP  lpMap
)
/*++
  Purpose:

    Determine whether a walkable tile is visually covered by a high tile
    (bottom or non-empty top layer with height > 0), indicating a hidden
    or overhead-occluded passage.

--*/
{
   DWORD d;
   BYTE  bBottomHeight, bTopHeight;
   WORD  wTopTileIdx;

   if (x >= 64 || y >= 128 || h > 1 || lpMap == NULL)
   {
      return FALSE;
   }

   d = lpMap->Tiles[y][x][h];
   bBottomHeight = (BYTE)((d >> 8) & 0xF);
   if (bBottomHeight > 0)
   {
      return TRUE;
   }

   d >>= 16;
   wTopTileIdx = (WORD)((d & 0xFF) | ((d >> 4) & 0x100));
   bTopHeight  = (BYTE)((d >> 8) & 0xF);
   return (wTopTileIdx != 0 && bTopHeight > 0);
}

VOID
PAL_MinimapBuildTerrain(
   LPCPALMAP         lpMap,
   BYTE              abTerrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE]
)
/*++
  Purpose:

    Convert PAL's 128x64x2 isometric tile grid into a 128x128 minimap
    terrain grid distinguishing walkable tiles, overhead-covered hidden
    paths, wall edges, and solid void.

  Parameters:

    [IN]  lpMap     - pointer to the loaded PALMAP.

    [OUT] abTerrain - 128x128 terrain classification buffer.

  Return value:

    None.

--*/
{
   INT tx, ty;

   if (abTerrain == NULL)
   {
      return;
   }

   if (lpMap == NULL)
   {
      memset(abTerrain, MINIMAP_TILE_VOID, MINIMAP_GRID_SIZE * MINIMAP_GRID_SIZE);
      return;
   }

   //
   // Pass 1: classify every tile (x = tx >> 1, y = ty, h = tx & 1) as void,
   // walkable floor, or visually covered hidden passage.
   //
   for (ty = 0; ty < MINIMAP_GRID_SIZE; ty++)
   {
      for (tx = 0; tx < MINIMAP_GRID_SIZE; tx++)
      {
         BYTE x = (BYTE)(tx >> 1);
         BYTE y = (BYTE)ty;
         BYTE h = (BYTE)(tx & 1);

         if (PAL_MapTileIsBlocked(x, y, h, lpMap))
         {
            abTerrain[ty][tx] = MINIMAP_TILE_VOID;
         }
         else if (PAL_MinimapTileIsCovered(x, y, h, lpMap))
         {
            abTerrain[ty][tx] = MINIMAP_TILE_HIDDEN_PATH;
         }
         else
         {
            abTerrain[ty][tx] = MINIMAP_TILE_WALKABLE;
         }
      }
   }

   //
   // Pass 2: promote blocked tiles bordering any walkable diamond neighbor to wall edges.
   //
   for (ty = 0; ty < MINIMAP_GRID_SIZE; ty++)
   {
      for (tx = 0; tx < MINIMAP_GRID_SIZE; tx++)
      {
         INT i, nNeighbors;
         INT rgNX[6], rgNY[6];

         if (abTerrain[ty][tx] != MINIMAP_TILE_VOID)
         {
            continue;
         }

         if ((tx & 1) == 0)
         {
            rgNX[0] = tx - 1; rgNY[0] = ty - 1;
            rgNX[1] = tx + 1; rgNY[1] = ty - 1;
            rgNX[2] = tx - 1; rgNY[2] = ty;
            rgNX[3] = tx + 1; rgNY[3] = ty;
            rgNX[4] = tx;     rgNY[4] = ty - 1;
            rgNX[5] = tx;     rgNY[5] = ty + 1;
            nNeighbors = 6;
         }
         else
         {
            rgNX[0] = tx - 1; rgNY[0] = ty;
            rgNX[1] = tx + 1; rgNY[1] = ty;
            rgNX[2] = tx - 1; rgNY[2] = ty + 1;
            rgNX[3] = tx + 1; rgNY[3] = ty + 1;
            rgNX[4] = tx;     rgNY[4] = ty - 1;
            rgNX[5] = tx;     rgNY[5] = ty + 1;
            nNeighbors = 6;
         }

         for (i = 0; i < nNeighbors; i++)
         {
            INT nx = rgNX[i];
            INT ny = rgNY[i];
            if (nx >= 0 && nx < MINIMAP_GRID_SIZE &&
                ny >= 0 && ny < MINIMAP_GRID_SIZE &&
                abTerrain[ny][nx] >= MINIMAP_TILE_WALKABLE)
            {
               abTerrain[ty][tx] = MINIMAP_TILE_WALL;
               break;
            }
         }
      }
   }
}

static UINT
PAL_MinimapInspectScript(
   const SCRIPTENTRY  *lprgScriptEntry,
   INT                 nScriptEntry,
   WORD                wStartEntry,
   WORD                wEventObjectID
)
/*++
  Purpose:

    Statically inspect a PAL script entry point (read-only, bounded BFS)
    to detect battle triggers, item/cash rewards, scene/map teleports,
    dungeon switches, and enemy chasing behavior.

--*/
{
   WORD rgVisited[MINIMAP_SCRIPT_SCAN_LIMIT];
   WORD rgQueue[MINIMAP_SCRIPT_QUEUE_SIZE];
   INT  nVisited = 0;
   INT  iHead = 0, iTail = 0;
   UINT uiFlags = 0;

   if (lprgScriptEntry == NULL || nScriptEntry <= 0 ||
       wStartEntry == 0 || (INT)wStartEntry >= nScriptEntry)
   {
      return 0;
   }

   rgQueue[iTail++] = wStartEntry;

   while (iHead < iTail && nVisited < MINIMAP_SCRIPT_SCAN_LIMIT)
   {
      WORD wIP = rgQueue[iHead++];

      while (wIP > 0 && (INT)wIP < nScriptEntry && nVisited < MINIMAP_SCRIPT_SCAN_LIMIT)
      {
         INT i;
         BOOL fSeen = FALSE;
         const SCRIPTENTRY *pScript;
         WORD wOp, o0, o1, o2;
         WORD wBranchTarget = 0;
         BOOL fStopPath = FALSE;

         for (i = 0; i < nVisited; i++)
         {
            if (rgVisited[i] == wIP)
            {
               fSeen = TRUE;
               break;
            }
         }
         if (fSeen)
         {
            break;
         }

         rgVisited[nVisited++] = wIP;
         pScript = &lprgScriptEntry[wIP];
         wOp = pScript->wOperation;
         o0  = pScript->rgwOperand[0];
         o1  = pScript->rgwOperand[1];
         o2  = pScript->rgwOperand[2];

         if (wOp != 0x0000)
         {
            uiFlags |= MINIMAP_FLAG_NONEMPTY;
         }

         switch (wOp)
         {
            case 0x0000:
            case 0x0001:
            case 0x0002:
               //
               // Stop executing the current trigger/auto script.
               //
               fStopPath = TRUE;
               break;

            case 0x0003:
               //
               // Unconditional jump (or counted loop jump when o1 != 0).
               //
               if (o0 > 0 && (INT)o0 < nScriptEntry)
               {
                  if (o1 != 0)
                  {
                     wBranchTarget = o0;
                  }
                  else
                  {
                     wIP = o0;
                     continue;
                  }
               }
               else if (o1 == 0)
               {
                  fStopPath = TRUE;
               }
               break;

            case 0x0004:
               //
               // Call subroutine at o0 and continue linearly.
               //
               wBranchTarget = o0;
               break;

            case 0x0006:
               //
               // Random branch to o1, or fall through.
               //
               wBranchTarget = o1;
               break;

            case 0x0007:
               //
               // Start battle (PAL_StartBattle).
               //
               uiFlags |= MINIMAP_FLAG_BATTLE;
               break;

            case 0x001E:
               //
               // Add cash when signed operand[0] > 0 (negative = spend cash).
               //
               if ((SHORT)o0 > 0)
               {
                  uiFlags |= MINIMAP_FLAG_LOOT;
               }
               break;

            case 0x001F:
               //
               // Add item to inventory (iNum == 0 adds 1 item in PAL_AddItemToInventory).
               //
               if (o0 != 0 && (SHORT)o1 >= 0)
               {
                  uiFlags |= MINIMAP_FLAG_LOOT;
               }
               break;

            case 0x0038:
            case 0x0046:
            case 0x0059:
               //
               // Teleport out of scene, move party to new map coordinates, or change scene.
               //
               uiFlags |= MINIMAP_FLAG_PORTAL;
               break;

            case 0x0049:
               //
               // Set another event object's state (e.g. switch opening a rock/door/bridge).
               //
               if (o0 != 0 && o0 != 0xFFFF && o0 != wEventObjectID)
               {
                  uiFlags |= MINIMAP_FLAG_SWITCH;
               }
               break;

            case 0x004C:
               //
               // Chase the player (wandering dungeon monsters).
               //
               uiFlags |= MINIMAP_FLAG_CHASE;
               break;

            case 0x0099:
            case 0x009A:
               //
               // Change scene map or set state for multiple event objects.
               //
               uiFlags |= MINIMAP_FLAG_SWITCH;
               break;

            case 0x0058:
            case 0x0083:
            case 0x0086:
            case 0x0094:
               //
               // Conditional jump with target in operand[2].
               //
               wBranchTarget = o2;
               break;

            case 0x005D:
            case 0x005E:
            case 0x0064:
            case 0x0079:
            case 0x0081:
            case 0x0095:
               //
               // Conditional jump with target in operand[1].
               //
               wBranchTarget = o1;
               break;

            default:
               break;
         }

         if (wBranchTarget > 0 && (INT)wBranchTarget < nScriptEntry &&
             iTail < MINIMAP_SCRIPT_QUEUE_SIZE)
         {
            rgQueue[iTail++] = wBranchTarget;
         }

         if (fStopPath)
         {
            break;
         }

         wIP++;
      }
   }

   return uiFlags;
}

MINIMAPEVENTTYPE
PAL_MinimapClassifyEvent(
   const EVENTOBJECT   *lpEvtObj,
   WORD                 wEventObjectID,
   const SCRIPTENTRY   *lprgScriptEntry,
   INT                  nScriptEntry
)
/*++
  Purpose:

    Classify a scene event object into monster, hidden treasure, visible
    chest, portal/exit, switch/mechanism, NPC, or hidden/ignored.

--*/
{
   UINT uiTriggerFlags;
   UINT uiAutoFlags;

   if (lpEvtObj == NULL)
   {
      return kMinimapEventNone;
   }

   if (lpEvtObj->sState <= 0 || lpEvtObj->sVanishTime > 0 || lpEvtObj->wTriggerScript == 0)
   {
      return kMinimapEventNone;
   }

   if (lpEvtObj->x >= 2048 || lpEvtObj->y >= 2048)
   {
      return kMinimapEventNone;
   }

   if (lpEvtObj->x == 0 && lpEvtObj->y == 0 && lpEvtObj->wSpriteNum == 0)
   {
      return kMinimapEventNone;
   }

   //
   // Fallback heuristic when script table is unavailable.
   //
   if (lprgScriptEntry == NULL || nScriptEntry <= 0)
   {
      if (lpEvtObj->wSpriteNum == 0)
      {
         return (lpEvtObj->wTriggerMode >= kTriggerTouchNear)
            ? kMinimapEventPortal
            : kMinimapEventHiddenTreasure;
      }

      return (lpEvtObj->wTriggerMode >= kTriggerTouchNear)
         ? kMinimapEventMonster
         : kMinimapEventNPC;
   }

   uiTriggerFlags = PAL_MinimapInspectScript(
      lprgScriptEntry, nScriptEntry, lpEvtObj->wTriggerScript, wEventObjectID
   );

   //
   // Skip exhausted objects whose trigger script immediately stops (0x0000).
   //
   if ((uiTriggerFlags & MINIMAP_FLAG_NONEMPTY) == 0)
   {
      return kMinimapEventNone;
   }

   uiAutoFlags = PAL_MinimapInspectScript(
      lprgScriptEntry, nScriptEntry, lpEvtObj->wAutoScript, wEventObjectID
   );

   if ((uiTriggerFlags & MINIMAP_FLAG_BATTLE) || (uiAutoFlags & MINIMAP_FLAG_CHASE))
   {
      return kMinimapEventMonster;
   }

   if (uiTriggerFlags & MINIMAP_FLAG_LOOT)
   {
      return (lpEvtObj->wSpriteNum == 0)
         ? kMinimapEventHiddenTreasure
         : kMinimapEventChest;
   }

   if (uiTriggerFlags & MINIMAP_FLAG_PORTAL)
   {
      return kMinimapEventPortal;
   }

   if (uiTriggerFlags & MINIMAP_FLAG_SWITCH)
   {
      return kMinimapEventSwitch;
   }

   if (lpEvtObj->wSpriteNum != 0)
   {
      return kMinimapEventNPC;
   }

   return kMinimapEventNone;
}

static VOID
PAL_MinimapPutPixel(
   BYTE             *abOutPixels,
   INT               mx,
   INT               my,
   BYTE              bColor
)
{
   if (mx < 0 || mx >= MINIMAP_MAP_SIZE || my < 0 || my >= MINIMAP_MAP_SIZE)
   {
      return;
   }

   abOutPixels[(MINIMAP_BORDER + my) * MINIMAP_WIDTH + (MINIMAP_BORDER + mx)] = bColor;
}

static VOID
PAL_MinimapPutDot(
   BYTE             *abOutPixels,
   INT               mx,
   INT               my,
   INT               iSize,
   BYTE              bColor
)
{
   INT dx, dy;

   for (dy = 0; dy < iSize; dy++)
   {
      for (dx = 0; dx < iSize; dx++)
      {
         PAL_MinimapPutPixel(abOutPixels, mx + dx, my + dy, bColor);
      }
   }
}

static VOID
PAL_MinimapDrawViewportCorners(
   BYTE             *abOutPixels,
   INT               x0,
   INT               y0,
   INT               x1,
   INT               y1,
   BYTE              bColor
)
{
   INT i;
   INT iLen = (x1 - x0 >= 12) ? 3 : 2;

   for (i = 0; i < iLen; i++)
   {
      PAL_MinimapPutPixel(abOutPixels, x0 + i, y0, bColor);
      PAL_MinimapPutPixel(abOutPixels, x0, y0 + i, bColor);

      PAL_MinimapPutPixel(abOutPixels, x1 - i, y0, bColor);
      PAL_MinimapPutPixel(abOutPixels, x1, y0 + i, bColor);

      PAL_MinimapPutPixel(abOutPixels, x0 + i, y1, bColor);
      PAL_MinimapPutPixel(abOutPixels, x0, y1 - i, bColor);

      PAL_MinimapPutPixel(abOutPixels, x1 - i, y1, bColor);
      PAL_MinimapPutPixel(abOutPixels, x1, y1 - i, bColor);
   }
}

static BYTE
PAL_MinimapTileColor(
   BYTE                  bTile,
   const MINIMAPCOLORS  *lpColors
)
{
   switch (bTile)
   {
      case MINIMAP_TILE_HIDDEN_PATH:
         return lpColors->bHiddenPath;
      case MINIMAP_TILE_WALKABLE:
         return lpColors->bWalkable;
      case MINIMAP_TILE_WALL:
         return lpColors->bWall;
      default:
         return lpColors->bVoid;
   }
}

static BYTE
PAL_MinimapEventColor(
   MINIMAPEVENTTYPE      eType,
   const MINIMAPCOLORS  *lpColors
)
{
   switch (eType)
   {
      case kMinimapEventNPC:
         return lpColors->bEventNPC;
      case kMinimapEventSwitch:
         return lpColors->bEventSwitch;
      case kMinimapEventPortal:
         return lpColors->bEventPortal;
      case kMinimapEventChest:
         return lpColors->bEventChest;
      case kMinimapEventHiddenTreasure:
         return lpColors->bEventHidden;
      case kMinimapEventMonster:
         return lpColors->bEventMonster;
      default:
         return lpColors->bVoid;
   }
}

static BOOL
PAL_MinimapIsNearSearchReachable(
   const BYTE        abTerrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE],
   WORD              wPosX,
   WORD              wPosY
)
/*++
  Purpose:

    Check whether a kTriggerSearchNear (mode 1) event at (wPosX, wPosY)
    can be searched from at least one walkable tile (itself or one of its
    4 immediate diamond neighbors). Filters out original map data bugs
    where an invisible item is buried inside solid blocked tiles.

--*/
{
   INT ex = (INT)(wPosX / 32);
   INT ey = (INT)(wPosY / 16);
   INT eh = (wPosX % 32) ? 1 : 0;
   INT tx = ex * 2 + eh;
   INT ty = ey;
   INT rgX[5], rgY[5];
   INT i;

   rgX[0] = tx;     rgY[0] = ty;
   if (eh == 0)
   {
      rgX[1] = tx - 1; rgY[1] = ty - 1;
      rgX[2] = tx + 1; rgY[2] = ty - 1;
      rgX[3] = tx - 1; rgY[3] = ty;
      rgX[4] = tx + 1; rgY[4] = ty;
   }
   else
   {
      rgX[1] = tx - 1; rgY[1] = ty;
      rgX[2] = tx + 1; rgY[2] = ty;
      rgX[3] = tx - 1; rgY[3] = ty + 1;
      rgX[4] = tx + 1; rgY[4] = ty + 1;
   }

   for (i = 0; i < 5; i++)
   {
      INT nx = rgX[i];
      INT ny = rgY[i];
      if (nx >= 0 && nx < MINIMAP_GRID_SIZE &&
          ny >= 0 && ny < MINIMAP_GRID_SIZE &&
          abTerrain[ny][nx] >= MINIMAP_TILE_WALKABLE)
      {
         return TRUE;
      }
   }

   return FALSE;
}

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
)
/*++
  Purpose:

    Render the minimap (border, terrain including hidden passages, viewport
    brackets, classified event markers, and player position/direction) into
    an 8-bit palette-indexed buffer.

--*/
{
   INT x, y, i;
   INT iOriginTX = 0, iOriginTY = 0;
   INT iPlayerMX, iPlayerMY;
   INT iDirDX, iDirDY;
   INT iVPX0, iVPY0, iVPX1, iVPY1;
   INT iDotSize;

   if (abTerrain == NULL || lpColors == NULL || abOutPixels == NULL)
   {
      return;
   }

   //
   // Draw outer and inner frame borders.
   //
   memset(abOutPixels, lpColors->bBorderOuter, MINIMAP_WIDTH * MINIMAP_HEIGHT);

   for (y = 1; y < MINIMAP_HEIGHT - 1; y++)
   {
      abOutPixels[y * MINIMAP_WIDTH + 1] = lpColors->bBorderInner;
      abOutPixels[y * MINIMAP_WIDTH + (MINIMAP_WIDTH - 2)] = lpColors->bBorderInner;
   }
   for (x = 1; x < MINIMAP_WIDTH - 1; x++)
   {
      abOutPixels[1 * MINIMAP_WIDTH + x] = lpColors->bBorderInner;
      abOutPixels[(MINIMAP_HEIGHT - 2) * MINIMAP_WIDTH + x] = lpColors->bBorderInner;
   }

   //
   // Render terrain pixels.
   //
   if (mode == kMinimapFull)
   {
      iDotSize = 1;
      for (y = 0; y < MINIMAP_MAP_SIZE; y++)
      {
         INT ty = y * 2;
         BYTE *pRow = abOutPixels + (MINIMAP_BORDER + y) * MINIMAP_WIDTH + MINIMAP_BORDER;

         for (x = 0; x < MINIMAP_MAP_SIZE; x++)
         {
            INT tx = x * 2;
            BYTE bTile = abTerrain[ty][tx];

            if (abTerrain[ty][tx + 1] > bTile)
            {
               bTile = abTerrain[ty][tx + 1];
            }
            if (abTerrain[ty + 1][tx] > bTile)
            {
               bTile = abTerrain[ty + 1][tx];
            }
            if (abTerrain[ty + 1][tx + 1] > bTile)
            {
               bTile = abTerrain[ty + 1][tx + 1];
            }

            pRow[x] = PAL_MinimapTileColor(bTile, lpColors);
         }
      }

      iPlayerMX = iPlayerX / 32;
      iPlayerMY = iPlayerY / 32;

      iVPX0 = PAL_X(viewport) / 32;
      iVPY0 = PAL_Y(viewport) / 32;
      iVPX1 = (PAL_X(viewport) + 320) / 32;
      iVPY1 = (PAL_Y(viewport) + 200) / 32;
   }
   else
   {
      INT iPlayerTX = PAL_MinimapClamp(iPlayerX / 16, 0, MINIMAP_GRID_SIZE - 1);
      INT iPlayerTY = PAL_MinimapClamp(iPlayerY / 16, 0, MINIMAP_GRID_SIZE - 1);

      iOriginTX = PAL_MinimapClamp(iPlayerTX - MINIMAP_MAP_SIZE / 2, 0, MINIMAP_GRID_SIZE - MINIMAP_MAP_SIZE);
      iOriginTY = PAL_MinimapClamp(iPlayerTY - MINIMAP_MAP_SIZE / 2, 0, MINIMAP_GRID_SIZE - MINIMAP_MAP_SIZE);
      iDotSize = 2;

      for (y = 0; y < MINIMAP_MAP_SIZE; y++)
      {
         const BYTE *pSrc = abTerrain[iOriginTY + y] + iOriginTX;
         BYTE *pRow = abOutPixels + (MINIMAP_BORDER + y) * MINIMAP_WIDTH + MINIMAP_BORDER;

         for (x = 0; x < MINIMAP_MAP_SIZE; x++)
         {
            pRow[x] = PAL_MinimapTileColor(pSrc[x], lpColors);
         }
      }

      iPlayerMX = (iPlayerX / 16) - iOriginTX;
      iPlayerMY = (iPlayerY / 16) - iOriginTY;

      iVPX0 = (PAL_X(viewport) / 16) - iOriginTX;
      iVPY0 = (PAL_Y(viewport) / 16) - iOriginTY;
      iVPX1 = ((PAL_X(viewport) + 320) / 16) - iOriginTX;
      iVPY1 = ((PAL_Y(viewport) + 200) / 16) - iOriginTY;
   }

   //
   // Draw subtle camera viewport corner brackets.
   //
   PAL_MinimapDrawViewportCorners(abOutPixels, iVPX0, iVPY0, iVPX1, iVPY1, lpColors->bViewport);

   //
   // Draw classified event objects in priority order (NPC -> Switch -> Portal ->
   // Chest -> Hidden Treasure -> Monster) so higher-priority markers stay visible.
   //
   if (lprgEventObject != NULL && iEventEnd > iEventStart)
   {
      INT iPass;

      for (iPass = kMinimapEventNPC; iPass < kMinimapEventTypeCount; iPass++)
      {
         BYTE bColor = PAL_MinimapEventColor((MINIMAPEVENTTYPE)iPass, lpColors);

         for (i = iEventStart; i < iEventEnd; i++)
         {
            const EVENTOBJECT *p = &lprgEventObject[i];
            MINIMAPEVENTTYPE eType;
            INT ex, ey;

            eType = PAL_MinimapClassifyEvent(p, (WORD)(i + 1), lprgScriptEntry, nScriptEntry);
            if ((INT)eType != iPass)
            {
               continue;
            }

            if (eType == kMinimapEventHiddenTreasure &&
                p->wTriggerMode == kTriggerSearchNear &&
                !PAL_MinimapIsNearSearchReachable(abTerrain, p->x, p->y))
            {
               continue;
            }

            if (mode == kMinimapFull)
            {
               ex = p->x / 32;
               ey = p->y / 32;
            }
            else
            {
               ex = (p->x / 16) - iOriginTX;
               ey = (p->y / 16) - iOriginTY;
            }

            if (ex < 0 || ex >= MINIMAP_MAP_SIZE || ey < 0 || ey >= MINIMAP_MAP_SIZE)
            {
               continue;
            }

            PAL_MinimapPutDot(abOutPixels, ex, ey, iDotSize, bColor);
         }
      }
   }

   //
   // Draw player marker (3x3 cross) and isometric facing direction indicator.
   //
   PAL_MinimapPutPixel(abOutPixels, iPlayerMX,     iPlayerMY,     lpColors->bPlayer);
   PAL_MinimapPutPixel(abOutPixels, iPlayerMX - 1, iPlayerMY,     lpColors->bPlayer);
   PAL_MinimapPutPixel(abOutPixels, iPlayerMX + 1, iPlayerMY,     lpColors->bPlayer);
   PAL_MinimapPutPixel(abOutPixels, iPlayerMX,     iPlayerMY - 1, lpColors->bPlayer);
   PAL_MinimapPutPixel(abOutPixels, iPlayerMX,     iPlayerMY + 1, lpColors->bPlayer);

   switch (wPartyDirection)
   {
      case kDirSouth:
         iDirDX = -1; iDirDY = 1;
         break;
      case kDirWest:
         iDirDX = -1; iDirDY = -1;
         break;
      case kDirNorth:
         iDirDX = 1; iDirDY = -1;
         break;
      case kDirEast:
         iDirDX = 1; iDirDY = 1;
         break;
      default:
         iDirDX = 0; iDirDY = 0;
         break;
   }

   if (iDirDX != 0 || iDirDY != 0)
   {
      PAL_MinimapPutPixel(abOutPixels, iPlayerMX + iDirDX,     iPlayerMY + iDirDY,     lpColors->bPlayerDir);
      PAL_MinimapPutPixel(abOutPixels, iPlayerMX + iDirDX * 2, iPlayerMY + iDirDY * 2, lpColors->bPlayerDir);
   }
}

VOID
PAL_FreeMinimap(
   VOID
)
/*++
  Purpose:

    Free cached minimap surface and reset cached terrain/palette state.

--*/
{
   if (g_lpMinimapSurface != NULL)
   {
      VIDEO_FreeSurface(g_lpMinimapSurface);
      g_lpMinimapSurface = NULL;
   }

   g_lpCachedMap    = NULL;
   g_iCachedMapNum  = -1;
   g_wCachedScene   = 0xFFFF;
   g_wCachedPalette = 0xFFFF;
   g_fColorsValid   = FALSE;
}

VOID
PAL_MinimapCycleMode(
   VOID
)
{
   g_eMinimapMode = (MINIMAPMODE)((g_eMinimapMode + 1) % kMinimapModeCount);
}

MINIMAPMODE
PAL_MinimapGetMode(
   VOID
)
{
   return g_eMinimapMode;
}

VOID
PAL_MinimapSetMode(
   MINIMAPMODE       mode
)
{
   if (mode >= kMinimapLocal && mode < kMinimapModeCount)
   {
      g_eMinimapMode = mode;
   }
}

VOID
PAL_MinimapResetFromConfig(
   VOID
)
{
   g_eMinimapMode = gConfig.fEnableMinimap ? kMinimapLocal : kMinimapOff;
}

VOID
PAL_DrawMinimap(
   VOID
)
/*++
  Purpose:

    Draw the top-right minimap overlay onto gpScreen for the current scene.

--*/
{
   LPCPALMAP         lpMap;
   BYTE              abPixels[MINIMAP_WIDTH * MINIMAP_HEIGHT];
   SDL_Rect          dstRect;
   INT               iPlayerX, iPlayerY;
   INT               iEventStart = 0, iEventEnd = 0;
   INT               y;

   if (g_eMinimapMode == kMinimapOff || gpScreen == NULL || gpGlobals == NULL)
   {
      return;
   }

   if (!gpGlobals->fInMainGame || gpGlobals->fInBattle)
   {
      return;
   }

   lpMap = PAL_GetCurrentMap();
   if (lpMap == NULL)
   {
      return;
   }

   if (g_lpMinimapSurface == NULL)
   {
      SDL_Rect sizeRect = { 0, 0, MINIMAP_WIDTH, MINIMAP_HEIGHT };
      g_lpMinimapSurface = VIDEO_CreateCompatibleSizedSurface(gpScreen, &sizeRect);
      if (g_lpMinimapSurface == NULL)
      {
         return;
      }
   }

   if (g_lpCachedMap != lpMap ||
       g_iCachedMapNum != lpMap->iMapNum ||
       g_wCachedScene != gpGlobals->wNumScene)
   {
      PAL_MinimapBuildTerrain(lpMap, g_abTerrain);
      g_lpCachedMap   = lpMap;
      g_iCachedMapNum = lpMap->iMapNum;
      g_wCachedScene  = gpGlobals->wNumScene;
   }

   if (!g_fColorsValid ||
       g_wCachedPalette != gpGlobals->wNumPalette ||
       g_fCachedNight != gpGlobals->fNightPalette)
   {
      SDL_Color *pPalette = PAL_GetPalette(gpGlobals->wNumPalette, gpGlobals->fNightPalette);
      PAL_MinimapMatchColors(pPalette, &g_MinimapColors);
      g_wCachedPalette = gpGlobals->wNumPalette;
      g_fCachedNight   = gpGlobals->fNightPalette;
      g_fColorsValid   = TRUE;

      VIDEO_UpdateSurfacePalette(g_lpMinimapSurface);
   }

   iPlayerX = PAL_X(gpGlobals->viewport) + gpGlobals->rgParty[0].x;
   iPlayerY = PAL_Y(gpGlobals->viewport) + gpGlobals->rgParty[0].y;

   if (gpGlobals->wNumScene > 0 &&
       gpGlobals->wNumScene < MAX_SCENES &&
       gpGlobals->g.lprgEventObject != NULL)
   {
      iEventStart = gpGlobals->g.rgScene[gpGlobals->wNumScene - 1].wEventObjectIndex;
      iEventEnd   = gpGlobals->g.rgScene[gpGlobals->wNumScene].wEventObjectIndex;
      if (iEventEnd > gpGlobals->g.nEventObject)
      {
         iEventEnd = gpGlobals->g.nEventObject;
      }
   }

   PAL_MinimapRenderBuffer(
      g_abTerrain,
      &g_MinimapColors,
      g_eMinimapMode,
      iPlayerX,
      iPlayerY,
      gpGlobals->wPartyDirection,
      gpGlobals->viewport,
      gpGlobals->g.lprgEventObject,
      iEventStart,
      iEventEnd,
      gpGlobals->g.lprgScriptEntry,
      gpGlobals->g.nScriptEntry,
      abPixels
   );

   if (!VIDEO_GPU_WriteImage(g_lpMinimapSurface, abPixels))
   {
      for (y = 0; y < MINIMAP_HEIGHT; y++)
      {
         memcpy(
            (LPBYTE)(g_lpMinimapSurface->pixels) + y * g_lpMinimapSurface->pitch,
            abPixels + y * MINIMAP_WIDTH,
            MINIMAP_WIDTH
         );
      }
   }

   dstRect.x = MINIMAP_POS_X;
   dstRect.y = MINIMAP_POS_Y;
   dstRect.w = MINIMAP_WIDTH;
   dstRect.h = MINIMAP_HEIGHT;

#if !SDL_VERSION_ATLEAST(2,0,0)
   VIDEO_UpdateSurfacePalette(g_lpMinimapSurface);
#endif

   VIDEO_Blit(g_lpMinimapSurface, NULL, gpScreen, &dstRect);
}
