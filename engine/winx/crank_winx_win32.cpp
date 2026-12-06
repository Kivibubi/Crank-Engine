// ============================================================
//  CRANK ENGINE - WINX (Windows/win32 implementasyonu)
//  opengl32.dll ve user32/kernel32 sistem DLL'leriyle calisir;
//  harici bagimlilik yoktur. Bu dosya yalnizca Windows'ta
//  derlenir (#ifdef _WIN32) - Linux derlemesine dahil degildir.
// ============================================================
#ifdef _WIN32
#include "crank_winx.h"

namespace ck {

// opengl32 fonksiyon isaretcileri (LoadLibrary ile)
typedef HGLRC (*PFN_wglCreateContext)(HDC);
typedef BOOL  (*PFN_wglMakeCurrent)(HDC, HGLRC);
typedef BOOL  (*PFN_wglDeleteContext)(HGLRC);
typedef PROC  (*PFN_wglGetProcAddress)(LPCSTR);
static struct {
    PFN_wglCreateContext wglCreateContext;
    PFN_wglMakeCurrent wglMakeCurrent;
    PFN_wglDeleteContext wglDeleteContext;
    PFN_wglGetProcAddress wglGetProcAddress;
    bool loaded = false;
} WGL;

static bool loadWin() {
    if (WGL.loaded) return true;
    HMODULE gl = LoadLibraryA("opengl32.dll");
    if (!gl) return false;
    WGL.wglCreateContext = (PFN_wglCreateContext)GetProcAddress(gl, "wglCreateContext");
    WGL.wglMakeCurrent = (PFN_wglMakeCurrent)GetProcAddress(gl, "wglMakeCurrent");
    WGL.wglDeleteContext = (PFN_wglDeleteContext)GetProcAddress(gl, "wglDeleteContext");
    WGL.wglGetProcAddress = (PFN_wglGetProcAddress)GetProcAddress(gl, "wglGetProcAddress");
    WGL.loaded = WGL.wglCreateContext && WGL.wglMakeCurrent;
    return WGL.loaded; }

static const char* g_keyNames[CK_KEY_COUNT] = {
    "NONE",
    "A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z",
    "0","1","2","3","4","5","6","7","8","9",
    "F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12",
    "ESCAPE","SPACE","RETURN","TAB","BACKSPACE","DELETE","INSERT",
    "HOME","END","PAGEUP","PAGEDOWN","UP","DOWN","LEFT","RIGHT",
    "LSHIFT","RSHIFT","LCTRL","RCTRL","LALT","RALT",
    "KP0","KP1","KP2","KP3","KP4","KP5","KP6","KP7","KP8","KP9",
    "COMMA","PERIOD","MINUS","PLUS","SLASH","BACKSLASH",
    "SEMICOLON","QUOTE","BRACKETL","BRACKETR","GRAVE",
    "CAPSLOCK","PRINT","SCROLL","PAUSE" };
const char* winKeyName(int key) { return (key >= 0 && key < CK_KEY_COUNT) ? g_keyNames[key] : "NONE"; }
int winKeyFromName(const char* name) {
    std::string n = upper(trim(name));
    for (int i = 0; i < CK_KEY_COUNT; ++i) if (n == g_keyNames[i]) return i;
    return WK_NONE; }

// VK -> motor tusu
static int vkToWinKey(WPARAM vk) {
    if (vk >= 'A' && vk <= 'Z') return WK_A + (int)(vk - 'A');
    if (vk >= '0' && vk <= '9') return WK_0 + (int)(vk - '0');
    if (vk >= VK_F1 && vk <= VK_F12) return WK_F1 + (int)(vk - VK_F1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return WK_KP0 + (int)(vk - VK_NUMPAD0);
    switch (vk) {
        case VK_ESCAPE: return WK_ESCAPE; case VK_SPACE: return WK_SPACE;
        case VK_RETURN: return WK_RETURN; case VK_TAB: return WK_TAB;
        case VK_BACK: return WK_BACKSPACE; case VK_DELETE: return WK_DELETE;
        case VK_INSERT: return WK_INSERT; case VK_HOME: return WK_HOME;
        case VK_END: return WK_END; case VK_PRIOR: return WK_PAGEUP;
        case VK_NEXT: return WK_PAGEDOWN; case VK_UP: return WK_UP;
        case VK_DOWN: return WK_DOWN; case VK_LEFT: return WK_LEFT;
        case VK_RIGHT: return WK_RIGHT; case VK_LSHIFT: return WK_LSHIFT;
        case VK_RSHIFT: return WK_RSHIFT; case VK_LCONTROL: return WK_LCTRL;
        case VK_RCONTROL: return WK_RCTRL; case VK_LMENU: return WK_LALT;
        case VK_RMENU: return WK_RALT; case VK_MULTIPLY: return WK_PLUS;
        case VK_SUBTRACT: return WK_MINUS; case VK_ADD: return WK_PLUS;
        case VK_DIVIDE: return WK_SLASH;
        case VK_OEM_COMMA: return WK_COMMA; case VK_OEM_PERIOD: return WK_PERIOD;
        case VK_OEM_MINUS: return WK_MINUS; case VK_OEM_PLUS: return WK_PLUS;
        case VK_OEM_1: return WK_SEMICOLON; case VK_OEM_2: return WK_SLASH;
        case VK_OEM_3: return WK_GRAVE; case VK_OEM_4: return WK_BRACKETL;
        case VK_OEM_5: return WK_BACKSLASH; case VK_OEM_6: return WK_BRACKETR;
        case VK_OEM_7: return WK_QUOTE; case VK_CAPITAL: return WK_CAPSLOCK;
        case VK_SNAPSHOT: return WK_PRINT; case VK_SCROLL: return WK_SCROLL;
        case VK_PAUSE: return WK_PAUSE; }
    return WK_NONE; }

static Window* g_activeWin = nullptr;

static LRESULT CALLBACK winProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    Window* w = g_activeWin;
    if (w && w->hwnd == h) {
        switch (msg) {
            case WM_CLOSE: w->pendingClose = true; return 0;
            case WM_SIZE: w->desc.width = LOWORD(lp); w->desc.height = HIWORD(lp); w->pendingResize = true; break;
            case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: {
                int k = vkToWinKey(wp);
                bool isDown = !(lp & (1 << 31));
                if (k > 0) {
                    if (isDown && !w->input.down[k]) w->input.pressed[k] = true;
                    if (!isDown) w->input.released[k] = true;
                    w->input.down[k] = isDown; }
                if (isDown) {
                    char ch = (char)wp;
                    if (wp >= 32 && wp < 127 && w->input.textLen < 60) w->input.text[w->input.textLen++] = ch; }
                if (msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) return 0;
                break; }
            case WM_MOUSEMOVE: {
                POINT p; GetCursorPos(&p); ScreenToClient(h, &p);
                w->lastMouse = Vec2((float)p.x, (float)p.y);
                break; }
            case WM_LBUTTONDOWN: w->input.mouseDown[WMB_LEFT] = true; w->input.mousePressed[WMB_LEFT] = true; break;
            case WM_LBUTTONUP: w->input.mouseDown[WMB_LEFT] = false; w->input.mouseReleased[WMB_LEFT] = true; break;
            case WM_RBUTTONDOWN: w->input.mouseDown[WMB_RIGHT] = true; w->input.mousePressed[WMB_RIGHT] = true; break;
            case WM_RBUTTONUP: w->input.mouseDown[WMB_RIGHT] = false; w->input.mouseReleased[WMB_RIGHT] = true; break;
            case WM_MBUTTONDOWN: w->input.mouseDown[WMB_MIDDLE] = true; w->input.mousePressed[WMB_MIDDLE] = true; break;
            case WM_MBUTTONUP: w->input.mouseDown[WMB_MIDDLE] = false; w->input.mouseReleased[WMB_MIDDLE] = true; break;
            case WM_MOUSEWHEEL: w->input.wheelDelta += GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; break;
            case WM_SETFOCUS: w->input.focused = true; break;
            case WM_KILLFOCUS: w->input.focused = false; break; } }
    return DefWindowProcA(h, msg, wp, lp); }

bool Window::open(const WinDesc& d) {
    close();
    desc = d;
    WNDCLASSA wc = {0};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = winProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "CrankEngineWindow";
    RegisterClassA(&wc);
    RECT r = { 0, 0, d.width, d.height };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd = CreateWindowA("CrankEngineWindow", d.title.c_str(), WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) { logErr("pencere olusturulamadi"); return false; }
    g_activeWin = this;
    ShowWindow(hwnd, SW_SHOW);
    hdc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd = {0};
    pfd.nSize = sizeof(pfd); pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA; pfd.cColorBits = 24; pfd.cDepthBits = 24;
    int pf = ChoosePixelFormat(hdc, &pfd);
    SetPixelFormat(hdc, pf, &pfd);
    if (!loadWin()) { logErr("opengl32 yuklenemedi"); return false; }
    input.clearTransient();
    ok = true;
    return true; }

void Window::close() {
    if (hglrc && WGL.wglDeleteContext) WGL.wglDeleteContext(hglrc);
    if (hdc) ReleaseDC(hwnd, hdc);
    if (hwnd) DestroyWindow(hwnd);
    hwnd = nullptr; hdc = nullptr; hglrc = nullptr; ok = false; }

void Window::poll(WinInput& in) {
    in.clearTransient();
    MSG msg;
    while (PeekMessageA(&msg, hwnd, 0, 0, PM_REMOVE)) TranslateMessage(&msg), DispatchMessageA(&msg);
    in.mouse = lastMouse;
    in.wantClose = pendingClose; in.resized = pendingResize;
    pendingClose = false; pendingResize = false;
    if (grabbed) {
        int cx = desc.width / 2, cy = desc.height / 2;
        POINT p; GetCursorPos(&p); ScreenToClient(hwnd, &p);
        in.mouseDelta = Vec2((float)(p.x - cx), (float)(p.y - cy));
        SetCursorPos(cx, cy);
        lastMouse = Vec2((float)cx, (float)cy); } }

void Window::swap() { if (hdc) SwapBuffers(hdc); }
void Window::setTitle(const std::string& t) { if (hwnd) SetWindowTextA(hwnd, t.c_str()); }
void Window::resize(int w, int h) { if (hwnd) MoveWindow(hwnd, 0, 0, w, h, TRUE); }
void Window::getSize(int& w, int& h) const { w = desc.width; h = desc.height; }
void Window::setCursorVisible(bool v) { if (hwnd) ShowCursor(v ? TRUE : FALSE); }
void Window::grabCursor(bool v) {
    grabbed = v;
    ShowCursor(!v);
    if (v) { int cx = desc.width / 2, cy = desc.height / 2; SetCursorPos(cx, cy); } }
bool Window::setCursorPixels(int w, int h, int hotX, int hotY, const unsigned* rgba) {
    (void)w; (void)h; (void)hotX; (void)hotY; (void)rgba;
    return false; }   // Windows imleci ileride SetCursor ile eklenebilir

void Window::warpPointer(int x, int y) {
    POINT p = { x, y }; ClientToScreen(hwnd, &p); SetCursorPos(p.x, p.y); }
void Window::requestFullscreen(bool v) {
    if (!hwnd) return;
    if (v) SetWindowLongPtr(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    else SetWindowLongPtr(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    ShowWindow(hwnd, SW_MAXIMIZE); }
void* Window::glProcAddress(const char* name) { return (void*)WGL.wglGetProcAddress(name); }
bool Window::glContextCreate(bool core33) {
    hglrc = WGL.wglCreateContext(hdc);
    if (!hglrc) return false;
    return WGL.wglMakeCurrent(hdc, hglrc) != 0; }
void Window::glContextDestroy() { if (hglrc) WGL.wglDeleteContext(hglrc); hglrc = nullptr; }
void Window::setVSync(bool v) {
    if (!WGL.wglGetProcAddress) return;
    typedef BOOL (*PFN_SwapIntervalEXT)(int);
    PFN_SwapIntervalEXT si = (PFN_SwapIntervalEXT)WGL.wglGetProcAddress("wglSwapIntervalEXT");
    if (si) si(v ? 1 : 0); }

} // namespace ck
#endif // _WIN32
