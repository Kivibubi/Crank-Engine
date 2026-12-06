// ============================================================
//  CRANK ENGINE - Betik sistemi uygulama
// ============================================================
#include "crank_script.h"
#include "../api/crank_game_api.h"
#include <dlfcn.h>
#include <math.h>

namespace ck {

// ---- python tarafina gonderilecek komutlarin karsiligi ----
static JVal inputsJson(GameWorld* w) {
    JVal o = JVal::object();
    o.set("forward", JVal(w->scriptInput("forward")));
    o.set("back", JVal(w->scriptInput("back")));
    o.set("left", JVal(w->scriptInput("left")));
    o.set("right", JVal(w->scriptInput("right")));
    o.set("jump", JVal(w->scriptInput("jump")));
    o.set("interact", JVal(w->scriptInput("interact")));
    o.set("run", JVal(w->scriptInput("run")));
    o.set("menu", JVal(w->scriptInput("menu")));
    o.set("score", JVal((double)w->score));
    return o; }

bool ScriptHost::startPython(const std::string& path, const std::string& pyLibDir) {
    stop();
    scriptPath = path;
    if (!fileExists(path)) { lastError = fmt("betik bulunamadi: %s", path.c_str()); logErr(lastError); return false; }
    std::string py = which("python3");
    if (py.empty()) { lastError = "python3 bulunamadi (profesyonel mod Python betikleri icin gerekli)"; logErr(lastError); return false; }
    std::vector<std::string> args;
    args.push_back("-u");
    args.push_back(path);
    setenv("PYTHONPATH", pyLibDir.c_str(), 1);
    setenv("PYTHONUNBUFFERED", "1", 1);
    if (!py_.open(py, args)) { lastError = "python sureci baslatilamadi"; logErr(lastError); return false; }
    pyActive_ = true;
    fireEvent("start");
    logOk(fmt("python betigi basladi: %s", fileNameOf(path).c_str()));
    return true; }

bool ScriptHost::loadCppModule(const std::string& soPath) {
    stop();
    scriptPath = soPath;
    if (!fileExists(soPath)) { lastError = fmt("modul bulunamadi: %s", soPath.c_str()); logErr(lastError); return false; }
    cppLib_.h = dlopen(soPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!cppLib_.h) { lastError = fmt("modul yuklenemedi: %s", dlerror()); logErr(lastError); return false; }
    m_start_ = (int (*)(const void*))libSym(cppLib_, "crank_module_start");
    m_update_ = (void (*)(double))libSym(cppLib_, "crank_module_update");
    m_event_ = (void (*)(const char*))libSym(cppLib_, "crank_module_event");
    m_stop_ = (void (*)())libSym(cppLib_, "crank_module_stop");
    if (!m_start_ || !m_update_) { lastError = "modul eksik sembol: crank_module_start/update"; logErr(lastError); return false; }
    cppActive_ = true;
    // CkApiTable doldur
    static CkApiTable api;
    static GameWorld* gW = w_;
    api.log = [](const char* msg) { logMsg(CK_LOG_DEV, fmt("[modul] %s", msg)); };
    api.move = [](int id, float dx, float dy, float dz) { if (gW) gW->moveEnt(id, Vec3(dx, dy, dz)); };
    api.set_pos = [](int id, float x, float y, float z) { if (gW) gW->setEntPos(id, Vec3(x, y, z)); };
    api.get_pos = [](int id, float* x, float* y, float* z) {
        if (!gW) return;
        Vec3 p = gW->getEntPos(id);
        if (x) *x = p.x; if (y) *y = p.y; if (z) *z = p.z; };
    api.set_visible = [](int id, int v) { if (gW) gW->setEntVisible(id, v != 0); };
    api.play = [](const char* asset, float vol) { if (gW) gW->playSound(asset, vol); };
    api.banner = [](const char* text) { if (gW) gW->showBanner(text); };
    api.add_score = [](int n) { if (gW) gW->addScore(n); };
    api.get_score = []() { return gW ? gW->score : 0; };
    api.input = [](const char* name) { return (gW && gW->scriptInput(name)) ? 1 : 0; };
    api.quit = []() { if (gW) gW->quitRequested = true; };
    api.next_scene = [](const char* path) { if (gW) { gW->nextScene = path; gW->wantNext = true; } };
    api.dt = 0;
    int rc = m_start_(&api);
    if (rc != 0) { lastError = fmt("crank_module_start %d dondu", rc); logWarn(lastError); }
    logOk(fmt("C++ modul yuklendi: %s", fileNameOf(soPath).c_str()));
    return true; }

void ScriptHost::fireEvent(const std::string& name, const JVal& data) {
    JVal ev = JVal::object();
    ev.set("ev", JVal(name));
    if (data.type == JVal::JObj)
        for (auto& kv : data.obj) ev.set(kv.first, kv.second);
    eventQueue_.push_back(jsonDump(ev, false)); }

void ScriptHost::pump(double dt) {
    // C++ modul update
    if (cppActive_ && m_update_) m_update_(dt);
    // python'a olay gonder
    if (pyActive_) {
        // update olayina girdiler de eklenir
        JVal ev = JVal::object();
        ev.set("ev", JVal("update"));
        ev.set("dt", JVal(dt));
        ev.set("inputs", inputsJson(w_));
        py_.writeLine(jsonDump(ev, false));
        for (auto& e : eventQueue_) py_.writeLine(e);
        eventQueue_.clear();
        // python'dan gelen komutlari isle
        std::string line;
        while (py_.readLine(line, 0)) handleCommand(line);
        std::string eline;
        while (py_.readErr(eline, 0)) logMsg(CK_LOG_ERR, fmt("[python] %s", eline.c_str()));
        if (!py_.alive()) {
            logWarn("python betigi sonlandi");
            pyActive_ = false; } } }

void ScriptHost::handleCommand(const std::string& line) {
    if (line.empty()) return;
    JVal c; std::string err;
    if (!jsonParse(line, c, &err)) { logWarn(fmt("[python] bozuk komut: %s", line.c_str())); return; }
    std::string cmd = c.getStr("cmd");
    int id = (int)c.getNum("id");
    if (cmd == "log") {
        logMsg(CK_LOG_DEV, fmt("[betik] %s", c.getStr("msg").c_str())); }
    else if (cmd == "move") {
        const JVal* d = c.find("d");
        if (d && d->type == JVal::JArr && d->arr.size() >= 3)
            w_->moveEnt(id, Vec3((float)d->arr[0].asNum(), (float)d->arr[1].asNum(), (float)d->arr[2].asNum())); }
    else if (cmd == "setpos") {
        const JVal* p = c.find("p");
        if (p && p->type == JVal::JArr && p->arr.size() >= 3)
            w_->setEntPos(id, Vec3((float)p->arr[0].asNum(), (float)p->arr[1].asNum(), (float)p->arr[2].asNum())); }
    else if (cmd == "getpos") {
        Vec3 p = w_->getEntPos(id);
        JVal res = JVal::object();
        res.set("ev", JVal("res"));
        res.set("req", JVal((double)c.getNum("req")));
        JVal a = JVal::array();
        a.push(JVal((double)p.x)); a.push(JVal((double)p.y)); a.push(JVal((double)p.z));
        res.set("val", a);
        py_.writeLine(jsonDump(res, false)); }
    else if (cmd == "visible") {
        w_->setEntVisible(id, c.getBool("v", true)); }
    else if (cmd == "play") {
        w_->playSound(c.getStr("sound"), (float)c.getNum("vol", 1.0)); }
    else if (cmd == "banner") {
        w_->showBanner(c.getStr("text")); }
    else if (cmd == "score") {
        w_->addScore((int)c.getNum("add", 1)); }
    else if (cmd == "say") {
        // betikten mesaj baloncugu: {"cmd":"say","who":"Rehber","text":"..."}
        w_->openDialog(c.getStr("who", "NPC"), c.getStr("text"), false); }
    else if (cmd == "quit") {
        w_->quitRequested = true; }
    else if (cmd == "next") {
        w_->nextScene = c.getStr("scene");
        w_->wantNext = true; }
    else if (cmd == "spawn") {
        // yeni varlik ekle (basit prop)
        WorldEntity e;
        e.id = w_->scene.nextFreeId();
        e.name = c.getStr("name", fmt("betik_varligi_%d", e.id));
        e.type = c.getStr("type", "prop");
        const JVal* p = c.find("p");
        if (p && p->arr.size() >= 3)
            e.pos = Vec3((float)p->arr[0].asNum(), (float)p->arr[1].asNum(), (float)p->arr[2].asNum());
        const JVal* s = c.find("s");
        if (s && s->arr.size() >= 3)
            e.size = Vec3((float)s->arr[0].asNum(), (float)s->arr[1].asNum(), (float)s->arr[2].asNum());
        w_->scene.ents.push_back(e); }
    else {
        logDev(fmt("[betik] bilinmeyen komut: %s", cmd.c_str())); } }

void ScriptHost::stop() {
    if (pyActive_) { py_.close(); pyActive_ = false; }
    if (cppActive_ && m_stop_) { m_stop_(); cppActive_ = false; }
    if (cppLib_.h) { libClose(cppLib_); }
    eventQueue_.clear(); }

} // namespace ck
