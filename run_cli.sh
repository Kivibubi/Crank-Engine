#!/bin/sh
# ============================================================
#  CRANK ENGINE - CLI RUN (komut satiri arayuzu)
#  Ornekler:
#    ./run_cli.sh new Oyunum --mode pro --dim 3d
#    ./run_cli.sh status
#    ./run_cli.sh entity add trigger --kind level_end --name bolum_sonu
#    ./run_cli.sh check && ./run_cli.sh build && ./run_cli.sh package pnp
#    ./run_cli.sh prefs set mouse sensitivity 3.5
#    ./run_cli.sh run
# ============================================================
cd "$(dirname "$0")"
if [ ! -x bin/crank_cli ]; then
    echo "[crank] ilk calistirma: derleme yapiliyor..."
    sh ./build.sh || exit 1
fi
exec ./bin/crank_cli "$@"
