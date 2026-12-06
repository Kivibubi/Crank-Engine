// ============================================================
//  CRANK ENGINE - CVGUI core uygulama
// ============================================================
#include "crank_ui.h"
#include <set>
#include "../res/crank_res.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "../../vendor/stb_image.h"

namespace ck {

static unsigned uiHash(const std::string& s) {
    unsigned h = 2166136261u;
    for (char c : s) { h ^= (unsigned char)c; h *= 16777619u; }
    return h ? h : 1; }

bool Gui::init(Renderer* r, AudioEngine* a) {
    r_ = r; a_ = a;
    if (!r_->loadEmbeddedFonts()) { logErr(tr("fonts could not be loaded (libcrank_res)")); return false; }
    if (a_) {
        // UI klik sesleri (kullanici zip'inden, .so icinde)
        ResItem it;
        if (resFind("audio/buttonclick.wav", it)) {
            AudioBuffer b = a->loadMemory(it.data, it.len, "wav");
            if (b.valid()) a->setClickBuffer(0, b); }
        if (resFind("audio/buttonclickrelease.wav", it)) {
            AudioBuffer b = a->loadMemory(it.data, it.len, "wav");
            if (b.valid()) a->setClickBuffer(1, b); } }
    logDev(fmt("CVGUI hazir (%d gomulu kaynak)", resCount()));
    return true; }

bool Gui::initFonts() {
    ResItem metrics;
    if (!resFind("fonts/crank_fonts.json", metrics)) return false;
    std::string mj((const char*)metrics.data, metrics.len);
    JVal root; std::string err;
    if (!jsonParse(mj, root, &err)) { logErr(fmt(tr("font metrics error: %s"), err.c_str())); return false; }
    const JVal* fonts = root.find("fonts");
    if (!fonts) return false;
    int okCount = 0;
    for (auto& kv : fonts->obj) {
        std::string name = kv.first;
        ResItem png;
        if (!resFind("fonts/" + name + ".png", png)) continue;
        std::string mstr = jsonDump(kv.second, false);
        if (r_->fontAddPNG(name, png.data, png.len, mstr)) okCount++; }
    return okCount > 0; }

void Gui::newFrame(const WinInput& in, int screenW, int screenH) {
    screenW_ = screenW; screenH_ = screenH;
    mouse_ = in.mouse;
    for (int i = 0; i < WMB_BTN_COUNT; ++i) {
        md_[i] = in.mouseDown[i]; mp_[i] = in.mousePressed[i]; mr_[i] = in.mouseReleased[i]; }
    for (int i = 0; i < CK_KEY_COUNT; ++i) { kd_[i] = in.down[i]; kp_[i] = in.pressed[i]; }
    typed_.assign(in.text, (size_t)in.textLen);
    last_ = in;                     // listbox tekerlegi icin son girdi sakla
    activeId_ = 0;                  // her karede sifirla (takilma olmasin)
    modal_ = false;                 // modal kilit her karede sifirlanir
    winZ_ = 1;
    blink_ += 1.0 / 60.0;
    // tik-gecirme korumasi: onceki karenin pencere yerleri; fare bir pencerenin
    // ustindeyse kenarlar (bas/birak) pencere cizilene kadar bastirilir
    prevWinRects_ = curWinRects_;
    curWinRects_.clear();
    prevTopHit_ = -1;
    for (size_t i = 0; i < prevWinRects_.size(); ++i)
        if (prevWinRects_[i].contains((int)mouse_.x, (int)mouse_.y)) prevTopHit_ = (int)i;
    dragTabIdx_ = -1;
    // NOT: sol tik girdisi burada SİLMEZ. Eskiden fare bir pencerenin ustindeyken
    // mp/md/mr tamamen yok ediliyordu; beginWindow kendi penceresi icin geri
    // getirmedigi icin pencere ici butonlar, liste tiklari ve BASLIK CUBUGUNDAN
    // SURUKLEME hep ölüyordu. Girdi kisitlamasi artik widgetInput()/windowOwnsMouse
    // ile widget bazinda yapilir (widget'lar tiklamayi yalniz en ust pencere alir).
    // dengesiz begin/endWindow'a karsi kare basi yigin temizligi:
    winStack_.clear();
    edgesHeld_ = false;
    winInputOK_ = (prevTopHit_ < 0);   // pencere yok: widget'lar serbest
    // ---- acik combo listesi (onceki kare): tik yutma ----
    // listeye basildiysa tik SADECE listeye gider; liste disina (combo kutulari haric)
    // basildiysa tik yutulur ve liste kapanir - alttaki widget'lara sizmaz
    listClick_ = false; popupDismiss_ = false;
    if (prevPopupList_.w > 0) {
        bool inList = prevPopupList_.contains((int)mouse_.x, (int)mouse_.y);
        bool inBox = prevPopupBox_.contains((int)mouse_.x, (int)mouse_.y);
        bool onBox = false;
        for (size_t i = 0; i < prevComboBoxes_.size(); ++i)
            if (prevComboBoxes_[i].contains((int)mouse_.x, (int)mouse_.y)) { onBox = true; break; }
        if (mp_[0] && inList) { listClick_ = true; mp_[0] = false; md_[0] = false; }
        else if ((mp_[0] || md_[0] || mr_[0]) && !inList && !inBox && !onBox) {
            popupDismiss_ = true; mp_[0] = md_[0] = mr_[0] = false; } }
    comboPopups_.clear();
    comboBoxes_.clear(); }

bool Gui::widgetInput() const {
    return winStack_.empty() ? (prevTopHit_ < 0) : winInputOK_; }

bool Gui::windowUnderMouse() const { return prevTopHit_ >= 0; }

bool Gui::windowOwnsMouse(const Rect& bounds) const {
    if (dragWinHash_ != 0) return true;   // surukleme: kim tutuyorsa o alir
    // fare bu pencerenin disinda ise kesin hayir
    if (!bounds.contains((int)mouse_.x, (int)mouse_.y)) return false;
    // z kontrolu: prevWinRects_ cizim sirasindadir (son eklenen = en ust).
    // Bu pencereyi pozisyonundan bul; ondan sonra cizilen (daha ust) bir pencere
    // fareyi kapsiyorsa bu pencere almaz.
    int myIdx = -1;
    for (size_t i = 0; i < prevWinRects_.size(); ++i)
        if (prevWinRects_[i].x == bounds.x && prevWinRects_[i].y == bounds.y) { myIdx = (int)i; break; }
    if (myIdx < 0) return true;   // pencere onceki karede yoktu (yeni acildi): ustte kimse yok, serbest
    for (size_t i = myIdx + 1; i < prevWinRects_.size(); ++i)
        if (prevWinRects_[i].contains((int)mouse_.x, (int)mouse_.y)) return false;
    return true; }

void Gui::endFrame(Renderer& r) {
    // combo dropdown en uste cizilir (aktifse)
    // (basitlik icin ayni pencere icinde cizildi)
}

bool Gui::mouseIn(const Rect& r) const { return r.contains((int)mouse_.x, (int)mouse_.y); }

void Gui::beginModal() {
    if (modal_) return;
    modal_ = true;
    savedMp_ = mp_[WMB_LEFT]; savedMd_ = md_[WMB_LEFT]; savedMr_ = mr_[WMB_LEFT];
    mp_[WMB_LEFT] = md_[WMB_LEFT] = mr_[WMB_LEFT] = false; }

void Gui::endModal() {
    if (!modal_) return;
    modal_ = false;
    mp_[WMB_LEFT] = savedMp_; md_[WMB_LEFT] = savedMd_; mr_[WMB_LEFT] = savedMr_; }

void Gui::playClick(int which) {
    if (clickSounds_ && a_) a_->playClick(which); }

// ---------------- ikonlar ----------------
RTexture Gui::iconTex(const std::string& shortName) {
    auto it = icons_.find(shortName);
    if (it != icons_.end()) return it->second;
    ResItem item;
    std::string path = "icons/" + shortName + ".png";
    RTexture t;
    if (resFind(path, item)) {
        if (startsWith(shortName, "logos/")) {
            t = r_->textureLoadPNG(item.data, item.len);   // logolar gercek renkli
        } else {
            // kullanici simgeleri koyu; VGUI panelinde acik siluet olarak boyanir
            int w = 0, h = 0, comp = 0;
            stbi_uc* img = stbi_load_from_memory(item.data, (int)item.len, &w, &h, &comp, 4);
            if (img) {
                for (int i = 0; i < w * h * 4; i += 4)
                    if (img[i+3] > 8) { img[i] = 226; img[i+1] = 222; img[i+2] = 208; }
                t = r_->textureCreateRGBA(w, h, img);
                stbi_image_free(img); } } }
    if (!t.valid) { // log yalniz bir kez
        static std::set<std::string> warned;
        if (!warned.count(shortName)) { logWarn(fmt(tr("icon not found: %s"), path.c_str())); warned.insert(shortName); } }
    icons_[shortName] = t;
    return t; }

void Gui::drawIcon(const std::string& name, float x, float y, int size) {
    RTexture t = iconTex(name);
    if (!t.valid) return;
    // kareye sigdir
    float s = (float)size;
    float w = (t.w >= t.h) ? s : s * t.w / (float)t.h;
    float h = (t.h >= t.w) ? s : s * t.h / (float)t.w;
    r_->drawSprite2D(t, x + (s - w) / 2, y + (s - h) / 2, w, h); }

std::vector<std::string> Gui::iconShortNames() const {
    std::vector<std::string> out;
    for (auto& n : resIconNames()) out.push_back(resIconShort(n));
    return out; }

// ---------------- pencere ----------------
void Gui::beginWindow(const std::string& title, Rect& bounds, bool* open) {
    WinState ws;
    ws.title = title;
    ws.bounds = &bounds;
    ws.open = open;
    ws.z = winZ_++;
    winStack_.push_back(ws);
    curWinRects_.push_back(bounds);
    Rect& b = bounds;
    unsigned id = uiHash(title);
    // girdi izolasyonu: fare baska bir pencerenin (en ustteki) altindaysa bu
    // pencerenin widget'lari tiklama kenarlarini GORMEZ (arka buton tiklanmaz)
    edgesHeld_ = false;
    bool owns = windowOwnsMouse(b);   // fareyi ele geciren en ust pencere bu mu?
    winInputOK_ = owns;
    if (!owns) {
        savedMpL_ = mp_[0]; savedMrL_ = mr_[0]; savedMdL_ = md_[0];
        mp_[0] = mr_[0] = md_[0] = false;
        edgesHeld_ = true; }
    // surukleme (baslik cubugu) - kareler arasi kaliciform
    Rect titleBar(b.x, b.y, b.w, 24);
    if (dragWinHash_ == 0 && mouseIn(titleBar) && mp_[WMB_LEFT]) {
        dragWinHash_ = id;
        dragGrab_ = Vec2(mouse_.x - b.x, mouse_.y - b.y); }
    if (dragWinHash_ == id && md_[WMB_LEFT]) {
        b.x = (int)(mouse_.x - dragGrab_.x);
        b.y = (int)(mouse_.y - dragGrab_.y); }   // kelepce asagida her kare uygulanir
    else if (dragWinHash_ == id && !md_[WMB_LEFT]) {
        dragWinHash_ = 0; }
    // pencere her karede ekrana tam oturur: kucuk ekranlarda boyutu kuculur,
    // hicbir kos/pencere ekranin disina kaymaz (kullanici ekranindan tasan sihirbaz hatasi)
    if (b.w > screenW_ - 4) b.w = screenW_ - 4;
    if (b.h > screenH_ - 4) b.h = screenH_ - 4;
    if (b.x > screenW_ - 2 - b.w) b.x = screenW_ - 2 - b.w;
    if (b.y > screenH_ - 2 - b.h) b.y = screenH_ - 2 - b.h;
    if (b.x < 2) b.x = 2;
    if (b.y < 2) b.y = 2;
    titleBar = Rect(b.x, b.y, b.w, 24);
    // kapat
    if (open) {
        Rect cb(b.x + b.w - 20, b.y + 4, 16, 16);
        if (mouseIn(cb) && mp_[WMB_LEFT]) { *open = false; playClick(0); } }
    // cerceve + baslik (GoldSrc bevel)
    r_->drawRect2D((float)b.x, (float)b.y, (float)b.w, (float)b.h, skin::PanelBg);
    r_->drawRectOutline2D((float)b.x, (float)b.y, (float)b.w, (float)b.h, skin::BevelDark, 1);
    r_->drawRect2D((float)titleBar.x, (float)titleBar.y, (float)titleBar.w, (float)titleBar.h, skin::PanelLight);
    r_->drawRect2D((float)titleBar.x, (float)(titleBar.y + titleBar.h - 2), (float)titleBar.w, 2, skin::Accent);
    r_->drawTextShadow(CK_FONT_TITLE, (float)(titleBar.x + 8), (float)(titleBar.y + 4), title, skin::Text);
    if (open) {
        Rect cb(b.x + b.w - 20, b.y + 4, 16, 16);
        Color cbc = mouseIn(cb) ? skin::BtnHover : skin::BtnFace;
        r_->drawRect2D((float)cb.x, (float)cb.y, 16, 16, cbc);
        r_->drawRectOutline2D((float)cb.x, (float)cb.y, 16, 16, skin::BevelDark, 1);
        r_->drawTextShadow(CK_FONT_UI, (float)(cb.x + 8), (float)(cb.y + 2), "x", skin::Text, CK_ALIGN_CENTER); }
    content_ = Rect(b.x + 8, b.y + 30, b.w - 16, b.h - 38); }

void Gui::endWindow() {
    if (edgesHeld_) { mp_[0] = savedMpL_; mr_[0] = savedMrL_; md_[0] = savedMdL_; edgesHeld_ = false; }
    if (!winStack_.empty()) winStack_.pop_back();
    if (winStack_.empty()) winInputOK_ = (prevTopHit_ < 0); }   // pencere disi alana don

// ---------------- parcalar ----------------
bool Gui::button(const std::string& label, const Rect& r, bool enabled) {
    bool ok = widgetInput();
    bool hot = enabled && ok && mouseIn(r);
    bool pressed = hot && md_[WMB_LEFT];
    Color face = !enabled ? skin::PanelDark : pressed ? skin::BtnPress : hot ? skin::BtnHover : skin::BtnFace;
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, face);
    r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::BevelDark, 1);
    if (enabled) {
        r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, 1, skin::BevelLight);
        r_->drawRect2D((float)r.x, (float)r.y, 1, (float)r.h, skin::BevelLight); }
    Vec2 ts = r_->textSize(CK_FONT_UI, label);
    r_->drawTextShadow(CK_FONT_UI, (float)(r.x + (r.w - ts.x) / 2), (float)(r.y + (r.h - ts.y) / 2 + 1), label,
                       !enabled ? skin::TextDim : pressed ? skin::Accent : skin::Text);
    if (hot && mp_[WMB_LEFT]) { playClick(0); return true; }
    return false; }

bool Gui::iconButton(const std::string& iconName, const Rect& r, const char* tip) {
    bool hot = mouseIn(r);
    bool pressed = hot && md_[WMB_LEFT];
    Color face = pressed ? skin::BtnPress : hot ? skin::BtnHover : Color(0, 0, 0, 0);
    if (face.a > 0) r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, face);
    if (hot) r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::Accent, 1);
    int isz = r.w < r.h ? r.w - 4 : r.h - 4;
    drawIcon(iconName, (float)(r.x + (r.w - isz) / 2), (float)(r.y + (r.h - isz) / 2), isz);
    if (tip && hot) {
        // ipucu (tooltip)
        Vec2 ts = r_->textSize(CK_FONT_SMALL, tip);
        float tx = mouse_.x + 12, ty = mouse_.y + 14;
        r_->drawRect2D(tx, ty, ts.x + 10, ts.y + 6, Color::fromHex(0x20251B, 0.95f));
        r_->drawRectOutline2D(tx, ty, ts.x + 10, ts.y + 6, skin::BevelLight, 1);
        r_->drawTextShadow(CK_FONT_SMALL, tx + 5, ty + 3, tip, skin::Text); }
    if (hot && mp_[WMB_LEFT] && widgetInput()) { playClick(0); return true; }
    return false; }

bool Gui::checkbox(const std::string& label, const Rect& r, bool* v) {
    Rect cb(r.x, r.y + (r.h - 16) / 2, 16, 16);
    bool hot = mouseIn(r);
    r_->drawRect2D((float)cb.x, (float)cb.y, 16, 16, skin::PanelDark);
    r_->drawRectOutline2D((float)cb.x, (float)cb.y, 16, 16, skin::BevelDark, 1);
    if (*v) r_->drawTextShadow(CK_FONT_UI, (float)(cb.x + 8), (float)(cb.y + 1), "x", skin::Accent, CK_ALIGN_CENTER);
    r_->drawTextShadow(CK_FONT_UI, (float)(r.x + 24), (float)(r.y + (r.h - 15) / 2), label,
                       hot ? skin::Accent : skin::Text);
    if (hot && mp_[WMB_LEFT] && widgetInput()) { *v = !*v; playClick(0); return true; }
    return false; }

bool Gui::slider(const Rect& r, float* v, float mn, float mx) {
    float frac = mx > mn ? (*v - mn) / (mx - mn) : 0;
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    // ray
    r_->drawRect2D((float)r.x, (float)(r.y + r.h / 2 - 2), (float)r.w, 4, skin::PanelDark);
    // kol
    int kx = (int)(r.x + frac * (r.w - 12));
    Rect knob(kx, r.y + (r.h - 14) / 2, 12, 14);
    bool hot = mouseIn(r) || (md_[WMB_LEFT] && mouseIn(Rect(r.x - 4, r.y, r.w + 8, r.h)));
    r_->drawRect2D((float)knob.x, (float)knob.y, 12, 14, hot && md_[WMB_LEFT] ? skin::BtnPress : skin::BtnFace);
    r_->drawRectOutline2D((float)knob.x, (float)knob.y, 12, 14, skin::BevelDark, 1);
    bool changed = false;
    if (widgetInput() && md_[WMB_LEFT] && (mouseIn(r) || activeId_ == uiHash("slider" + fmt("%d", r.x)))) {
        float f = (mouse_.x - r.x) / (float)r.w;
        if (f < 0) f = 0; if (f > 1) f = 1;
        float nv = mn + f * (mx - mn);
        if (fabsf(nv - *v) > 1e-4f) { *v = nv; changed = true; } }
    return changed; }

bool Gui::textfield(const Rect& r, std::string* v, bool multiline) {
    unsigned id = uiHash("tf" + fmt("%d,%d", r.x, r.y));
    bool active = keyboardFocus_ == id;
    if (mp_[WMB_LEFT] && widgetInput()) {
        if (mouseIn(r)) { keyboardFocus_ = id; active = true; }
        else if (active && !mouseIn(r)) { keyboardFocus_ = 0; active = false; } }
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::ConsoleBg);
    r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, active ? skin::Accent : skin::BevelDark, 1);
    // cizim: tek satir (multiline kod editorunde)
    std::string shown = *v;
    r_->clipBegin(r);
    if (multiline) {
        // basit cok satir: son N satiri goster
        auto ls = split(*v, '\n');
        int y = r.y + 2;
        for (size_t i = ls.size() > 8 ? ls.size() - 8 : 0; i < ls.size(); ++i) {
            r_->drawTextShadow(CK_FONT_MONO, (float)(r.x + 4), (float)y, ls[i], skin::Text);
            y += 14; } }
    else {
        r_->drawTextShadow(CK_FONT_MONO, (float)(r.x + 4), (float)(r.y + (r.h - 13) / 2), shown, skin::Text);
        if (active && (int)(blink_) % 2 == 0) {
            Vec2 ts = r_->textSize(CK_FONT_MONO, shown);
            r_->drawRect2D((float)(r.x + 4 + ts.x + 1), (float)(r.y + 4), 1, (float)(r.h - 8), skin::Text); } }
    r_->clipEnd();
    // girdi
    bool changed = false;
    if (active) {
        blink_ += 1;
        std::string s = *v;
        if (!typed_.empty()) { s += typed_; changed = true; }
        if (kp_[WK_BACKSPACE] && !s.empty()) { s.pop_back(); changed = true; }
        if (kp_[WK_RETURN] && !multiline) { keyboardFocus_ = 0; }
        if (kp_[WK_ESCAPE]) keyboardFocus_ = 0;
        if (changed) *v = s; }
    return changed; }

// ayni anda yalniz BIR combo listesi acik (digerini acmak acigini kapatir)
static bool* g_openCombo = nullptr;

bool Gui::combo(const Rect& r, const std::vector<std::string>& items, int* sel, bool* openState) {
    bool open = *openState;
    comboBoxes_.push_back(r);
    // kapali kutu
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::BtnFace);
    r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::BevelDark, 1);
    std::string cur = (*sel >= 0 && *sel < (int)items.size()) ? items[*sel] : "";
    r_->drawTextShadow(CK_FONT_UI, (float)(r.x + 6), (float)(r.y + (r.h - 15) / 2), cur, skin::Text);
    // ok
    r_->drawTextShadow(CK_FONT_UI, (float)(r.x + r.w - 14), (float)(r.y + (r.h - 15) / 2), open ? "^" : "v", skin::Accent);
    bool changed = false;
    if (mp_[WMB_LEFT] && mouseIn(r) && widgetInput()) {
        open = !open;
        if (open && g_openCombo && g_openCombo != openState) *g_openCombo = false;   // baska liste aciksa kapat
        g_openCombo = open ? openState : nullptr;
        *openState = open; playClick(0); }
    if (open) {
        int lh = (int)items.size() * 18 + 4;
        Rect dd(r.x, r.y + r.h, r.w, (int)std::min(200, lh));
        if (dd.y + dd.h > screenH_ - 2) dd.y = std::max(2, r.y - dd.h);   // alttasi tasiyorsa uste ac
        if (dd.y + dd.h > screenH_ - 2) dd.h = std::max(18, screenH_ - 2 - dd.y);
        comboPopups_.push_back({ r, dd, items, sel, openState, widgetInput(), (int)winStack_.size() - 1 });   // cizim kare sonunda EN USTE
        // secim ANINDA islenir (cagiranlar sel'i her kare yeniden turetiyor);
        // tik yeniFrame'de yutuldu, burada listClick_ olarak geri verildi
        if (listClick_ && (winInputOK_ || mouseIn(dd))) {
            for (size_t i = 0; i < items.size(); ++i) {
                Rect ir(dd.x + 2, dd.y + 2 + (int)i * 18, dd.w - 4, 18);
                if (mouseIn(ir)) {
                    *sel = (int)i; changed = true;
                    *openState = false; open = false;
                    if (g_openCombo == openState) g_openCombo = nullptr;
                    playClick(0); break; } } } }
    return changed; }

// kare sonunda, butun pencereler/diyaloglar cizildikten SONRA acilir listeler en uste cizilir
void Gui::drawComboPopups() {
    for (size_t pi = 0; pi < comboPopups_.size(); ++pi) {
        ComboPopup& p = comboPopups_[pi];
        if (!*p.open) continue;
        // sahibi en ust pencere degilse (orn. ustune baska pencere acildi) popup kapanir:
        // ust üste binmis garantursiz yigin olusmaz
        if (p.ownerDepth != (int)curWinRects_.size() - 1) { *p.open = false; if (g_openCombo == p.open) g_openCombo = nullptr; continue; }
        r_->drawRect2D((float)p.list.x, (float)p.list.y, (float)p.list.w, (float)p.list.h, skin::PanelBg);
        r_->drawRectOutline2D((float)p.list.x, (float)p.list.y, (float)p.list.w, (float)p.list.h, skin::Accent, 1);
        r_->clipBegin(p.list);
        for (size_t i = 0; i < p.items.size(); ++i) {
            Rect ir(p.list.x + 2, p.list.y + 2 + (int)i * 18, p.list.w - 4, 18);
            if ((int)i == *p.sel) r_->drawRect2D((float)ir.x, (float)ir.y, (float)ir.w, (float)ir.h, skin::Selection);
            else if (mouseIn(ir)) r_->drawRect2D((float)ir.x, (float)ir.y, (float)ir.w, (float)ir.h, skin::BtnHover);
            r_->drawTextShadow(CK_FONT_UI, (float)(ir.x + 4), (float)(ir.y + 2), p.items[i], skin::Text); }
        r_->clipEnd(); }
    if (popupDismiss_) {
        for (size_t pi = 0; pi < comboPopups_.size(); ++pi) {
            ComboPopup& p = comboPopups_[pi];
            if (*p.open) { *p.open = false; if (g_openCombo == p.open) g_openCombo = nullptr; } } }
    // sonraki karenin tik-yutma alani: acik liste + kutusu + tum combo kutulari
    prevPopupList_ = Rect(0, 0, -1, -1);
    prevPopupBox_ = Rect(0, 0, -1, -1);
    for (size_t pi = 0; pi < comboPopups_.size(); ++pi) {
        ComboPopup& p = comboPopups_[pi];
        if (*p.open) { prevPopupList_ = p.list; prevPopupBox_ = p.box; break; } }
    prevComboBoxes_ = comboBoxes_; }

bool Gui::listbox(const Rect& r, const std::vector<std::string>& items, int* sel, int* scrollPtr) {
    bool changed = false;
    int rowH = 17;
    int visible = r.h / rowH;
    int scroll = scrollPtr ? *scrollPtr : 0;
    if (scrollPtr) {
        if (mouseIn(r) && last_.wheelDelta != 0) {
            scroll += last_.wheelDelta > 0 ? -3 : 3;
            if (scroll < 0) scroll = 0;
            if (scroll > (int)items.size() - visible) scroll = std::max(0, (int)items.size() - visible);
            *scrollPtr = scroll; } }
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::ConsoleBg);
    r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::BevelDark, 1);
    r_->clipBegin(r);
    for (int i = scroll; i < (int)items.size() && i < scroll + visible; ++i) {
        Rect ir(r.x + 2, r.y + (i - scroll) * rowH, r.w - 4, rowH);
        if (i == *sel) r_->drawRect2D((float)ir.x, (float)ir.y, (float)ir.w, (float)ir.h, skin::Selection);
        else if (mouseIn(ir)) r_->drawRect2D((float)ir.x, (float)ir.y, (float)ir.w, (float)ir.h, skin::BtnHover);
        r_->drawTextShadow(CK_FONT_UI, (float)(ir.x + 4), (float)(ir.y + 2), items[i], skin::Text);
        if (mouseIn(ir) && mp_[WMB_LEFT] && widgetInput()) { *sel = i; changed = true; playClick(0); } }
    r_->clipEnd();
    return changed; }

bool Gui::tabbar(const Rect& r, const std::vector<std::string>& tabs, int* sel) {
    bool changed = false;
    int x = r.x;
    for (size_t i = 0; i < tabs.size(); ++i) {
        int w = (int)r_->textSize(CK_FONT_UI, tabs[i]).x + 20;
        Rect tr(x, r.y, w, r.h);
        bool active = (int)i == *sel;
        bool hot = mouseIn(tr);
        r_->drawRect2D((float)tr.x, (float)tr.y, (float)tr.w, (float)tr.h,
                       active ? skin::PanelBg : hot ? skin::BtnHover : skin::PanelLight);
        r_->drawRect2D((float)tr.x, (float)(tr.y + tr.h - 2), (float)tr.w, 2, active ? skin::Accent : skin::BevelDark);
        r_->drawTextShadow(CK_FONT_UI, (float)(tr.x + 10), (float)(tr.y + 2), tabs[i],
                           active ? skin::Text : skin::TextDim);
        if (hot && mp_[WMB_LEFT] && !active && widgetInput()) { *sel = (int)i; changed = true; playClick(0); }
        x += w + 2; }
    return changed; }

bool Gui::tabbarDrag(const Rect& r, std::vector<std::string>& tabs, int* sel, int fixedFirst) {
    // genislikleri hesapla
    std::vector<int> ws2((int)tabs.size());
    int x = r.x;
    for (size_t i = 0; i < tabs.size(); ++i) { ws2[i] = (int)r_->textSize(CK_FONT_UI, tabs[i]).x + 20; }
    bool changed = false;
    for (size_t i = 0; i < tabs.size(); ++i) {
        Rect tr(x, r.y, ws2[i], r.h);
        bool active = (int)i == *sel;
        bool hot = mouseIn(tr);
        bool dragging = dragTabIdx_ >= 0 && (int)i == dragTabIdx_ && dragTabBarId_ != 0;
        r_->drawRect2D((float)tr.x, (float)tr.y, (float)tr.w, (float)tr.h,
                       active ? skin::PanelBg : hot ? skin::BtnHover : skin::PanelLight);
        r_->drawRect2D((float)tr.x, (float)(tr.y + tr.h - 2), (float)tr.w, 2,
                       dragging ? skin::Selection : active ? skin::Accent : skin::BevelDark);
        r_->drawTextShadow(CK_FONT_UI, (float)(tr.x + 10), (float)(tr.y + 2), tabs[i],
                           active ? skin::Text : skin::TextDim);
        if (hot && mp_[WMB_LEFT] && !active && dragTabIdx_ < 0 && widgetInput()) { *sel = (int)i; changed = true; playClick(0); }
        // suruklemeyi baslat (sabit ilk sekme haric)
        if (hot && mp_[WMB_LEFT] && (int)i >= fixedFirst && widgetInput()) {
            dragTabIdx_ = (int)i;
            dragTabBarId_ = uiHash(fmt("%d_%d", r.x, r.y)); }
        x += ws2[i] + 2; }
    // surukleme: fare komsu sekmenin merkezini gectiyse sirayi degistir
    if (dragTabIdx_ >= 0) {
        if (!md_[WMB_LEFT]) { dragTabIdx_ = -1; dragTabBarId_ = 0; }
        else {
            int cx2 = r.x;
            for (size_t i = 0; i < tabs.size(); ++i) {
                int mid = cx2 + ws2[i] / 2;
                if ((int)i != dragTabIdx_ && (int)i >= fixedFirst &&
                    ((dragTabIdx_ < (int)i && mouse_.x > mid + 2) || (dragTabIdx_ > (int)i && mouse_.x < mid - 2))) {
                    std::swap(tabs[i], tabs[dragTabIdx_]);
                    if (*sel == dragTabIdx_) *sel = (int)i;
                    else if (*sel == (int)i) *sel = dragTabIdx_;
                    dragTabIdx_ = (int)i;
                    changed = true;
                    break; }
                cx2 += ws2[i] + 2; } } }
    return changed; }

void Gui::label(const Rect& r, const std::string& text, const Color& c, int align, const std::string& font) {
    Vec2 ts = r_->textSize(font, text);
    float x = (float)r.x;
    if (align == CK_ALIGN_CENTER) x = (float)(r.x + (r.w - ts.x) / 2);
    else if (align == CK_ALIGN_RIGHT) x = (float)(r.x + r.w - ts.x);
    r_->drawTextShadow(font, x, (float)(r.y + (r.h - ts.y) / 2), text, c, align); }

void Gui::separator(const Rect& r) {
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, 2, skin::BevelDark); }

void Gui::progressBar(const Rect& r, float frac, const Color& c) {
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    r_->drawRect2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::PanelDark);
    r_->drawRectOutline2D((float)r.x, (float)r.y, (float)r.w, (float)r.h, skin::BevelDark, 1);
    r_->drawRect2D((float)(r.x + 1), (float)(r.y + 1), (float)((r.w - 2) * frac), (float)(r.h - 2), c); }

} // namespace ck
