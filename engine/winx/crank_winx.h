// ============================================================
//  CRANK ENGINE - Pencere + girdi backend'i (WINX)
//  Linux: X11 + GLX (libX11.so.6 / libGL.so.1 dlopen)
//  Windows: win32 + opengl32 (crank_winx_win32.cpp, ayri)
// ============================================================
#pragma once
#include "crank_core.h"

namespace ck {

// motor tusa sabitleri (platform bagimsiz)
enum WinKey {
    WK_NONE = 0,
    WK_A, WK_B, WK_C, WK_D, WK_E, WK_F, WK_G, WK_H, WK_I, WK_J, WK_K, WK_L, WK_M,
    WK_N, WK_O, WK_P, WK_Q, WK_R, WK_S, WK_T, WK_U, WK_V, WK_W, WK_X, WK_Y, WK_Z,
    WK_0, WK_1, WK_2, WK_3, WK_4, WK_5, WK_6, WK_7, WK_8, WK_9,
    WK_F1, WK_F2, WK_F3, WK_F4, WK_F5, WK_F6, WK_F7, WK_F8, WK_F9, WK_F10, WK_F11, WK_F12,
    WK_ESCAPE, WK_SPACE, WK_RETURN, WK_TAB, WK_BACKSPACE, WK_DELETE, WK_INSERT,
    WK_HOME, WK_END, WK_PAGEUP, WK_PAGEDOWN,
    WK_UP, WK_DOWN, WK_LEFT, WK_RIGHT,
    WK_LSHIFT, WK_RSHIFT, WK_LCTRL, WK_RCTRL, WK_LALT, WK_RALT,
    WK_KP0, WK_KP1, WK_KP2, WK_KP3, WK_KP4, WK_KP5, WK_KP6, WK_KP7, WK_KP8, WK_KP9,
    WK_COMMA, WK_PERIOD, WK_MINUS, WK_PLUS, WK_SLASH, WK_BACKSLASH,
    WK_SEMICOLON, WK_QUOTE, WK_BRACKETL, WK_BRACKETR, WK_GRAVE,
    WK_CAPSLOCK, WK_PRINT, WK_SCROLL, WK_PAUSE,
    WK_COUNT
};
#define CK_KEY_COUNT WK_COUNT

enum WinMouseBtn { WMB_LEFT = 0, WMB_RIGHT = 1, WMB_MIDDLE = 2, WMB_BTN_COUNT = 3 };

const char* winKeyName(int key);
int  winKeyFromName(const char* name);   // "W", "ESCAPE", "SPACE", "F5"...

struct WinDesc {
    int width = 1280, height = 720;
    std::string title = "Crank Engine";
    bool fullscreen = false;
    bool vsync = true;
    bool resizable = true;
    bool hideCursor = false;
};

struct WinInput {
    bool down[CK_KEY_COUNT];
    bool pressed[CK_KEY_COUNT];    // bu karede basildi
    bool released[CK_KEY_COUNT];
    bool mouseDown[WMB_BTN_COUNT];
    bool mousePressed[WMB_BTN_COUNT];
    bool mouseReleased[WMB_BTN_COUNT];
    Vec2 mouse;          // pencere koordinati
    Vec2 mouseDelta;     // son poll'e gore fark (yakalamada merkez bazli)
    int  wheelDelta = 0; // + yukari
    bool focused = true;
    bool wantClose = false;
    bool resized = false;
    // metin girisi (editoryal) - UTF-8 karakterler
    char text[64]; int textLen = 0;
    WinInput() { memset(down, 0, sizeof(down)); memset(pressed, 0, sizeof(pressed));
        memset(released, 0, sizeof(released)); memset(mouseDown, 0, sizeof(mouseDown));
        memset(mousePressed, 0, sizeof(mousePressed)); memset(mouseReleased, 0, sizeof(mouseReleased));
        memset(text, 0, sizeof(text)); }
    void clearTransient() {
        memset(pressed, 0, sizeof(pressed)); memset(released, 0, sizeof(released));
        memset(mousePressed, 0, sizeof(mousePressed)); memset(mouseReleased, 0, sizeof(mousePressed));
        wheelDelta = 0; textLen = 0; mouseDelta = Vec2(0, 0); resized = false; wantClose = false;
        memset(text, 0, sizeof(text)); }
};

class Window {
public:
    Window() {}
    ~Window() { close(); }
    bool open(const WinDesc& desc);
    void close();
    bool valid() const { return ok; }
    // olay pompalari + girdi gunceller; her karede bir kez
    void poll(WinInput& in);
    void swap();
    void setTitle(const std::string& t);
    void resize(int w, int h);
    void getSize(int& w, int& h) const;
    void setCursorVisible(bool v);
    void grabCursor(bool v);            // FPS fare yakalama
    bool setCursorPixels(int w, int h, int hotX, int hotY, const unsigned* rgba);  // projenin imlec ikonu
    void warpPointer(int x, int y);
    void requestFullscreen(bool v);
    void* glProcAddress(const char* name);  // GL fonksiyon yukleyici (GLX glXGetProcAddressARB)
    bool  glContextCreate(bool core33);     // 3.3 core dene, sonra legacy
    void  glContextDestroy();
    void  setVSync(bool v);
private:
#if defined(_WIN32)
    friend LRESULT CALLBACK winProc(HWND, UINT, WPARAM, LPARAM);
    HWND hwnd = nullptr; HDC hdc = nullptr; HGLRC hglrc = nullptr;
    bool pendingClose = false, pendingResize = false;
    WinInput input;   // olay birikimi (win32)
#endif
    bool ok = false;
    WinDesc desc;
    Vec2 lastMouse;
    Vec2 prevMouse;            // yakalama disi delta hesabi icin
    bool firstMouse = true;
    bool grabbed = false;
    void* cursorCustom_ = nullptr;   // olusturulan X11 Cursor (imlec ikonu)
#if !defined(_WIN32)
    void* disp = nullptr;   // Display*
    unsigned long win = 0;  // X11 Window
    void* glxc = nullptr;   // GLXContext
    unsigned long wmDelete = 0;
    unsigned long cmap = 0;
#endif
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
};

} // namespace ck
