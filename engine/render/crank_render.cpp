// ============================================================
//  CRANK ENGINE - Renderer uygulama (GL 3.3 core, dlopen)
// ============================================================
#include "crank_render.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "../../vendor/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#include "../../vendor/stb_image_write.h"

#include <string.h>
#include "../res/crank_res.h"

namespace ckgl {
// tanimlar
#define CK_GL_FN(ret, name, params) ret (*name) params = nullptr;
CK_GL_FN(void, glViewport, (GLint x, GLint y, GLsizei w, GLsizei h));
CK_GL_FN(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a));
CK_GL_FN(void, glClear, (GLbitfield bits));
CK_GL_FN(void, glEnable, (GLenum cap));
CK_GL_FN(void, glDisable, (GLenum cap));
CK_GL_FN(void, glBlendFunc, (GLenum s, GLenum d));
CK_GL_FN(void, glDepthFunc, (GLenum f));
CK_GL_FN(void, glDepthMask, (GLboolean f));
CK_GL_FN(void, glCullFace, (GLenum f));
CK_GL_FN(void, glFrontFace, (GLenum f));
CK_GL_FN(void, glPolygonMode, (GLenum face, GLenum mode));
CK_GL_FN(void, glLineWidth, (GLfloat w));
CK_GL_FN(void, glScissor, (GLint x, GLint y, GLsizei w, GLsizei h));
CK_GL_FN(const GLubyte*, glGetString, (GLenum name));
CK_GL_FN(GLenum, glGetError, ());
CK_GL_FN(void, glReadPixels, (GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, void* data));
CK_GL_FN(void, glPixelStorei, (GLenum name, GLint v));
CK_GL_FN(void, glGetIntegerv, (GLenum name, GLint* v));
CK_GL_FN(void, glGenVertexArrays, (GLsizei n, GLuint* ids));
CK_GL_FN(void, glDeleteVertexArrays, (GLsizei n, const GLuint* ids));
CK_GL_FN(void, glBindVertexArray, (GLuint id));
CK_GL_FN(void, glGenBuffers, (GLsizei n, GLuint* ids));
CK_GL_FN(void, glDeleteBuffers, (GLsizei n, const GLuint* ids));
CK_GL_FN(void, glBindBuffer, (GLenum target, GLuint id));
CK_GL_FN(void, glBufferData, (GLenum target, GLsizeiptr size, const void* data, GLenum usage));
CK_GL_FN(void, glBufferSubData, (GLenum target, GLintptr offset, GLsizeiptr size, const void* data));
CK_GL_FN(void, glVertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void* ptr));
CK_GL_FN(void, glEnableVertexAttribArray, (GLuint index));
CK_GL_FN(GLuint, glCreateShader, (GLenum type));
CK_GL_FN(void, glShaderSource, (GLuint sh, GLsizei n, const GLchar** src, const GLint* len));
CK_GL_FN(void, glCompileShader, (GLuint sh));
CK_GL_FN(void, glGetShaderiv, (GLuint sh, GLenum name, GLint* v));
CK_GL_FN(void, glGetShaderInfoLog, (GLuint sh, GLsizei max, GLsizei* len, GLchar* log));
CK_GL_FN(void, glDeleteShader, (GLuint sh));
CK_GL_FN(GLuint, glCreateProgram, ());
CK_GL_FN(void, glAttachShader, (GLuint prg, GLuint sh));
CK_GL_FN(void, glLinkProgram, (GLuint prg));
CK_GL_FN(void, glGetProgramiv, (GLuint prg, GLenum name, GLint* v));
CK_GL_FN(void, glGetProgramInfoLog, (GLuint prg, GLsizei max, GLsizei* len, GLchar* log));
CK_GL_FN(void, glDeleteProgram, (GLuint prg));
CK_GL_FN(void, glUseProgram, (GLuint prg));
CK_GL_FN(GLint, glGetUniformLocation, (GLuint prg, const GLchar* name));
CK_GL_FN(void, glUniform1f, (GLint loc, GLfloat v));
CK_GL_FN(void, glUniform2f, (GLint loc, GLfloat a, GLfloat b));
CK_GL_FN(void, glUniform3f, (GLint loc, GLfloat a, GLfloat b, GLfloat c));
CK_GL_FN(void, glUniform4f, (GLint loc, GLfloat a, GLfloat b, GLfloat c, GLfloat d));
CK_GL_FN(void, glUniform1i, (GLint loc, GLint v));
CK_GL_FN(void, glUniform3fv, (GLint loc, GLsizei n, const GLfloat* v));
CK_GL_FN(void, glUniform4fv, (GLint loc, GLsizei n, const GLfloat* v));
CK_GL_FN(void, glUniformMatrix4fv, (GLint loc, GLsizei n, GLboolean trans, const GLfloat* v));
CK_GL_FN(void, glGenTextures, (GLsizei n, GLuint* ids));
CK_GL_FN(void, glDeleteTextures, (GLsizei n, const GLuint* ids));
CK_GL_FN(void, glBindTexture, (GLenum target, GLuint id));
CK_GL_FN(void, glTexImage2D, (GLenum target, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void* data));
CK_GL_FN(void, glTexSubImage2D, (GLenum target, GLint level, GLint xo, GLint yo, GLsizei w, GLsizei h, GLenum fmt, GLenum type, const void* data));
CK_GL_FN(void, glTexParameteri, (GLenum target, GLenum name, GLint v));
CK_GL_FN(void, glActiveTexture, (GLenum unit));
CK_GL_FN(void, glGenerateMipmap, (GLenum target));
CK_GL_FN(void, glGetTexImage, (GLenum target, GLint level, GLenum fmt, GLenum type, void* data));
CK_GL_FN(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count));
CK_GL_FN(void, glDrawElements, (GLenum mode, GLsizei count, GLenum type, const void* indices));
#undef CK_GL_FN

bool glLoad(void* (*proc)(const char*)) {
    if (!proc) return false;
    #define CK_LD(fn) fn = (decltype(fn))proc(#fn)
    CK_LD(glViewport); CK_LD(glClearColor); CK_LD(glClear); CK_LD(glEnable); CK_LD(glDisable);
    CK_LD(glBlendFunc); CK_LD(glDepthFunc); CK_LD(glDepthMask); CK_LD(glCullFace); CK_LD(glFrontFace);
    CK_LD(glPolygonMode); CK_LD(glLineWidth); CK_LD(glScissor); CK_LD(glGetString); CK_LD(glGetError);
    CK_LD(glReadPixels); CK_LD(glPixelStorei); CK_LD(glGetIntegerv);
    CK_LD(glGenVertexArrays); CK_LD(glDeleteVertexArrays); CK_LD(glBindVertexArray);
    CK_LD(glGenBuffers); CK_LD(glDeleteBuffers); CK_LD(glBindBuffer); CK_LD(glBufferData); CK_LD(glBufferSubData);
    CK_LD(glVertexAttribPointer); CK_LD(glEnableVertexAttribArray);
    CK_LD(glCreateShader); CK_LD(glShaderSource); CK_LD(glCompileShader); CK_LD(glGetShaderiv);
    CK_LD(glGetShaderInfoLog); CK_LD(glDeleteShader);
    CK_LD(glCreateProgram); CK_LD(glAttachShader); CK_LD(glLinkProgram); CK_LD(glGetProgramiv);
    CK_LD(glGetProgramInfoLog); CK_LD(glDeleteProgram); CK_LD(glUseProgram); CK_LD(glGetUniformLocation);
    CK_LD(glUniform1f); CK_LD(glUniform2f); CK_LD(glUniform3f); CK_LD(glUniform4f); CK_LD(glUniform1i);
    CK_LD(glUniform3fv); CK_LD(glUniform4fv); CK_LD(glUniformMatrix4fv);
    CK_LD(glGenTextures); CK_LD(glDeleteTextures); CK_LD(glBindTexture); CK_LD(glTexImage2D);
    CK_LD(glTexSubImage2D); CK_LD(glTexParameteri); CK_LD(glActiveTexture); CK_LD(glGenerateMipmap);
    CK_LD(glDrawArrays); CK_LD(glDrawElements); CK_LD(glGetTexImage);
    #undef CK_LD
    // kritik fonksiyonlar var mi?
    if (!glCreateShader || !glGenBuffers || !glDrawArrays) return false;
    return true; }
std::string glVersionString() {
    if (!glGetString) return "?";
    const GLubyte* v = glGetString(0x1F02 /*GL_VERSION*/);
    const GLubyte* r = glGetString(0x1F01 /*GL_RENDERER*/);
    return v ? ck::fmt("%s | %s", (const char*)v, r ? (const char*)r : "?") : "?"; }
} // namespace ckgl

namespace ck {
using namespace ckgl;
static Window* g_loadWin = nullptr;

// ------------------------------------------------------------
struct RenderImpl {
    // shaderlar
    unsigned prgColor = 0, prgTex = 0;
    GLint uColorMVP = -1;
    GLint uTexMVP = -1, uTexTex = -1;
    // VAO/VBO
    unsigned vaoColor = 0, vboColor = 0;
    unsigned vaoTex = 0, vboTex = 0;
    // batch verileri (pos3 + col4) ve (pos3 + uv2 + col4)
    std::vector<float> colVerts;    // 3D + 2D dolgu/cizgi
    unsigned colMode = 0;           // GL_TRIANGLES / GL_LINES
    std::vector<float> texVerts;
    unsigned texBound = 0;
    bool hasCol = false, hasTex = false;
    bool depthOn = true;
    // kamera
    Mat4 vp;
};

static unsigned compileShader(GLenum type, const char* src, std::string& err) {
    unsigned sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]; GLsizei n = 0;
        glGetShaderInfoLog(sh, sizeof(log) - 1, &n, log);
        log[n] = 0;
        err = log;
        glDeleteShader(sh);
        return 0; }
    return sh; }

static unsigned linkProgram(const char* vs, const char* fs, std::string& err) {
    unsigned v = compileShader(GL_VERTEX_SHADER, vs, err);
    if (!v) return 0;
    unsigned f = compileShader(GL_FRAGMENT_SHADER, fs, err);
    if (!f) { glDeleteShader(v); return 0; }
    unsigned p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]; GLsizei n = 0;
        glGetProgramInfoLog(p, sizeof(log) - 1, &n, log);
        log[n] = 0; err = log;
        glDeleteProgram(p);
        return 0; }
    return p; }

static const char* VS_COLOR =
    "#version 330 core\n"
    "layout(location=0) in vec3 aPos;\n"
    "layout(location=1) in vec4 aCol;\n"
    "uniform mat4 uMVP;\n"
    "out vec4 vCol;\n"
    "void main(){ vCol = aCol; gl_Position = uMVP * vec4(aPos,1.0); }";
static const char* FS_COLOR =
    "#version 330 core\n"
    "in vec4 vCol;\n"
    "out vec4 oCol;\n"
    "void main(){ oCol = vCol; }";
static const char* VS_TEX =
    "#version 330 core\n"
    "layout(location=0) in vec3 aPos;\n"
    "layout(location=1) in vec2 aUV;\n"
    "layout(location=2) in vec4 aCol;\n"
    "uniform mat4 uMVP;\n"
    "out vec2 vUV; out vec4 vCol;\n"
    "void main(){ vUV=aUV; vCol=aCol; gl_Position = uMVP * vec4(aPos,1.0); }";
static const char* FS_TEX =
    "#version 330 core\n"
    "in vec2 vUV; in vec4 vCol;\n"
    "uniform sampler2D uTex;\n"
    "out vec4 oCol;\n"
    "void main(){ vec4 t = texture(uTex, vUV); oCol = t * vCol; }";

// ------------------------------------------------------------
bool Renderer::init(Window& win) {
    shutdown();
    impl_ = new RenderImpl();
    RenderImpl* im = (RenderImpl*)impl_;
    g_loadWin = &win;
    if (!ckgl::glLoad([](const char* n) -> void* { return g_loadWin ? g_loadWin->glProcAddress(n) : nullptr; })) {
        logErr("GL 3.3 fonksiyonlari yuklenemedi");
        shutdown(); return false; }
    // derinlik/blend
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);          // kutu ciziminde cift yon
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // programlar
    std::string err;
    im->prgColor = linkProgram(VS_COLOR, FS_COLOR, err);
    if (!im->prgColor) { lastGLSLInfo = err; logErr(fmt("renk shader derlenemedi: %s", err.c_str())); shutdown(); return false; }
    im->prgTex = linkProgram(VS_TEX, FS_TEX, err);
    if (!im->prgTex) { lastGLSLInfo = err; logErr(fmt("doku shader derlenemedi: %s", err.c_str())); shutdown(); return false; }
    im->uColorMVP = glGetUniformLocation(im->prgColor, "uMVP");
    im->uTexMVP = glGetUniformLocation(im->prgTex, "uMVP");
    im->uTexTex = glGetUniformLocation(im->prgTex, "uTex");
    // VAO/VBO
    glGenVertexArrays(1, &im->vaoColor);
    glGenBuffers(1, &im->vboColor);
    glBindVertexArray(im->vaoColor);
    glBindBuffer(GL_ARRAY_BUFFER, im->vboColor);
    glBufferData(GL_ARRAY_BUFFER, 1 << 20, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 28, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 28, (void*)12);
    glGenVertexArrays(1, &im->vaoTex);
    glGenBuffers(1, &im->vboTex);
    glBindVertexArray(im->vaoTex);
    glBindBuffer(GL_ARRAY_BUFFER, im->vboTex);
    glBufferData(GL_ARRAY_BUFFER, 1 << 20, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 36, (void*)12);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 36, (void*)20);
    glBindVertexArray(0);
    logOk(fmt("GL hazır: %s", glVersionString().c_str()));
    return true; }

void Renderer::shutdown() {
    if (!impl_) return;
    RenderImpl* im = (RenderImpl*)impl_;
    if (im->prgColor) glDeleteProgram(im->prgColor);
    if (im->prgTex) glDeleteProgram(im->prgTex);
    if (im->vaoColor) { glDeleteVertexArrays(1, &im->vaoColor); glDeleteBuffers(1, &im->vboColor); }
    if (im->vaoTex) { glDeleteVertexArrays(1, &im->vaoTex); glDeleteBuffers(1, &im->vboTex); }
    delete im; impl_ = nullptr; }

// ---- kamera ----
void Renderer::setCamera3D(const Vec3& pos, const Vec3& rotDeg, float fovDeg) {
    Mat4 T = Mat4::translate(Vec3(0, 0, 0));
    Vec3 fwd = Vec3(0, 0, -1);
    // yaw (y), pitch (x)
    float ry = rotDeg.y * (float)M_PI / 180.0f, rx = rotDeg.x * (float)M_PI / 180.0f;
    Vec3 dir(cosf(ry) * cosf(rx), sinf(rx), -sinf(ry) * cosf(rx));
    Vec3 at = pos + dir;
    view_ = Mat4::lookAt(pos, at, Vec3(0, 1, 0));
    proj_ = Mat4::perspective(fovDeg, vpH_ > 0 ? (float)vpW_ / vpH_ : 1.6f, 0.1f, 4096.0f);
    RenderImpl* im = (RenderImpl*)impl_;
    im->vp = proj_ * view_;
    frustum_.fromVP(im->vp);
    is3D_ = true; }
void Renderer::setCameraOrbit(const Vec3& eye, const Vec3& target, float fovDeg) {
    view_ = Mat4::lookAt(eye, target, Vec3(0, 1, 0));
    proj_ = Mat4::perspective(fovDeg, vpH_ > 0 ? (float)vpW_ / vpH_ : 1.6f, 0.1f, 8192.0f);
    RenderImpl* im = (RenderImpl*)impl_;
    im->vp = proj_ * view_;
    frustum_.fromVP(im->vp);
    is3D_ = true; }
void Renderer::setCamera2D(float camX, float camY, float zoom) {
    cam2Dx_ = camX; cam2Dy_ = camY; cam2Dzoom_ = zoom > 0.05f ? zoom : 0.05f;
    float hw = vpW_ * 0.5f / cam2Dzoom_, hh = vpH_ * 0.5f / cam2Dzoom_;
    proj_ = Mat4::ortho(camX - hw, camX + hw, camY + hh, camY - hh, -1024, 1024);
    view_ = Mat4::identity();
    RenderImpl* im = (RenderImpl*)impl_;
    im->vp = proj_;
    frustum_.fromVP(im->vp);
    is3D_ = false; }
void Renderer::setViewport(int w, int h) {
    vpW_ = w; vpH_ = h;
    glViewport(0, 0, w, h); }
void Renderer::setViewport(int x, int y, int w, int h) {
    vpW_ = w; vpH_ = h;
    glViewport(x, std::max(0, y), w, h); }
void Renderer::setDepthTest(bool on) {
    if (on) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST); }
void Renderer::setClearColor(float r, float g, float b) {
    clearColor_[0] = r; clearColor_[1] = g; clearColor_[2] = b;
    glClearColor(r, g, b, 1.0f); }
Vec2 Renderer::toScreen2D(const Vec2& world) const {
    float hw = vpW_ * 0.5f / cam2Dzoom_, hh = vpH_ * 0.5f / cam2Dzoom_;
    return Vec2((world.x - cam2Dx_) * cam2Dzoom_ + vpW_ * 0.5f,
                (world.y - cam2Dy_) * cam2Dzoom_ + vpH_ * 0.5f); }

// ---- cerceve ----
void Renderer::begin(bool clearDepth) {
    RenderImpl* im = (RenderImpl*)impl_;
    glClearColor(clearColor_[0], clearColor_[1], clearColor_[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | (clearDepth ? GL_DEPTH_BUFFER_BIT : 0));
    im->colVerts.clear(); im->texVerts.clear();
    im->hasCol = false; im->hasTex = false;
    stats.drawCalls = 0; stats.verts = 0; stats.drawn = 0; stats.culled = 0; stats.tris = 0; }

void Renderer::setWireframe(bool on) {
    if (wire_ == on) return;
    wire_ = on;
    flushAll();   // mod degismeden once bekleyenler eski modda bitsin
    glPolygonMode(GL_FRONT_AND_BACK, on ? GL_LINE : GL_FILL); }
void Renderer::end() {
    flushColor(); flushTex(0); }
void Renderer::flushAll() {
    flushColor(); flushTex(0); }

// ---- batch ic aksam ----
bool Renderer::flushIfNeeded(size_t vertCount) {
    RenderImpl* im = (RenderImpl*)impl_;
    return im->colVerts.size() + vertCount * 7 > (1 << 20) / 4; }

void Renderer::flushColor() {
    RenderImpl* im = (RenderImpl*)impl_;
    if (im->colVerts.empty()) return;
    glUseProgram(im->prgColor);
    glUniformMatrix4fv(im->uColorMVP, 1, GL_FALSE, im->vp.m);
    glBindVertexArray(im->vaoColor);
    glBindBuffer(GL_ARRAY_BUFFER, im->vboColor);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(im->colVerts.size() * 4), im->colVerts.data(), GL_STREAM_DRAW);
    glDrawArrays(im->colMode, 0, (GLint)(im->colVerts.size() / 7));
    stats.drawCalls++; stats.verts += (int)(im->colVerts.size() / 7);
    im->colVerts.clear(); im->hasCol = false; }
void Renderer::flushTex(unsigned tex) {
    RenderImpl* im = (RenderImpl*)impl_;
    if (im->texVerts.empty()) return;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, im->texBound);
    glUseProgram(im->prgTex);
    glUniform1i(im->uTexTex, 0);
    glUniformMatrix4fv(im->uTexMVP, 1, GL_FALSE, im->vp.m);
    glBindVertexArray(im->vaoTex);
    glBindBuffer(GL_ARRAY_BUFFER, im->vboTex);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(im->texVerts.size() * 4), im->texVerts.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLint)(im->texVerts.size() / 9));
    stats.drawCalls++; stats.verts += (int)(im->texVerts.size() / 9);
    im->texVerts.clear(); im->hasTex = false; }

void Renderer::batchQuad3D(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& col) {
    if (flushIfNeeded(6)) flushColor();
    RenderImpl* im = (RenderImpl*)impl_;
    if (!im->hasCol || im->colMode != GL_TRIANGLES) flushColor();
    im->hasCol = true; im->colMode = GL_TRIANGLES;
    float* v;
    im->colVerts.resize(im->colVerts.size() + 42);
    v = &im->colVerts[im->colVerts.size() - 42];
    const Vec3* q[4] = { &a, &b, &c, &d };
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; ++i) {
        const Vec3& p = *q[idx[i]];
        v[i * 7 + 0] = p.x; v[i * 7 + 1] = p.y; v[i * 7 + 2] = p.z;
        v[i * 7 + 3] = col.r; v[i * 7 + 4] = col.g; v[i * 7 + 5] = col.b; v[i * 7 + 6] = col.a; } }
void Renderer::batchTri3D(const Vec3& a, const Vec3& b, const Vec3& c, const Color& col) {
    if (flushIfNeeded(3)) flushColor();
    RenderImpl* im = (RenderImpl*)impl_;
    if (!im->hasCol || im->colMode != GL_TRIANGLES) flushColor();
    im->hasCol = true; im->colMode = GL_TRIANGLES;
    float* v;
    im->colVerts.resize(im->colVerts.size() + 21);
    v = &im->colVerts[im->colVerts.size() - 21];
    const Vec3* q[3] = { &a, &b, &c };
    for (int i = 0; i < 3; ++i) {
        v[i*7+0] = q[i]->x; v[i*7+1] = q[i]->y; v[i*7+2] = q[i]->z;
        v[i*7+3] = col.r; v[i*7+4] = col.g; v[i*7+5] = col.b; v[i*7+6] = col.a; } }
void Renderer::batchLine3D(const Vec3& a, const Vec3& b, const Color& col) {
    RenderImpl* im = (RenderImpl*)impl_;
    if (flushIfNeeded(2)) flushColor();
    if (!im->hasCol || im->colMode != GL_LINES) flushColor();
    im->hasCol = true; im->colMode = GL_LINES;
    float* v;
    im->colVerts.resize(im->colVerts.size() + 14);
    v = &im->colVerts[im->colVerts.size() - 14];
    const Vec3* q[2] = { &a, &b };
    for (int i = 0; i < 2; ++i) {
        v[i*7+0] = q[i]->x; v[i*7+1] = q[i]->y; v[i*7+2] = q[i]->z;
        v[i*7+3] = col.r; v[i*7+4] = col.g; v[i*7+5] = col.b; v[i*7+6] = col.a; } }

void Renderer::batchQuad2D(float x0, float y0, float x1, float y1, const Color& col) {
    batchQuad3D(Vec3(x0, y0, 0), Vec3(x1, y0, 0), Vec3(x1, y1, 0), Vec3(x0, y1, 0), col); }
void Renderer::batchLine2D(float x1, float y1, float x2, float y2, const Color& col) {
    batchLine3D(Vec3(x1, y1, 0), Vec3(x2, y2, 0), col); }
void Renderer::batchQuad2DUV(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, const Color& col, unsigned tex) {
    RenderImpl* im = (RenderImpl*)impl_;
    if (!im) return;
    flushColor();
    struct V { float x, y, z, u, v, r, g, b, a; };
    V q[4] = { {x0,y0,0,u0,v0,col.r,col.g,col.b,col.a}, {x1,y0,0,u1,v0,col.r,col.g,col.b,col.a},
               {x1,y1,0,u1,v1,col.r,col.g,col.b,col.a}, {x0,y1,0,u0,v1,col.r,col.g,col.b,col.a} };
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    float v[54];
    for (int i = 0; i < 6; ++i) {
        const V& s = q[idx[i]];
        v[i*9+0]=s.x; v[i*9+1]=s.y; v[i*9+2]=s.z; v[i*9+3]=s.u; v[i*9+4]=s.v;
        v[i*9+5]=s.r; v[i*9+6]=s.g; v[i*9+7]=s.b; v[i*9+8]=s.a; }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUseProgram(im->prgTex);
    glUniform1i(im->uTexTex, 0);
    glUniformMatrix4fv(im->uTexMVP, 1, GL_FALSE, im->vp.m);
    glBindVertexArray(im->vaoTex);
    glBindBuffer(GL_ARRAY_BUFFER, im->vboTex);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(v), v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    stats.drawCalls++; stats.verts += 6; }

// ---- 3D cizim ----
void Renderer::drawBox(const Vec3& pos, const Vec3& size, const Vec3& rotDeg, const Color& c) {
    stats.tris += 12;   // kutu = 12 ucgen
    Vec3 h = size * 0.5f;
    Vec3 pts[8] = {
        Vec3(-h.x,-h.y,-h.z), Vec3(+h.x,-h.y,-h.z), Vec3(+h.x,+h.y,-h.z), Vec3(-h.x,+h.y,-h.z),
        Vec3(-h.x,-h.y,+h.z), Vec3(+h.x,-h.y,+h.z), Vec3(+h.x,+h.y,+h.z), Vec3(-h.x,+h.y,+h.z) };
    Mat4 R = Mat4::rotXYZ(rotDeg);
    for (auto& p : pts) p = R.mulPoint(p) + pos;
    static const int faces[6][4] = { {0,1,2,3},{4,5,6,7},{0,1,5,4},{2,3,7,6},{1,2,6,5},{3,0,4,7} };
    static const float shade[6] = { 1.0f, 0.62f, 0.85f, 0.72f, 0.9f, 0.8f };
    for (int i = 0; i < 6; ++i) {
        Color fc(c.r * shade[i], c.g * shade[i], c.b * shade[i], c.a);
        batchQuad3D(pts[faces[i][0]], pts[faces[i][1]], pts[faces[i][2]], pts[faces[i][3]], fc); } }
void Renderer::drawBoxWire(const Vec3& pos, const Vec3& size, const Vec3& rotDeg, const Color& c, float lineWidth) {
    Vec3 h = size * 0.5f;
    Vec3 pts[8] = {
        Vec3(-h.x,-h.y,-h.z), Vec3(+h.x,-h.y,-h.z), Vec3(+h.x,+h.y,-h.z), Vec3(-h.x,+h.y,-h.z),
        Vec3(-h.x,-h.y,+h.z), Vec3(+h.x,-h.y,+h.z), Vec3(+h.x,+h.y,+h.z), Vec3(-h.x,+h.y,+h.z) };
    Mat4 R = Mat4::rotXYZ(rotDeg);
    for (auto& p : pts) p = R.mulPoint(p) + pos;
    static const int edges[12][2] = { {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7} };
    for (auto& e : edges) batchLine3D(pts[e[0]], pts[e[1]], c); }
void Renderer::drawAABBWire(const AABB& b, const Color& c, float lineWidth) {
    drawBoxWire(b.center(), b.size(), Vec3(), c, lineWidth); }
void Renderer::drawLine3D(const Vec3& a, const Vec3& b, const Color& c) { batchLine3D(a, b, c); }
void Renderer::drawGrid(float extent, float step, const Color& c) {
    Color minor = Color(c.r, c.g, c.b, c.a * 0.5f);
    for (float i = -extent; i <= extent + 0.01f; i += step) {
        bool major = fmodf(fabsf(i), step * 5.0f) < 0.01f;
        batchLine3D(Vec3(i, 0, -extent), Vec3(i, 0, extent), major ? c : minor);
        batchLine3D(Vec3(-extent, 0, i), Vec3(extent, 0, i), major ? c : minor); } }
void Renderer::drawTri2D(float ax, float ay, float bx, float by, float cx, float cy, const Color& col) {
    RenderImpl* im = (RenderImpl*)impl_;
    if (flushIfNeeded(3)) flushColor();
    if (!im->hasCol || im->colMode != GL_TRIANGLES) flushColor();
    im->hasCol = true; im->colMode = GL_TRIANGLES;
    const float v[] = { ax, ay, 0, col.r, col.g, col.b, col.a,
                        bx, by, 0, col.r, col.g, col.b, col.a,
                        cx, cy, 0, col.r, col.g, col.b, col.a };
    im->colVerts.insert(im->colVerts.end(), v, v + 21); }

void Renderer::drawPlaneY(const float y, float extent, const Color& c) {
    batchQuad3D(Vec3(-extent, y, -extent), Vec3(extent, y, -extent), Vec3(extent, y, extent), Vec3(-extent, y, extent), c); }

void Renderer::drawRect2D(float x, float y, float w, float h, const Color& c) {
    batchQuad2D(x, y, x + w, y + h, c); }
void Renderer::drawRectOutline2D(float x, float y, float w, float h, const Color& c, float t) {
    drawRect2D(x, y, w, t, c); drawRect2D(x, y + h - t, w, t, c);
    drawRect2D(x, y, t, h, c); drawRect2D(x + w - t, y, t, h, c); }
void Renderer::drawLine2D(float x1, float y1, float x2, float y2, const Color& c) { batchLine2D(x1, y1, x2, y2, c); }
void Renderer::drawSprite2D(const RTexture& tex, float x, float y, float w, float h, const Color& tint) {
    stats.tris += 2;
    drawSpriteRect2D(tex, x, y, w, h, 0, 0, 1, 1, tint); }
void Renderer::drawSpriteRect2D(const RTexture& tex, float x, float y, float w, float h,
                                float u0, float v0, float u1, float v1, const Color& tint) {
    if (!tex.valid) return;
    batchQuad2DUV(x, y, x + w, y + h, u0, v0, u1, v1, tint, tex.id); }
void Renderer::clipBegin(const Rect& r) {
    flushColor(); flushTex(0);
    glEnable(GL_SCISSOR_TEST);
    glScissor(r.x, vpH_ - r.y - r.h, r.w, r.h); }
void Renderer::clipEnd() {
    flushColor(); flushTex(0);
    glDisable(GL_SCISSOR_TEST); }

// ---- doku ----
RTexture Renderer::textureLoadPNG(const u8* data, size_t n) {
    RTexture t;
    if (!data || n < 8) return t;
    int w = 0, h = 0, comp = 0;
    stbi_uc* img = stbi_load_from_memory(data, (int)n, &w, &h, &comp, 4);
    if (!img) return t;
    t = textureCreateRGBA(w, h, img);
    stbi_image_free(img);
    return t; }
RTexture Renderer::textureCreateRGBA(int w, int h, const u8* rgba) {
    RTexture t;
    if (w <= 0 || h <= 0 || !rgba) return t;
    glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    // retro: en yakin komşu (pixel snap)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    t.w = w; t.h = h; t.valid = true;
    return t; }
void Renderer::updateTextureRGBA(const RTexture& t, const u8* rgba) {
    if (!t.valid) return;
    glBindTexture(GL_TEXTURE_2D, t.id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, t.w, t.h, GL_RGBA, GL_UNSIGNED_BYTE, rgba); }
void Renderer::textureFree(RTexture& t) {
    if (t.valid && t.id) { glDeleteTextures(1, &t.id); t.id = 0; t.valid = false; } }

// ---- font ----
bool Renderer::loadEmbeddedFonts() {
    ResItem metrics;
    if (!resFind("fonts/crank_fonts.json", metrics)) return false;
    std::string mj((const char*)metrics.data, metrics.len);
    JVal root; std::string err;
    if (!jsonParse(mj, root, &err)) { logErr(fmt("font metrics hatasi: %s", err.c_str())); return false; }
    const JVal* fonts = root.find("fonts");
    if (!fonts) return false;
    int okCount = 0;
    for (auto& kv : fonts->obj) {
        std::string name = kv.first;
        ResItem png;
        if (!resFind("fonts/" + name + ".png", png)) continue;
        std::string mstr = jsonDump(kv.second, false);
        if (fontAddPNG(name, png.data, png.len, mstr)) okCount++; }
    return okCount > 0; }
bool Renderer::fontAdd(const std::string& id, const RFont& f) { fonts_[id] = f; return f.valid(); }
bool Renderer::fontAddPNG(const std::string& id, const u8* png, size_t n, const std::string& metricsJson) {
    RFont f;
    RTexture tex = textureLoadPNG(png, n);
    if (!tex.valid) { logWarn(fmt("font atlas yuklenemedi: %s", id.c_str())); return false; }
    // atlas: beyaz glif + alpha; 2D piksel cizimle uyum
    JVal metrics; std::string jerr;
    if (!jsonParse(metricsJson, metrics, &jerr)) {
        logWarn(fmt("font metrics bozuk (%s): %s", id.c_str(), jerr.c_str())); return false; }
    const JVal* jpx = metrics.find("px");
    const JVal* jlh = metrics.find("lineHeight");
    const JVal* jby = metrics.find("baseY");
    const JVal* jmono = metrics.find("mono");
    const JVal* jbold = metrics.find("bold");
    if (jpx) f.px = (int)jpx->asNum();
    if (jlh) f.lineHeight = (int)jlh->asNum();
    if (jby) f.baseY = (int)jby->asNum();
    if (jmono) f.mono = jmono->asBool();
    if (jbold) f.bold = jbold->asBool();
    f.atlas = tex;
    const JVal* gl = metrics.find("glyphs");
    if (gl && gl->type == JVal::JObj) {
        for (auto& kv : gl->obj) {
            int code = toLong(kv.first, -1);
            if (code < 0 || code > 255) continue;
            const JVal& g = kv.second;
            const JVal* jx = g.find("x"); const JVal* jy = g.find("y");
            const JVal* jw = g.find("w"); const JVal* jh = g.find("h");
            const JVal* joxx = g.find("ox"); const JVal* joy = g.find("oy");
            const JVal* jadv = g.find("adv");
            if (!jx || !jy || !jw || !jh) continue;
            RFontGlyph& G = f.glyphs[code];
            float aw = (float)tex.w, ah = (float)tex.h;
            float gx = (float)jx->asNum(), gy = (float)jy->asNum();
            float gw = (float)jw->asNum(), gh = (float)jh->asNum();
            G.u0 = gx / aw; G.v0 = gy / ah; G.u1 = (gx + gw) / aw; G.v1 = (gy + gh) / ah;
            G.w = (int)gw; G.h = (int)gh;
            G.ox = joxx ? (int)joxx->asNum() : 0;
            G.oy = joy ? (int)joy->asNum() : 0;
            G.advance = jadv ? (int)jadv->asNum() : G.w; } }
    fonts_[id] = f;
    return true; }
const RFont* Renderer::font(const std::string& id) const {
    auto it = fonts_.find(id);
    return it == fonts_.end() ? nullptr : &it->second; }
std::vector<std::string> Renderer::fontIds() const {
    std::vector<std::string> out; for (auto& kv : fonts_) out.push_back(kv.first); return out; }

// turkce/extended harf -> atlas'taki latin1 karsiligi (eski motor yaklasimi)
static unsigned foldGlyph(unsigned cp) {
    if (cp < 256) return cp;
    switch (cp) {
        case 0xC7: return 'C'; case 0xE7: return 'c';   // Ç ç
        case 0x11E: return 'G'; case 0x11F: return 'g'; // Ğ ğ
        case 0x130: return 'I'; case 0x131: return 'i'; // İ ı
        case 0xD6: return 'O';  case 0xF6: return 'o';  // Ö ö
        case 0x15E: return 'S'; case 0x15F: return 's'; // Ş ş
        case 0xDC: return 'U';  case 0xFC: return 'u';  // Ü ü
        default: return '?'; } }

static unsigned utf8Next(const std::string& s, size_t& i) {
    unsigned char c = (unsigned char)s[i++];
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0 && i < s.size()) return ((c & 31) << 6) | (s[i++] & 63);
    if ((c & 0xF0) == 0xE0 && i + 1 < s.size()) {
        unsigned v = ((c & 15) << 12) | ((s[i] & 63) << 6) | (s[i+1] & 63); i += 2; return v; }
    if ((c & 0xF8) == 0xF0 && i + 2 < s.size()) {
        unsigned v = ((c & 7) << 18) | ((s[i] & 63) << 12) | ((s[i+1] & 63) << 6) | (s[i+2] & 63); i += 3; return v; }
    return c; }

Vec2 Renderer::textSize(const std::string& fontId, const std::string& text, float scale) {
    const RFont* f = font(fontId);
    if (!f) return Vec2(0, f ? 0 : (float)(scale * 14));
    float wsum = 0;
    size_t i = 0;
    while (i < text.size()) {
        unsigned cp = utf8Next(text, i);
        if (cp == '\n') continue;
        unsigned g = foldGlyph(cp);
        wsum += f->glyphs[g].advance * scale; }
    return Vec2(wsum, (float)f->lineHeight * scale); }

Vec2 Renderer::drawText2D(const std::string& fontId, float x, float y, const std::string& text,
                          const Color& c, float scale, int align) {
    const RFont* f = font(fontId);
    if (!f) return Vec2(x, y);
    Vec2 sz = textSize(fontId, text, scale);
    if (align == CK_ALIGN_CENTER) x -= sz.x * 0.5f;
    else if (align == CK_ALIGN_RIGHT) x -= sz.x;
    float cx = x;
    flushColor();
    RenderImpl* im = (RenderImpl*)impl_;
    size_t i = 0;
    while (i < text.size()) {
        unsigned cp = utf8Next(text, i);
        if (cp == '\n') { cx = x; y += f->lineHeight * scale; continue; }
        unsigned g = foldGlyph(cp);
        const RFontGlyph& G = f->glyphs[g];
        if (G.w > 0) {
            float gx = cx + G.ox * scale, gy = y + G.oy * scale;
            batchQuad2DUV(gx, gy, gx + G.w * scale, gy + G.h * scale,
                          G.u0, G.v0, G.u1, G.v1, c, f->atlas.id); }
        cx += G.advance * scale; }
    return Vec2(cx, y + f->lineHeight * scale); }
void Renderer::drawTextShadow(const std::string& fontId, float x, float y, const std::string& text,
                              const Color& c, int align, float scale) {
    drawText2D(fontId, x + scale, y + scale, text, Color(0, 0, 0, c.a * 0.8f), scale, align);
    drawText2D(fontId, x, y, text, c, scale, align); }

// ---- ekran goruntusu ----
static void stbiWriteFunc(void* ctx, void* data, int size) {
    fwrite(data, 1, (size_t)size, (FILE*)ctx); }
bool Renderer::screenshot(const std::string& pngPath) {
    if (!impl_) return false;
    int w = vpW_, h = vpH_;
    std::vector<u8> px((size_t)w * h * 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    // dikey cevir
    for (int y = 0; y < h / 2; ++y) {
        int a = y * w * 4, b = (h - 1 - y) * w * 4;
        for (int i = 0; i < w * 4; ++i) std::swap(px[a + i], px[b + i]); }
    FILE* f = fopen(pngPath.c_str(), "wb");
    if (!f) return false;
    bool ok = stbi_write_png_to_func(stbiWriteFunc, f, w, h, 4, px.data(), w * 4) != 0;
    fclose(f);
    return ok; }

} // namespace ck
