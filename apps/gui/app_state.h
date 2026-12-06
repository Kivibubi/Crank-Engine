// ============================================================
//  CRANK ENGINE - GUI editor durum (apps/gui)
// ============================================================
#pragma once
#include "crank_ui.h"
#include "crank_script.h"
#include <pthread.h>

namespace ckapp {
using namespace ck;

struct CodeTab {
    std::string path;      // proje icindeki bagil yol
    std::string lang;      // cpp | python
    ck::CodeEditor editor;
    bool open = true;
};

struct MenuState {
    int openIdx = -1;      // acik menunun indeksi (-1 yok)
    int x0 = 30;           // acik menu basliginin x'i
    std::vector<std::string> items;   // acik menu ogeleri (kare sonunda en uste cizilir)
};

enum ImportMode { IM_FILE = 0, IM_FOLDER = 1, IM_NEWFILE = 2, IM_OPENPROJ = 3, IM_NEWSCENE = 4 };

struct DialogLine { std::string who, text; };

// diyalog (mesaj kutusu) editoru: .dialog dosyasi satirlari
struct DialogTab {
    std::string path;
    bool open = false;
    std::vector<DialogLine> lines;
    std::vector<std::string> header;   // basdaki # yorumlari korunur
    int sel = -1;
};

struct AppState {
    ck::Editor editor;
    ck::Renderer renderer;
    ck::AudioEngine audio;
    ck::Window window;
    ck::Gui gui;
    ck::ScriptHost* script = nullptr;
    ck::GameWorld world;

    // ekran akisi: 0 acilis (logo + yukleniyor), 1 ana menu, 2 editor
    int screen = 0;
    double splashT = 0;

    // ana menu
    int mmSel = -1;
    int mmScroll = 0;

    // pencere durumu
    int screenW = 1280, screenH = 720;
    bool running = true;
    bool vsyncApplied = false;

    // diyalog editoru + viewport ekstra
    DialogTab dtab;
    bool wireframe = false;

    // sol panel
    int leftTab = 0;               // 0 hiyerarsi, 1 varliklar
    std::vector<std::string> tree;
    int treeSel = -1;
    int entSel = -1;               // secili varlik id (-1 yok)

    // sahne
    std::string scenePath;         // acik sahne (rel)
    ck::Scene editScene;           // editor kopyasi
    bool sceneDirty = false;

    // viewport kamera
    bool dim3D = true;
    float camYaw = 35, camPitch = 30, camDist = 24;
    bool orbitGrabbing = false;      // surukleme sirasinda fare yakalandi mi
    Vec2 orbitGrabPos;               // yakalama anindaki fare konumu (birakincada geri)
    ck::Vec3 camTarget = ck::Vec3(0, 1, 0);
    float cam2DX = 0, cam2DY = 0, cam2DZoom = 1;

    // kod sekmeleri
    std::vector<CodeTab> tabs;
    int activeTab = -1;            // -1 konsol
    int consoleSel = 0;
    int consoleScroll = 0;

    // pencereler (acik/kapali)
    bool winPrefs = false, winBuild = false, winAbout = false, winHelp = false;
    bool winWizard = false, winImg = false, winSound = false;
    bool winNewEntity = false, winImport = false, winScriptNew = false, winOpenProj = false;
    bool winUpdates = false;
    bool winLang = false;   // ilk acilis: dil sorma penceresi (editor.ini bos ise)
    Rect rLang = ck::Rect(420, 250, 440, 210);
    Rect rRecent = ck::Rect(-1, -1, 400, 300);   // ana menu Son Projeler penceresi (sablon: ilk karede konumlanir)
    int simFrame = 0;                            // (test) otomatik etkilesim kare sayaci
    int importMode = IM_FILE;
    std::string openProjPath;
    Rect rUpdates = ck::Rect(420, 220, 470, 290);
    Rect rPrefs = ck::Rect(360, 120, 460, 420), rBuild = ck::Rect(300, 100, 560, 430);
    Rect rAbout = ck::Rect(420, 200, 440, 260), rHelp = ck::Rect(340, 120, 600, 460);
    Rect rWizard = ck::Rect(340, 130, 600, 420), rImg = ck::Rect(200, 80, 760, 560);
    Rect rSound = ck::Rect(220, 120, 720, 420), rNewEnt = ck::Rect(420, 220, 380, 200);
    Rect rImport = ck::Rect(400, 200, 460, 190), rScriptNew = ck::Rect(420, 230, 400, 180);
    MenuState menu;

    // sihirbaz durumu
    std::string wzName = "YeniOyun";
    std::string wzError;   // sihirbaz olusturma hatasi (kirmizi yazar)
    int wzMode = 0;                // 0 kolay, 1 profesyonel
    int wzDim = 1;                 // 0 2D, 1 3D
    int wzPlat = 0;                // 0 linux, 1 windows, 2 ikisi
    bool wzSounds = true;
    float wzSens = 2.5f;

    // import / dosya diyaloglari
    std::string tfPath;            // dis dosya yolu
    std::string tfNewName;
    int scriptLang = 0;            // 0 python, 1 cpp
    std::string buildLog, buildOutDir;
    bool checking = false;
    std::vector<ck::Diag> lastDiags;
    std::string checkSummary;

    // resim/ses editorleri
    ck::PixelEditor pix;
    ck::SoundEditor snd;
    std::string imgSavePath = "assets/images/yeni.png";
    std::string sndOpenPath;
    int sndSel = -1;

    // calistirma (play mode)
    bool playing = false;
    std::string playScene;

    // konsol buffer
    std::vector<std::pair<int, std::string>> console;
    pthread_mutex_t logMtx = PTHREAD_MUTEX_INITIALIZER;
    std::string engineDir, binDir, templatesDir, apiDir;

    void pushConsole(int level, const std::string& line);
    void logSink(int level, const std::string& line);
};

} // namespace ckapp
