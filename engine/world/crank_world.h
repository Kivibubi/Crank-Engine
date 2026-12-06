// ============================================================
//  CRANK ENGINE - Dunya / Oyun modulu (libcrank_world.so)
//  Varliklar, trigger'lar (bolum baslangici/bitis/etkilesim),
//  AABB fizik, input esleme (kontroller), sahne JSON io,
//  2D/3D calisma alani, cizim + frustum culling
// ============================================================
#pragma once
#include "crank_core.h"
#include "crank_render.h"
#include "crank_winx.h"
#include "crank_audio.h"

namespace ck {

// ---------------- tercihler (proje/genel) ----------------
struct GamePrefs {
    // fare
    float mouseSens = 2.5f;
    bool invertY = false;
    // ses (opsiyonel kapatma)
    bool sounds = true;
    bool clickSounds = true;
    float volume = 0.8f;
    // goruntuleme
    bool vsync = true;
    int width = 1280, height = 720;
    bool fullscreen = false;
    bool showStats = false;        // r_speeds 1 gibi
    // kontroller (bindings)
    int bindForward = WK_W, bindBack = WK_S, bindLeft = WK_A, bindRight = WK_D;
    int bindJump = WK_SPACE, bindInteract = WK_E, bindRun = WK_LSHIFT, bindMenu = WK_ESCAPE;

    bool load(const std::string& iniPath);
    bool save(const std::string& iniPath) const;
};

// ---------------- varlik ----------------
struct WorldEntity {
    int id = 0;
    std::string name = "varlik";
    std::string type = "prop";       // player_spawn | trigger | prop | sprite | text | walker
    std::string kind;                // trigger icin: level_start | level_end | interact | collect | sound_zone | script
    Vec3 pos, rot, size = Vec3(2, 2, 2);
    Color color = Color::fromHex(0x8a9a7b);
    std::string message, next, sound, sprite, text, script, dialog;
    float score = 0, speed = 0, range = 0;
    // UV (sprite/dokulu varliklar icin editorde duzenlenebilir)
    float uvU = 0, uvV = 0, uvS = 1, uvT = 1;   // kaydirma + olcek
    bool solid = true, visible = true;
    // calisma anindaki durum
    bool fired = false, hidden = false;
    Vec3 originPos; double timer = 0;
    int npcNearId = -1;
    AABB box() const {
        Vec3 h = size * 0.5f;
        return AABB(pos - h, pos + h); }
};

struct Scene {
    std::string name = "sahne";
    std::string path;
    std::string dimension = "3d";    // "2d" | "3d"
    Vec3 sky = Vec3(0.55f, 0.68f, 0.78f);
    bool ground = true;
    float gravity = -22.0f;
    Vec3 playerStart = Vec3(0, 1.8f, 8);
    float playerYaw = 180.0f;
    std::vector<WorldEntity> ents;

    static Scene load(const std::string& path, std::string* err = nullptr);
    bool save(const std::string& path) const;
    WorldEntity* find(int id);
    WorldEntity* findByName(const std::string& n);
    int nextFreeId() const;
};

// ---------------- oyun durumu (runtime + editor play) ----------------
enum GameStatus { CK_PLAY = 0, CK_LEVEL_DONE, CK_NEXT_LEVEL, CK_QUIT };

class GameWorld {
public:
    GameWorld() {}
    ~GameWorld() { clear(); }

    void clear();
    bool loadScene(const std::string& path, const std::string& assetsRoot);
    void start();                                   // spawn + level_start + betik start
    GameStatus update(const WinInput& in, double dt);
    void draw(Renderer& r);
    void setWindow(Window* w) { win_ = w; }         // fare yakalama icin
    void setAssetsRoot(const std::string& p) { assetsRoot_ = p; }

    // tercihler/esleme
    GamePrefs prefs;
    bool inputDown(const WinInput& in, int key) const { return key > 0 && key < CK_KEY_COUNT && in.down[key]; }
    bool inputPressed(const WinInput& in, int key) const { return key > 0 && key < CK_KEY_COUNT && in.pressed[key]; }

    // durum
    Scene scene;
    bool started = false;
    int score = 0;
    Vec3 playerPos = Vec3(0, 1.8f, 8);
    Vec3 playerRot = Vec3(0, 180, 0);   // pitch,yaw,roll (deg)
    Vec2 playerVel2 = Vec2(0, 0);       // 2D mod
    bool onGround = false;
    std::string banner; double bannerTime = 0;   // buyuk yazı (bolum baslangici/bitisi)
    std::string interactHint;
    std::string nextScene;
    bool wantNext = false;
    bool quitRequested = false;
    std::string lastError;
    RenderStats stats;

    // betik entegrasyonu (ScriptHost doldurur)
    std::function<void(const std::string&, const JVal&)> scriptFire;
    bool scriptInput(const std::string& name);   // betik icin girdi sorgusu

    // varlik cozumleyici (.dll/.so kaynak paketi icin) — dosya yoksa devreye girer
    std::function<bool(const std::string&, std::vector<u8>&)> dataResolver;

    // ---- mesaj baloncugu / diyalog sistemi (metin dosyasi tabanli) ----
    struct DialogLine { std::string speaker, text; };
    bool dialogActive() const { return dlgOpen_; }
    // diyalog ac: metin dosyasi (proje icindeki bagil yol) veya dogrudan metin
    bool openDialog(const std::string& title, const std::string& fileOrText, bool isFile);
    void dialogAdvance();          // E ile sonraki satir / kapat
    void dialogClose();            // ESC ile kapat
    void drawDialogBubble(Renderer& r, int screenW, int screenH);   // UI katmaninda ciz
    std::string dialogHint;        // "[E] konus: ..." ipucu

    // renderer (doku yukleme icin; cizimden once set edilmeli)
    void setRenderer(Renderer* r) { renderer_ = r; }
    // betiklerden cagrilan yardimcilar
    WorldEntity* ent(int id);
    void moveEnt(int id, const Vec3& d);
    Vec3 getEntPos(int id);
    void setEntPos(int id, const Vec3& p);
    void setEntVisible(int id, bool v);
    void playSound(const std::string& assetPath, float vol = 1.0f);
    void showBanner(const std::string& text) { banner = text; bannerTime = 2.5; }
    void addScore(int n) { score += n; }
    bool inputActive(const std::string& name);    // "forward"...
    // 2D konumu yardimci
    bool is2D() const { return scene.dimension == "2d"; }

private:
    Window* win_ = nullptr;
    Renderer* renderer_ = nullptr;
    std::string assetsRoot_;
    std::map<std::string, RTexture> textures_;   // asset cache
    std::map<std::string, AudioBuffer> sounds_;
    WinInput lastInput_;
    float vy3_ = 0;   // 3D dusey hiz
    std::vector<DialogLine> dlgLines_;
    int dlgIdx_ = 0;
    bool dlgOpen_ = false;
    std::string dlgTitle_;
    int npcNearId_ = -1;
    void updateDialogAndNpc(const WinInput& in);
    RTexture textureFor(const std::string& assetPath);
    AudioBuffer soundFor(const std::string& assetPath);
    // fizik
    void physicsMove(Vec3& pos, const Vec3& delta, const Vec3& bodyHalf);
    bool collideAt(const Vec3& pos, const Vec3& bodyHalf, AABB* hitOut = nullptr);
    Vec3 playerHalf() const { return is2D() ? Vec3(0.4f, 0.6f, 0.4f) : Vec3(0.35f, 0.9f, 0.35f); }
    Vec3 eyeOffset() const { return is2D() ? Vec3() : Vec3(0, 0.7f, 0); }
    // triggerlar
    void fireTrigger(WorldEntity& e, bool isEnter);
    std::vector<int> insideTriggers_;
    AudioEngine* audio_ = nullptr;   // sahibi app
public:
    void setAudio(AudioEngine* a) { audio_ = a; }
    AudioEngine* audio() { return audio_; }
};

// ---------------- yardimci: varlik turu bilgi ----------------
const char* entTypeDesc(const std::string& type);
std::vector<std::string> entTypes();
std::vector<std::string> triggerKinds();

} // namespace ck
