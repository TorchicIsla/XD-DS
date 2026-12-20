"""Writes the version, the build number and this version's release notes into the companion page (CI, before packing).
   Usage: stamp_page.py <page> <DS_VERSION file> <CHANGELOG-dual-screen.md> <build number> [<last good build's changelog> <its number>]
   With the last good build's changelog, the page gets only what changed since that build: the bullets of this version that
   are new or reworded, under their headings ("What's new" in the companion is for this build, not the whole version).
   When WHATS-NEW-dual-screen.md (next to the changelog) has a section for this version, the page gets that section whole
   instead, with no "since build": the release's own What's new for players."""
import json
import os
import re
import sys

page, verfile, changelog, build = sys.argv[1:5]
prevfile = sys.argv[5] if len(sys.argv) > 5 else ""
prevnum = sys.argv[6] if len(sys.argv) > 6 else ""
ver = open(verfile, encoding="utf-8").read().strip()


def section(path):
    """this version's lines of a changelog"""
    out, on = [], False
    try:
        lines = open(path, encoding="utf-8").read().splitlines()
    except OSError:
        return out
    for line in lines:
        if line.startswith("## v"):
            if on:
                break
            on = line.strip() == "## v" + ver
            continue
        if on:
            out.append(line)
    return out


def bullets(lines):
    """(heading, bullet text) in order: a bullet is a "- " line and the lines under it that are not a new bullet or heading"""
    out, head, cur = [], "", None
    for line in lines:
        if line.startswith("#"):
            head, cur = line, None
        elif line.startswith("- "):
            cur = [line]
            out.append((head, cur))
        elif cur is not None and line.strip():
            cur.append(line)
    return [(h, "\n".join(b)) for h, b in out]


notes = section(changelog)
since = ""
whatsnew = section(os.path.join(os.path.dirname(os.path.abspath(changelog)), "WHATS-NEW-dual-screen.md"))
prev = section(prevfile) if prevfile and not any(l.strip() for l in whatsnew) else []
if any(l.strip() for l in whatsnew):
    notes = whatsnew
elif prev:
    old = {b for _, b in bullets(prev)}
    fresh, last = [], None
    for head, b in bullets(notes):
        if b in old:
            continue
        if head != last:
            fresh.append(head)
            last = head
        fresh.append(b)
    if fresh:
        notes = fresh
        since = prevnum
    else:
        notes = ["Fixes and small changes since build %s." % prevnum if prevnum else "Fixes and small changes."]
        since = prevnum
text = "\n".join(notes).strip()
s = open(page, encoding="utf-8").read()
s, n1 = re.subn(r"^const VER='[^']*',BLD='[^']*';", "const VER='%s',BLD='%s';" % (ver, build), s, count=1, flags=re.M)
s, n3 = re.subn(r"^const SINCE='[^']*';", "const SINCE='%s';" % since, s, count=1, flags=re.M)
js = json.dumps(text, ensure_ascii=False).replace("</", "<\\/") if text else "null"
s, n2 = re.subn(r"^const NOTES=null;", lambda m: "const NOTES=" + js + ";", s, count=1, flags=re.M)
if n1 != 1 or n2 != 1:
    sys.exit("stamp_page: the page's VER or NOTES line was not found")
open(page, "w", encoding="utf-8").write(s)
print("companion page: v%s build %s, %d lines of notes%s" % (ver, build, len(notes), " (since build %s)" % since if since else " (WHATS-NEW-dual-screen.md)" if any(l.strip() for l in whatsnew) else ""))
