#!/usr/bin/env python3
"""The companion page, companion/index.html, is made from its parts in companion/src (0.6.0):

  page_head.html   the page's start, up to <style>
  style.css        its styles
  page_body.html   </style> to the opening <script> of the page's own code
  NN_*.js          the page's code, by part, joined in name order (they share one script, as before)
  page_tail.html   </script> to the end

Edit the parts, then run:  python3 tools/companion/build_page.py        (writes companion/index.html)
                           python3 tools/companion/build_page.py --check (fails if index.html is not what the parts make)
The app still ships one file: index.html, made from the parts, is what the APK carries (build.gradle) and what the
workflow stamps with the version."""
import pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "companion" / "src"
OUT = ROOT / "companion" / "index.html"


def build() -> str:
    read = lambda name: (SRC / name).read_text(encoding="utf-8")
    parts = sorted(p for p in SRC.glob("[0-9][0-9]_*.js"))
    return read("page_head.html") + read("style.css") + read("page_body.html") + "".join(p.read_text(encoding="utf-8") for p in parts) + read("page_tail.html")


def main() -> int:
    page = build()
    if "--check" in sys.argv:
        now = OUT.read_text(encoding="utf-8")
        if now != page:
            print("companion/index.html is not what companion/src makes: run python3 tools/companion/build_page.py")
            return 1
        print("companion page: index.html matches its parts")
        return 0
    OUT.write_text(page, encoding="utf-8")
    print(f"companion page: index.html made from {len(sorted(SRC.glob('[0-9][0-9]_*.js')))} code parts ({len(page)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
