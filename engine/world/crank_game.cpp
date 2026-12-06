// ============================================================
//  CRANK ENGINE - Oyun dunyasi: guncelleme + cizim + tetikler
//  (runtime ve editor play mode ortak kullanir)
// ============================================================
#include "crank_world.h"

namespace ck {

// ---------------- varlik cache ----------------
RTexture GameWorld::textureFor(const std::string& assetPath) {
    auto it = textures_.find(assetPath);
    if (it != textures_.end()) return it->second;
    RTexture t;
    std::vector<u8> d;
    if (dataResolver && dataResolver(assetPath, d)) {
        if (renderer_) t = renderer_->textureLoadPNG(d.data(), d.size()); }
    if (!t.valid) {
        std::string full = pathJoin(assetsRoot_, assetPath);
        if (readFile(full, d)) {
            if (renderer_) t = renderer_->textureLoadPNG(d.data(), d.size());
            if (!t.valid) logWarn(fmt(tr("image could not be loaded: %s"), full.c_str())); } }
    textures_[assetPath] = t;
    return t; }
AudioBuffer GameWorld::soundFor(const std::string& assetPath) {
    auto it = sounds_.find(assetPath);
    if (it != sounds_.end()) return it->second;
    AudioBuffer b;
    std::vector<u8> d;
    if (dataResolver && dataResolver(assetPath, d) && audio_) {
        b = audio_->loadMemory(d.data(), d.size(), extOf(assetPath)); }
    if (!b.valid()) {
        std::string full = pathJoin(assetsRoot_, assetPath);
        if (audio_) b = audio_->loadFile(full); }
    sounds_[assetPath] = b;
    return b; }

WorldEntity* GameWorld::ent(int id) { return scene.find(id); }
void GameWorld::moveEnt(int id, const Vec3& d) {
    WorldEntity* e = scene.find(id);
    if (e) e->pos += d; }
Vec3 GameWorld::getEntPos(int id) {
    WorldEntity* e = scene.find(id);
    return e ? e->pos : Vec3(); }
void GameWorld::setEntPos(int id, const Vec3& p) {
    WorldEntity* e = scene.find(id);
    if (e) e->pos = p; }
void GameWorld::setEntVisible(int id, bool v) {
    WorldEntity* e = scene.find(id);
    if (e) e->visible = v; }
void GameWorld::playSound(const std::string& assetPath, float vol) {
    if (audio_) audio_->play(soundFor(assetPath), vol, false); }

bool GameWorld::scriptInput(const std::string& name) {
    if (name == "forward") return inputDown(lastInput_, prefs.bindForward);
    if (name == "back") return inputDown(lastInput_, prefs.bindBack);
    if (name == "left") return inputDown(lastInput_, prefs.bindLeft);
    if (name == "right") return inputDown(lastInput_, prefs.bindRight);
    if (name == "jump") return inputDown(lastInput_, prefs.bindJump);
    if (name == "interact") return inputDown(lastInput_, prefs.bindInteract);
    if (name == "run") return inputDown(lastInput_, prefs.bindRun);
    if (name == "menu") return inputDown(lastInput_, prefs.bindMenu);
    return false; }

// ---------------- yukleme / baslatma ----------------
void GameWorld::clear() {
    scene = Scene();
    textures_.clear(); sounds_.clear();
    score = 0; banner.clear(); bannerTime = 0;
    started = false; wantNext = false; quitRequested = false;
    insideTriggers_.clear(); vy3_ = 0; }

bool GameWorld::loadScene(const std::string& path, const std::string& assetsRoot) {
    std::string err;
    Scene s = Scene::load(path, &err);
    if (!err.empty()) { lastError = err; logErr(err); return false; }
    scene = s;
    scene.path = path;
    assetsRoot_ = assetsRoot;   // varlik kok dizini (diyalog/ses/gorsel yollari bunun uzerinden)
    textures_.clear(); sounds_.clear();
    vy3_ = 0;
    return true; }

void GameWorld::start() {
    playerPos = scene.playerStart;
    playerRot = Vec3(0, scene.playerYaw, 0);
    playerVel2 = Vec2(0, 0);
    score = 0;
    insideTriggers_.clear();
    vy3_ = 0;
    for (auto& e : scene.ents) {
        e.fired = false; e.hidden = false; e.timer = 0; e.originPos = e.pos;
        if (e.type == "player_spawn") { playerPos = e.pos; playerRot = Vec3(0, e.rot.y, 0); } }
    started = true;
    for (auto& e : scene.ents)
        if (e.type == "trigger" && e.kind == "level_start")
            fireTrigger(e, true);
    logDev(fmt("sahne basladi: %s (%s, %d varlik)", scene.name.c_str(), scene.dimension.c_str(), (int)scene.ents.size())); }

// ---------------- tetikleyiciler ----------------
void GameWorld::fireTrigger(WorldEntity& e, bool isEnter) {
    if (!isEnter) return;
    if (scriptFire) {
        JVal d = JVal::object();
        d.set("id", JVal((double)e.id));
        d.set("kind", JVal(e.kind));
        d.set("name", JVal(e.name));
        scriptFire("enter:" + e.kind, d); }
    if (e.kind == "level_start") {
        banner = !e.message.empty() ? e.message : "BOLUM BASLANGICI";
        bannerTime = 3.0;
        if (!e.sound.empty()) playSound(e.sound, 0.9f); }
    else if (e.kind == "level_end") {
        banner = !e.message.empty() ? e.message : "BOLUM TAMAMLANDI";
        bannerTime = 3.0;
        if (!e.sound.empty()) playSound(e.sound, 1.0f);
        if (!e.next.empty()) { nextScene = e.next; wantNext = true; } }
    else if (e.kind == "collect") {
        if (!e.hidden) {
            e.hidden = true;
            addScore((int)e.score);
            if (!e.sound.empty()) playSound(e.sound, 0.8f);
            if (!e.message.empty()) { banner = e.message; bannerTime = 1.2; } } }
    else if (e.kind == "sound_zone") {
        if (!e.sound.empty()) playSound(e.sound, 1.0f); }
    else if (e.kind == "interact") {
        if (!e.message.empty()) { banner = e.message; bannerTime = 1.5; }
        if (!e.sound.empty()) playSound(e.sound, 1.0f); }
    else if (e.kind == "dialog") {
        // girilince otomatik mesaj baloncugu (metin dosyasi veya mesaj)
        openDialog(e.name, !e.dialog.empty() ? e.dialog : e.message, !e.dialog.empty()); }
    else if (e.kind == "script") {
        // betik olayi yukarida (scriptFire) tetiklendi
    }
}

// ---------------- fizik ----------------
bool GameWorld::collideAt(const Vec3& pos, const Vec3& bodyHalf, AABB* hitOut) {
    AABB body(pos - bodyHalf, pos + bodyHalf);
    for (auto& e : scene.ents) {
        if (!e.solid || e.hidden || e.type == "trigger" || e.type == "player_spawn" ||
            e.type == "text") continue;
        if (is2D() && e.type == "sprite") continue;  // 2D sprite katı degil (dekor)
        if (body.overlaps(e.box())) { if (hitOut) *hitOut = e.box(); return true; } }
    return false; }

void GameWorld::physicsMove(Vec3& pos, const Vec3& delta, const Vec3& bodyHalf) {
    Vec3 test = pos + Vec3(delta.x, 0, 0);
    if (!collideAt(test, bodyHalf)) pos.x = test.x;
    test = pos + Vec3(0, delta.y, 0);
    if (!collideAt(test, bodyHalf)) pos.y = test.y;
    else { if (delta.y < 0) onGround = true; }
    test = pos + Vec3(0, 0, delta.z);
    if (!collideAt(test, bodyHalf)) pos.z = test.z; }

// ---------------- guncelleme ----------------
GameStatus GameWorld::update(const WinInput& in, double dt) {
    if (!started) start();
    lastInput_ = in;
    if (bannerTime > 0) bannerTime -= dt;

    // ---------- oyuncu ----------
    bool run = inputDown(in, prefs.bindRun);
    float speed = is2D() ? (run ? 12.0f : 7.0f) : (run ? 9.0f : 5.0f);
    if (is2D()) {
        float vx = 0;
        if (inputDown(in, prefs.bindLeft)) vx -= speed;
        if (inputDown(in, prefs.bindRight)) vx += speed;
        if (inputDown(in, prefs.bindJump) && onGround) { playerVel2.y = 9.5f; onGround = false; }
        playerVel2.y += scene.gravity * (float)dt * 0.55f;
        if (playerVel2.y < -25) playerVel2.y = -25;
        Vec3 half = playerHalf();
        Vec3 test = playerPos + Vec3(vx * (float)dt, 0, 0);
        if (!collideAt(test, half)) playerPos.x = test.x;
        test = playerPos + Vec3(0, playerVel2.y * (float)dt, 0);
        if (!collideAt(test, half)) { playerPos.y = test.y; onGround = false; }
        else {
            if (playerVel2.y < 0) onGround = true;
            playerVel2.y = 0; }
    } else {
        // 3D FPS: fare ile bakis
        if (in.focused) {
            float degPerPx = prefs.mouseSens * 0.12f;
            playerRot.y -= in.mouseDelta.x * degPerPx;
            playerRot.x -= in.mouseDelta.y * degPerPx * (prefs.invertY ? -1.0f : 1.0f);
            if (playerRot.x > 89) playerRot.x = 89;
            if (playerRot.x < -89) playerRot.x = -89;
            if (playerRot.y >= 360) playerRot.y -= 360;
            if (playerRot.y < 0) playerRot.y += 360; }
        float ry = playerRot.y * (float)M_PI / 180.0f;
        Vec3 fwd(cosf(ry), 0, -sinf(ry)), right(sinf(ry), 0, cosf(ry));
        Vec3 wish;
        if (inputDown(in, prefs.bindForward)) wish += fwd;
        if (inputDown(in, prefs.bindBack)) wish -= fwd;
        if (inputDown(in, prefs.bindLeft)) wish -= right;
        if (inputDown(in, prefs.bindRight)) wish += right;
        if (wish.len2() > 0) wish = wish.norm() * speed;
        if (onGround && inputPressed(in, prefs.bindJump)) { vy3_ = 8.5f; onGround = false; }
        vy3_ += scene.gravity * (float)dt;
        Vec3 delta(wish.x * (float)dt, vy3_ * (float)dt, wish.z * (float)dt);
        onGround = false;
        physicsMove(playerPos, delta, playerHalf());
        if (playerPos.y < -60) { playerPos = scene.playerStart; vy3_ = 0; } }

    // ---------- walker'lar ----------
    for (auto& e : scene.ents) {
        if (e.type == "walker" && !e.hidden) {
            double t = e.timer += dt;
            float amp = e.range > 0 ? e.range : 4.0f;
            float sp = e.speed > 0 ? e.speed : 2.0f;
            float off = sinf((float)t * sp) * amp;
            e.pos = e.originPos + Vec3(off, 0, 0); } }

    // ---------- trigger'lar ----------
    Vec3 half = playerHalf();
    AABB playerBox(playerPos - half, playerPos + half);
    std::vector<int> nowInside;
    interactHint.clear();
    for (auto& e : scene.ents) {
        if (e.type != "trigger" || e.hidden) continue;
        bool inside = playerBox.overlaps(e.box());
        bool was = false;
        for (int id : insideTriggers_) if (id == e.id) { was = true; break; }
        if (inside) nowInside.push_back(e.id);
        if (e.kind == "interact") {
            if (inside) {
                interactHint = fmt("[%s] %s", winKeyName(prefs.bindInteract),
                                   e.message.empty() ? "etkilesim" : e.message.c_str());
                if (inputPressed(in, prefs.bindInteract) && !was) fireTrigger(e, true);
                else if (inputPressed(in, prefs.bindInteract)) fireTrigger(e, true); }
        } else if (inside && !was) {
            fireTrigger(e, true); } }
    insideTriggers_ = nowInside;

    // npc yakinligi + diyalog ilerletme
    updateDialogAndNpc(in);

    // betik update
    if (scriptFire) {
        JVal d = JVal::object();
        d.set("dt", JVal(dt));
        scriptFire("update", d); }

    if (wantNext && (bannerTime <= 0 || !banner.empty())) return CK_NEXT_LEVEL;
    if (quitRequested) return CK_QUIT;
    return CK_PLAY; }

// ---------------- cizim ----------------
void GameWorld::draw(Renderer& r) {
    int drawnTotal = 0, culled = 0;
    if (is2D()) {
        r.setCamera2D(playerPos.x, playerPos.y, 1.0f);
        float ext = 4096;
        Color skyC(scene.sky.x, scene.sky.y, scene.sky.z, 1);
        r.drawRect2D(-ext, -ext, ext * 2, ext * 2, skyC);
        r.drawLine2D(-ext, 0, ext, 0, Color::fromHex(0x4a5a3a)); }
    else {
        r.setCamera3D(playerPos + eyeOffset(), playerRot, 90.0f);
        r.setClearColor(scene.sky.x, scene.sky.y, scene.sky.z);
        if (scene.ground) {
            r.drawGrid(64, 2, Color::fromHex(0x3c4636));
            r.drawPlaneY(0, 64, Color::fromRGBi(86, 98, 78)); } }
    for (auto& e : scene.ents) {
        if (e.hidden || !e.visible) continue;
        AABB b = e.box();
        bool vis = r.aabbVisible(b);
        if (!vis) { culled++; }
        if (e.type == "text") {
            if (!vis) continue;
            if (is2D()) r.drawTextShadow(CK_FONT_UI, e.pos.x, e.pos.y, e.text, e.color);
            drawnTotal++; continue; }
        if (!vis) continue;
        drawnTotal++;
        if (e.type == "prop" || e.type == "walker") {
            if (is2D()) r.drawRect2D(e.pos.x - e.size.x / 2, e.pos.y - e.size.y / 2, e.size.x, e.size.y, e.color);
            else r.drawBox(e.pos, e.size, e.rot, e.color); }
        else if (e.type == "sprite") {
            RTexture t = textureFor(e.sprite);
            if (t.valid)
                r.drawSprite2D(t, e.pos.x - e.size.x / 2, e.pos.y - e.size.y / 2, e.size.x, e.size.y, Color(1, 1, 1, 1));
            else r.drawRect2D(e.pos.x - e.size.x / 2, e.pos.y - e.size.y / 2, e.size.x, e.size.y, e.color); }
        else if (e.type == "trigger") {
            Color tc = Color::fromHex(0xffa000, 0.9f);
            if (e.kind == "level_start") tc = Color::fromHex(0x40c0ff, 0.9f);
            if (e.kind == "collect") tc = Color::fromHex(0xffd24a, 0.9f);
            if (is2D()) r.drawRectOutline2D(e.pos.x - e.size.x / 2, e.pos.y - e.size.y / 2, e.size.x, e.size.y, tc, 2);
            else r.drawBoxWire(e.pos, e.size, e.rot, tc); }
        else if (e.type == "player_spawn") {
            Color sc = Color::fromHex(0x50ff70, 0.9f);
            if (is2D()) r.drawRectOutline2D(e.pos.x - 8, e.pos.y - 8, 16, 16, sc, 2);
            else r.drawBoxWire(e.pos, Vec3(0.8f, 1.8f, 0.8f), Vec3(), sc); } }
    stats.drawn = drawnTotal; stats.culled = culled;
    if (is2D())
        r.drawRect2D(playerPos.x - 8, playerPos.y - 10, 16, 20, Color::fromHex(0xe0e0d0)); }

// ---------------- diyalog / mesaj baloncugu ----------------
static void parseDialogText(const std::string& txt, const std::string& fallbackSpeaker,
                            std::vector<GameWorld::DialogLine>& out) {
    for (auto& raw : split(txt, '\n')) {
        std::string line = trim(raw);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;   // yorum
        GameWorld::DialogLine dl;
        dl.speaker = fallbackSpeaker;
        // bicimler: "[Konusan] metin"  |  "Konusan: metin"  |  "Konusan| metin"  |  "metin"
        size_t cb = line.find(']');
        if (!line.empty() && line[0] == '[' && cb != std::string::npos) {
            dl.speaker = trim(line.substr(1, cb - 1));
            dl.text = trim(line.substr(cb + 1)); }
        else {
            size_t sep = line.find(": ");
            if (sep == std::string::npos) sep = line.find("| ");
            if (sep != std::string::npos && sep < 32) {
                dl.speaker = trim(line.substr(0, sep));
                dl.text = trim(line.substr(sep + 2)); }
            else dl.text = line; }
        if (!dl.text.empty()) out.push_back(dl); } }

bool GameWorld::openDialog(const std::string& title, const std::string& fileOrText, bool isFile) {
    dlgLines_.clear();
    dlgIdx_ = 0;
    dlgTitle_ = title;
    std::string content;
    if (isFile && !fileOrText.empty()) {
        std::string full = fileOrText;
        if (!fileExists(full)) full = pathJoin(assetsRoot_, fileOrText);
        if (dataResolver) { std::vector<u8> d; if (dataResolver(fileOrText, d)) content.assign(d.begin(), d.end()); }
        if (content.empty() && !readFileText(full, content)) {
            logWarn(fmt(tr("dialog file unreadable: %s (using message)"), fileOrText.c_str())); } }
    else content = fileOrText;
    if (content.empty()) content = "Merhaba!";
    parseDialogText(content, title, dlgLines_);
    if (dlgLines_.empty()) dlgLines_.push_back({ title, "..." });
    dlgOpen_ = true;
    dlgIdx_ = 0;
    return true; }

void GameWorld::dialogAdvance() {
    if (!dlgOpen_) return;
    ++dlgIdx_;
    if (dlgIdx_ >= (int)dlgLines_.size()) dialogClose(); }
void GameWorld::dialogClose() {
    dlgOpen_ = false;
    dlgLines_.clear();
    dlgIdx_ = 0; }

void GameWorld::updateDialogAndNpc(const WinInput& in) {
    // diyalog acikken: E devam, ESC kapat
    if (dlgOpen_) {
        if (inputPressed(in, prefs.bindInteract)) dialogAdvance();
        if (inputPressed(in, prefs.bindMenu)) dialogClose();
        interactHint.clear();
        return; }
    // en yakin npc (etkilesim yaricapi)
    Vec3 half = playerHalf();
    AABB playerBox(playerPos - half, playerPos + half);
    npcNearId_ = -1;
    float bestDist = 1e9f;
    for (auto& e : scene.ents) {
        if (e.hidden || e.type != "npc") continue;
        AABB eb(e.pos - e.size * 0.5f, e.pos + e.size * 0.5f);
        AABB reach(eb.mn - Vec3(1.6f, 1.6f, 1.6f), eb.mx + Vec3(1.6f, 1.6f, 1.6f));
        if (!playerBox.overlaps(reach)) continue;
        float d = (e.pos - playerPos).len2();
        if (d < bestDist) { bestDist = d; npcNearId_ = e.id; } }
    WorldEntity* npc = npcNearId_ >= 0 ? scene.find(npcNearId_) : nullptr;
    if (npc) {
        interactHint = fmt("[%s] konus: %s", winKeyName(prefs.bindInteract), npc->name.c_str());
        if (inputPressed(in, prefs.bindInteract))
            openDialog(npc->name, !npc->dialog.empty() ? npc->dialog : npc->message, !npc->dialog.empty()); }
    else interactHint.clear(); }

void GameWorld::drawDialogBubble(Renderer& r, int screenW, int screenH) {
    if (!dlgOpen_ || dlgLines_.empty() || dlgIdx_ >= (int)dlgLines_.size()) return;
    const DialogLine& dl = dlgLines_[dlgIdx_];
    int bw = std::min(560, screenW - 80);
    int bx = (screenW - bw) / 2;
    // metni sar (basit kelime kaydirma)
    std::vector<std::string> rows;
    {
        std::string cur;
        auto words = splitWS(dl.text);
        for (auto& w : words) {
            std::string t = cur.empty() ? w : cur + " " + w;
            if (r.textSize(CK_FONT_UI, t).x > bw - 36 && !cur.empty()) {
                rows.push_back(cur); cur = w;
                if (rows.size() >= 3) break; }
            else cur = t; }
        if (!cur.empty() && rows.size() < 3) rows.push_back(cur); }
    int bh = 66 + (int)rows.size() * 17;
    int by = screenH - bh - 36;
    // GoldSrc balon paneli
    r.drawRect2D((float)bx, (float)by, (float)bw, (float)bh, Color::fromHex(0x1E2418));
    r.drawRectOutline2D((float)bx, (float)by, (float)bw, (float)bh, Color::fromHex(0xFFB000), 1);
    r.drawRect2D((float)bx, (float)by, (float)bw, 2, Color::fromHex(0xFFB000));
    // konusmaci
    r.drawTextShadow(CK_FONT_TITLE, (float)(bx + 12), (float)(by + 8), dl.speaker, Color::fromHex(0xFFB000));
    r.drawTextShadow(CK_FONT_SMALL, (float)(bx + bw - 64), (float)(by + 12),
                     fmt("%d/%d", dlgIdx_ + 1, (int)dlgLines_.size()), Color::fromHex(0x9AA08C));
    // metin
    int yy = by + 34;
    for (auto& row : rows) {
        r.drawTextShadow(CK_FONT_UI, (float)(bx + 12), (float)yy, row, Color::fromHex(0xE8E4D8));
        yy += 17; }
    // ipucu
    r.drawTextShadow(CK_FONT_SMALL, (float)(bx + 12), (float)(by + bh - 18),
                     fmt("[%s] devam   [%s] kapat", winKeyName(prefs.bindInteract), winKeyName(prefs.bindMenu)),
                     Color::fromHex(0x9AA08C)); }

} // namespace ck
