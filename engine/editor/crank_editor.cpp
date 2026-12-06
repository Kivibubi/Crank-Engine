// ============================================================
//  CRANK ENGINE - Editor cekirdegi uygulama (1: proje, dosyalar,
//  import, teshis, derleme)
// ============================================================
#include "crank_editor.h"
#include "crank_script.h"
#include <set>

namespace ck {

// ---------------- proje ----------------
bool Project::load(const std::string& dirPath) {
    std::string pf = pathJoin(dirPath, "project.json");
    std::string text;
    if (!readFileText(pf, text)) return false;
    JVal r; std::string err;
    if (!jsonParse(text, r, &err)) { logErr(fmt(tr("project.json corrupted: %s"), err.c_str())); return false; }
    dir = pathAbs(dirPath);
    name = r.getStr("name", "Proje");
    mode = r.getStr("mode", "easy");
    dimension = r.getStr("dimension", "3d");
    platform = r.getStr("platform", "linux");
    startScene = r.getStr("startScene", "scenes/bolum1.cscene");
    prefs.load(pathJoin(dir, "prefs.ini"));
    loaded = true;
    return true; }

bool Project::save() {
    JVal r = JVal::object();
    r.set("engine", JVal("crank"));
    r.set("engineVersion", JVal("1.0"));
    r.set("name", JVal(name));
    r.set("mode", JVal(mode));
    r.set("dimension", JVal(dimension));
    r.set("platform", JVal(platform));
    r.set("startScene", JVal(startScene));
    bool ok = writeFileText(projectFile(), jsonDump(r, true));
    prefs.save(prefsPath());
    return ok; }

static bool copyDirTree(const std::string& src, const std::string& dst) {
    if (!dirExists(src)) return false;
    makeDirs(dst);
    std::vector<std::string> ls;
    listDir(src, ls, false);
    for (auto& n : ls) {
        std::string s = pathJoin(src, n), d = pathJoin(dst, n);
        if (dirExists(s)) copyDirTree(s, d);
        else copyFileAs(s, d); }
    return true; }

bool Project::create(const std::string& dirPath, const std::string& nm, const std::string& md,
                     const std::string& dm, const std::string& plat, const EditorEnv& env) {
    dir = pathAbs(dirPath);
    name = nm; mode = md; dimension = dm; platform = plat;
    if (dirExists(dir)) { logErr(fmt(tr("folder already exists: %s"), dir.c_str())); return false; }
    if (!makeDirs(dir)) return false;
    makeDirs(scenesDir()); makeDirs(pathJoin(assetsDir(), "audio"));
    makeDirs(pathJoin(assetsDir(), "images"));
    makeDirs(pathJoin(assetsDir(), "dialogs"));
    makeDirs(scriptsDir()); makeDirs(buildDir());
    startScene = "scenes/bolum1.cscene";
    save();
    // sablon sahne
    Scene s;
    s.name = "bolum1";
    s.dimension = dimension;
    WorldEntity sp; sp.id = 1; sp.name = "baslangic"; sp.type = "player_spawn";
    sp.pos = dimension == "3d" ? Vec3(0, 1.8f, 8) : Vec3(0, 3, 0); sp.solid = false;
    WorldEntity tr; tr.id = 2; tr.name = "bolum_baslangici"; tr.type = "trigger";
    tr.kind = "level_start"; tr.message = "BOLUM BASLANGICI";
    tr.pos = dimension == "3d" ? Vec3(0, 1.8f, 8) : Vec3(0, 3, 0);
    tr.size = dimension == "3d" ? Vec3(4, 4, 4) : Vec3(6, 6, 2); tr.solid = false;
    WorldEntity end; end.id = 3; end.name = "bolum_sonu"; end.type = "trigger";
    end.kind = "level_end"; end.message = "BOLUM TAMAMLANDI";
    end.pos = dimension == "3d" ? Vec3(0, 1.8f, -20) : Vec3(24, 3, 0);
    end.size = dimension == "3d" ? Vec3(4, 4, 4) : Vec3(4, 6, 2); end.solid = false;
    WorldEntity k1; k1.id = 4; k1.name = "kutu1"; k1.type = "prop";
    k1.pos = dimension == "3d" ? Vec3(-3, 1, 0) : Vec3(-8, 1, 0);
    k1.size = dimension == "3d" ? Vec3(2, 2, 2) : Vec3(2, 2, 1);
    k1.color = Color::fromHex(0x9a7b4f);
    WorldEntity npc1; npc1.id = 6; npc1.name = "rehber"; npc1.type = "npc";
    npc1.dialog = "assets/dialogs/rehber.dialog";
    npc1.pos = dimension == "3d" ? Vec3(3, 1.8f, 4) : Vec3(6, 3, 0);
    npc1.size = dimension == "3d" ? Vec3(1.5f, 1.8f, 1.5f) : Vec3(2, 3, 1);
    npc1.color = Color::fromHex(0x5090D0); npc1.solid = false;
    WorldEntity k2; k2.id = 5; k2.name = "kutu2"; k2.type = "prop";
    k2.pos = dimension == "3d" ? Vec3(3, 1, -6) : Vec3(4, 1, 0);
    k2.size = k1.size; k2.color = Color::fromHex(0x7b9a8f);
    s.ents = { sp, tr, end, k1, k2, npc1 };
    s.save(pathJoin(dir, startScene));
    // ornek betikler (profesyonel modda hazir ornek)
    if (mode == "pro") {
        std::string py;
        py = "#!/usr/bin/env python3\n# CRANK ornek Python betigi (profesyonel mod)\nimport crankpy\n\n"
             "def guncelle(m):\n"
             "    # her cerceve: m[\"dt\"], girdiler m[\"inputs\"]\n"
             "    if crankpy.input_down(\"interact\"):\n"
             "        pass\n\n"
             "def toplandi(m):\n"
             "    crankpy.banner(\"Toplandi: \" + m.get(\"name\", \"?\"))\n"
             "    crankpy.add_score(5)\n\n"
             "crankpy.on(\"update\", guncelle)\n"
             "crankpy.on(\"enter:collect\", toplandi)\n"
             "crankpy.run()\n";
        writeFileText(pathJoin(scriptsDir(), "ornek.py"), py);
        std::string cpp;
        cpp = "// CRANK ornek C++ modulu (profesyonel mod)\n"
              "#include \"crank_game_api.h\"\n"
              "#include <math.h>\n\n"
              "static const CkApiTable* api = nullptr;\n"
              "static double t = 0;\n\n"
              "extern \"C\" int crank_module_start(const CkApiTable* a) { api = a; api->log(\"modul basladi\"); return 0; }\n"
              "extern \"C\" void crank_module_update(double dt) {\n"
              "    t += dt;\n"
              "    if (t > 5.0 && t - dt <= 5.0) api->banner(\"C++ modul 5 saniyeyi gecti!\");\n}\n"
              "extern \"C\" void crank_module_event(const char* json) { (void)json; }\n"
              "extern \"C\" void crank_module_stop(void) {}\n";
        writeFileText(pathJoin(scriptsDir(), "ornek_modul.cpp"), cpp); }
    // README
    std::string readme;
    readme = "# " + nm + "\n\nCrank Engine ile olusturulan proje.\n\n";
    readme += "- Mod: " + std::string(md == "pro" ? "Profesyonel (kod)" : "Kolay (kodsuz)") + "\n";
    readme += "- Boyut: " + std::string(dm == "2d" ? "2D" : "3D") + "\n";
    readme += "- Platform: " + std::string(plat) + "\n\n";
    readme += "Klasorler:\n- scenes/  sahneler (.cscene JSON)\n- assets/  ses + gorsel varliklar\n- assets/dialogs/  diyalog metin dosyalari (.dialog)\n- scripts/ betikler (profesyonel mod)\n- build/   derleme cikisi\n";
    writeFileText(pathJoin(dir, "README.md"), readme);
    return true; }

// ---------------- Editor: proje ----------------
// ---------------- editor seviyesi tercihler (editor.ini) ----------------
bool EnginePrefs::load(const std::string& path) {
    fresh = false;   // dosya varsa artik sorulmaz
    Ini ini;
    if (!ini.load(path)) { fresh = true; return false; }
    language = ini.get("editor", "language", "tr");
    if (language != "tr" && language != "en") language = "tr";
    lastProject = ini.get("editor", "last_project", "");
    recent.clear();
    std::string rs = ini.get("editor", "recent", "");
    if (!rs.empty()) {
        size_t st = 0;
        while (st <= rs.size()) {
            size_t p2 = rs.find('|', st);
            std::string one = rs.substr(st, p2 == std::string::npos ? std::string::npos : p2 - st);
            if (!one.empty()) recent.push_back(one);
            if (p2 == std::string::npos) break;
            st = p2 + 1; } }
    return true; }

bool EnginePrefs::save(const std::string& path) const {
    Ini ini;
    ini.set("editor", "language", language);
    ini.set("editor", "last_project", lastProject);
    std::string rs;
    for (size_t i = 0; i < recent.size(); ++i) { if (i) rs += "|"; rs += recent[i]; }
    ini.set("editor", "recent", rs);
    return ini.save(path); }

void EnginePrefs::touchRecent(const std::string& dir) {
    for (auto it = recent.begin(); it != recent.end(); ++it)
        if (*it == dir) { recent.erase(it); break; }
    recent.insert(recent.begin(), dir);
    while (recent.size() > 6) recent.pop_back();
    lastProject = dir; }

std::string Editor::enginePrefsPath() const {
    return pathJoin(env.engineDir.empty() ? "." : env.engineDir, "editor.ini"); }
void Editor::loadEnginePrefs() { eprefs.load(enginePrefsPath()); }
void Editor::saveEnginePrefs() { eprefs.save(enginePrefsPath()); }

bool Editor::openProject(const std::string& dirPath) {
    if (!proj.load(dirPath)) { lastLog = "proje acilamadi (project.json yok): " + dirPath; return false; }
    env.engineDir = "";
    logOk(fmt(tr("project opened: %s (%s mode)"), proj.name.c_str(), proj.mode.c_str()));
    return true; }

bool Editor::newProject(const std::string& dirPath, const std::string& name, const std::string& mode,
                        const std::string& dim, const std::string& platform) {
    if (!proj.create(dirPath, name, mode, dim, platform, env)) { lastLog = "proje olusturulamadi"; return false; }
    builtDir_.clear();
    logOk(fmt(tr("project created: %s"), proj.dir.c_str()));
    return true; }
void Editor::saveProject() { proj.save(); }
void Editor::savePrefs() { proj.prefs.save(proj.prefsPath()); }

// ---------------- klasor / dosya ----------------
bool Editor::makeFolder(const std::string& rel) {
    if (!proj.loaded) return false;
    return makeDirs(absOf(rel)); }
bool Editor::createFile(const std::string& rel, const std::string& content) {
    if (!proj.loaded) return false;
    return writeFileText(absOf(rel), content); }
bool Editor::writeTextFile(const std::string& rel, const std::string& content) {
    return writeFileText(absOf(rel), content); }
bool Editor::readTextFile(const std::string& rel, std::string& out) {
    return readFileText(absOf(rel), out); }

bool Editor::importFile(const std::string& srcDiskPath, std::string* outRel, std::string* outInfo) {
    if (!proj.loaded || !fileExists(srcDiskPath)) return false;
    std::string ext = extOf(srcDiskPath);
    std::string dest;
    std::string info;
    // ses bicimleri
    if (ext == "wav" || ext == "mp3" || ext == "ogg") {
        dest = pathJoin("assets/audio", fileNameOf(srcDiskPath));
        info = "ses dogrudan destekleniyor";
        if (outRel) *outRel = dest;
        if (!copyFileAs(srcDiskPath, absOf(dest))) return false;
    } else if (ext == "m4a" || ext == "aac" || ext == "flac" || ext == "aiff" || ext == "wma" || ext == "opus") {
        // ffmpeg ile wav'e cevir (oyun ici wav garantisi; m4a/mp3/flac destegi)
        std::string stem = stemOf(srcDiskPath);
        std::string safeName;
        for (char c : stem) safeName += isalnum((unsigned char)c) || c == '_' || c == '-' ? c : '_';
        dest = fmt("assets/audio/%s.wav", safeName.c_str());
        std::string cmd = fmt("ffmpeg -y -loglevel error -i \"%s\" -ac 2 -ar 48000 \"%s\"",
                              srcDiskPath.c_str(), absOf(dest).c_str());
        std::string log;
        int rc = runCapture(cmd, log);
        if (rc != 0 || !fileExists(absOf(dest))) {
            lastLog = fmt("ffmpeg cevrimi basarisiz (%s): %s", ext.c_str(), log.c_str());
            if (outInfo) *outInfo = lastLog;
            return false; }
        info = fmt("%s -> wav cevrildi (ffmpeg)", ext.c_str());
        if (outRel) *outRel = dest;
    } else if (ext == "dialog" || ext == "txt") {
        makeDirs(pathJoin(proj.assetsDir(), "dialogs"));
        dest = pathJoin("assets/dialogs", fileNameOf(srcDiskPath));
        info = ext == "dialog" ? "diyalog metin dosyasi" : "metin dosyasi";
        if (outRel) *outRel = dest;
        if (!copyFileAs(srcDiskPath, absOf(dest))) return false;
    } else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "tga") {
        dest = pathJoin("assets/images", fileNameOf(srcDiskPath));
        info = "gorsel";
        if (outRel) *outRel = dest;
        if (!copyFileAs(srcDiskPath, absOf(dest))) return false;
    } else {
        makeDirs(pathJoin(proj.assetsDir(), "files"));
        dest = pathJoin("assets/files", fileNameOf(srcDiskPath));
        info = "genel dosya";
        if (outRel) *outRel = dest;
        if (!copyFileAs(srcDiskPath, absOf(dest))) return false; }
    if (outInfo) *outInfo = info;
    logOk(fmt(tr("import: %s (%s)"), dest.c_str(), info.c_str()));
    return true; }

bool Editor::deletePathRel(const std::string& rel) {
    return removePath(absOf(rel)); }
bool Editor::renamePathRel(const std::string& rel, const std::string& newName) {
    std::string src = absOf(rel);
    std::string dstDir = dirNameOf(src);
    return rename(src.c_str(), pathJoin(dstDir, newName).c_str()) == 0; }

void Editor::listTree(std::vector<std::string>& out) {
    out.clear();
    if (!proj.loaded) return;
    std::function<void(const std::string&, const std::string&)> walk = [&](const std::string& absDir, const std::string& relDir) {
        std::vector<std::string> ls;
        listDir(absDir, ls, false);
        for (auto& n : ls) {
            std::string absP = pathJoin(absDir, n);
            std::string relP = relDir.empty() ? n : relDir + "/" + n;
            if (dirExists(absP)) {
                if (relP == "build") continue;   // build gizle
                out.push_back(relP + "/");
                walk(absP, relP); }
            else out.push_back(relP); } };
    walk(proj.dir, ""); }

// ---------------- olusturucular ----------------
bool Editor::newScript(const std::string& name, const std::string& lang, std::string* outRel) {
    std::string rel, content;
    if (lang == "cpp") {
        rel = fmt("scripts/%s.cpp", name.c_str());
        content = std::string("// ") + name + " - CRANK C++ modulu\n"
                  "#include \"crank_game_api.h\"\n\n"
                  "static const CkApiTable* api = nullptr;\n\n"
                  "extern \"C\" int crank_module_start(const CkApiTable* a) { api = a; return 0; }\n"
                  "extern \"C\" void crank_module_update(double dt) { (void)dt; }\n"
                  "extern \"C\" void crank_module_event(const char* json) { (void)json; }\n"
                  "extern \"C\" void crank_module_stop(void) {}\n"; }
    else {
        rel = fmt("scripts/%s.py", name.c_str());
        content = std::string("# ") + name + " - CRANK Python betigi\nimport crankpy\n\n"
                  "def guncelle(m):\n    pass\n\n"
                  "crankpy.on(\"update\", guncelle)\n"
                  "crankpy.run()\n"; }
    if (!writeFileText(absOf(rel), content)) return false;
    if (outRel) *outRel = rel;
    return true; }

bool Editor::newScene(const std::string& name, const std::string& dim, std::string* outRel) {
    std::string rel = fmt("scenes/%s.cscene", name.c_str());
    Scene s;
    s.name = name;
    s.dimension = dim.empty() ? proj.dimension : dim;
    WorldEntity sp; sp.id = 1; sp.name = "baslangic"; sp.type = "player_spawn"; sp.solid = false;
    WorldEntity tr; tr.id = 2; tr.name = "bolum_baslangici"; tr.type = "trigger";
    tr.kind = "level_start"; tr.message = "BOLUM BASLANGICI"; tr.solid = false;
    tr.size = s.dimension == "3d" ? Vec3(4, 4, 4) : Vec3(6, 6, 2);
    s.ents = { sp, tr };
    if (!s.save(absOf(rel))) return false;
    if (outRel) *outRel = rel;
    return true; }

bool Editor::newDialog(const std::string& name, std::string* outRel) {
    makeDirs(pathJoin(proj.assetsDir(), "dialogs"));
    std::string rel = fmt("assets/dialogs/%s.dialog", name.c_str());
    std::string content;
    content = "# " + name + " - Crank diyalog dosyasi (metin tabanli)\n";
    content += "# Bicimler:  [Konusan] metin   |   Konusan: metin   |   sadece metin\n";
    content += "# '#' ile baslayan satirlar yorumdur.\n\n";
    content += "[" + name + "] Merhaba! Ben Crank diyalog sistemiyim.\n";
    content += "[" + name + "] E tusu ile sonraki satira gec, ESC ile kapatabilirsin.\n";
    content += "[" + name + "] Bu dosyayi editorde acip duzenleyebilirsin.\n";
    if (!writeFileText(absOf(rel), content)) return false;
    if (outRel) *outRel = rel;
    return true; }

bool Editor::newSoundPlaceholder(const std::string& name) {
    // not: import gercek sesi getirir; bu yalnizca liste girdisi degil, bilgi
    lastLog = "ses eklemek icin dosyayi import edin (wav/mp3/ogg/m4a/flac)";
    return false; }

// ---------------- teshis ----------------
static bool parseGccErrors(const std::string& out, const std::string& projDir, const std::string& lang, std::vector<Diag>& diags) {
    for (auto& line : split(out, '\n')) {
        std::string l = trim(line);
        // biçim: <yol>:<sat>:<sut>: error: <mesaj>  veya <yol>:<sat>: error: <mesaj>
        size_t p1 = l.find(':');
        if (p1 == std::string::npos) continue;
        std::string file = l.substr(0, p1);
        std::string rest = l.substr(p1 + 1);
        size_t p2 = rest.find(':');
        if (p2 == std::string::npos) continue;
        std::string lineStr = trim(rest.substr(0, p2));
        std::string rest2 = trim(rest.substr(p2 + 1));
        int col = 0;
        size_t p3 = rest2.find(':');
        std::string kind, msg;
        if (p3 != std::string::npos && (startsWith(trim(rest2.substr(0, p3)), "error") ||
                                        toLong(trim(rest2.substr(0, p3)), -1) >= 0)) {
            std::string colStr = trim(rest2.substr(0, p3));
            col = (int)toLong(colStr, 0);
            std::string rest3 = trim(rest2.substr(p3 + 1));
            size_t sp = rest3.find(':');
            if (sp != std::string::npos) { kind = trim(rest3.substr(0, sp)); msg = trim(rest3.substr(sp + 1)); }
            else { kind = rest3; msg = rest3; } }
        else {
            size_t sp = rest2.find(':');
            if (sp != std::string::npos) { kind = trim(rest2.substr(0, sp)); msg = trim(rest2.substr(sp + 1)); }
            else continue; }
        if (kind.find("error") != std::string::npos || kind == "fatal error") {
            Diag d;
            if (startsWith(file, projDir)) file = file.substr(projDir.size());
            while (!file.empty() && file[0] == '/') file = file.substr(1);
            d.file = file; d.line = (int)toLong(lineStr, 0); d.col = col; d.msg = msg; d.isErr = true; d.lang = lang;
            diags.push_back(d); } }
    return true; }

static bool parsePyErrors(const std::string& out, const std::string& projDir, std::vector<Diag>& diags) {
    for (auto& line : split(out, '\n')) {
        std::string l = trim(line);
        if (!contains(l, "File \"")) continue;
        size_t a = l.find("File \"") + 6;
        size_t b = l.find('"', a);
        if (b == std::string::npos) continue;
        std::string file = l.substr(a, b - a);
        std::string rest = l.substr(b + 1);
        // , line N
        size_t lp = rest.find("line ");
        if (lp == std::string::npos) continue;
        std::string numStr;
        for (size_t i = lp + 5; i < rest.size() && isdigit((unsigned char)rest[i]); ++i) numStr += rest[i];
        Diag d;
        if (startsWith(file, projDir)) file = file.substr(projDir.size());
        while (!file.empty() && file[0] == '/') file = file.substr(1);
        d.file = file; d.line = (int)toLong(numStr, 0); d.col = 0;
        // sonraki satirdaki mesaji da ekle
        d.msg = "sozdizimi hatasi";
        d.isErr = true; d.lang = "python";
        diags.push_back(d); }
    return true; }

bool Editor::checkScripts(std::vector<Diag>& diags, std::string& summary) {
    diags.clear();
    if (!proj.loaded) return false;
    std::vector<std::string> ls;
    listDir(proj.scriptsDir(), ls, false);
    int nCpp = 0, nPy = 0;
    for (auto& f : ls) {
        std::string ext = extOf(f);
        std::string full = pathJoin(proj.scriptsDir(), f);
        if (ext == "cpp") {
            nCpp++;
            std::string cmd = fmt("g++ -fsyntax-only -std=c++17 -I\"%s\" \"%s\" 2>&1", env.apiDir.c_str(), full.c_str());
            std::string out;
            runCapture(cmd, out);
            parseGccErrors(out, proj.dir, "cpp", diags); }
        else if (ext == "py") {
            nPy++;
            std::string cmd = fmt("python3 -m py_compile \"%s\" 2>&1", full.c_str());
            std::string out;
            runCapture(cmd, out);
            parsePyErrors(out, proj.dir, diags); } }
    summary = fmt("%d C++ modul, %d python betik kontrol edildi; %d hata", nCpp, nPy, (int)diags.size());
    return true; }

// ---------------- derleme ----------------
bool Editor::buildGame(std::string& outDir, std::string& log) {
    if (!proj.loaded) return false;
    std::string safe;
    for (char c : proj.name) safe += isalnum((unsigned char)c) || c == '_' ? c : '_';
    std::string bd = pathJoin(proj.buildDir(), safe);
    removePath(bd);
    if (!makeDirs(bd)) { lastLog = "build klasoru olusturulamadi"; return false; }
    // klasor yapisina gore kopyala (oyun motor icine sikistirilmaz; dosyalar acik kalir)
    copyDirTree(proj.scenesDir(), pathJoin(bd, "scenes"));
    copyDirTree(proj.assetsDir(), pathJoin(bd, "assets"));
    copyDirTree(proj.scriptsDir(), pathJoin(bd, "scripts"));
    // manifest
    JVal m = JVal::object();
    m.set("engine", JVal("crank"));
    m.set("name", JVal(proj.name));
    m.set("mode", JVal(proj.mode));
    m.set("dimension", JVal(proj.dimension));
    m.set("platform", JVal(proj.platform));
    m.set("startScene", JVal(proj.startScene));
    JVal pr = JVal::object();
    pr.set("mouse_sensitivity", JVal((double)proj.prefs.mouseSens));
    pr.set("invert_y", JVal(proj.prefs.invertY));
    pr.set("sounds", JVal(proj.prefs.sounds));
    pr.set("click_sounds", JVal(proj.prefs.clickSounds));
    pr.set("volume", JVal((double)proj.prefs.volume));
    pr.set("vsync", JVal(proj.prefs.vsync));
    m.set("prefs", pr);
    writeFileText(pathJoin(bd, "game.json"), jsonDump(m, true));
    // profesyonel mod: C++ modulleri derle
    std::vector<std::string> ls;
    listDir(proj.scriptsDir(), ls, false);
    bool hasCpp = false, hasPy = false;
    for (auto& f : ls) { std::string e = extOf(f); if (e == "cpp") hasCpp = true; if (e == "py") hasPy = true; }
    if (proj.mode == "pro" && hasCpp) {
        // basit yontem: tum cpp'leri tek modulde birlestir
        std::string combined;
        for (auto& f : ls) {
            if (extOf(f) != "cpp") continue;
            std::string src;
            readFileText(pathJoin(proj.scriptsDir(), f), src);
            combined += fmt("\n// ==== %s ====\n%s\n", f.c_str(), src.c_str()); }
        std::string combinedPath = pathJoin(pathJoin(bd, "scripts"), "_combined_module.cpp");
        writeFileText(combinedPath, combined);
        makeDirs(pathJoin(bd, "bin"));
        std::string soPath = pathJoin(pathJoin(bd, "bin"), "game_module.so");
        std::string cmd = fmt("g++ -std=c++17 -O2 -shared -fPIC -I\"%s\" \"%s\" -o \"%s\" 2>&1",
                              env.apiDir.c_str(), combinedPath.c_str(), soPath.c_str());
        std::string out;
        int rc = runCapture(cmd, out);
        log += out;
        if (rc != 0) { lastLog = "C++ modul derlenemedi:\n" + out; return false; }
        log += fmt("game_module.so derlendi\n");
        // windows hedefi: mingw varsa .dll de uret
        if (!mingwPath().empty() && (proj.platform == "windows" || proj.platform == "both")) {
            std::string dllPath = pathJoin(pathJoin(bd, "bin"), "game_module.dll");
            std::string cmd2 = fmt("\"%s\" -std=c++17 -O2 -shared -I\"%s\" \"%s\" -o \"%s\" 2>&1",
                                   mingwPath().c_str(), env.apiDir.c_str(), combinedPath.c_str(), dllPath.c_str());
            std::string out2;
            int rc2 = runCapture(cmd2, out2);
            log += out2;
            if (rc2 == 0) log += "game_module.dll derlendi (mingw-w64)\n";
            else log += fmt("mingw dll derlemesi basarisiz: %s\n", out2.c_str()); }
        else if (proj.platform == "windows" || proj.platform == "both") {
            log += "not: mingw-w64 yok; Windows .dll icin mingw kurun veya MSVC projesi kullanin (game_module.dll kaynagi scripts/_combined_module.cpp)\n"; } }
    if (hasPy) log += "python betikleri kopyalandi (calismada python3 suresi ile acilir)\n";
    log += fmt("oyun derlendi: %s\n", bd.c_str());
    outDir = bd;
    builtDir_ = bd;
    lastLog = log;
    return true; }

} // namespace ck
