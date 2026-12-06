// ============================================================
//  CRANK ENGINE - Ses motoru
//  ALSA (dlopen) + yazilim mikseri (ayri thread, 10ms kare)
//  Cozuciler: WAV (yerlesik), MP3 (libmpg123), OGG (libvorbisfile)
//  m4a/flac/aiff: import asamasinda ffmpeg ile cevrilir (editor)
//  Sesler tercihler ile tamamen kapatilabilir.
// ============================================================
#pragma once
#include "crank_core.h"

namespace ck {

struct AudioBuffer {
    std::vector<float> samples;   // interleave (sol, sag, ...)
    int channels = 2;
    int rate = 48000;
    double duration() const { return rate > 0 ? (double)samples.size() / channels / rate : 0; }
    bool valid() const { return !samples.empty(); }
};

class AudioEngine {
public:
    struct Voice {
        int id = 0;
        std::vector<float> samples; int channels = 2, rate = 48000;
        double pos = 0;      // frame (float)
        float vol = 1;
        bool loop = false, playing = true, isMusic = false;
    };
    bool init();                       // ALSA ac, mikser thread baslat
    void shutdown();
    bool ok() const { return alsaOk_; }

    // tercihler
    void setEnabled(bool on);          // sesler acik/kapali (opsiyonel kapatma!)
    bool enabled() const { return enabled_; }
    void setMasterVolume(float v);     // 0..1
    float masterVolume() const { return masterVol_; }

    // yukleme (wav/mp3/ogg; bilinmeyen formatlari ffmpeg ile dener)
    AudioBuffer loadFile(const std::string& path);
    AudioBuffer loadMemory(const u8* data, size_t n, const std::string& hintExt = "");

    // calma
    int play(const AudioBuffer& buf, float vol = 1.0f, bool loop = false);   // voice id (-1 hata)
    void stop(int voice);
    void stopAll();
    int voicesActive() const;

    // muzik (ayri voice slotu, loop)
    int playMusic(const AudioBuffer& buf, bool loop = true);
    void stopMusic();
    bool musicPlaying() const;

    // UI klik sesleri (motor kaynaklarindan)
    void setClickBuffer(int which, const AudioBuffer& buf);   // 0=click, 1=release
    void playClick(int which = 0);

    std::string lastError;

private:
    bool enabled_ = true;
    float masterVol_ = 0.8f;
    bool alsaOk_ = false;
    void* impl_ = nullptr;          // (thread + state)
    std::vector<Voice> voices_;     // impl_ gunceller
    AudioBuffer clickBuf_[2];
    int nextVoice_ = 1;
    AudioBuffer lastBuf_;           // play için kopya tutmayi kolaylastirmak icin
public:
    // mixer thread kullanimi icin dahili erisim
    std::vector<Voice>* voices() { return &voices_; }
    int allocVoiceId() { return nextVoice_++; }
};

} // namespace ck
