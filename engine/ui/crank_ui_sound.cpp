// ============================================================
//  CRANK ENGINE - Ses editoru widget (dalga formu)
//  yukle, dinle, secim, kazanc, fade, kirp, wav kaydet
// ============================================================
#include "crank_ui.h"

namespace ck {

bool SoundEditor::loadFile(const std::string& path, AudioEngine* ae) {
    if (!ae) return false;
    buf = ae->loadFile(path);
    if (!buf.valid()) { info = "yuklenemedi: " + path; return false; }
    fileName = path;
    selStart = 0; selEnd = 0;
    info = fmt("%.2f sn, %d Hz", buf.duration(), buf.rate);
    return true; }

void SoundEditor::play(AudioEngine* ae) {
    if (!ae || !buf.valid()) return;
    stop(ae);
    // secim varsa secimi cal
    AudioBuffer b = buf;
    if (selEnd > selStart && selEnd > 0) {
        int i0 = (int)(selStart * buf.rate) * buf.channels;
        int i1 = (int)(selEnd * buf.rate) * buf.channels;
        i1 = std::min(i1, (int)b.samples.size());
        if (i1 > i0) b.samples = std::vector<float>(buf.samples.begin() + i0, buf.samples.begin() + i1); }
    voice = ae->play(b, 1.0f, false);
    playhead = selEnd > selStart ? selStart : 0; }

void SoundEditor::stop(AudioEngine* ae) {
    if (ae && voice >= 0) ae->stop(voice);
    voice = -1; playhead = -1; }

void SoundEditor::applyGain(float factor) {
    if (!buf.valid()) return;
    for (auto& s : buf.samples) {
        s *= factor;
        if (s > 1) s = 1; if (s < -1) s = -1; }
    info = fmt("kazanc x%.2f uygulandi", factor); }

void SoundEditor::applyFade(bool out) {
    if (!buf.valid()) return;
    int n = (int)buf.samples.size();
    int fadeLen = std::min(n, (int)(buf.rate * buf.channels * 0.5));  // 0.5 sn
    for (int i = 0; i < fadeLen; ++i) {
        float f = out ? (float)(fadeLen - i) / fadeLen : (float)i / fadeLen;
        buf.samples[out ? n - fadeLen + i : i] *= f; }
    info = out ? "fade out uygulandi" : "fade in uygulandi"; }

void SoundEditor::trimToSelection() {
    if (!buf.valid() || selEnd <= selStart) { info = "secim yok"; return; }
    int i0 = (int)(selStart * buf.rate) * buf.channels;
    int i1 = (int)(selEnd * buf.rate) * buf.channels;
    i0 = std::max(0, std::min(i0, (int)buf.samples.size()));
    i1 = std::max(i0, std::min(i1, (int)buf.samples.size()));
    buf.samples = std::vector<float>(buf.samples.begin() + i0, buf.samples.begin() + i1);
    selStart = selEnd = 0;
    info = fmt("kirpildi: %.2f sn", buf.duration()); }

void SoundEditor::saveWav(const std::string& path) const {
    if (!buf.valid()) return;
    // 16-bit PCM wav yaz
    std::vector<u8> out;
    int n = (int)buf.samples.size();
    int byteRate = buf.rate * 2 * 2;
    auto put = [&out](u32 v, int nb) { for (int i = 0; i < nb; ++i) out.push_back((v >> (8 * i)) & 0xFF); };
    put(0x46464952, 4);                                  // RIFF
    put(36 + n * 2, 4);
    put(0x45564157, 4);                                  // WAVE
    put(0x20746D66, 4);                                  // fmt
    put(16, 4); put(1, 2); put(2, 2);
    put((u32)buf.rate, 4); put((u32)byteRate, 4);
    put(4, 2); put(16, 2);
    put(0x61746164, 4);                                  // data
    put((u32)(n * 2), 4);
    for (int i = 0; i < n; ++i) {
        float s = buf.samples[i];
        if (s > 1) s = 1; if (s < -1) s = -1;
        short v = (short)(s * 32767.0f);
        out.push_back(v & 0xFF); out.push_back((v >> 8) & 0xFF); }
    writeFile(path, out.data(), out.size());
    (void)0; }

void SoundEditor::draw(Renderer& r, Gui& gui, const Rect& area, WinInput& in) {
    r.drawRect2D((float)area.x, (float)area.y, (float)area.w, (float)area.h, skin::ConsoleBg);
    r.drawRectOutline2D((float)area.x, (float)area.y, (float)area.w, (float)area.h, skin::BevelDark, 1);
    if (!buf.valid()) {
        r.drawTextShadow(CK_FONT_UI, (float)(area.x + 10), (float)(area.y + 10),
                         "Ses yukleyin: Ses Ac... butonunu kullanin (wav/mp3/ogg/m4a)", skin::TextDim);
        return; }
    int waveH = area.h - 60;
    float midY = (float)(area.y + waveH / 2);
    // orta cizgi
    r.drawLine2D((float)area.x, midY, (float)(area.x + area.w), midY, Color::fromHex(0x3A4430));
    // dalga formu (sutun basina min/max)
    int nCols = area.w - 8;
    const std::vector<float>& S = buf.samples;
    int ch = buf.channels > 0 ? buf.channels : 2;
    int frames = (int)S.size() / ch;
    float amp = (waveH / 2 - 4);
    for (int c = 0; c < nCols; ++c) {
        int f0 = frames * c / nCols, f1 = frames * (c + 1) / nCols;
        float mn = 0, mx = 0;
        for (int f = f0; f < f1; ++f) {
            float v = S[f * ch];
            if (v < mn) mn = v;
            if (v > mx) mx = v; }
        float x = (float)(area.x + 4 + c);
        Color wc = skin::OkGreen;
        r.drawLine2D(x, midY - mx * amp, x, midY - mn * amp, wc); }
    // secim
    if (selEnd > selStart) {
        double dur = buf.duration();
        int x0 = area.x + (int)(selStart / dur * (area.w - 8));
        int x1 = area.x + (int)(selEnd / dur * (area.w - 8));
        r.drawRect2D((float)x0, (float)area.y, (float)(x1 - x0), (float)waveH, Color::fromHex(0x2F5F8F, 0.35f));
        r.drawRectOutline2D((float)x0, (float)area.y, (float)(x1 - x0), (float)waveH, skin::Selection, 1); }
    // fare ile secim
    if (gui.mouseIn(area) && gui.mousePressed(WMB_LEFT)) {
        double dur = buf.duration();
        double t = (gui.mousePos().x - area.x) / (area.w - 8.0) * dur;
        selStart = std::max(0.0, t); selEnd = selStart; }
    if (gui.mouseDown(WMB_LEFT) && gui.mouseIn(area)) {
        double dur = buf.duration();
        selEnd = std::max(0.0, std::min(dur, (gui.mousePos().x - area.x) / (area.w - 8.0) * dur)); }
    // alt bilgi
    Rect infoRect(area.x + 6, area.y + area.h - 18, area.w - 12, 16);
    r.drawText2D(CK_FONT_SMALL, (float)infoRect.x, (float)(infoRect.y + 2),
                 fmt("%s  |  %.2f sn  |  secim: %.2f - %.2f  |  %s", fileNameOf(fileName).c_str(),
                     buf.duration(), selStart, selEnd, info.c_str()), skin::TextDim); }

} // namespace ck
