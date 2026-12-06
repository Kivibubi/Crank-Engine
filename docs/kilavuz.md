# CRANK ENGINE - Turkce Kilavuz (Ozet)

## 1. GUI Editor (./run.sh)

- **Menuler**: Dosya (Yeni Proje Sihirbazi / Ac / Kaydet), Duzen (Tercihler),
  Varliklar (Klasor Olustur, Dosya Ekle, Yeni Dosya, Yeni Betik, Sil),
  Sahne (Yeni Sahne, Kaydet, Oyunu Calistir F5), Calisma Alani (2D/3D), Yardim.
- **Sol panel**: Hiyerarsi (varlik listesi) + Varliklar (proje agaci; cift tikla
  sahne/kod/resim/ses acar). Altindaki ikonlar: klasor olustur, dosya ekle (import),
  yeni dosya, yeni betik, sil.
- **Inspector**: secili varligin tum ozellikleri (konum/boyut/renk/mesaj/sonraki sahne/
  ses/gorsel/skor/hiz/kati/gorunur) veya sahne ozellikleri. Degisiklik otomatik kaydeder.
- **Alt panel**: Konsol + acik dosya sekmeleri. Kod editorunde hatalar kirmizi
  satir + durum cubugunda. "Betikleri Denetle" gcc/py_compile teshisi yapar.
- **Tercihler**: Fare (hassasiyet, invert Y), Ses (ac/kapa, klik sesleri, volume),
  Goruntu (vsync, tam ekran, r_speeds), Kontroller (tus esleme).
- **Derle ve Paketle**: Derle; PnP Zip; Steam; Epic; GOG; MS Store; kaynak .dll/.so.

## 2. CLI (./run_cli.sh)

Yaygin komutlar:
```
new <ad> --mode easy|pro --dim 2d|3d --platform linux|windows|both [--dir UST]
open <klasor>            status                     list
mkdir <k>                touch <d> [icerik]         import <d>...      rm <y>   mv <y> <ad>
script <python|cpp> <ad> scene new <ad> [--dim]    scene info
entity add <tip> [--kind K --name N --pos x,y,z --size w,h,d --message M --next S --sound D --score N]
entity list              entity set <id> <ozellik> <deger>
check                    build
package pnp|steam|epic|gog|msstore|datalib
prefs set mouse sensitivity 3.5     prefs set sound enabled off     prefs show
run [--scene scenes/x.cscene] [--data oyun_data.so]
```
Varlik turleri: player_spawn, trigger, prop, sprite, text, walker.

## 3. Profesyonel Mod Betikleri

### Python (scripts/ornak.py)
```python
import crankpy
crankpy.on("update", lambda m: crankpy.move(4, 0.02, 0, 0))   # id=4 kutuyu gezdir
crankpy.on("enter:collect", lambda m: crankpy.banner("Toplandi!"))
crankpy.run()
```
API: log, banner, add_score, move, set_pos, get_pos, set_visible, play,
next_level, quit_game, input_down, score, on, run.

### C++ (scripts/*.cpp -> build/<oyun>/bin/game_module.so)
```cpp
#include "crank_game_api.h"
static const CkApiTable* api;
extern "C" int  crank_module_start(const CkApiTable* a) { api = a; return 0; }
extern "C" void crank_module_update(double dt) { api->move(4, 0.02f, 0, 0); }
extern "C" void crank_module_event(const char* json) {}
extern "C" void crank_module_stop(void) {}
```

## 3a-b. 3D Görünüm: Döndürme Küpü

Viewport sag ust kosesindeki renkli kub, kamera yonunu gosterir. Kubbe bir yuzune
tiklarsan kamera o yone hizalanir; sag tikla surukleyerek serbest cevirebilirsin,
tekerlek ile yaklasirsin.

## 3b. Mesaj Baloncugu / Diyalog (metin dosyasi)

- `./run_cli.sh dialog new rehber` -> `assets/dialogs/rehber.dialog`
- Satir bicimi: `[Konusan] metin` veya `Konusan: metin` veya `metin`; `#` = yorum.
- npc varligi + Inspector'dan dosya secimi -> yakinlikta `[E] konus` ipucu;
  E: sonraki satir, ESC: kapat. trigger kind=`dialog` ise girilince otomatik acilir.
- Python betigi: `crankpy.say("Rehber", "Selam!")`

## 4. Paketleme

- **PnP**: build/<oyun>_PnP.zip icerisinde oyun klasoru + crank_run + calistir.sh/.bat
- **Steam**: steam/app_build_480.vdf + content/ (steamcmd ile yuklenir; appid'yi degistirin)
- **Epic**: epic/Build + .manifest JSON
- **GOG**: gog/goggame-*.json + Oyun/
- **MS Store**: msstore/package (AppxManifest.xml + paketi_olustur.bat; Windows'ta makeappx/signtool)
- **datalib**: tum varliklar tek C kaynagina gomulur -> Oyun_data.so (Linux) / Oyun_data.dll (Windows, mingw);
  crank_run --data Oyun_data.so ile dosyasiz oynanir.

## 5. Motor Mimarisi

libcrank_core (dynlib/fs/json/ini/math/zip) - libcrank_winx (X11/GLX + win32) -
libcrank_render (GL3.3, 1-bit fontlar, frustum culling) - libcrank_audio (ALSA mikser,
wav/mp3/ogg) - libcrank_world (entity/trigger/fizik/sahne io) - libcrank_script
(C++ modul + python koprusu) - libcrank_editor (proje/derle/paketle) -
libcrank_ui (CVGUI: kod/piksel/ses editorleri) - libcrank_res (sizden gelen
simgeler + klik sesleri + fontlar gomulu).
