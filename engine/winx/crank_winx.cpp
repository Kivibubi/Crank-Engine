// ============================================================
//  CRANK ENGINE - WINX (Linux/X11 + GLX implementasyonu)
//  Tum X11 ve GL cagrilari dlopen ile cozulur; baglama
//  sirasinda -lX11 / -lGL gerekmez.
// ============================================================
#ifndef _WIN32
#include "crank_winx.h"
#include <dlfcn.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>

// GLX sabitleri (glx.h yok, degerler ABI'da sabittir)
#ifndef GLX_RGBA
#define GLX_RGBA 4
#define GLX_DOUBLEBUFFER 5
#define GLX_RED_SIZE 8
#define GLX_GREEN_SIZE 9
#define GLX_BLUE_SIZE 10
#define GLX_DEPTH_SIZE 12
#define GLX_RENDER_TYPE 0x8011
#endif

typedef void* GLXCtx; typedef unsigned long GLXDrawable; typedef void* GLXFBConfig;
typedef XVisualInfo* (*PFN_glXChooseVisual)(Display*, int, int*);
typedef GLXCtx (*PFN_glXCreateContext)(Display*, XVisualInfo*, GLXCtx, Bool);
typedef Bool (*PFN_glXMakeCurrent)(Display*, GLXDrawable, GLXCtx);
typedef void (*PFN_glXSwapBuffers)(Display*, GLXDrawable);
typedef void (*PFN_glXDestroyContext)(Display*, GLXCtx);
typedef void* (*PFN_glXGetProcAddressARB)(const unsigned char*);
typedef GLXFBConfig* (*PFN_glXChooseFBConfig)(Display*, int, const int*, int*);
typedef XVisualInfo* (*PFN_glXGetVisualFromFBConfig)(Display*, GLXFBConfig);
typedef GLXCtx (*PFN_glXCreateContextAttribsARB)(Display*, GLXFBConfig, GLXCtx, Bool, const int*);
typedef void (*PFN_glXSwapIntervalEXT)(Display*, GLXDrawable, int);
typedef int (*PFN_glXSwapIntervalSGI)(int);

static struct {
    PFN_glXChooseVisual glXChooseVisual; PFN_glXCreateContext glXCreateContext;
    PFN_glXMakeCurrent glXMakeCurrent; PFN_glXSwapBuffers glXSwapBuffers;
    PFN_glXDestroyContext glXDestroyContext; PFN_glXGetProcAddressARB glXGetProcAddressARB;
    PFN_glXChooseFBConfig glXChooseFBConfig; PFN_glXGetVisualFromFBConfig glXGetVisualFromFBConfig;
    PFN_glXCreateContextAttribsARB glXCreateContextAttribsARB;
    PFN_glXSwapIntervalEXT glXSwapIntervalEXT; PFN_glXSwapIntervalSGI glXSwapIntervalSGI;
    bool loaded = false;
} GLX;



typedef Display* (*PFN_XOpenDisplay)(const char*);
typedef int (*PFN_XCloseDisplay)(Display*);
typedef int (*PFN_XDefaultScreen)(Display*);
typedef Window (*PFN_XRootWindow)(Display*, int);
typedef Colormap (*PFN_XCreateColormap)(Display*, Window, Visual*, int);
typedef Window (*PFN_XCreateWindow)(Display*, Window, int, int, unsigned, unsigned, unsigned,
                                    int, unsigned, Visual*, unsigned long, XSetWindowAttributes*);
typedef int (*PFN_XStoreName)(Display*, Window, const char*);
typedef Status (*PFN_XSetWMProtocols)(Display*, Window, Atom*, int);
typedef Atom (*PFN_XInternAtom)(Display*, const char*, Bool);
typedef int (*PFN_XSelectInput)(Display*, Window, long);
typedef int (*PFN_XMapWindow)(Display*, Window);
typedef int (*PFN_XUnmapWindow)(Display*, Window);
typedef int (*PFN_XPending)(Display*);
typedef int (*PFN_XNextEvent)(Display*, XEvent*);
typedef int (*PFN_XFlush)(Display*);
typedef unsigned long (*PFN_XCreatePixmap)(Display*, unsigned long, unsigned, unsigned, unsigned);
typedef int (*PFN_XFreePixmap)(Display*, unsigned long);
typedef int (*PFN_XSync)(Display*, Bool);
typedef int (*PFN_XLookupString)(XKeyEvent*, char*, int, KeySym*, XComposeStatus*);
typedef KeySym (*PFN_XLookupKeysym)(XKeyEvent*, int);
typedef Bool (*PFN_XQueryPointer)(Display*, Window, Window*, Window*, int*, int*, int*, int*, unsigned*);
typedef int (*PFN_XWarpPointer)(Display*, Window, Window, int, int, unsigned, unsigned, int, int);
typedef int (*PFN_XFree)(void*);
typedef Status (*PFN_XGetGeometry)(Display*, Drawable, Window*, int*, int*, unsigned*, unsigned*, unsigned*, unsigned*);
typedef int (*PFN_XMoveResizeWindow)(Display*, Window, int, int, unsigned, unsigned);
typedef int (*PFN_XSetInputFocus)(Display*, Window, int, Time);
typedef int (*PFN_XGrabPointer)(Display*, Window, Bool, unsigned, int, int, Window, Cursor, Time);
typedef int (*PFN_XUngrabPointer)(Display*, Time);
typedef int (*PFN_XGrabKeyboard)(Display*, Window, Bool, int, int, Time);
typedef int (*PFN_XUngrabKeyboard)(Display*, Time);
typedef int (*PFN_XDestroyWindow)(Display*, Window);
typedef Status (*PFN_XSendEvent)(Display*, Window, Bool, long, XEvent*);
typedef unsigned long (*PFN_XCreateBitmapFromData)(Display*, Drawable, const char*, unsigned, unsigned);   // gercek imza: pixmap DONUS DEGERI
typedef int (*PFN_XSetErrorHandler)(int (*)(Display*, XErrorEvent*));
typedef Cursor (*PFN_XCreatePixmapCursor)(Display*, Pixmap, Pixmap, XColor*, XColor*, unsigned, unsigned);
typedef int (*PFN_XFreeCursor)(Display*, Cursor);
typedef int (*PFN_XDefineCursor)(Display*, Window, Cursor);
typedef int (*PFN_XUndefineCursor)(Display*, Window);
typedef Bool (*PFN_XkbSetDetectableAutoRepeat)(Display*, Bool, Bool*);


namespace ck {
static struct {
    PFN_XOpenDisplay XOpenDisplay; PFN_XCloseDisplay XCloseDisplay; PFN_XDefaultScreen XDefaultScreen;
    PFN_XRootWindow XRootWindow; PFN_XCreateColormap XCreateColormap; PFN_XCreateWindow XCreateWindow;
    PFN_XStoreName XStoreName; PFN_XSetWMProtocols XSetWMProtocols; PFN_XInternAtom XInternAtom;
    PFN_XSelectInput XSelectInput; PFN_XMapWindow XMapWindow; PFN_XUnmapWindow XUnmapWindow;
    PFN_XPending XPending; PFN_XNextEvent XNextEvent; PFN_XFlush XFlush; PFN_XSync XSync;
    PFN_XLookupString XLookupString; PFN_XLookupKeysym XLookupKeysym; PFN_XQueryPointer XQueryPointer;
    PFN_XWarpPointer XWarpPointer; PFN_XFree XFree; PFN_XGetGeometry XGetGeometry;
    PFN_XMoveResizeWindow XMoveResizeWindow; PFN_XSetInputFocus XSetInputFocus;
    PFN_XGrabPointer XGrabPointer; PFN_XUngrabPointer XUngrabPointer;
    PFN_XGrabKeyboard XGrabKeyboard; PFN_XUngrabKeyboard XUngrabKeyboard;
    PFN_XDestroyWindow XDestroyWindow; PFN_XSendEvent XSendEvent;
    PFN_XCreateBitmapFromData XCreateBitmapFromData; PFN_XCreatePixmapCursor XCreatePixmapCursor;
    PFN_XFreePixmap XFreePixmap;
    PFN_XSetErrorHandler XSetErrorHandler;
    PFN_XFreeCursor XFreeCursor; PFN_XDefineCursor XDefineCursor; PFN_XUndefineCursor XUndefineCursor;
    PFN_XkbSetDetectableAutoRepeat XkbSetDetectableAutoRepeat;
    bool loaded = false;
} X;

// ---------- GLX fonksiyon isaretcileri ----------
static bool loadX11() {
    if (X.loaded) return true;
    static Lib lx; static Lib lg;
    if (!lx.h) {
        const char* sonames[] = { "libX11.so.6", "libX11.so" };
        if (!libOpen(lx, sonames, 2, "libX11")) return false; }
    #define LSX(fn) X.fn = (PFN_##fn)libSym(lx, #fn)
    LSX(XOpenDisplay); LSX(XCloseDisplay); LSX(XDefaultScreen); LSX(XRootWindow);
    LSX(XCreateColormap); LSX(XCreateWindow); LSX(XStoreName); LSX(XSetWMProtocols);
    LSX(XInternAtom); LSX(XSelectInput); LSX(XMapWindow); LSX(XUnmapWindow);
    LSX(XPending); LSX(XNextEvent); LSX(XFlush); LSX(XSync);
    LSX(XLookupString); LSX(XLookupKeysym); LSX(XQueryPointer); LSX(XWarpPointer);
    LSX(XFree); LSX(XGetGeometry); LSX(XMoveResizeWindow); LSX(XSetInputFocus);
    LSX(XGrabPointer); LSX(XUngrabPointer); LSX(XGrabKeyboard); LSX(XUngrabKeyboard);
    LSX(XDestroyWindow); LSX(XSendEvent);
    LSX(XCreateBitmapFromData); LSX(XCreatePixmapCursor); LSX(XSetErrorHandler);
    LSX(XFreePixmap); LSX(XFreeCursor);
    LSX(XDefineCursor); LSX(XUndefineCursor);
    LSX(XkbSetDetectableAutoRepeat);
    X.loaded = X.XOpenDisplay && X.XNextEvent && X.XCreateWindow;
    if (!X.loaded) return false;
    if (!lg.h) {
        const char* gnames[] = { "libGL.so.1", "libGL.so" };
        if (libOpen(lg, gnames, 2, "libGL")) {
            #define LSGX(fn) GLX.fn = (PFN_##fn)libSym(lg, #fn)
            LSGX(glXChooseVisual); LSGX(glXCreateContext); LSGX(glXMakeCurrent);
            LSGX(glXSwapBuffers); LSGX(glXDestroyContext); LSGX(glXGetProcAddressARB);
            LSGX(glXChooseFBConfig); LSGX(glXGetVisualFromFBConfig);
            GLX.loaded = GLX.glXChooseVisual && GLX.glXMakeCurrent && GLX.glXSwapBuffers;
            if (GLX.glXGetProcAddressARB) {
                GLX.glXCreateContextAttribsARB = (PFN_glXCreateContextAttribsARB)GLX.glXGetProcAddressARB((const unsigned char*)"glXCreateContextAttribsARB");
                GLX.glXSwapIntervalEXT = (PFN_glXSwapIntervalEXT)GLX.glXGetProcAddressARB((const unsigned char*)"glXSwapIntervalEXT");
                GLX.glXSwapIntervalSGI = (PFN_glXSwapIntervalSGI)GLX.glXGetProcAddressARB((const unsigned char*)"glXSwapIntervalSGI"); } } }
    return true; }

// ---------- tus esleme ----------
static int keysymToWinKey(KeySym ks) {
    if (ks >= XK_a && ks <= XK_z) return WK_A + (int)(ks - XK_a);
    if (ks >= XK_A && ks <= XK_Z) return WK_A + (int)(ks - XK_A);
    if (ks >= XK_0 && ks <= XK_9) return WK_0 + (int)(ks - XK_0);
    if (ks >= XK_F1 && ks <= XK_F12) return WK_F1 + (int)(ks - XK_F1);
    if (ks >= XK_KP_0 && ks <= XK_KP_9) return WK_KP0 + (int)(ks - XK_KP_0);
    switch (ks) {
        case XK_Escape: return WK_ESCAPE; case XK_space: return WK_SPACE;
        case XK_Return: case XK_KP_Enter: return WK_RETURN;
        case XK_Tab: return WK_TAB; case XK_BackSpace: return WK_BACKSPACE;
        case XK_Delete: case XK_KP_Delete: return WK_DELETE;
        case XK_Insert: case XK_KP_Insert: return WK_INSERT;
        case XK_Home: case XK_KP_Home: return WK_HOME;
        case XK_End: case XK_KP_End: return WK_END;
        case XK_Prior: case XK_KP_Prior: return WK_PAGEUP;
        case XK_Next: case XK_KP_Next: return WK_PAGEDOWN;
        case XK_Up: case XK_KP_Up: return WK_UP;
        case XK_Down: case XK_KP_Down: return WK_DOWN;
        case XK_Left: case XK_KP_Left: return WK_LEFT;
        case XK_Right: case XK_KP_Right: return WK_RIGHT;
        case XK_Shift_L: return WK_LSHIFT; case XK_Shift_R: return WK_RSHIFT;
        case XK_Control_L: return WK_LCTRL; case XK_Control_R: return WK_RCTRL;
        case XK_Alt_L: return WK_LALT; case XK_Alt_R: return WK_RALT;
        case XK_comma: return WK_COMMA; case XK_period: return WK_PERIOD;
        case XK_minus: case XK_KP_Subtract: return WK_MINUS;
        case XK_plus: case XK_KP_Add: return WK_PLUS;
        case XK_slash: case XK_KP_Divide: return WK_SLASH;
        case XK_backslash: return WK_BACKSLASH;
        case XK_semicolon: return WK_SEMICOLON; case XK_apostrophe: return WK_QUOTE;
        case XK_bracketleft: return WK_BRACKETL; case XK_bracketright: return WK_BRACKETR;
        case XK_grave: return WK_GRAVE;
        case XK_Caps_Lock: return WK_CAPSLOCK;
        case XK_Print: return WK_PRINT; case XK_Scroll_Lock: return WK_SCROLL;
        case XK_Pause: return WK_PAUSE; }
    // unicode tuslardan a-z benzeri harfler ( Turkce klavye vb. )
    if (ks >= 0x01000000 && ks <= 0x0100FFFF) return WK_NONE;
    return WK_NONE; }

static void keysymToUTF8(KeySym ks, char* out, int* len) {
    unsigned cp = 0;
    if (ks >= 0x01000000 && ks <= 0x0100FFFF) cp = (unsigned)(ks - 0x01000000);
    else if (ks >= 0x01400000 && ks <= 0x0140FFFF) cp = (unsigned)(ks - 0x01000000); // Latin-2 bolgesi
    if (!cp) { *len = 0; return; }
    int n = 0;
    if (cp < 0x80) { out[n++] = (char)cp; }
    else if (cp < 0x800) { out[n++] = (char)(0xC0 | (cp >> 6)); out[n++] = (char)(0x80 | (cp & 63)); }
    else { out[n++] = (char)(0xE0 | (cp >> 12)); out[n++] = (char)(0x80 | ((cp >> 6) & 63)); out[n++] = (char)(0x80 | (cp & 63)); }
    *len = n; }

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

// ---------- pencere ----------
bool Window::open(const WinDesc& d) {
    close();
    if (!loadX11()) { logErr("X11 kutuphaneleri yuklenemedi (libX11/libGL)"); return false; }
    desc = d;
    disp = X.XOpenDisplay(nullptr);
    if (!disp) { logErr("X ekrani acilamadi (DISPLAY?)"); return false; }
    int scr = X.XDefaultScreen((Display*)disp);
    static int visAttr[] = { GLX_RGBA /*4*/, True, GLX_DOUBLEBUFFER /*5*/, True,
                             GLX_RED_SIZE /*8*/, 8, GLX_GREEN_SIZE /*9*/, 8, GLX_BLUE_SIZE /*10*/, 8,
                             GLX_DEPTH_SIZE /*12*/, 24, None };
    XVisualInfo* vi = GLX.glXChooseVisual((Display*)disp, scr, visAttr);
    if (!vi) { logErr("uygun GLX visual bulunamadi"); return false; }
    XSetWindowAttributes swa;
    memset(&swa, 0, sizeof(swa));
    cmap = (unsigned long)X.XCreateColormap((Display*)disp, X.XRootWindow((Display*)disp, scr), vi->visual, AllocNone);
    swa.colormap = (Colormap)cmap;
    swa.event_mask = ExposureMask | StructureNotifyMask | KeyPressMask | KeyReleaseMask |
                     ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                     FocusChangeMask | EnterWindowMask | LeaveWindowMask;
    swa.border_pixel = 0;
    int w = d.width, h = d.height;
    if (d.fullscreen) {
        // ekran boyutuna esitle
        ::Window r = X.XRootWindow((Display*)disp, scr);
        unsigned int rw = 0, rh = 0, rb = 0, rd = 0; int rx = 0, ry = 0;
        ::Window child; X.XGetGeometry((Display*)disp, r, &child, &rx, &ry, &rw, &rh, &rb, &rd);
        w = (int)rw; h = (int)rh; }
    win = (unsigned long)X.XCreateWindow((Display*)disp, X.XRootWindow((Display*)disp, scr),
        0, 0, (unsigned)w, (unsigned)h, 0, vi->depth, InputOutput, vi->visual,
        CWColormap | CWEventMask | CWBorderPixel, &swa);
    if (!win) { logErr("pencere olusturulamadi"); return false; }
    X.XStoreName((Display*)disp, (::Window)win, d.title.c_str());
    wmDelete = (unsigned long)X.XInternAtom((Display*)disp, "WM_DELETE_WINDOW", False);
    Atom proto = (Atom)wmDelete;
    X.XSetWMProtocols((Display*)disp, (::Window)win, &proto, 1);
    if (d.fullscreen) requestFullscreen(true);
    X.XMapWindow((Display*)disp, (::Window)win);
    X.XFlush((Display*)disp);
    // tekrarli tus olaylarini bastir (eski motor klavye hissi)
    Bool sup = False;
    X.XkbSetDetectableAutoRepeat((Display*)disp, True, &sup);
    // GLOBAL X hata isleyicisi: tek istek hatasi sureci oldurmesin (kayda gecir, sur)
    X.XSetErrorHandler([](Display*, XErrorEvent* ev) {
        fprintf(stderr, "[XHATA] kod=%d istek=%d minor=%d seri=%lu (surduruluyor)\n",
                ev->error_code, ev->request_code, ev->minor_code, (unsigned long)ev->serial);
        return 0; });
    // bos cursor (gizleme icin)
    if (d.hideCursor) setCursorVisible(false);
    ok = true;
    if (d.fullscreen) desc.width = w, desc.height = h;
    logDev(fmt("pencere acildi: %dx%d (%s)", w, h, d.fullscreen ? "tam ekran" : "pencere"));
    return true; }

void Window::close() {
    if (!ok && !disp) return;
    glContextDestroy();
    if (disp) {
        if (win) X.XDestroyWindow((Display*)disp, (::Window)win);
        X.XCloseDisplay((Display*)disp); }
    disp = nullptr; win = 0; ok = false; }

void Window::poll(WinInput& in) {
    if (!ok) return;
    in.clearTransient();   // basili/birakildi kenarlari her karede sifirla (yoksa ilk tiklama takilir)
    int curW = desc.width, curH = desc.height;
    while (X.XPending((Display*)disp) > 0) {
        XEvent ev; X.XNextEvent((Display*)disp, &ev);
        switch (ev.type) {
            case ClientMessage:
                if ((unsigned long)ev.xclient.data.l[0] == wmDelete) in.wantClose = true;
                break;
            case DestroyNotify: in.wantClose = true; break;
            case ConfigureNotify:
                if ((int)ev.xconfigure.width != curW || (int)ev.xconfigure.height != curH) {
                    curW = ev.xconfigure.width; curH = ev.xconfigure.height;
                    desc.width = curW; desc.height = curH; in.resized = true; }
                break;
            case FocusIn: in.focused = true; break;
            case FocusOut: in.focused = false; break;
            case KeyPress: case KeyRelease: {
                XKeyEvent* ke = &ev.xkey;
                bool isDown = ev.type == KeyPress;
                KeySym ks = X.XLookupKeysym(ke, 0);
                int k = keysymToWinKey(ks);
                // tekrar filtresi
                if (!isDown && k > 0 && !in.down[k]) break;
                if (k > 0) {
                    if (isDown && !in.down[k]) in.pressed[k] = true;
                    if (!isDown) in.released[k] = true;
                    in.down[k] = isDown; }
                if (isDown && in.textLen < 60) {
                    char ch = 0; KeySym ks2; XComposeStatus cs;
                    int n = X.XLookupString(ke, &ch, 1, &ks2, &cs);
                    if (n == 1 && ch >= 32) { in.text[in.textLen++] = ch; }
                    else if (n == 0) { // unicode tus (Turkce vb.)
                        char u8[4]; int un = 0; keysymToUTF8(ks, u8, &un);
                        if (in.textLen + un < 60) { memcpy(in.text + in.textLen, u8, un); in.textLen += un; } } }
                break; }
            case ButtonPress: case ButtonRelease: {
                XButtonEvent* be = &ev.xbutton;
                int b = -1;
                if (be->button == Button1) b = WMB_LEFT;
                else if (be->button == Button3) b = WMB_RIGHT;
                else if (be->button == Button2) b = WMB_MIDDLE;
                else if (be->button == Button4 && ev.type == ButtonPress) { in.wheelDelta += 1; }
                else if (be->button == Button5 && ev.type == ButtonPress) { in.wheelDelta -= 1; }
                if (b >= 0) {
                    if (ev.type == ButtonPress && !in.mouseDown[b]) in.mousePressed[b] = true;
                    if (ev.type == ButtonRelease) in.mouseReleased[b] = true;
                    in.mouseDown[b] = ev.type == ButtonPress; }
                break; }
            case MotionNotify: {
                XMotionEvent* me = &ev.xmotion;
                lastMouse = Vec2((float)me->x, (float)me->y);
                break; } } }
    in.mouse = lastMouse;
    // fare yakalama: merkeze dondur, deltayi biriktir
    if (grabbed) {
        int cx = desc.width / 2, cy = desc.height / 2;
        ::Window rr, cr; int rx, ry, wx, wy; unsigned mask;
        X.XQueryPointer((Display*)disp, (::Window)win, &rr, &cr, &rx, &ry, &wx, &wy, &mask);
        in.mouseDelta = Vec2((float)(wx - cx), (float)(wy - cy));
        X.XWarpPointer((Display*)disp, None, (::Window)win, 0, 0, 0, 0, cx, cy);
        lastMouse = Vec2((float)cx, (float)cy);
        prevMouse = lastMouse; firstMouse = false; }
    else {
        // normal mod: son poll'e gore fare deltasi (orbit/pan buradan beslenir)
        if (firstMouse) { prevMouse = lastMouse; firstMouse = false; }
        in.mouseDelta = Vec2(lastMouse.x - prevMouse.x, lastMouse.y - prevMouse.y);
        // pencereye ilk giris / ani atlamalari sinirla (kamera ziplamasini onle)
        const float MAXD = 120.0f;
        if (in.mouseDelta.x > MAXD) in.mouseDelta.x = MAXD;
        if (in.mouseDelta.x < -MAXD) in.mouseDelta.x = -MAXD;
        if (in.mouseDelta.y > MAXD) in.mouseDelta.y = MAXD;
        if (in.mouseDelta.y < -MAXD) in.mouseDelta.y = -MAXD;
        prevMouse = lastMouse; }
}

void Window::swap() { if (ok && GLX.glXSwapBuffers) GLX.glXSwapBuffers((Display*)disp, (GLXDrawable)win); }
void Window::setTitle(const std::string& t) { if (ok) X.XStoreName((Display*)disp, (::Window)win, t.c_str()); }
void Window::resize(int w, int h) { if (ok) X.XMoveResizeWindow((Display*)disp, (::Window)win, 0, 0, (unsigned)w, (unsigned)h); }
void Window::getSize(int& w, int& h) const { w = desc.width; h = desc.height; }
void Window::setCursorVisible(bool v) {
    if (!ok) return;
    if (v) { X.XUndefineCursor((Display*)disp, (::Window)win); }
    else {
        Pixmap src, mask;
        char bits[8] = {0}, mbits[8] = {0};
        src = X.XCreateBitmapFromData((Display*)disp, (::Window)win, bits, 1, 1);   // pixmap donus degerinde
        mask = X.XCreateBitmapFromData((Display*)disp, (::Window)win, mbits, 1, 1);
        if (!src || !mask) return;   // olusturulamazsa sistem imlecini koru
        XColor black, white; memset(&black, 0, sizeof(black)); memset(&white, 0, sizeof(white));
        Cursor c = X.XCreatePixmapCursor((Display*)disp, src, mask, &black, &white, 0, 0);
        X.XDefineCursor((Display*)disp, (::Window)win, c);
        X.XFreeCursor((Display*)disp, c); } }
bool Window::setCursorPixels(int w, int h, int hotX, int hotY, const unsigned* rgba) {
    if (!ok || !disp || w <= 0 || h <= 0 || !rgba) return false;
    if (hotX < 0) hotX = 0; if (hotY < 0) hotY = 0;
    if (hotX >= w) hotX = w - 1; if (hotY >= h) hotY = h - 1;
    Display* d = (Display*)disp;
    // 1) XFixes: TAM renkli (ARGB) imlec - projenin PNG ikonu birebir gelir
    static void* xfixes = nullptr; static bool fixesTried = false;
    static void* (*fCreateCursorImage)(Display*, void*) = nullptr;
    if (!fixesTried) {
        fixesTried = true;
        xfixes = dlopen("libXfixes.so.3", RTLD_NOW);
        if (!xfixes) xfixes = dlopen("libXfixes.so", RTLD_NOW);
        if (xfixes) fCreateCursorImage = (void* (*)(Display*, void*))dlsym(xfixes, "XFixesCreateCursorImage"); }
    if (xfixes && fCreateCursorImage) {
        // XFixesCursorImage: {short x,y; unsigned short width,height; unsigned long* pixels(0xAARRGGBB)}
        struct XFCI { short x, y; unsigned short w2, h2; unsigned long* px; } ci;
        unsigned long* buf = (unsigned long*)malloc(sizeof(unsigned long) * (size_t)w * h);
        if (buf) {
            for (int i = 0; i < w * h; ++i) buf[i] = (unsigned long)rgba[i];
            ci.x = (short)hotX; ci.y = (short)hotY;
            ci.w2 = (unsigned short)w; ci.h2 = (unsigned short)h; ci.px = buf;
            unsigned long c = (unsigned long)fCreateCursorImage(d, &ci);
            free(buf);
            if (c) {
                X.XDefineCursor(d, (::Window)win, c);
                if (cursorCustom_) X.XFreeCursor(d, (Cursor)cursorCustom_);
                cursorCustom_ = (void*)c;
                return true; } } }
    // 2) yedek: 1-bit imlec (cekirdek X11 kaynak pixmap'i 1-bit zorunlu)
    int mbpl = ((w + 31) / 32) * 4;
    char* sbuf = (char*)calloc((size_t)mbpl, h);   // kaynak: 1 = govde (fg rengi)
    char* mbuf = (char*)calloc((size_t)mbpl, h);   // maske: 1 = gorunur (govde+kenar -> bg)
    if (sbuf && mbuf) {
        unsigned fr = 255, fgc = 255, fb = 255;
        for (int i = 0; i < w * h; ++i) {                       // govde rengi: ilk opak piksel
            if (((rgba[i] >> 24) & 255) > 120) { fr = (rgba[i] >> 16) & 255; fgc = (rgba[i] >> 8) & 255; fb = rgba[i] & 255; break; } }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                unsigned a = (rgba[y * w + x] >> 24) & 255;
                if (a > 120) { sbuf[(size_t)y * mbpl + (x >> 3)] |= (char)(1 << (x & 7)); mbuf[(size_t)y * mbpl + (x >> 3)] |= (char)(1 << (x & 7)); }
                else if (a > 40) { mbuf[(size_t)y * mbpl + (x >> 3)] |= (char)(1 << (x & 7)); } }
        unsigned long sp = X.XCreateBitmapFromData(d, (::Window)win, sbuf, w, h);
        unsigned long mp = X.XCreateBitmapFromData(d, (::Window)win, mbuf, w, h);
        free(sbuf); free(mbuf);
        if (sp && mp) {
            XColor fg, bg;
            fg.red = (unsigned short)(fr * 257); fg.green = (unsigned short)(fgc * 257); fg.blue = (unsigned short)(fb * 257);
            fg.flags = DoRed | DoGreen | DoBlue;
            bg.red = (unsigned short)(20 * 257); bg.green = (unsigned short)(26 * 257); bg.blue = (unsigned short)(16 * 257);
            bg.flags = DoRed | DoGreen | DoBlue;
            unsigned long c = X.XCreatePixmapCursor(d, sp, mp, &fg, &bg, (unsigned)hotX, (unsigned)hotY);
            X.XFreePixmap(d, sp); X.XFreePixmap(d, mp);
            if (c) {
                X.XDefineCursor(d, (::Window)win, c);
                if (cursorCustom_) X.XFreeCursor(d, (Cursor)cursorCustom_);
                cursorCustom_ = (void*)c;
                return true; } }
        else { if (sp) X.XFreePixmap(d, sp); if (mp) X.XFreePixmap(d, mp);
               if (sbuf) free(sbuf); if (mbuf) free(mbuf); } }
    if (sbuf) free(sbuf);
    if (mbuf) free(mbuf);
    return false; }

void Window::grabCursor(bool v) {
    if (!ok) return;
    grabbed = v;
    if (v) {
        X.XGrabPointer((Display*)disp, (::Window)win, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
                       GrabModeAsync, GrabModeAsync, (::Window)win, None, CurrentTime);
        int cx = desc.width / 2, cy = desc.height / 2;
        X.XWarpPointer((Display*)disp, None, (::Window)win, 0, 0, 0, 0, cx, cy);
        lastMouse = Vec2((float)cx, (float)cy); }
    else X.XUngrabPointer((Display*)disp, CurrentTime); }
void Window::warpPointer(int x, int y) { if (ok) X.XWarpPointer((Display*)disp, None, (::Window)win, 0, 0, 0, 0, x, y); }
void Window::requestFullscreen(bool v) {
    if (!ok || !X.XSendEvent) return;
    Atom st = X.XInternAtom((Display*)disp, "_NET_WM_STATE", False);
    Atom fs = X.XInternAtom((Display*)disp, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent ev; memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.xclient.window = (::Window)win;
    ev.xclient.message_type = st;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = v ? 1 : 0;
    ev.xclient.data.l[1] = (long)fs;
    ev.xclient.data.l[2] = 0;
    X.XSendEvent((Display*)disp, X.XRootWindow((Display*)disp, X.XDefaultScreen((Display*)disp)),
                 False, SubstructureNotifyMask | SubstructureRedirectMask, &ev); }

void* Window::glProcAddress(const char* name) {
    if (GLX.glXGetProcAddressARB) {
        void* p = GLX.glXGetProcAddressARB((const unsigned char*)name);
        if (p) return p; }
    return nullptr; }

bool Window::glContextCreate(bool core33) {
    if (!ok || !GLX.loaded) return false;
    glContextDestroy();
    if (core33 && GLX.glXCreateContextAttribsARB && GLX.glXChooseFBConfig) {
        int scr = X.XDefaultScreen((Display*)disp);
        int ncfg = 0;
        // tum FBConfig'leri al, ilk uygunu sec
        GLXFBConfig* cfgs = GLX.glXChooseFBConfig((Display*)disp, scr, nullptr, &ncfg);
        if (cfgs && ncfg > 0) {
            int attrs[] = { 0x2091 /*GLX_CONTEXT_MAJOR_VERSION_ARB*/, 3,
                            0x2092 /*GLX_CONTEXT_MINOR_VERSION_ARB*/, 3,
                            0x9126 /*GLX_CONTEXT_PROFILE_MASK_ARB*/, 0x0001 /*CORE*/, 0 };
            for (int i = 0; i < ncfg && !glxc; ++i) {
                XVisualInfo* vi = GLX.glXGetVisualFromFBConfig((Display*)disp, cfgs[i]);
                if (!vi) continue;
                GLXCtx ctx = GLX.glXCreateContextAttribsARB((Display*)disp, cfgs[i], nullptr, True, attrs);
                X.XFree(vi);
                if (ctx) { glxc = ctx; break; } }
            X.XFree(cfgs); }
        if (glxc) logDev("GL 3.3 core baglami olusturuldu"); }
    if (!glxc) {
        static int visAttr[] = { GLX_RGBA, True, GLX_DOUBLEBUFFER, True,
                                 GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 9, GLX_BLUE_SIZE, 8,
                                 GLX_DEPTH_SIZE, 24, None };
        int scr = X.XDefaultScreen((Display*)disp);
        XVisualInfo* vi = GLX.glXChooseVisual((Display*)disp, scr, visAttr);
        if (!vi) { logErr("GLX visual yok"); return false; }
        glxc = GLX.glXCreateContext((Display*)disp, vi, nullptr, True);
        X.XFree(vi);
        if (!glxc) { logErr("GL baglami olusturulamadi"); return false; }
        logDev("legacy GL baglami olusturuldu"); }
    if (!GLX.glXMakeCurrent((Display*)disp, (GLXDrawable)win, glxc)) {
        logErr("GL baglami aktiflestirilemedi"); return false; }
    return true; }
void Window::glContextDestroy() {
    if (disp && glxc) { GLX.glXDestroyContext((Display*)disp, glxc); glxc = nullptr; } }
void Window::setVSync(bool v) {
    if (GLX.glXSwapIntervalEXT) { GLX.glXSwapIntervalEXT((Display*)disp, (GLXDrawable)win, v ? 1 : 0); return; }
    if (GLX.glXSwapIntervalSGI) GLX.glXSwapIntervalSGI(v ? 1 : 0); }

} // namespace ck
#endif // !_WIN32
