#!/bin/sh
# Switch the existing Zotero.kzotero shelf entry, keeping its icon and original launcher.
set -eu
host=${1:-kindle}
mode=${2:-fork}
case "$mode" in fork|restore) ;; *) exit 2 ;; esac
ssh "$host" "sh -s -- $mode" <<'DEVICE'
set -eu
entry=/mnt/userstore/extensions/kindle-zotero/bin/start.sh
backup=/var/local/kindle-zotero/before-fork.sh
fork=/mnt/userstore/extensions/zotero-fork/start.sh
test -f "$entry"
if pidof kindle-zotero zotero >/dev/null; then
    echo "Close the reader before switching the library entry." >&2
    exit 1
fi
if [ "$1" = restore ]; then
    cp "$backup" "$entry.new"
else
    test -x "$fork"
    test -f "$backup" || cp "$entry" "$backup"
    # Retain the installed Kindle launch context up to the application startup.
    grep -q '^mkdir -p "${DATA_ROOT}/data"' "$backup"
    sed '/^mkdir -p "${DATA_ROOT}\/data"/,$d' "$backup" > "$entry.new"
    printf 'exec /bin/sh "%s"\n' "$fork" >> "$entry.new"
fi
sh -n "$entry.new"
chmod 755 "$entry.new"
mv "$entry.new" "$entry"
DEVICE
