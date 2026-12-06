// ============================================================
//  CRANK ENGINE - Dunya modulu: tercihler, sahne io, yardimcilar
// ============================================================
#include "crank_world.h"

namespace ck {

// ---------------- GamePrefs ----------------
bool GamePrefs::load(const std::string& iniPath) {
    Ini ini;
    if (!ini.load(iniPath)) return false;
    mouseSens = (float)ini.getNum("mouse", "sensitivity", mouseSens);
    invertY = ini.getBool("mouse", "invert_y", invertY);
    sounds = ini.getBool("sound", "enabled", sounds);
    clickSounds = ini.getBool("sound", "click_sounds", clickSounds);
    volume = (float)ini.getNum("sound", "volume", volume);
    vsync = ini.getBool("video", "vsync", vsync);
    width = (int)ini.getNum("video", "width", width);
    height = (int)ini.getNum("video", "height", height);
    fullscreen = ini.getBool("video", "fullscreen", fullscreen);
    showStats = ini.getBool("video", "show_stats", showStats);
    bindForward = winKeyFromName(ini.get("controls", "forward", winKeyName(bindForward)).c_str());
    bindBack = winKeyFromName(ini.get("controls", "back", winKeyName(bindBack)).c_str());
    bindLeft = winKeyFromName(ini.get("controls", "left", winKeyName(bindLeft)).c_str());
    bindRight = winKeyFromName(ini.get("controls", "right", winKeyName(bindRight)).c_str());
    bindJump = winKeyFromName(ini.get("controls", "jump", winKeyName(bindJump)).c_str());
    bindInteract = winKeyFromName(ini.get("controls", "interact", winKeyName(bindInteract)).c_str());
    bindRun = winKeyFromName(ini.get("controls", "run", winKeyName(bindRun)).c_str());
    bindMenu = winKeyFromName(ini.get("controls", "menu", winKeyName(bindMenu)).c_str());
    return true; }
bool GamePrefs::save(const std::string& iniPath) const {
    Ini ini;
    ini.setNum("mouse", "sensitivity", mouseSens, 2);
    ini.setBool("mouse", "invert_y", invertY);
    ini.setBool("sound", "enabled", sounds);
    ini.setBool("sound", "click_sounds", clickSounds);
    ini.setNum("sound", "volume", volume, 2);
    ini.setBool("video", "vsync", vsync);
    ini.setNum("video", "width", width, 0);
    ini.setNum("video", "height", height, 0);
    ini.setBool("video", "fullscreen", fullscreen);
    ini.setBool("video", "show_stats", showStats);
    ini.set("controls", "forward", winKeyName(bindForward));
    ini.set("controls", "back", winKeyName(bindBack));
    ini.set("controls", "left", winKeyName(bindLeft));
    ini.set("controls", "right", winKeyName(bindRight));
    ini.set("controls", "jump", winKeyName(bindJump));
    ini.set("controls", "interact", winKeyName(bindInteract));
    ini.set("controls", "run", winKeyName(bindRun));
    ini.set("controls", "menu", winKeyName(bindMenu));
    return ini.save(iniPath); }

// ---------------- Scene io ----------------
static JVal vecToJson(const Vec3& v) {
    JVal a = JVal::array();
    a.push(JVal((double)v.x)); a.push(JVal((double)v.y)); a.push(JVal((double)v.z));
    return a; }
static Vec3 vecFromJson(const JVal* a, const Vec3& def = Vec3()) {
    if (!a || a->type != JVal::JArr || a->arr.size() < 3) return def;
    return Vec3((float)a->arr[0].asNum(), (float)a->arr[1].asNum(), (float)a->arr[2].asNum()); }
static std::string colorToJson(const Color& c) {
    return fmt("#%02x%02x%02x", (int)(c.r * 255 + 0.5f), (int)(c.g * 255 + 0.5f), (int)(c.b * 255 + 0.5f)); }
static Color colorFromJson(const std::string& s, const Color& def) {
    if (s.empty()) return def;
    std::string t = s;
    if (t[0] == '#') t = t.substr(1);
    if (t.size() != 6) return def;
    unsigned v = (unsigned)strtoul(t.c_str(), nullptr, 16);
    return Color::fromHex(v); }

static JVal entToJson(const WorldEntity& e) {
    JVal o = JVal::object();
    o.set("id", JVal((double)e.id));
    o.set("name", JVal(e.name));
    o.set("type", JVal(e.type));
    if (!e.kind.empty()) o.set("kind", JVal(e.kind));
    o.set("pos", vecToJson(e.pos));
    o.set("rot", vecToJson(e.rot));
    o.set("size", vecToJson(e.size));
    o.set("color", JVal(colorToJson(e.color)));
    if (!e.message.empty()) o.set("message", JVal(e.message));
    if (!e.next.empty()) o.set("next", JVal(e.next));
    if (!e.sound.empty()) o.set("sound", JVal(e.sound));
    if (!e.sprite.empty()) o.set("sprite", JVal(e.sprite));
    if (!e.text.empty()) o.set("text", JVal(e.text));
    if (!e.script.empty()) o.set("script", JVal(e.script));
    if (!e.dialog.empty()) o.set("dialog", JVal(e.dialog));
    if (e.score != 0) o.set("score", JVal((double)e.score));
    if (e.speed != 0) o.set("speed", JVal((double)e.speed));
    if (e.range != 0) o.set("range", JVal((double)e.range));
    if (e.uvU != 0 || e.uvV != 0 || e.uvS != 1 || e.uvT != 1) {
        JVal uv = JVal::object();
        uv.set("u", JVal((double)e.uvU)); uv.set("v", JVal((double)e.uvV));
        uv.set("su", JVal((double)e.uvS)); uv.set("sv", JVal((double)e.uvT));
        o.set("uv", uv); }
    o.set("solid", JVal(e.solid));
    o.set("visible", JVal(e.visible));
    return o; }

static WorldEntity entFromJson(const JVal& o) {
    WorldEntity e;
    e.id = (int)o.getNum("id");
    e.name = o.getStr("name", "varlik");
    e.type = o.getStr("type", "prop");
    e.kind = o.getStr("kind");
    e.pos = vecFromJson(o.find("pos"));
    e.rot = vecFromJson(o.find("rot"));
    e.size = vecFromJson(o.find("size"), Vec3(2, 2, 2));
    e.color = colorFromJson(o.getStr("color"), e.color);
    e.message = o.getStr("message");
    e.next = o.getStr("next");
    e.sound = o.getStr("sound");
    e.sprite = o.getStr("sprite");
    e.text = o.getStr("text");
    e.script = o.getStr("script");
    e.dialog = o.getStr("dialog");
    e.score = (float)o.getNum("score");
    e.speed = (float)o.getNum("speed");
    e.range = (float)o.getNum("range");
    { const JVal* uv = o.find("uv");
      if (uv) { e.uvU = (float)uv->getNum("u"); e.uvV = (float)uv->getNum("v");
                e.uvS = (float)uv->getNum("su", 1); e.uvT = (float)uv->getNum("sv", 1); } }
    e.solid = o.getBool("solid", true);
    e.visible = o.getBool("visible", true);
    e.originPos = e.pos;
    return e; }

Scene Scene::load(const std::string& path, std::string* err) {
    Scene s;
    s.path = path;
    std::string text;
    if (!readFileText(path, text)) {
        if (err) *err = fmt("sahne okunamadi: %s", path.c_str());
        return s; }
    JVal root; std::string jerr;
    if (!jsonParse(text, root, &jerr)) {
        if (err) *err = fmt("sahne JSON hatasi (%s): %s", path.c_str(), jerr.c_str());
        return s; }
    if (const JVal* v = root.find("name")) s.name = v->asStr();
    if (const JVal* v = root.find("dimension")) s.dimension = v->asStr();
    s.sky = vecFromJson(root.find("sky"), s.sky);
    if (const JVal* v = root.find("ground")) s.ground = v->asBool(true);
    if (const JVal* v = root.find("gravity")) s.gravity = (float)v->asNum(s.gravity);
    const JVal* p = root.find("player");
    if (p) { s.playerStart = vecFromJson(p->find("pos"), s.playerStart);
        if (const JVal* y = p->find("yaw")) s.playerYaw = (float)y->asNum(); }
    if (const JVal* es = root.find("entities")) {
        if (es->type == JVal::JArr)
            for (auto& ev : es->arr) s.ents.push_back(entFromJson(ev)); }
    return s; }

bool Scene::save(const std::string& path) const {
    JVal root = JVal::object();
    root.set("engine", JVal("crank"));
    root.set("name", JVal(name));
    root.set("dimension", JVal(dimension));
    root.set("sky", vecToJson(sky));
    root.set("ground", JVal(ground));
    root.set("gravity", JVal((double)gravity));
    JVal p = JVal::object();
    p.set("pos", vecToJson(playerStart));
    p.set("yaw", JVal((double)playerYaw));
    root.set("player", p);
    JVal es = JVal::array();
    for (auto& e : ents) es.push(entToJson(e));
    root.set("entities", es);
    return writeFileText(path, jsonDump(root, true)); }

WorldEntity* Scene::find(int id) {
    for (auto& e : ents) if (e.id == id) return &e;
    return nullptr; }
WorldEntity* Scene::findByName(const std::string& n) {
    for (auto& e : ents) if (e.name == n) return &e;
    return nullptr; }
int Scene::nextFreeId() const {
    int mx = 0;
    for (auto& e : ents) if (e.id > mx) mx = e.id;
    return mx + 1; }

// ---------------- yardimcilar ----------------
static const struct { const char* type; const char* desc; } g_entTypes[] = {
    { "player_spawn", "Oyuncunun dogdugu nokta" },
    { "trigger", "Etkilesim/olay kutusu (bolum baslangici, bitis, etkilesim...)" },
    { "prop", "Kati dekor kutusu (carpisma engeli)" },
    { "sprite", "2D gorsel (resim varligi)" },
    { "text", "Dunya icinde yazı" },
    { "walker", "Ileri-geri gezen varlik" },
    { "npc", "Diyalog baloncuğu acan karakter (metin dosyasi: .dialog)" },
};
std::vector<std::string> entTypes() {
    std::vector<std::string> out;
    for (auto& t : g_entTypes) out.push_back(t.type);
    return out; }
const char* entTypeDesc(const std::string& type) {
    for (auto& t : g_entTypes) if (type == t.type) return t.desc;
    return ""; }
std::vector<std::string> triggerKinds() {
    return { "level_start", "level_end", "interact", "collect", "sound_zone", "dialog", "script" }; }

} // namespace ck
