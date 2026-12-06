// ============================================================
//  CRANK ENGINE - Renderer (OpenGL 3.3 core)
//  - frustum culling (VSD: bakmayan yerler cizilmez)
//  - 2D/3D cizim, sprite, kutu, grid, gizmo
//  - GoldSrc tarzi 1-bit bitmaps font (fazla kook, VGUI hissi)
// ============================================================
#pragma once
#include "crank_core.h"
#include "crank_gl.h"
#include "crank_winx.h"

namespace ck {

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    Color() {}
    Color(float R, float G, float B, float A = 1.0f) : r(R), g(G), b(B), a(A) {}
    static Color fromHex(unsigned hex, float A = 1.0f) {
        return Color(((hex >> 16) & 255) / 255.0f, ((hex >> 8) & 255) / 255.0f, (hex & 255) / 255.0f, A); }
    static Color fromRGBi(int R, int G, int B, int A = 255) {
        return Color(R / 255.0f, G / 255.0f, B / 255.0f, A / 255.0f); }
    bool operator==(const Color& o) const { return r==o.r && g==o.g && b==o.b && a==o.a; }
    bool operator!=(const Color& o) const { return !(*this == o); }
};

struct RTexture { unsigned id = 0; int w = 0, h = 0; bool valid = false; };

struct RFontGlyph {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    int w = 0, h = 0, ox = 0, oy = 0, advance = 0;
};

struct RFont {
    RTexture atlas;
    int px = 12, lineHeight = 15, baseY = 10;
    bool mono = false, bold = false;
    RFontGlyph glyphs[256];   // latin1 + temel utf8 baytlari
    float advanceOf(unsigned char c) const { return glyphs[c].advance; }
    bool valid() const { return atlas.valid; }
};

enum TextAlign { CK_ALIGN_LEFT = 0, CK_ALIGN_CENTER = 1, CK_ALIGN_RIGHT = 2 };

struct RenderStats {
    int drawCalls = 0, verts = 0, culled = 0, drawn = 0, tris = 0;
    double lastMs = 0;
};

class Renderer {
public:
    bool init(Window& win);            // GL yukle + derleyici programlar
    void shutdown();

    // ---- kamera ----
    void setCamera3D(const Vec3& pos, const Vec3& rotDeg, float fovDeg); // FPS kamera
    void setCameraOrbit(const Vec3& eye, const Vec3& target, float fovDeg);
    void setCamera2D(float camX, float camY, float zoom);                // piksel merkezli
    void setViewport(int w, int h);
    void setViewport(int x, int y, int w, int h);   // sol-ust kaynakli (GL y-flip ic)
    void setClearColor(float r, float g, float b);
    void setDepthTest(bool on);
    // 2D koordinat -> dunya piksel (camera2D)
    Vec2 toScreen2D(const Vec2& world) const;

    // ---- cerceve ----
    void begin(bool clearDepth = true);
    void end();
    void flushAll();   // bekleyen toplu isleri mevcut kamera ile bitir (kamera degismeden once cagir)
    void setWireframe(bool on);          // tel kafes: cokgenler cizgi olarak (triangle gorme)
    bool wireframe() const { return wire_; }

    // ---- 3D ----
    void drawBox(const Vec3& pos, const Vec3& size, const Vec3& rotDeg, const Color& c);
    void drawBoxWire(const Vec3& pos, const Vec3& size, const Vec3& rotDeg, const Color& c, float lineWidth = 1.0f);
    void drawAABBWire(const AABB& b, const Color& c, float lineWidth = 1.0f);
    void drawLine3D(const Vec3& a, const Vec3& b, const Color& c);
    void drawTri2D(float ax, float ay, float bx, float by, float cx, float cy, const Color& col);
    void drawGrid(float extent, float step, const Color& c);
    void drawPlaneY(const float y, float extent, const Color& c); // yer duzlemi

    // ---- 2D (piksel; origin sol-ust) ----
    void drawRect2D(float x, float y, float w, float h, const Color& c);
    void drawRectOutline2D(float x, float y, float w, float h, const Color& c, float t = 1.0f);
    void drawLine2D(float x1, float y1, float x2, float y2, const Color& c);
    void drawSprite2D(const RTexture& tex, float x, float y, float w, float h, const Color& tint = {1, 1, 1, 1});
    void drawSpriteRect2D(const RTexture& tex, float x, float y, float w, float h,
                          float u0, float v0, float u1, float v1, const Color& tint = {1, 1, 1, 1});
    void clipBegin(const Rect& r);   // UI scissor
    void clipEnd();

    // ---- font / metin ----
    bool loadEmbeddedFonts();                                  // libcrank_res'tan fontlari yukle
    bool fontAdd(const std::string& id, const RFont& f);      // pisirilmis atlas kaydet
    bool fontAddPNG(const std::string& id, const u8* png, size_t n, const std::string& metricsJson);
    const RFont* font(const std::string& id) const;
    std::vector<std::string> fontIds() const;
    Vec2 textSize(const std::string& fontId, const std::string& text, float scale = 1.0f);
    Vec2 drawText2D(const std::string& fontId, float x, float y, const std::string& text,
                    const Color& c, float scale = 1.0f, int align = CK_ALIGN_LEFT);
    // pixel tabanli tam metin (retro hizalama)
    void drawTextShadow(const std::string& fontId, float x, float y, const std::string& text,
                        const Color& c = Color(1, 1, 1, 1), int align = CK_ALIGN_LEFT, float scale = 1.0f);

    // ---- doku ----
    RTexture textureLoadPNG(const u8* data, size_t n);      // stb_image (png/jpg/bmp/tga)
    RTexture textureCreateRGBA(int w, int h, const u8* rgba);
    void updateTextureRGBA(const RTexture& t, const u8* rgba);
    void textureFree(RTexture& t);

    // ---- ekran goruntusu (dogrulama/hata ayiklama) ----
    bool screenshot(const std::string& pngPath);

    // ---- culling ----
    const Frustum& frustum() const { return frustum_; }
    bool aabbVisible(const AABB& b) const { return frustum_.aabbVisible(b); }

    RenderStats stats;
    bool wire_ = false;   // tel kafes modu
    std::string lastGLSLInfo;

private:
    friend struct RenderImpl;
    void* impl_ = nullptr;      // ic durum (C++ ici)
    Frustum frustum_;
    Mat4 view_, proj_;
    int vpW_ = 0, vpH_ = 0;
    float clearColor_[4] = {0.11f, 0.13f, 0.10f, 1};
    float cam2Dx_ = 0, cam2Dy_ = 0, cam2Dzoom_ = 1;
    bool is3D_ = true;
    std::map<std::string, RFont> fonts_;
    bool flushIfNeeded(size_t vertCount);
    // batch API (impl ile)
    void batchQuad3D(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Color& col);
    void batchTri3D(const Vec3& a, const Vec3& b, const Vec3& c, const Color& col);
    void batchLine3D(const Vec3& a, const Vec3& b, const Color& col);
    void batchQuad2D(float x0, float y0, float x1, float y1, const Color& col);
    void batchQuad2DUV(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, const Color& col, unsigned tex);
    void batchLine2D(float x1, float y1, float x2, float y2, const Color& col);
    void flushColor();
    void flushTex(unsigned tex);
public:
    // cizim sirasi icin basit imzalar
    bool initialized() const { return impl_ != nullptr; }
};

// pisirilmis font isimleri
#define CK_FONT_UI    "ui"       // 13px Liberation Sans (VGUI stili)
#define CK_FONT_SMALL "small"    // 11px
#define CK_FONT_TITLE "title"    // 18px bold
#define CK_FONT_MONO  "mono"     // 13px DejaVu Sans Mono (kod editoru)
#define CK_FONT_HUGE  "huge"     // 26px bold (banner)

} // namespace ck
