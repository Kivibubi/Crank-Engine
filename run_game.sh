#!/bin/sh
# ============================================================
#  CRANK ENGINE - GAME RUN (derlenen oyunu calistirir)
#  Kullanim: ./run_game.sh <proje_klasoru> [--data <oyun_data.so>]
#  PnP paketi icindeki calistir.sh bunu otomatik yapar.
# ============================================================
cd "$(dirname "$0")"
if [ ! -x bin/crank_run ]; then
    echo "[crank] ilk calistirma: derleme yapiliyor..."
    sh ./build.sh || exit 1
fi
exec ./bin/crank_run "$@"
