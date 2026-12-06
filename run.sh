#!/bin/sh
# ============================================================
#  CRANK ENGINE - GUI RUN (editoru baslatir)
# ============================================================
cd "$(dirname "$0")"
if [ ! -x bin/crank_gui ]; then
    echo "[crank] ilk calistirma: derleme yapiliyor..."
    sh ./build.sh || exit 1
fi
exec ./bin/crank_gui "$@"
