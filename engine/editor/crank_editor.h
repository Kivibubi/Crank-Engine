// ============================================================
//  CRANK ENGINE - Editor cekirdegi (libcrank_editor.so)
//  Proje modeli, klasor/dosya islemleri, ses/gorsel import
//  (ffmpeg ile m4a/flac cevrimi), derleme + hata teshisi,
//  paketleme: PnP zip, Steam, Epic, GOG, MS Store,
//  oyun kaynaklarini .dll (Windows) / .so (Linux) paketleme
// ============================================================
#pragma once
#include "crank_core.h"
#include "crank_world.h"

namespace ck {

struct Diag {
    std::string file;    // proje icindeki bagil yol
    int line = 0, col = 0;
    std::string msg;
    bool isErr = true;
    std::string lang;    // cpp | python
};

struct EditorEnv {
    std::string engineDir;    // motor kok dizini (templates/, api/, bin/)
    std::string binDir;       // derlenmis crank_run vb.
    std::string templatesDir;
    std::string apiDir;
};

struct Project {
    std::string dir;
    bool loaded = false;
    std::string name = "YeniOyun";
    std::string mode = "easy";        // easy | pro
    std::string dimension = "3d";     // 2d | 3d
    std::string platform = "linux";   // linux | windows | both
    std::string startScene = "scenes/bolum1.cscene";
    GamePrefs prefs;

    std::string projectFile() const { return pathJoin(dir, "project.json"); }
    std::string scenesDir() const { return pathJoin(dir, "scenes"); }
    std::string assetsDir() const { return pathJoin(dir, "assets"); }
    std::string scriptsDir() const { return pathJoin(dir, "scripts"); }
    std::string buildDir() const { return pathJoin(dir, "build"); }
    std::string prefsPath() const { return pathJoin(dir, "prefs.ini"); }

    bool load(const std::string& dirPath);
    bool create(const std::string& dirPath, const std::string& nm, const std::string& md,
                const std::string& dm, const std::string& plat, const EditorEnv& env);
    bool save();
};

// editor seviyesi tercihler (proje DISI): motor klasorunde editor.ini
struct EnginePrefs {
    std::string language = "tr";          // en | tr  (UI dili - Turkce baslar)
    std::string lastProject;              // en son acilan proje
    std::vector<std::string> recent;      // son projeler (en yeni basta, max 6)
    bool fresh = true;                    // editor.ini hic yoksa true -> editor dili SORULUR
    bool load(const std::string& path);
    bool save(const std::string& path) const;
    void touchRecent(const std::string& dir);
};

class Editor {
public:
    EditorEnv env;
    Project proj;
    EnginePrefs eprefs;
    std::string enginePrefsPath() const;  // <motor>/editor.ini
    void loadEnginePrefs();
    void saveEnginePrefs();

    // ---- proje ----
    bool openProject(const std::string& dirPath);
    bool newProject(const std::string& dirPath, const std::string& name, const std::string& mode,
                    const std::string& dim, const std::string& platform);
    void saveProject();
    void savePrefs();

    // ---- klasor / dosya ----
    bool makeFolder(const std::string& rel);
    bool createFile(const std::string& rel, const std::string& content = "");
    bool writeTextFile(const std::string& rel, const std::string& content);
    bool readTextFile(const std::string& rel, std::string& out);
    bool importFile(const std::string& srcDiskPath, std::string* outRel = nullptr, std::string* outInfo = nullptr);
    bool deletePathRel(const std::string& rel);
    bool renamePathRel(const std::string& rel, const std::string& newName);
    void listTree(std::vector<std::string>& out);      // rel: "dir/" ile dizin
    std::string absOf(const std::string& rel) const { return pathJoin(proj.dir, rel); }

    // ---- olusturucular ----
    bool newScript(const std::string& name, const std::string& lang, std::string* outRel = nullptr);
    bool newScene(const std::string& name, const std::string& dim, std::string* outRel = nullptr);
    bool newSoundPlaceholder(const std::string& name);
    bool newDialog(const std::string& name, std::string* outRel = nullptr);   // metin dosyasi diyalog

    // ---- derleme + teshis ----
    bool checkScripts(std::vector<Diag>& diags, std::string& summary);
    bool buildGame(std::string& outDir, std::string& log);

    // ---- paketleme ----
    bool packagePnP(const std::string& outPath, std::string& log);          // .zip (Plug & Play)
    bool packageSteam(const std::string& outDir, std::string& log);
    bool packageEpic(const std::string& outDir, std::string& log);
    bool packageGOG(const std::string& outDir, std::string& log);
    bool packageMSStore(const std::string& outDir, std::string& log);
    bool packageDataLib(std::string& outPath, std::string& log);            // oyun kaynaklari .dll/.so

    std::string lastLog;

private:
    std::string mingwPath() const { return which("x86_64-w64-mingw32-g++"); }
    bool ensureBuild(std::string& outDir, std::string& log);  // buildGame cagirir (cache)
    std::string builtDir_;
};

// ScriptHost yardimci: data kutuphanesi cozumu
// (GameWorld'e ek ozellik: data resolver)
void setWorldDataResolver(GameWorld& w, const std::string& dataLibPath);

} // namespace ck
