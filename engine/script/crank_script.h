// ============================================================
//  CRANK ENGINE - Betik sistemi (libcrank_script.so)
//  Profesyonel mod:
//   1) Python betikleri: ayri python3 suresi + JSON satir koprusu
//   2) C++ modulleri: g++ ile derlenen .so, dlopen ile yuklenir
// ============================================================
#pragma once
#include "crank_core.h"
#include "crank_world.h"

namespace ck {

class ScriptHost {
public:
    ScriptHost(GameWorld* world) : w_(world) {}
    ~ScriptHost() { stop(); }

    // python betigi baslat (alt surec)
    bool startPython(const std::string& scriptPath, const std::string& pyLibDir);
    // derlenmis C++ modulu yukle
    bool loadCppModule(const std::string& soPath);
    // her cerceve: olaylari gonder, komutlari isle
    void pump(double dt);
    void fireEvent(const std::string& name, const JVal& data = JVal());
    void stop();
    bool pythonActive() const { return pyActive_; }
    bool cppActive() const { return cppActive_; }
    std::string scriptPath;
    std::string lastError;

private:
    void handleCommand(const std::string& line);
    GameWorld* w_;
    Proc py_;
    Lib cppLib_;
    bool pyActive_ = false, cppActive_ = false;
    std::vector<std::string> eventQueue_;
    // C++ modul sembolleri
    int  (*m_start_)(const void*) = nullptr;
    void (*m_update_)(double) = nullptr;
    void (*m_event_)(const char*) = nullptr;
    void (*m_stop_)() = nullptr;
    int nextReq_ = 1;
};

} // namespace ck
