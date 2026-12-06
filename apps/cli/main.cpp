// ============================================================
//  CRANK ENGINE - CLI (apps/cli/main.cpp)
//  Komut satiri arayuzu: proje/klasor/dosya/betik/sahne/varlik
//  yonetimi, derleme, paketleme, tercihler, calistirma
// ============================================================
#include "crank_editor.h"
#include "crank_script.h"
#include <unistd.h>

using namespace ck;

static Editor ed;

static std::string lastProjectPath() {
    std::string p = pathJoin(homeDir(), ".crank_engine");
    makeDirs(p);
    return pathJoin(p, "last_project.txt"); }

static bool loadLastProject() {
    std::string s;
    if (readFileText(lastProjectPath(), s)) {
        std::string dir = trim(s);
        if (dirExists(dir) && ed.openProject(dir)) return true; }
    return false; }

static void saveLastProject() {
    writeFileText(lastProjectPath(), ed.proj.dir); }

static bool needProject() {
    if (ed.proj.loaded) return true;
    if (loadLastProject()) return true;
    logErr(tr("open a project first:  crank new <name>  or  crank open <folder>"));
    return false; }

static std::string argFlag(const std::vector<std::string>& a, const std::string& flag, const std::string& def = "") {
    for (size_t i = 0; i + 1 < a.size(); ++i)
        if (a[i] == flag) return a[i + 1];
    return def; }

static Vec3 parseVec3(const std::string& s, const Vec3& def) {
    auto v = split(s, ',');
    if (v.size() < 3) return def;
    return Vec3((float)toDouble(v[0], def.x), (float)toDouble(v[1], def.y), (float)toDouble(v[2], def.z)); }

// ---------------- komutlar ----------------
static int cmdHelp() {
    printf("CRANK ENGINE 1.0 - komut satiri arayuzu\n\n");
    printf("Kullanim: crank_cli <komut> [parametreler]\n\n");
    printf("Proje:\n");
    printf("  new <ad> [--mode easy|pro] [--dim 2d|3d] [--platform linux|windows|both] [--dir <ustklasor>]\n");
    printf("  open <klasor>            projeyi ac (sonra komutlar bu projede calisir)\n");
    printf("  status                   proje ozeti\n");
    printf("Klasor/Dosya:\n");
    printf("  list                     proje agaci\n");
    printf("  mkdir <klasor>           klasor olustur\n");
    printf("  touch <dosya> [icerik]   dosya olustur\n");
    printf("  import <dosya>...        dis dosyayi projeye ekle (m4a/flac -> wav)\n");
    printf("  rm <yol>                 sil\n");
    printf("  mv <yol> <yeniad>        yeniden adlandir\n");
    printf("Betik/Sahne:\n");
    printf("  script <python|cpp> <ad>  betik olustur (profesyonel mod)\n");
    printf("  dialog new <ad>           diyalog metin dosyasi olustur (.dialog)\n");
    printf("  check                    betikleri derle, hatalari goster\n");
    printf("  scene new <ad> [--dim 2d|3d]\n");
    printf("  scene info               acik sahne ozeti\n");
    printf("Varlik:\n");
    printf("  entity add <tip> [--kind tur] [--name ad] [--pos x,y,z] [--size w,h,d] [--message M] [--next sahne] [--sound ses]\n");
    printf("  entity list\n");
    printf("  entity set <id> <ozellik> <deger>   (pos,size,rot,color,name,kind,message,next,sound,solid,visible)\n");
    printf("Derleme/Paketleme:\n");
    printf("  build                    klasor yapisina gore derle\n");
    printf("  package pnp|steam|epic|gog|msstore|datalib\n");
    printf("Tercihler:\n");
    printf("  prefs show\n");
    printf("  prefs set <grup> <anahtar> <deger>   orn: prefs set mouse sensitivity 3.5 | prefs set sound enabled off\n");
    printf("Calistirma:\n");
    printf("  run [--scene scenes/x.cscene] [--data oyun_data.so]  oyunu pencerede calistirir\n");
    printf("  version\n");
    return 0; }

static int cmdNew(const std::vector<std::string>& a) {
    if (a.size() < 2) { logErr(tr("usage: crank_cli new <name> [--mode easy|pro] [--dim 2d|3d] [--platform ...]")); return 1; }
    std::string name = a[1];
    std::string mode = lower(argFlag(a, "--mode", "easy"));
    std::string dim = lower(argFlag(a, "--dim", "3d"));
    std::string plat = lower(argFlag(a, "--platform", "linux"));
    std::string parent = argFlag(a, "--dir", pathJoin(homeDir(), "crank_projeler"));
    if (mode != "easy" && mode != "pro") mode = "easy";
    if (dim != "2d" && dim != "3d") dim = "3d";
    std::string dir = pathJoin(parent, name);
    if (!ed.newProject(dir, name, mode, dim, plat)) return 1;
    saveLastProject();
    ed.proj.prefs.sounds = true;
    ed.savePrefs();
    logOk(fmt(tr("mode: %s | dimension: %s | platform: %s"), mode == "pro" ? tr("professional (code)") : tr("easy (no code)"), dim.c_str(), plat.c_str()));
    logOk(tr("next steps: crank_cli entity add ... ; crank_cli build ; crank_cli package pnp"));
    return 0; }

static int cmdOpen(const std::vector<std::string>& a) {
    if (a.size() < 2) { logErr(tr("usage: crank_cli open <folder>")); return 1; }
    if (!ed.openProject(a[1])) return 1;
    saveLastProject();
    return 0; }

static int cmdStatus() {
    if (!needProject()) return 1;
    logOk(fmt(tr("project : %s"), ed.proj.dir.c_str()));
    logOk(fmt(tr("name    : %s"), ed.proj.name.c_str()));
    logOk(fmt(tr("mode    : %s"), ed.proj.mode == "pro" ? tr("professional (C++/Python code mode)") : tr("easy (no code)")));
    logOk(fmt(tr("dimension: %s"), ed.proj.dimension.c_str()));
    logOk(fmt(tr("platform: %s"), ed.proj.platform.c_str()));
    logOk(fmt(tr("start scene: %s"), ed.proj.startScene.c_str()));
    logOk(fmt(tr("mouse sensitivity: %.2f | sounds: %s"), (double)ed.proj.prefs.mouseSens, ed.proj.prefs.sounds ? tr("on") : tr("off")));
    return 0; }

static int cmdList() {
    if (!needProject()) return 1;
    std::vector<std::string> tree;
    ed.listTree(tree);
    for (auto& t : tree) printf("%s\n", t.c_str());
    printf("(%d yol)\n", (int)tree.size());
    return 0; }

static int cmdEntity(const std::vector<std::string>& a) {
    if (!needProject()) return 1;
    if (a.size() < 2) { logErr(tr("usage: entity add|list|set ...")); return 1; }
    std::string scenePath = ed.proj.startScene;
    Scene s = Scene::load(ed.absOf(scenePath));
    if (s.ents.empty() && s.name.empty()) { logErr(tr("scene unreadable: ") + scenePath); return 1; }
    std::string sub = a[1];
    if (sub == "list") {
        for (auto& e : s.ents)
            printf("#%-3d %-14s %-10s konum(%.1f,%.1f,%.1f) boyut(%.1f,%.1f,%.1f)%s%s\n",
                   e.id, e.type.c_str(), e.kind.c_str(), (double)e.pos.x, (double)e.pos.y, (double)e.pos.z,
                   (double)e.size.x, (double)e.size.y, (double)e.size.z,
                   e.message.empty() ? "" : fmt("  mesaj=\"%s\"", e.message.c_str()).c_str(),
                   e.next.empty() ? "" : fmt("  sonraki=%s", e.next.c_str()).c_str());
        return 0; }
    if (sub == "add") {
        if (a.size() < 3) { logErr(tr("usage: entity add <type> [--kind K] [--name N] [--pos x,y,z] [--size w,h,d] [--message M] ...")); return 1; }
        WorldEntity e;
        e.id = s.nextFreeId();
        e.type = a[2];
        e.kind = argFlag(a, "--kind", e.type == "trigger" ? "interact" : "");
        e.name = argFlag(a, "--name", e.type + "_" + fmt("%d", e.id));
        e.pos = parseVec3(argFlag(a, "--pos", "0,1,0"), Vec3(0, 1, 0));
        e.size = parseVec3(argFlag(a, "--size", "2,2,2"), Vec3(2, 2, 2));
        e.rot = parseVec3(argFlag(a, "--rot", "0,0,0"), Vec3());
        e.message = argFlag(a, "--message", "");
        e.next = argFlag(a, "--next", "");
        e.sound = argFlag(a, "--sound", "");
        e.sprite = argFlag(a, "--sprite", "");
        e.text = argFlag(a, "--text", "");
        e.script = argFlag(a, "--script", "");
        e.dialog = argFlag(a, "--dialog", "");
        e.score = (float)toDouble(argFlag(a, "--score", "0"));
        e.speed = (float)toDouble(argFlag(a, "--speed", "0"));
        e.range = (float)toDouble(argFlag(a, "--range", "0"));
        std::string color = argFlag(a, "--color", "");
        if (!color.empty()) e.color = Color::fromHex((unsigned)strtoul(replaceAll(color, "#", "").c_str(), nullptr, 16));
        if (argFlag(a, "--nonsolid", "") == "x" || e.type == "trigger" || e.type == "player_spawn") e.solid = false;
        s.ents.push_back(e);
        s.save(ed.absOf(scenePath));
        logOk(fmt(tr("entity added: #%d %s (%s) -> %s"), e.id, e.name.c_str(), e.type.c_str(), scenePath.c_str()));
        return 0; }
    if (sub == "set") {
        if (a.size() < 5) { logErr(tr("usage: entity set <id> <property> <value>")); return 1; }
        int id = (int)toLong(a[2], -1);
        WorldEntity* e = s.find(id);
        if (!e) { logErr(fmt(tr("entity #%d not found (see entity list)"), id)); return 1; }
        std::string prop = lower(a[3]), val = a[4];
        if (prop == "name") e->name = val;
        else if (prop == "kind") e->kind = val;
        else if (prop == "pos") e->pos = parseVec3(val, e->pos);
        else if (prop == "size") e->size = parseVec3(val, e->size);
        else if (prop == "rot") e->rot = parseVec3(val, e->rot);
        else if (prop == "color") e->color = Color::fromHex((unsigned)strtoul(replaceAll(val, "#", "").c_str(), nullptr, 16));
        else if (prop == "message") e->message = val;
        else if (prop == "next") e->next = val;
        else if (prop == "sound") e->sound = val;
        else if (prop == "sprite") e->sprite = val;
        else if (prop == "text") e->text = val;
        else if (prop == "script") e->script = val;
        else if (prop == "dialog") e->dialog = val;
        else if (prop == "score") e->score = (float)toDouble(val, e->score);
        else if (prop == "speed") e->speed = (float)toDouble(val, e->speed);
        else if (prop == "range") e->range = (float)toDouble(val, e->range);
        else if (prop == "solid") e->solid = val == "1" || val == "true" || val == "on";
        else if (prop == "visible") e->visible = val == "1" || val == "true" || val == "on";
        else { logErr(tr("unknown property: ") + prop); return 1; }
        s.save(ed.absOf(scenePath));
        logOk(fmt("#%d %s = %s", id, prop.c_str(), val.c_str()));
        return 0; }
    logErr(tr("unknown subcommand: ") + sub);
    return 1; }

static int cmdScene(const std::vector<std::string>& a) {
    if (!needProject()) return 1;
    if (a.size() >= 3 && a[1] == "new") {
        std::string rel;
        if (!ed.newScene(a[2], lower(argFlag(a, "--dim", ed.proj.dimension)), &rel)) return 1;
        logOk(tr("scene created: ") + rel);
        return 0; }
    if (a.size() >= 2 && a[1] == "info") {
        Scene s = Scene::load(ed.absOf(ed.proj.startScene));
        logOk(fmt(tr("scene: %s (%s, %d entities)"), s.name.c_str(), s.dimension.c_str(), (int)s.ents.size()));
        logOk(fmt(tr("player start: (%.1f, %.1f, %.1f)  yaw: %.0f"), (double)s.playerStart.x, (double)s.playerStart.y, (double)s.playerStart.z, (double)s.playerYaw));
        return 0; }
    logErr(tr("usage: scene new <name> | scene info"));
    return 1; }

static int cmdPrefs(const std::vector<std::string>& a) {
    if (!needProject()) return 1;
    if (a.size() < 2 || a[1] == "show") {
        GamePrefs& P = ed.proj.prefs;
        printf("[mouse]\n sensitivity=%.2f\n invert_y=%s\n[sound]\n enabled=%s\n click_sounds=%s\n volume=%.2f\n[video]\n vsync=%s\n fullscreen=%s\n show_stats=%s\n[controls]\n forward=%s back=%s left=%s right=%s jump=%s interact=%s run=%s menu=%s\n",
               (double)P.mouseSens, P.invertY ? "true" : "false", P.sounds ? "true" : "false",
               P.clickSounds ? "true" : "false", (double)P.volume, P.vsync ? "true" : "false",
               P.fullscreen ? "true" : "false", P.showStats ? "true" : "false",
               winKeyName(P.bindForward), winKeyName(P.bindBack), winKeyName(P.bindLeft), winKeyName(P.bindRight),
               winKeyName(P.bindJump), winKeyName(P.bindInteract), winKeyName(P.bindRun), winKeyName(P.bindMenu));
        return 0; }
    if (a.size() >= 5 && a[1] == "set") {
        std::string grp = lower(a[2]), key = lower(a[3]), val = lower(a[4]);
        GamePrefs& P = ed.proj.prefs;
        if (grp == "mouse") {
            if (key == "sensitivity") P.mouseSens = (float)toDouble(val, P.mouseSens);
            else if (key == "invert_y") P.invertY = val == "on" || val == "true" || val == "1";
            else { logErr(tr("unknown key: ") + key); return 1; } }
        else if (grp == "sound") {
            if (key == "enabled") P.sounds = val == "on" || val == "true" || val == "1";
            else if (key == "click_sounds") P.clickSounds = val == "on" || val == "true" || val == "1";
            else if (key == "volume") P.volume = (float)toDouble(val, P.volume);
            else { logErr(tr("unknown key: ") + key); return 1; } }
        else if (grp == "video") {
            if (key == "vsync") P.vsync = val == "on" || val == "true" || val == "1";
            else if (key == "fullscreen") P.fullscreen = val == "on" || val == "true" || val == "1";
            else if (key == "show_stats") P.showStats = val == "on" || val == "true" || val == "1";
            else if (key == "width") P.width = (int)toLong(val, P.width);
            else if (key == "height") P.height = (int)toLong(val, P.height);
            else { logErr(tr("unknown key: ") + key); return 1; } }
        else if (grp == "controls") {
            int k = winKeyFromName(val.c_str());
            if (!k) { logErr(tr("unknown key-code: ") + val); return 1; }
            if (key == "forward") P.bindForward = k;
            else if (key == "back") P.bindBack = k;
            else if (key == "left") P.bindLeft = k;
            else if (key == "right") P.bindRight = k;
            else if (key == "jump") P.bindJump = k;
            else if (key == "interact") P.bindInteract = k;
            else if (key == "run") P.bindRun = k;
            else if (key == "menu") P.bindMenu = k;
            else { logErr(tr("unknown control: ") + key); return 1; } }
        else { logErr(tr("group: mouse|sound|video|controls")); return 1; }
        ed.savePrefs();
        logOk(fmt(tr("pref saved: [%s] %s = %s"), grp.c_str(), key.c_str(), val.c_str()));
        return 0; }
    logErr(tr("usage: prefs show | prefs set <group> <key> <value>"));
    return 1; }

static int cmdRun(const std::vector<std::string>& a) {
    if (!needProject()) return 1;
    std::string scene = argFlag(a, "--scene", ed.proj.startScene);
    std::string data = argFlag(a, "--data", "");
    std::string bin = pathJoin(ed.env.binDir, "crank_run");
    if (!fileExists(bin)) bin = "crank_run";
    std::string cmd = fmt("\"%s\" \"%s\" --scene \"%s\"%s", bin.c_str(), ed.proj.dir.c_str(), scene.c_str(),
                          data.empty() ? "" : fmt(" --data \"%s\"", data.c_str()).c_str());
    logOk(tr("starting game: ") + scene);
    int rc = system(cmd.c_str());
    return rc == 0 ? 0 : 1; }

int main(int argc, char** argv) {
    ed.loadEnginePrefs();           // <motor>/editor.ini
    ck::setLang(ed.eprefs.language);   // CLI mesajlari da dil takip eder
    // yollar
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    std::string binDir = n > 0 ? dirNameOf(buf) : ".";
    std::string engineDir = dirNameOf(binDir);
    ed.env.binDir = binDir;
    ed.env.engineDir = engineDir;
    ed.env.templatesDir = pathJoin(engineDir, "templates");
    ed.env.apiDir = pathJoin(pathJoin(engineDir, "engine"), "api");
    logSetColors(isatty(1) != 0);
    if (argc < 2) return cmdHelp();
    std::string cmd = lower(argv[1]);
    std::vector<std::string> a;
    for (int i = 1; i < argc; ++i) a.push_back(argv[i]);
    if (cmd == "help" || cmd == "--help" || cmd == "-h") return cmdHelp();
    if (cmd == "version") { logOk("Crank Engine 1.0 (CLI)"); return 0; }
    if (cmd == "new") return cmdNew(a);
    if (cmd == "open") return cmdOpen(a);
    if (cmd == "status") return cmdStatus();
    if (cmd == "list" || cmd == "ls") return cmdList();
    if (cmd == "mkdir") { if (!needProject()) return 1; std::string r = a.size() > 1 ? a[1] : ""; return ed.makeFolder(r) ? (logOk("klasor olusturuldu: " + r), 0) : (logErr(tr("could not create")), 1); }
    if (cmd == "touch") { if (!needProject() || a.size() < 2) return 1; std::string content = a.size() > 2 ? a[2] : ""; return ed.createFile(a[1], content) ? (logOk("dosya olusturuldu: " + a[1]), 0) : (logErr(tr("could not create")), 1); }
    if (cmd == "import") { if (!needProject() || a.size() < 2) return 1; int ok = 0; for (size_t i = 1; i < a.size(); ++i) if (ed.importFile(a[i])) ok++; return ok == (int)(a.size() - 1) ? 0 : 1; }
    if (cmd == "rm" || cmd == "del") { if (!needProject() || a.size() < 2) return 1; return ed.deletePathRel(a[1]) ? (logOk("silindi: " + a[1]), 0) : (logErr(tr("could not delete")), 1); }
    if (cmd == "mv") { if (!needProject() || a.size() < 3) return 1; return ed.renamePathRel(a[1], a[2]) ? (logOk("adi degisti"), 0) : (logErr(tr("could not rename")), 1); }
    if (cmd == "script") { if (!needProject() || a.size() < 3) { logErr("kullanim: script <python|cpp> <ad>"); return 1; } std::string rel; if (!ed.newScript(a[2], a[1] == "cpp" ? "cpp" : "py", &rel)) return 1; logOk(tr("script created: ") + rel); return 0; }
    if (cmd == "dialog") {
        if (!needProject() || a.size() < 3 || a[1] != "new") { logErr(tr("usage: dialog new <name>  (creates assets/dialogs/<name>.dialog)")); return 1; }
        std::string rel;
        if (!ed.newDialog(a[2], &rel)) return 1;
        logOk(tr("dialog created: ") + rel + tr("  (edit the text file and attach it to an npc entity)"));
        return 0; }
    if (cmd == "scene") return cmdScene(a);
    if (cmd == "entity" || cmd == "ent") return cmdEntity(a);
    if (cmd == "check") { if (!needProject()) return 1; std::vector<Diag> diags; std::string sum; ed.checkScripts(diags, sum); logMsg(CK_LOG_INFO, sum); for (auto& d : diags) logMsg(CK_LOG_ERR, fmt("%s:%d:%d: %s", d.file.c_str(), d.line, d.col, d.msg.c_str())); return diags.empty() ? 0 : 2; }
    if (cmd == "build") { if (!needProject()) return 1; std::string out, log; if (!ed.buildGame(out, log)) { logErr("derleme basarisiz:\n" + log + ed.lastLog); return 1; } logOk(tr("build complete: ") + out); return 0; }
    if (cmd == "package" || cmd == "pack") {
        if (!needProject() || a.size() < 2) { logErr(tr("usage: package pnp|steam|epic|gog|msstore|datalib")); return 1; }
        std::string what = lower(a[1]);
        std::string out, log;
        bool ok = false;
        if (what == "pnp") { out = pathJoin(ed.proj.buildDir(), ed.proj.name + "_PnP.zip"); ok = ed.packagePnP(out, log); }
        else if (what == "steam") ok = ed.packageSteam(pathJoin(ed.proj.buildDir(), "paketler"), log);
        else if (what == "epic") ok = ed.packageEpic(pathJoin(ed.proj.buildDir(), "paketler"), log);
        else if (what == "gog") ok = ed.packageGOG(pathJoin(ed.proj.buildDir(), "paketler"), log);
        else if (what == "msstore" || what == "ms") ok = ed.packageMSStore(pathJoin(ed.proj.buildDir(), "paketler"), log);
        else if (what == "datalib" || what == "dll" || what == "so") { ok = ed.packageDataLib(out, log); }
        else { logErr(tr("unknown package: ") + what); return 1; }
        printf("%s", log.c_str());
        if (!out.empty()) logOk(tr("output: ") + out);
        return ok ? 0 : 1; }
    if (cmd == "prefs") return cmdPrefs(a);
    if (cmd == "run") return cmdRun(a);
    logErr(tr("unknown command: ") + cmd + tr("  (type help)"));
    return 1; }
