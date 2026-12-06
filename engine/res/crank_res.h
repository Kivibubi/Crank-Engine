// ============================================================
//  CRANK ENGINE - gomulu kaynaklar (libcrank_res.so)
//  Simgeler, UI klik sesleri ve fontlar .so icinde tasinir.
// ============================================================
#pragma once
#include "crank_core.h"

namespace ck {

struct ResItem {
    std::string name;    // orn. "icons/ui/add.png"
    const u8* data = nullptr;
    size_t len = 0;
};

// genel erisim
int resCount();
ResItem resAt(int i);
bool resFind(const std::string& name, ResItem& out);   // tam yol (engine_res alti)
std::vector<std::string> resNames(const std::string& prefixFilter = "");

// yardimcilar
std::vector<std::string> resIconNames();        // "icons/..."
std::vector<std::string> resSoundNames();       // "audio/..." (wav)
std::vector<std::string> resFontNames();        // "fonts/*.png"

// icon adindan kisa ad (orn. "icons/ui/add.png" -> "ui/add")
std::string resIconShort(const std::string& name);

// libcrank_res surumu
const char* resVersion();

} // namespace ck
