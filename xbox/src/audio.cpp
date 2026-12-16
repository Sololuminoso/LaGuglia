#include "audio.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>

#if defined(XBOX_BACKEND_UWP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <xaudio2.h>
#elif defined(XBOX_BACKEND_SDL2)
#include <SDL.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

namespace Audio {

namespace {

const int SAMPLE_RATE = 22050;
const int BUF_SAMPLES = 1024;

volatile MusicTrack g_track = MUS_NONE;
volatile bool g_muted = false;
unsigned int g_sampleCounter = 0;

struct ActiveSfx {
    SfxKind kind;
    int pos;
    int len;
    bool active;
};

const int MAX_SFX = 8;
ActiveSfx g_sfx[MAX_SFX];

float midiToFreq(int midi) {
    if (midi <= 0) return 0.0f;
    return 440.0f * std::pow(2.0f, static_cast<float>(midi - 69) / 12.0f);
}

const int MEL_MENU[16]  = {62, 69, 65, 64, 62, 0, 65, 69, 70, 69, 65, 64, 62, 0, 57, 60};
const int BASS_MENU[16] = {38, 38, 45, 45, 41, 41, 45, 45, 46, 46, 45, 45, 43, 43, 45, 45};

const int MEL_MAP1[16]  = {50, 0, 57, 53, 50, 0, 55, 57, 58, 0, 57, 53, 52, 0, 50, 45};
const int BASS_MAP1[16] = {38, 38, 38, 38, 41, 41, 41, 41, 46, 46, 45, 45, 43, 43, 45, 45};

const int MEL_MAP2[16]  = {64, 71, 67, 72, 71, 67, 64, 0, 62, 69, 66, 71, 69, 66, 62, 0};
const int BASS_MAP2[16] = {40, 47, 52, 47, 40, 47, 52, 47, 38, 45, 50, 45, 38, 45, 50, 45};

const int MEL_MAP3[16]  = {61, 0, 64, 68, 69, 68, 64, 61, 60, 0, 64, 67, 68, 67, 64, 60};
const int BASS_MAP3[16] = {37, 37, 49, 37, 37, 37, 49, 37, 36, 36, 48, 36, 36, 36, 48, 36};

const int MEL_COMB[16]  = {62, 62, 74, 69, 0, 68, 67, 65, 62, 65, 67, 62, 64, 65, 69, 72};
const int BASS_COMB[16] = {38, 50, 38, 50, 41, 53, 41, 53, 43, 55, 43, 55, 45, 57, 45, 57};

const int MEL_BOSS[16]  = {64, 64, 76, 71, 74, 72, 71, 67, 64, 67, 71, 76, 79, 76, 74, 71};
const int BASS_BOSS[16] = {40, 52, 40, 52, 43, 55, 43, 55, 45, 57, 45, 57, 47, 59, 47, 59};

const int MEL_CAMP[16]  = {60, 64, 67, 72, 67, 64, 60, 0, 57, 60, 64, 69, 64, 60, 57, 0};
const int BASS_CAMP[16] = {48, 48, 48, 48, 48, 48, 48, 48, 45, 45, 45, 45, 45, 45, 45, 45};

const int MEL_VIC[16]   = {60, 64, 67, 72, 0, 67, 72, 76, 74, 72, 71, 72, 76, 79, 84, 0};
const int BASS_VIC[16]  = {48, 48, 48, 48, 43, 43, 43, 43, 41, 41, 43, 43, 48, 48, 48, 48};

float waveSquare(float phase) {
    return (phase - std::floor(phase) < 0.5f) ? 1.0f : -1.0f;
}

float waveTriangle(float phase) {
    float p = phase - std::floor(phase);
    return (p < 0.5f) ? (4.0f * p - 1.0f) : (3.0f - 4.0f * p);
}

void fillAudioBufferUnlocked(short* outBuf, int count) {
    static float leadPhase = 0.0f;
    static float bassPhase = 0.0f;

    MusicTrack trk = g_track;
    bool muted = g_muted;

    int stepSamples = (SAMPLE_RATE / 4);
    if (trk == MUS_COMBAT) stepSamples = SAMPLE_RATE / 6;
    else if (trk == MUS_BOSS) stepSamples = SAMPLE_RATE / 7;
    else if (trk == MUS_CAMP) stepSamples = SAMPLE_RATE / 3;

    const int* mel = MEL_MENU;
    const int* bas = BASS_MENU;
    if (trk == MUS_MAP_ACT1) { mel = MEL_MAP1; bas = BASS_MAP1; }
    else if (trk == MUS_MAP_ACT2) { mel = MEL_MAP2; bas = BASS_MAP2; }
    else if (trk == MUS_MAP_ACT3) { mel = MEL_MAP3; bas = BASS_MAP3; }
    else if (trk == MUS_COMBAT) { mel = MEL_COMB; bas = BASS_COMB; }
    else if (trk == MUS_BOSS) { mel = MEL_BOSS; bas = BASS_BOSS; }
    else if (trk == MUS_CAMP) { mel = MEL_CAMP; bas = BASS_CAMP; }
    else if (trk == MUS_VICTORY) { mel = MEL_VIC; bas = BASS_VIC; }

    for (int i = 0; i < count; ++i) {
        if (muted) {
            outBuf[i] = 0;
            ++g_sampleCounter;
            continue;
        }

        float mix = 0.0f;

        if (trk != MUS_NONE) {
            int stepIdx = static_cast<int>((g_sampleCounter / static_cast<unsigned int>(stepSamples)) % 16);
            int stepPos = static_cast<int>(g_sampleCounter % static_cast<unsigned int>(stepSamples));
            float env = 1.0f - (static_cast<float>(stepPos) / static_cast<float>(stepSamples)) * 0.65f;

            int mNote = mel[stepIdx];
            int bNote = bas[stepIdx];
            if (mNote > 0) {
                float f = midiToFreq(mNote);
                leadPhase += f / static_cast<float>(SAMPLE_RATE);
                if (leadPhase >= 1.0f) leadPhase -= 1.0f;
                float leadW = (trk == MUS_COMBAT || trk == MUS_BOSS)
                    ? waveSquare(leadPhase)
                    : waveTriangle(leadPhase);
                mix += leadW * 0.14f * env;
            }
            if (bNote > 0) {
                float bf = midiToFreq(bNote);
                bassPhase += bf / static_cast<float>(SAMPLE_RATE);
                if (bassPhase >= 1.0f) bassPhase -= 1.0f;
                mix += waveTriangle(bassPhase) * 0.15f * env;
            }
            if ((trk == MUS_COMBAT || trk == MUS_BOSS) && (stepIdx % 2 == 1) && stepPos < 300) {
                float n = static_cast<float>((std::rand() % 200) - 100) / 100.0f;
                mix += n * 0.08f * (1.0f - static_cast<float>(stepPos) / 300.0f);
            }
        }

        for (int s = 0; s < MAX_SFX; ++s) {
            if (!g_sfx[s].active) continue;
            ActiveSfx& fx = g_sfx[s];
            float t = static_cast<float>(fx.pos) / static_cast<float>(fx.len);
            float env = 1.0f - t;
            float val = 0.0f;
            float sec = static_cast<float>(fx.pos) / static_cast<float>(SAMPLE_RATE);

            switch (fx.kind) {
                case SFX_CLICK: {
                    float f = (t < 0.5f) ? 620.0f : 880.0f;
                    val = waveSquare(sec * f) * 0.20f * env;
                    break;
                }
                case SFX_CARD: {
                    float f = 440.0f + t * 520.0f;
                    val = waveTriangle(sec * f) * 0.25f * env;
                    break;
                }
                case SFX_HIT: {
                    float f = 220.0f - t * 150.0f;
                    float n = static_cast<float>((std::rand() % 200) - 100) / 100.0f;
                    val = (waveSquare(sec * f) * 0.22f + n * 0.18f) * env;
                    break;
                }
                case SFX_SHIELD: {
                    float f = (t < 0.4f) ? 523.25f : 783.99f;
                    val = waveTriangle(sec * f) * 0.28f * env;
                    break;
                }
                case SFX_HEAL: {
                    float f = 523.25f + std::floor(t * 3.0f) * 140.0f;
                    val = waveTriangle(sec * f) * 0.24f * env;
                    break;
                }
                case SFX_COIN: {
                    float f = (t < 0.35f) ? 987.77f : 1318.51f;
                    val = waveSquare(sec * f) * 0.20f * env;
                    break;
                }
                case SFX_RELIC: {
                    float f = 440.0f + std::floor(t * 4.0f) * 180.0f;
                    val = waveSquare(sec * f) * 0.22f * env;
                    break;
                }
                case SFX_BOSS_ROAR: {
                    float f = 140.0f - t * 75.0f;
                    float n = static_cast<float>((std::rand() % 200) - 100) / 100.0f;
                    val = (waveSquare(sec * f) * 0.25f + n * 0.22f) * env;
                    break;
                }
            }
            mix += val;
            ++fx.pos;
            if (fx.pos >= fx.len) fx.active = false;
        }

        if (mix > 0.9f) mix = 0.9f;
        if (mix < -0.9f) mix = -0.9f;
        outBuf[i] = static_cast<short>(mix * 22000.0f);
        ++g_sampleCounter;
    }
}

void enqueueSfxUnlocked(SfxKind sfx) {
    for (int i = 0; i < MAX_SFX; ++i) {
        if (!g_sfx[i].active) {
            g_sfx[i].kind = sfx;
            g_sfx[i].pos = 0;
            g_sfx[i].active = true;
            if (sfx == SFX_CLICK) g_sfx[i].len = SAMPLE_RATE / 18;
            else if (sfx == SFX_CARD) g_sfx[i].len = SAMPLE_RATE / 10;
            else if (sfx == SFX_HIT) g_sfx[i].len = SAMPLE_RATE / 6;
            else if (sfx == SFX_SHIELD) g_sfx[i].len = SAMPLE_RATE / 7;
            else if (sfx == SFX_HEAL) g_sfx[i].len = SAMPLE_RATE / 4;
            else if (sfx == SFX_COIN) g_sfx[i].len = SAMPLE_RATE / 6;
            else if (sfx == SFX_RELIC) g_sfx[i].len = SAMPLE_RATE / 3;
            else g_sfx[i].len = SAMPLE_RATE / 2;
            break;
        }
    }
}

// ============================================================
// BACKEND 1: XBOX ONE / SERIES X|S UWP (XAudio2)
// ============================================================
#if defined(XBOX_BACKEND_UWP)

const int XA_BUFFERS = 3;
IXAudio2* g_xaudio = nullptr;
IXAudio2MasteringVoice* g_masterVoice = nullptr;
IXAudio2SourceVoice* g_sourceVoice = nullptr;
short g_xaBufs[XA_BUFFERS][BUF_SAMPLES];
CRITICAL_SECTION g_cs;
bool g_csInit = false;
volatile bool g_running = false;

class XAudioVoiceCallback : public IXAudio2VoiceCallback {
public:
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {}
    void STDMETHODCALLTYPE OnBufferStart(void*) override {}
    void STDMETHODCALLTYPE OnLoopEnd(void*) override {}
    void STDMETHODCALLTYPE OnVoiceError(void*, HRESULT) override {}
    void STDMETHODCALLTYPE OnBufferEnd(void* ctx) override {
        if (!g_running || !g_sourceVoice) return;
        int idx = static_cast<int>(reinterpret_cast<intptr_t>(ctx));
        EnterCriticalSection(&g_cs);
        fillAudioBufferUnlocked(g_xaBufs[idx], BUF_SAMPLES);
        LeaveCriticalSection(&g_cs);

        XAUDIO2_BUFFER xb = {};
        xb.AudioBytes = sizeof(g_xaBufs[idx]);
        xb.pAudioData = reinterpret_cast<const BYTE*>(g_xaBufs[idx]);
        xb.pContext = ctx;
        g_sourceVoice->SubmitSourceBuffer(&xb);
    }
};

XAudioVoiceCallback g_xaCallback;

// ============================================================
// BACKEND 2: SDL2 / EMSCRIPTEN WEBASSEMBLY (XBOX EDGE BROWSER)
// ============================================================
#elif defined(XBOX_BACKEND_SDL2)

SDL_AudioDeviceID g_sdlAudioDev = 0;

void SDLCALL sdlAudioCallback(void*, Uint8* stream, int len) {
    int samples = len / static_cast<int>(sizeof(short));
    fillAudioBufferUnlocked(reinterpret_cast<short*>(stream), samples);
}

// ============================================================
// BACKEND 3: WIN32 DESKTOP (WinMM waveOut)
// ============================================================
#elif defined(_WIN32)

HWAVEOUT g_hWaveOut = NULL;
WAVEHDR g_headers[2];
short g_buffers[2][BUF_SAMPLES];
HANDLE g_thread = NULL;
CRITICAL_SECTION g_cs;
bool g_csInit = false;
volatile bool g_running = false;

DWORD WINAPI audioThreadProc(LPVOID) {
    while (g_running) {
        bool queuedAny = false;
        for (int b = 0; b < 2; ++b) {
            if (g_headers[b].dwFlags & WHDR_DONE) {
                EnterCriticalSection(&g_cs);
                fillAudioBufferUnlocked(g_buffers[b], BUF_SAMPLES);
                LeaveCriticalSection(&g_cs);
                waveOutWrite(g_hWaveOut, &g_headers[b], sizeof(WAVEHDR));
                queuedAny = true;
            }
        }
        if (!queuedAny) Sleep(8);
    }
    return 0;
}

#endif

} // namespace

void mixSamples(short* outBuf, int sampleCount) {
    fillAudioBufferUnlocked(outBuf, sampleCount);
}

void init() {
    std::memset(g_sfx, 0, sizeof(g_sfx));

#if defined(XBOX_BACKEND_UWP)
    if (g_xaudio) return;
    InitializeCriticalSection(&g_cs);
    g_csInit = true;
    if (FAILED(XAudio2Create(&g_xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR))) {
        g_xaudio = nullptr;
        return;
    }
    if (FAILED(g_xaudio->CreateMasteringVoice(&g_masterVoice))) {
        g_xaudio->Release();
        g_xaudio = nullptr;
        return;
    }
    WAVEFORMATEX wfx = {};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = SAMPLE_RATE;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = 2;
    wfx.nAvgBytesPerSec = SAMPLE_RATE * 2;

    if (FAILED(g_xaudio->CreateSourceVoice(&g_sourceVoice, &wfx, 0, XAUDIO2_DEFAULT_FREQ_RATIO, &g_xaCallback))) {
        g_masterVoice->DestroyVoice();
        g_masterVoice = nullptr;
        g_xaudio->Release();
        g_xaudio = nullptr;
        return;
    }
    g_running = true;
    for (int b = 0; b < XA_BUFFERS; ++b) {
        fillAudioBufferUnlocked(g_xaBufs[b], BUF_SAMPLES);
        XAUDIO2_BUFFER xb = {};
        xb.AudioBytes = sizeof(g_xaBufs[b]);
        xb.pAudioData = reinterpret_cast<const BYTE*>(g_xaBufs[b]);
        xb.pContext = reinterpret_cast<void*>(static_cast<intptr_t>(b));
        g_sourceVoice->SubmitSourceBuffer(&xb);
    }
    g_sourceVoice->Start(0);

#elif defined(XBOX_BACKEND_SDL2)
    if (g_sdlAudioDev != 0) return;
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = BUF_SAMPLES;
    want.callback = sdlAudioCallback;
    g_sdlAudioDev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_sdlAudioDev != 0) {
        SDL_PauseAudioDevice(g_sdlAudioDev, 0);
    }

#elif defined(_WIN32)
    if (g_hWaveOut) return;
    InitializeCriticalSection(&g_cs);
    g_csInit = true;

    WAVEFORMATEX wfx;
    std::memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = SAMPLE_RATE;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = 2;
    wfx.nAvgBytesPerSec = SAMPLE_RATE * 2;

    if (waveOutOpen(&g_hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        g_hWaveOut = NULL;
        return;
    }

    for (int b = 0; b < 2; ++b) {
        std::memset(&g_headers[b], 0, sizeof(WAVEHDR));
        fillAudioBufferUnlocked(g_buffers[b], BUF_SAMPLES);
        g_headers[b].lpData = reinterpret_cast<LPSTR>(g_buffers[b]);
        g_headers[b].dwBufferLength = sizeof(g_buffers[b]);
        waveOutPrepareHeader(g_hWaveOut, &g_headers[b], sizeof(WAVEHDR));
        waveOutWrite(g_hWaveOut, &g_headers[b], sizeof(WAVEHDR));
    }

    g_running = true;
    g_thread = CreateThread(NULL, 0, audioThreadProc, NULL, 0, NULL);
#endif
}

void shutdown() {
#if defined(XBOX_BACKEND_UWP)
    g_running = false;
    if (g_sourceVoice) {
        g_sourceVoice->Stop(0);
        g_sourceVoice->FlushSourceBuffers();
        g_sourceVoice->DestroyVoice();
        g_sourceVoice = nullptr;
    }
    if (g_masterVoice) {
        g_masterVoice->DestroyVoice();
        g_masterVoice = nullptr;
    }
    if (g_xaudio) {
        g_xaudio->Release();
        g_xaudio = nullptr;
    }
    if (g_csInit) {
        DeleteCriticalSection(&g_cs);
        g_csInit = false;
    }

#elif defined(XBOX_BACKEND_SDL2)
    if (g_sdlAudioDev != 0) {
        SDL_CloseAudioDevice(g_sdlAudioDev);
        g_sdlAudioDev = 0;
    }

#elif defined(_WIN32)
    g_running = false;
    if (g_thread) {
        WaitForSingleObject(g_thread, 500);
        CloseHandle(g_thread);
        g_thread = NULL;
    }
    if (g_hWaveOut) {
        waveOutReset(g_hWaveOut);
        for (int b = 0; b < 2; ++b) {
            waveOutUnprepareHeader(g_hWaveOut, &g_headers[b], sizeof(WAVEHDR));
        }
        waveOutClose(g_hWaveOut);
        g_hWaveOut = NULL;
    }
    if (g_csInit) {
        DeleteCriticalSection(&g_cs);
        g_csInit = false;
    }
#endif
}

void setTrack(MusicTrack track) {
    g_track = track;
}

void playSfx(SfxKind sfx) {
    if (g_muted) return;

#if defined(XBOX_BACKEND_UWP)
    if (!g_sourceVoice) return;
    EnterCriticalSection(&g_cs);
    enqueueSfxUnlocked(sfx);
    LeaveCriticalSection(&g_cs);

#elif defined(XBOX_BACKEND_SDL2)
    if (g_sdlAudioDev == 0) return;
    SDL_LockAudioDevice(g_sdlAudioDev);
    enqueueSfxUnlocked(sfx);
    SDL_UnlockAudioDevice(g_sdlAudioDev);

#elif defined(_WIN32)
    if (!g_hWaveOut) return;
    EnterCriticalSection(&g_cs);
    enqueueSfxUnlocked(sfx);
    LeaveCriticalSection(&g_cs);
#endif
}

void setMuted(bool muted) {
    g_muted = muted;
}

bool isMuted() {
    return g_muted;
}

} // namespace Audio
