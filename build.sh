#!/bin/bash
# ============================================================
#  CRANK ENGINE - Derleme betigi (build.sh)
#  Motor kodu paylasilan kutuphanelerde (.so) tasinir;
#  simgeler + klik sesleri + fontlar libcrank_res.so icine
#  gomulur. Harici bagimlilik yok (tum sistem kutuphaneleri
#  calisma aninda dlopen ile yuklenir).
#  Kullanim: ./build.sh            (temiz derleme: ./build.sh clean)
# ============================================================
set -e
cd "$(dirname "$0")"

CXX=${CXX:-g++}
CXXFLAGS="-std=c++17 -O2 -fPIC -pthread -Iengine/sys -Iengine/winx -Iengine/render -Iengine/audio -Iengine/world -Iengine/script -Iengine/editor -Iengine/ui -Iengine/res -Iapps/gui"
BUILD=bin
LIB=lib
OBJ=obj

mkdir -p "$BUILD" "$LIB" "$OBJ"

if [ "$1" = "clean" ]; then
    echo "[crank] temizleniyor..."
    rm -rf "$BUILD" "$LIB" "$OBJ"
    exit 0
fi

# --- nesne derleyici yardimci ---
cxx() { # <cikti.o> <kaynak.cpp...>
    local out="$1"; shift
    $CXX $CXXFLAGS -c "$@" -o "$out"
}

echo "[crank] 1/4 kaynaklar gomuluyor (mkres: simgeler + klik sesleri + fontlar -> libcrank_res.so)"
$CXX $CXXFLAGS tools/mkres.cpp engine/sys/crank_core.cpp -o "$BUILD/mkres"
"$BUILD/mkres" engine_res engine/res/crank_res_data.c

echo "[crank] 2/4 cekirdek kutuphaneler (.so)"
cxx $OBJ/core.o engine/sys/crank_core.cpp
$CXX -shared $OBJ/core.o -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_core.so

cxx $OBJ/res.o engine/res/crank_res.cpp
cxx $OBJ/res_data.o engine/res/crank_res_data.c
$CXX -shared $OBJ/res.o $OBJ/res_data.o -L$LIB -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_res.so

cxx $OBJ/winx.o engine/winx/crank_winx.cpp
$CXX -shared $OBJ/winx.o -L$LIB -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_winx.so

cxx $OBJ/render.o engine/render/crank_render.cpp
$CXX -shared $OBJ/render.o -L$LIB -lcrank_res -lcrank_winx -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_render.so

cxx $OBJ/audio.o engine/audio/crank_audio.cpp
$CXX -shared $OBJ/audio.o -L$LIB -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_audio.so

cxx $OBJ/world.o engine/world/crank_world.cpp
cxx $OBJ/game.o engine/world/crank_game.cpp
$CXX -shared $OBJ/world.o $OBJ/game.o -L$LIB -lcrank_render -lcrank_winx -lcrank_audio -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_world.so

cxx $OBJ/script.o engine/script/crank_script.cpp
$CXX -shared $OBJ/script.o -L$LIB -lcrank_world -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_script.so

echo "[crank] 3/4 editor + CVGUI kutuphaneleri"
cxx $OBJ/editor.o engine/editor/crank_editor.cpp
cxx $OBJ/editor_pack.o engine/editor/crank_editor_pack.cpp
$CXX -shared $OBJ/editor.o $OBJ/editor_pack.o -L$LIB -lcrank_world -lcrank_script -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_editor.so

cxx $OBJ/ui.o engine/ui/crank_ui.cpp
cxx $OBJ/ui_code.o engine/ui/crank_ui_code.cpp
cxx $OBJ/ui_pixel.o engine/ui/crank_ui_pixel.cpp
cxx $OBJ/ui_sound.o engine/ui/crank_ui_sound.cpp
$CXX -shared $OBJ/ui.o $OBJ/ui_code.o $OBJ/ui_pixel.o $OBJ/ui_sound.o -L$LIB -lcrank_editor -lcrank_render -lcrank_winx -lcrank_audio -lcrank_res -lcrank_core -Wl,-rpath,'$ORIGIN' -o $LIB/libcrank_ui.so

echo "[crank] 4/4 uygulamalar (GUI editor + CLI + oyun calistirici)"
LIBS_CORE="-L$LIB -lcrank_core"
LIBS_ALL="-L$LIB -lcrank_ui -lcrank_editor -lcrank_script -lcrank_world -lcrank_audio -lcrank_render -lcrank_winx -lcrank_res -lcrank_core"
RPATH="-Wl,-rpath,\$ORIGIN/../lib"

$CXX $CXXFLAGS -Iapps/gui apps/gui/main.cpp apps/gui/gui_panels.cpp apps/gui/gui_dialogs.cpp \
    $LIBS_ALL $RPATH -o $BUILD/crank_gui

$CXX $CXXFLAGS apps/cli/main.cpp \
    -L$LIB -lcrank_editor -lcrank_script -lcrank_world -lcrank_winx -lcrank_core $RPATH -o $BUILD/crank_cli

$CXX $CXXFLAGS apps/run/main.cpp \
    -L$LIB -lcrank_script -lcrank_world -lcrank_audio -lcrank_render -lcrank_winx -lcrank_core $RPATH -o $BUILD/crank_run

echo ""
echo "[crank] DERLEM TAMAM"
echo "  lib/  : $(ls $LIB | tr '\n' ' ')"
echo "  bin/  : crank_gui (GUI editor) | crank_cli (CLI) | crank_run (oyun)"
echo "  calistirma: ./run.sh (GUI) | ./run_cli.sh (CLI) | ./run_game.sh"
