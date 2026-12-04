#include <gtest/gtest.h>

extern "C" {
    #include "main.h"
}

namespace {

class FastForwardScope {
public:
    explicit FastForwardScope(INT iOverride) {
        PAL_SetFastForwardOverride(iOverride);
    }
    ~FastForwardScope() {
        PAL_SetFastForwardOverride(-1);
    }
};

} // namespace

TEST(FastForward, OverrideAndDefaultState) {
    PAL_SetFastForwardOverride(-1);
    EXPECT_FALSE(PAL_IsFastForwarding());

    {
        FastForwardScope ff(1);
        EXPECT_TRUE(PAL_IsFastForwarding());
    }

    EXPECT_FALSE(PAL_IsFastForwarding());

    {
        FastForwardScope ff(0);
        EXPECT_FALSE(PAL_IsFastForwarding());
    }
}

TEST(FastForward, CutsceneDelaySkipsWhenFastForwarding) {
    {
        FastForwardScope ff(1);
        Uint32 start = SDL_GetTicks();
        PAL_CutsceneDelay(2000);
        Uint32 elapsed = SDL_GetTicks() - start;
        EXPECT_LT(elapsed, 100u);
    }

    {
        FastForwardScope ff(0);
        Uint32 start = SDL_GetTicks();
        PAL_CutsceneDelay(25);
        Uint32 elapsed = SDL_GetTicks() - start;
        EXPECT_GE(elapsed, 15u);
    }
}

TEST(FastForward, CutsceneDelayUntilMacrosSkipWhenFastForwarding) {
    FastForwardScope ff(1);

    Uint32 startTicks = SDL_GetTicks();
    PAL_CutsceneDelayUntil(startTicks + 2000);
    EXPECT_LT(SDL_GetTicks() - startTicks, 100u);

    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint32 startPC = SDL_GetTicks();
    PAL_CutsceneDelayUntilPC(SDL_GetPerformanceCounter() + (double)(freq * 2));
    EXPECT_LT(SDL_GetTicks() - startPC, 100u);
}

TEST(FastForward, WaitForKeyReturnsImmediatelyWhenFastForwarding) {
    FastForwardScope ff(1);

    Uint32 start = SDL_GetTicks();
    PAL_WaitForKey(0);
    EXPECT_LT(SDL_GetTicks() - start, 100u);

    start = SDL_GetTicks();
    PAL_WaitForAnyKey(0);
    EXPECT_LT(SDL_GetTicks() - start, 100u);
}
