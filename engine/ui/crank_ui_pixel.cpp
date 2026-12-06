// ============================================================
//  CRANK ENGINE - Piksel (resim) editoru widget
//  Kalem, silgi, doldur, renk secici, dikdortgen, undo, kaydet
// ============================================================
#include "crank_ui.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "../../vendor/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#include "../../vendor/stb_image_write.h"

namespace ck {

static void stbiWriteCB(void* ctx, void* data, int size) {
    fwrite(data, 1, (size_t)size, (FILE*)ctx); }

const Color* PixelEditor::palette() const {
    // klasik 16 renk palet (eski oyun editörleri)
    static Color pal[16] = {
        Color(0,0,0,255), Color::fromHex(0xFFFFFF), Color::fromHex(0xE05038), Color::fromHex(0xE0C040),
        Color::fromHex(0x60C060), Color::fromHex(0x40B0A0), Color::fromHex(0x5090D0), Color::fromHex(0xA060C0),
        Color::fromHex(0x906030), Color::fromHex(0xE8A070), Color::fromHex(0xD0D0C0), Color::fromHex(0x808070),
        Color::fromHex(0x508050), Color::fromHex(0x3060A0), Color::fromHex(0xFFB000), Color::fromHex(0x7B9A8F) };
    return pal; }

void PixelEditor::newCanvas(int w, int h, const Color& bg) {
    W = w; H = h;
    px.assign((size_t)W * H, bg);
    undo.clear();
    info = fmt("yeni %dx%d", w, h); }

bool PixelEditor::loadPNG(const u8* data, size_t n) {
    int w = 0, h = 0, comp = 0;
    stbi_uc* img = stbi_load_from_memory(data, (int)n, &w, &h, &comp, 4);
    if (!img) { info = "PNG/JPG yuklenemedi"; return false; }
    W = w; H = h;
    px.resize((size_t)W * H);
    for (int i = 0; i < W * H; ++i)
        px[i] = Color::fromRGBi(img[i*4], img[i*4+1], img[i*4+2], img[i*4+3]);
    stbi_image_free(img);
    undo.clear();
    info = fmt("yuklendi %dx%d", W, H);
    return true; }

bool PixelEditor::savePNG(const std::string& path) const {
    std::vector<u8> rgba((size_t)W * H * 4);
    for (int i = 0; i < W * H; ++i) {
        rgba[i*4+0] = (u8)(px[i].r * 255 + 0.5f);
        rgba[i*4+1] = (u8)(px[i].g * 255 + 0.5f);
        rgba[i*4+2] = (u8)(px[i].b * 255 + 0.5f);
        rgba[i*4+3] = (u8)(px[i].a * 255 + 0.5f); }
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = stbi_write_png_to_func(stbiWriteCB, f, W, H, 4, rgba.data(), W * 4) != 0;
    fclose(f);
    return ok; }

void PixelEditor::pushUndo() {
    undo = px;
    if (undo.size() > 4096 * 4096) undo.clear(); }
void PixelEditor::doUndo() {
    if (undo.empty()) { info = "undo yok"; return; }
    px = undo;
    info = "geri alindi"; }

Color PixelEditor::pickColor(int x, int y) const {
    if (x < 0 || y < 0 || x >= W || y >= H) return Color(0, 0, 0, 0);
    return px[(size_t)y * W + x]; }
void PixelEditor::setPixel(int x, int y, const Color& c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    px[(size_t)y * W + x] = c; }

void PixelEditor::floodFill(int x, int y, const Color& c) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    Color target = pickColor(x, y);
    if (target == c) return;
    std::vector<int> stack;
    stack.push_back(y * W + x);
    while (!stack.empty()) {
        int idx = stack.back(); stack.pop_back();
        int ix = idx % W, iy = idx / W;
        if (pickColor(ix, iy) != target) continue;
        setPixel(ix, iy, c);
        if (ix > 0) stack.push_back(idx - 1);
        if (ix < W - 1) stack.push_back(idx + 1);
        if (iy > 0) stack.push_back(idx - W);
        if (iy < H - 1) stack.push_back(idx + W); } }

void PixelEditor::draw(Renderer& r, Gui& gui, const Rect& area, WinInput& in) {
    if (isEmpty()) return;
    int grid = 0;
    // zoom: alana sigdir
    int zoom = std::max(1, std::min(area.w / W, area.h / (H + 40)));
    int cw = W * zoom, ch = H * zoom;
    int ox = area.x + (area.w - cw) / 2;
    int oy = area.y + 4;
    // arkaplan (satranç deseni: saydam bolge)
    r.drawRect2D((float)area.x, (float)area.y, (float)area.w, (float)area.h, Color::fromHex(0x2A3025));
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            Color c = px[(size_t)y * W + x];
            if (c.a < 0.05f) {
                bool alt = ((x / 2 + y / 2) % 2) == 0;
                c = alt ? Color::fromHex(0x353C2C) : Color::fromHex(0x2C3325); }
            r.drawRect2D((float)(ox + x * zoom), (float)(oy + y * zoom), (float)zoom, (float)zoom, c); }
    // dikdörtgen araci ön izleme
    if (tool == T_RECT && drawing) {
        int x0 = std::min(rectX0, rectX1), x1 = std::max(rectX0, rectX1);
        int y0 = std::min(rectY0, rectY1), y1 = std::max(rectY0, rectY1);
        for (int x = x0; x <= x1; ++x) {
            r.drawRectOutline2D((float)(ox + x * zoom), (float)(oy + y0 * zoom), (float)zoom, (float)zoom, brushColor, 1);
            r.drawRectOutline2D((float)(ox + x * zoom), (float)(oy + y1 * zoom), (float)zoom, (float)zoom, brushColor, 1); }
        for (int y = y0; y <= y1; ++y) {
            r.drawRectOutline2D((float)(ox + x0 * zoom), (float)(oy + y * zoom), (float)zoom, (float)zoom, brushColor, 1);
            r.drawRectOutline2D((float)(ox + x1 * zoom), (float)(oy + y * zoom), (float)zoom, (float)zoom, brushColor, 1); } }
    // kanvas cerceve
    r.drawRectOutline2D((float)ox, (float)oy, (float)cw, (float)ch, skin::BevelDark, 1);
    // fare etkilesimi
    Vec2 m = gui.mousePos();
    int mx = (int)((m.x - ox) / zoom), my = (int)((m.y - oy) / zoom);
    bool inside = mx >= 0 && my >= 0 && mx < W && my < H;
    if (inside) info = fmt("%dx%d  imlec: %d,%d  zoom: %dx", W, H, mx, my, zoom);
    bool lmb = gui.mouseDown(WMB_LEFT);
    if (gui.mousePressed(WMB_LEFT) && inside) {
        pushUndo();
        drawing = true;
        if (tool == T_PICKER) { brushColor = pickColor(mx, my); drawing = false; }
        else if (tool == T_FILL) { floodFill(mx, my, brushColor); drawing = false; }
        else if (tool == T_RECT) { rectX0 = rectX1 = mx; rectY0 = rectY1 = my; } }
    if (drawing && lmb && inside) {
        if (tool == T_PEN) {
            // cizgi arasi boslugu doldur
            if (lastX >= 0) {
                int steps = std::max(abs(mx - lastX), abs(my - lastY));
                for (int i = 0; i <= steps; ++i)
                    setPixel(lastX + (mx - lastX) * i / std::max(1, steps),
                             lastY + (my - lastY) * i / std::max(1, steps), brushColor); }
            else setPixel(mx, my, brushColor);
            lastX = mx; lastY = my; }
        else if (tool == T_ERASER) setPixel(mx, my, Color(0, 0, 0, 0));
        else if (tool == T_RECT) { rectX1 = mx; rectY1 = my; } }
    if (drawing && !lmb) {
        if (tool == T_RECT) {
            int x0 = std::min(rectX0, rectX1), x1 = std::max(rectX0, rectX1);
            int y0 = std::min(rectY0, rectY1), y1 = std::max(rectY0, rectY1);
            for (int x = x0; x <= x1; ++x) { setPixel(x, y0, brushColor); setPixel(x, y1, brushColor); }
            for (int y = y0; y <= y1; ++y) { setPixel(x0, y, brushColor); setPixel(x1, y, brushColor); } }
        drawing = false; lastX = lastY = -1; }
    if (!lmb) { lastX = lastY = -1; drawing = false; }
    // undo (Ctrl+Z)
    if ((gui.keyDown(WK_LCTRL) || gui.keyDown(WK_RCTRL)) && gui.keyPressed(WK_Z)) doUndo();
    // palet + arac cubugu (altta)
    int ty = area.y + area.h - 34;
    const Color* pal = palette();
    for (int i = 0; i < 16; ++i) {
        Rect pr(area.x + 4 + i * 20, ty, 18, 18);
        r.drawRect2D((float)pr.x, (float)pr.y, 18, 18, pal[i]);
        r.drawRectOutline2D((float)pr.x, (float)pr.y, 18, 18, brushColor == pal[i] ? skin::Accent : skin::BevelDark, 1);
        if (gui.mouseIn(pr) && gui.mousePressed(WMB_LEFT)) { brushColor = pal[i]; } }
    Rect infoRect(area.x + area.w - 200, ty, 196, 18);
    r.drawText2D(CK_FONT_SMALL, (float)infoRect.x, (float)(infoRect.y + 3), info, skin::TextDim); }

} // namespace ck
