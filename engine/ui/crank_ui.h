// ============================================================
//  CRANK ENGINE - CVGUI (libcrank_ui.so)
//  GoldSrc VGUI tarzi anlik mod GUI toolkit:
//  bevel paneller, klik sesli butonlar, ikonlar, kod editoru,
//  piksel (resim) editoru, ses editoru (dalga formu)
// ============================================================
#pragma once
#include "crank_core.h"
#include "crank_render.h"
#include "crank_audio.h"
#include "crank_editor.h"

namespace ck {

// ---- GoldSrc stil paleti ----
namespace skin {
    const Color PanelBg    = Color::fromHex(0x3E4637);
    const Color PanelLight = Color::fromHex(0x4C5844);
    const Color PanelDark  = Color::fromHex(0x2A3025);
    const Color BevelLight = Color::fromHex(0x6E7C5E);
    const Color BevelDark  = Color::fromHex(0x20251B);
    const Color BtnFace    = Color::fromHex(0x58654E);
    const Color BtnHover   = Color::fromHex(0x6B7A58);
    const Color BtnPress   = Color::fromHex(0x40492F);
    const Color Accent     = Color::fromHex(0xFFB000);   // HL turuncu-sari
    const Color Text       = Color::fromHex(0xE8E4D8);
    const Color TextDim    = Color::fromHex(0x9AA08C);
    const Color ConsoleBg  = Color::fromHex(0x1E2418);
    const Color Selection  = Color::fromHex(0x2F5F8F);
    const Color ErrorRed   = Color::fromHex(0xE05038);
    const Color OkGreen    = Color::fromHex(0x60C060);
    const Color WarnYellow = Color::fromHex(0xE0C040);
}

// ---- kod editoru (hata vurgulamali) ----
struct CodeDiag { int line; std::string msg; bool isErr; };

class CodeEditor {
public:
    void setText(const std::string& s);
    std::string getText() const;
    void setFileLabel(const std::string& f) { fileLabel = f; }
    void setLang(const std::string& l) { lang = l; }
    void setErrors(const std::vector<Diag>& diags);   // editor diag -> satir isaretleri
    void clearErrors() { errors.clear(); }
    bool hasErrors() const { return !errors.empty(); }
    std::string firstError() const { return errors.empty() ? "" : errors[0].msg; }
    bool isDirty() const { return dirty; }
    void markSaved() { dirty = false; }
    // cizim + girdi; donus: degisiklik oldu mu
    bool draw(Renderer& r, class Gui& gui, const Rect& area, WinInput& in, double dt);
    void focus() { focused = true; }
    void unfocus() { focused = false; }
private:
    std::vector<std::string> lines;
    std::vector<CodeDiag> errors;
    std::string fileLabel, lang = "cpp";
    int curLine = 0, curCol = 0;
    int scrollY = 0, scrollX = 0;
    bool dirty = false, focused = false;
    double blink = 0;
    void insertText(const std::string& t);
    void backspace();
    void newline();
    int drawLineColored(Renderer& r, float x, float y, const std::string& s, const Color& base);
};

// ---- piksel (resim) editoru ----
class PixelEditor {
public:
    enum Tool { T_PEN, T_ERASER, T_FILL, T_PICKER, T_RECT, T_LINE };
    void newCanvas(int w, int h, const Color& bg = Color(0, 0, 0, 0));
    bool loadPNG(const u8* data, size_t n);
    bool savePNG(const std::string& path) const;
    void draw(Renderer& r, Gui& gui, const Rect& area, WinInput& in);
    // ozellikler
    int width() const { return W; }
    int height() const { return H; }
    bool isEmpty() const { return W == 0; }
    Tool tool = T_PEN;
    Color brushColor = Color::fromHex(0xFFB000);
    std::string info;
private:
    int W = 0, H = 0;
    std::vector<Color> px;
    std::vector<Color> undo;
    bool drawing = false;
    int lastX = -1, lastY = -1;
    int rectX0 = 0, rectY0 = 0, rectX1 = 0, rectY1 = 0;
    Color pickColor(int x, int y) const;
    void setPixel(int x, int y, const Color& c);
    void floodFill(int x, int y, const Color& c);
    void pushUndo();
    void doUndo();
    const Color* palette() const;
};

// ---- ses editoru ----
class SoundEditor {
public:
    bool loadFile(const std::string& path, AudioEngine* ae);
    void play(AudioEngine* ae);
    void stop(AudioEngine* ae);
    // islemler
    void applyGain(float factor);
    void applyFade(bool out);
    void trimToSelection();
    void saveWav(const std::string& path) const;
    void draw(Renderer& r, Gui& gui, const Rect& area, WinInput& in);
    // durum
    AudioBuffer buf;
    std::string fileName;
    double selStart = 0, selEnd = 0;    // saniye
    std::string info;
    bool valid() const { return buf.valid(); }
    double duration() const { return buf.duration(); }
private:
    int voice = -1;
    double playhead = -1;
};

// ---- Gui (CVGUI core) ----
class Gui {
public:
    bool init(Renderer* r, AudioEngine* a);   // fontlar libcrank_res'tan
    void newFrame(const WinInput& in, int screenW, int screenH);
    void beginModal();   // bu kareden itibaren sol tik girdisini alt katmanlara kapla
    void endModal();     // kilidi ac (girdiyi geri ver)
    void endFrame(Renderer& r);
    // combo acilir listeleri: cizim kare sonunda EN USTE ertelenir
    // (eskiden widget sirasinda cizildigi icin sonraki widget'lar listenin ustune biniyordu)
    void drawComboPopups();

    // ---- pencere ----
    void beginWindow(const std::string& title, Rect& bounds, bool* open = nullptr);
    void endWindow();
    Rect contentArea() const { return content_; }   // aktif pencere icerik alani
    void setNextWindowPos(int x, int y) { nextWinPos_ = IVec2(x, y); }

    // ---- parcalar ----
    // enabled=false: buton gri cizilir, tik alamaz (orn. "Continue" projesizken)
    bool  button(const std::string& label, const Rect& r, bool enabled = true);
    // widget girdisi acik mi? (pencere yoksa: fare pencere uzerinde degilse;
    // pencere icindeyse: bu pencere fareyi ele geciren en ust pencereyse)
    bool  widgetInput() const;
    bool  iconButton(const std::string& iconName, const Rect& r, const char* tip = nullptr);
    bool  checkbox(const std::string& label, const Rect& r, bool* v);
    bool  slider(const Rect& r, float* v, float mn, float mx);
    bool  textfield(const Rect& r, std::string* v, bool multiline = false);
    bool  combo(const Rect& r, const std::vector<std::string>& items, int* sel, bool* openState);
    bool  listbox(const Rect& r, const std::vector<std::string>& items, int* sel, int* scroll = nullptr);
    bool  tabbar(const Rect& r, const std::vector<std::string>& tabs, int* sel);
    bool  tabbarDrag(const Rect& r, std::vector<std::string>& tabs, int* sel, int fixedFirst = 0);  // surukle-sirala
    // tik-gecirme korumasi: fare bir Gui penceresinin ustinde mi? (son kare dikdortgenleri)
    bool  windowUnderMouse() const;
    // bu pencere (bounds) fareyi ele geciren EN USTTEKI pencere mi? widget girdisi icin
    bool  windowOwnsMouse(const Rect& bounds) const;
    void  label(const Rect& r, const std::string& text, const Color& c = skin::Text,
                int align = CK_ALIGN_LEFT, const std::string& font = CK_FONT_UI);
    void  separator(const Rect& r);
    void  progressBar(const Rect& r, float frac, const Color& c = skin::Accent);

    // ---- ikonlar ----
    RTexture iconTex(const std::string& name);          // "ui/add" gibi kisa ad
    void drawIcon(const std::string& name, float x, float y, int size = 16);
    std::vector<std::string> iconShortNames() const;

    // ---- ses ----
    void playClick(int which = 0);   // 0 klik 1 birakma (tercihe bagli)
    void setClickSounds(bool on) { clickSounds_ = on; }

    // ---- durum sorgulari ----
    bool mouseIn(const Rect& r) const;
    Vec2 mousePos() const { return mouse_; }
    bool mouseDown(int b = WMB_LEFT) const { return md_[b]; }
    bool mousePressed(int b = WMB_LEFT) const { return mp_[b]; }
    bool mouseReleased(int b = WMB_LEFT) const { return mr_[b]; }
    bool keyPressed(int k) const { return kp_[k]; }
    bool keyDown(int k) const { return kd_[k]; }
    const std::string& typedText() const { return typed_; }
    bool wantKeyboard() const { return keyboardFocus_ != 0; }
    Rect screenRect() const { return Rect(0, 0, screenW_, screenH_); }
    Renderer* renderer() { return r_; }

private:
    Renderer* r_ = nullptr;
    AudioEngine* a_ = nullptr;
    WinInput last_;
    Vec2 mouse_;
    bool md_[WMB_BTN_COUNT] = { false }, mp_[WMB_BTN_COUNT] = { false }, mr_[WMB_BTN_COUNT] = { false };
    bool kd_[CK_KEY_COUNT] = { false }, kp_[CK_KEY_COUNT] = { false };
    std::string typed_;
    int screenW_ = 1280, screenH_ = 720;
    unsigned hotId_ = 0, activeId_ = 0, keyboardFocus_ = 0;
    unsigned dragWinHash_ = 0;      // suruklenen pencere (kareler arasi kalicilik)
    Vec2 dragGrab_;
    // modal kilit: menu/diyalog acikken alttaki widget'lar fare girdisi gormez
    bool modal_ = false;
    bool savedMp_ = false, savedMd_ = false, savedMr_ = false;
    bool winInputOK_ = true;        // aktif pencere fareyi ele geciriyor mu (widget girdisi)
    unsigned lastClickMs_ = 0;
    bool clickSounds_ = true;
    // pencere yigini
    struct WinState { std::string title; Rect* bounds; Rect content; bool* open; int z; bool dragging = false; Vec2 grabOff; };
    std::vector<WinState> winStack_;
    int winZ_ = 1;
    // tik-gecirme korumasi: son karenin pencere dikdortgenleri (cizim sirasi = z)
    std::vector<Rect> curWinRects_, prevWinRects_;
    int prevTopHit_ = -1;           // fareyi ele geciren en ust pencerenin indeksi (-1 yok)
    bool edgesHeld_ = false;        // pencere icin kenarlar bastirildi mi
    bool savedMpL_ = false, savedMrL_ = false, savedMdL_ = false;
    // sekme surukleme
    int dragTabIdx_ = -1;
    unsigned dragTabBarId_ = 0;
    Rect content_;
    IVec2 nextWinPos_ = IVec2(-1, -1);
    // ---- combo acilir listeleri ----
    struct ComboPopup { Rect box; Rect list; std::vector<std::string> items; int* sel; bool* open; bool winOK; int ownerDepth; };
    std::vector<ComboPopup> comboPopups_;   // bu karede acik listeler (kare sonunda cizilir)
    std::vector<Rect> comboBoxes_;          // bu karedeki tum combo kutulari
    std::vector<Rect> prevComboBoxes_;      // onceki karenin kutulari (baska combo'ya tik: direkt gecis)
    Rect prevPopupList_ = Rect(0, 0, -1, -1);   // onceki karenin acik liste alani
    Rect prevPopupBox_ = Rect(0, 0, -1, -1);
    bool listClick_ = false;     // fare acik listenin ustine basti (tik SADECE listeye gider)
    bool popupDismiss_ = false;  // liste disina basildi: tik yutulur, liste kapanir
    // textfield durumu
    std::string* tfBuf_ = nullptr;
    int tfCursor_ = 0;
    // combo acik durumu
    unsigned comboOpenId_ = 0;
    double blink_ = 0;
    std::map<std::string, RTexture> icons_;
    bool initFonts();
    friend struct GuiInternals;
};

} // namespace ck
