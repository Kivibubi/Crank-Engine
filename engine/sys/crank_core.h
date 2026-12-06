// ============================================================
//  CRANK ENGINE - Cekirdek: turler, dinamik kutuphane, dosya,
//  log, JSON, INI, string ve matematik (GoldSrc tarzi motor)
//  Tum harici kutuphaneler calisma aninda dlopen ile yuklenir.
// ============================================================
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <functional>

#if defined(_WIN32)
  #define CK_DLLEXPORT extern "C" __declspec(dllexport)
#else
  #define CK_DLLEXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace ck {

// ---------------- temel turler ----------------
typedef uint8_t  u8;  typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t   s8;  typedef int16_t  s16; typedef int32_t  s32; typedef int64_t  s64;

// ---------------- string ----------------
std::string lower(const std::string& s);
std::string upper(const std::string& s);
std::string trim(const std::string& s);
std::string trimc(const std::string& s);            // yorum/sondaki bosluk + \r
std::vector<std::string> split(const std::string& s, char sep);
std::vector<std::string> splitWS(const std::string& s); // bosluklarla
std::string join(const std::vector<std::string>& v, const std::string& sep);
std::string replaceAll(std::string s, const std::string& from, const std::string& to);
bool startsWith(const std::string& s, const std::string& p);
bool endsWith(const std::string& s, const std::string& p);
bool contains(const std::string& s, const std::string& p);
std::string fmt(const char* f, ...);
std::string indentJson(int n);
long   toLong(const std::string& s, long def = 0);
double toDouble(const std::string& s, double def = 0);
std::string fromDouble(double v, int prec = 3);

// ---------------- dosya sistemi ----------------
bool fileExists(const std::string& p);
bool dirExists(const std::string& p);
bool makeDirs(const std::string& p);                // recursive
std::string pathJoin(const std::string& a, const std::string& b);
std::string pathNorm(const std::string& p);
std::string pathAbs(const std::string& p);
std::string fileNameOf(const std::string& p);       // son bilesen
std::string dirNameOf(const std::string& p);
std::string extOf(const std::string& p);            // "png" (kucuk harf)
std::string stemOf(const std::string& p);           // uzantisiz ad
bool readFile(const std::string& p, std::vector<u8>& out);
bool readFileText(const std::string& p, std::string& out);
bool writeFile(const std::string& p, const void* data, size_t n);
bool writeFileText(const std::string& p, const std::string& s);
bool copyFileTo(const std::string& src, const std::string& dstDir); // ayni isimle
bool copyFileAs(const std::string& src, const std::string& dst);
bool removePath(const std::string& p);              // dosya veya dizin
bool listDir(const std::string& p, std::vector<std::string>& out, bool dirsOnly = false);
std::string homeDir();
std::string cwd();
bool isWritable(const std::string& p);
std::string which(const std::string& exe);          // PATH'te ara

// ---------------- log ----------------
enum LogLevel { CK_LOG_INFO = 0, CK_LOG_OK = 1, CK_LOG_WARN = 2, CK_LOG_ERR = 3, CK_LOG_DEV = 4 };
typedef std::function<void(int level, const std::string& line)> LogSink;
void logSetSink(LogSink sink);   // GUI konsolu icin
void logSetFile(const std::string& path);
void logSetColors(bool on);
void logMsg(int level, const std::string& line);
void logInfo(const std::string& s);
void logOk(const std::string& s);
void logWarn(const std::string& s);
void logErr(const std::string& s);
void logDev(const std::string& s);   // sadece CRANK_DEV=1 ise

// ---------------- zaman ----------------
double nowMs();          // epoch ms
double monoMs();         // monotonik ms
void   sleepMs(int ms);

// ---------------- dinamik kutuphane ----------------
struct Lib { void* h = nullptr; std::string name; };
// birden fazla soname denenir (orn. {"libfreetype.so.6","libfreetype.so"})
bool  libOpen(Lib& lib, const char* const* sonames, int count, const char* logAs);
void* libSym(Lib& lib, const char* name);          // bulunamazsa nullptr (log)
void  libClose(Lib& lib);
#define CK_SYM(lib, fn) fn = (decltype(fn))ck::libSym(lib, #fn)

// ---------------- basit subprocess ----------------
// komut calistirir, stdout+stderr yakalar; donus degeri exit kodu
int runCapture(const std::string& cmd, std::string& out, int timeoutMs = 30000);
// JSON satirli cift yonlu alt surec (python koprusu)
struct Proc {
    void* impl = nullptr;
    bool  open(const std::string& exe, const std::vector<std::string>& args);
    bool  writeLine(const std::string& line);
    bool  readLine(std::string& line, int timeoutMs = 50); // false = yok/zaman asimi
    bool  readErr(std::string& line, int timeoutMs = 50);
    bool  alive();
    void  close();
};

// ---------------- JSON ----------------
struct JVal {
    enum Type { JNull, JBool, JNum, JStr, JArr, JObj } type = JNull;
    bool b = false; double num = 0; std::string str;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;
    JVal() {}
    JVal(std::nullptr_t) {}
    JVal(bool v) : type(JBool), b(v) {}
    JVal(double v) : type(JNum), num(v) {}
    JVal(int v) : type(JNum), num(v) {}
    JVal(const char* v) : type(JStr), str(v ? v : "") {}
    JVal(const std::string& v) : type(JStr), str(v) {}
    static JVal array() { JVal v; v.type = JArr; return v; }
    static JVal object() { JVal v; v.type = JObj; return v; }
    // nesne erisimi
    JVal*       find(const std::string& k);
    const JVal* find(const std::string& k) const;
    JVal&       set(const std::string& k, const JVal& v);
    void        push(const JVal& v) { type = JArr; arr.push_back(v); }
    bool        isNull() const { return type == JNull; }
    std::string asStr(const std::string& def = "") const;
    double      asNum(double def = 0) const;
    bool        asBool(bool def = false) const;
    // anahtar bazli erisim (obj)
    std::string getStr(const std::string& k, const std::string& def = "") const;
    double      getNum(const std::string& k, double def = 0) const;
    bool        getBool(const std::string& k, bool def = false) const;
    // okunur: obj.arr[0].str
    const JVal* at(const std::string& k) const { return find(k); }
};
bool        jsonParse(const std::string& text, JVal& out, std::string* err = nullptr);
std::string jsonDump(const JVal& v, bool pretty = true);

// ---------------- INI ----------------
struct Ini {
    // bolum -> anahtar -> deger; sirasi korunur
    std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>> secs;
    bool load(const std::string& path);
    bool save(const std::string& path) const;
    std::string get(const std::string& sec, const std::string& key, const std::string& def = "") const;
    double getNum(const std::string& sec, const std::string& key, double def = 0) const;
    bool   getBool(const std::string& sec, const std::string& key, bool def = false) const;
    void   set(const std::string& sec, const std::string& key, const std::string& val);
    void   setNum(const std::string& sec, const std::string& key, double v, int prec = 3);
    void   setBool(const std::string& sec, const std::string& key, bool v);
};

// ---------------- ZIP (yalnizca yazma; PnP paketleme) ----------------
class ZipWriter {
public:
    bool open(const std::string& path);
    bool addFile(const std::string& zpath, const void* data, size_t n);
    bool addFileDisk(const std::string& zpath, const std::string& diskpath);
    bool finish();
    std::string lastError;
private:
    std::vector<u8> buf;
    struct Ent { std::string name; u32 crc, size; u64 off; };
    std::vector<Ent> ents;
};

// ============================================================
//  MATEMATIK
// ============================================================
struct Vec2 { float x = 0, y = 0; Vec2() {} Vec2(float a, float b) : x(a), y(b) {}
    Vec2 operator+(const Vec2& o) const { return {x+o.x, y+o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x-o.x, y-o.y}; }
    Vec2 operator*(float s) const { return {x*s, y*s}; } };
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3() {} Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
    Vec3 operator+(const Vec3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
    Vec3 operator*(const Vec3& o) const { return {x*o.x, y*o.y, z*o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& o) { x+=o.x; y+=o.y; z+=o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x-=o.x; y-=o.y; z-=o.z; return *this; }
    Vec3& operator*=(float s) { x*=s; y*=s; z*=s; return *this; }
    float len() const { return sqrtf(x*x+y*y+z*z); }
    float len2() const { return x*x+y*y+z*z; }
    Vec3 norm() const { float l = len(); return l > 1e-9f ? Vec3(x/l, y/l, z/l) : Vec3(); }
    float dot(const Vec3& o) const { return x*o.x+y*o.y+z*o.z; }
    Vec3 cross(const Vec3& o) const {
        return { y*o.z - z*o.y, z*o.x - x*o.z, x*o.y - y*o.x }; }
    static Vec3 minv(const Vec3& a, const Vec3& b) { return { fminf(a.x,b.x), fminf(a.y,b.y), fminf(a.z,b.z) }; }
    static Vec3 maxv(const Vec3& a, const Vec3& b) { return { fmaxf(a.x,b.x), fmaxf(a.y,b.y), fmaxf(a.z,b.z) }; } };
struct Vec4 { float x=0, y=0, z=0, w=0; Vec4() {} Vec4(float a,float b,float c,float d):x(a),y(b),z(c),w(d){} };
struct IVec2 { int x = 0, y = 0; IVec2() {} IVec2(int a, int b) : x(a), y(b) {} };

struct Mat4 {
    // sutun-major (OpenGL)
    float m[16] = {0};
    static Mat4 identity();
    static Mat4 perspective(float fovYdeg, float aspect, float znear, float zfar);
    static Mat4 ortho(float l, float r, float b, float t, float zn, float zf);
    static Mat4 lookAt(const Vec3& eye, const Vec3& at, const Vec3& up);
    static Mat4 translate(const Vec3& t);
    static Mat4 scale(const Vec3& s);
    static Mat4 rotXYZ(const Vec3& deg);   // yaw(x) pitch(y) roll(z) - GoldSrc sirasi
    Mat4 operator*(const Mat4& o) const;
    Vec3 mulPoint(const Vec3& p) const;    // w=1 ile carp, w'ye bol
    Mat4 invert() const;
    Mat4 transpose() const;
};

struct AABB { Vec3 mn, mx; AABB() {} AABB(const Vec3& a, const Vec3& b) : mn(a), mx(b) {}
    Vec3 center() const { return (mn + mx) * 0.5f; }
    Vec3 size() const { return mx - mn; }
    void expand(const Vec3& p) { mn = Vec3::minv(mn, p); mx = Vec3::maxv(mx, p); }
    bool overlaps(const AABB& o) const {
        return mn.x <= o.mx.x && mx.x >= o.mn.x && mn.y <= o.mx.y && mx.y >= o.mn.y && mn.z <= o.mx.z && mx.z >= o.mn.z; }
    bool contains(const Vec3& p) const {
        return p.x>=mn.x && p.x<=mx.x && p.y>=mn.y && p.y<=mx.y && p.z>=mn.z && p.z<=mx.z; }
    AABB translated(const Vec3& t) const { return AABB(mn+t, mx+t); } };

struct Plane { Vec3 n; float d = 0;   // n·p + d <= 0 iceride
    float dist(const Vec3& p) const { return n.dot(p) + d; } };

struct Frustum { Plane pl[6];
    void fromVP(const Mat4& vp);
    bool aabbVisible(const AABB& b) const; };
struct Rect { int x=0,y=0,w=0,h=0; Rect() {} Rect(int a,int b,int c,int d):x(a),y(b),w(c),h(d){}
    bool contains(int px, int py) const { return px>=x && px<x+w && py>=y && py<y+h; }
    bool overlaps(const Rect& o) const { return x < o.x+o.w && x+w > o.x && y < o.y+o.h && y+h > o.y; } };


// ---- editor dili (i18n): varsayilan Ingilizce, tercihten Turkce secilir ----
const char* tr(const std::string& en);   // tabloda yoksa ayni metin doner (EN)
void setLang(const std::string& l);      // "en" | "tr"
const std::string& getLang();

} // namespace ck
