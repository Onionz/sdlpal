#include <gtest/gtest.h>
#include <cstring>

extern "C" {
    #include "main.h"
}

namespace {

static PALMAP MakeBlockedMap() {
    PALMAP map;
    memset(&map, 0, sizeof(map));
    map.iMapNum = 1;
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 64; x++) {
            map.Tiles[y][x][0] = 0x2000;
            map.Tiles[y][x][1] = 0x2000;
        }
    }
    return map;
}

static MINIMAPCOLORS MakeDistinctColors() {
    MINIMAPCOLORS c;
    c.bBorderOuter  = 1;
    c.bBorderInner  = 2;
    c.bVoid         = 3;
    c.bWall         = 4;
    c.bWalkable     = 5;
    c.bHiddenPath   = 6;
    c.bViewport     = 7;
    c.bEventNPC     = 8;
    c.bEventSwitch  = 9;
    c.bEventPortal  = 10;
    c.bEventChest   = 11;
    c.bEventHidden  = 12;
    c.bEventMonster = 13;
    c.bPlayer       = 14;
    c.bPlayerDir    = 15;
    return c;
}

static BYTE PixelAt(const BYTE *buf, int mx, int my) {
    return buf[(MINIMAP_BORDER + my) * MINIMAP_WIDTH + (MINIMAP_BORDER + mx)];
}

static EVENTOBJECT MakeBaseEvent(WORD x, WORD y, WORD spriteNum, WORD triggerMode, WORD triggerScript) {
    EVENTOBJECT e;
    memset(&e, 0, sizeof(e));
    e.sState = kObjStateBlocker;
    e.x = x;
    e.y = y;
    e.wSpriteNum = spriteNum;
    e.wTriggerMode = triggerMode;
    e.wTriggerScript = triggerScript;
    return e;
}

} // namespace

TEST(Minimap, BuildTerrainDistinguishesWalkableHiddenPathWallAndVoid) {
    PALMAP map = MakeBlockedMap();
    // Plain walkable tile at (x=10, y=20, h=0) -> tx=20, ty=20.
    map.Tiles[20][10][0] = 0;

    // Walkable tile with non-empty top layer tile #1 and top height = 2 -> hidden path at tx=21, ty=20.
    map.Tiles[20][10][1] = ((DWORD)(0x0201) << 16);

    // Walkable tile with empty top layer (tile idx 0) but stray top height bits -> stays plain walkable.
    map.Tiles[22][10][0] = ((DWORD)(0x0300) << 16);

    // Walkable tile with bottom height = 1 -> hidden path at tx=24, ty=22.
    map.Tiles[22][12][0] = 0x0105;

    BYTE terrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE];
    PAL_MinimapBuildTerrain(&map, terrain);

    EXPECT_EQ(MINIMAP_TILE_WALKABLE,    terrain[20][20]);
    EXPECT_EQ(MINIMAP_TILE_HIDDEN_PATH, terrain[20][21]);
    EXPECT_EQ(MINIMAP_TILE_WALKABLE,    terrain[22][20]);
    EXPECT_EQ(MINIMAP_TILE_HIDDEN_PATH, terrain[22][24]);

    // Blocked neighbors around both walkable and hidden path tiles become walls.
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[19][19]);
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[19][20]);
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[21][21]);
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[21][24]);

    // Distant tiles remain void.
    EXPECT_EQ(MINIMAP_TILE_VOID, terrain[0][0]);
    EXPECT_EQ(MINIMAP_TILE_VOID, terrain[100][100]);
}

TEST(Minimap, MatchColorsUsesPaletteAndAvoidsTransparentKey) {
    SDL_Color pal[256];
    for (int i = 0; i < 256; i++) {
        pal[i].r = (BYTE)i;
        pal[i].g = (BYTE)i;
        pal[i].b = (BYTE)i;
        pal[i].a = 255;
    }
    pal[255].r = 255;
    pal[255].g = 255;
    pal[255].b = 255;

    MINIMAPCOLORS colors;
    PAL_MinimapMatchColors(pal, &colors);

    EXPECT_NE(0xFF, colors.bPlayer);
    EXPECT_NE(colors.bVoid, colors.bWalkable);
    EXPECT_NE(colors.bVoid, colors.bWall);
    EXPECT_NE(colors.bWalkable, colors.bWall);
    EXPECT_NE(colors.bWalkable, colors.bHiddenPath);
    EXPECT_NE(colors.bBorderOuter, colors.bBorderInner);
    EXPECT_EQ(colors.bEventChest, colors.bEventHidden);

    MINIMAPCOLORS fallback;
    PAL_MinimapMatchColors(NULL, &fallback);
    EXPECT_EQ(0x4F, fallback.bPlayer);
    EXPECT_EQ(0x2D, fallback.bEventChest);
    EXPECT_EQ(0x2D, fallback.bEventHidden);
    EXPECT_EQ(0x8D, fallback.bEventPortal);
}

TEST(Minimap, ClassifyEventInspectsScriptsAccurately) {
    SCRIPTENTRY scripts[40];
    memset(scripts, 0, sizeof(scripts));

    // Script 1..2: Monster battle via 0x0007
    scripts[1] = { 0x0007, { 12, 0, 0 } };
    scripts[2] = { 0x0000, { 0, 0, 0 } };

    // Script 3..4: Auto-script chasing player (0x004C)
    scripts[3] = { 0x004C, { 8, 2, 0 } };
    scripts[4] = { 0x0000, { 0, 0, 0 } };

    // Script 5..7: Unopened chest using 0x001F with iNum=0 (means 1 item in PAL) + 0x0001 stop
    scripts[5] = { 0x001F, { 0x0045, 0, 0 } };
    scripts[6] = { 0x0001, { 0, 0, 0 } };
    scripts[7] = { 0x0000, { 0, 0, 0 } }; // After opening, entry advances here (inert)

    // Script 8..9: Hidden treasure giving positive cash (0x001E)
    scripts[8] = { 0x001E, { 500, 0, 0 } };
    scripts[9] = { 0x0000, { 0, 0, 0 } };

    // Script 10..11: Inn/NPC charging negative cash (must NOT be classified as chest!)
    scripts[10] = { 0x001E, { (WORD)(SHORT)(-100), 0, 0 } };
    scripts[11] = { 0x0000, { 0, 0, 0 } };

    // Script 12..14: Portal via subroutine call (0x0004 -> 15)
    scripts[12] = { 0x0004, { 15, 0, 0 } };
    scripts[13] = { 0x0000, { 0, 0, 0 } };
    scripts[15] = { 0x0059, { 42, 0, 0 } };
    scripts[16] = { 0x0000, { 0, 0, 0 } };

    // Script 17..18: Dungeon switch altering ANOTHER object (#99) via 0x0049
    scripts[17] = { 0x0049, { 99, 0, 0 } };
    scripts[18] = { 0x0000, { 0, 0, 0 } };

    // Script 19..20: NPC hiding ITSELF (0x0049 with 0xFFFF) -> NOT a switch
    scripts[19] = { 0x0049, { 0xFFFF, 0, 0 } };
    scripts[20] = { 0x0000, { 0, 0, 0 } };

    // Script 21..22: Plain dialog NPC
    scripts[21] = { 0xFFFF, { 123, 0, 0 } };
    scripts[22] = { 0x0000, { 0, 0, 0 } };

    // Script 23..24: Self-looping script (0x0003 -> 23) to verify cycle termination
    scripts[23] = { 0x0003, { 23, 0, 0 } };

    // Script 25..26: Same-map teleport via 0x0046
    scripts[25] = { 0x0046, { 10, 20, 0 } };
    scripts[26] = { 0x0000, { 0, 0, 0 } };

    EVENTOBJECT evtMonster = MakeBaseEvent(160, 160, 10, kTriggerTouchNear, 1);
    EXPECT_EQ(kMinimapEventMonster, PAL_MinimapClassifyEvent(&evtMonster, 1, scripts, 40));

    EVENTOBJECT evtChaser = MakeBaseEvent(160, 160, 10, kTriggerSearchNear, 21);
    evtChaser.wAutoScript = 3;
    EXPECT_EQ(kMinimapEventMonster, PAL_MinimapClassifyEvent(&evtChaser, 2, scripts, 40));

    EVENTOBJECT evtChest = MakeBaseEvent(160, 160, 15, kTriggerSearchNear, 5);
    EXPECT_EQ(kMinimapEventChest, PAL_MinimapClassifyEvent(&evtChest, 3, scripts, 40));

    EVENTOBJECT evtOpenedChest = MakeBaseEvent(160, 160, 15, kTriggerSearchNear, 7);
    EXPECT_EQ(kMinimapEventNone, PAL_MinimapClassifyEvent(&evtOpenedChest, 4, scripts, 40));

    EVENTOBJECT evtHidden = MakeBaseEvent(160, 160, 0, kTriggerSearchNear, 8);
    EXPECT_EQ(kMinimapEventHiddenTreasure, PAL_MinimapClassifyEvent(&evtHidden, 5, scripts, 40));

    EVENTOBJECT evtInn = MakeBaseEvent(160, 160, 20, kTriggerSearchNormal, 10);
    EXPECT_EQ(kMinimapEventNPC, PAL_MinimapClassifyEvent(&evtInn, 6, scripts, 40));

    EVENTOBJECT evtPortal = MakeBaseEvent(160, 160, 0, kTriggerTouchNear, 12);
    EXPECT_EQ(kMinimapEventPortal, PAL_MinimapClassifyEvent(&evtPortal, 7, scripts, 40));

    EVENTOBJECT evtWarp = MakeBaseEvent(160, 160, 0, kTriggerTouchNear, 25);
    EXPECT_EQ(kMinimapEventPortal, PAL_MinimapClassifyEvent(&evtWarp, 8, scripts, 40));

    EVENTOBJECT evtSwitch = MakeBaseEvent(160, 160, 0, kTriggerSearchNear, 17);
    EXPECT_EQ(kMinimapEventSwitch, PAL_MinimapClassifyEvent(&evtSwitch, 9, scripts, 40));

    EVENTOBJECT evtSelfHideNPC = MakeBaseEvent(160, 160, 25, kTriggerSearchNormal, 19);
    EXPECT_EQ(kMinimapEventNPC, PAL_MinimapClassifyEvent(&evtSelfHideNPC, 10, scripts, 40));

    EVENTOBJECT evtLoop = MakeBaseEvent(160, 160, 25, kTriggerSearchNormal, 23);
    EXPECT_EQ(kMinimapEventNPC, PAL_MinimapClassifyEvent(&evtLoop, 11, scripts, 40));
}

TEST(Minimap, RenderLocalBorderPlayerEventsAndHiddenPaths) {
    PALMAP map = MakeBlockedMap();
    // Hidden path tile at tx=14, ty=14 (x=7, y=14, h=0)
    map.Tiles[14][7][0] = 0x0201;
    // Walkable neighbor at tx=31, ty=10 (x=15, y=10, h=1) so hidden treasure at (30,10) is reachable
    map.Tiles[10][15][1] = 0;

    BYTE terrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE];
    PAL_MinimapBuildTerrain(&map, terrain);

    SCRIPTENTRY scripts[20];
    memset(scripts, 0, sizeof(scripts));
    scripts[1] = { 0xFFFF, { 1, 0, 0 } };   // NPC
    scripts[2] = { 0x0000, { 0, 0, 0 } };
    scripts[3] = { 0x001F, { 50, 0, 0 } };  // Chest / Hidden treasure
    scripts[4] = { 0x0000, { 0, 0, 0 } };
    scripts[5] = { 0x0007, { 10, 0, 0 } };  // Monster
    scripts[6] = { 0x0000, { 0, 0, 0 } };
    scripts[7] = { 0x0059, { 2, 0, 0 } };   // Portal
    scripts[8] = { 0x0000, { 0, 0, 0 } };
    scripts[9] = { 0x009A, { 1, 3, 0 } };   // Switch
    scripts[10] = { 0x0000, { 0, 0, 0 } };

    EVENTOBJECT events[7];
    events[0] = MakeBaseEvent(160, 160, 5,  kTriggerSearchNormal, 1); // NPC at (10,10)
    events[1] = MakeBaseEvent(320, 160, 6,  kTriggerSearchNear,   3); // Chest at (20,10)
    events[2] = MakeBaseEvent(480, 160, 0,  kTriggerSearchNear,   3); // Reachable hidden treasure at (30,10)
    events[3] = MakeBaseEvent(640, 160, 12, kTriggerTouchNear,    5); // Monster at (40,10)
    events[4] = MakeBaseEvent(800, 160, 0,  kTriggerTouchNear,    7); // Portal at (50,10)
    events[5] = MakeBaseEvent(960, 160, 0,  kTriggerSearchNear,   9); // Switch at (60,10)
    events[6] = MakeBaseEvent(480, 480, 0,  kTriggerSearchNear,   3); // Walled-off hidden treasure at (30,30)

    MINIMAPCOLORS c = MakeDistinctColors();
    BYTE pixels[MINIMAP_WIDTH * MINIMAP_HEIGHT];

    PAL_MinimapRenderBuffer(
        terrain, &c, kMinimapLocal,
        64, 64, kDirNorth,
        PAL_XY(0, 0),
        events, 0, 7, scripts, 20, pixels
    );

    EXPECT_EQ(c.bBorderOuter,  pixels[0]);
    EXPECT_EQ(c.bBorderInner,  pixels[MINIMAP_WIDTH + 1]);
    EXPECT_EQ(c.bHiddenPath,   PixelAt(pixels, 14, 14));
    EXPECT_EQ(c.bEventNPC,     PixelAt(pixels, 10, 10));
    EXPECT_EQ(c.bEventChest,   PixelAt(pixels, 20, 10));
    EXPECT_EQ(c.bEventHidden,  PixelAt(pixels, 30, 10));
    EXPECT_EQ(c.bEventMonster, PixelAt(pixels, 40, 10));
    EXPECT_EQ(c.bEventPortal,  PixelAt(pixels, 50, 10));
    EXPECT_EQ(c.bEventSwitch,  PixelAt(pixels, 60, 10));
    EXPECT_EQ(c.bVoid,         PixelAt(pixels, 30, 30));
    EXPECT_EQ(c.bPlayer,       PixelAt(pixels, 4, 4));
    EXPECT_EQ(c.bPlayerDir,    PixelAt(pixels, 5, 3));
}

TEST(Minimap, RenderFullModePreservesThinCorridorsAndHiddenPaths) {
    PALMAP map = MakeBlockedMap();
    // Single thin walkable tile at (x=25, y=40, h=1) -> tx=51, ty=40 -> full pixel (25, 20).
    map.Tiles[40][25][1] = 0;
    // Single thin hidden path tile at (x=10, y=30, h=0) -> tx=20, ty=30 -> full pixel (10, 15).
    map.Tiles[30][10][0] = 0x0101;

    BYTE terrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE];
    PAL_MinimapBuildTerrain(&map, terrain);

    MINIMAPCOLORS c = MakeDistinctColors();
    BYTE pixels[MINIMAP_WIDTH * MINIMAP_HEIGHT];

    PAL_MinimapRenderBuffer(
        terrain, &c, kMinimapFull,
        160, 160, kDirSouth,
        PAL_XY(0, 0),
        NULL, 0, 0, NULL, 0, pixels
    );

    EXPECT_EQ(c.bWalkable,   PixelAt(pixels, 25, 20));
    EXPECT_EQ(c.bHiddenPath, PixelAt(pixels, 10, 15));
    EXPECT_EQ(c.bPlayer,     PixelAt(pixels, 5, 5));
}

TEST(Minimap, CycleModeWrapsThroughAllModes) {
    PAL_MinimapSetMode(kMinimapLocal);
    EXPECT_EQ(kMinimapLocal, PAL_MinimapGetMode());

    PAL_MinimapCycleMode();
    EXPECT_EQ(kMinimapFull, PAL_MinimapGetMode());

    PAL_MinimapCycleMode();
    EXPECT_EQ(kMinimapOff, PAL_MinimapGetMode());

    PAL_MinimapCycleMode();
    EXPECT_EQ(kMinimapLocal, PAL_MinimapGetMode());

    PAL_MinimapSetMode((MINIMAPMODE)99);
    EXPECT_EQ(kMinimapLocal, PAL_MinimapGetMode());
}

TEST(Minimap, BoundaryClampingAndOutOfBoundsEventsAreSafe) {
    PALMAP map = MakeBlockedMap();
    map.Tiles[127][63][1] = 0;

    BYTE terrain[MINIMAP_GRID_SIZE][MINIMAP_GRID_SIZE];
    PAL_MinimapBuildTerrain(&map, terrain);
    EXPECT_EQ(MINIMAP_TILE_WALKABLE, terrain[127][127]);
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[127][126]);
    EXPECT_EQ(MINIMAP_TILE_WALL, terrain[126][127]);

    MINIMAPCOLORS c = MakeDistinctColors();
    BYTE pixels[MINIMAP_WIDTH * MINIMAP_HEIGHT];

    EVENTOBJECT badEvents[2];
    memset(badEvents, 0, sizeof(badEvents));
    badEvents[0].sState = kObjStateNormal;
    badEvents[0].wTriggerScript = 1;
    badEvents[0].wTriggerMode = kTriggerTouchNear;
    badEvents[0].x = 4096;
    badEvents[0].y = 4096;

    badEvents[1].sState = kObjStateNormal;
    badEvents[1].wTriggerScript = 2;
    badEvents[1].wTriggerMode = kTriggerTouchNear;
    badEvents[1].wSpriteNum = 0;
    badEvents[1].x = 0;
    badEvents[1].y = 0;

    PAL_MinimapRenderBuffer(
        terrain, &c, kMinimapLocal,
        2032, 2032, kDirEast,
        PAL_XY(1728, 1848),
        badEvents, 0, 2, NULL, 0, pixels
    );

    EXPECT_EQ(c.bBorderOuter, pixels[MINIMAP_WIDTH * MINIMAP_HEIGHT - 1]);
    EXPECT_EQ(c.bBorderInner, pixels[(MINIMAP_HEIGHT - 2) * MINIMAP_WIDTH + (MINIMAP_WIDTH - 2)]);
    EXPECT_EQ(c.bPlayer, PixelAt(pixels, 63, 63));
}
