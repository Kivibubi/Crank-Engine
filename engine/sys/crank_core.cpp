// CRANK ENGINE - cekirdek uygulama
#include "crank_core.h"
#include <map>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <pthread.h>
#include <ctime>
#include <cstdarg>
#include <algorithm>
#include <sys/wait.h>
#include <poll.h>
#include <errno.h>

#ifndef _WIN32
#define CK_PLATFORM_LINUX 1
#endif

namespace ck {

// ================= string =================
std::string lower(const std::string& s) { std::string r = s; for (auto& c : r) c = (char)tolower((unsigned char)c); return r; }
std::string upper(const std::string& s) { std::string r = s; for (auto& c : r) c = (char)toupper((unsigned char)c); return r; }
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1); }
std::string trimc(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1); }
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (c == sep) { out.push_back(cur); cur.clear(); } else cur += c; }
    out.push_back(cur); return out; }
std::vector<std::string> splitWS(const std::string& s) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (isspace((unsigned char)c)) { if (!cur.empty()) { out.push_back(cur); cur.clear(); } } else cur += c; }
    if (!cur.empty()) out.push_back(cur); return out; }
std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string r; for (size_t i = 0; i < v.size(); ++i) { if (i) r += sep; r += v[i]; } return r; }
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s; size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) { s.replace(pos, from.size(), to); pos += to.size(); }
    return s; }
bool startsWith(const std::string& s, const std::string& p) { return s.size() >= p.size() && 0 == memcmp(s.data(), p.data(), p.size()); }
bool endsWith(const std::string& s, const std::string& p) { return s.size() >= p.size() && 0 == memcmp(s.data() + s.size() - p.size(), p.data(), p.size()); }
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string fmt(const char* f, ...) {
    char buf[4096]; va_list ap; va_start(ap, f); vsnprintf(buf, sizeof(buf), f, ap); va_end(ap);
    return std::string(buf); }
long toLong(const std::string& s, long def) { char* e = nullptr; long v = strtol(s.c_str(), &e, 10); return e && *e == 0 && e != s.c_str() ? v : def; }
double toDouble(const std::string& s, double def) { char* e = nullptr; double v = strtod(s.c_str(), &e); return e && *e == 0 && e != s.c_str() ? v : def; }
std::string fromDouble(double v, int prec) {
    char b[64]; snprintf(b, sizeof(b), "%.*f", prec, v);
    std::string s(b); // sondaki sifirlari kisalt
    size_t dot = s.find('.'); if (dot != std::string::npos) {
        size_t last = s.find_last_not_of("0");
        if (last == dot) last = dot - 1; s = s.substr(0, last + 1); }
    return s; }

// ================= dosya sistemi =================
bool fileExists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode); }
bool dirExists(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode); }
bool makeDirs(const std::string& p) {
    if (p.empty() || dirExists(p)) return true;
    std::string cur; auto parts = split(p, '/');
    if (p[0] == '/') cur = "/";
    for (auto& s : parts) { if (s.empty()) continue; cur = pathJoin(cur, s);
        if (!dirExists(cur)) { if (mkdir(cur.c_str(), 0755) != 0 && errno != EEXIST) return false; } }
    return dirExists(p); }
std::string pathJoin(const std::string& a, const std::string& b) {
    if (a.empty()) return b; if (b.empty()) return a;
    if (b[0] == '/') return b;
    if (a[a.size()-1] == '/') return a + b; return a + "/" + b; }
std::string pathNorm(const std::string& p) {
    auto parts = split(p, '/'); std::vector<std::string> st;
    bool abs = !p.empty() && p[0] == '/';
    for (auto& s : parts) { if (s.empty() || s == ".") continue;
        if (s == "..") { if (!st.empty() && st.back() != "..") st.pop_back(); else if (!abs) st.push_back(".."); }
        else st.push_back(s); }
    std::string r = join(st, "/");
    if (abs) r = "/" + r; if (r.empty()) r = "."; return r; }
std::string pathAbs(const std::string& p) {
    if (!p.empty() && p[0] == '/') return pathNorm(p);
    return pathNorm(pathJoin(cwd(), p)); }
std::string fileNameOf(const std::string& p) {
    size_t i = p.find_last_of('/'); return i == std::string::npos ? p : p.substr(i + 1); }
std::string dirNameOf(const std::string& p) {
    size_t i = p.find_last_of('/');
    if (i == std::string::npos) return "."; if (i == 0) return "/";
    return p.substr(0, i); }
std::string extOf(const std::string& p) {
    std::string f = fileNameOf(p); size_t i = f.find_last_of('.');
    if (i == std::string::npos || i == 0) return ""; return lower(f.substr(i + 1)); }
std::string stemOf(const std::string& p) {
    std::string f = fileNameOf(p); size_t i = f.find_last_of('.');
    if (i == std::string::npos || i == 0) return f; return f.substr(0, i); }
bool readFile(const std::string& p, std::vector<u8>& out) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    out.resize((size_t)(n > 0 ? n : 0));
    size_t rd = n > 0 ? fread(out.data(), 1, (size_t)n, f) : 0; fclose(f);
    return rd == (size_t)(n > 0 ? n : 0); }
bool readFileText(const std::string& p, std::string& out) {
    std::vector<u8> b; if (!readFile(p, b)) return false; out.assign(b.begin(), b.end()); return true; }
bool writeFile(const std::string& p, const void* data, size_t n) {
    FILE* f = fopen(p.c_str(), "wb"); if (!f) return false;
    bool ok = n == 0 || fwrite(data, 1, n, f) == n; fclose(f); return ok; }
bool writeFileText(const std::string& p, const std::string& s) { return writeFile(p, s.data(), s.size()); }
bool copyFileAs(const std::string& src, const std::string& dst) {
    std::vector<u8> b; if (!readFile(src, b)) return false; return writeFile(dst, b.data(), b.size()); }
bool copyFileTo(const std::string& src, const std::string& dstDir) {
    return copyFileAs(src, pathJoin(dstDir, fileNameOf(src))); }
bool removePath(const std::string& p) {
    if (fileExists(p)) return unlink(p.c_str()) == 0;
    if (dirExists(p)) { std::vector<std::string> ls; listDir(p, ls, false);
        for (auto& s : ls) removePath(pathJoin(p, s)); return rmdir(p.c_str()) == 0; }
    return false; }
bool listDir(const std::string& p, std::vector<std::string>& out, bool dirsOnly) {
    DIR* d = opendir(p.c_str()); if (!d) return false;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        std::string full = pathJoin(p, e->d_name);
        bool isDir = dirExists(full);
        if (dirsOnly && !isDir) continue;
        out.push_back(e->d_name); }
    closedir(d);
    std::sort(out.begin(), out.end()); return true; }
std::string homeDir() { const char* h = getenv("HOME"); return h ? h : "/tmp"; }
std::string cwd() { char b[4096]; return getcwd(b, sizeof(b)) ? std::string(b) : std::string("."); }
bool isWritable(const std::string& p) { return access(p.c_str(), W_OK) == 0; }
std::string which(const std::string& exe) {
    const char* path = getenv("PATH"); if (!path) return "";
    for (auto& d : split(path, ':')) {
        if (d.empty()) continue;
        std::string cand = pathJoin(d, exe);
        if (access(cand.c_str(), X_OK) == 0) return cand; }
    return ""; }

// ================= log =================
static LogSink g_sink;
static FILE* g_logf = nullptr;
static bool g_colors = false;
static const char* g_levelName[5] = { "BILGI", "TAMAM", "UYARI", "HATA", "DEV" };
void logSetSink(LogSink s) { g_sink = s; }
void logSetFile(const std::string& path) { if (g_logf) fclose(g_logf); g_logf = fopen(path.c_str(), "ab"); }
void logSetColors(bool on) { g_colors = on; }
void logMsg(int level, const std::string& line) {
    const char* lv = (level >= 0 && level <= 4) ? g_levelName[level] : "?";
    char ts[32]; time_t t = time(nullptr); struct tm* tm = localtime(&t);
    strftime(ts, sizeof(ts), "%H:%M:%S", tm);
    std::string full = fmt("[%s][%s] %s", ts, lv, line.c_str());
    if (g_sink) g_sink(level, full);
    else {
        const char* col = g_colors ? (level == CK_LOG_ERR ? "\033[31m" : level == CK_LOG_WARN ? "\033[33m" :
                                     level == CK_LOG_OK ? "\033[32m" : level == CK_LOG_DEV ? "\033[90m" : "\033[36m") : "";
        const char* rst = g_colors ? "\033[0m" : "";
        fprintf(stdout, "%s%s%s\n", col, full.c_str(), rst); fflush(stdout); }
    if (g_logf) { fprintf(g_logf, "%s\n", full.c_str()); fflush(g_logf); } }
void logInfo(const std::string& s) { logMsg(CK_LOG_INFO, s); }
void logOk(const std::string& s)    { logMsg(CK_LOG_OK, s); }
void logWarn(const std::string& s)  { logMsg(CK_LOG_WARN, s); }
void logErr(const std::string& s)   { logMsg(CK_LOG_ERR, s); }
void logDev(const std::string& s)   { static bool dev = getenv("CRANK_DEV") != nullptr; if (dev) logMsg(CK_LOG_DEV, s); }

// ================= zaman =================
double nowMs() { struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts); return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6; }
double monoMs() { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6; }
void sleepMs(int ms) { struct timespec ts; ts.tv_sec = ms / 1000; ts.tv_nsec = (long)(ms % 1000) * 1000000L; nanosleep(&ts, nullptr); }

// ================= dinamik kutuphane =================
bool libOpen(Lib& lib, const char* const* sonames, int count, const char* logAs) {
    for (int i = 0; i < count; ++i) {
        void* h = dlopen(sonames[i], RTLD_NOW | RTLD_LOCAL);
        if (h) { lib.h = h; lib.name = sonames[i];
            logDev(fmt("kutuphane yuklendi: %s (%s)", logAs ? logAs : sonames[i], sonames[i])); return true; } }
    logWarn(fmt("kutuphane yuklenemedi: %s (%s)", logAs ? logAs : "", dlerror() ? dlerror() : "bulunamadi"));
    return false; }
void* libSym(Lib& lib, const char* name) {
    if (!lib.h) return nullptr;
    void* s = dlsym(lib.h, name); return s; }
void libClose(Lib& lib) { if (lib.h) { dlclose(lib.h); lib.h = nullptr; } }

// ================= subprocess =================
int runCapture(const std::string& cmd, std::string& out, int timeoutMs) {
    FILE* f = popen((cmd + " 2>&1").c_str(), "r");
    if (!f) return -1;
    out.clear();
    char buf[4096]; size_t n;
    time_t t0 = (time_t)(monoMs() / 1000.0);
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) { out.append(buf, n);
        if ((int)((monoMs() / 1000.0) - t0) * 1000 > timeoutMs) break; }
    int rc = pclose(f);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1; }

struct ProcImpl {
    pid_t pid = -1; int fdIn = -1, fdOut = -1, fdErr = -1;
    std::string outBuf, errBuf;
};
bool Proc::open(const std::string& exe, const std::vector<std::string>& args) {
    close(); impl = new ProcImpl();
    ProcImpl* P = (ProcImpl*)impl;
    int pIn[2], pOut[2], pErr[2];
    if (pipe(pIn) || pipe(pOut) || pipe(pErr)) { close(); return false; }
    pid_t pid = fork();
    if (pid < 0) { close(); return false; }
    if (pid == 0) {
        dup2(pIn[0], 0); dup2(pOut[1], 1); dup2(pErr[1], 2);
        ::close(pIn[0]); ::close(pIn[1]); ::close(pOut[0]); ::close(pOut[1]); ::close(pErr[0]); ::close(pErr[1]);
        std::vector<char*> argv; argv.push_back((char*)exe.c_str());
        for (auto& a : args) argv.push_back((char*)a.c_str());
        argv.push_back(nullptr);
        execvp(exe.c_str(), argv.data());
        _exit(127); }
    ::close(pIn[0]); ::close(pOut[1]); ::close(pErr[1]);
    P->pid = pid; P->fdIn = pIn[1]; P->fdOut = pOut[0]; P->fdErr = pErr[0];
    fcntl(P->fdOut, F_SETFL, O_NONBLOCK); fcntl(P->fdErr, F_SETFL, O_NONBLOCK);
    fcntl(P->fdIn, F_SETFL, O_NONBLOCK);
    return true; }
bool Proc::writeLine(const std::string& line) {
    ProcImpl* P = (ProcImpl*)impl;
    if (!P || P->fdIn < 0) return false;
    std::string s = line + "\n";
    ssize_t w = ::write(P->fdIn, s.data(), s.size());
    return w == (ssize_t)s.size(); }
static bool drainLine(int fd, std::string& acc, std::string& line, int timeoutMs) {
    double t0 = monoMs();
    while (true) {
        size_t nl = acc.find('\n');
        if (nl != std::string::npos) { line = acc.substr(0, nl); acc.erase(0, nl + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back(); return true; }
        if ((monoMs() - t0) > timeoutMs) return false;
        struct pollfd pf { fd, POLLIN, 0 };
        int r = poll(&pf, 1, (int)std::min(50, timeoutMs));
        if (r > 0 && (pf.revents & POLLIN)) {
            char buf[4096]; ssize_t n = ::read(fd, buf, sizeof(buf));
            if (n <= 0) return false; acc.append(buf, (size_t)n); }
        else if (r == 0 && timeoutMs <= 0) return false; } }
bool Proc::readLine(std::string& line, int timeoutMs) {
    ProcImpl* P = (ProcImpl*)impl;
    if (!P) return false; return drainLine(P->fdOut, P->outBuf, line, timeoutMs); }
bool Proc::readErr(std::string& line, int timeoutMs) {
    ProcImpl* P = (ProcImpl*)impl;
    if (!P) return false; return drainLine(P->fdErr, P->errBuf, line, timeoutMs); }
bool Proc::alive() {
    ProcImpl* P = (ProcImpl*)impl;
    if (!P || P->pid < 0) return false;
    int st; pid_t r = waitpid(P->pid, &st, WNOHANG);
    return r == 0; }
void Proc::close() {
    if (impl) {
        ProcImpl* P = (ProcImpl*)impl;
        if (P->fdIn >= 0) ::close(P->fdIn);
        if (P->fdOut >= 0) ::close(P->fdOut);
        if (P->fdErr >= 0) ::close(P->fdErr);
        if (P->pid > 0) { kill(P->pid, SIGTERM); int st; waitpid(P->pid, &st, 2000); }
        delete P; impl = nullptr; } }

// ================= JSON =================
struct JsonParser {
    const char* p; const char* end; std::string err;
    void skipWS() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p; }
    bool fail(const std::string& m) { err = m; return false; }
    bool parseValue(JVal& out) {
        skipWS(); if (p >= end) return fail("beklenmedik son");
        char c = *p;
        if (c == '{') return parseObj(out);
        if (c == '[') return parseArr(out);
        if (c == '"') { out.type = JVal::JStr; return parseStr(out.str); }
        if (c == 't') { if (end - p >= 4 && !strncmp(p, "true", 4)) { out = JVal(true); p += 4; return true; } return fail("gecersiz deger"); }
        if (c == 'f') { if (end - p >= 5 && !strncmp(p, "false", 5)) { out = JVal(false); p += 5; return true; } return fail("gecersiz deger"); }
        if (c == 'n') { if (end - p >= 4 && !strncmp(p, "null", 4)) { out = nullptr; p += 4; return true; } return fail("gecersiz deger"); }
        // sayi
        const char* s = p;
        if (*p == '-') ++p; while (p < end && (isdigit((unsigned char)*p) || *p == '.' || *p == 'e' || *p == 'E' || *p == '+' || *p == '-')) ++p;
        if (p == s) return fail("gecersiz karakter");
        out = JVal(strtod(s, nullptr)); out.type = JVal::JNum; return true; }
    bool parseStr(std::string& out) {
        ++p; // "
        while (p < end) {
            char c = *p;
            if (c == '"') { ++p; return true; }
            if (c == '\\') { ++p; if (p >= end) break;
                char e = *p++;
                switch (e) {
                    case 'n': out += '\n'; break; case 't': out += '\t'; break;
                    case 'r': out += '\r'; break; case '"': out += '"'; break;
                    case '\\': out += '\\'; break; case '/': out += '/'; break;
                    case 'b': out += '\b'; break; case 'f': out += '\f'; break;
                    case 'u': { if (end - p < 4) return fail("kisa \\u");
                        unsigned cp = (unsigned)strtoul(std::string(p, p + 4).c_str(), nullptr, 16); p += 4;
                        // vektor (surrogate) kontrolu
                        if (cp >= 0xD800 && cp <= 0xDBFF && end - p >= 6 && p[0] == '\\' && p[1] == 'u') {
                            unsigned lo = (unsigned)strtoul(std::string(p + 2, p + 6).c_str(), nullptr, 16); p += 6;
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); }
                        // UTF-8 kodla
                        if (cp < 0x80) out += (char)cp;
                        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 63)); }
                        else if (cp < 0x10000) { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
                        else { out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 63)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
                        break; }
                    default: return fail("gecersiz kacis"); }
                continue; }
            out += c; ++p; }
        return fail("kapanmayan dizi"); }
    bool parseObj(JVal& out) {
        out = JVal::object(); ++p; skipWS();
        if (p < end && *p == '}') { ++p; return true; }
        while (p < end) {
            skipWS(); if (p >= end || *p != '"') return fail("nesnede anahtar bekleniyor");
            std::string k; if (!parseStr(k)) return false;
            skipWS(); if (p >= end || *p != ':') return fail("':' bekleniyor"); ++p;
            JVal v; if (!parseValue(v)) return false;
            out.obj.emplace_back(k, std::move(v));
            skipWS();
            if (p < end && *p == ',') { ++p; continue; }
            if (p < end && *p == '}') { ++p; return true; }
            return fail("nesnede ',' veya '}' bekleniyor"); }
        return fail("kapanmayan nesne"); }
    bool parseArr(JVal& out) {
        out = JVal::array(); ++p; skipWS();
        if (p < end && *p == ']') { ++p; return true; }
        while (p < end) {
            JVal v; if (!parseValue(v)) return false;
            out.arr.push_back(std::move(v));
            skipWS();
            if (p < end && *p == ',') { ++p; continue; }
            if (p < end && *p == ']') { ++p; return true; }
            return fail("dizide ',' veya ']' bekleniyor"); }
        return fail("kapanmayan dizi"); }
};
bool jsonParse(const std::string& text, JVal& out, std::string* err) {
    JsonParser ps { text.c_str(), text.c_str() + text.size(), "" };
    bool ok = ps.parseValue(out);
    if (err) *err = ok ? "" : ps.err;
    return ok; }
static void jsonEscape(const std::string& s, std::string& out) {
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break; case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break; case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: if (c < 0x20) out += fmt("\\u%04x", c); else out += (char)c; } } }
static void jsonDumpImpl(const JVal& v, std::string& out, bool pretty, int depth) {
    std::string pad = pretty ? std::string((size_t)depth * 2, ' ') : "";
    std::string pad2 = pretty ? std::string((size_t)(depth + 1) * 2, ' ') : "";
    switch (v.type) {
        case JVal::JNull: out += "null"; break;
        case JVal::JBool: out += v.b ? "true" : "false"; break;
        case JVal::JNum: {
            double d = v.num;
            if (fabs(d - (long long)d) < 1e-9 && fabs(d) < 1e15) out += fmt("%lld", (long long)d);
            else out += fmt("%.6g", d); break; }
        case JVal::JStr: out += '"'; jsonEscape(v.str, out); out += '"'; break;
        case JVal::JArr: {
            out += '[';
            if (pretty) out += '\n';
            for (size_t i = 0; i < v.arr.size(); ++i) {
                if (pretty) out += pad2;
                jsonDumpImpl(v.arr[i], out, pretty, depth + 1);
                if (i + 1 < v.arr.size()) out += ',';
                if (pretty) out += '\n'; }
            if (pretty && !v.arr.empty()) out += pad;
            out += ']'; break; }
        case JVal::JObj: {
            out += '{';
            if (pretty) out += '\n';
            for (size_t i = 0; i < v.obj.size(); ++i) {
                if (pretty) out += pad2;
                out += '"'; jsonEscape(v.obj[i].first, out); out += pretty ? "\": " : "\":";
                jsonDumpImpl(v.obj[i].second, out, pretty, depth + 1);
                if (i + 1 < v.obj.size()) out += ',';
                if (pretty) out += '\n'; }
            if (pretty && !v.obj.empty()) out += pad;
            out += '}'; break; } } }
std::string jsonDump(const JVal& v, bool pretty) { std::string out; jsonDumpImpl(v, out, pretty, 0); return out; }
JVal* JVal::find(const std::string& k) { if (type != JObj) return nullptr;
    for (auto& pr : obj) if (pr.first == k) return &pr.second; return nullptr; }
const JVal* JVal::find(const std::string& k) const { if (type != JObj) return nullptr;
    for (auto& pr : obj) if (pr.first == k) return &pr.second; return nullptr; }
JVal& JVal::set(const std::string& k, const JVal& v) {
    type = JObj;
    for (auto& pr : obj) if (pr.first == k) { pr.second = v; return pr.second; }
    obj.emplace_back(k, v); return obj.back().second; }
std::string JVal::asStr(const std::string& def) const { return type == JStr ? str : (type == JNum ? fmt("%g", num) : (type == JBool ? (b?"true":"false") : def)); }
double JVal::asNum(double def) const { return type == JNum ? num : (type == JStr ? toDouble(str, def) : (type==JBool ? (b?1:0) : def)); }
bool JVal::asBool(bool def) const { return type == JBool ? b : (type == JNum ? num != 0 : (type == JStr ? (str=="true"||str=="1"||str=="evet") : def)); }
std::string JVal::getStr(const std::string& k, const std::string& def) const { const JVal* v = find(k); return v ? v->asStr(def) : def; }
double JVal::getNum(const std::string& k, double def) const { const JVal* v = find(k); return v ? v->asNum(def) : def; }
bool JVal::getBool(const std::string& k, bool def) const { const JVal* v = find(k); return v ? v->asBool(def) : def; }

// ================= INI =================
bool Ini::load(const std::string& path) {
    std::string text; if (!readFileText(path, text)) return false;
    secs.clear(); secs.emplace_back("", std::vector<std::pair<std::string, std::string>>{});
    int cur = 0;
    for (auto& raw : split(text, '\n')) {
        std::string line = trim(raw);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[' && line.back() == ']') {
            std::string name = trim(line.substr(1, line.size() - 2));
            secs.emplace_back(name, std::vector<std::pair<std::string, std::string>>{});
            cur = (int)secs.size() - 1; continue; }
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
        secs[cur].second.emplace_back(k, v); }
    return true; }
bool Ini::save(const std::string& path) const {
    std::string out;
    for (auto& sec : secs) {
        if (!sec.first.empty()) out += fmt("[%s]\n", sec.first.c_str());
        for (auto& kv : sec.second) out += fmt("%s=%s\n", kv.first.c_str(), kv.second.c_str());
        if (!sec.first.empty()) out += "\n"; }
    return writeFileText(path, out); }
std::string Ini::get(const std::string& sec, const std::string& key, const std::string& def) const {
    for (auto& s : secs) if (s.first == sec)
        for (auto& kv : s.second) if (kv.first == key) return kv.second;
    return def; }
double Ini::getNum(const std::string& sec, const std::string& key, double def) const {
    std::string v = get(sec, key, ""); return v.empty() ? def : toDouble(v, def); }
bool Ini::getBool(const std::string& sec, const std::string& key, bool def) const {
    std::string v = lower(get(sec, key, def ? "true" : "false"));
    return v == "true" || v == "1" || v == "evet" || v == "on"; }
void Ini::set(const std::string& sec, const std::string& key, const std::string& val) {
    for (auto& s : secs) if (s.first == sec)
        for (auto& kv : s.second) if (kv.first == key) { kv.second = val; return; }
    int idx = -1;
    for (size_t i = 0; i < secs.size(); ++i) if (secs[i].first == sec) { idx = (int)i; break; }
    if (idx < 0) { secs.emplace_back(sec, std::vector<std::pair<std::string, std::string>>{}); idx = (int)secs.size() - 1; }
    secs[idx].second.emplace_back(key, val); }
void Ini::setNum(const std::string& sec, const std::string& key, double v, int prec) { set(sec, key, fromDouble(v, prec)); }
void Ini::setBool(const std::string& sec, const std::string& key, bool v) { set(sec, key, v ? "true" : "false"); }

// ================= ZIP =================
struct Crc32 {
    static u32 table[256];
    static void init() {
        for (u32 i = 0; i < 256; ++i) {
            u32 c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c; } }
    static u32 calc(const void* data, size_t n) {
        u32 c = 0xFFFFFFFFu; const u8* b = (const u8*)data;
        for (size_t i = 0; i < n; ++i) c = table[(c ^ b[i]) & 0xFF] ^ (c >> 8);
        return c ^ 0xFFFFFFFFu; } };
u32 Crc32::table[256];
static u16 zipTime = 0, zipDate = 0;
static void zipInitTime() {
    time_t t = time(nullptr); struct tm* tm = localtime(&t);
    zipTime = (u16)((tm->tm_hour << 11) | (tm->tm_min << 5) | (tm->tm_sec >> 1));
    zipDate = (u16)(((tm->tm_year + 1900 - 1980) << 9) | ((tm->tm_mon + 1) << 5) | tm->tm_mday); }
static std::map<ZipWriter*, std::string>& zipPaths() {
    static std::map<ZipWriter*, std::string>* p = new std::map<ZipWriter*, std::string>(); return *p; }
static void put16(std::vector<u8>& v, u16 x) { v.push_back(x & 0xFF); v.push_back((x >> 8) & 0xFF); }
static void put32(std::vector<u8>& v, u32 x) { for (int i = 0; i < 4; ++i) v.push_back((x >> (8 * i)) & 0xFF); }
bool ZipWriter::open(const std::string& path) {
    buf.clear(); ents.clear(); Crc32::init(); zipInitTime(); lastError.clear();
    zipPaths()[this] = path; return true; }
bool ZipWriter::addFile(const std::string& zpath, const void* data, size_t n) {
    std::string name = zpath; if (!name.empty() && name[0] == '/') name = name.substr(1);
    u32 crc = Crc32::calc(data, n);
    Ent e; e.name = name; e.crc = crc; e.size = (u32)n; e.off = buf.size();
    // lokal baslik
    put32(buf, 0x04034b50); put16(buf, 20); put16(buf, 0); put16(buf, 0); // version, flag, method=store
    put16(buf, zipTime); put16(buf, zipDate); put32(buf, crc);
    put32(buf, (u32)n); put32(buf, (u32)n);
    put16(buf, (u16)name.size()); put16(buf, 0);
    buf.insert(buf.end(), name.begin(), name.end());
    const u8* b = (const u8*)data;
    buf.insert(buf.end(), b, b + n);
    ents.push_back(e); return true; }
bool ZipWriter::addFileDisk(const std::string& zpath, const std::string& diskpath) {
    std::vector<u8> b; if (!readFile(diskpath, b)) { lastError = fmt("okunamadi: %s", diskpath.c_str()); return false; }
    return addFile(zpath, b.data(), b.size()); }
bool ZipWriter::finish() {
    u32 cdStart = (u32)buf.size();
    for (auto& e : ents) {
        put32(buf, 0x02014b50); put16(buf, 20); put16(buf, 20); put16(buf, 0); put16(buf, 0);
        put16(buf, zipTime); put16(buf, zipDate); put32(buf, e.crc);
        put32(buf, e.size); put32(buf, e.size);
        put16(buf, (u16)e.name.size()); put16(buf, 0); put16(buf, 0);
        put16(buf, 0); put16(buf, 0); put32(buf, 0); put32(buf, e.off);
        buf.insert(buf.end(), e.name.begin(), e.name.end()); }
    u32 cdSize = (u32)buf.size() - cdStart;
    put32(buf, 0x06054b50); put16(buf, 0); put16(buf, 0);
    put16(buf, (u16)ents.size()); put16(buf, (u16)ents.size());
    put32(buf, cdSize); put32(buf, cdStart); put16(buf, 0);
    std::string path = zipPaths().count(this) ? zipPaths()[this] : "";
    zipPaths().erase(this);
    if (path.empty()) { lastError = "zip yolu yok"; return false; }
    if (!writeFile(path, buf.data(), buf.size())) { lastError = "zip yazilamadi: " + path; return false; }
    logOk(fmt("zip yazildi: %s (%.1f KB, %d dosya)", path.c_str(), buf.size() / 1024.0, (int)ents.size()));
    return true; }

// ================= matematik =================
Mat4 Mat4::identity() { Mat4 r; r.m[0]=r.m[5]=r.m[10]=r.m[15]=1; return r; }
Mat4 Mat4::perspective(float fovYdeg, float aspect, float zn, float zf) {
    Mat4 r; float t = 1.0f / tanf(fovYdeg * (float)M_PI / 360.0f);
    r.m[0] = t / aspect; r.m[5] = t;
    r.m[10] = (zf + zn) / (zn - zf); r.m[11] = -1;
    r.m[14] = 2 * zf * zn / (zn - zf); return r; }
Mat4 Mat4::ortho(float l, float r, float b, float t, float zn, float zf) {
    Mat4 m;
    m.m[0] = 2/(r-l); m.m[5] = 2/(t-b); m.m[10] = -2/(zf-zn); m.m[15] = 1;
    m.m[12] = -(r+l)/(r-l); m.m[13] = -(t+b)/(t-b); m.m[14] = -(zf+zn)/(zf-zn); return m; }
Mat4 Mat4::lookAt(const Vec3& eye, const Vec3& at, const Vec3& up) {
    Vec3 f = (at - eye).norm(); Vec3 s = f.cross(up).norm(); Vec3 u = s.cross(f);
    Mat4 m = identity();
    m.m[0]=s.x; m.m[4]=s.y; m.m[8]=s.z;
    m.m[1]=u.x; m.m[5]=u.y; m.m[9]=u.z;
    m.m[2]=-f.x; m.m[6]=-f.y; m.m[10]=-f.z;
    Mat4 t = identity(); t.m[12]=-eye.x; t.m[13]=-eye.y; t.m[14]=-eye.z;
    return m * t; }
Mat4 Mat4::translate(const Vec3& t) { Mat4 r = identity(); r.m[12]=t.x; r.m[13]=t.y; r.m[14]=t.z; return r; }
Mat4 Mat4::scale(const Vec3& s) { Mat4 r; r.m[0]=s.x; r.m[5]=s.y; r.m[10]=s.z; r.m[15]=1; return r; }
Mat4 Mat4::rotXYZ(const Vec3& deg) {
    float rx = deg.x*(float)M_PI/180, ry = deg.y*(float)M_PI/180, rz = deg.z*(float)M_PI/180;
    Mat4 X = identity(), Y = identity(), Z = identity();
    X.m[5]=cosf(rx); X.m[6]=sinf(rx); X.m[9]=-sinf(rx); X.m[10]=cosf(rx);
    Y.m[0]=cosf(ry); Y.m[2]=-sinf(ry); Y.m[8]=sinf(ry); Y.m[10]=cosf(ry);
    Z.m[0]=cosf(rz); Z.m[1]=sinf(rz); Z.m[4]=-sinf(rz); Z.m[5]=cosf(rz);
    return Y * X * Z; }
Mat4 Mat4::operator*(const Mat4& o) const {
    Mat4 r;
    for (int c = 0; c < 4; ++c) for (int i = 0; i < 4; ++i) {
        float s = 0; for (int k = 0; k < 4; ++k) s += m[k*4+i] * o.m[c*4+k];
        r.m[c*4+i] = s; }
    return r; }
Vec3 Mat4::mulPoint(const Vec3& p) const {
    float w = m[3]*p.x + m[7]*p.y + m[11]*p.z + m[15];
    if (fabs(w) < 1e-8f) return Vec3(m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12], m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13], m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]);
    float ix = (m[0]*p.x + m[4]*p.y + m[8]*p.z + m[12]) / w;
    float iy = (m[1]*p.x + m[5]*p.y + m[9]*p.z + m[13]) / w;
    float iz = (m[2]*p.x + m[6]*p.y + m[10]*p.z + m[14]) / w;
    return Vec3(ix, iy, iz); }
Mat4 Mat4::invert() const {
    Mat4 inv;
    inv.m[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    inv.m[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    inv.m[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    inv.m[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
    inv.m[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    inv.m[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    inv.m[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    inv.m[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
    inv.m[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
    inv.m[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
    inv.m[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
    inv.m[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
    inv.m[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
    inv.m[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
    inv.m[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
    inv.m[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];
    float det = m[0]*inv.m[0] + m[1]*inv.m[4] + m[2]*inv.m[8] + m[3]*inv.m[12];
    if (fabs(det) < 1e-10f) return identity();
    float idet = 1.0f / det;
    for (int i = 0; i < 16; ++i) inv.m[i] *= idet;
    return inv; }
Mat4 Mat4::transpose() const { Mat4 r; for (int c = 0; c < 4; ++c) for (int i = 0; i < 4; ++i) r.m[c*4+i] = m[i*4+c]; return r; }

void Frustum::fromVP(const Mat4& vp) {
    // klasik plane extraction (Gribb-Hartmann)
    auto setRow = [&](int i, float a, float b, float c, float d) {
        Vec3 n(a, b, c); float l = n.len();
        if (l < 1e-8f) l = 1; pl[i].n = n * (1.0f/l); pl[i].d = d / l; };
    setRow(0, vp.m[3]+vp.m[0], vp.m[7]+vp.m[4], vp.m[11]+vp.m[8], vp.m[15]+vp.m[12]);  // sol
    setRow(1, vp.m[3]-vp.m[0], vp.m[7]-vp.m[4], vp.m[11]-vp.m[8], vp.m[15]-vp.m[12]);  // sag
    setRow(2, vp.m[3]+vp.m[1], vp.m[7]+vp.m[5], vp.m[11]+vp.m[9], vp.m[15]+vp.m[13]);  // alt
    setRow(3, vp.m[3]-vp.m[1], vp.m[7]-vp.m[5], vp.m[11]-vp.m[9], vp.m[15]-vp.m[13]);  // ust
    setRow(4, vp.m[3]+vp.m[2], vp.m[7]+vp.m[6], vp.m[11]+vp.m[10], vp.m[15]+vp.m[14]); // yakin
    setRow(5, vp.m[3]-vp.m[2], vp.m[7]-vp.m[6], vp.m[11]-vp.m[10], vp.m[15]-vp.m[14]); // uzak
}
bool Frustum::aabbVisible(const AABB& b) const {
    for (int i = 0; i < 6; ++i) {
        const Plane& p = pl[i];
        Vec3 pmin = Vec3::minv(b.mn, b.mx), pmax = Vec3::maxv(b.mn, b.mx);
        // en olumlu kose
        Vec3 pv = Vec3(p.n.x >= 0 ? pmax.x : pmin.x, p.n.y >= 0 ? pmax.y : pmin.y, p.n.z >= 0 ? pmax.z : pmin.z);
        if (p.dist(pv) < 0) return false; }
    return true; }

} // namespace ck


// ================= editor dili (i18n) =================
namespace ck {
static std::string g_lang = "tr";   // varsayilan: Turkce (Ingilizce isteyen Dil penceresinden "English" secer)

static const std::map<std::string, std::string>& trTable() {
    static const std::map<std::string, std::string> T = {
        {"File", "Dosya"}, {"Edit", "Duzen"}, {"Assets", "Varliklar"}, {"Scene", "Sahne"},
        {"Workspace", "Calisma Alani"}, {"Help", "Yardim"},
        {"New Project (Wizard)...", "Yeni Proje (Sihirbaz)..."},
        {"Open Project...", "Proje Ac..."},
        {"Save (Project+Scene+Code)", "Kaydet (Proje+Sahne+Kod)"},
        {"Quit", "Cikis"},
        {"Preferences (Mouse/Audio/Video)", "Tercihler (Fare/Ses/Goruntu)"},
        {"New Folder", "Klasor Olustur"}, {"Import File...", "Dosya Ekle (import)..."},
        {"New File", "Yeni Dosya"}, {"New Script...", "Yeni Betik..."},
        {"Delete", "Sil"}, {"New Scene", "Yeni Sahne"}, {"Save Scene", "Sahneyi Kaydet"},
        {"Run Game (F5)", "Oyunu Calistir (F5)"}, {"Stop Game (ESC)", "Oyunu Durdur (ESC)"},
        {"2D Workspace", "2D Calisma Alani"}, {"3D Workspace", "3D Calisma Alani"},
        {"Keyboard Guide", "Klavye Kilavuzu"}, {"About", "Hakkinda"},
        {"Main Menu", "Ana Menu"},
        {"New Project (Wizard)", "Yeni Proje (Sihirbaz)"},
        {"Open Project", "Proje Ac"},
        {"Save All (project+scene+code)", "Kaydet (proje+sahne+kod)"},
        {"Run Game (F5) / Stop (ESC)", "Oyunu Calistir (F5) / Durdur (ESC)"},
        {"Build (per folder layout)", "Derle (klasor yapisina gore)"},
        {"Package (PnP/Steam/Epic/GOG/MS Store)", "Paketle (PnP/Steam/Epic/GOG/MS Store)"},
        {"Console", "Konsol"}, {"Preferences", "Tercihler"},
        {"Sounds: ON (click to turn off)", "Sesler: ACIK (kapatmak icin)"},
        {"Sounds: OFF", "Sesler: KAPALI"},
        {"3D Workspace ", "3D Calisma Alani "}, {"2D Workspace ", "2D Calisma Alani "},
        {"Hierarchy", "Hiyerarsi"}, {"Add", "Ekle"},
        {"New Folder (add)", "Klasor Olustur"}, {"Import File", "Dosya Ekle (import)"},
        {"New File (add)", "Yeni Dosya"}, {"New Script", "Yeni Betik"},
        {"Inspector", "Inspector"},
        {"Name", "Ad"}, {"Position x / y / z", "Konum x / y / z"},
        {"Size x / y / z", "Boyut x / y / z"}, {"Rotation (yaw)", "Donme (yaw)"},
        {"Color (hex)", "Renk (hex)"}, {"Solid (collision)", "Kati (carpisma)"},
        {"Visible", "Gorunur"}, {"Delete Entity", "Varligi Sil"},
        {"Add Entity", "Varlik Ekle"}, {"Scene", "Sahne"}, {"Project", "Proje"},
        {"Scene name", "Sahne adi"}, {"Dimension", "Boyut"},
        {"Sky blue %", "Gok yuzdesi (mavi)"}, {"Gravity", "Yercekimi"},
        {"mode: %s", "mod: %s"}, {"platform: %s", "platform: %s"},
        {"start: %s", "baslangic: %s"},
        {"(no project)", "(proje yok)"}, {"Pro", "Profesyonel"}, {"Easy", "Kolay"},
        {"no scene", "sahne yok"}, {"RUNNING (F5/ESC)", "CALISIYOR (F5/ESC)"},
        {"editing", "duzenleme"},
        {"RMB drag: orbit  |  Wheel: zoom  |  Click cube face: align",
         "Sag tik surukle: cevir  |  Tekerlek: yaklas  |  Kup yuzune tikla: hizala"},
        {"F5: run  |  ESC: stop  |  Script tab shows errors at line ends in red",
         "F5: calistir  |  ESC: durdur  |  Kod sekmesinde iken hatalar satir sonlarinda kirmizi gorunur"},
        {"entity #%d", "varlik #%d"},
        {"trigger type", "tetik turu"}, {"message (level start/end...)", "mesaj (bolum baslangici/bitis...)"},
        {"dialog file (text)", "diyalog dosyasi (metin)"}, {"(use message line)", "(mesaj satirini kullan)"},
        {"New Dialog File", "Yeni Diyalog Dosyasi"}, {"text", "yazi"},
        {"first line if no file (message)", "dosya yoksa ilk satir (mesaj)"},
        {"next scene (for level_end)", "sonraki sahne (level_end icin)"},
        {"sound (optional)", "ses (opsiyonel)"}, {"(none)", "(yok)"},
        {"image (assets/images)", "gorsel (assets/images)"},
        {"score", "skor"}, {"speed / range", "hiz / erim"},
        {"add object", "nesne ekle"},
        {"Mouse", "Fare"}, {"Audio", "Ses"}, {"Video", "Goruntu"}, {"Controls", "Kontroller"},
        {"Language / Dil", "Dil / Language"},
        {"English", "Ingilizce"}, {"Turkish", "Turkce"},
        {"Editor language (takes effect immediately)", "Editor dili (aninda uygulanir)"},
        {"Mouse sensitivity: %.2f", "Fare hassasiyeti: %.2f"},
        {"Invert Y axis", "Y eksenini ters cevir (invert Y)"},
        {"These settings control the in-game mouse look.", "Bu ayarlar oyun calisirken fare bakisini yonetir."},
        {"Sounds on (optional)", "Sesler acik (opsiyonel kapatma)"},
        {"Button click sounds (engine ui sound)", "Buton tiklama sesleri (motor simge sesi)"},
        {"Master volume: %.0f%%", "Ana ses seviyesi: %.0f%%"},
        {"Supported: wav, mp3, ogg (built-in) - m4a/flac converted via ffmpeg on import.",
         "Destek: wav, mp3, ogg (yerlesik) - m4a/flac import'ta ffmpeg ile cevrilir."},
        {"VSync", "Dikey esitleme (vsync)"},
        {"Fullscreen (on restart)", "Tam ekran (yeniden baslatmada)"},
        {"Show statistics (drawn/culled)", "Istatistik gostersin (cizilen/ayiklanan)"},
        {"Resolution:", "Cozunurluk:"},
        {"(widthx Height, e.g. 1280x720 - applied on restart)", "(genislikx Yukseklik, orn. 1280x720 - yeniden baslatmada uygulanir)"},
        {"Game control bindings:", "Kontrol eslemeleri (oyun kontrolleri):"},
        {"forward", "ileri"}, {"back", "geri"}, {"left", "sol"}, {"right", "sag"},
        {"jump", "zipla"}, {"interact", "etkilesim"}, {"run", "kos"}, {"menu", "menu"},
        {"New Project Wizard", "Yeni Proje Sihirbazi"},
        {"Crank Engine project creation", "Crank Engine proje olusturma"},
        {"Project name:", "Proje adi:"},
        {"Mode (picked when project starts):", "Mod (proje baslatilinca secilir):"},
        {"1. Easy mode (no code, ready triggers)", "1. Kolay mod (kodsuz, hazir tetikler)"},
        {"2. Pro mode (C++ / Python scripts)", "2. Profesyonel mod (C++ / Python betikleri)"},
        {"Dimension:", "Boyut:"}, {"Target platform:", "Hedef platform:"},
        {"Linux", "Linux"}, {"Windows", "Windows"}, {"Both (native)", "Her ikisi (native)"},
        {"UI + game sounds on (can be turned off)", "UI + oyun sesleri acik (isteyen kapatabilir)"},
        {"Mouse sensitivity: %.1f", "Fare hassasiyeti: %.1f"},
        {"location: %s/crank_projeler/%s", "konum: %s/crank_projeler/%s"},
        {"Create Project", "Projeyi Olustur"},
        {"Build & Package", "Derle ve Paketle"}, {"Build", "Derle"}, {"Package", "Paketle"},
        {"Build per folder layout (game is not packed into the engine):", "Klasor yapisina gore derleme (oyun motor icine sikistirilmaz):"},
        {"scenes/ + assets/ + scripts/ -> build/<game>/ + game.json + script module", "scenes/ + assets/ + scripts/ -> build/<oyun>/ + game.json + betik modulu"},
        {"Check Scripts (diagnostics)", "Betikleri Denetle (hata teshisi)"},
        {"Package outputs (under project/build/):", "Paket cikislari (proje/build/ altina yazilir):"},
        {"PnP Zip (Plug & Play)", "PnP Zip (Plug & Play)"},
        {"Steam (steamcmd vdf + content)", "Steam (steamcmd vdf + content)"},
        {"Epic Games Store (manifest)", "Epic Games Store (manifest)"},
        {"GOG (goggame json)", "GOG (goggame json)"},
        {"MS Store (MSIX recipe)", "MS Store (MSIX tarifi)"},
        {"Game data as separate .dll / .so", "Oyun kaynaklari ayri .dll / .so"},
        {"New Folder name", "Klasor Olustur"},
        {"Folder name (inside project):", "Klasor adi (proje icinde):"},
        {"File path (inside project):", "Dosya yolu (proje icinde):"},
        {"Create", "Olustur"}, {"Open", "Ac"},
        {"New scene name:", "Yeni sahne adi:"}, {"Create Scene", "Sahne Olustur"},
        {"Project folder:", "Proje klasoru:"},
        {"External file path (audio: wav/mp3/ogg/m4a/flac, image: png/jpg/bmp):",
         "Dis dosya yolu (ses: wav/mp3/ogg/m4a/flac, gorsel: png/jpg/bmp):"},
        {"Add to Project", "Projeye Ekle"},
        {"Tip: m4a/flac files are converted to wav automatically (ffmpeg).",
         "Ipucu: m4a/flac dosyalari otomatik olarak wav'e cevrilir (ffmpeg)."},
        {"New Script (pro mode)", "Yeni Betik (profesyonel mod)"},
        {"Script name:", "Betik adi:"}, {"Language:", "Dil:"},
        {"Python (crankpy)", "Python (crankpy)"}, {"C++ (module .so)", "C++ (modul .so)"},
        {"Create & Open", "Olustur ve Ac"},
        {"Add Entity", "Varlik Ekle"},
        {"Type:", "Tur:"}, {"Add", "Ekle"},
        {"Image Editor (built-in)", "Resim Editoru (gomulu)"},
        {"Pen", "Kalem"}, {"Eraser", "Silgi"}, {"Fill", "Doldur"}, {"Pick Color", "Renk Sec"},
        {"Rect", "Dikdortgen"}, {"Undo", "Undo"}, {"Source:", "Kaynak:"},
        {"Save PNG", "PNG Kaydet"}, {"New 32", "Yeni 32"}, {"New 64", "Yeni 64"},
        {"save:", "kaydet:"},
        {"Sound Editor (built-in)", "Ses Editoru (gomulu)"},
        {"Project sounds:", "Proje sesleri:"},
        {"Play Waveform", "Dalga Formunu Dinle"}, {"Stop", "Durdur"},
        {"gain: %.2f", "kazanc: %.2f"}, {"Apply", "Uygula"},
        {"Fade In", "Fade In"}, {"Fade Out", "Fade Out"},
        {"Trim to Selection", "Secime Kirp"}, {"Save Wav", "Wav Kaydet"},
        {"About Crank Engine", "Crank Engine Hakkinda"},
        {"CRANK ENGINE 1.0", "CRANK ENGINE 1.0"},
        {"GoldSrc spirited, OpenGL based open game engine", "GoldSrc ruhlu, OpenGL tabanli acik oyun motoru"},
        {"License: Kivibubi Public License (LICENSE.md)", "Lisans: Kivibubi Public License (LICENSE.md)"},
        {"CRANK ENGINE", "CRANK ENGINE"},
        {"Loading...", "Yukleniyor..."},
        {"MAIN MENU", "ANA MENU"},
        {"Continue (last project)", "Devam Et (son proje)"},
        {"Recent Projects", "Son Projeler"},
        {"Updates", "Guncellestirmeler"},
        {"Engine is up to date. Version: %s", "Motor guncel. Surum: %s"},
        {"Updates check the engine version and your recent projects stay saved.",
         "Guncellestirmeler motor surumunu gosterir; son projeleriniz otomatik kayitli kalir."},
        {"No recent projects yet - create or open one.", "Henuz son proje yok - olusturun veya acin."},
       {"location: %s", "konum: %s"},
       {"Folder already exists - new name: %s", "Klasor zaten var - yeni isim: %s"},
       {"Project could not be created (disk or permission problem).", "Proje olusturulamadi (disk veya yetki sorunu)."},
        {"Dialog Editor", "Diyalog Editoru"},
        {"Line", "Satir"}, {"Speaker", "Konusan"}, {"Text", "Metin"},
        {"Add Line", "Satir Ekle"}, {"Delete Line", "Satir Sil"}, {"Save Dialog", "Diyalog Kaydet"},
        {"Preview", "Onizleme"},
        {"Select a .dialog file in Assets (double-click) or add one from an NPC.",
         "Varliklar listesinden bir .dialog dosyasi secin (cift tik) veya NPC'den ekleyin."},
        {"Triangles", "Ucgenler"},
        {"Wireframe: show triangles", "Tel kafes: ucgenleri goster"},
        {"Wireframe ON - polygons render as lines", "Tel kafes ACIK - cokgenler cizgi olarak cizilir"},
        {"Wireframe OFF", "Tel kafes KAPALI"},
        {"UV Editor", "UV Editoru"},
        {"UV offset U / V", "UV kaydirma U / V"},
        {"UV scale U / V", "UV olcekleme U / V"},
        {"UV applies to sprite entities (textured).", "UV yalnizca sprite (dokulu) varliklarda uygulanir."},
        {"This entity type has no UV texture (colored box).", "Bu varlik turunun UV dokusu yok (renkli kutu)."},
        {"Select an entity to edit its UVs.", "UV duzenlemek icin bir varlik secin."},
        {"Quick add: click an object to place it at the camera target.", "Hizli ekleme: nesneye tiklayin, kamera hedefine yerlesir."},
        {"dialog: %s", "diyalog: %s"},
        {"Open Dialog", "Diyalog Ac"},
        {"Sprites use UV offset/scale from the entity.", "Sprite'lar varligin UV kaydirma/olcegini kullanir."},
        // ---- tam Ingilizce taban: kalan UI + konsol mesajlari ----
        {"Pro mode", "Profesyonel mod"}, {"Easy mode", "Kolay mod"},
        {"Pro (code)", "Profesyonel (kod)"}, {"Easy (no code)", "Kolay (kodsuz)"},
        {"v%s - GoldSrc-inspired open game engine", "v%s - GoldSrc ruhlu acik oyun motoru"},
        {"  (latest)", "  (en son)"},
        {"Tip: click a button and press the new key to rebind.", "Not: butona tiklayip listeden siradaki tusa gecirir."},
        {"Editor language switches instantly via the table; game text is in the game language.",
         "Editor dili tablo ile aninda degisir; oyunlarin metinleri oyun dilindedir."},
        {"EDITOR:", "EDITOR:"}, {"GAME (3D):", "OYUN (3D):"}, {"GAME (2D):", "OYUN (2D):"},
        {"TRIGGERS:", "TETIKLER:"}, {"COMMAND LINE (run_cli.sh):", "KOMUT SATIRI (run_cli.sh):"},
        {"  F5              run / stop game", "  F5              oyunu calistir / durdur"},
        {"  ESC             stop game (while running)", "  ESC             oyunu durdur (calisirken)"},
        {"  Ctrl+Z          undo in image editor", "  Ctrl+Z          resim editorunde geri al"},
        {"  Mouse wheel     viewport zoom", "  Fare tekerlegi  viewport zoom"},
        {"  LMB drag        rotate 3D camera / select 2D entity", "  Sol tus surukle 3D kamera cevir / 2D varlik sec"},
        {"  W A S D         move (rebindable in Preferences)", "  W A S D         hareket (tercihler degistirilebilir)"},
        {"  Mouse           look (sensitivity: Preferences)", "  Fare            bakis (hassasiyet: Tercihler)"},
        {"  Space           jump", "  Bosluk          ziplama"},
        {"  E               interact (orange boxes)", "  E               etkilesim (turuncu kutular)"},
        {"  Shift           run", "  Shift           kosma"},
        {"  A / D or arrows move, Space jump, E interact", "  A / D veya oklar yatay hareket, Bosluk ziplama, E etkilesim"},
        {"  level_start  level start (blue box)", "  level_start  bolum baslangici (mavi kutu)"},
        {"  level_end    finish level (orange box, next scene)", "  level_end    bolumu bitir (turuncu kutu, sonraki sahne)"},
        {"  collect      collectible (yellow, score)", "  collect      toplanabilir (sari, skor)"},
        {"  interact     interact box with E", "  interact     E ile etkilesim kutusu"},
        {"  sound_zone   plays sound on enter", "  sound_zone   girilince ses calar"},
        {"  script       pro mode script event", "  script       profesyonel mod betik olayi"},
        {"project.json corrupted: %s", "project.json bozuk: %s"},
        {"folder already exists: %s", "klasor zaten var: %s"},
        {"project opened: %s (%s mode)", "proje acildi: %s (%s mod)"},
        {"project created: %s", "proje olusturuldu: %s"},
        {"import: %s (%s)", "import: %s (%s)"},
        {"fonts could not be loaded (libcrank_res)", "fontlar yuklenemedi (libcrank_res)"},
        {"font metrics error: %s", "font metrics hatasi: %s"},
        {"icon not found: %s", "ikon bulunamadi: %s"},
        {"image could not be loaded: %s", "gorsel yuklenemedi: %s"},
        {"dialog file unreadable: %s (using message)", "diyalog dosyasi okunamadi: %s (mesaj kullaniliyor)"},
        {"open a project first:  crank new <name>  or  crank open <folder>",
         "once bir proje acin:  crank new <ad>  veya  crank open <klasor>"},
        {"usage: crank_cli new <name> [--mode easy|pro] [--dim 2d|3d] [--platform ...]",
         "kullanim: crank_cli new <ad> [--mode easy|pro] [--dim 2d|3d] [--platform ...]"},
        {"mode: %s | dimension: %s | platform: %s", "mod: %s | boyut: %s | platform: %s"},
        {"professional (code)", "profesyonel (kod)"}, {"easy (no code)", "kolay (kodsuz)"},
        {"professional (C++/Python code mode)", "profesyonel (C++/Python kod modu)"},
        {"next steps: crank_cli entity add ... ; crank_cli build ; crank_cli package pnp",
         "sonraki adimlar: crank_cli entity add ... ; crank_cli build ; crank_cli package pnp"},
        {"usage: crank_cli open <folder>", "kullanim: crank_cli open <klasor>"},
        {"project : %s", "proje   : %s"}, {"name    : %s", "ad      : %s"},
        {"mode    : %s", "mod     : %s"}, {"dimension: %s", "boyut   : %s"},
        {"platform: %s", "platform: %s"},
        {"start scene: %s", "baslangic sahne: %s"},
        {"mouse sensitivity: %.2f | sounds: %s", "fare hassasiyet: %.2f | sesler: %s"},
        {"on", "acik"}, {"off", "kapali"},
        {"usage: entity add|list|set ...", "kullanim: entity add|list|set ..."},
        {"scene unreadable: ", "sahne okunamadi: "},
        {"usage: entity add <type> [--kind K] [--name N] [--pos x,y,z] [--size w,h,d] [--message M] ...",
         "kullanim: entity add <tip> [--kind K] [--name N] [--pos x,y,z] [--size w,h,d] [--message M] ..."},
        {"entity added: #%d %s (%s) -> %s", "varlik eklendi: #%d %s (%s) -> %s"},
        {"usage: entity set <id> <property> <value>", "kullanim: entity set <id> <ozellik> <deger>"},
        {"entity #%d not found (see entity list)", "varlik #%d yok (entity list ile bakin)"},
        {"unknown property: ", "bilinmeyen ozellik: "},
        {"unknown subcommand: ", "bilinmeyen alt komut: "},
        {"scene created: ", "sahne olusturuldu: "},
        {"scene: %s (%s, %d entities)", "sahne: %s (%s, %d varlik)"},
        {"player start: (%.1f, %.1f, %.1f)  yaw: %.0f", "baslangic konumu: (%.1f, %.1f, %.1f)  yaw: %.0f"},
        {"usage: scene new <name> | scene info", "kullanim: scene new <ad> | scene info"},
        {"unknown key: ", "bilinmeyen anahtar: "},
        {"unknown key-code: ", "bilinmeyen tus: "},
        {"unknown control: ", "bilinmeyen kontrol: "},
        {"group: mouse|sound|video|controls", "grup: mouse|sound|video|controls"},
        {"pref saved: [%s] %s = %s", "tercih kaydedildi: [%s] %s = %s"},
        {"usage: prefs show | prefs set <group> <key> <value>", "kullanim: prefs show | prefs set <grup> <anahtar> <deger>"},
        {"starting game: ", "oyun baslatiliyor: "},
        {"could not create", "olusturulamadi"}, {"could not delete", "silinemedi"},
        {"could not rename", "degistirilemedi"},
        {"script created: ", "betik olusturuldu: "},
        {"usage: dialog new <name>  (creates assets/dialogs/<name>.dialog)",
         "kullanim: dialog new <ad>  (assets/dialogs/<ad>.dialog olusturur)"},
        {"dialog created: ", "diyalog olusturuldu: "},
        {"  (edit the text file and attach it to an npc entity)",
         "  (metin dosyasini duzenleyip npc varligina baglayin)"},
        {"build complete: ", "derleme tamam: "},
        {"usage: package pnp|steam|epic|gog|msstore|datalib", "kullanim: package pnp|steam|epic|gog|msstore|datalib"},
        {"unknown package: ", "bilinmeyen paket: "},
        {"output: ", "cikti: "},
        {"unknown command: ", "bilinmeyen komut: "},
        {"  (type help)", "  (help yazin)"},
        {"scene opened: %s (%d entities)", "sahne acildi: %s (%d varlik)"},
        {"scene saved: %s", "sahne kaydedildi: %s"},
        {"saved: %s", "kaydedildi: %s"},
        {"game running (stop: ESC)", "oyun calisiyor (durdur: ESC)"},
        {"game stopped", "oyun durduruldu"},
        {"dialog opened: %s (%d lines)", "diyalog acildi: %s (%d satir)"},
        {"dialog saved: %s (%d lines)", "diyalog kaydedildi: %s (%d satir)"},
        {"dialog could not be opened: ", "diyalog acilamadi: "},
        {"project cursor loaded: %s (%dx%d)", "proje imleci yuklendi: %s (%dx%d)"},
        {"project cursor loaded: %s", "proje imleci yuklendi: %s"},
        {"project cursor not found (assets/ui/imlec.png) - using system cursor",
         "proje imleci bulunamadi (assets/ui/imlec.png) - sistem imleci kullaniliyor"},
        {"CVGUI + editor started", "CVGUI + editor basladi"},
        {"project saved", "proje kaydedildi"},
        {"added: %s (%s)", "eklendi: %s (%s)"},
        {"could not add: ", "eklenemedi: "},
        {"folder created: ", "klasor olusturuldu: "},
        {"file created: ", "dosya olusturuldu: "},
        {"deleted: ", "silindi: "},
        {"build complete: ", "derleme tamam: "},
        {"build failed", "derleme basarisiz"},
        {"project could not be opened: ", "proje acilamadi: "},
        {"sounds on", "sesler acildi"}, {"sounds off", "sesler kapatildi"},
        {"language: Turkish", "dil: Turkce"}, {"language: English", "dil: Ingilizce"},
        {"project ready: %s (%s mode, %s)", "proje hazir: %s (%s mod, %s)"},
        {"professional", "profesyonel"}, {"easy", "kolay"},
        {"entity added: %s (%s)", "varlik eklendi: %s (%s)"},
        {"Choose your language / Dilinizi secin", "Choose your language / Dilinizi secin"},
        {"This choice is saved and the whole editor (console messages included) uses it.",
         "Bu secim kaydedilir; editorun tamami (konsol mesajlari dahil) bu dili kullanir."},
    };
    return T; }

void setLang(const std::string& l) { g_lang = (l == "tr") ? "tr" : "en"; }
const std::string& getLang() { return g_lang; }

const char* tr(const std::string& en) {
    // DIKKAT: donen isaretci KALICI depoda olmali - parametre gecici nesnesinin
    // c_str()'i SSO ile beraber olurse sarkan isaretci olur ("ui" gibi copur)
    static std::map<std::string, std::string> reg;   // EN anahtarlari icin kalici kayit
    auto regGet = [&](const std::string& k) -> const char* {
        auto it = reg.find(k);
        if (it == reg.end()) it = reg.emplace(k, k).first;
        return it->second.c_str(); };
    if (g_lang != "tr") return regGet(en);
    auto it = trTable().find(en);
    return it == trTable().end() ? regGet(en) : it->second.c_str(); }

} // namespace ck
