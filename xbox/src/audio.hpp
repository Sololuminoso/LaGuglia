#ifndef AUDIO_XBOX_HPP
#define AUDIO_XBOX_HPP

enum MusicTrack {
    MUS_NONE = 0,
    MUS_MENU,
    MUS_MAP_ACT1,
    MUS_MAP_ACT2,
    MUS_MAP_ACT3,
    MUS_COMBAT,
    MUS_BOSS,
    MUS_CAMP,
    MUS_VICTORY
};

enum SfxKind {
    SFX_CLICK = 0,
    SFX_CARD,
    SFX_HIT,
    SFX_SHIELD,
    SFX_HEAL,
    SFX_COIN,
    SFX_RELIC,
    SFX_BOSS_ROAR
};

namespace Audio {

void init();
void shutdown();
void setTrack(MusicTrack track);
void playSfx(SfxKind sfx);
void setMuted(bool muted);
bool isMuted();

// Esposto per callback audio multi-piattaforma (XAudio2 / SDL2 / WinMM)
void mixSamples(short* outBuf, int sampleCount);

} // namespace Audio

#endif
