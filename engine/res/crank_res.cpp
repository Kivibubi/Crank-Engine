// ============================================================
//  CRANK ENGINE - gomulu kaynaklar uygulama
// ============================================================
#include "crank_res.h"

namespace ck {

// mkres tarafindan uretilen tablo (ayri .c dosyasindan)
extern "C" {
struct CkResEntry { const char* name; const unsigned char* data; unsigned len; };
extern CkResEntry ckres_table[];
extern int ckres_count;
}

int resCount() { return ckres_count; }
ResItem resAt(int i) {
    ResItem it;
    if (i >= 0 && i < ckres_count) {
        it.name = ckres_table[i].name;
        it.data = ckres_table[i].data;
        it.len = ckres_table[i].len; }
    return it; }
bool resFind(const std::string& name, ResItem& out) {
    for (int i = 0; i < ckres_count; ++i) {
        if (name == ckres_table[i].name) {
            out.name = name;
            out.data = ckres_table[i].data;
            out.len = ckres_table[i].len;
            return true; } }
    return false; }
std::vector<std::string> resNames(const std::string& prefixFilter) {
    std::vector<std::string> out;
    for (int i = 0; i < ckres_count; ++i) {
        std::string n = ckres_table[i].name;
        if (prefixFilter.empty() || startsWith(n, prefixFilter)) out.push_back(n); }
    return out; }
std::vector<std::string> resIconNames() { return resNames("icons/"); }
std::vector<std::string> resSoundNames() {
    auto v = resNames("audio/");
    std::vector<std::string> out;
    for (auto& s : v) if (endsWith(lower(s), ".wav") || endsWith(lower(s), ".mp3") || endsWith(lower(s), ".ogg")) out.push_back(s);
    return out; }
std::vector<std::string> resFontNames() {
    auto v = resNames("fonts/");
    std::vector<std::string> out;
    for (auto& s : v) if (endsWith(lower(s), ".png")) out.push_back(s);
    return out; }
std::string resIconShort(const std::string& name) {
    // icons/ui/add.png -> ui/add ; icons/logos/x.png -> logos/x
    if (startsWith(name, "icons/")) return name.substr(6);
    return name; }
const char* resVersion() { return "1.0"; }

} // namespace ck
