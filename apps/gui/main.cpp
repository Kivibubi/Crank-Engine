// ============================================================
//  CRANK ENGINE - GUI Editor (apps/gui/main.cpp)
//  Unity tarzı yerlesim, GoldSrc VGUI retro skin
//  Menuler + arac cubugu (ikonlar) + hiyerarsi/varliklar +
//  2D/3D viewport + inspector + konsol + kod editoru
// ============================================================
#include "gui_actions.h"
#include <unistd.h>
#include "../res/crank_res.h"

#define STB_IMAGE_IMPLEMENTATION   // imlec PNG'si icin kendi kopyasi (render kopyasi ile cakismaz)
#include "../../vendor/stb_image.h"

namespace ckapp {

static AppState* g_app = nullptr;

// on bildirim: menu/diyalog gibi modal arayuz acik mi? (drawViewCube erken kullanir)
static bool uiModalOpen(AppState& A);

// projenin imlec ikonu: once <proje>/assets/ui/imlec.png, yoksa motor varsayilani
void applyProjectCursor(AppState& A) {
    std::vector<std::string> paths;
    if (!A.editor.proj.dir.empty()) paths.push_back(A.editor.proj.dir + "/assets/ui/imlec.png");
    paths.push_back("engine_res/ui/imlec.png");
    for (const std::string& p : paths) {
        int w = 0, h = 0, comp = 0;
        unsigned char* px = stbi_load(p.c_str(), &w, &h, &comp, 4);
        if (!px) continue;
        std::vector<unsigned> rgba((size_t)w * h);
        for (size_t i = 0; i < rgba.size(); ++i) {
            const unsigned char* q = px + i * 4;
            rgba[i] = ((unsigned)q[0] << 16) | ((unsigned)q[1] << 8) | (unsigned)q[2] | ((unsigned)q[3] << 24); }
        stbi_image_free(px);
        if (A.window.setCursorPixels(w, h, 2, 2, rgba.data())) {
            ck::logMsg(CK_LOG_OK, fmt(tr("project cursor loaded: %s (%dx%d)"), p.c_str(), w, h));
            return; } }
    ck::logMsg(CK_LOG_WARN, tr("project cursor not found (assets/ui/imlec.png) - using system cursor")); }

// ---------------- yardimcilar ----------------
void AppState::pushConsole(int level, const std::string& line) {
    pthread_mutex_lock(&logMtx);
    console.push_back({level, line});
    while (console.size() > 600) console.erase(console.begin());
    pthread_mutex_unlock(&logMtx); }
void AppState::logSink(int level, const std::string& line) {
    pushConsole(level, line); }

// (kullanilmiyor)
static std::string relOfProject(const std::string& abs) {
    std::string pd = g_app->editor.proj.dir;
    if (startsWith(abs, pd)) return abs.substr(pd.size() + 1);
    return abs; }

void openSceneFile(const std::string& relPath) {
    AppState& A = *g_app;
    std::string err;
    Scene s = Scene::load(A.editor.absOf(relPath), &err);
    if (!err.empty()) { logErr(err); return; }
    A.scenePath = relPath;
    A.editScene = s;
    A.sceneDirty = false;
    A.entSel = -1;
    A.dim3D = s.dimension != "2d";
    logOk(fmt(tr("scene opened: %s (%d entities)"), relPath.c_str(), (int)s.ents.size())); }

void saveSceneFile() {
    AppState& A = *g_app;
    if (A.scenePath.empty()) return;
    A.editScene.save(A.editor.absOf(A.scenePath));
    A.sceneDirty = false;
    logOk(fmt(tr("scene saved: %s"), A.scenePath.c_str())); }

void refreshTree() {
    g_app->editor.listTree(g_app->tree); }

void openCodeTab(const std::string& rel) {
    AppState& A = *g_app;
    for (size_t i = 0; i < A.tabs.size(); ++i)
        if (A.tabs[i].path == rel) { A.activeTab = (int)i; A.tabs[i].open = true; return; }
    CodeTab t;
    t.path = rel;
    t.lang = extOf(rel) == "py" ? "python" : "cpp";
    std::string src;
    if (A.editor.readTextFile(rel, src)) t.editor.setText(src);
    else t.editor.setText("");
    t.editor.setFileLabel(rel);
    t.editor.setLang(t.lang);
    A.tabs.push_back(t);
    A.activeTab = (int)A.tabs.size() - 1; }

void saveCodeTab(int idx) {
    AppState& A = *g_app;
    if (idx < 0 || idx >= (int)A.tabs.size()) return;
    A.editor.writeTextFile(A.tabs[idx].path, A.tabs[idx].editor.getText());
    A.tabs[idx].editor.markSaved();
    logOk(fmt(tr("saved: %s"), A.tabs[idx].path.c_str())); }

void runCheck() {
    AppState& A = *g_app;
    A.checking = true;
    A.editor.checkScripts(A.lastDiags, A.checkSummary);
    logMsg(CK_LOG_INFO, "[check] " + A.checkSummary);
    for (auto& d : A.lastDiags)
        logMsg(CK_LOG_ERR, fmt("[check] %s:%d: %s", d.file.c_str(), d.line, d.msg.c_str()));
    for (auto& t : A.tabs) t.editor.setErrors(A.lastDiags);
    A.checking = false; }

void startPlay() {
    AppState& A = *g_app;
    if (A.scenePath.empty()) { logWarn("once bir sahne acin"); return; }
    saveSceneFile();
    A.playScene = A.scenePath;
    A.world.clear();
    A.world.setRenderer(&A.renderer);
    A.world.setAudio(&A.audio);
    A.world.setWindow(&A.window);
    A.world.prefs = A.editor.proj.prefs;
    if (!A.world.loadScene(A.editor.absOf(A.scenePath), A.editor.proj.dir)) return;
    A.world.start();
    A.playing = true;
    if (!A.dim3D) A.window.grabCursor(false);
    else A.window.grabCursor(true);
    logOk(tr("game running (stop: ESC)")); }

void stopPlay() {
    AppState& A = *g_app;
    if (!A.playing) return;
    A.playing = false;
    A.window.grabCursor(false);
    if (A.script) { A.script->stop(); }
    logOk(tr("game stopped")); }

// ---------------- proje acilisi / ekran akisi ----------------
// proje acildiktan sonraki ortak akis: imlec + agac + baslangic sahne +
// son projeler (editor.ini) + editor ekrani
void openProjectFinish(AppState& A) {
    applyProjectCursor(A);
    refreshTree();
    if (!A.editor.proj.startScene.empty())
        openSceneFile(A.editor.proj.startScene);
    else { A.scenePath.clear(); A.editScene = Scene(); }
    A.editor.eprefs.touchRecent(A.editor.proj.dir);
    A.editor.saveEnginePrefs();
    A.screen = 2; }   // editor ekranina gec

void actionMainMenu(AppState& A) {
    actionSaveAll(A);
    stopPlay();
    A.winWizard = A.winImport = A.winPrefs = false;
    A.screen = 1; }   // ana menuye don

// ---------------- diyalog (mesaj kutusu) editoru ----------------
static void dialogParse(DialogTab& d, const std::string& src) {
    d.lines.clear(); d.header.clear(); d.sel = -1;
    size_t st = 0;
    bool headDone = false;
    while (st <= src.size()) {
        size_t e = src.find('\n', st);
        std::string ln = src.substr(st, e == std::string::npos ? std::string::npos : e - st);
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (!ln.empty()) {
            if (!headDone && (ln[0] == '#' || ln[0] == '\n')) d.header.push_back(ln);
            else if (ln[0] == '#') d.header.push_back(ln);
            else {
                headDone = true;
                DialogLine dl;
                std::string body = ln;
                if (!body.empty() && body[0] == '[') {
                    size_t c = body.find(']');
                    if (c != std::string::npos) { dl.who = body.substr(1, c - 1); body = body.substr(c + 1); } }
                else {
                    size_t c = body.find(": ");
                    if (c != std::string::npos && c < 40) { dl.who = body.substr(0, c); body = body.substr(c + 2); } }
                while (!body.empty() && body[0] == ' ') body.erase(body.begin());
                dl.text = body;
                d.lines.push_back(dl); } }
        if (e == std::string::npos) break;
        st = e + 1; } }

void openDialogTab(const std::string& rel) {
    AppState& A = *g_app;
    std::string src;
    if (!A.editor.readTextFile(rel, src)) { logErr(tr("dialog could not be opened: ") + rel); return; }
    A.dtab.path = rel;
    dialogParse(A.dtab, src);
    A.dtab.open = true;
    logOk(fmt(tr("dialog opened: %s (%d lines)"), rel.c_str(), (int)A.dtab.lines.size())); }

void saveDialogTab(AppState& A) {
    if (!A.dtab.open || A.dtab.path.empty()) return;
    std::string out;
    for (auto& h : A.dtab.header) out += h + "\n";
    if (!out.empty() && A.dtab.lines.size()) out += "\n";
    for (auto& l : A.dtab.lines)
        out += "[" + (l.who.empty() ? "?" : l.who) + "] " + l.text + "\n";
    A.editor.writeTextFile(A.dtab.path, out);
    logOk(fmt(tr("dialog saved: %s (%d lines)"), A.dtab.path.c_str(), (int)A.dtab.lines.size())); }

// hizli varlik ekleme (Ekle paleti)
void addEntityQuick(AppState& A, const std::string& type, const std::string& kind) {
    WorldEntity e;
    e.id = A.editScene.nextFreeId();
    e.name = kind.empty() ? type : type + "_" + kind;
    e.type = type;
    e.kind = kind;
    if (type == "trigger") { e.solid = false; if (kind.empty()) e.kind = "interact"; e.message = "etkilesim mesaji"; }
    if (type == "player_spawn") e.solid = false;
    if (A.dim3D) { e.pos = A.camTarget; e.size = Vec3(2, 2, 2); }
    else { e.pos = Vec3(A.cam2DX, A.cam2DY, 0); e.size = Vec3(4, 4, 1); }
    A.editScene.ents.push_back(e);
    A.entSel = e.id;
    sceneDirtyFix(A);
    logOk(fmt(tr("entity added: %s (%s)"), e.name.c_str(), e.type.c_str())); }

// ---------------- editor viewport cizimi ----------------
// ---------------- dondurme kupu (ViewCube): yuzlere tiklayinca kamera hizalanir ----------------
static void drawViewCube(AppState& A, Renderer& r, const Rect& area, const WinInput& in) {
    float pitch = A.camPitch * (float)M_PI / 180.0f, yaw = A.camYaw * (float)M_PI / 180.0f;
    Vec3 u(cosf(pitch) * cosf(yaw), sinf(pitch), cosf(pitch) * sinf(yaw));  // kamera konum yonu
    Vec3 f = u * -1.0f;                                                     // bakis yonu
    Vec3 wup(0, 1, 0);
    Vec3 R = f.cross(wup);
    if (R.len2() < 1e-6f) R = Vec3(1, 0, 0);
    R = R * (1.0f / sqrtf(R.len2()));
    Vec3 U = R.cross(f);
    U = U * (1.0f / sqrtf(U.len2()));
    const int cx = area.w - 70, cy = 74;   // viewport YEREL koordinat (kamera yerel)
    const float S = 46.0f;
    struct Face { Vec3 n; Vec3 c0, c1, c2, c3; int axis; const char* label; };
    static const Face faces[] = {
        { { 1, 0, 0}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}, { 1,-1, 1}, 0, "X"  },
        { {-1, 0, 0}, {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}, 0, "-X" },
        { { 0, 1, 0}, {-1, 1,-1}, {-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, 1, "Y"  },
        { { 0,-1, 0}, {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}, 1, "-Y" },
        { { 0, 0, 1}, {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}, 2, "Z"  },
        { { 0, 0,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}, { 1,-1,-1}, 2, "-Z" },
    };
    auto toScreen = [&](const Vec3& d) {
        Vec3 dn = d * (1.0f / sqrtf(d.len2() + 1e-9f));
        return Vec2((float)cx + dn.dot(R) * S, (float)cy - dn.dot(U) * S); };
    int order[6]; float dots[6]; int cnt = 0;
    for (int i = 0; i < 6; ++i) {
        float d = faces[i].n.dot(u);
        if (d <= 0.02f) continue;
        order[cnt] = i; dots[cnt] = d; ++cnt; }
    for (int a = 0; a + 1 < cnt; ++a)
        for (int b = a + 1; b < cnt; ++b)
            if (dots[b] < dots[a]) { std::swap(order[a], order[b]); std::swap(dots[a], dots[b]); }
    static const int axisCol[3] = { 0xE05038, 0x60C060, 0x5090D0 };
    auto sgn = [](const Vec2& a, const Vec2& b, const Vec2& c) {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
    for (int k = 0; k < cnt; ++k) {
        const Face& fc = faces[order[k]];
        Vec2 p0 = toScreen(fc.c0), p1 = toScreen(fc.c1), p2 = toScreen(fc.c2), p3 = toScreen(fc.c3);
        auto inside = [&](const Vec2& q) {
            float d1 = sgn(p0, p1, q), d2 = sgn(p1, p2, q), d3 = sgn(p2, p3, q), d4 = sgn(p3, p0, q);
            bool neg = d1 < 0 || d2 < 0 || d3 < 0 || d4 < 0;
            bool pos = d1 > 0 || d2 > 0 || d3 > 0 || d4 > 0;
            return !(neg && pos); };
        bool hot = inside(Vec2(in.mouse.x - area.x, in.mouse.y - area.y));   // fareyi yerel uzaya cevir
        float shade = 0.45f + 0.55f * dots[k] + (hot ? 0.2f : 0.0f);
        if (shade > 1.0f) shade = 1.0f;
        Color base = Color::fromHex(axisCol[fc.axis]);
        Color faceC(base.r * shade, base.g * shade, base.b * shade, 0.94f);
        r.drawTri2D(p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, faceC);
        r.drawTri2D(p0.x, p0.y, p2.x, p2.y, p3.x, p3.y, faceC);
        r.drawLine3D(Vec3(p0.x, p0.y, 0), Vec3(p1.x, p1.y, 0), Color::fromHex(0x10140C));
        r.drawLine3D(Vec3(p1.x, p1.y, 0), Vec3(p2.x, p2.y, 0), Color::fromHex(0x10140C));
        r.drawLine3D(Vec3(p2.x, p2.y, 0), Vec3(p3.x, p3.y, 0), Color::fromHex(0x10140C));
        r.drawLine3D(Vec3(p3.x, p3.y, 0), Vec3(p0.x, p0.y, 0), Color::fromHex(0x10140C));
        Vec2 ctr = toScreen(fc.n);
        r.drawTextShadow(CK_FONT_SMALL, ctr.x - 7, ctr.y - 7, fc.label, skin::Text);
        if (hot && in.mousePressed[WMB_LEFT] && !uiModalOpen(A) && !A.gui.windowUnderMouse()) {
            float p2s = asinf(fc.n.y) * 180.0f / (float)M_PI;
            if (p2s > 85.0f) p2s = 85.0f;
            if (p2s < -85.0f) p2s = -85.0f;
            A.camPitch = p2s;
            A.camYaw = atan2f(fc.n.z, fc.n.x) * 180.0f / (float)M_PI;
            A.renderer.setCameraOrbit(
                Vec3(A.camTarget.x + A.camDist * cosf(A.camPitch * (float)M_PI / 180.0f) * cosf(A.camYaw * (float)M_PI / 180.0f),
                     A.camTarget.y + A.camDist * sinf(A.camPitch * (float)M_PI / 180.0f),
                     A.camTarget.z + A.camDist * cosf(A.camPitch * (float)M_PI / 180.0f) * sinf(A.camYaw * (float)M_PI / 180.0f)),
                A.camTarget, 70.0f); } }
    // kullanim ipucu
    r.drawTextShadow(CK_FONT_SMALL, 10.0f, area.h - 18.0f,
                     tr("RMB drag: orbit  |  Wheel: zoom  |  Click cube face: align"), skin::TextDim); }

static void drawEditorViewport(const Rect& area, const WinInput& in) {
    AppState& A = *g_app;
    Renderer& r = A.renderer;
    r.setViewport(area.x, A.screenH - area.y - area.h, area.w, area.h);
    r.setDepthTest(true);
    r.setWireframe(A.wireframe);   // ucgen goruntuleme (Tri sekmesi)
    // arkaplan
    if (A.dim3D) {
        r.setClearColor(0.16f, 0.18f, 0.15f);
        float pitch = A.camPitch * (float)M_PI / 180.0f, yaw = A.camYaw * (float)M_PI / 180.0f;
        float cx = A.camTarget.x + A.camDist * cosf(pitch) * cosf(yaw);
        float cy = A.camTarget.y + A.camDist * sinf(pitch);
        float cz = A.camTarget.z + A.camDist * cosf(pitch) * sinf(yaw);
        r.setCameraOrbit(Vec3(cx, cy, cz), A.camTarget, 70.0f);
        r.drawGrid(64, 2, Color::fromHex(0x39432F));
        r.drawPlaneY(0, 64, Color::fromHex(0x3E4637, 0.85f));
        // eksenler
        r.drawLine3D(Vec3(0, 0, 0), Vec3(8, 0, 0), Color::fromHex(0xE05038));
        r.drawLine3D(Vec3(0, 0, 0), Vec3(0, 8, 0), Color::fromHex(0x60C060));
        r.drawLine3D(Vec3(0, 0, 0), Vec3(0, 0, 8), Color::fromHex(0x5090D0)); }
    else {
        r.setClearColor(0.16f, 0.18f, 0.15f);
        r.setCamera2D(A.cam2DX, A.cam2DY, A.cam2DZoom);
        r.drawGrid(64, 2, Color::fromHex(0x39432F)); }
    // varliklari ciz (sahne düzen)
    int drawn = 0, culled = 0;
    for (auto& e : A.editScene.ents) {
        AABB b(e.pos - e.size * 0.5f, e.pos + e.size * 0.5f);
        bool vis = r.aabbVisible(b);
        if (!vis) { culled++; continue; }
        drawn++;
        bool sel = e.id == A.entSel;
        if (e.type == "prop" || e.type == "walker") {
            if (A.dim3D) r.drawBox(e.pos, e.size, e.rot, e.color);
            else r.drawRect2D(e.pos.x - e.size.x/2, e.pos.y - e.size.y/2, e.size.x, e.size.y, e.color); }
        else if (e.type == "sprite") {
            RTexture t;
            std::string full = A.editor.absOf(e.sprite);
            static std::map<std::string, RTexture> texCache;
            auto it = texCache.find(full);
            if (it == texCache.end()) {
                std::vector<u8> d;
                if (readFile(full, d)) t = r.textureLoadPNG(d.data(), d.size());
                texCache[full] = t; }
            else t = it->second;
            if (t.valid) r.drawSprite2D(t, e.pos.x - e.size.x/2, e.pos.y - e.size.y/2, e.size.x, e.size.y);
            else r.drawRect2D(e.pos.x - e.size.x/2, e.pos.y - e.size.y/2, e.size.x, e.size.y, e.color); }
        else if (e.type == "trigger") {
            Color tc = Color::fromHex(0xFFA000, sel ? 1.0f : 0.8f);
            if (e.kind == "level_start") tc = Color::fromHex(0x40C0FF, sel ? 1.0f : 0.8f);
            if (e.kind == "collect") tc = Color::fromHex(0xFFD24A, sel ? 1.0f : 0.8f);
            if (A.dim3D) r.drawBoxWire(e.pos, e.size, e.rot, tc);
            else r.drawRectOutline2D(e.pos.x - e.size.x/2, e.pos.y - e.size.y/2, e.size.x, e.size.y, tc, 2); }
        else if (e.type == "player_spawn") {
            Color sc = Color::fromHex(0x50FF70, sel ? 1.0f : 0.8f);
            if (A.dim3D) r.drawBoxWire(e.pos, Vec3(0.8f, 1.8f, 0.8f), Vec3(), sc);
            else r.drawRectOutline2D(e.pos.x - 8, e.pos.y - 8, 16, 16, sc, 2); }
        else if (e.type == "text" && !A.dim3D) {
            r.drawTextShadow(CK_FONT_UI, e.pos.x, e.pos.y, e.text, e.color); }
        // seciliyse parlak beyaz wire
        if (sel) {
            if (A.dim3D) r.drawBoxWire(e.pos, e.size + Vec3(0.15f, 0.15f, 0.15f), e.rot, Color(1, 1, 1, 1));
            else r.drawRectOutline2D(e.pos.x - e.size.x/2 - 2, e.pos.y - e.size.y/2 - 2, e.size.x + 4, e.size.y + 4, Color(1, 1, 1, 1), 1); } }
    A.renderer.stats.drawn = drawn;
    A.renderer.stats.culled = culled;
    r.flushAll();                   // 3D isleri 3D kamera ile bitir (VP degismeden once)
    r.setDepthTest(false);
    // viewport yerel ekran kamerasi: dondurme kupu + istatistik buradan cizilir
    r.setCamera2D(area.w * 0.5f, area.h * 0.5f, 1.0f);
    if (A.dim3D) drawViewCube(A, r, area, in);
    if (A.editor.proj.prefs.showStats) {
        std::string st = fmt("tri: %d  drawn: %d  culled: %d  drawCalls: %d", r.stats.tris, drawn, culled, r.stats.drawCalls);
        r.drawTextShadow(CK_FONT_MONO, 8.0f, 8.0f, st, skin::OkGreen); }
    r.flushAll();                   // 2D gizmo/metinleri yerel kamera ile bitir
}

// basit rect kontrolu (Gui nesnesinden bagimsiz)
static bool gui_in_rect_simple(const Rect& r, const WinInput& in) {
    return r.contains((int)in.mouse.x, (int)in.mouse.y); }


// ---------------- viewport girdisi (kamera) ----------------
static bool uiModalOpen(AppState& A) {
    return A.menu.openIdx >= 0 || A.winImport || A.winWizard || A.winScriptNew ||
           A.winNewEntity || A.winPrefs || A.winHelp || A.winAbout; }

static void viewportCameraInput(const Rect& area, WinInput& in) {
    AppState& A = *g_app;
    if (uiModalOpen(A)) return;   // menu/diyalog acikken kamera dondurmeyi yut (alttaki tiklama gecmesin)
    if (A.gui.windowUnderMouse()) return;   // fare bir Gui penceresinin ustinde: viewport tiklari yutulsun
    bool inArea = gui_in_rect_simple(area, in);
    if (!inArea) return;
    if (A.dim3D) {
        // surukle-orbit: sol/sag/middle tik; surukleme sirasinda fare yakalanir (gizlenir)
        bool orbit = in.mouseDown[WMB_LEFT] || in.mouseDown[WMB_RIGHT] || in.mouseDown[WMB_MIDDLE];
        if (orbit && !A.orbitGrabbing) { A.orbitGrabPos = in.mouse; A.window.grabCursor(true); A.window.setCursorVisible(false); A.orbitGrabbing = true; }
        if (!orbit && A.orbitGrabbing) {
            A.window.grabCursor(false); A.window.setCursorVisible(true);
            A.window.warpPointer((int)A.orbitGrabPos.x, (int)A.orbitGrabPos.y);
            A.orbitGrabbing = false; }
        if (orbit) {
            A.camYaw -= in.mouseDelta.x * 0.15f;
            A.camPitch += in.mouseDelta.y * 0.15f;
            if (A.camPitch > 85) A.camPitch = 85;
            if (A.camPitch < -85) A.camPitch = -85; }
        if (in.wheelDelta != 0) {
            A.camDist *= (1.0f - in.wheelDelta * 0.1f);
            if (A.camDist < 2) A.camDist = 2;
            if (A.camDist > 200) A.camDist = 200; } }
    else {
        bool pan = in.mouseDown[WMB_MIDDLE] || (in.mouseDown[WMB_RIGHT]);
        if (pan && !A.orbitGrabbing) { A.orbitGrabPos = in.mouse; A.window.grabCursor(true); A.window.setCursorVisible(false); A.orbitGrabbing = true; }
        if (!pan && A.orbitGrabbing) {
            A.window.grabCursor(false); A.window.setCursorVisible(true);
            A.window.warpPointer((int)A.orbitGrabPos.x, (int)A.orbitGrabPos.y);
            A.orbitGrabbing = false; }
        if (pan) {
            A.cam2DX -= in.mouseDelta.x / A.cam2DZoom;
            A.cam2DY -= in.mouseDelta.y / A.cam2DZoom; }
        if (in.wheelDelta != 0) {
            A.cam2DZoom *= (1.0f + in.wheelDelta * 0.1f);
            if (A.cam2DZoom < 0.2f) A.cam2DZoom = 0.2f;
            if (A.cam2DZoom > 8) A.cam2DZoom = 8; } }
    // tiklama ile secim (sol, 2D sadece)
    if (in.mousePressed[WMB_LEFT]) {
        // 2D: tiklanan varligi sec
        if (!A.dim3D) {
            float wx = A.cam2DX + (in.mouse.x - area.x - area.w / 2.0f) / A.cam2DZoom;
            float wy = A.cam2DY + (in.mouse.y - area.y - area.h / 2.0f) / A.cam2DZoom;
            int best = -1;
            for (auto& e : A.editScene.ents) {
                AABB b(e.pos - e.size * 0.5f, e.pos + e.size * 0.5f);
                if (b.contains(Vec3(wx, wy, 0))) best = e.id; }
            A.entSel = best; } } }

} // namespace ckapp

// ---- dialogs dosyasindaki fonksiyonlar ----
namespace ckapp {
void drawDialogs(AppState& A, WinInput& in);
void drawAppWindows(AppState& A, WinInput& in);
void g_drawSplash(AppState& A, float progress);
void g_drawMainMenu(AppState& A, WinInput& in);
void drawMenuDropdown(AppState& A, WinInput& in);
void drawMenuAndToolbar(AppState& A, WinInput& in);
void drawPanels(AppState& A, WinInput& in);
}

// ---------------- main ----------------
using namespace ckapp;
using namespace ck;
int main(int argc, char** argv) {
    AppState A;
    g_app = &A;
    // yol tespiti (/proc/self/exe)
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) { buf[n] = 0; A.binDir = ck::dirNameOf(buf); A.engineDir = ck::dirNameOf(A.binDir); }
    else { A.binDir = "."; A.engineDir = ".."; }
    A.templatesDir = ck::pathJoin(A.engineDir, "templates");
    A.apiDir = ck::pathJoin(ck::pathJoin(A.engineDir, "engine"), "api");
    A.editor.env.binDir = A.binDir;
    A.editor.env.engineDir = A.engineDir;
    A.editor.env.templatesDir = A.templatesDir;
    A.editor.env.apiDir = A.apiDir;
    A.script = new ck::ScriptHost(&A.world);

    // argumanlar
    std::string projectArg, screenshotArg;
    int maxFrames = -1, shotFrame = 20;
    // otomatik etkilesim testi: --click "x,y@kare"  |  --drag "x1,y1,x2,y2@kare,kareSayisi"
    struct ClickSim { int x, y, f; };
    struct DragSim { int x1, y1, x2, y2, f, n; };
    std::vector<ClickSim> clicks;
    std::vector<DragSim> drags;
    int nextStickyClear = -1;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--project" && i + 1 < argc) projectArg = argv[++i];
        else if (a == "--screenshot" && i + 1 < argc) screenshotArg = argv[++i];
        else if (a == "--frames" && i + 1 < argc) maxFrames = atoi(argv[++i]);
        else if (a == "--shot-frame" && i + 1 < argc) shotFrame = atoi(argv[++i]);
        else if (a == "--click" && i + 1 < argc) {
            std::string v = argv[++i];
            size_t at = v.rfind('@');
            size_t cm = v.find(',');
            if (at != std::string::npos && cm != std::string::npos)
                clicks.push_back({ atoi(v.substr(0, cm).c_str()), atoi(v.substr(cm + 1, at - cm - 1).c_str()),
                                   atoi(v.substr(at + 1).c_str()) }); }
        else if (a == "--drag" && i + 1 < argc) {
            std::string v = argv[++i];
            // x1,y1,x2,y2@f,n
            int nums[4] = {0,0,0,0}; size_t pos = 0;
            for (int k = 0; k < 4; ++k) {
                size_t cm2 = v.find(',', pos);
                nums[k] = atoi(v.substr(pos, cm2 - pos).c_str());
                pos = cm2 + 1; }
            size_t at = v.rfind('@');
            std::string tail = v.substr(at + 1);
            size_t cm3 = tail.find(',');
            drags.push_back({ nums[0], nums[1], nums[2], nums[3],
                              atoi(tail.substr(0, cm3).c_str()), cm3 == std::string::npos ? 10 : atoi(tail.substr(cm3 + 1).c_str()) }); } }

    ck::logSetColors(false);
    ck::logMsg(CK_LOG_OK, fmt("Crank Engine %s  (GUI editor)", ck::resVersion()));

    // pencere + GL
    WinDesc wd;
    wd.title = "Crank Engine - Editor";
    wd.width = 1280; wd.height = 720;
    {   // --size GxA: pencere boyutu (kucuk ekran dogrulamasi icin)
        for (int i = 1; i + 1 < argc; ++i)
            if (std::string(argv[i]) == "--size") {
                int gw = 0, gh = 0;
                if (sscanf(argv[i + 1], "%dx%d", &gw, &gh) == 2 && gw >= 320 && gh >= 240) { wd.width = gw; wd.height = gh; }
                break; } }
    if (!A.window.open(wd)) return 1;
    if (!A.window.glContextCreate(true)) return 1;
    if (!A.renderer.init(A.window)) return 1;
    A.window.setVSync(true);
    if (!A.audio.init()) logWarn("sesler kapali (ALSA yok) — editor calisir");
    if (!A.gui.init(&A.renderer, &A.audio)) return 1;
    ck::logSetSink([&A](int lv, const std::string& line) { A.logSink(lv, line); });
    if (const char* lf = getenv("CRANK_LOGFILE")) ck::logSetFile(lf);   // test: loglari dosyaya da yaz
    A.gui.setClickSounds(A.editor.proj.prefs.clickSounds);
    A.audio.setEnabled(A.editor.proj.prefs.sounds);
    A.audio.setMasterVolume(A.editor.proj.prefs.volume);

    A.editor.loadEnginePrefs();
    ck::setLang(A.editor.eprefs.language);
    if (A.editor.eprefs.fresh) A.winLang = true;   // ilk acilis: dil sorulur
    A.pushConsole(CK_LOG_OK, tr("CVGUI + editor started"));
    if (!projectArg.empty() && A.editor.openProject(projectArg)) {
        openProjectFinish(A);   // editor ekranindan basla
        A.screen = 0; }         // yine de kisa acilis goster

    WinInput in;
    int frame = 0;
    double lastMs = ck::monoMs();
    while (A.running && !in.wantClose) {
        A.window.poll(in);
        A.simFrame = frame;
        // otomatik etkilesim simulasyonu (test amaci)
        {
            bool setPos = false; Vec2 simPos(0, 0);
            for (auto& c : clicks) if (frame == c.f) {
                setPos = true; simPos = Vec2((float)c.x, (float)c.y);
                in.mousePressed[0] = true; in.mouseDown[0] = true; in.mouseReleased[0] = true;
                nextStickyClear = frame + 1; }
            if (frame == nextStickyClear) in.mouseDown[0] = false;
            for (auto& d : drags) {
                if (frame == d.f) { setPos = true; simPos = Vec2((float)d.x1, (float)d.y1);
                    in.mousePressed[0] = true; in.mouseDown[0] = true; }
                else if (frame > d.f && frame <= d.f + d.n) {
                    float t = (float)(frame - d.f) / (float)d.n;
                    setPos = true; simPos = Vec2(d.x1 + (d.x2 - d.x1) * t, d.y1 + (d.y2 - d.y1) * t);
                    in.mouseDown[0] = true; }
                else if (frame == d.f + d.n + 1) { setPos = true; simPos = Vec2((float)d.x2, (float)d.y2);
                    in.mouseReleased[0] = true; in.mouseDown[0] = false; } }
            if (setPos) in.mouse = simPos; }
        int w, h; A.window.getSize(w, h);
        A.screenW = w; A.screenH = h;
        double now = ck::monoMs();
        double dt = (now - lastMs) / 1000.0;
        lastMs = now;
        if (dt > 0.1) dt = 0.1;

        // global kisayollar (sadece editor ekraninda)
        if (A.screen == 2) {
            if (in.pressed[WK_ESCAPE] && A.playing) stopPlay();
            if (in.pressed[WK_F5]) { if (A.playing) stopPlay(); else startPlay(); } }

        A.gui.newFrame(in, w, h);
        // arkaplan
        A.renderer.setViewport(w, h);
        A.renderer.setClearColor(0.14f, 0.16f, 0.13f);
        A.renderer.begin(true);   // derinlik her kare temiz (editor 3D viewport icin)
        auto uiCamera = [&]() { A.renderer.setViewport(w, h); A.renderer.setDepthTest(false); A.renderer.setCamera2D((float)w / 2, (float)h / 2, 1.0f); };
        uiCamera();
        if (A.screen == 2 && uiModalOpen(A) && A.menu.openIdx < 0) A.gui.beginModal();   // diyalog acik: toolbar/panel/viewport yutulur
        A.renderer.drawRect2D(0, 0, (float)w, (float)h, Color::fromHex(0x333B2C));

        // ---------------- EKRAN 0: ACILIS (logo + yukleniyor) ----------------
        if (A.screen == 0) {
            A.splashT += dt;
            float lp = (float)(A.splashT / 1.6);
            if (lp > 1) lp = 1;
            g_drawSplash(A, lp);
            float splashNeed = getenv("CRANK_FAST_SPLASH") ? 0.15f : 1.9f;   // test: hizli gecis
            if (A.splashT >= splashNeed) A.screen = A.editor.proj.loaded ? 2 : 1; }

        // ---------------- EKRAN 1: ANA MENU ----------------
        else if (A.screen == 1) {
            g_drawMainMenu(A, in);
            drawAppWindows(A, in);   // sihirbaz / proje ac / guncellestirmeler pencereleri
        }

        // ---------------- EKRAN 2: EDITOR ----------------
        else {
        std::string projName = A.editor.proj.loaded ? A.editor.proj.name : tr("(no project)");
        std::string mode = A.editor.proj.mode == "pro" ? tr("Pro mode") : tr("Easy mode");
        // --- menu + arac cubugu ---
        drawMenuAndToolbar(A, in);

        // --- panel bolgeleri ---
        int topH = 72;   // menu (26) + toolbar (46)
        int leftW = 260, rightW = 280, bottomH = 190;
        Rect leftArea(0, topH, leftW, h - topH - bottomH - 24);
        Rect rightArea(w - rightW, topH, rightW, h - topH - bottomH - 24);
        Rect viewportArea(leftW, topH, w - leftW - rightW, h - topH - bottomH - 24);
        Rect bottomArea(0, h - bottomH - 24, w, bottomH + 24);

        // status bar
        A.renderer.drawRect2D(0, (float)(h - 24), (float)w, 24, skin::PanelDark);
        std::string stat = fmt("%s  |  %s  |  %s  |  %s  |  %s",
                               projName.c_str(), mode.c_str(),
                               A.editor.proj.dimension == "2d" ? "2D" : "3D",
                               A.scenePath.empty() ? tr("no scene") : A.scenePath.c_str(),
                               A.playing ? tr("RUNNING (F5/ESC)") : tr("editing"));
        A.renderer.drawTextShadow(CK_FONT_SMALL, 8, (float)(h - 20), stat, skin::TextDim);
        A.renderer.drawTextShadow(CK_FONT_SMALL, (float)(w - 240), (float)(h - 20),
                                  fmt("Crank Engine 1.0 - %s", ckgl::glVersionString().substr(0, 32).c_str()), skin::TextDim);

        if (A.playing) {
            // --- oyunu viewport'ta calistir ---
            A.renderer.setWireframe(false);   // oyun her zaman dolu cizim
            GameStatus st = A.world.update(in, dt);
            if (A.script) A.script->pump(dt);
            // oyun gorunumu (viewport alani ile ayni)
            A.renderer.setViewport(viewportArea.x, A.screenH - viewportArea.y - viewportArea.h, viewportArea.w, viewportArea.h);
            A.renderer.setDepthTest(true);
            A.world.draw(A.renderer);
            A.renderer.flushAll();     // oyun cizimini kendi kamerasiyla bitir
            // HUD overlay (tum ekrana)
            uiCamera();
            if (!A.world.banner.empty() && A.world.bannerTime > 0)
                A.renderer.drawTextShadow(CK_FONT_HUGE, (float)(w / 2), (float)(h / 3), A.world.banner, skin::Accent, CK_ALIGN_CENTER);
            if (!A.world.interactHint.empty())
                A.renderer.drawTextShadow(CK_FONT_UI, (float)(w / 2), (float)(h - 80), A.world.interactHint, skin::Text, CK_ALIGN_CENTER);
            A.renderer.drawTextShadow(CK_FONT_MONO, (float)(viewportArea.x + 8), (float)(viewportArea.y + 8),
                                      fmt("skor: %d  fps: %.0f  cizilen: %d  ayiklanan: %d", A.world.score, dt > 0 ? 1.0 / dt : 0,
                                          A.world.stats.drawn, A.world.stats.culled), skin::OkGreen);
            if (st == CK_NEXT_LEVEL && !A.world.nextScene.empty()) {
                std::string np = A.world.nextScene;
                A.playScene = np;
                A.world.clear();
                A.world.setRenderer(&A.renderer);
                A.world.setAudio(&A.audio);
                A.world.setWindow(&A.window);
                A.world.prefs = A.editor.proj.prefs;
                if (A.world.loadScene(A.editor.absOf(np), A.editor.proj.dir)) {
                    A.world.start();
                    if (A.script && A.editor.proj.mode == "pro") {
                        // betikleri yeniden baslat
                        std::string py = ck::pathJoin(A.editor.proj.scriptsDir(), "");
                    } }
                A.world.wantNext = false; }
            if (A.world.dialogActive())
                A.world.drawDialogBubble(A.renderer, w, h);   // mesaj baloncugu (UI katmani)
            if (in.pressed[WK_ESCAPE]) stopPlay();
        } else {
            // --- editor viewport ---
            viewportCameraInput(viewportArea, in);
            drawEditorViewport(viewportArea, in);
            uiCamera();
        }

        // --- paneller + diyaloglar ---
        drawPanels(A, in);
        A.gui.endModal();          // diyaloglarin kendi widget'larina girdiyi birak
        drawDialogs(A, in);
        drawMenuDropdown(A, in);   // acilir menu en uste (panellerin/diyaloglarin ustunde)
        }   // editor ekran sonu

        A.gui.drawComboPopups();   // acik combo listeleri: butun arayuzun EN USTUNE
        A.renderer.end();
        A.window.swap();

        // ekran goruntusu (dogrulama)
        if (!screenshotArg.empty() && frame == shotFrame) {
            if (A.renderer.screenshot(screenshotArg))
                ck::logMsg(CK_LOG_OK, fmt("ekran goruntusu: %s", screenshotArg.c_str()));
            else ck::logMsg(CK_LOG_ERR, "ekran goruntusu alinamadi"); }
        if (maxFrames >= 0 && frame >= maxFrames) break;
        ++frame; }

    stopPlay();
    if (A.editor.proj.loaded) { A.editor.saveProject(); }
    A.editor.saveEnginePrefs();   // son projeler + dil kaydi
    A.window.close();
    return 0; }
