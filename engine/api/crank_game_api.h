// ============================================================
//  CRANK ENGINE - C oyun API'si (profesyonel mod C++ betikleri)
//  Oyun modulleri bu tabloyu kullanir; motor tarafindan doldurulur.
//  Ornek modul: templates/scripts/oyun_modulu.cpp
// ============================================================
#pragma once

typedef struct {
    void  (*log)(const char* msg);
    void  (*move)(int id, float dx, float dy, float dz);
    void  (*set_pos)(int id, float x, float y, float z);
    void  (*get_pos)(int id, float* x, float* y, float* z);
    void  (*set_visible)(int id, int v);
    void  (*play)(const char* asset, float vol);
    void  (*banner)(const char* text);
    void  (*add_score)(int n);
    int   (*get_score)(void);
    int   (*input)(const char* name);          // 1 = basili
    void  (*quit)(void);
    void  (*next_scene)(const char* path);
    double dt;
} CkApiTable;

// Oyun modulu sozlesmesi (extern "C" ile ihrac edilmeli):
//   int  crank_module_start(const CkApiTable* api)  -> 0 basarili
//   void crank_module_update(double dt)
//   void crank_module_event(const char* json)       // {"ev":"enter:collect","id":3,...}
//   void crank_module_stop(void)
