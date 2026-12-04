#include <gtest/gtest.h>
#include <cstring>
#include <cstdio>
#include <vector>

extern "C" {
#include "main.h"
#include "skillredesign.h"
#include "skillvfx.h"
#include "SDL_stbimage.h"
}

TEST(SkillVfx, RoutingCoversAllNewEffectsAndPreservesAnuPoisonGu)
{
   // Li Xiaoyao custom skills
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_SwordSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_SwordSingleAdv));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_SwordAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_SwordAllAdv));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_SwordUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_TalismanSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_TalismanSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_TalismanAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_TalismanAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_TalismanUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_QigongSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_QigongSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_QigongAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_QigongAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillXY_QigongUlt));

   // Lin Yueru custom skills
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_LinSingle));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_LinSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_LinUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_WhipSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_WhipSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_WhipAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_WhipAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_WhipUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_ThrowSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_ThrowSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_ThrowAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_ThrowAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillYR_ThrowUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomDefAnim(kSkillYR_HealEmergency));

   // Zhao Ling'er custom skills
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_WindSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_WindSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_WindAll));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_WindAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_IceSingleAdv));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_IceAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_EarthSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_SnakeSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_SnakeSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_SnakeAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_SnakeAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_SnakeUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_HolySingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_HolySingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_HolyAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_HolyAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillLE_HolyUlt));

   // A'nu: Poison & Gu swarms remain in fight.c; 赤练咒蛇 (flipped 咒蛇) & Miao Blade use skillvfx
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_PoisonSingle));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_PoisonAll));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_PoisonUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_GuSingleAdv));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_GuAllAdv));
   EXPECT_FALSE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_GuUlt));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_BladeSingle));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_BladeSingleAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_BladeAll));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_BladeAllAdv));
   EXPECT_TRUE(PAL_SkillVfxHasCustomOffAnim(kSkillAN_BladeUlt));
}

TEST(SkillVfx, SummonFilenamesMapAllNineNewDeities)
{
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillXY_TalismanUlt), "summon_daozun.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillXY_QigongUlt),   "summon_douzun.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillYR_WhipUlt),     "summon_xuannv.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillYR_ThrowUlt),    "summon_caishen.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillLE_SnakeUlt),    "summon_nvwa.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillLE_HolyUlt),     "summon_shengling.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillAN_PoisonUlt),   "summon_dushen.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillAN_GuUlt),       "summon_gushen.png");
   EXPECT_STREQ(PAL_SkillVfxGetSummonFilename(kSkillAN_BladeUlt),    "summon_miaozu.png");
}

TEST(SkillVfx, PaletteMatchingAvoidsTransparentKey)
{
   SDL_Color pal[256];
   for (int i = 0; i < 256; i++)
   {
      pal[i].r = (BYTE)((i * 37) & 0xFF);
      pal[i].g = (BYTE)((i * 73) & 0xFF);
      pal[i].b = (BYTE)((i * 113) & 0xFF);
      pal[i].a = 255;
   }
   pal[255] = { 255, 255, 255, 255 };

   SKILLVFXCOLORS c;
   PAL_SkillVfxMatchColors(pal, &c);

   EXPECT_NE(c.bWhite, 0xFF);
   EXPECT_NE(c.bGold, 0xFF);
   EXPECT_NE(c.bJade, 0xFF);
   EXPECT_NE(c.bCrimson, 0xFF);
   EXPECT_NE(c.bRoyalBlue, 0xFF);
   EXPECT_NE(c.bSilver, 0xFF);

   SKILLVFXCOLORS fallback;
   PAL_SkillVfxMatchColors(nullptr, &fallback);
   EXPECT_NE(fallback.bWhite, 0xFF);
   EXPECT_NE(fallback.bJade, 0xFF);
}

TEST(SkillVfx, EncodeAndBlitRLEMatchesSourcePixelsAndTransparency)
{
   const int w = 16, h = 12;
   std::vector<BYTE> rgba((size_t)w * (size_t)h * 4, 0);

   // Paint an inner opaque 8x6 jade-green rectangle inside a transparent border
   for (int y = 3; y < 9; y++)
   {
      for (int x = 4; x < 12; x++)
      {
         size_t off = ((size_t)y * (size_t)w + (size_t)x) * 4;
         rgba[off + 0] = 52;
         rgba[off + 1] = 190;
         rgba[off + 2] = 130;
         rgba[off + 3] = 255;
      }
   }

   SDL_Color pal[256];
   memset(pal, 0, sizeof(pal));
   pal[10] = { 52, 190, 130, 255 };

   LPSPRITE spr = PAL_SkillVfxBuildSpriteFromRGBA(rgba.data(), w, h, 32, 32, pal);
   ASSERT_NE(spr, nullptr);
   EXPECT_EQ(PAL_SpriteGetNumFrames(spr), 1);

   LPCBITMAPRLE fr = PAL_SpriteGetFrame(spr, 0);
   ASSERT_NE(fr, nullptr);
   EXPECT_EQ(PAL_RLEGetWidth(fr), 8);
   EXPECT_EQ(PAL_RLEGetHeight(fr), 6);

   // Blit onto an 8-bit SDL_Surface filled with sentinel 0x05 and verify exact pixels
   SDL_Surface *surf = SDL_CreateRGBSurface(0, 32, 32, 8, 0, 0, 0, 0);
   ASSERT_NE(surf, nullptr);
   memset(surf->pixels, 0x05, (size_t)surf->pitch * (size_t)surf->h);

   EXPECT_EQ(PAL_RLEBlitToSurface(fr, surf, PAL_XY(6, 5)), 0);

   const BYTE *px = (const BYTE *)surf->pixels;
   EXPECT_EQ(px[4 * surf->pitch + 6], 0x05);
   EXPECT_EQ(px[5 * surf->pitch + 6], 10);
   EXPECT_EQ(px[10 * surf->pitch + 13], 10);
   EXPECT_EQ(px[11 * surf->pitch + 13], 0x05);

   SDL_FreeSurface(surf);
   free(spr);
}

TEST(SkillVfx, AllNineRealSummonPngAssetsDecodeAndBlitCleanly)
{
   const SKILLID rgUltIds[9] = {
      kSkillXY_TalismanUlt,
      kSkillXY_QigongUlt,
      kSkillYR_WhipUlt,
      kSkillYR_ThrowUlt,
      kSkillLE_SnakeUlt,
      kSkillLE_HolyUlt,
      kSkillAN_PoisonUlt,
      kSkillAN_GuUlt,
      kSkillAN_BladeUlt
   };

   SDL_Color pal[256];
   for (int i = 0; i < 256; i++)
   {
      pal[i].r = (BYTE)((i * 29) & 0xFF);
      pal[i].g = (BYTE)((i * 53) & 0xFF);
      pal[i].b = (BYTE)((i * 97) & 0xFF);
      pal[i].a = 255;
   }

   SDL_Surface *surf = SDL_CreateRGBSurface(0, 320, 200, 8, 0, 0, 0, 0);
   ASSERT_NE(surf, nullptr);

   for (int i = 0; i < 9; i++)
   {
      LPCSTR szFile = PAL_SkillVfxGetSummonFilename(rgUltIds[i]);
      ASSERT_NE(szFile, nullptr);

      char szPath[256];
      snprintf(szPath, sizeof(szPath), "assets/vfx/%s", szFile);
      FILE *fp = fopen(szPath, "rb");
      if (fp == NULL)
      {
         snprintf(szPath, sizeof(szPath), "build/vfx/%s", szFile);
         fp = fopen(szPath, "rb");
      }
      if (fp == NULL)
      {
         snprintf(szPath, sizeof(szPath), "vfx/%s", szFile);
         fp = fopen(szPath, "rb");
      }
      ASSERT_NE(fp, nullptr) << "Missing summon asset: " << szFile;

      fseek(fp, 0, SEEK_END);
      long sz = ftell(fp);
      fseek(fp, 0, SEEK_SET);
      ASSERT_GT(sz, 0);

      std::vector<BYTE> raw((size_t)sz);
      ASSERT_EQ(fread(raw.data(), 1, (size_t)sz, fp), (size_t)sz);
      fclose(fp);

      int w = 0, h = 0, comp = 0;
      BYTE *rgba = stbi_load_from_memory(raw.data(), (int)sz, &w, &h, &comp, 4);
      ASSERT_NE(rgba, nullptr) << "Failed to decode PNG: " << szFile;
      EXPECT_GT(w, 64);
      EXPECT_GT(h, 64);

      LPSPRITE spr = PAL_SkillVfxBuildSpriteFromRGBA(rgba, w, h, 138, 148, pal);
      stbi_image_free(rgba);
      ASSERT_NE(spr, nullptr) << "Failed to encode RLE sprite: " << szFile;
      EXPECT_EQ(PAL_SpriteGetNumFrames(spr), 1);

      LPCBITMAPRLE fr = PAL_SpriteGetFrame(spr, 0);
      ASSERT_NE(fr, nullptr);
      EXPECT_LE(PAL_RLEGetWidth(fr), 138);
      EXPECT_LE(PAL_RLEGetHeight(fr), 148);

      memset(surf->pixels, 0xFF, (size_t)surf->pitch * (size_t)surf->h);
      EXPECT_EQ(PAL_RLEBlitToSurface(fr, surf, PAL_XY(170, 20)), 0);

      int opaqueCount = 0;
      const BYTE *px = (const BYTE *)surf->pixels;
      for (int y = 0; y < surf->h; y++)
      {
         for (int x = 0; x < surf->w; x++)
         {
            if (px[y * surf->pitch + x] != 0xFF) opaqueCount++;
         }
      }
      EXPECT_GT(opaqueCount, 1500) << "Sprite looked empty: " << szFile;
      free(spr);
   }

   SDL_FreeSurface(surf);
}

TEST(SkillVfx, MultiFrameEncodeAndAll27DeityActionFramesDecodeCleanly)
{
   const char *rgDeities[9] = {
      "daozun", "douzun", "xuannv", "caishen", "nvwa",
      "shengling", "dushen", "gushen", "miaozu"
   };

   SDL_Color pal[256];
   for (int i = 0; i < 256; i++)
   {
      pal[i].r = (BYTE)((i * 29) & 0xFF);
      pal[i].g = (BYTE)((i * 53) & 0xFF);
      pal[i].b = (BYTE)((i * 97) & 0xFF);
      pal[i].a = 255;
   }

   // Test multi-frame RLE encoder directly with 3 synthetic frames
   BYTE f0[16], f1[16], f2[16];
   memset(f0, 11, sizeof(f0));
   memset(f1, 22, sizeof(f1));
   memset(f2, 33, sizeof(f2));
   const BYTE *rgPtrs[3] = { f0, f1, f2 };
   const INT   rgW[3]    = { 4, 4, 4 };
   const INT   rgH[3]    = { 4, 4, 4 };
   LPSPRITE multi = PAL_SkillVfxEncodeMultiFrameSprite(rgPtrs, rgW, rgH, 3, 0xFF);
   ASSERT_NE(multi, nullptr);
   EXPECT_EQ(PAL_SpriteGetNumFrames(multi), 3);
   for (int f = 0; f < 3; f++)
   {
      LPCBITMAPRLE fr = PAL_SpriteGetFrame(multi, f);
      ASSERT_NE(fr, nullptr);
      EXPECT_EQ(PAL_RLEGetWidth(fr), 4);
      EXPECT_EQ(PAL_RLEGetHeight(fr), 4);
   }
   free(multi);

   // Verify all 9 deities x 3 action frames (27 PNGs) exist and decode cleanly
   for (int d = 0; d < 9; d++)
   {
      for (int f = 0; f < 3; f++)
      {
         char szPath[256];
         snprintf(szPath, sizeof(szPath), "assets/vfx/summon_%s_f%d.png", rgDeities[d], f);
         FILE *fp = fopen(szPath, "rb");
         if (fp == NULL)
         {
            snprintf(szPath, sizeof(szPath), "build/vfx/summon_%s_f%d.png", rgDeities[d], f);
            fp = fopen(szPath, "rb");
         }
         if (fp == NULL)
         {
            snprintf(szPath, sizeof(szPath), "vfx/summon_%s_f%d.png", rgDeities[d], f);
            fp = fopen(szPath, "rb");
         }
         ASSERT_NE(fp, nullptr) << "Missing action frame: " << szPath;
         fseek(fp, 0, SEEK_END);
         long sz = ftell(fp);
         fseek(fp, 0, SEEK_SET);
         ASSERT_GT(sz, 0);

         std::vector<BYTE> raw((size_t)sz);
         ASSERT_EQ(fread(raw.data(), 1, (size_t)sz, fp), (size_t)sz);
         fclose(fp);

         int w = 0, h = 0, comp = 0;
         BYTE *rgba = stbi_load_from_memory(raw.data(), (int)sz, &w, &h, &comp, 4);
         ASSERT_NE(rgba, nullptr) << "Failed to decode PNG: " << szPath;
         EXPECT_GT(w, 40);
         EXPECT_GT(h, 40);
         EXPECT_LE(w, 138);
         EXPECT_LE(h, 148);
         stbi_image_free(rgba);
      }
   }
}

TEST(SkillVfx, YellowPaperTalismanStripsGoldenGlowAndKeepsOuterRing)
{
   // 4x4 synthetic frames:
   // (0,0)=outer ring (even x+y), (1,0)=talisman paper, (2,0)=cinnabar ink, (3,0)=bright glow,
   // (0,1)=outer ring (odd x+y), (1,1)=transparent border
   BYTE refPx[16];
   BYTE glowPx[16];
   memset(refPx, 0xFF, sizeof(refPx));
   memset(glowPx, 0xFF, sizeof(glowPx));

   refPx[0]  = 0x95; // outer ring
   refPx[1]  = 0x37; // base yellow paper in frame 0
   refPx[2]  = 0x26; // base cinnabar rune ink in frame 0
   refPx[3]  = 0x37; // base yellow paper in frame 0

   glowPx[0] = 0xE9; // expanded/rotated outer ring at even (x+y)
   glowPx[1] = 0x3F; // white-gold overexposed talisman paper
   glowPx[2] = 0x2F; // white-gold overexposed ink
   glowPx[3] = 0xAF; // bright flare pixel
   glowPx[4] = 0xE9; // outer ring at odd (x+y), should be stippled out

   LPSPRITE refSpr = PAL_SkillVfxEncodeSingleFrameSprite(refPx, 4, 4, 0xFF);
   LPSPRITE glowSpr = PAL_SkillVfxEncodeSingleFrameSprite(glowPx, 4, 4, 0xFF);
   ASSERT_NE(refSpr, nullptr);
   ASSERT_NE(glowSpr, nullptr);

   LPCBITMAPRLE refFr = PAL_SpriteGetFrame(refSpr, 0);
   LPCBITMAPRLE glowFr = PAL_SpriteGetFrame(glowSpr, 0);
   ASSERT_NE(refFr, nullptr);
   ASSERT_NE(glowFr, nullptr);

   SDL_Surface *surf = SDL_CreateRGBSurface(0, 16, 16, 8, 0, 0, 0, 0);
   ASSERT_NE(surf, nullptr);
   memset(surf->pixels, 0x05, (size_t)surf->pitch * (size_t)surf->h);

   PAL_SkillVfxBlitYellowPaperTalismanFrame(glowFr, refFr, surf, 4, 4);

   const BYTE *px = (const BYTE *)surf->pixels;
   EXPECT_EQ(px[4 * surf->pitch + 4], 0xE5); // outer ring at even (x+y) dimmed -4
   EXPECT_EQ(px[5 * surf->pitch + 4], 0x05); // outer ring at odd (x+y) skipped by 50% stipple
   EXPECT_EQ(px[4 * surf->pitch + 5], 0xB8); // paper remapped to aged yellow-brown parchment (0xB0)
   EXPECT_EQ(px[4 * surf->pitch + 6], 0x14); // rune ink remapped to dark dried cinnabar (0x10)
   EXPECT_EQ(px[4 * surf->pitch + 7], 0xB8); // 0xAF flare remapped to aged yellow-brown parchment
   EXPECT_EQ(px[5 * surf->pitch + 5], 0x05); // transparent pixel leaves background untouched

   SDL_FreeSurface(surf);
   free(refSpr);
   free(glowSpr);
}
