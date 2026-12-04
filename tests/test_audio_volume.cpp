#include <gtest/gtest.h>

extern "C" {
    #include "main.h"
}

TEST(AudioVolume, SetAndGetMusicVolumeClampsAndSyncsState) {
    INT prevCfg = gConfig.iMusicVolume;
    INT prevDev = gAudioDevice.iMusicVolume;
    BOOL prevEnabled = gAudioDevice.fMusicEnabled;
    auto prevSynth = gConfig.eMIDISynth;
    gConfig.eMIDISynth = SYNTH_TIMIDITY;

    AUDIO_SetMusicVolume(50);
    EXPECT_EQ(50, gConfig.iMusicVolume);
    EXPECT_EQ(50, AUDIO_GetMusicVolume());
    EXPECT_TRUE(AUDIO_MusicEnabled());
    EXPECT_EQ(50 * SDL_MIX_MAXVOLUME / PAL_MAX_VOLUME, gAudioDevice.iMusicVolume);

    AUDIO_SetMusicVolume(0);
    EXPECT_EQ(0, gConfig.iMusicVolume);
    EXPECT_EQ(0, AUDIO_GetMusicVolume());
    EXPECT_FALSE(AUDIO_MusicEnabled());
    EXPECT_EQ(0, gAudioDevice.iMusicVolume);

    AUDIO_SetMusicVolume(-25);
    EXPECT_EQ(0, gConfig.iMusicVolume);
    EXPECT_EQ(0, AUDIO_GetMusicVolume());

    AUDIO_SetMusicVolume(150);
    EXPECT_EQ(PAL_MAX_VOLUME, gConfig.iMusicVolume);
    EXPECT_EQ(PAL_MAX_VOLUME, AUDIO_GetMusicVolume());
    EXPECT_TRUE(AUDIO_MusicEnabled());
    EXPECT_EQ(SDL_MIX_MAXVOLUME, gAudioDevice.iMusicVolume);

    gConfig.eMIDISynth = prevSynth;
    gConfig.iMusicVolume = prevCfg;
    gAudioDevice.iMusicVolume = prevDev;
    gAudioDevice.fMusicEnabled = prevEnabled;
}

TEST(AudioVolume, SetAndGetSoundVolumeClampsAndSyncsState) {
    INT prevCfg = gConfig.iSoundVolume;
    INT prevDev = gAudioDevice.iSoundVolume;
    BOOL prevEnabled = gAudioDevice.fSoundEnabled;

    AUDIO_SetSoundVolume(65);
    EXPECT_EQ(65, gConfig.iSoundVolume);
    EXPECT_EQ(65, AUDIO_GetSoundVolume());
    EXPECT_TRUE(AUDIO_SoundEnabled());
    EXPECT_EQ(65 * SDL_MIX_MAXVOLUME / PAL_MAX_VOLUME, gAudioDevice.iSoundVolume);

    AUDIO_SetSoundVolume(0);
    EXPECT_EQ(0, gConfig.iSoundVolume);
    EXPECT_EQ(0, AUDIO_GetSoundVolume());
    EXPECT_FALSE(AUDIO_SoundEnabled());
    EXPECT_EQ(0, gAudioDevice.iSoundVolume);

    AUDIO_SetSoundVolume(200);
    EXPECT_EQ(PAL_MAX_VOLUME, gConfig.iSoundVolume);
    EXPECT_EQ(PAL_MAX_VOLUME, AUDIO_GetSoundVolume());
    EXPECT_TRUE(AUDIO_SoundEnabled());
    EXPECT_EQ(SDL_MIX_MAXVOLUME, gAudioDevice.iSoundVolume);

    gConfig.iSoundVolume = prevCfg;
    gAudioDevice.iSoundVolume = prevDev;
    gAudioDevice.fSoundEnabled = prevEnabled;
}
