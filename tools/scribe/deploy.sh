#!/bin/sh
# Refresh an installed Scribe fork. Install the matching release assets and EPUB module once.
set -eu
cd "$(dirname "$0")/../.."
host=${1:-kindle}
root=/mnt/userstore/extensions/zotero-fork
ssh "$host" "mkdir -p $root/bin $root/lib"
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
upload() {
    gzip -c "$1" > "$tmp"
    ssh "$host" "set -e; cd $root; gzip -dc >$2.new; chmod 755 $2.new; mv $2.new $2" < "$tmp"
}
upload build-kindle/dist/libzk-pdf.so lib/libzk-pdf.so
upload build-kindle/dist/zk-sync bin/zk-sync
upload build-kindle/dist/zotero bin/zotero
upload assets/launcher/Zotero.sh Zotero.sh
upload tools/scribe/start.sh start.sh
ssh "$host" "cd $root && bin/zotero --version && bin/zk-sync status"
