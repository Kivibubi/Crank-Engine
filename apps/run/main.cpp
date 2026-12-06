// ============================================================
//  CRANK ENGINE - Oyun calistirici (apps/run/main.cpp)
//  PnP / build klasorundeki oyunu pencerede oynatır.
//  Kullanim: crank_run <oyun_klasoru> [--scene sahne] [--data oyun_data.so]
//  r_speeds istatistigi: game.json prefs.show_stats
// ============================================================
#include "crank_world.h"
#include "crank_script.h"
#include <unistd.h>
#include <dlfcn.h>

using namespace ck;

// ---- oyun kaynak paketi (.dll/.so) cozumleyici ----
static bool setupDataResolver(GameWorld& w, const std::string& libPath) {
    if (!fileExists(libPath)) { logWarn("kaynak paketi yok: " + libPath); return false; }
    static Lib dl;
    static std::map<std::string, std::vector<u8>>* cache = new std::map<std::string, std::vector<u8>>();
    dl.h = dlopen(libPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!dl.h) { logWarn(fmt("kaynak paketi acilamadi: %s", dlerror())); return false; }
    typedef const void* (*PFN_entries)();
    typedef const int* PFN_count;
    PFN_entries entries = (PFN_entries)libSym(dl, "ckdata_entries");
    PFN_count count = (PFN_count)libSym(dl, "ckdata_count");
    if (!entries || !count) { logWarn("kaynak paketi sembolleri yok"); return false; }
    struct CkDataEntry { const char* name; const unsigned char* data; unsigned len; };
    const CkDataEntry* table = (const CkDataEntry*)entries();
    int n = *count;
    w.dataResolver = [table, n](const std::string& name, std::vector<u8>& out) -> bool {
        auto it = cache->find(name);
        if (it != cache->end()) { out = it->second; return true; }
        for (int i = 0; i < n; ++i)
            if (name == table[i].name) {
                out.assign(table[i].data, table[i].data + table[i].len);
                (*cache)[name] = out;
                return true; }
        return false; };
    logOk(fmt("kaynak paketi baglandi: %s (%d varlik)", fileNameOf(libPath).c_str(), n));
    return true; }

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("Crank Engine oyun calistirici\n");
        printf("Kullanim: crank_run <oyun_klasoru> [--scene scenes/x.cscene] [--data oyun_data.so]\n");
        return 1; }
    std::string gameDir = pathAbs(argv[1]);
    std::string sceneArg, dataArg;
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--scene")) sceneArg = argv[i + 1];
        if (!strcmp(argv[i], "--data")) dataArg = argv[i + 1]; }
    // manifest
    std::string mf = pathJoin(gameDir, "game.json");
    std::string text;
    if (!readFileText(mf, text)) { logErr("game.json yok: " + mf); return 1; }
    JVal m; std::string err;
    if (!jsonParse(text, m, &err)) { logErr("game.json bozuk: " + err); return 1; }
    std::string name = m.getStr("name", "Crank Oyunu");
    std::string mode = m.getStr("mode", "easy");
    std::string startScene = sceneArg.empty() ? m.getStr("startScene", "scenes/bolum1.cscene") : sceneArg;
    // prefs
    GamePrefs prefs;
    const JVal* pr = m.find("prefs");
    if (pr) {
        prefs.mouseSens = (float)pr->getNum("mouse_sensitivity", prefs.mouseSens);
        prefs.invertY = pr->getBool("invert_y", prefs.invertY);
        prefs.sounds = pr->getBool("sounds", prefs.sounds);
        prefs.clickSounds = pr->getBool("click_sounds", prefs.clickSounds);
        prefs.volume = (float)pr->getNum("volume", prefs.volume);
        prefs.vsync = pr->getBool("vsync", prefs.vsync);
        prefs.showStats = pr->getBool("show_stats", prefs.showStats); }
    logSetColors(isatty(1) != 0);
    logOk(fmt("CRANK ENGINE - %s (betik modu: %s)", name.c_str(), mode == "pro" ? "profesyonel" : "kolay"));
    // pencere
    Window win;
    WinDesc wd;
    wd.title = name;
    wd.width = prefs.width; wd.height = prefs.height;
    wd.fullscreen = prefs.fullscreen;
    if (!win.open(wd)) return 1;
    if (!win.glContextCreate(true)) return 1;
    Renderer ren;
    if (!ren.init(win)) return 1;
    if (!ren.loadEmbeddedFonts())  // fontlar .so icinden (HUD + diyalog baloncugu metinleri)
        logWarn("fontlar yuklenemedi; metinler cizilmeyecek");
    win.setVSync(prefs.vsync);
    AudioEngine audio;
    if (prefs.sounds && audio.init()) audio.setMasterVolume(prefs.volume);
    // dunya
    GameWorld world;
    world.setRenderer(&ren);
    world.setAudio(&audio);
    world.setWindow(&win);
    world.prefs = prefs;
    if (!dataArg.empty()) setupDataResolver(world, dataArg);
    if (!world.loadScene(pathJoin(gameDir, startScene), gameDir)) return 1;
    world.start();
    // betikler (profesyonel mod)
    ScriptHost script(&world);
    world.scriptFire = [&script](const std::string& ev, const JVal& d) { script.fireEvent(ev, d); };
    if (mode == "pro") {
        std::string mod = pathJoin(pathJoin(gameDir, "bin"), "game_module.so");
        if (fileExists(mod)) {
            script.loadCppModule(mod);
            world.scriptFire = [&script](const std::string& ev, const JVal& d) { script.fireEvent(ev, d); }; }
        else {
            std::vector<std::string> ls;
            listDir(pathJoin(gameDir, "scripts"), ls, false);
            for (auto& f : ls) {
                if (extOf(f) == "py") {
                    char buf[4096];
                    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
                    std::string binDir = n > 0 ? dirNameOf(buf) : ".";
                    std::string pyLib = pathJoin(dirNameOf(binDir), "templates");
                    if (!dirExists(pyLib)) pyLib = pathJoin(dirNameOf(binDir), "runtime_py");
                    script.startPython(pathJoin(pathJoin(gameDir, "scripts"), f), pyLib);
                    break; } } } }
    // dongu
    WinInput in;
    double lastMs = monoMs();
    int frame = 0;
    std::string screenshotArg;
    for (int i = 2; i + 1 < argc; i += 2)
        if (!strcmp(argv[i], "--screenshot")) screenshotArg = argv[i + 1];
    bool running = true;
    while (running && !in.wantClose) {
        win.poll(in);
        int w, h; win.getSize(w, h);
        double now = monoMs();
        double dt = (now - lastMs) / 1000.0;
        lastMs = now;
        if (dt > 0.1) dt = 0.1;
        ren.setViewport(w, h);
        ren.begin();
        GameStatus st = world.update(in, dt);
        script.pump(dt);
        world.draw(ren);
        ren.flushAll();   // 3D isleri 3D kamera ile bitir
        // HUD
        ren.setViewport(w, h);
        if (!world.banner.empty() && world.bannerTime > 0)
            ren.drawTextShadow(CK_FONT_HUGE, (float)(w / 2), (float)(h / 3), world.banner, Color::fromHex(0xFFB000), CK_ALIGN_CENTER);
        if (!world.interactHint.empty())
            ren.drawTextShadow(CK_FONT_UI, (float)(w / 2), (float)(h - 70), world.interactHint, Color::fromHex(0xE8E4D8), CK_ALIGN_CENTER);
        if (world.is2D())
            ren.drawTextShadow(CK_FONT_UI, (float)(w / 2), (float)(h - 40), fmt("skor: %d", world.score), Color::fromHex(0xE8E4D8), CK_ALIGN_CENTER);
        if (prefs.showStats)
            ren.drawTextShadow(CK_FONT_MONO, 8, 8,
                               fmt("fps: %.0f  cizilen: %d  ayiklanan: %d (frustum culling)", dt > 0 ? 1.0 / dt : 0.0, world.stats.drawn, world.stats.culled),
                               Color::fromHex(0x60C060));
        if (frame < 200 && dt < 1)
            ren.drawTextShadow(CK_FONT_SMALL, (float)(w - 180), (float)(h - 26), "ESC: cikis", Color::fromHex(0x9AA08C));
        if (world.dialogActive()) {
            ren.setDepthTest(false);
            ren.setCamera2D((float)w / 2, (float)h / 2, 1.0f);
            world.drawDialogBubble(ren, w, h);   // mesaj baloncugu
        }
        if (in.pressed[WK_ESCAPE]) running = false;
        if (st == CK_NEXT_LEVEL && !world.nextScene.empty()) {
            std::string next = world.nextScene;
            world.clear();
            world.setRenderer(&ren);
            world.setAudio(&audio);
            world.setWindow(&win);
            world.prefs = prefs;
            if (world.loadScene(pathJoin(gameDir, next), gameDir)) {
                world.start();
                logOk("sonraki bolum: " + next); }
            else { logErr("sahne yuklenemedi: " + next); running = false; } }
        if (st == CK_QUIT) running = false;
        ren.end();
        win.swap();
        if (!screenshotArg.empty() && frame == 30) {
            ren.screenshot(screenshotArg);
            logOk("ekran goruntusu: " + screenshotArg); }
        ++frame; }
    script.stop();
    win.close();
    return 0; }
