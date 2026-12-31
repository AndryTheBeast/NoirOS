#!/bin/sh
# esptool as it was downloaded: sh device/esptool/run.sh ARGUMENTS
D="$(cd "$(dirname "$0")" && pwd -W 2>/dev/null || pwd)"; PYTHONPATH="$D/lib;$D/src/esptool-5.7.0" PYTHONUTF8=1 exec python -u -m esptool "$@"
