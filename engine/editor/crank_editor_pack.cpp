// ============================================================
//  CRANK ENGINE - Editor paketleme (2): PnP, Steam, Epic, GOG,
//  MS Store, oyun kaynaklari .dll/.so paketi
// ============================================================
#include "crank_editor.h"

namespace ck {

static bool copyDirTree(const std::string& src, const std::string& dst) {
    if (!dirExists(src)) return false;
    makeDirs(dst);
    std::vector<std::string> ls;
    listDir(src, ls, false);
    for (auto& n : ls) {
        std::string s = pathJoin(src, n), d = pathJoin(dst, n);
        if (dirExists(s)) copyDirTree(s, d);
        else copyFileAs(s, d); }
    return true; }

// derleme klasorunu hazirla (gerekirse)
bool Editor::ensureBuild(std::string& outDir, std::string& log) {
    if (dirExists(builtDir_) && fileExists(pathJoin(builtDir_, "game.json"))) {
        outDir = builtDir_; return true; }
    return buildGame(outDir, log); }

// ---------------- PnP zip ----------------
bool Editor::packagePnP(const std::string& outPath, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string safe;
    for (char c : proj.name) safe += isalnum((unsigned char)c) || c == '_' ? c : '_';
    ZipWriter z;
    z.open(outPath);
    // oyun klasoru (acik dosyalar — motor icine sikistirilmaz, zip paket teslim seklidir)
    std::function<void(const std::string&, const std::string&)> walk = [&](const std::string& absDir, const std::string& zDir) {
        std::vector<std::string> ls;
        listDir(absDir, ls, false);
        for (auto& n : ls) {
            std::string full = pathJoin(absDir, n);
            std::string zp = zDir.empty() ? n : zDir + "/" + n;
            if (dirExists(full)) walk(full, zp);
            else z.addFileDisk("oyun/" + zp, full); } };
    walk(bd, "");
    // runtime (Plug & Play calistirici)
    std::string runBin = pathJoin(env.binDir, "crank_run");
    if (fileExists(runBin)) z.addFileDisk("bin/crank_run", runBin);
    // calistirma betikleri
    std::string sh =
        "#!/bin/sh\n# " + proj.name + " - Crank Engine PnP\n"
        "cd \"$(dirname \"$0\")\"\n"
        "exec ./bin/crank_run \"oyun\"\n";
    z.addFile("calistir.sh", sh.data(), sh.size());
    std::string bat =
        "@echo off\r\nrem " + proj.name + " - Crank Engine PnP\r\n"
        "cd /d \"%~dp0\"\r\nbin\\crank_run.exe \"oyun\"\r\n";
    z.addFile("calistir.bat", bat.data(), bat.size());
    std::string readme =
        "# " + proj.name + " (Plug & Play)\n\n"
        "Linux:   calistir.sh\n"
        "Windows: calistir.bat\n\n"
        "Kontroller: W A S D hareket, Fare bakis, Bosluk ziplama, E etkilesim\n"
        "Bu paket Crank Engine tarafindan olusturuldu.\n";
    z.addFile("OKU.md", readme.data(), readme.size());
    if (!z.finish()) { log += "PnP zip hatasi: " + z.lastError + "\n"; lastLog = log; return false; }
    log += fmt("PnP paketi: %s\n", outPath.c_str());
    lastLog = log;
    return true; }

// ---------------- Steam (steamcmd app/depot vdf) ----------------
bool Editor::packageSteam(const std::string& outDir, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string sd = pathJoin(outDir, "steam");
    makeDirs(sd);
    std::string safe;
    for (char c : proj.name) safe += isalnum((unsigned char)c) || c == '_' ? c : '_';
    std::string appid = std::string("480");  // steamcmd test appid; kendi appid'nizle degistirin
    std::string vdf = fmt(
        "\"appbuild\"\n{\n"
        "  \"appid\" \"%s\"\n"
        "  \"desc\" \"%s Crank Engine derlemesi\"\n"
        "  \"buildoutput\" \"..\\\\output\\\\\"\n"
        "  \"contentroot\" \"..\\\\content\\\\\"\n"
        "  \"setlive\" \"\"\n"
        "  \"depots\"\n"
        "  {\n"
        "    \"%s1\"\n"
        "    {\n"
        "      \"FileMapping\" \"..\\\\content\\\\**\\\\*.*\"\n"
        "      \"FileExclusion\" \"*.pdb\"\n"
        "    }\n"
        "  }\n}\n", appid.c_str(), proj.name.c_str(), appid.c_str());
    writeFileText(pathJoin(sd, fmt("app_build_%s.vdf", appid.c_str())), vdf);
    // icerigi kopyala
    std::string content = pathJoin(sd, "content");
    copyDirTree(bd, pathJoin(content, "oyun"));
    std::string runBin = pathJoin(env.binDir, "crank_run");
    if (fileExists(runBin)) copyFileAs(runBin, pathJoin(pathJoin(content, "bin"), "crank_run"));
    std::string info =
        fmt("Steam paketi hazir: %s\n\n"
            "Yukleme (steamcmd kurulu olmali):\n"
            "  steamcmd +login <kullanici> +run_app_build_http ../steam/app_build_%s.vdf +quit\n\n"
            "app_build vdf icindeki \"appid\" (su an %s - steamcmd test id) sizin\n"
            "Steamworks app id'nizle degistirilmeli.\n", sd.c_str(), appid.c_str(), appid.c_str());
    writeFileText(pathJoin(sd, "OKU.txt"), info);
    log += info + "\n";
    lastLog = log;
    return true; }

// ---------------- Epic Games Store ----------------
bool Editor::packageEpic(const std::string& outDir, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string ed = pathJoin(outDir, "epic");
    makeDirs(ed);
    copyDirTree(bd, pathJoin(pathJoin(ed, "Build"), "Oyun"));
    std::string runBin = pathJoin(env.binDir, "crank_run");
    if (fileExists(runBin)) copyFileAs(runBin, pathJoin(pathJoin(pathJoin(ed, "Build"), "bin"), "crank_run"));
    JVal m = JVal::object();
    m.set("FormatVersion", JVal(1.0));
    m.set("AppIdentifier", JVal(fmt("crank.%s", stemOf(proj.name).c_str())));
    m.set("BuildVersion", JVal("1.0.0"));
    m.set("BuildTarget", JVal(proj.platform == "windows" ? "Windows" : "Linux"));
    m.set("EngineAssociation", JVal("CrankEngine 1.0"));
    m.set("LaunchExecutable", JVal("bin/crank_run"));
    m.set("LaunchParameters", JVal("oyun"));
    writeFileText(pathJoin(ed, fmt("%s.manifest", stemOf(proj.name).c_str())), jsonDump(m, true));
    std::string ini =
        fmt("[BuildConfiguration]\nAppIdentifier=crank.%s\nBuildVersion=1.0.0\n"
            "EngineAssoc=CrankEngine 1.0\nBuildTarget=%s\n",
            stemOf(proj.name).c_str(), proj.platform.c_str());
    writeFileText(pathJoin(ed, "BuildConfig.ini"), ini);
    std::string info =
        fmt("Epic paketi hazir: %s\n\nEpic Games Developer Portal'da bir Build yukleyin:\n"
            "  epicassettool (ProfileB) veya Device yukleyicisi ile 'Build/' klasorunu gonderin.\n"
            "Manifest: %s.manifest\n", ed.c_str(), stemOf(proj.name).c_str());
    writeFileText(pathJoin(ed, "OKU.txt"), info);
    log += info + "\n";
    lastLog = log;
    return true; }

// ---------------- GOG ----------------
bool Editor::packageGOG(const std::string& outDir, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string gd = pathJoin(outDir, "gog");
    makeDirs(gd);
    copyDirTree(bd, pathJoin(gd, "Oyun"));
    std::string runBin = pathJoin(env.binDir, "crank_run");
    if (fileExists(runBin)) copyFileAs(runBin, pathJoin(pathJoin(pathJoin(gd, "Oyun"), "bin"), "crank_run"));
    JVal g = JVal::object();
    g.set("buildId", JVal(fmt("crank-%s-1", stemOf(proj.name).c_str())));
    g.set("clientId", JVal(fmt("%s_crank", stemOf(proj.name).c_str())));
    g.set("gameId", JVal("1436592"));
    g.set("language", JVal("Turkish"));
    g.set("name", JVal(proj.name));
    JVal ver = JVal::object();
    ver.set("name", JVal("1.0"));
    ver.set("date", JVal("2026-12-05"));
    g.set("version", ver);
    JVal os = JVal::object();
    os.set("windows", JVal(proj.platform != "linux"));
    os.set("linux", JVal(proj.platform != "windows"));
    g.set("os", os);
    writeFileText(pathJoin(gd, fmt("goggame-%s.json", stemOf(proj.name).c_str())), jsonDump(g, true));
    std::string info =
        fmt("GOG paketi hazir: %s\n\nGOG Galaxy ulasimi icin 'goggame-*.json' + oyun klasoru\n"
            "GOG Partner Site'a (mountain terminali) yuklenir; miR Installer ile sarilir.\n",
            gd.c_str());
    writeFileText(pathJoin(gd, "OKU.txt"), info);
    log += info + "\n";
    lastLog = log;
    return true; }

// ---------------- Microsoft Store (MSIX) ----------------
bool Editor::packageMSStore(const std::string& outDir, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string md = pathJoin(outDir, "msstore");
    makeDirs(md);
    makeDirs(pathJoin(pathJoin(md, "package"), "Assets"));
    copyDirTree(bd, pathJoin(pathJoin(md, "package"), "Oyun"));
    std::string runBin = pathJoin(env.binDir, "crank_run");
    if (fileExists(runBin)) copyFileAs(runBin, pathJoin(pathJoin(pathJoin(md, "package"), "bin"), "crank_run.exe"));
    std::string manifest = fmt(
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
        "<Package xmlns=\"http://schemas.microsoft.com/appx/manifest/foundation/windows10\"\n"
        "         xmlns:uap=\"http://schemas.microsoft.com/appx/manifest/uap/windows10\">\n"
        "  <Identity Name=\"CrankEngine.%s\" Publisher=\"CN=CrankEngine\" Version=\"1.0.0.0\" />\n"
        "  <Properties>\n"
        "    <DisplayName>%s</DisplayName>\n"
        "    <PublisherDisplayName>Crank Engine Developer</PublisherDisplayName>\n"
        "    <Logo>Assets\\Logo.png</Logo>\n"
        "  </Properties>\n"
        "  <Dependencies>\n"
        "    <TargetDeviceFamily Name=\"Windows.Desktop\" MinVersion=\"10.0.17763.0\" MaxVersionTested=\"10.0.22621.0\" />\n"
        "  </Dependencies>\n"
        "  <Resources>\n    <Resource Language=\"tr-tr\" />\n  </Resources>\n"
        "  <Applications>\n"
        "    <Application Id=\"Oyun\" Executable=\"bin\\crank_run.exe\" EntryPoint=\"Windows.FullTrustApplication\">\n"
        "      <uap:VisualElements DisplayName=\"%s\" Description=\"Crank Engine oyunu\"\n"
        "        BackgroundColor=\"#3E4637\" Square150x150Logo=\"Assets\\Logo.png\"\n"
        "        Square44x44Logo=\"Assets\\Logo.png\" />\n"
        "    </Application>\n"
        "  </Applications>\n"
        "</Package>\n", stemOf(proj.name).c_str(), proj.name.c_str(), proj.name.c_str());
    writeFileText(pathJoin(pathJoin(md, "package"), "AppxManifest.xml"), manifest);
    std::string packCmd =
        "rem Windows SDK kurulu Windows makinede:\r\n"
        "makeappx pack /h SHA256 /d package /p " + proj.name + ".msix\r\n"
        "signtool sign /fd SHA256 /a /f <sertifika>.pfx " + proj.name + ".msix\r\n";
    writeFileText(pathJoin(md, "paketi_olustur.bat"), packCmd);
    std::string info =
        fmt("MS Store paketi hazir: %s\n\nWindows'ta 'paketi_olustur.bat' (makeappx + signtool)\n"
            "veya Microsoft Visual Studio Packaging projesi ile MSIX uretip\n"
            "Partner Center'a yukleyin.\n", md.c_str());
    writeFileText(pathJoin(md, "OKU.txt"), info);
    log += info + "\n";
    lastLog = log;
    return true; }

// ---------------- oyun kaynaklari .dll / .so ----------------
// tum varliklar tek C dosyasina gomer; Windows'ta .dll, Linux'ta .so olur.
bool Editor::packageDataLib(std::string& outPath, std::string& log) {
    std::string bd;
    if (!ensureBuild(bd, log)) return false;
    std::string safe;
    for (char c : proj.name) safe += isalnum((unsigned char)c) || c == '_' ? c : '_';
    // varliklari topla
    std::vector<std::pair<std::string, std::vector<u8>>> files;
    std::function<void(const std::string&, const std::string&)> walk = [&](const std::string& absDir, const std::string& relDir) {
        std::vector<std::string> ls;
        listDir(absDir, ls, false);
        for (auto& n : ls) {
            std::string full = pathJoin(absDir, n);
            std::string rel = relDir.empty() ? n : relDir + "/" + n;
            if (dirExists(full)) walk(full, rel);
            else { std::vector<u8> d; if (readFile(full, d)) files.emplace_back(rel, std::move(d)); } } };
    walk(pathJoin(bd, "assets"), "");
    if (files.empty()) { lastLog = "paketlenecek varlik yok"; return false; }
    std::string c;
    c += "// CRANK oyun kaynak paketi (otomatik uretildi)\n";
    c += "// Linux: .so   Windows: .dll   (calisma aninda dlopen ile okunur)\n";
    c += "#include <stddef.h>\n\n";
    c += "typedef struct { const char* name; const unsigned char* data; unsigned len; } CkDataEntry;\n";
    std::vector<std::string> idents;
    for (size_t i = 0; i < files.size(); ++i) {
        std::string ident = fmt("ckdata_%zu", i);
        std::string name = files[i].first;
        for (auto& ch : name) if (!isalnum((unsigned char)ch) && ch != '/' && ch != '.' && ch != '_' && ch != '-') ch = '_';
        c += fmt("static const unsigned char %s[%zu] = {", ident.c_str(), files[i].second.size());
        for (size_t j = 0; j < files[i].second.size(); ++j) {
            if (j % 20 == 0) c += "\n  ";
            c += fmt("%u,", (unsigned)files[i].second[j]); }
        c += "\n};\n";
        idents.push_back(ident + "\x01" + name); }
    c += "\nstatic const CkDataEntry ckdata_table[] = {\n";
    for (auto& e : idents) {
        size_t sp = e.find('\x01');
        c += fmt("  { \"%s\", %s, sizeof(%s) },\n", e.substr(sp + 1).c_str(), e.substr(0, sp).c_str(), e.substr(0, sp).c_str()); }
    c += "};\nextern \"C\" const CkDataEntry* ckdata_entries(void) { return ckdata_table; }\n";
    c += "extern \"C\" const int ckdata_count = " + fmt("%zu", files.size()) + ";\n";
    std::string cPath = pathJoin(bd, fmt("%s_data.c", safe.c_str()));
    writeFileText(cPath, c);
    log += fmt("%zu varlik C kaynagina gomuldu (%.1f KB)\n", files.size(), c.size() / 1024.0);
    bool okAny = false;
    // Linux .so
    if (proj.platform == "linux" || proj.platform == "both") {
        std::string so = pathJoin(bd, fmt("%s_data.so", safe.c_str()));
        std::string cmd = fmt("g++ -std=c++17 -O2 -shared -fPIC \"%s\" -o \"%s\" 2>&1", cPath.c_str(), so.c_str());
        std::string o; int rc = runCapture(cmd, o);
        if (rc == 0) { log += fmt("Linux kaynak paketi: %s\n", so.c_str()); outPath = so; okAny = true; }
        else log += "so derlemesi basarisiz: " + o + "\n"; }
    // Windows .dll
    if (proj.platform == "windows" || proj.platform == "both") {
        std::string mp = mingwPath();
        if (mp.empty()) {
            log += "not: mingw-w64 yok; .dll icin Windows'ta MSVC ile derleyin:\n"
                   "  cl /LD /O2 /EHsc oyun_data.c /Fe:oyun_data.dll\n";
        } else {
            std::string dll = pathJoin(bd, fmt("%s_data.dll", safe.c_str()));
            std::string cmd = fmt("\"%s\" -std=c++17 -O2 -shared \"%s\" -o \"%s\" 2>&1", mp.c_str(), cPath.c_str(), dll.c_str());
            std::string o; int rc = runCapture(cmd, o);
            if (rc == 0) { log += fmt("Windows kaynak paketi: %s\n", dll.c_str()); outPath = dll; okAny = true; }
            else log += "dll derlemesi basarisiz: " + o + "\n"; } }
    lastLog = log;
    return okAny; }

} // namespace ck

// ---- oyun kaynak paketi (.dll/.so) cozumleyici ----
#include <dlfcn.h>
namespace ck {
void setWorldDataResolver(GameWorld& w, const std::string& dataLibPath) {
    static Lib dl;
    static std::map<std::string, std::vector<u8>>* cache = new std::map<std::string, std::vector<u8>>();
    if (!fileExists(dataLibPath)) { logWarn(fmt("kaynak paketi yok: %s", dataLibPath.c_str())); return; }
    if (!dl.h) {
        dl.h = dlopen(dataLibPath.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!dl.h) { logWarn(fmt("kaynak paketi acilamadi: %s", dlerror())); return; } }
    typedef const void* (*PFN_entries)();
    typedef const int* PFN_count;
    PFN_entries entries = (PFN_entries)libSym(dl, "ckdata_entries");
    PFN_count count = (PFN_count)libSym(dl, "ckdata_count");
    if (!entries || !count) { logWarn("kaynak paketi sembolleri yok (ckdata_entries/ckdata_count)"); return; }
    struct CkDataEntry { const char* name; const unsigned char* data; unsigned len; };
    const CkDataEntry* table = (const CkDataEntry*)entries();
    int n = *count;
    w.dataResolver = [table, n](const std::string& name, std::vector<u8>& out) -> bool {
        auto it = cache->find(name);
        if (it != cache->end()) { out = it->second; return true; }
        for (int i = 0; i < n; ++i) {
            if (name == table[i].name) {
                out.assign(table[i].data, table[i].data + table[i].len);
                (*cache)[name] = out;
                return true; } }
        return false; };
    logOk(fmt("kaynak paketi baglandi: %s (%d varlik)", fileNameOf(dataLibPath).c_str(), n)); }
} // namespace ck
