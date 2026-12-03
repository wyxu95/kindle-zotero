#!/bin/sh
# Kindle Scribe 3 keeps executables on userstore and account data on the USB volume.
set -eu
export ZK_HOME=/mnt/userstore/extensions/zotero-fork
export ZK_LIB_DIR="$ZK_HOME/lib"
export ZK_SCRIBE=1 ZK_PEN_DEVICE=/dev/input/stylus ZK_RAW_PEN=1 ZK_NO_WET_INK=1
unset LD_LIBRARY_PATH
# The native X11 window takes over from the library's short-lived open request.
lipc-set-prop com.lab126.appmgrd stop app://org.kindlezotero.reader 2>/dev/null || :
exec /bin/sh "$ZK_HOME/Zotero.sh"
