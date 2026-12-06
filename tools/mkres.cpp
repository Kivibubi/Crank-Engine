// ============================================================
//  CRANK ENGINE - mkres (derleme araci)
//  engine_res/ altindaki simgeleri, sesleri ve pisirilmis
//  fontlari C kaynak dosyasina gomer -> libcrank_res.so
//  Kullanim: mkres <engine_res_dizini> <cikti .c>
// ============================================================
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

#include "../../engine/sys/crank_core.h"

using namespace ck;

static std::string cIdent(std::string s) {
    for (auto& c : s) {
        if (!isalnum((unsigned char)c)) c = '_'; }
    if (!s.empty() && isdigit((unsigned char)s[0])) s = "r_" + s;
    return s; }

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "kullanim: mkres <engine_res> <cikti.c>\n"); return 1; }
    std::string root = argv[1];
    std::string outPath = argv[2];
    // tum dosyalari topla
    std::vector<std::string> files;
    std::function<void(const std::string&)> walk = [&](const std::string& dir) {
        std::vector<std::string> ls;
        listDir(dir, ls, false);
        for (auto& n : ls) {
            std::string full = pathJoin(dir, n);
            if (dirExists(full)) walk(full);
            else files.push_back(full); } };
    walk(root);
    std::sort(files.begin(), files.end());
    std::string out;
    out += "// CRANK ENGINE - otomatik uretilmis kaynak verisi (mkres)\n";
    out += "// Kaynaklar: kullanici simgeleri + UI sesleri + pisirilmis fontlar\n";
    out += "// .so icinde gomulu olarak tasinir (motordan ayri, oyundan bagimsiz)\n";
    std::vector<std::pair<std::string, std::string>> entries; // (key, ident)
    int idx = 0;
    for (auto& f : files) {
        std::vector<u8> data;
        if (!readFile(f, data)) continue;
        std::string key = f.substr(root.size());
        while (!key.empty() && (key[0] == '/' || key[0] == '\\')) key = key.substr(1);
        std::string ident = "ckres_" + cIdent(key);
        out += "static const unsigned char " + ident + "[" + fmt("%zu", data.size()) + "] = {";
        for (size_t i = 0; i < data.size(); ++i) {
            if (i % 20 == 0) out += "\n  ";
            out += fmt("%u,", (unsigned)data[i]); }
        out += "\n};\n";
        entries.emplace_back(key, ident);
        ++idx; }
    out += "\nextern \"C\" {\n";
    out += "struct CkResEntry { const char* name; const unsigned char* data; unsigned len; };\n";
    out += "CkResEntry ckres_table[] = {\n";
    for (auto& e : entries) {
        out += "  { \"" + e.first + "\", " + e.second + ", sizeof(" + e.second + ") },\n"; }
    out += "};\nint ckres_count = " + fmt("%d", (int)entries.size()) + ";\n}\n";
    if (!writeFileText(outPath, out)) { fprintf(stderr, "yazilamadi: %s\n", outPath.c_str()); return 1; }
    printf("mkres: %d kaynak gomuldu -> %s (%.1f KB)\n", (int)entries.size(), outPath.c_str(), out.size() / 1024.0);
    return 0; }
