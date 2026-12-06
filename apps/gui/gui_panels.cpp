// ============================================================
//  CRANK ENGINE - GUI: menuler, arac cubugu, paneller, diyaloglar
// ============================================================
#include "gui_actions.h"

namespace ckapp {
using namespace ck;
void applyProjectCursor(AppState& A);   // main.cpp'de (proje imleci)

static double g_lastClickT = 0;
static int g_lastClickIdx = -1;
bool g_comboOpen[8] = { false };

// sahne degisikligi isaretle + otomatik kaydet (ileri bildirim)
void sceneDirtyFix(AppState& A);

// cift tik algilama
bool listActivated(bool changed, int idx) {
    double now = monoMs();
    bool activate = false;
    if (changed) {
        if (idx == g_lastClickIdx && now - g_lastClickT < 450) activate = true;
        g_lastClickIdx = idx;
        g_lastClickT = now; }
    return activate; }

// ---------------- menu eylemleri ----------------
void actionNewProject(AppState& A) { A.winWizard = true; }
void actionOpenProject(AppState& A, const std::string& dir) {
    stopPlay();
    A.tabs.clear(); A.activeTab = -1; A.dtab.open = false;
    if (A.editor.openProject(dir)) openProjectFinish(A);
    else logErr(tr("project could not be opened: ") + dir); }
void actionSaveAll(AppState& A) {
    if (!A.editor.proj.loaded) return;
    saveSceneFile();
    for (size_t i = 0; i < A.tabs.size(); ++i) saveCodeTab((int)i);
    A.editor.saveProject();
    logOk(tr("project saved")); }
void actionImportFile(AppState& A, const std::string& src) {
    std::string rel, info;
    if (A.editor.importFile(src, &rel, &info)) {
        logOk(fmt(tr("added: %s (%s)"), rel.c_str(), info.c_str()));
        refreshTree();
        if (extOf(rel) == "cpp" || extOf(rel) == "py") openCodeTab(rel); }
    else logErr(tr("could not add: ") + src); }
void actionNewFolder(AppState& A, const std::string& name) {
    if (A.editor.makeFolder(name)) { logOk(tr("folder created: ") + name); refreshTree(); } }
void actionNewFile(AppState& A, const std::string& name) {
    if (A.editor.createFile(name, "")) { logOk(tr("file created: ") + name); refreshTree(); openCodeTab(name); } }
void actionDeleteSelected(AppState& A) {
    if (A.treeSel < 0 || A.treeSel >= (int)A.tree.size()) return;
    std::string rel = A.tree[A.treeSel];
    if (A.editor.deletePathRel(rel)) { logOk(tr("deleted: ") + rel); refreshTree(); } }
void actionNewScene(AppState& A, const std::string& name) {
    std::string rel;
    if (A.editor.newScene(name, A.editor.proj.dimension, &rel)) { logOk(tr("scene created: ") + rel); refreshTree(); openSceneFile(rel); } }
void actionRunBuild(AppState& A) {
    std::string outDir, log;
    if (A.editor.buildGame(outDir, log)) { A.buildLog = log; A.buildOutDir = outDir; logOk(tr("build complete: ") + outDir); }
    else { A.buildLog = log + A.editor.lastLog; logErr(tr("build failed")); } }

// ---------------- menu + arac cubugu ----------------
void drawMenuAndToolbar(AppState& A, WinInput& in) {
    Renderer& r = A.renderer;
    Gui& g = A.gui;
    // menu bar
    r.drawRect2D(0, 0, (float)A.screenW, 26, skin::PanelLight);
    r.drawRect2D(0, 24, (float)A.screenW, 2, skin::BevelDark);
    // logo
    g.drawIcon("logos/crank_engine", 4, 3, 20);
    const char* menus[] = { tr("File"), tr("Edit"), tr("Assets"), tr("Scene"), tr("Workspace"), tr("Help") };
    int mn = (int)(sizeof(menus) / sizeof(menus[0]));
    int x = 30;
    for (int i = 0; i < mn; ++i) {
        Rect mi(x, 2, (int)r.textSize(CK_FONT_UI, menus[i]).x + 18, 22);
        bool hot = g.mouseIn(mi);
        if (A.menu.openIdx == i) r.drawRect2D((float)mi.x, (float)mi.y, (float)mi.w, (float)mi.h, skin::BtnPress);
        else if (hot) r.drawRect2D((float)mi.x, (float)mi.y, (float)mi.w, (float)mi.h, skin::BtnHover);
        r.drawTextShadow(CK_FONT_UI, (float)(mi.x + 9), (float)(mi.y + 3), menus[i], skin::Text);
        if (g.mousePressed(WMB_LEFT) && hot) {
            A.menu.openIdx = (A.menu.openIdx == i ? -1 : i);
            g.playClick(0); }
        // acik menu ogelerini kaydet (cizim kare sonunda her seyin ustunde yapilir)
        if (A.menu.openIdx == i) {
            A.menu.x0 = mi.x;
            switch (i) {
                case 0: A.menu.items = { tr("New Project (Wizard)..."), tr("Open Project..."), tr("Save (Project+Scene+Code)"), "-", tr("Main Menu"), tr("Quit") }; break;
                case 1: A.menu.items = { tr("Preferences (Mouse/Audio/Video)") }; break;
                case 2: A.menu.items = { tr("New Folder"), tr("Import File..."), tr("New File"), tr("New Script..."), "-", tr("Delete") }; break;
                case 3: A.menu.items = { tr("New Scene"), tr("Save Scene"), "-", tr("Run Game (F5)"), tr("Stop Game (ESC)") }; break;
                case 4: A.menu.items = { tr("2D Workspace"), tr("3D Workspace") }; break;
                case 5: A.menu.items = { tr("Keyboard Guide"), tr("About") }; break; } }
        x += mi.w + 4; }
    if (A.menu.openIdx >= 0) g.beginModal();   // menu acik: alttaki buton/panel/viewport tiklamasi yutulur
    // --- arac cubugu ---
    int ty = 26;
    r.drawRect2D(0, (float)ty, (float)A.screenW, 46, skin::PanelBg);
    r.drawRect2D(0, (float)(ty + 44), (float)A.screenW, 2, skin::BevelDark);
    int bx = 8;
    auto tbtn = [&](const char* icon, const char* tip, bool active) -> bool {
        Rect br(bx, ty + 6, 34, 34);
        bool clicked = g.iconButton(icon, br, tip);
        if (active) r.drawRectOutline2D((float)br.x, (float)br.y, (float)br.w, (float)br.h, skin::Accent, 1);
        bx += 38;
        return clicked; };
    auto tsep = [&]() { r.drawRect2D((float)bx, (float)(ty + 8), 2, 30, skin::BevelDark); bx += 10; };
    if (tbtn("ui/add", tr("New Project (Wizard)"), false)) A.winWizard = true;
    if (tbtn("dialog/dialog", tr("Open Project"), false)) { A.winWizard = false; A.importMode = IM_OPENPROJ; A.openProjPath = homeDir() + "/crank_projeler"; A.winImport = true; }
    if (tbtn("dialog/add_dialog", tr("Save All (project+scene+code)"), false)) actionSaveAll(A);
    tsep();
    if (tbtn(A.playing ? "ui/stop" : "ui/start", tr("Run Game (F5) / Stop (ESC)"), A.playing)) {
        if (A.playing) stopPlay(); else startPlay(); }
    if (tbtn("ui/building", tr("Build (per folder layout)"), false)) { A.winBuild = true; actionRunBuild(A); }
    if (tbtn("ui/next", tr("Package (PnP/Steam/Epic/GOG/MS Store)"), false)) A.winBuild = true;
    tsep();
    if (tbtn("ui/konsol", tr("Console"), A.activeTab == -1)) { A.activeTab = -1; }
    if (tbtn("ui/info", tr("Preferences"), A.winPrefs)) A.winPrefs = true;
    if (tbtn("audio/headphone", A.editor.proj.prefs.sounds ? tr("Sounds: ON (click to turn off)") : tr("Sounds: OFF"),
             A.editor.proj.prefs.sounds)) {
        A.editor.proj.prefs.sounds = !A.editor.proj.prefs.sounds;
        A.audio.setEnabled(A.editor.proj.prefs.sounds);
        A.editor.savePrefs();
        logMsg(CK_LOG_OK, A.editor.proj.prefs.sounds ? tr("sounds on") : tr("sounds off")); }
    // 2D/3D gosterge
    r.drawRect2D((float)(A.screenW - 150), (float)(ty + 8), 140, 32, skin::PanelDark);
    r.drawTextShadow(CK_FONT_UI, (float)(A.screenW - 140), (float)(ty + 12),
                     A.dim3D ? tr("3D Workspace ") : tr("2D Workspace "), skin::Accent); }

// ---------------- paneller (sol, sag, alt) ----------------
void drawPanels(AppState& A, WinInput& in) {
    Renderer& r = A.renderer;
    Gui& g = A.gui;
    int topH = 72;
    int leftW = 260, rightW = 280, bottomH = 190;
    int panelH = A.screenH - topH - 24;
    int midH = panelH - bottomH;

    // ---------- SOL PANEL ----------
    Rect left(0, topH, leftW, midH);
    r.drawRect2D(0, (float)topH, (float)leftW, (float)midH, skin::PanelBg);
    r.drawRect2D((float)(leftW - 2), (float)topH, 2, (float)midH, skin::BevelDark);
    // sekmeler (kalici sira + surukle-sirala)
    static std::vector<std::string> lt;
    if (lt.empty()) lt = { tr("Hierarchy"), tr("Assets"), tr("Add"), tr("UV Editor"), tr("Triangles") };
    if (A.leftTab >= (int)lt.size()) A.leftTab = 0;
    Rect ltBar(0, topH, leftW, 24);
    g.tabbarDrag(ltBar, lt, &A.leftTab);
    Rect listArea(6, topH + 30, leftW - 12, midH - 58);
    if (A.leftTab == 2) {
        // ---- Ekle: hizli nesne paleti ----
        Rect pa(6, topH + 30, leftW - 12, midH - 58);
        r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)pa.y, tr("Quick add: click an object to place it at the camera target."), skin::TextDim);
        int py = pa.y + 22;
        struct Quick { const char* type; const char* kind; const char* icon; const char* label; };
        static const Quick quicks[] = {
            { "prop", "", "ui/add", "Cube (prop)" },
            { "sprite", "", "dialog/dialog", "Sprite" },
            { "walker", "", "ui/next", "Walker (enemy)" },
            { "npc", "", "ui/info", "NPC (dialog)" },
            { "player_spawn", "", "ui/start", "Player Spawn" },
            { "trigger", "interact", "ui/cross", "Trigger: Interact" },
            { "trigger", "collect", "ui/building", "Trigger: Collect" },
            { "trigger", "level_start", "ui/stop", "Trigger: Level Start" },
            { "trigger", "level_end", "ui/stop", "Trigger: Level End" },
            { "trigger", "sound_zone", "audio/headphone", "Trigger: Sound Zone" },
            { "trigger", "script", "script/script", "Trigger: Script" },
            { "text", "", "script/add_script", "Text (2D)" }, };
        for (auto& q : quicks) {
            Rect br(pa.x, py, pa.w, 24);
            bool hot = g.mouseIn(br);
            r.drawRect2D((float)br.x, (float)br.y, (float)br.w, (float)br.h, hot ? skin::BtnHover : skin::BtnFace);
            r.drawRectOutline2D((float)br.x, (float)br.y, (float)br.w, (float)br.h, skin::BevelDark, 1);
            g.drawIcon(q.icon, (float)(br.x + 4), (float)(br.y + 4), 16);
            r.drawTextShadow(CK_FONT_UI, (float)(br.x + 26), (float)(br.y + 5), tr(q.label), skin::Text);
            if (hot && g.mousePressed(WMB_LEFT)) { addEntityQuick(A, q.type, q.kind); g.playClick(0); }
            py += 28; } }
    else if (A.leftTab == 3) {
        // ---- UV editor (secili varlik) ----
        Rect pa(6, topH + 30, leftW - 12, midH - 58);
        WorldEntity* ue = A.entSel >= 0 ? A.editScene.find(A.entSel) : nullptr;
        if (!ue) { r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)pa.y, tr("Select an entity to edit its UVs."), skin::TextDim); }
        else if (ue->type != "sprite") {
            r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)pa.y, tr("This entity type has no UV texture (colored box)."), skin::TextDim);
            r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)(pa.y + 18), fmt("[%s] %s", ue->type.c_str(), ue->name.c_str()).c_str(), skin::TextDim); }
        else {
            r.drawTextShadow(CK_FONT_UI, (float)pa.x, (float)pa.y, fmt("%s: %s", tr("UV Editor"), ue->name.c_str()).c_str(), skin::Accent);
            int uy = pa.y + 22;
            auto uvRow = [&](const char* lbl, float* a, float* b, float mn, float mx) {
                r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)uy, lbl, skin::TextDim); uy += 14;
                g.slider(Rect(pa.x, uy, (pa.w - 8) / 2, 16), a, mn, mx);
                g.slider(Rect(pa.x + (pa.w - 8) / 2 + 8, uy, (pa.w - 8) / 2, 16), b, mn, mx);
                uy += 22; };
            uvRow(tr("UV offset U / V"), &ue->uvU, &ue->uvV, -4.0f, 4.0f);
            uvRow(tr("UV scale U / V"), &ue->uvS, &ue->uvT, 0.1f, 8.0f);
            sceneDirtyFix(A);
            r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)uy, tr("Sprites use UV offset/scale from the entity."), skin::TextDim); uy += 16;
            // onizleme: uv bolgeli sprite
            RTexture t;
            std::string full = A.editor.absOf(ue->sprite);
            static std::map<std::string, RTexture> uvcache;
            auto it = uvcache.find(full);
            if (it == uvcache.end()) { std::vector<u8> d; if (readFile(full, d)) t = A.renderer.textureLoadPNG(d.data(), d.size()); uvcache[full] = t; }
            else t = it->second;
            if (t.valid) {
                Rect pv(pa.x, uy, 120, 120);
                A.renderer.drawRect2D((float)pv.x, (float)pv.y, (float)pv.w, (float)pv.h, skin::ConsoleBg);
                A.renderer.drawSpriteRect2D(t, (float)pv.x, (float)pv.y, (float)pv.w, (float)pv.h,
                                            ue->uvU * 0.25f, ue->uvV * 0.25f,
                                            ue->uvU * 0.25f + 1.0f / ue->uvS, ue->uvV * 0.25f + 1.0f / ue->uvT);
                A.renderer.drawRectOutline2D((float)pv.x, (float)pv.y, (float)pv.w, (float)pv.h, skin::BevelDark, 1); } } }
    else if (A.leftTab == 4) {
        // ---- Ucgenler: tel kafes + istatistik ----
        Rect pa(6, topH + 30, leftW - 12, midH - 58);
        r.drawTextShadow(CK_FONT_UI, (float)pa.x, (float)pa.y, tr("Triangles"), skin::Accent);
        bool wf = A.wireframe;
        if (g.checkbox(tr("Wireframe: show triangles"), Rect(pa.x, pa.y + 24, pa.w, 20), &wf)) {
            A.wireframe = wf;
            logOk(wf ? tr("Wireframe ON - polygons render as lines") : tr("Wireframe OFF")); }
        int ty2 = pa.y + 52;
        r.drawTextShadow(CK_FONT_MONO, (float)pa.x, (float)ty2, fmt("tri: %d", A.renderer.stats.tris).c_str(), skin::OkGreen); ty2 += 16;
        r.drawTextShadow(CK_FONT_MONO, (float)pa.x, (float)ty2, fmt("drawn: %d", A.renderer.stats.drawn).c_str(), skin::Text); ty2 += 16;
        r.drawTextShadow(CK_FONT_MONO, (float)pa.x, (float)ty2, fmt("culled: %d", A.renderer.stats.culled).c_str(), skin::Text); ty2 += 16;
        r.drawTextShadow(CK_FONT_MONO, (float)pa.x, (float)ty2, fmt("drawCalls: %d", A.renderer.stats.drawCalls).c_str(), skin::Text); ty2 += 16;
        r.drawTextShadow(CK_FONT_SMALL, (float)pa.x, (float)(ty2 + 6), tr("Wireframe ON - polygons render as lines"), skin::TextDim); }
    else if (A.leftTab == 0) {
        // hiyerarsi: varlik listesi
        std::vector<std::string> items;
        for (auto& e : A.editScene.ents) {
            std::string icon = e.type == "trigger" ? "T" : e.type == "player_spawn" ? "S" : e.type == "walker" ? "W" : e.type == "sprite" ? "G" : e.type == "text" ? "Y" : e.type == "npc" ? "N" : "K";
            items.push_back(fmt("[%s] %s (%s)", icon.c_str(), e.name.c_str(), e.type.c_str())); }
        int sel = -1;
        for (size_t i = 0; i < A.editScene.ents.size(); ++i)
            if (A.editScene.ents[i].id == A.entSel) sel = (int)i;
        int selRef = sel < 0 ? 0 : sel;
        bool ch = g.listbox(listArea, items, &selRef, &A.consoleScroll);
        if (ch && selRef < (int)A.editScene.ents.size()) A.entSel = A.editScene.ents[selRef].id;
        if (listActivated(ch, selRef)) A.entSel = selRef >= 0 && selRef < (int)A.editScene.ents.size() ? A.editScene.ents[selRef].id : -1;
    } else {
        // varliklar: proje agaci
        if (g.listbox(listArea, A.tree, &A.treeSel, &A.consoleScroll)) {}
        if (listActivated(A.treeSel >= 0, A.treeSel) && A.treeSel >= 0 && A.treeSel < (int)A.tree.size()) {
            std::string rel = A.tree[A.treeSel];
            std::string ext = extOf(rel);
            if (endsWith(rel, "/")) logDev("klasor: " + rel);
            else if (ext == "cscene") openSceneFile(rel);
            else if (ext == "dialog") openDialogTab(rel);
            else if (ext == "cpp" || ext == "py" || ext == "txt" || ext == "json" || ext == "md" || ext == "ini") openCodeTab(rel);
            else if (ext == "png" || ext == "jpg") {
                A.winImg = true;
                std::vector<u8> d;
                if (readFile(A.editor.absOf(rel), d)) A.pix.loadPNG(d.data(), d.size());
                A.imgSavePath = rel; }
            else if (ext == "wav" || ext == "mp3" || ext == "ogg" || ext == "m4a") {
                A.winSound = true;
                A.snd.loadFile(A.editor.absOf(rel), &A.audio); } } }
    // varlik arac cubugu
    Rect ltools(6, topH + midH - 26, leftW - 12, 24);
    int bx = ltools.x;
    auto ib = [&](const char* icon, const char* tip) { Rect br(bx, ltools.y, 22, 22); bool c = g.iconButton(icon, br, tip); bx += 26; return c; };
    if (ib("ui/add", tr("New Folder (add)")) && A.leftTab != 2) { A.tfNewName = "yeni_klasor"; A.winImport = true; A.importMode = IM_FOLDER; }
    if (ib("dialog/dialog", tr("Import File")) && A.leftTab != 2) { A.tfPath = ""; A.winImport = true; A.importMode = IM_FILE; }
    if (ib("dialog/add_dialog", tr("New File (add)")) && A.leftTab != 2) { A.tfNewName = "assets/yeni.txt"; A.importMode = IM_NEWFILE; A.winImport = true; }
    if (ib("script/add_script", tr("New Script"))) { A.winScriptNew = true; }
    if (ib("ui/cross", tr("Delete")) && A.leftTab < 2) actionDeleteSelected(A);
    // sahne suresi bilgisi
    r.drawTextShadow(CK_FONT_SMALL, 8, (float)(topH + midH - 26), "", skin::TextDim);

    // ---------- SAG PANEL (Inspector) ----------
    Rect right(A.screenW - rightW, topH, rightW, midH);
    r.drawRect2D((float)right.x, (float)right.y, (float)right.w, (float)midH, skin::PanelBg);
    r.drawRect2D((float)right.x, (float)right.y, 2, (float)midH, skin::BevelDark);
    r.drawRect2D((float)right.x, (float)right.y, (float)right.w, 24, skin::PanelLight);
    r.drawTextShadow(CK_FONT_TITLE, (float)(right.x + 8), (float)(right.y + 4), tr("Inspector"), skin::Text);
    Rect ins(right.x + 8, right.y + 32, rightW - 16, midH - 40);
    WorldEntity* se = A.entSel >= 0 ? A.editScene.find(A.entSel) : nullptr;
    int y = ins.y;
    auto rowLabel = [&](const std::string& s) { r.drawTextShadow(CK_FONT_SMALL, (float)ins.x, (float)y, s, skin::TextDim); y += 14; };
    auto rowTf = [&](std::string* v, const char* lbl) -> bool {
        rowLabel(lbl);
        Rect tfR(ins.x, y, ins.w, 20);
        bool ch = g.textfield(tfR, v);
        y += 24;
        return ch; };
    if (se) {
        // varlik inspector
        r.drawTextShadow(CK_FONT_UI, (float)ins.x, (float)y, fmt(tr("entity #%d"), se->id), skin::Accent); y += 20;
        if (rowTf(&se->name, tr("Name"))) sceneDirtyFix(A);
        if (se->type == "trigger") {
            rowLabel(tr("trigger type"));
            Rect cr(ins.x, y, ins.w, 22);
            std::vector<std::string> kinds = triggerKinds();
            int ki = 0;
            for (size_t i = 0; i < kinds.size(); ++i) if (kinds[i] == se->kind) ki = (int)i;
            int kRef = ki;
            if (g.combo(cr, kinds, &kRef, &g_comboOpen[0])) { se->kind = kinds[kRef]; sceneDirtyFix(A); }
            y += 26; }
        static char px[32], py[32], pz[32], sx[32], sy[32], sz[32], ry[32], hex[16], sc[16], spd[16], rng[16];
        auto sync = [&]() {
            snprintf(px, 32, "%.2f", se->pos.x); snprintf(py, 32, "%.2f", se->pos.y); snprintf(pz, 32, "%.2f", se->pos.z);
            snprintf(sx, 32, "%.2f", se->size.x); snprintf(sy, 32, "%.2f", se->size.y); snprintf(sz, 32, "%.2f", se->size.z);
            snprintf(ry, 32, "%.1f", se->rot.y);
            snprintf(hex, 16, "#%02x%02x%02x", (int)(se->color.r * 255), (int)(se->color.g * 255), (int)(se->color.b * 255));
            snprintf(sc, 16, "%g", (double)se->score); snprintf(spd, 16, "%g", (double)se->speed); snprintf(rng, 16, "%g", (double)se->range); };
        static bool synced = false; static int syncedId = -1;
        if (!synced || syncedId != se->id) { sync(); synced = true; syncedId = se->id; }
        // konum
        rowLabel(tr("Position x / y / z"));
        {
            std::string vx = px, vy = py, vz = pz;
            int w3 = (ins.w - 12) / 3;
            Rect r1(ins.x, y, w3, 20), r2(ins.x + w3 + 6, y, w3, 20), r3(ins.x + 2 * (w3 + 6), y, w3, 20);
            bool c1 = g.textfield(r1, &vx), c2 = g.textfield(r2, &vy), c3 = g.textfield(r3, &vz);
            if (c1 || c2 || c3) {
                se->pos = Vec3((float)toDouble(vx, se->pos.x), (float)toDouble(vy, se->pos.y), (float)toDouble(vz, se->pos.z));
                sync(); sceneDirtyFix(A); }
            y += 24; }
        rowLabel(tr("Size x / y / z"));
        {
            std::string vx = sx, vy = sy, vz = sz;
            int w3 = (ins.w - 12) / 3;
            Rect r1(ins.x, y, w3, 20), r2(ins.x + w3 + 6, y, w3, 20), r3(ins.x + 2 * (w3 + 6), y, w3, 20);
            bool cc = g.textfield(r1, &vx) | g.textfield(r2, &vy) | g.textfield(r3, &vz);
            if (cc) {
                se->size = Vec3((float)toDouble(vx, se->size.x), (float)toDouble(vy, se->size.y), (float)toDouble(vz, se->size.z));
                sync(); sceneDirtyFix(A); }
            y += 24; }
        if (se->type == "player_spawn" || se->type == "walker") {
            rowLabel(tr("Rotation (yaw)"));
            std::string vr = ry;
            if (g.textfield(Rect(ins.x, y, 90, 20), &vr)) { se->rot.y = (float)toDouble(vr, se->rot.y); sync(); sceneDirtyFix(A); }
            y += 24; }
        if (se->type == "trigger" || se->type == "text" || se->type == "npc") {
            std::string msg = se->message;
            if (rowTf(&msg, se->type == "npc" ? tr("first line if no file (message)") :
                     se->type == "trigger" ? tr("message (level start/end...)") : tr("text"))) { se->message = msg; sceneDirtyFix(A); } }
        if (se->type == "npc") {
            rowLabel(tr("dialog file (text)"));
            std::vector<std::string> dgs = { tr("(use message line)") };
            for (auto& t : A.tree) if (startsWith(t, "assets/dialogs/") && extOf(t) == "dialog") dgs.push_back(t);
            int di2 = 0;
            for (size_t i = 0; i < dgs.size(); ++i) if (dgs[i] == se->dialog) di2 = (int)i;
            int diRef2 = di2;
            if (g.combo(Rect(ins.x, y, ins.w, 22), dgs, &diRef2, &g_comboOpen[6])) { se->dialog = diRef2 == 0 ? "" : dgs[diRef2]; sceneDirtyFix(A); }
            y += 26;
            if (g.button(tr("New Dialog File"), Rect(ins.x, y, ins.w, 24))) {
                std::string rel;
                std::string nm = se->name.empty() ? "diyalog" : stemOf(se->name);
                if (A.editor.newDialog(nm, &rel)) { se->dialog = rel; sceneDirtyFix(A); refreshTree();
                    openDialogTab(rel); logOk("diyalog olusturuldu: " + rel); } }
            y += 28; }
        if (se->type == "text") {
            std::string tx = se->text;
            if (rowTf(&tx, "metin")) { se->text = tx; sceneDirtyFix(A); } }
        if (se->type == "trigger") {
            std::string nx = se->next;
            if (rowTf(&nx, tr("next scene (for level_end)"))) { se->next = nx; sceneDirtyFix(A); }
            // ses secimi
            rowLabel(tr("sound (optional)"));
            std::vector<std::string> sounds = { tr("(none)") };
            for (auto& t : A.tree) if (startsWith(t, "assets/audio/") && extOf(t) != "") sounds.push_back(t);
            int si = 0;
            for (size_t i = 0; i < sounds.size(); ++i) if (sounds[i] == se->sound) si = (int)i;
            int siRef = si;
            if (g.combo(Rect(ins.x, y, ins.w, 22), sounds, &siRef, &g_comboOpen[1])) { se->sound = siRef == 0 ? "" : sounds[siRef]; sceneDirtyFix(A); }
            y += 26; }
        if (se->type == "sprite") {
            rowLabel(tr("image (assets/images)"));
            std::vector<std::string> imgs = { tr("(none)") };
            for (auto& t : A.tree) if (startsWith(t, "assets/images/") && extOf(t) != "") imgs.push_back(t);
            int ii = 0;
            for (size_t i = 0; i < imgs.size(); ++i) if (imgs[i] == se->sprite) ii = (int)i;
            int iiRef = ii;
            if (g.combo(Rect(ins.x, y, ins.w, 22), imgs, &iiRef, &g_comboOpen[2])) { se->sprite = iiRef == 0 ? "" : imgs[iiRef]; sceneDirtyFix(A); }
            y += 26; }
        if (se->type == "trigger" && se->kind == "collect") {
            rowLabel(tr("score"));
            std::string vs = sc;
            if (g.textfield(Rect(ins.x, y, 90, 20), &vs)) { se->score = (float)toDouble(vs, se->score); sync(); sceneDirtyFix(A); }
            y += 24; }
        if (se->type == "walker") {
            rowLabel(tr("speed / range"));
            std::string v1 = spd, v2 = rng;
            if (g.textfield(Rect(ins.x, y, 90, 20), &v1) | g.textfield(Rect(ins.x + 100, y, 90, 20), &v2)) {
                se->speed = (float)toDouble(v1, se->speed); se->range = (float)toDouble(v2, se->range);
                sync(); sceneDirtyFix(A); }
            y += 24; }
        if (se->type == "prop" || se->type == "walker" || se->type == "trigger" || se->type == "text") {
            rowLabel(tr("Color (hex)"));
            std::string vh = hex;
            if (g.textfield(Rect(ins.x, y, 110, 20), &vh)) {
                std::string t = vh; if (!t.empty() && t[0] == '#') t = t.substr(1);
                unsigned v = (unsigned)strtoul(t.c_str(), nullptr, 16);
                se->color = Color::fromHex(v); sync(); sceneDirtyFix(A); }
            y += 24; }
        bool solid = se->solid, vis = se->visible;
        if (g.checkbox(tr("Solid (collision)"), Rect(ins.x, y, ins.w, 20), &solid)) { se->solid = solid; sceneDirtyFix(A); }
        y += 22;
        if (g.checkbox(tr("Visible"), Rect(ins.x, y, ins.w, 20), &vis)) { se->visible = vis; sceneDirtyFix(A); }
        y += 26;
        if (g.button(tr("Delete Entity"), Rect(ins.x, y, ins.w, 26))) {
            for (auto it = A.editScene.ents.begin(); it != A.editScene.ents.end(); ++it)
                if (it->id == se->id) { A.editScene.ents.erase(it); break; }
            A.entSel = -1; sceneDirtyFix(A); }
    } else {
        // sahne inspector
        r.drawTextShadow(CK_FONT_UI, (float)ins.x, (float)y, tr("Scene"), skin::Accent); y += 20;
        std::string nm = A.editScene.name;
        if (rowTf(&nm, tr("Scene name"))) { A.editScene.name = nm; sceneDirtyFix(A); }
        rowLabel(tr("Dimension"));
        std::vector<std::string> dims = { "3d", "2d" };
        int di = A.editScene.dimension == "2d" ? 1 : 0;
        int diRef = di;
        if (g.combo(Rect(ins.x, y, ins.w, 22), dims, &diRef, &g_comboOpen[3])) {
            A.editScene.dimension = dims[diRef]; A.dim3D = diRef == 0; sceneDirtyFix(A); }
        y += 26;
        rowLabel(tr("Sky blue %"));
        float sky = A.editScene.sky.x * 0.5f + A.editScene.sky.y * 0.35f + A.editScene.sky.z * 0.15f;
        if (g.slider(Rect(ins.x, y, ins.w, 18), &sky, 0.2f, 1.0f)) {
            A.editScene.sky = Vec3(sky * 0.6f, sky * 0.85f, sky * 1.0f); sceneDirtyFix(A); }
        y += 22;
        rowLabel(tr("Gravity"));
        std::string gr = fmt("%g", (double)A.editScene.gravity);
        if (g.textfield(Rect(ins.x, y, 90, 20), &gr)) { A.editScene.gravity = (float)toDouble(gr, A.editScene.gravity); sceneDirtyFix(A); }
        y += 24;
        if (g.button(tr("Add Entity"), Rect(ins.x, y, ins.w, 26))) { A.winNewEntity = true; }
        y += 34;
        // proje bilgisi
        r.drawTextShadow(CK_FONT_UI, (float)ins.x, (float)y, tr("Project"), skin::Accent); y += 20;
        rowLabel(fmt(tr("mode: %s"), A.editor.proj.mode == "pro" ? tr("Pro (code)") : tr("Easy (no code)")).c_str());
        rowLabel(fmt(tr("platform: %s"), A.editor.proj.platform.c_str()));
        rowLabel(fmt(tr("start: %s"), A.editor.proj.startScene.c_str())); }
    (void)in; }

// sahne degisikligi isaretle + otomatik kaydet
void sceneDirtyFix(AppState& A) {
    A.sceneDirty = true;
    if (!A.scenePath.empty()) {
        A.editScene.save(A.editor.absOf(A.scenePath));
        A.sceneDirty = false; } }

// ---------------- acilir menu (kare sonunda, panellerin ve diyaloglarin ustunde) ----------------
void drawMenuDropdown(AppState& A, WinInput& in) {
    (void)in;
    if (A.menu.openIdx < 0 || A.menu.items.empty()) return;
    Renderer& r = A.renderer;
    Gui& g = A.gui;
    g.endModal();   // ogelere tiklama icin girdiyi geri ver
    const int ddW = 260;
    Rect dd(A.menu.x0, 26, ddW, (int)A.menu.items.size() * 20 + 4);
    r.drawRect2D((float)dd.x, (float)dd.y, (float)dd.w, (float)dd.h, skin::PanelBg);
    r.drawRectOutline2D((float)dd.x, (float)dd.y, (float)dd.w, (float)dd.h, skin::Accent, 1);
    for (size_t k = 0; k < A.menu.items.size(); ++k) {
        const std::string& item = A.menu.items[k];
        Rect ir(dd.x + 2, dd.y + 2 + (int)k * 20, ddW - 4, 20);
        bool itHot = g.mouseIn(ir);
        if (item == "-") { r.drawRect2D((float)ir.x, (float)(ir.y + 9), (float)ir.w, 1, skin::BevelDark); continue; }
        if (itHot) r.drawRect2D((float)ir.x, (float)ir.y, (float)ir.w, (float)ir.h, skin::Selection);
        r.drawTextShadow(CK_FONT_UI, (float)(ir.x + 6), (float)(ir.y + 3), item, skin::Text);
        if (itHot && g.mousePressed(WMB_LEFT)) {
            A.menu.openIdx = -1;
            g.playClick(0);
            if (item == tr("New Project (Wizard)...")) actionNewProject(A);
            else if (item == tr("Open Project...")) {
                A.importMode = IM_OPENPROJ;
                A.openProjPath = homeDir() + "/crank_projeler";
                A.winWizard = false; A.winScriptNew = false; A.winNewEntity = false;
                A.winImport = true; }
            else if (item == tr("Save (Project+Scene+Code)")) actionSaveAll(A);
            else if (item == tr("Main Menu")) actionMainMenu(A);
            else if (item == tr("Quit")) A.running = false;
            else if (item == tr("Preferences (Mouse/Audio/Video)")) A.winPrefs = true;
            else if (item == tr("New Folder")) { A.winNewEntity = false; A.winScriptNew = false; A.tfNewName = "yeni_klasor"; A.importMode = IM_FOLDER; A.winImport = true; }
            else if (item == tr("Import File...")) { A.tfPath = ""; A.importMode = IM_FILE; A.winImport = true; }
            else if (item == tr("New File")) { A.tfNewName = "assets/yeni.txt"; A.importMode = IM_NEWFILE; A.winImport = true; }
            else if (item == tr("New Script...")) { A.winScriptNew = true; }
            else if (item == tr("Delete")) actionDeleteSelected(A);
            else if (item == tr("New Scene")) { A.tfNewName = "bolum2"; A.winNewEntity = false; A.winScriptNew = false; A.importMode = IM_NEWSCENE; A.winImport = true; }
            else if (item == tr("Save Scene")) saveSceneFile();
            else if (item == tr("Run Game (F5)")) startPlay();
            else if (item == tr("Stop Game (ESC)")) stopPlay();
            else if (item == tr("2D Workspace")) { A.dim3D = false; if (!A.editScene.name.empty()) { A.editScene.dimension = "2d"; A.sceneDirty = true; } }
            else if (item == tr("3D Workspace")) { A.dim3D = true; if (!A.editScene.name.empty()) { A.editScene.dimension = "3d"; A.sceneDirty = true; } }
            else if (item == tr("Keyboard Guide")) A.winHelp = true;
            else if (item == tr("About")) A.winAbout = true; } }
    // bos alana tiklayinca kapat (basliklara tiklama baslik dongusunde halledilir)
    if (g.mousePressed(WMB_LEFT) && !g.mouseIn(dd) && g.mousePos().y > 26)
        A.menu.openIdx = -1; }

} // namespace ckapp
