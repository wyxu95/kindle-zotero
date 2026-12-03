"""One-time import after the new account has pulled its library and annotations."""
import json
import re
import shlex
import subprocess
import sys

host = sys.argv[1]
old = "/var/local/kindle-zotero/before-fork.db"


def remote(command, data=None):
    return subprocess.check_output(["ssh", host, command], input=data, text=True).strip()


def quote(text):
    return "'" + text.replace("'", "''") + "'"


user = remote(f"""sqlite3 -readonly {old} "select substr(library_id,3) from libraries where library_id like 'u:%'" """)
if not user.isdigit():
    raise SystemExit("Expected one personal library")
root = f"/mnt/us/zotero/accounts/{user}"
db = root + "/zotero.db"


def sql(statement):
    return remote(f"sqlite3 -bail -json {db}", f".timeout 5000\nATTACH '{old}' AS old;\n" + statement)


if sql("SELECT count(*) AS n FROM file_reading") != '[{"n":0}]':
    raise SystemExit("The destination already has reading history")
if sql("SELECT count(*) AS n FROM annotations") == '[{"n":0}]':
    raise SystemExit("Pull the account's annotation metadata first")
remote(f'''sqlite3 {db} ".backup /var/local/kindle-zotero/new-before-import.db"''')
files = json.loads(sql(f"""SELECT a.key, a.filename, a.md5, c.local_path FROM attachments a
    JOIN old.attachment_cache c ON a.key=c.attachment_key
    WHERE a.lib=0 AND c.library_id='u:{user}'""") or "[]")
updates = []
for f in files:
    key, source = f["key"], f["local_path"]
    if not re.fullmatch("[A-Z0-9]{8}", key) or not source.startswith("/mnt/us/kindle-zotero/data/pdf_cache/"):
        raise SystemExit("Unexpected attachment path")
    name = re.split(r"[/\\]", f["filename"])[-1]
    if name in ("", ".", ".."):
        name = key + ".pdf"
    folder = root + "/files/" + key
    dest = folder + "/" + name
    src, dst = map(shlex.quote, (source, dest))
    digest = remote(f"md5sum <{src}").split()[0]
    if digest != f["md5"]:
        print("Skipping changed attachment", key)
        continue
    remote(f"set -e; mkdir -p {folder}; cp {src} {dst}; cmp {src} {dst}")
    updates.append(f"UPDATE attachments SET state=2,localPath={quote(dest)} WHERE key='{key}';")

# Retain desktop-only notes locally. The new sync engine owns remote versions.
print(sql(f"""BEGIN IMMEDIATE;
{chr(10).join(updates)}
INSERT OR IGNORE INTO annotations
(key,parentKey,type,text,comment,color,pageLabel,sortIndex,position,dateModified,authorName,localOnly)
SELECT a.key,a.parent_attachment_key,a.annotation_type,coalesce(a.text,''),a.comment,a.color,a.page_label,
       a.sort_index,a.position_json,a.date_modified,coalesce(a.author_name,''),1
FROM old.annotations a JOIN attachments f ON f.key=a.parent_attachment_key
WHERE a.library_id='u:{user}' AND a.deleted=0 AND a.version=0;
INSERT INTO file_reading(attachmentKey,location)
SELECT r.attachment_key,'p:'||r.page_index FROM old.reading_state r
JOIN attachments a ON a.key=r.attachment_key WHERE r.library_id='u:{user}';
INSERT INTO reading_positions(attachmentKey,local,dirty)
SELECT r.attachment_key,cast(r.page_index AS TEXT),r.dirty FROM old.reading_state r
JOIN attachments a ON a.key=r.attachment_key WHERE r.library_id='u:{user}'
ON CONFLICT(attachmentKey) DO UPDATE SET local=excluded.local,dirty=excluded.dirty,
    remoteNew=(excluded.dirty=0 AND remote!='' AND remote!=excluded.local);
INSERT OR REPLACE INTO reading_state(itemKey,attachmentKey,location,openedMs)
SELECT coalesce(nullif(a.parentKey,''),a.key),a.key,'p:'||r.page_index,
       CASE WHEN r.dirty THEN coalesce(strftime('%s',r.last_read_at)*1000,0) ELSE 0 END
FROM old.reading_state r JOIN attachments a ON a.key=r.attachment_key
WHERE r.library_id='u:{user}' ORDER BY r.last_read_at;
COMMIT;
PRAGMA main.integrity_check;
SELECT count(*) AS cached FROM attachments WHERE state=2;
SELECT count(*) AS annotations,sum(localOnly) AS localOnly FROM annotations;
SELECT count(*) AS positions FROM file_reading;
SELECT sum(dirty) AS pending FROM reading_positions;"""))
