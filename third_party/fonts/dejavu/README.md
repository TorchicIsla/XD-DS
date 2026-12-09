DejaVu Sans Bold, cut down to the symbols the companion uses that the game's own font has no letter for
(★ ▶ ◀ ⚙ ✓ ◆ ♥ ✉ ⇄ and the like). It is embedded in companion/src/style.css and companion/contest_tv.html as a
data URI (family XDSYM, after the game's font and before the system's).

Made from DejaVuSans-Bold.ttf with fontTools:

    pyftsubset DejaVuSans-Bold.ttf --text="<the symbols>" --flavor=woff2 --layout-features= --no-hinting \
      --drop-tables+=FFTM --output-file=DejaVuSans-Bold-symbols.woff2

License: LICENSE (Bitstream Vera / DejaVu, free to use, embed and redistribute).
