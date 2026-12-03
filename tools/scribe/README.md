# Kindle Scribe 3 edition

This fork builds on [Zotero for Kindle 0.18.8](https://github.com/ievlevpn/zotero-for-kindle/tree/v0.18.8).
The Scribe launcher sets `ZK_SCRIBE=1`. Set the same variable for a desktop preview.
The regular upstream launcher retains the upstream defaults.

## Reading PDFs

Drag the pen over text. The underline follows the selection and stays on lift.
Tap a category to save a highlight, or use Underline, Translate or Cancel.
Use a finger to turn pages and operate menus. Display → Pen → Write switches to
upstream freehand ink. Select returns to word selection.

| Zotero color | Category | Gray display |
| --- | --- | --- |
| Yellow | Important | Star and dotted border |
| Green | Definition & Theory | i and sawtooth border |
| Red | Misunderstand | Question mark and solid border |
| Orange | Critical & Mistyping | Exclamation mark and double border |
| Violet | Reference | Quotation mark and wavy border |
| Grey | Translation | A and dashed border |

A folded corner identifies a mark with a comment. Categories use the original
Zotero color values, including for existing annotations.

New PDFs open with margin trimming enabled. The paper cropper combines dense text
lines and gray thumbnails, samples up to eight pages and aligns mirrored margins
at a common scale. Each page contributes its own bounds, including wider figures.
Display settings retain the per-document choice. Manual zoom and column view keep
their own transforms. The cropper and mark designs are adapted from
[Kindle Zotero](https://github.com/wyxu95/kindle-zotero).

Translate sends the selected passage to the existing reader adapter at
`https://127.0.0.1:18761/V2/translate`, which uses its configured online service.
The app verifies TLS with the adapter's `loopback.crt` in
`/var/local/kindle-reader-translation-trial`. Start the adapter after a reboot.
Swipe longer results to change pages. Save Note attaches the translation to a
grey Zotero highlight.

## Build and update

Use the upstream Kindle toolchain and initialize the submodules. Build dependencies
inside the toolchain container before configuring Meson. The EPUB module and
shared resources can also come from the matching upstream 0.18.8 archive.

```sh
git submodule update --init --recursive
tools/docker/setup-image.sh
docker run --rm -v "$PWD":/src -w /src zk-kindlehf sh -ec '
    tools/build-fbink.sh
    tools/build-mupdf.sh kindle
    tools/build-crengine.sh kindle
    tools/build-net-deps.sh
'
tools/build-kindle.sh
```

For a Debian 12 ARM hard-float cross build targeting firmware 5.20.1.0.2,
compile `compat.c` with `arm-linux-gnueabihf-gcc -fPIC -c` and include the absolute
object path in Meson's `cpp_link_args`. This supplies the newer C++ runtime's
`arc4random` through the firmware's `getentropy`.

The scripts target an existing Scribe installation with the Zotero library
shortcut and the SSH alias `kindle`. The first install uses the matching release's
`share/` under `/mnt/us/zotero/` and `libzk-epub.so` under
`/mnt/userstore/extensions/zotero-fork/lib/`. Keep account credentials in the
upstream private account directory under `/var/local/zotero/`.

Close the reader and run the following from the repository root.

```sh
tools/scribe/deploy.sh kindle
tools/scribe/switch-entry.sh kindle
```

The existing Zotero cover opens `/mnt/userstore/extensions/zotero-fork/bin/zotero`
through the Scribe launcher. For later updates, rebuild and rerun the deploy
script. It updates the executables, PDF module and launcher. Match the EPUB
module and shared resources to the upstream version when rebasing. The Scribe
profile uses these builds for updates.

## Migration and rollback

For a one-time migration, close both readers and use SQLite's `.backup` to save
the Rust library as `/var/local/kindle-zotero/before-fork.db`. Pull Zotero metadata
and annotations into the new account first. Run `python3 tools/scribe/import-local.py kindle`
before opening a document. It copies existing files whose checksums match,
imports reading positions, and retains desktop-only annotations locally.
The new library uses its own database and attachment directory. PDF downloads
happen on open. Adjacent pages of the open document can be rendered in memory.

To switch the shelf entry back, close the reader and run
`tools/scribe/switch-entry.sh kindle restore`. This restores the original launcher
from `/var/local/kindle-zotero/before-fork.sh`. Each reader keeps its own local
edits. Sync pending changes before switching readers.
