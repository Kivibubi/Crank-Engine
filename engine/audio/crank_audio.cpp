// ============================================================
//  CRANK ENGINE - Ses motoru uygulama
// ============================================================
#include "crank_audio.h"
#include <pthread.h>
#include <mutex>
#include <algorithm>
#include <math.h>

namespace ck {

// ---------------- ALSA dlopen ----------------
typedef struct _snd_pcm snd_pcm_t;
typedef long snd_pcm_sframes_t;
typedef int (*PFN_snd_pcm_open)(snd_pcm_t**, const char*, int, int);
typedef int (*PFN_snd_pcm_set_params)(snd_pcm_t*, int, int, unsigned, unsigned, int, unsigned);
typedef int (*PFN_snd_pcm_prepare)(snd_pcm_t*);
typedef snd_pcm_sframes_t (*PFN_snd_pcm_writei)(snd_pcm_t*, const void*, unsigned long);
typedef int (*PFN_snd_pcm_recover)(snd_pcm_t*, int, int);
typedef int (*PFN_snd_pcm_drain)(snd_pcm_t*);
typedef int (*PFN_snd_pcm_close)(snd_pcm_t*);
typedef int (*PFN_snd_pcm_start)(snd_pcm_t*);
typedef snd_pcm_sframes_t (*PFN_snd_pcm_avail)(snd_pcm_t*);

static struct {
    PFN_snd_pcm_open snd_pcm_open;
    PFN_snd_pcm_set_params snd_pcm_set_params;
    PFN_snd_pcm_prepare snd_pcm_prepare;
    PFN_snd_pcm_writei snd_pcm_writei;
    PFN_snd_pcm_recover snd_pcm_recover;
    PFN_snd_pcm_drain snd_pcm_drain;
    PFN_snd_pcm_close snd_pcm_close;
    PFN_snd_pcm_start snd_pcm_start;
    PFN_snd_pcm_avail snd_pcm_avail;
    bool loaded = false;
} ALSA;

static bool loadALSA() {
    if (ALSA.loaded) return true;
    Lib l;
    const char* names[] = { "libasound.so.2", "libasound.so" };
    if (!libOpen(l, names, 2, "libALSA")) return false;
    ALSA.snd_pcm_open = (PFN_snd_pcm_open)libSym(l, "snd_pcm_open");
    ALSA.snd_pcm_set_params = (PFN_snd_pcm_set_params)libSym(l, "snd_pcm_set_params");
    ALSA.snd_pcm_prepare = (PFN_snd_pcm_prepare)libSym(l, "snd_pcm_prepare");
    ALSA.snd_pcm_writei = (PFN_snd_pcm_writei)libSym(l, "snd_pcm_writei");
    ALSA.snd_pcm_recover = (PFN_snd_pcm_recover)libSym(l, "snd_pcm_recover");
    ALSA.snd_pcm_drain = (PFN_snd_pcm_drain)libSym(l, "snd_pcm_drain");
    ALSA.snd_pcm_close = (PFN_snd_pcm_close)libSym(l, "snd_pcm_close");
    ALSA.snd_pcm_start = (PFN_snd_pcm_start)libSym(l, "snd_pcm_start");
    ALSA.snd_pcm_avail = (PFN_snd_pcm_avail)libSym(l, "snd_pcm_avail");
    ALSA.loaded = ALSA.snd_pcm_open && ALSA.snd_pcm_set_params && ALSA.snd_pcm_writei && ALSA.snd_pcm_close;
    return ALSA.loaded; }

// ---------------- mpg123 dlopen (MP3) ----------------
typedef void* mpg123_handle;
typedef int (*PFN_mpg123_init)();
typedef void (*PFN_mpg123_exit)();
typedef mpg123_handle* (*PFN_mpg123_new)(const char*, int*);
typedef void (*PFN_mpg123_delete)(mpg123_handle*);
typedef int (*PFN_mpg123_open)(mpg123_handle*, const char*);
typedef int (*PFN_mpg123_getformat)(mpg123_handle*, long*, int*, int*);
typedef int (*PFN_mpg123_read)(mpg123_handle*, unsigned char*, size_t, size_t*);
typedef int (*PFN_mpg123_close)(mpg123_handle*);
static struct {
    PFN_mpg123_init mpg123_init; PFN_mpg123_exit mpg123_exit; PFN_mpg123_new mpg123_new;
    PFN_mpg123_delete mpg123_delete; PFN_mpg123_open mpg123_open; PFN_mpg123_getformat mpg123_getformat;
    PFN_mpg123_read mpg123_read; PFN_mpg123_close mpg123_close;
    bool loaded = false;
} MPG;
static bool loadMPG() {
    if (MPG.loaded) return true;
    Lib l;
    const char* names[] = { "libmpg123.so.0", "libmpg123.so" };
    if (!libOpen(l, names, 2, "libmpg123")) return false;
    MPG.mpg123_init = (PFN_mpg123_init)libSym(l, "mpg123_init");
    MPG.mpg123_exit = (PFN_mpg123_exit)libSym(l, "mpg123_exit");
    MPG.mpg123_new = (PFN_mpg123_new)libSym(l, "mpg123_new");
    MPG.mpg123_delete = (PFN_mpg123_delete)libSym(l, "mpg123_delete");
    MPG.mpg123_open = (PFN_mpg123_open)libSym(l, "mpg123_open");
    MPG.mpg123_getformat = (PFN_mpg123_getformat)libSym(l, "mpg123_getformat");
    MPG.mpg123_read = (PFN_mpg123_read)libSym(l, "mpg123_read");
    MPG.mpg123_close = (PFN_mpg123_close)libSym(l, "mpg123_close");
    MPG.loaded = MPG.mpg123_new && MPG.mpg123_open && MPG.mpg123_read;
    return MPG.loaded; }

// ---------------- vorbisfile dlopen (OGG) ----------------
typedef struct OggVorbis_File OggVorbis_File;
typedef int (*PFN_ov_fopen)(const char*, OggVorbis_File*);
typedef int (*PFN_ov_clear)(OggVorbis_File*);
typedef long (*PFN_ov_read)(OggVorbis_File*, char*, int, int, int, int, int*);
typedef const void* (*PFN_ov_info)(OggVorbis_File*, int);
typedef long (*PFN_ov_pcm_total)(OggVorbis_File*, int);
static struct {
    PFN_ov_fopen ov_fopen; PFN_ov_clear ov_clear; PFN_ov_read ov_read;
    PFN_ov_info ov_info; PFN_ov_pcm_total ov_pcm_total;
    bool loaded = false;
} VORB;
static bool loadVorbis() {
    if (VORB.loaded) return true;
    Lib l;
    const char* names[] = { "libvorbisfile.so.3", "libvorbisfile.so", "libvorbisfile.so.6" };
    if (!libOpen(l, names, 3, "libvorbisfile")) return false;
    VORB.ov_fopen = (PFN_ov_fopen)libSym(l, "ov_fopen");
    VORB.ov_clear = (PFN_ov_clear)libSym(l, "ov_clear");
    VORB.ov_read = (PFN_ov_read)libSym(l, "ov_read");
    VORB.ov_info = (PFN_ov_info)libSym(l, "ov_info");
    VORB.ov_pcm_total = (PFN_ov_pcm_total)libSym(l, "ov_pcm_total");
    VORB.loaded = VORB.ov_fopen && VORB.ov_read && VORB.ov_clear;
    return VORB.loaded; }

// OggVorbis_File boyutu calisma aninda gerekli (ov_read imzasi icin struct gerekmez)
// ov_fopen/opaque yeterli; vorbisfile struct'u tamamen kapsullestirilmis degil ama
// biz sadece isaretciyi doldurup fonksiyonlara veriyoruz:
struct OggVorbis_File { void* dummy[64]; };   // yeterince buyuk tampon (yapilar ~60 pointer)

static std::string lastWavFmtErr, lastMp3Err, lastOggErr, lastFFErr;

// ---------------- WAV cozucu (yerlesik) ----------------
static u32 rd32(const u8* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static u16 rd16(const u8* p) { return p[0] | (p[1] << 8); }

static bool decodeWAV(const std::vector<u8>& d, AudioBuffer& out) {
    if (d.size() < 44 || memcmp(d.data(), "RIFF", 4) != 0 || memcmp(d.data() + 8, "WAVE", 4) != 0) return false;
    size_t pos = 12;
    int channels = 0, rate = 0, bits = 0, fmtCode = 0;
    const u8* dataPtr = nullptr; size_t dataLen = 0;
    while (pos + 8 <= d.size()) {
        const char* id = (const char*)&d[pos];
        u32 len = rd32(&d[pos + 4]);
        if (!memcmp(id, "fmt ", 4) && pos + 8 + 16 <= d.size()) {
            const u8* f = &d[pos + 8];
            fmtCode = (int)rd16(f);
            channels = (int)rd16(f + 2);
            rate = (int)rd32(f + 4);
            bits = (int)rd16(f + 14);
            if (fmtCode == 0xFFFE && pos + 8 + 40 <= d.size()) fmtCode = (int)rd16(f + 24); // extensible
        } else if (!memcmp(id, "data", 4)) {
            dataPtr = &d[pos + 8];
            dataLen = len;
            if (pos + 8 + len > d.size()) dataLen = d.size() - pos - 8;
            break; }
        pos += 8 + len + (len & 1); }
    if (!dataPtr || !channels || !rate || !bits) return false;
    if (fmtCode != 1 && fmtCode != 3) { lastWavFmtErr = fmt("desteklenmeyen wav fmt=%d", fmtCode); return false; }
    int bytesPer = bits / 8;
    size_t frames = dataLen / (size_t)(bytesPer * channels);
    out.samples.clear(); out.samples.reserve(frames * 2);
    for (size_t fr = 0; fr < frames; ++fr) {
        float vals[2] = { 0, 0 };
        for (int ch = 0; ch < channels; ++ch) {
            const u8* s = dataPtr + (fr * channels + ch) * bytesPer;
            float v = 0;
            if (fmtCode == 3 && bits == 32) { memcpy(&v, s, 4); }
            else if (bits == 8) { v = ((int)s[0] - 128) / 128.0f; }
            else if (bits == 16) { short sv = (short)rd16(s); v = sv / 32768.0f; }
            else if (bits == 24) { int iv = (int)((u32)s[0] | ((u32)s[1] << 8) | ((u32)s[2] << 16));
                if (iv & 0x800000) iv -= 0x1000000; v = iv / 8388608.0f; }
            else if (bits == 32) { int iv = (int)rd32(s); v = iv / 2147483648.0f; }
            if (ch < 2) vals[ch] = v; }
        if (channels == 1) { out.samples.push_back(vals[0]); out.samples.push_back(vals[0]); }
        else { out.samples.push_back(vals[0]); out.samples.push_back(vals[1]); } }
    out.channels = 2; out.rate = rate;
    return true; }

// ---------------- mpg123 (MP3) cozucu ----------------
static bool decodeMP3(const std::string& path, AudioBuffer& out) {
    if (!loadMPG()) { lastMp3Err = "libmpg123 yok (mp3 destegi icin gerekli)"; return false; }
    MPG.mpg123_init();
    int err = 0;
    mpg123_handle* mh = MPG.mpg123_new(nullptr, &err);
    if (!mh) return false;
    if (MPG.mpg123_open(mh, path.c_str()) != 0) { MPG.mpg123_delete(mh); return false; }
    long rate = 0; int ch = 0, enc = 0;
    if (MPG.mpg123_getformat(mh, &rate, &ch, &enc) != 0) { MPG.mpg123_close(mh); MPG.mpg123_delete(mh); return false; }
    std::vector<u8> raw;
    unsigned char buf[16384];
    size_t done = 0;
    while (MPG.mpg123_read(mh, buf, sizeof(buf), &done) == 0 && done > 0)
        raw.insert(raw.end(), buf, buf + done);
    MPG.mpg123_close(mh); MPG.mpg123_delete(mh);
    if (raw.empty()) return false;
    // s16 -> float (mpg123 varsayilan s16 dondurur)
    size_t frames = raw.size() / 2 / (size_t)ch;
    out.samples.reserve(frames * 2);
    for (size_t fr = 0; fr < frames; ++fr) {
        float vals[2] = { 0, 0 };
        for (int c = 0; c < ch && c < 2; ++c) {
            short sv = (short)(raw[fr * 2 * ch + c * 2] | (raw[fr * 2 * ch + c * 2 + 1] << 8));
            vals[c] = sv / 32768.0f; }
        if (ch == 1) { out.samples.push_back(vals[0]); out.samples.push_back(vals[0]); }
        else { out.samples.push_back(vals[0]); out.samples.push_back(vals[1]); } }
    out.channels = 2; out.rate = (int)rate;
    return true; }

// ---------------- vorbisfile (OGG) cozucu ----------------
static bool decodeOGG(const std::string& path, AudioBuffer& out) {
    if (!loadVorbis()) { lastOggErr = "libvorbisfile yok (ogg destegi icin gerekli)"; return false; }
    OggVorbis_File vf;
    memset(&vf, 0, sizeof(vf));
    if (VORB.ov_fopen(path.c_str(), &vf) != 0) return false;
    // ov_info: channels (offset 20, long) ve rate (offset 24, long) — libvorbisfile vfiinfo yapisi
    struct VorbisInfo { int version; int channels; long rate; };
    const VorbisInfo* vi = (const VorbisInfo*)VORB.ov_info(&vf, -1);
    int ch = vi ? vi->channels : 2;
    long rate = vi ? vi->rate : 44100;
    std::vector<u8> raw;
    char buf[16384];
    int bitstream = 0;
    while (true) {
        long r = VORB.ov_read(&vf, buf, sizeof(buf), 0 /*LE*/, 2 /*s16*/, 1 /*signed*/, &bitstream);
        if (r <= 0) break;
        raw.insert(raw.end(), buf, buf + r); }
    VORB.ov_clear(&vf);
    if (raw.empty()) return false;
    size_t frames = raw.size() / 2 / (size_t)ch;
    out.samples.reserve(frames * 2);
    for (size_t fr = 0; fr < frames; ++fr) {
        float vals[2] = { 0, 0 };
        for (int c = 0; c < ch && c < 2; ++c) {
            short sv = (short)(raw[fr * 2 * ch + c * 2] | (raw[fr * 2 * ch + c * 2 + 1] << 8));
            vals[c] = sv / 32768.0f; }
        if (ch == 1) { out.samples.push_back(vals[0]); out.samples.push_back(vals[0]); }
        else { out.samples.push_back(vals[0]); out.samples.push_back(vals[1]); } }
    out.channels = 2; out.rate = (int)rate;
    return true; }

// ffmpeg fallback (m4a, flac, aiff, bilinmeyen)
static bool decodeFFmpeg(const std::string& path, AudioBuffer& out) {
    std::string tmp = "/tmp/crank_ff_" + fmt("%lld", (long long)monoMs() % 1000000) + ".wav";
    std::string cmd = fmt("ffmpeg -y -loglevel error -i \"%s\" -ac 2 -ar 48000 \"%s\"", path.c_str(), tmp.c_str());
    std::string log;
    int rc = runCapture(cmd, log);
    if (rc != 0 || !fileExists(tmp)) { lastFFErr = fmt("ffmpeg cevirilemedi: %s", log.c_str()); return false; }
    std::vector<u8> d;
    bool ok = readFile(tmp, d) && decodeWAV(d, out);
    removePath(tmp);
    return ok; }

// ---------------- mikser thread ----------------
struct MixerState {
    pthread_t thread;
    pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
    snd_pcm_t* pcm = nullptr;
    bool running = true;
    std::vector<AudioEngine::Voice>* voices = nullptr;
    bool* enabled = nullptr;
    float* masterVol = nullptr;
    int deviceRate = 48000;
};

static void* mixerThread(void* arg) {
    MixerState* st = (MixerState*)arg;
    const int framesPerTick = 480;   // 10ms @48k
    std::vector<float> mix(framesPerTick * 2);
    std::vector<s16> pcm(framesPerTick * 2);
    while (st->running) {
        pthread_mutex_lock(&st->mtx);
        mix.assign(framesPerTick * 2, 0.0f);
        double dt = (double)framesPerTick / st->deviceRate;
        std::vector<AudioEngine::Voice>& vs = *st->voices;
        bool enabled = *st->enabled;
        float mv = *st->masterVol;
        for (auto& v : vs) {
            if (!v.playing || !enabled) continue;
            float vol = v.vol * mv;
            double srcFrames = (double)v.samples.size() / (v.channels > 0 ? v.channels : 2);
            double advance = dt * v.rate;
            for (int fr = 0; fr < framesPerTick; ++fr) {
                if (v.pos >= srcFrames) {
                    if (v.loop) v.pos = fmod(v.pos, srcFrames);
                    else { v.playing = false; break; } }
                int i = (int)v.pos;
                float frac = (float)(v.pos - i);
                for (int ch = 0; ch < 2; ++ch) {
                    float a = (i * 2 + ch) < (int)v.samples.size() ? v.samples[i * 2 + ch] : 0;
                    float b = ((i + 1) * 2 + ch) < (int)v.samples.size() ? v.samples[(i + 1) * 2 + ch] : a;
                    float s = (a + (b - a) * frac) * vol;
                    mix[fr * 2 + ch] += s; }
                v.pos += advance / framesPerTick * 1.0; } }
        // bitenleri sil
        vs.erase(std::remove_if(vs.begin(), vs.end(),
                 [](const AudioEngine::Voice& v) { return !v.playing; }), vs.end());
        pthread_mutex_unlock(&st->mtx);
        // float -> s16
        for (int i = 0; i < framesPerTick * 2; ++i) {
            float s = mix[i];
            if (s > 1) s = 1; if (s < -1) s = -1;
            pcm[i] = (s16)(s * 32767.0f); }
        // ALSA'ya yaz
        snd_pcm_sframes_t r = ALSA.snd_pcm_writei(st->pcm, pcm.data(), framesPerTick);
        if (r < 0) {
            if (ALSA.snd_pcm_recover) ALSA.snd_pcm_recover(st->pcm, (int)r, 1);
            else sleepMs(5); }
        else if (r < framesPerTick) sleepMs(1); }
    return nullptr; }

// ---------------- AudioEngine ----------------

bool AudioEngine::init() {
    shutdown();
    if (!loadALSA()) { lastError = "ALSA kutuphanesi bulunamadi (libasound.so.2)"; logWarn(lastError); return false; }
    MixerState* st = new MixerState();
    // cihaz ac
    int rc = ALSA.snd_pcm_open(&st->pcm, "default", 0 /*PLAYBACK*/, 0);
    if (rc < 0 || !st->pcm) { lastError = fmt("ALSA 'default' acilamadi (%d)", rc); logWarn(lastError); delete st; return false; }
    // S16_LE=2, RW_INTERLEAVED=3, 2ch, 48kHz
    rc = ALSA.snd_pcm_set_params(st->pcm, 2 /*S16_LE*/, 3 /*RW_INTERLEAVED*/, 2, 48000, 1, 200000);
    if (rc < 0) { lastError = fmt("ALSA parametre hatasi (%d)", rc); logWarn(lastError); ALSA.snd_pcm_close(st->pcm); delete st; return false; }
    if (ALSA.snd_pcm_prepare) ALSA.snd_pcm_prepare(st->pcm);
    st->voices = &voices_;
    st->enabled = &enabled_;
    st->masterVol = &masterVol_;
    st->deviceRate = 48000;
    impl_ = st;
    alsaOk_ = true;
    if (pthread_create(&st->thread, nullptr, mixerThread, st) != 0) {
        ALSA.snd_pcm_close(st->pcm); delete st; impl_ = nullptr; alsaOk_ = false;
        lastError = "mikser thread baslatilamadi"; return false; }
    logOk("ses motoru hazir (ALSA 48kHz stereo, yazilim mikseri)");
    return true; }

void AudioEngine::shutdown() {
    if (!impl_) return;
    MixerState* st = (MixerState*)impl_;
    st->running = false;
    pthread_join(st->thread, nullptr);
    if (st->pcm) { if (ALSA.snd_pcm_drain) ALSA.snd_pcm_drain(st->pcm); ALSA.snd_pcm_close(st->pcm); }
    delete st; impl_ = nullptr; alsaOk_ = false; }

void AudioEngine::setEnabled(bool on) {
    enabled_ = on;
    if (!on) { pthread_mutex_lock(&((MixerState*)impl_)->mtx); voices_.clear(); pthread_mutex_unlock(&((MixerState*)impl_)->mtx); } }
void AudioEngine::setMasterVolume(float v) { masterVol_ = v < 0 ? 0 : (v > 1 ? 1 : v); }

AudioBuffer AudioEngine::loadFile(const std::string& path) {
    std::string ext = extOf(path);
    std::vector<u8> d;
    AudioBuffer out;
    if (ext == "wav") {
        if (readFile(path, d) && decodeWAV(d, out)) return out;
        if (decodeFFmpeg(path, out)) return out;
    } else if (ext == "mp3" || ext == "mp2") {
        if (decodeMP3(path, out)) return out;
        if (decodeFFmpeg(path, out)) return out;
    } else if (ext == "ogg") {
        if (decodeOGG(path, out)) return out;
        if (decodeFFmpeg(path, out)) return out;
    } else if (ext == "m4a" || ext == "aac" || ext == "flac" || ext == "aiff" || ext == "wma" || ext == "opus") {
        // codec cozucu olmadigindan import/derleme asamasinda ffmpeg ile wav'e cevrilir
        if (decodeFFmpeg(path, out)) return out;
        lastError = fmt("%s icin sistemde ffmpeg yok; wav/mp3/ogg kullanin veya ffmpeg kurun", ext.c_str());
        logWarn(lastError);
    } else {
        if (decodeFFmpeg(path, out)) return out;
        lastError = fmt("bilinmeyen ses bicimi: .%s", ext.c_str()); }
    return AudioBuffer(); }

AudioBuffer AudioEngine::loadMemory(const u8* data, size_t n, const std::string& hintExt) {
    AudioBuffer out;
    std::vector<u8> d(data, data + n);
    if (hintExt == "wav" || (!hintExt.empty() && hintExt != "mp3" && hintExt != "ogg")) {
        if (decodeWAV(d, out)) return out; }
    if (decodeWAV(d, out)) return out;
    return AudioBuffer(); }

int AudioEngine::play(const AudioBuffer& buf, float vol, bool loop) {
    if (!buf.valid() || !impl_ || !enabled_) return -1;
    MixerState* st = (MixerState*)impl_;
    pthread_mutex_lock(&st->mtx);
    Voice v;
    v.id = allocVoiceId(); v.samples = buf.samples; v.channels = buf.channels; v.rate = buf.rate;
    v.vol = vol; v.loop = loop; v.isMusic = false;
    voices_.push_back(v);
    pthread_mutex_unlock(&st->mtx);
    return v.id; }
void AudioEngine::stop(int voice) {
    if (!impl_) return;
    MixerState* st = (MixerState*)impl_;
    pthread_mutex_lock(&st->mtx);
    for (auto& v : voices_) if (v.id == voice) v.playing = false;
    pthread_mutex_unlock(&st->mtx); }
void AudioEngine::stopAll() {
    if (!impl_) return;
    MixerState* st = (MixerState*)impl_;
    pthread_mutex_lock(&st->mtx);
    voices_.clear();
    pthread_mutex_unlock(&st->mtx); }
int AudioEngine::voicesActive() const { return (int)voices_.size(); }

int AudioEngine::playMusic(const AudioBuffer& buf, bool loop) {
    if (!buf.valid() || !impl_) return -1;
    stopMusic();
    MixerState* st = (MixerState*)impl_;
    pthread_mutex_lock(&st->mtx);
    Voice v;
    v.id = allocVoiceId(); v.samples = buf.samples; v.channels = buf.channels; v.rate = buf.rate;
    v.vol = 0.8f; v.loop = loop; v.isMusic = true;
    voices_.push_back(v);
    pthread_mutex_unlock(&st->mtx);
    return v.id; }
void AudioEngine::stopMusic() {
    if (!impl_) return;
    MixerState* st = (MixerState*)impl_;
    pthread_mutex_lock(&st->mtx);
    for (auto& v : voices_) if (v.isMusic) v.playing = false;
    pthread_mutex_unlock(&st->mtx); }
bool AudioEngine::musicPlaying() const {
    for (auto& v : voices_) if (v.isMusic && v.playing) return true;
    return false; }

void AudioEngine::setClickBuffer(int which, const AudioBuffer& buf) {
    if (which >= 0 && which < 2) clickBuf_[which] = buf; }
void AudioEngine::playClick(int which) {
    if (!enabled_ || !impl_) return;
    if (which >= 0 && which < 2 && clickBuf_[which].valid()) play(clickBuf_[which], 0.9f, false); }

} // namespace ck
