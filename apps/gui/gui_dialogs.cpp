// ============================================================
//  CRANK ENGINE - GUI: alt panel (konsol + kod editoru) ve diyaloglar
//  (sihirbaz, tercihler, derle/paketle, resim/ses editoru, yardim)
// ============================================================
#include "gui_actions.h"
#include "../res/crank_res.h"   // ck::resVersion

namespace ckapp {
using namespace ck;
void applyProjectCursor(AppState& A);   // main.cpp'de (proje imleci)
using namespace ck;

static int prefTab = 0;
static int buildTab = 0;
static double wizardMsgT = 0;

// ---------------- ALT PANEL: konsol + kod sekmeleri ----------------
static void drawBottomPanel(AppState& A, WinInput& in) {
    Renderer& r = A.renderer;
    Gui& g = A.gui;
    int bottomH = 190;
    int y0 = A.screenH - 24 - bottomH;
    int w = A.screenW;
    r.drawRect2D(0, (float)y0, (float)w, (float)bottomH, skin::PanelBg);
    r.drawRect2D(0, (float)y0, (float)w, 2, skin::BevelDark);
    // sekmeler: konsol + acik dosyalar + diyalog editoru (surukle-sirala)
    bool dlgOpen = A.dtab.open;
    static std::vector<std::string> tabs;
    tabs.clear();
    tabs.push_back(tr("Console"));
    std::vector<std::string> codeNames;
    for (auto& t : A.tabs) codeNames.push_back(fileNameOf(t.path) + (t.editor.isDirty() ? " *" : ""));
    for (auto& cn : codeNames) tabs.push_back(cn);
    if (dlgOpen) tabs.push_back(tr("Dialog Editor"));
    // activeTab -> secim indeksi (-1 konsol, 0..n-1 kod, -2 diyalog=en son)
    int sel = A.activeTab == -1 ? 0 : (A.activeTab == -2 ? (int)tabs.size() - 1 : A.activeTab + 1);
    if (sel < 0 || sel >= (int)tabs.size()) sel = 0;
    int selRef = sel;
    if (g.tabbarDrag(Rect(0, y0 + 2, w, 22), tabs, &selRef, 1)) { /* siralama degisti */ }
    if (selRef != sel) {
        if (selRef == 0) A.activeTab = -1;
        else if (dlgOpen && selRef == (int)tabs.size() - 1) A.activeTab = -2;
        else A.activeTab = selRef - 1; }
    if (A.activeTab >= (int)A.tabs.size()) A.activeTab = -1;
    Rect content(0, y0 + 26, w, bottomH - 26);
    if (A.activeTab == -1) {
        // ---- konsol ----
        r.drawRect2D((float)content.x, (float)content.y, (float)content.w, (float)content.h, skin::ConsoleBg);
        r.drawRectOutline2D((float)content.x, (float)content.y, (float)content.w, (float)content.h, skin::BevelDark, 1);
        if (g.mouseIn(content) && in.wheelDelta != 0) {
            A.consoleScroll += in.wheelDelta > 0 ? -3 : 3;
            if (A.consoleScroll < 0) A.consoleScroll = 0; }
        pthread_mutex_lock(&A.logMtx);
        int lineH = 15;
        int vis = (content.h - 4) / lineH;
        int maxScroll = std::max(0, (int)A.console.size() - vis);
        if (A.consoleScroll > maxScroll) A.consoleScroll = maxScroll;
        r.clipBegin(content);
        int idx = A.consoleScroll;
        int count = 0;
        for (; idx < (int)A.console.size() && count < vis; ++idx, ++count) {
            auto& cl = A.console[idx];
            Color c = cl.first == CK_LOG_ERR ? skin::ErrorRed : cl.first == CK_LOG_WARN ? skin::WarnYellow :
                      cl.first == CK_LOG_OK ? skin::OkGreen : cl.first == CK_LOG_DEV ? Color::fromHex(0x707860) : Color::fromHex(0x80B0D0);
            r.drawText2D(CK_FONT_MONO, (float)(content.x + 6), (float)(content.y + 2 + count * lineH), cl.second, c); }
        pthread_mutex_unlock(&A.logMtx);
        r.clipEnd();
        // alt kisayollar
        r.drawTextShadow(CK_FONT_SMALL, (float)(content.x + 6), (float)(content.y + content.h - 16),
                         tr("F5: run  |  ESC: stop  |  Script tab shows errors at line ends in red"), skin::TextDim); }
    else if (A.activeTab == -2 && A.dtab.open) {
        // ---- diyalog editoru ----
        int idx = A.dtab.sel;
        r.drawTextShadow(CK_FONT_SMALL, (float)(content.x + 6), (float)(content.y + 2),
                         fmt("%s: %s", tr("Dialog Editor"), A.dtab.path.c_str()), skin::Accent);
        std::vector<std::string> items;
        for (size_t i = 0; i < A.dtab.lines.size(); ++i)
            items.push_back(fmt("[%s] %s", A.dtab.lines[i].who.c_str(),
                                A.dtab.lines[i].text.substr(0, 42).c_str()));
        int selRef = idx;
        if (g.listbox(Rect(content.x + 6, content.y + 20, 300, content.h - 52), items, &selRef))
            A.dtab.sel = selRef;
        int ex = content.x + 316, ew = content.w - 322;
        if (A.dtab.sel >= 0 && A.dtab.sel < (int)A.dtab.lines.size()) {
            DialogLine& dl = A.dtab.lines[A.dtab.sel];
            r.drawTextShadow(CK_FONT_SMALL, (float)ex, (float)(content.y + 20), tr("Speaker"), skin::TextDim);
            g.textfield(Rect(ex, content.y + 34, 140, 20), &dl.who);
            r.drawTextShadow(CK_FONT_SMALL, (float)(ex + 150), (float)(content.y + 20), tr("Text"), skin::TextDim);
            g.textfield(Rect(ex + 150, content.y + 34, ew - 150, 20), &dl.text, true);
            Rect pv(ex, content.y + 62, ew, 52);
            r.drawRect2D((float)pv.x, (float)pv.y, (float)pv.w, (float)pv.h, skin::ConsoleBg);
            r.drawRectOutline2D((float)pv.x, (float)pv.y, (float)pv.w, (float)pv.h, skin::Accent, 1);
            r.drawTextShadow(CK_FONT_UI, (float)(pv.x + 8), (float)(pv.y + 4),
                             fmt("%s:", dl.who.c_str()).c_str(), skin::Accent);
            r.drawTextShadow(CK_FONT_SMALL, (float)(pv.x + 8), (float)(pv.y + 24),
                             dl.text.substr(0, (size_t)std::max(0, pv.w - 16)).c_str(), skin::Text);
            r.drawTextShadow(CK_FONT_SMALL, (float)(pv.x + 8), (float)(pv.y + 38), tr("Preview"), skin::TextDim); }
        Rect bar(content.x + 6, content.y + content.h - 28, content.w - 12, 24);
        int bx = bar.x + 2;
        if (g.button(tr("Add Line"), Rect(bx, bar.y, 90, 22))) {
            DialogLine nl; nl.who = A.dtab.lines.empty() ? "npc" : A.dtab.lines.back().who;
            A.dtab.lines.push_back(nl); A.dtab.sel = (int)A.dtab.lines.size() - 1; bx += 94; }
        if (g.button(tr("Delete Line"), Rect(bx, bar.y, 100, 22))) {
            if (A.dtab.sel >= 0 && A.dtab.sel < (int)A.dtab.lines.size()) {
                A.dtab.lines.erase(A.dtab.lines.begin() + A.dtab.sel);
                A.dtab.sel = std::min(A.dtab.sel, (int)A.dtab.lines.size() - 1); } bx += 104; }
        if (g.button(tr("Save Dialog"), Rect(bx, bar.y, 110, 22))) { saveDialogTab(A); bx += 114; }
        if (g.button(tr("Open Dialog"), Rect(bx, bar.y, 110, 22))) {
            for (auto& t2 : A.tree)
                if (extOf(t2) == "dialog") { openDialogTab(t2); break; } } }
    else {
        // ---- kod editoru ----
        int idx = A.activeTab;
        if (idx >= 0 && idx < (int)A.tabs.size()) {
            CodeTab& t = A.tabs[idx];
            Rect edArea(content.x + 4, content.y + 4, content.w - 8, content.h - 36);
            WinInput in2 = in;   // ustte Gui penceresi varsa editor ham tiki gormesin
            if (g.windowUnderMouse()) { in2.mousePressed[0] = in2.mouseReleased[0] = in2.mouseDown[0] = false; }
            t.editor.draw(r, g, edArea, in2, 1.0 / 60.0);
            // butonlar
            Rect bar(content.x + 4, content.y + content.h - 28, content.w - 8, 24);
            int bx = bar.x + 2;
            if (g.button(tr("Save"), Rect(bx, bar.y, 90, 22))) { saveCodeTab(idx); bx += 94; }
            if (g.button(tr("Check Scripts (diagnostics)"), Rect(bx, bar.y, 140, 22))) { runCheck(); bx += 144; }
            if (!A.checkSummary.empty())
                r.drawTextShadow(CK_FONT_SMALL, (float)(bx + 6), (float)(bar.y + 5), A.checkSummary,
                                 A.lastDiags.empty() ? skin::OkGreen : skin::ErrorRed); } }
}

// ---------------- EKRAN: acilis (logo + yukleniyor) ----------------
void g_drawSplash(AppState& A, float progress) {
    Renderer& r = A.renderer;
    float w = (float)A.screenW, h = (float)A.screenH;
    r.drawRect2D(0, 0, w, h, Color::fromHex(0x1C2118));
    r.drawRect2D(0, h - 120, w, 120, Color::fromHex(0x161A12, 0.8f));
    float fade = progress < 0.75f ? 1.0f : 1.0f - (progress - 0.75f) * 4.0f;
    if (fade < 0.25f) fade = 0.25f;
    A.gui.drawIcon("logos/crank_engine", w / 2 - 64, h / 2 - 110, 128);
    r.drawTextShadow(CK_FONT_HUGE, w / 2, h / 2 + 40, tr("CRANK ENGINE"), skin::Accent, CK_ALIGN_CENTER);
    r.drawTextShadow(CK_FONT_UI, w / 2, h / 2 + 76, fmt(tr("v%s - GoldSrc-inspired open game engine"), ck::resVersion()).c_str(),
                     skin::TextDim, CK_ALIGN_CENTER);
    float bw = 360;
    r.drawRect2D(w / 2 - bw / 2, h / 2 + 118, bw, 10, Color::fromHex(0x2A3025));
    r.drawRect2D(w / 2 - bw / 2, h / 2 + 118, bw * progress, 10, skin::Accent);
    Color lc = skin::TextDim; lc.a = (unsigned char)(fade * 255);
    r.drawTextShadow(CK_FONT_UI, w / 2, h / 2 + 136, tr("Loading..."), lc, CK_ALIGN_CENTER);
    r.drawTextShadow(CK_FONT_SMALL, w / 2, h - 40, "Kivibubi Public License  |  Crank Engine 1.0", skin::TextDim, CK_ALIGN_CENTER); }

// ---------------- EKRAN: ana menu ----------------
void g_drawMainMenu(AppState& A, WinInput& in) {
    Renderer& r = A.renderer;
    Gui& g = A.gui;
    float w = (float)A.screenW, h = (float)A.screenH;
    r.drawRect2D(0, 0, w, h, Color::fromHex(0x252B20));
    r.drawRect2D(0, 0, w, 90, Color::fromHex(0x2A3025));
    r.drawRect2D(0, 88, w, 2, skin::BevelDark);
    A.gui.drawIcon("logos/crank_engine", 18, 14, 60);
    r.drawTextShadow(CK_FONT_HUGE, 92, 24, tr("CRANK ENGINE"), skin::Accent);
    r.drawTextShadow(CK_FONT_UI, 94, 58, tr("MAIN MENU"), skin::TextDim);
    r.drawTextShadow(CK_FONT_SMALL, (float)(w - 10), 70, "Kivibubi Public License", skin::TextDim, CK_ALIGN_RIGHT);
    // kucuk pencere/ekran: menuyu siistir, tuslar ekrana sigsin
    bool compact = w < 900 || h < 520;
    int bx = compact ? 12 : 60, by = compact ? 96 : 150, bw2 = compact ? 250 : 320;
    int bh = compact ? 36 : 40, bstep = compact ? 42 : 46;
    bool hasLast = !A.editor.eprefs.lastProject.empty();
    if (g.button(tr("Continue (last project)"), Rect(bx, by, bw2, bh), hasLast)) {
        if (hasLast && A.editor.openProject(A.editor.eprefs.lastProject)) openProjectFinish(A); }
    by += bstep;
    if (g.button(tr("New Project (Wizard)..."), Rect(bx, by, bw2, bh))) { A.winWizard = true; }
    by += bstep;
    if (g.button(tr("Open Project..."), Rect(bx, by, bw2, bh))) {
        A.importMode = IM_OPENPROJ; A.openProjPath = homeDir() + "/crank_projeler"; A.winImport = true; }
    by += bstep;
    if (g.button(tr("Updates"), Rect(bx, by, bw2, bh))) A.winUpdates = true;
    by += bstep;
    if (g.button("Dil / Language...", Rect(bx, by, bw2, bh))) A.winLang = true;   // dili her zaman degistirilebilir
    by += bstep;
    if (g.button(tr("Quit"), Rect(bx, by, bw2, bh))) A.running = false;
    by += (compact ? 46 : 58);
    if (!compact)   // kucuk ekranda uzun ipucu cizilmez (asagidaki devam satiri yeter)
        r.drawTextShadow(CK_FONT_SMALL, (float)bx, (float)by,
                         tr("Updates check the engine version and your recent projects stay saved."), skin::TextDim);
    // Son Projeler: GERCEK Gui penceresi (baslik cubugundan suruklenebilir)
    if (A.rRecent.x < 0) {   // ilk kare yerlesimi
        if (compact) A.rRecent = Rect(bx + bw2 + 14, 96, std::max(200, (int)w - bx - bw2 - 20), (int)h - 102);
        else A.rRecent = Rect((int)w - 460, 150, 400, 300); }
    g.beginWindow(tr("Recent Projects"), A.rRecent);
    Rect rp = g.contentArea();
    if (A.editor.eprefs.recent.empty()) {
        r.drawTextShadow(CK_FONT_SMALL, (float)rp.x, (float)rp.y, tr("No recent projects yet - create or open one."), skin::TextDim); }
    else {
        std::vector<std::string> items;
        for (auto& pth : A.editor.eprefs.recent) items.push_back(fileNameOf(pth) + "  -  " + pth);
        int selRef = A.mmSel;
        if (g.listbox(Rect(rp.x, rp.y, rp.w, rp.h - 30), items, &selRef, &A.mmScroll)) {
            A.mmSel = selRef;
            if (listActivated(true, selRef) && selRef >= 0 && selRef < (int)A.editor.eprefs.recent.size()) {
                if (A.editor.openProject(A.editor.eprefs.recent[selRef])) openProjectFinish(A); } }
        bool selOk = A.mmSel >= 0 && A.mmSel < (int)A.editor.eprefs.recent.size();
        if (g.button(tr("Open"), Rect(rp.x, rp.y + rp.h - 24, 80, 22), selOk) && selOk) {
            if (A.editor.openProject(A.editor.eprefs.recent[A.mmSel])) openProjectFinish(A); } }
    g.endWindow();
    // ipucunun ALTINA: hangi proje devam edecek (ust uste binme duzeltildi)
    r.drawTextShadow(CK_FONT_SMALL, (float)bx, (float)(by + (compact ? 0 : 18)),
                     fmt("%s: %s", tr("Continue (last project)"),
                         A.editor.eprefs.lastProject.empty() ? "-" : A.editor.eprefs.lastProject.c_str()).c_str(),
                     skin::TextDim); }

// ---------------- Dil sorma penceresi (ilk acilis) ----------------
static void drawLangAsk(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Choose your language / Dilinizi secin"), A.rLang, &A.winLang);
    Rect c = g.contentArea();
    int y = c.y + 6;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y,
                     tr("This choice is saved and the whole editor (console messages included) uses it."), skin::Text);
    y += 30;
    // Turkce ilk buton (varsayilan dil Turkce)
    if (g.button("Türkçe (Turkish)", Rect(c.x, y, c.w, 34))) {
        ck::setLang("tr"); A.editor.eprefs.language = "tr";
        A.editor.eprefs.fresh = false; A.editor.saveEnginePrefs();
        A.winLang = false; logOk(tr("language: Turkish")); }
    y += 40;
    if (g.button("English", Rect(c.x, y, c.w, 34))) {
        ck::setLang("en"); A.editor.eprefs.language = "en";
        A.editor.eprefs.fresh = false; A.editor.saveEnginePrefs();
        A.winLang = false; logOk(tr("language: English")); }
    g.endWindow(); }   // (eksikti: yigin her karede buyuyordu)

// ---------------- Guncellestirmeler penceresi ----------------
static void drawUpdates(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Updates"), A.rUpdates, &A.winUpdates);
    Rect c = g.contentArea();
    int y = c.y + 4;
    g.drawIcon("logos/crank_engine", (float)(c.x + c.w / 2 - 24), (float)y, 48);
    y += 54;
    r.drawTextShadow(CK_FONT_UI, (float)(c.x + c.w / 2), (float)y,
                     fmt(tr("Engine is up to date. Version: %s"), ck::resVersion()).c_str(), skin::OkGreen, CK_ALIGN_CENTER);
    y += 26;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, "Crank Engine 1.0  -  Kivibubi Public License", skin::TextDim); y += 18;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Updates check the engine version and your recent projects stay saved."), skin::TextDim); y += 30;
    r.drawTextShadow(CK_FONT_UI, (float)c.x, (float)y, tr("Recent Projects"), skin::Accent); y += 20;
    if (A.editor.eprefs.recent.empty())
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("No recent projects yet - create or open one."), skin::TextDim);
    for (size_t i = 0; i < A.editor.eprefs.recent.size() && i < 5; ++i)
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)(y + (int)i * 16),
                         fmt("%d. %s%s", (int)(i + 1), A.editor.eprefs.recent[i].c_str(),
                             i == 0 ? tr("  (latest)") : "").c_str(),
                         i == 0 ? skin::OkGreen : skin::TextDim);
    g.endWindow(); }

// ---------------- DIyaloglar ----------------
static void drawWizard(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("New Project Wizard"), A.rWizard, &A.winWizard);
    Rect c = g.contentArea();
    int y = c.y + 4;
    r.drawTextShadow(CK_FONT_UI, (float)c.x, (float)y, tr("Crank Engine project creation"), skin::Accent); y += 24;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Project name:")); y += 16;
    if (g.textfield(Rect(c.x, y, c.w, 22), &A.wzName)) A.wzError.clear();   // isim duzenlendi: hatayi temizle
    y += 28;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Mode (picked when project starts):")); y += 16;
    std::vector<std::string> modes = { tr("1. Easy mode (no code, ready triggers)"), tr("2. Pro mode (C++ / Python scripts)") };
    int mRef = A.wzMode;
    g.combo(Rect(c.x, y, c.w, 22), modes, &mRef, &g_comboOpen[4]);
    A.wzMode = mRef; y += 28;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Dimension:")); y += 16;
    std::vector<std::string> dims = { "2D", "3D" };
    int dRef = A.wzDim;
    g.combo(Rect(c.x, y, c.w, 22), dims, &dRef, &g_comboOpen[5]);
    A.wzDim = dRef; y += 28;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Target platform:")); y += 16;
    std::vector<std::string> plats = { tr("Linux"), tr("Windows"), tr("Both (native)") };
    int pRef = A.wzPlat;
    g.combo(Rect(c.x, y, c.w, 22), plats, &pRef, &g_comboOpen[6]);
    A.wzPlat = pRef; y += 28;
    bool snd = A.wzSounds;
    if (g.checkbox(tr("UI + game sounds on (can be turned off)"), Rect(c.x, y, c.w, 20), &snd)) A.wzSounds = snd;
    y += 24;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, fmt(tr("Mouse sensitivity: %.1f"), (double)A.wzSens).c_str()); y += 16;
    g.slider(Rect(c.x, y, c.w, 18), &A.wzSens, 0.5f, 8.0f); y += 26;
    // isim: bos ise varsayilan; klasoru zaten varsa numarali yeni isim al (dugme HEP calisir)
    std::string effName = A.wzName.empty() ? "YeniOyun" : A.wzName;
    std::string baseDir = pathJoin(homeDir(), "crank_projeler");
    std::string effDir = pathJoin(baseDir, effName);
    bool renamed = false;
    if (dirExists(effDir)) {
        for (int k = 2; k <= 99; ++k) {
            std::string t = effName + " " + std::to_string(k);
            if (!dirExists(pathJoin(baseDir, t))) { effName = t; effDir = pathJoin(baseDir, t); renamed = true; break; } } }
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, fmt(tr("location: %s"), effDir.c_str()).c_str());
    y += 28;
    if (renamed) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, fmt(tr("Folder already exists - new name: %s"), effName.c_str()), skin::WarnYellow); y += 16; }
    if (g.button(tr("Create Project"), Rect(c.x, y, c.w, 28))) {
        std::string dir = effDir;
        std::string mode = A.wzMode == 1 ? "pro" : "easy";
        std::string dim = A.wzDim == 0 ? "2d" : "3d";
        std::string plat = A.wzPlat == 1 ? "windows" : A.wzPlat == 2 ? "both" : "linux";
        if (A.editor.newProject(dir, effName, mode, dim, plat)) {
            A.editor.proj.prefs.sounds = A.wzSounds;
            A.editor.proj.prefs.mouseSens = A.wzSens;
            A.editor.savePrefs();
            openProjectFinish(A);   // imlec + agac + sahne + son projeler + editor ekran
            A.winWizard = false; A.wzError.clear();
            logOk(fmt(tr("project ready: %s (%s mode, %s)"), dir.c_str(), mode == "pro" ? tr("professional") : tr("easy"), dim.c_str())); }
        else { A.wzError = tr("Project could not be created (disk or permission problem)."); logErr("proje olusturulamadi: " + dir); } }
    if (!A.wzError.empty()) r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)(y + 34), A.wzError, skin::ErrorRed);
    g.endWindow(); }

static void drawPrefs(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Preferences (Mouse/Audio/Video)"), A.rPrefs, &A.winPrefs);
    Rect c = g.contentArea();
    static std::vector<std::string> tabs;
    if (tabs.empty()) tabs = { tr("Mouse"), tr("Audio"), tr("Video"), tr("Controls"), tr("Language / Dil") };
    if (prefTab >= (int)tabs.size()) prefTab = 0;
    g.tabbarDrag(Rect(c.x, c.y, c.w, 22), tabs, &prefTab);
    Rect p(c.x, c.y + 28, c.w, c.h - 28);
    GamePrefs& P = A.editor.proj.prefs;
    int y = p.y;
    if (prefTab == 0) {
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, fmt(tr("Mouse sensitivity: %.2f"), (double)P.mouseSens).c_str()); y += 16;
        g.slider(Rect(p.x, y, p.w, 18), &P.mouseSens, 0.2f, 10.0f); y += 26;
        g.checkbox(tr("Invert Y axis"), Rect(p.x, y, p.w, 20), &P.invertY); y += 30;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("These settings control the in-game mouse look.")); }
    else if (prefTab == 1) {
        bool snd = P.sounds;
        if (g.checkbox(tr("Sounds on (optional)"), Rect(p.x, y, p.w, 20), &snd)) {
            P.sounds = snd; A.audio.setEnabled(snd); A.editor.savePrefs(); }
        y += 26;
        bool cs = P.clickSounds;
        if (g.checkbox(tr("Button click sounds (engine ui sound)"), Rect(p.x, y, p.w, 20), &cs)) {
            P.clickSounds = cs; A.gui.setClickSounds(cs); A.editor.savePrefs(); }
        y += 26;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, fmt(tr("Master volume: %.0f%%"), (double)(P.volume * 100)).c_str()); y += 16;
        if (g.slider(Rect(p.x, y, p.w, 18), &P.volume, 0.0f, 1.0f)) { A.audio.setMasterVolume(P.volume); A.editor.savePrefs(); }
        y += 26;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("Supported: wav, mp3, ogg (built-in) - m4a/flac converted via ffmpeg on import.")); }
    else if (prefTab == 2) {
        g.checkbox(tr("VSync"), Rect(p.x, y, p.w, 20), &P.vsync); y += 26;
        g.checkbox(tr("Fullscreen (on restart)"), Rect(p.x, y, p.w, 20), &P.fullscreen); y += 26;
        g.checkbox(tr("Show statistics (drawn/culled)"), Rect(p.x, y, p.w, 20), &P.showStats); y += 30;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("Resolution:")); y += 16;
        static std::string resStr;
        if (resStr.empty()) resStr = fmt("%dx%d", P.width, P.height);
        g.textfield(Rect(p.x, y, 120, 20), &resStr); y += 24;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("(widthx Height, e.g. 1280x720 - applied on restart)")); }
    else if (prefTab == 3) {
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("Game control bindings:")); y += 18;
        auto bindRow = [&](const char* name, int* key) {
            r.drawTextShadow(CK_FONT_UI, (float)p.x, (float)y, name, skin::Text);
            std::string kn = winKeyName(*key);
            if (g.button(kn, Rect(p.x + 150, y - 2, 110, 22))) {
                // bir sonraki basilan tusa esle
                r.drawTextShadow(CK_FONT_UI, (float)(p.x + 270), (float)y, "bir tusa basin...", skin::Accent);
                // (basit: tekrar tiklayinca siradaki ozel tus atamasi - W/A/S/D sablonlari)
                const char* nextKeys[] = { "W", "S", "A", "D", "SPACE", "E", "LSHIFT", "ESCAPE", "UP", "DOWN", "LEFT", "RIGHT" };
                static int cycle[12] = { 0 };
                int idx = -1;
                for (int i = 0; i < 12; ++i) if (winKeyName(*key) == nextKeys[i]) idx = i;
                cycle[idx < 0 ? 0 : idx]++;
                *key = winKeyFromName(nextKeys[(idx + 1) % 12 < 0 ? 0 : ((idx + 1) % 12)]);
                A.editor.savePrefs(); }
            return; };
        bindRow("ileri (forward)", &P.bindForward); y += 26;
        bindRow("geri (back)", &P.bindBack); y += 26;
        bindRow("sol (left)", &P.bindLeft); y += 26;
        bindRow("sag (right)", &P.bindRight); y += 26;
        bindRow("zipla (jump)", &P.bindJump); y += 26;
        bindRow("etkilesim (interact)", &P.bindInteract); y += 26;
        bindRow("kos (run)", &P.bindRun); y += 26;
        bindRow("menu (menu)", &P.bindMenu); y += 26;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("Tip: click a button and press the new key to rebind.")); }
    else {
        // ---- Dil / Language ----
        r.drawTextShadow(CK_FONT_UI, (float)p.x, (float)y, tr("Language / Dil"), skin::Accent); y += 24;
        std::vector<std::string> langs = { tr("English"), tr("Turkish") };
        int li = ck::getLang() == "tr" ? 1 : 0;
        int liRef = li;
        if (g.combo(Rect(p.x, y, p.w, 24), langs, &liRef, &g_comboOpen[1])) {
            std::string nl = liRef == 1 ? "tr" : "en";
            ck::setLang(nl);
            A.editor.eprefs.language = nl;
            A.editor.saveEnginePrefs();
            logOk(nl == "tr" ? "dil: Turkce" : "language: English"); }
        y += 34;
        r.drawTextShadow(CK_FONT_SMALL, (float)p.x, (float)y, tr("Editor language (takes effect immediately)"), skin::TextDim); y += 20; }
    g.endWindow(); }

static void drawBuild(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Build & Package"), A.rBuild, &A.winBuild);
    Rect c = g.contentArea();
    static std::vector<std::string> tabs2;
    if (tabs2.empty()) tabs2 = { tr("Build"), tr("Package") };
    if (buildTab >= (int)tabs2.size()) buildTab = 0;
    g.tabbarDrag(Rect(c.x, c.y, c.w, 22), tabs2, &buildTab);
    int y = c.y + 30;
    if (buildTab == 0) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Build per folder layout (game is not packed into the engine):")); y += 18;
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("scenes/ + assets/ + scripts/ -> build/<game>/ + game.json + script module")); y += 22;
        if (g.button(tr("Check Scripts (diagnostics)"), Rect(c.x, y, 240, 26))) runCheck();
        y += 32;
        if (g.button(tr("Build"), Rect(c.x, y, 240, 28))) actionRunBuild(A);
        y += 34;
        if (!A.checkSummary.empty()) {
            r.drawTextShadow(CK_FONT_UI, (float)c.x, (float)y, A.checkSummary, A.lastDiags.empty() ? skin::OkGreen : skin::ErrorRed); y += 20;
            for (size_t i = 0; i < A.lastDiags.size() && i < 6; ++i) {
                r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y,
                                 fmt("%s:%d: %s", A.lastDiags[i].file.c_str(), A.lastDiags[i].line, A.lastDiags[i].msg.substr(0, 60).c_str()),
                                 skin::ErrorRed); y += 16; } } }
    else {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Package outputs (under project/build/):")); y += 20;
        if (g.button(tr("PnP Zip (Plug & Play)"), Rect(c.x, y, 260, 26))) {
            std::string out = pathJoin(A.editor.proj.buildDir(), A.editor.proj.name + "_PnP.zip");
            std::string log;
            if (A.editor.packagePnP(out, log)) { A.buildLog = log; logOk("PnP zip hazir: " + out); }
            else logErr("PnP paketi basarisiz"); }
        y += 30;
        if (g.button(tr("Steam (steamcmd vdf + content)"), Rect(c.x, y, 260, 26))) {
            std::string log;
            A.editor.packageSteam(pathJoin(A.editor.proj.buildDir(), "paketler"), log);
            A.buildLog = log; }
        y += 30;
        if (g.button(tr("Epic Games Store (manifest)"), Rect(c.x, y, 260, 26))) {
            std::string log;
            A.editor.packageEpic(pathJoin(A.editor.proj.buildDir(), "paketler"), log);
            A.buildLog = log; }
        y += 30;
        if (g.button(tr("GOG (goggame json)"), Rect(c.x, y, 260, 26))) {
            std::string log;
            A.editor.packageGOG(pathJoin(A.editor.proj.buildDir(), "paketler"), log);
            A.buildLog = log; }
        y += 30;
        if (g.button(tr("MS Store (MSIX recipe)"), Rect(c.x, y, 260, 26))) {
            std::string log;
            A.editor.packageMSStore(pathJoin(A.editor.proj.buildDir(), "paketler"), log);
            A.buildLog = log; }
        y += 30;
        if (g.button(tr("Game data as separate .dll / .so"), Rect(c.x, y, 260, 26))) {
            std::string out, log;
            A.editor.packageDataLib(out, log);
            A.buildLog = log; }
        y += 32;
        // log
        Rect lr(c.x, y, c.w, c.y + c.h - y - 4);
        r.drawRect2D((float)lr.x, (float)lr.y, (float)lr.w, (float)lr.h, skin::ConsoleBg);
        r.drawRectOutline2D((float)lr.x, (float)lr.y, (float)lr.w, (float)lr.h, skin::BevelDark, 1);
        r.clipBegin(lr);
        auto ls = split(A.buildLog, '\n');
        int lh = 14;
        int start = std::max(0, (int)ls.size() - (lr.h / lh) + 1);
        for (int i = start; i < (int)ls.size(); ++i)
            r.drawText2D(CK_FONT_SMALL, (float)(lr.x + 4), (float)(lr.y + 2 + (i - start) * lh), ls[i], skin::TextDim);
        r.clipEnd(); }
    g.endWindow(); }

static void drawImport(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    const char* title = A.importMode == IM_FOLDER ? tr("New Folder") :
                        A.importMode == IM_NEWFILE ? tr("New File") :
                        A.importMode == IM_NEWSCENE ? tr("New Scene") :
                        A.importMode == IM_OPENPROJ ? tr("Open Project") : tr("Import File");
    g.beginWindow(title, A.rImport, &A.winImport);
    Rect c = g.contentArea();
    int y = c.y + 4;
    if (A.importMode == IM_FOLDER) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Folder name (inside project):")); y += 16;
        g.textfield(Rect(c.x, y, c.w, 22), &A.tfNewName); y += 30;
        if (g.button(tr("Create"), Rect(c.x, y, 120, 26))) {
            actionNewFolder(A, A.tfNewName);
            A.winImport = false; }
        y += 34; }
    else if (A.importMode == IM_NEWFILE) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("File path (inside project):")); y += 16;
        g.textfield(Rect(c.x, y, c.w, 22), &A.tfNewName); y += 30;
        if (g.button(tr("Create"), Rect(c.x, y, 120, 26))) {
            actionNewFile(A, A.tfNewName);
            A.winImport = false; }
        y += 34; }
    else if (A.importMode == IM_NEWSCENE) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("New scene name:")); y += 16;
        g.textfield(Rect(c.x, y, c.w, 22), &A.tfNewName); y += 30;
        if (g.button(tr("Create Scene"), Rect(c.x, y, 140, 26))) {
            actionNewScene(A, A.tfNewName.empty() ? "yeni_sahne" : A.tfNewName);
            A.winImport = false; }
        y += 34; }
    else if (A.importMode == IM_OPENPROJ) {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Project folder:")); y += 16;
        g.textfield(Rect(c.x, y, c.w, 22), &A.openProjPath); y += 30;
        if (g.button(tr("Open"), Rect(c.x, y, 120, 26))) {
            actionOpenProject(A, A.openProjPath);
            A.winImport = false; }
        y += 34; }
    else {
        r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("External file path (audio: wav/mp3/ogg/m4a/flac, image: png/jpg/bmp):")); y += 16;
        g.textfield(Rect(c.x, y, c.w, 22), &A.tfPath); y += 30;
        if (g.button(tr("Add to Project"), Rect(c.x, y, 140, 26))) {
            actionImportFile(A, A.tfPath);
            A.winImport = false; }
        y += 34; }
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Tip: m4a/flac files are converted to wav automatically (ffmpeg)."), skin::TextDim);
    g.endWindow(); }

static void drawScriptNew(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("New Script (pro mode)"), A.rScriptNew, &A.winScriptNew);
    Rect c = g.contentArea();
    int y = c.y + 4;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Script name:")); y += 16;
    g.textfield(Rect(c.x, y, c.w, 22), &A.tfNewName); y += 28;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Language:")); y += 16;
    std::vector<std::string> langs = { tr("Python (crankpy)"), tr("C++ (module .so)") };
    int lRef = A.scriptLang;
    g.combo(Rect(c.x, y, c.w, 22), langs, &lRef, &g_comboOpen[7]);
    A.scriptLang = lRef; y += 28;
    if (g.button(tr("Create & Open"), Rect(c.x, y, c.w, 26))) {
        std::string rel;
        std::string nm = A.tfNewName.empty() ? "yeni_betik" : A.tfNewName;
        // uzanti ekle
        std::string base = nm;
        if (endsWith(base, ".py") || endsWith(base, ".cpp")) base = base.substr(0, base.find_last_of('.'));
        if (A.editor.newScript(stemOf(base), A.scriptLang == 1 ? "cpp" : "py", &rel)) {
            refreshTree();
            openCodeTab(rel);
            A.winScriptNew = false; } }
    g.endWindow(); }

static void drawNewEntity(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Add Entity"), A.rNewEnt, &A.winNewEntity);
    Rect c = g.contentArea();
    int y = c.y + 4;
    static std::string nm = "yeni_varlik";
    static int ti = 2;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Name")); y += 16;
    g.textfield(Rect(c.x, y, c.w, 22), &nm); y += 26;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Type:")); y += 16;
    std::vector<std::string> types = entTypes();
    int tiRef = ti;
    g.combo(Rect(c.x, y, c.w, 22), types, &tiRef, &g_comboOpen[4]);
    ti = tiRef; y += 26;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, entTypeDesc(types[ti]), skin::TextDim); y += 24;
    if (g.button(tr("Add"), Rect(c.x, y, c.w, 26))) {
        WorldEntity e;
        e.id = A.editScene.nextFreeId();
        e.name = nm.empty() ? types[ti] : nm;
        e.type = types[ti];
        if (e.type == "trigger") { e.kind = "interact"; e.solid = false; e.message = "etkilesim mesaji"; }
        if (e.type == "player_spawn") e.solid = false;
        if (A.dim3D) { e.pos = Vec3(A.camTarget.x, A.camTarget.y, A.camTarget.z); e.size = Vec3(2, 2, 2); }
        else { e.pos = Vec3(A.cam2DX, A.cam2DY, 0); e.size = Vec3(4, 4, 1); }
        A.editScene.ents.push_back(e);
        A.entSel = e.id;
        sceneDirtyFix(A);
        A.winNewEntity = false;
        logOk(fmt(tr("entity added: %s (%s)"), e.name.c_str(), e.type.c_str())); }
    g.endWindow(); }

static void drawImageEditor(AppState& A, WinInput& in) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Image Editor (built-in)"), A.rImg, &A.winImg);
    Rect c = g.contentArea();
    int y = c.y;
    // arac cubugu
    int bx = c.x;
    auto t = [&](const char* label, PixelEditor::Tool tool) { Rect br(bx, y, 90, 22); bool cl = g.button(label, br); bx += 94; return cl; };
    if (t(tr("Pen"), PixelEditor::T_PEN)) A.pix.tool = PixelEditor::T_PEN;
    if (t(tr("Eraser"), PixelEditor::T_ERASER)) A.pix.tool = PixelEditor::T_ERASER;
    if (t(tr("Fill"), PixelEditor::T_FILL)) A.pix.tool = PixelEditor::T_FILL;
    if (t(tr("Pick Color"), PixelEditor::T_PICKER)) A.pix.tool = PixelEditor::T_PICKER;
    if (t(tr("Rect"), PixelEditor::T_RECT)) A.pix.tool = PixelEditor::T_RECT;
    if (g.button(tr("Undo"), Rect(bx, y, 70, 22))) {}
    bx += 74;
    r.drawTextShadow(CK_FONT_SMALL, (float)bx, (float)(y + 4), tr("Source:"), skin::TextDim);
    bx += 54;
    static std::string imgOpenPath;
    g.textfield(Rect(bx, y, 220, 22), &imgOpenPath);
    bx += 224;
    if (g.button(tr("Open"), Rect(bx, y, 50, 22))) {
        std::vector<u8> d;
        if (readFile(imgOpenPath, d) && A.pix.loadPNG(d.data(), d.size())) logOk("resim acildi: " + imgOpenPath);
        else logErr("resim acilamadi: " + imgOpenPath); }
    y += 26;
    // kanvas
    Rect canvas(c.x, y, c.w, c.h - 56);
    WinInput in2 = in;
    if (!g.windowOwnsMouse(A.rImg)) { in2.mousePressed[0] = in2.mouseReleased[0] = in2.mouseDown[0] = false; }
    A.pix.draw(r, g, canvas, in2);
    y += canvas.h + 4;
    // alt bar
    static std::string savePath = "assets/images/yeni.png";
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)(y + 4), tr("save:"), skin::TextDim);
    g.textfield(Rect(c.x + 52, y, 240, 22), &savePath);
    if (g.button(tr("Save PNG"), Rect(c.x + 300, y, 110, 22))) {
        if (A.pix.savePNG(A.editor.absOf(savePath))) { logOk("kaydedildi: " + savePath); refreshTree(); }
        else logErr("kaydedilemedi"); }
    if (g.button(tr("New 32"), Rect(c.x + 416, y, 80, 22))) A.pix.newCanvas(32, 32);
    if (g.button(tr("New 64"), Rect(c.x + 500, y, 80, 22))) A.pix.newCanvas(64, 64);
    g.endWindow(); }

static void drawSoundEditor(AppState& A, WinInput& in) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Sound Editor (built-in)"), A.rSound, &A.winSound);
    Rect c = g.contentArea();
    int y = c.y;
    // ses listesi + ac
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)y, tr("Project sounds:"), skin::TextDim);
    std::vector<std::string> sounds;
    for (auto& t2 : A.tree) if (startsWith(t2, "assets/audio/") && extOf(t2) != "") sounds.push_back(t2);
    if (g.listbox(Rect(c.x, y + 16, 240, 90), sounds, &A.sndSel)) {
        if (A.sndSel >= 0 && A.sndSel < (int)sounds.size())
            A.snd.loadFile(A.editor.absOf(sounds[A.sndSel]), &A.audio); }
    int bx = c.x + 250;
    if (g.button(tr("Play Waveform"), Rect(bx, y, 150, 24))) A.snd.play(&A.audio);
    if (g.button(tr("Stop"), Rect(bx + 154, y, 80, 24))) A.snd.stop(&A.audio);
    y += 110;
    // dalga formu
    Rect wave(c.x, y, c.w, c.h - y - 46);
    WinInput in3 = in;
    if (!g.windowOwnsMouse(A.rSound)) { in3.mousePressed[0] = in3.mouseReleased[0] = in3.mouseDown[0] = false; }
    A.snd.draw(r, g, wave, in3);
    y += wave.h + 4;
    // islemler
    static float gain = 1.0f;
    r.drawTextShadow(CK_FONT_SMALL, (float)c.x, (float)(y + 4), fmt(tr("gain: %.2f"), (double)gain).c_str(), skin::TextDim);
    g.slider(Rect(c.x + 70, y, 160, 18), &gain, 0.1f, 3.0f);
    if (g.button(tr("Apply"), Rect(c.x + 240, y, 80, 22))) A.snd.applyGain(gain);
    if (g.button(tr("Fade In"), Rect(c.x + 326, y, 80, 22))) A.snd.applyFade(false);
    if (g.button(tr("Fade Out"), Rect(c.x + 410, y, 84, 22))) A.snd.applyFade(true);
    if (g.button(tr("Trim to Selection"), Rect(c.x + 500, y, 110, 22))) A.snd.trimToSelection();
    static std::string saveWavPath = "assets/audio/duzenlenmis.wav";
    g.textfield(Rect(c.x + 620, y, 200, 22), &saveWavPath);
    if (g.button(tr("Save Wav"), Rect(c.x + 826, y, 100, 22))) {
        A.snd.saveWav(A.editor.absOf(saveWavPath));
        logOk(tr("saved: ") + saveWavPath); refreshTree(); }
    g.endWindow(); }

static void drawAbout(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("About Crank Engine"), A.rAbout, &A.winAbout);
    Rect c = g.contentArea();
    g.drawIcon("logos/crank_engine", (float)(c.x + c.w / 2 - 32), (float)c.y, 64);
    int y = c.y + 70;
    r.drawTextShadow(CK_FONT_TITLE, (float)(c.x + c.w / 2), (float)y, "CRANK ENGINE 1.0", skin::Accent, CK_ALIGN_CENTER); y += 26;
    r.drawTextShadow(CK_FONT_SMALL, (float)(c.x + c.w / 2), (float)y, tr("GoldSrc spirited, OpenGL based open game engine"), skin::Text, CK_ALIGN_CENTER); y += 18;
    r.drawTextShadow(CK_FONT_SMALL, (float)(c.x + c.w / 2), (float)y, "CLI + GUI | 2D/3D | frustum culling | trigger sistemleri", skin::TextDim, CK_ALIGN_CENTER); y += 18;
    r.drawTextShadow(CK_FONT_SMALL, (float)(c.x + c.w / 2), (float)y, "PnP / Steam / Epic / GOG / MS Store paketleme | .so/.dll", skin::TextDim, CK_ALIGN_CENTER); y += 18;
    r.drawTextShadow(CK_FONT_SMALL, (float)(c.x + c.w / 2), (float)y, tr("License: Kivibubi Public License (LICENSE.md)"), skin::TextDim, CK_ALIGN_CENTER);
    g.endWindow(); }

static void drawHelp(AppState& A) {
    Gui& g = A.gui;
    Renderer& r = A.renderer;
    g.beginWindow(tr("Keyboard Guide"), A.rHelp, &A.winHelp);
    Rect c = g.contentArea();
    static const char* lines[] = {
        tr("EDITOR:"),
        tr("  F5              run / stop game"),
        tr("  ESC             stop game (while running)"),
        tr("  Ctrl+Z          undo in image editor"),
        tr("  Mouse wheel     viewport zoom"),
        tr("  LMB drag        rotate 3D camera / select 2D entity"),
        "",
        tr("GAME (3D):"),
        tr("  W A S D         move (rebindable in Preferences)"),
        tr("  Mouse           look (sensitivity: Preferences)"),
        tr("  Space           jump"),
        tr("  E               interact (orange boxes)"),
        tr("  Shift           run"),
        "",
        tr("GAME (2D):"),
        tr("  A / D or arrows move, Space jump, E interact"),
        "",
        tr("TRIGGERS:"),
        tr("  level_start  level start (blue box)"),
        tr("  level_end    finish level (orange box, next scene)"),
        tr("  collect      collectible (yellow, score)"),
        tr("  interact     interact box with E"),
        tr("  sound_zone   plays sound on enter"),
        tr("  script       pro mode script event"),
        "",
        tr("COMMAND LINE (run_cli.sh):"),
        "  ./crank_cli new <ad> --mode pro --dim 3d",
        "  ./crank_cli build && ./crank_cli package pnp",
        "  ./crank_cli run" };
    int y = c.y;
    for (const char* l : lines) {
        bool head = l && l[0] && isupper((unsigned char)l[0]) && strchr(l, ' ') == nullptr;
        r.drawTextShadow(CK_FONT_UI, (float)c.x, (float)y, l ? l : "", head ? skin::Accent : skin::Text);
        y += 17; }
    g.endWindow(); }

// ---------------- disa acilan cizim ----------------
// pencereler (ana menude de cizilir: sihirbaz, proje ac, guncellestirmeler...)
void drawAppWindows(AppState& A, WinInput& in) {
    if (A.winWizard) drawWizard(A);
    if (A.winPrefs) drawPrefs(A);
    if (A.winBuild) drawBuild(A);
    if (A.winImport) drawImport(A);
    if (A.winScriptNew) drawScriptNew(A);
    if (A.winNewEntity) drawNewEntity(A);
    if (A.winImg) drawImageEditor(A, in);
    if (A.winSound) drawSoundEditor(A, in);
    if (A.winAbout) drawAbout(A);
    if (A.winHelp) drawHelp(A);
    if (A.winUpdates) drawUpdates(A);
    if (A.winLang) drawLangAsk(A);
    (void)in; }

// editor: alt panel (konsol/kod/diyalog) + tum pencereler
void drawDialogs(AppState& A, WinInput& in) {
    drawBottomPanel(A, in);
    drawAppWindows(A, in); }

} // namespace ckapp
