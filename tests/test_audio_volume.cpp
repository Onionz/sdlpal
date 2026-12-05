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

TEST(AudioVolume, FocusMutePreservesConfiguredVolumesAndRestoresCleanly) {
    INT prevMusCfg = gConfig.iMusicVolume;
    INT prevSndCfg = gConfig.iSoundVolume;
    INT prevMusDev = gAudioDevice.iMusicVolume;
    INT prevSndDev = gAudioDevice.iSoundVolume;
    BOOL prevMusEn = gAudioDevice.fMusicEnabled;
    BOOL prevSndEn = gAudioDevice.fSoundEnabled;
    BOOL prevFocus = gAudioDevice.fFocusMuted;
    auto prevSynth = gConfig.eMIDISynth;

    gConfig.eMIDISynth = SYNTH_TIMIDITY;
    AUDIO_SetMusicVolume(75);
    AUDIO_SetSoundVolume(60);
    AUDIO_SetFocusMuted(FALSE);
    EXPECT_FALSE(AUDIO_IsFocusMuted());

    AUDIO_SetFocusMuted(TRUE);
    EXPECT_TRUE(AUDIO_IsFocusMuted());
    EXPECT_EQ(75, gConfig.iMusicVolume);
    EXPECT_EQ(60, gConfig.iSoundVolume);
    EXPECT_EQ(75, AUDIO_GetMusicVolume());
    EXPECT_EQ(60, AUDIO_GetSoundVolume());
    EXPECT_TRUE(AUDIO_MusicEnabled());
    EXPECT_TRUE(AUDIO_SoundEnabled());

    AUDIO_SetFocusMuted(FALSE);
    EXPECT_FALSE(AUDIO_IsFocusMuted());
    EXPECT_EQ(75, AUDIO_GetMusicVolume());
    EXPECT_EQ(60, AUDIO_GetSoundVolume());

    gConfig.eMIDISynth = prevSynth;
    gConfig.iMusicVolume = prevMusCfg;
    gConfig.iSoundVolume = prevSndCfg;
    gAudioDevice.iMusicVolume = prevMusDev;
    gAudioDevice.iSoundVolume = prevSndDev;
    gAudioDevice.fMusicEnabled = prevMusEn;
    gAudioDevice.fSoundEnabled = prevSndEn;
    gAudioDevice.fFocusMuted = prevFocus;
}
