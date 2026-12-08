package net.pokemonxdpc.port;

import android.graphics.Bitmap;

import java.io.File;
import java.io.FileOutputStream;
import java.nio.charset.StandardCharsets;

/**
 * The MINIGAMES' Emerald pictures and contest data, read from the player's own Emerald ROM when they pick it (with the
 * Pokédex entries, {@link GbaDexEntries}). Nothing from the ROM is shipped: this writes into the companion folder
 *   gbaart/front/<row>.png, <row>s.png   front sprites, both frames (64 x 128), normal and shiny
 *   gbaart/back/<row>.png, <row>s.png    back sprites (64 x 64)
 *   gbaart/ribbon_<n>.png                the 32 ribbons (32 x 32), in the order of the Gen 3 ribbon list
 *   gbaart/curtain.png                   the contest stage's curtain panel
 *   gbaart/crowd.png, crowd2.png         the audience (two frames: still and cheering), 128 x 24, repeated across the stage
 *   gbaart/rail.png, spot.png            the railing in front of them (32 x 16) and half the floor's spotlight (40 x 16)
 *   gbaart/judge.png                     the judge at his desk (64 x 64)
 *   contestdata.js                       every move's contest category, effect and combos; the 48 contest effects
 *   gbaart/fx/<tag>.png, contestfx.js    0.5.9: each move's effect pictures from its battle animation (a strip of frames each),
 *                                        and how long that animation runs (its waits, added up), for the contest's top screen
 *   gbaart.js                            what was made (the page locks CONTESTS until it says the data is there)
 * Rows are the game's own species rows (Gen 3 order, the same as XD's). The picture and palette tables are found by
 * their contents, so every Emerald works for them; the contest tables, ribbons and curtain are checked at the places they
 * sit in the English Emerald (BPEE), and searched for by contents where that is possible.
 */
final class GbaArt {
    private GbaArt() { }

    static final int ROWS = 412;

    /** Reads what it can; returns gbaart.js (never throws for a ROM that GbaDexEntries took). */
    static String write(byte[] d, File folder) {
        String code = new String(d, 0xAC, 4, StandardCharsets.US_ASCII);
        if (!code.startsWith("BPE")) {
            return status(false, false, "Contests and Emerald sprites need Pokémon Emerald (this ROM is " + GbaDexEntries.gameOf(code) + ").");
        }
        File dir = new File(folder, "gbaart");
        new File(dir, "front").mkdirs();
        new File(dir, "back").mkdirs();
        int sprites = 0;
        String note = "";
        try {
            sprites = sprites(d, dir);
        } catch (RuntimeException e) {
            note = "Sprites: " + e.getMessage();
        }
        boolean contest = false;
        try {
            String js = contestData(d);
            writeFile(new File(folder, "contestdata.js"), js.getBytes(StandardCharsets.UTF_8));
            contest = true;
        } catch (RuntimeException e) {
            note += (note.isEmpty() ? "" : " ") + "Contests: " + e.getMessage();
        } catch (Exception e) {
            note += (note.isEmpty() ? "" : " ") + "Contests: the data couldn't be written.";
        }
        boolean fx = false;
        try { fx = moveFx(d, folder, dir); } catch (RuntimeException ignored) { } // the TV's own burst without them
        try { ribbons(d, dir); } catch (RuntimeException ignored) { } // the page draws plain ribbons without them
        try { curtain(d, dir); } catch (RuntimeException ignored) { } // and a plain curtain
        String floor = null;
        try { floor = stage(d, dir); } catch (RuntimeException ignored) { } // and the drawn crowd and judge
        return status(sprites > 300, contest, note).replace("\"v\":1", "\"v\":3" + (fx ? ",\"fx\":1" : "") + (floor != null ? ",\"stage\":1,\"floor\":\"" + floor + "\"" : ""));
    }

    private static String status(boolean sprites, boolean contest, String note) {
        return "window.XDGbaArt&&XDGbaArt({\"sprites\":" + (sprites ? 1 : 0) + ",\"contest\":" + (contest ? 1 : 0) + ",\"v\":1,\"t\":"
                + System.currentTimeMillis() + ",\"note\":\"" + note.replace("\\", "").replace("\"", "'") + "\"});\n";
    }

    /* ---- bytes ---- */

    private static int u16(byte[] d, int at) { return (d[at] & 0xFF) | (d[at + 1] & 0xFF) << 8; }

    /** a ROM pointer (0x08xxxxxx) at d[at] as a file offset, or -1 */
    private static int ptr(byte[] d, int at) {
        if (at < 0 || at + 4 > d.length) return -1;
        int v = (d[at] & 0xFF) | (d[at + 1] & 0xFF) << 8 | (d[at + 2] & 0xFF) << 16 | (d[at + 3] & 0xFF) << 24;
        int o = v - 0x08000000;
        return v >= 0x08000000 && o < d.length ? o : -1;
    }

    private static int lzSize(byte[] d, int at) {
        if (at < 0 || at + 4 > d.length || d[at] != 0x10) return -1;
        return (d[at + 1] & 0xFF) | (d[at + 2] & 0xFF) << 8 | (d[at + 3] & 0xFF) << 16;
    }

    /** the GBA BIOS's LZ77 (type 0x10), or null */
    static byte[] lz(byte[] d, int at) {
        int n = lzSize(d, at);
        if (n <= 0 || n > 0x40000) return null;
        byte[] out = new byte[n];
        int o = 0, p = at + 4;
        try {
            while (o < n) {
                int f = d[p++] & 0xFF;
                for (int k = 0; k < 8 && o < n; k++) {
                    if ((f & (0x80 >> k)) != 0) {
                        int b1 = d[p] & 0xFF, b2 = d[p + 1] & 0xFF;
                        p += 2;
                        int back = ((b1 & 15) << 8 | b2) + 1, len = (b1 >> 4) + 3;
                        if (back > o) return null;
                        for (int i = 0; i < len && o < n; i++, o++) out[o] = out[o - back];
                    } else {
                        out[o++] = d[p++];
                    }
                }
            }
        } catch (ArrayIndexOutOfBoundsException e) {
            return null;
        }
        return out;
    }

    /** 16 BGR555 colours as ARGB; colour 0 clear when asked */
    private static int[] palette(byte[] b, int at, int count, boolean clear0) {
        int[] p = new int[count];
        for (int i = 0; i < count; i++) {
            int c = (b[at + 2 * i] & 0xFF) | (b[at + 2 * i + 1] & 0xFF) << 8;
            int r = (c & 31) * 255 / 31, g = (c >> 5 & 31) * 255 / 31, bl = (c >> 10 & 31) * 255 / 31;
            p[i] = (clear0 && i % 16 == 0) ? 0 : 0xFF000000 | r << 16 | g << 8 | bl;
        }
        return p;
    }

    /** 4bpp tiles laid out `cols` tiles wide, in tile order */
    private static int[] tiles(byte[] g, int start, int count, int cols, int[] pal, int palBase) {
        int rowsT = (count + cols - 1) / cols, w = cols * 8;
        int[] px = new int[w * rowsT * 8];
        for (int t = 0; t < count; t++)
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    int b = g[start + t * 32 + y * 4 + x / 2] & 0xFF, v = (x & 1) != 0 ? b >> 4 : b & 15;
                    px[((t / cols) * 8 + y) * w + (t % cols) * 8 + x] = pal[palBase + v];
                }
        return px;
    }

    private static void png(File to, int[] px, int w, int h) {
        Bitmap bm = Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888);
        File tmp = new File(to.getPath() + ".part");
        try (FileOutputStream out = new FileOutputStream(tmp)) {
            bm.compress(Bitmap.CompressFormat.PNG, 100, out);
        } catch (Exception e) {
            return;
        } finally {
            bm.recycle();
        }
        tmp.renameTo(to);
    }

    static void writeFile(File to, byte[] bytes) throws java.io.IOException {
        File tmp = new File(to.getPath() + ".part");
        try (FileOutputStream out = new FileOutputStream(tmp)) { out.write(bytes); }
        if (!tmp.renameTo(to)) throw new java.io.IOException("rename");
    }

    /* ---- the Pokémon pictures ---- */

    /** gMonFrontPicTable / gMonStillFrontPicTable / gMonBackPicTable: {pointer, size 0x800, tag = row}, in that order in the
     *  ROM; the animated front pictures hold two frames, the other two tables one (the back pictures come after the still ones) */
    private static int findPics(byte[] d, int frames, int from) {
        for (int b = from; b + 8 * ROWS < d.length; b += 4) {
            if (u16(d, b + 14) != 1) continue;
            boolean ok = true;
            for (int i = 1; i <= 12 && ok; i++) {
                int at = b + 8 * i;
                ok = u16(d, at + 4) == 0x800 && u16(d, at + 6) == i && lzSize(d, ptr(d, at)) == 0x800 * frames;
            }
            if (ok) return b;
        }
        throw new IllegalArgumentException("the sprite table wasn't found");
    }

    /** gMonPaletteTable / gMonShinyPaletteTable: {pointer, tag, 0}; tags are rows, or rows + 500 for the shiny ones */
    private static int findPalettes(byte[] d, int tagAdd) {
        for (int b = 0; b + 8 * ROWS < d.length; b += 4) {
            if (u16(d, b + 12) != 1 + tagAdd) continue;
            boolean ok = true;
            for (int i = 1; i <= 12 && ok; i++) {
                int at = b + 8 * i;
                ok = u16(d, at + 4) == i + tagAdd && u16(d, at + 6) == 0 && lzSize(d, ptr(d, at)) == 0x20;
            }
            if (ok) return b;
        }
        throw new IllegalArgumentException("the palette table wasn't found");
    }

    private static int sprites(byte[] d, File dir) {
        int front = findPics(d, 2, 0), still = findPics(d, 1, 0), back = findPics(d, 1, still + 8), pal = findPalettes(d, 0), shiny = findPalettes(d, 500);
        int made = 0;
        for (int r = 1; r < ROWS; r++) {
            if (r >= 252 && r <= 276) continue; // unused rows (the Gen 3 gap)
            byte[] p0 = lz(d, ptr(d, pal + 8 * r)), p1 = lz(d, ptr(d, shiny + 8 * r));
            if (p0 == null || p1 == null || p0.length < 32 || p1.length < 32) continue;
            int[] c0 = palette(p0, 0, 16, true), c1 = palette(p1, 0, 16, true);
            byte[] f = lz(d, ptr(d, front + 8 * r)), b = lz(d, ptr(d, back + 8 * r));
            if (f != null && f.length >= 0x1000) {
                png(new File(dir, "front/" + r + ".png"), tiles(f, 0, 128, 8, c0, 0), 64, 128);
                png(new File(dir, "front/" + r + "s.png"), tiles(f, 0, 128, 8, c1, 0), 64, 128);
                made++;
            }
            if (b != null && b.length >= 0x800) {
                png(new File(dir, "back/" + r + ".png"), tiles(b, 0, 64, 8, c0, 0), 64, 64);
                png(new File(dir, "back/" + r + "s.png"), tiles(b, 0, 64, 8, c1, 0), 64, 64);
            }
        }
        return made;
    }

    /* ---- contest data ---- */

    /** gContestEffects: 48 x {type 0-6, appeal, jam, 0}; the first four appeal 40, 60, 80 and 30 (2-8 hearts x 10) */
    static int findContestEffects(byte[] d) {
        for (int b = 0; b + 4 * 48 < d.length; b += 4) {
            if (d[b] != 0 || (d[b + 1] & 0xFF) != 40 || d[b + 2] != 0 || (d[b + 5] & 0xFF) != 60 || (d[b + 9] & 0xFF) != 80 || (d[b + 13] & 0xFF) != 30) continue;
            boolean ok = true;
            for (int i = 0; i < 48 && ok; i++) {
                int t = d[b + 4 * i] & 0xFF, a = d[b + 4 * i + 1] & 0xFF, j = d[b + 4 * i + 2] & 0xFF;
                ok = t <= 6 && a % 10 == 0 && a <= 80 && j % 10 == 0 && j <= 80 && d[b + 4 * i + 3] == 0;
            }
            if (ok) return b;
        }
        return -1;
    }

    /** gContestMoves: 355 x {effect, category (low 3 bits), combo starter id, combo moves[4], 0}; move 0 all zeros */
    static int findContestMoves(byte[] d) {
        outer:
        for (int b = 0; b + 8 * 355 < d.length; b += 4) {
            for (int i = 0; i < 8; i++) if (d[b + i] != 0) continue outer;
            int[] cats = new int[5];
            java.util.HashSet<Integer> effects = new java.util.HashSet<>();
            for (int m = 1; m < 355; m++) {
                int at = b + 8 * m;
                if ((d[at] & 0xFF) >= 48 || (d[at + 1] & 7) > 4 || (d[at + 1] & 0xF8) != 0 || d[at + 7] != 0) continue outer;
                cats[d[at + 1] & 7]++;
                effects.add(d[at] & 0xFF);
            }
            // every category used often and most effects used (the evolution table, also 8-byte records, fails this)
            boolean ok = effects.size() >= 30;
            for (int c : cats) ok &= c >= 30;
            if (ok) return b;
        }
        return -1;
    }

    /** the 48 effect descriptions: pointers to text; found by the first one ("A highly appealing move.") */
    private static int findEffectText(byte[] d, int eff) {
        for (int b = 0; b + 4 * 48 < d.length; b += 4) {
            if ((d[b + 3] & 0xFF) != 0x08) continue;
            int p = ptr(d, b);
            if (p < 0 || !GbaDexEntries.text(d, p, 40).startsWith("A highly appealing move")) continue;
            boolean ok = true;
            for (int i = 1; i < 48 && ok; i++) ok = ptr(d, b + 4 * i) >= 0;
            if (ok) return b;
        }
        return -1;
    }

    private static String json(String s) {
        StringBuilder b = new StringBuilder("\"");
        for (char c : s.toCharArray()) {
            if (c == '"' || c == '\\') b.append('\\').append(c);
            else if (c < 0x20) b.append(' ');
            else b.append(c);
        }
        return b.append('"').toString();
    }

    private static String contestData(byte[] d) {
        int eff = findContestEffects(d), moves = findContestMoves(d), names = GbaDexEntries.findMoveNames(d);
        if (eff < 0 || moves < 0) throw new IllegalArgumentException("the contest tables weren't found");
        int text = findEffectText(d, eff);
        StringBuilder js = new StringBuilder(40000);
        js.append("window.XDContestData&&XDContestData({\"v\":1,\"eff\":[");
        for (int i = 0; i < 48; i++) {
            int at = eff + 4 * i;
            if (i > 0) js.append(',');
            js.append('[').append(d[at] & 0xFF).append(',').append((d[at + 1] & 0xFF) / 10).append(',').append((d[at + 2] & 0xFF) / 10).append(',')
              .append(json(text >= 0 ? GbaDexEntries.text(d, ptr(d, text + 4 * i), 120) : "")).append(']');
        }
        js.append("],\"moves\":[");
        for (int m = 0; m < 355; m++) {
            int at = moves + 8 * m;
            if (m > 0) js.append(',');
            js.append('[').append(d[at + 1] & 7).append(',').append(d[at] & 0xFF).append(',').append(d[at + 2] & 0xFF).append(",[");
            boolean first = true;
            for (int k = 3; k < 7; k++) {
                if (d[at + k] == 0) continue;
                if (!first) js.append(',');
                js.append(d[at + k] & 0xFF);
                first = false;
            }
            js.append("],").append(json(names >= 0 ? GbaDexEntries.text(d, names + 13 * m, 13) : "")).append(']');
        }
        return js.append("]});\n").toString();
    }

    /* ---- ribbons and the curtain (checked where they sit in the English Emerald) ---- */

    private static void ribbons(byte[] d, File dir) {
        final int icons = 0x624280, pals = 0x623FF8, map = 0x624BF8;
        byte[] g = lz(d, icons);
        if (g == null || g.length != 12 * 512 || ptr(d, 0x624C78) != icons || ptr(d, 0x624C80) != pals) return;
        int[] pal = palette(d, pals, 80, true);
        for (int n = 0; n < 32; n++) {
            int icon = u16(d, map + 4 * n), p = u16(d, map + 4 * n + 2);
            if (icon > 11 || p > 4) return;
            png(new File(dir, "ribbon_" + n + ".png"), tiles(g, icon * 512, 16, 4, pal, p * 16), 32, 32);
        }
    }

    /** a region of a tileset laid out 16 tiles wide (as the ROM keeps the contest audience), x0/y0/w/h in tiles */
    private static int[] region(byte[] g, int tx0, int ty0, int tw, int th, int[] pal, int palBase) {
        int w = tw * 8;
        int[] px = new int[w * th * 8];
        for (int ty = 0; ty < th; ty++)
            for (int tx = 0; tx < tw; tx++) {
                int t = (ty0 + ty) * 16 + tx0 + tx;
                for (int y = 0; y < 8; y++)
                    for (int x = 0; x < 8; x++) {
                        int b = g[t * 32 + y * 4 + x / 2] & 0xFF, v = (x & 1) != 0 ? b >> 4 : b & 15;
                        px[(ty * 8 + y) * w + tx * 8 + x] = pal[palBase + v];
                    }
            }
        return px;
    }

    /** the appeal stage: the audience tiles (gContestAudienceGfx) in the contest's palette 1, and the judge's sprite with
     *  his own palette (checked where they sit in the English Emerald); returns the floor's colour as #rrggbb */
    private static String stage(byte[] d, File dir) {
        byte[] g = lz(d, 0xC1850C), p = lz(d, 0xC16E90), j = lz(d, 0xC1C3E4), jp = lz(d, 0xC1C6B8);
        if (g == null || p == null || g.length != 0x2000 || p.length != 0x200) return null;
        int[] pal = palette(p, 0, 256, false);
        png(new File(dir, "crowd.png"), region(g, 0, 0, 16, 3, pal, 16), 128, 24);
        png(new File(dir, "crowd2.png"), region(g, 0, 8, 16, 3, pal, 16), 128, 24);
        png(new File(dir, "rail.png"), region(g, 0, 3, 4, 2, pal, 16), 32, 16);
        int[] spot = region(g, 4, 3, 5, 2, pal, 16); // the left half of the spotlight under the judge's desk
        for (int y = 8; y < 16; y++) for (int x = 0; x < 8; x++) spot[y * 40 + x] = spot[40 + 1]; // its corner tile is the next floor band: plain floor
        png(new File(dir, "spot.png"), spot, 40, 16);
        if (j != null && jp != null && j.length == 0x800 && jp.length == 0x20) {
            png(new File(dir, "judge.png"), tiles(j, 0, 64, 8, palette(jp, 0, 16, true), 0), 64, 64);
        }
        int c = spot[40 + 1]; // its left edge: plain floor
        return String.format(java.util.Locale.ROOT, "#%06x", c & 0xFFFFFF);
    }

    private static void curtain(byte[] d, File dir) {
        byte[] t = lz(d, 0xC17AB0), m = lz(d, 0xC17980), p = lz(d, 0xC16E90);
        if (t == null || m == null || p == null || t.length != 0x2000 || m.length != 0x800 || p.length != 0x200) return;
        int[] pal = palette(p, 0, 256, false);
        final int x0 = 148, x1 = 240, h = 160, w = x1 - x0; // the right-hand panel of the 256 x 256 background
        int[] px = new int[w * h];
        for (int i = 0; i < m.length / 2; i++) {
            int e = u16(m, 2 * i), tile = e & 0x3FF, pl = e >> 12, tx = (i % 32) * 8, ty = (i / 32) * 8;
            if ((tile + 1) * 32 > t.length || ty >= h || tx + 8 <= x0 || tx >= x1) continue;
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    int b = t[tile * 32 + y * 4 + x / 2] & 0xFF, v = (x & 1) != 0 ? b >> 4 : b & 15;
                    int X = tx + ((e >> 10 & 1) != 0 ? 7 - x : x), Y = ty + ((e >> 11 & 1) != 0 ? 7 - y : y);
                    if (X >= x0 && X < x1 && Y < h) px[Y * w + X - x0] = pal[pl * 16 + v];
                }
        }
        png(new File(dir, "curtain.png"), px, w, h);
    }
    /* ---- 0.5.9: the moves' effects (battle animations) ---- */

    /** a table of {pointer, ..., tag at +tagAt}, 8 bytes an entry, whose tags count up from 10000 (the battle animations' own
     *  picture and palette tags) */
    private static int findTagTable(byte[] d, int tagAt) {
        for (int b = 0; b + 64 < d.length; b += 4) {
            boolean ok = true;
            for (int i = 0; i < 6 && ok; i++) ok = u16(d, b + 8 * i + tagAt) == 10000 + i && ptr(d, b + 8 * i) >= 0;
            if (ok) return b;
        }
        return -1;
    }

    /** gBattleAnims_Moves: 355 pointers to scripts, most of which begin by loading pictures (opcode 0 and a tag 10000 up) */
    private static int findMoveAnims(byte[] d) {
        for (int b = 0x100000; b + 4 * 355 < d.length; b += 4) {
            if (ptr(d, b) < 0) continue;
            int ok = 0, k = 1;
            for (; k < 40; k++) {
                int s = ptr(d, b + 4 * k);
                if (s < 0) break;
                if (d[s] == 0 && u16(d, s + 1) >= 10000 && u16(d, s + 1) < 10500) ok++;
            }
            if (k == 40 && ok >= 25) return b;
        }
        return -1;
    }

    /** sizes of the GBA's sprite shapes: [shape][size] = {w, h} */
    private static final int[][][] OAM = {{{8, 8}, {16, 16}, {32, 32}, {64, 64}}, {{16, 8}, {32, 8}, {32, 16}, {64, 32}}, {{8, 16}, {8, 32}, {16, 32}, {32, 64}}};

    /** one script read through: the picture tags it loads, the sizes of its sprites (by their template), and its waits in frames
     *  (delay n, and about 20 frames for each wait for the effects to finish); calls and jumps followed, the contest's branch taken */
    private static final class Walk {
        final java.util.LinkedHashSet<Integer> tags = new java.util.LinkedHashSet<>();
        final java.util.HashMap<Integer, int[]> size = new java.util.HashMap<>();
        int frames = 0, steps = 0;
    }

    private static void walk(byte[] d, int at, Walk w, int depth) {
        java.util.ArrayDeque<Integer> ret = new java.util.ArrayDeque<>();
        int p = at;
        while (p >= 0 && p < d.length && w.steps++ < 4000) {
            int op = d[p] & 0xFF;
            switch (op) {
                case 0x00: w.tags.add(u16(d, p + 1)); p += 3; break;
                case 0x01: case 0x09: case 0x1E: p += 3; break;
                case 0x02: {  // createsprite: template, battler, argc, args
                    int t = ptr(d, p + 1);
                    if (t >= 0 && t + 8 <= d.length) {
                        int tag = u16(d, t), oam = ptr(d, t + 4);
                        if (oam >= 0 && oam + 4 <= d.length && !w.size.containsKey(tag)) {
                            int shape = (d[oam + 1] & 0xFF) >> 6, sz = (d[oam + 3] & 0xFF) >> 6;
                            if (shape < 3) w.size.put(tag, OAM[shape][sz]);
                        }
                    }
                    p += 7 + 2 * (d[p + 6] & 0xFF);
                    break;
                }
                case 0x03: p += 7 + 2 * (d[p + 6] & 0xFF); break;   // createvisualtask
                case 0x04: w.frames += d[p + 1] & 0xFF; p += 2; break;  // delay
                case 0x05: w.frames += 20; p += 1; break;           // waitforvisualfinish
                case 0x06: case 0x07: case 0x0D: case 0x15: case 0x16: case 0x17: case 0x20: case 0x29: case 0x2F: p += 1; break;
                case 0x08: if (ret.isEmpty()) return; p = ret.pop(); break;  // end (or the end of a call)
                case 0x0A: case 0x0B: case 0x14: case 0x18: case 0x1A: case 0x22: case 0x23: case 0x28: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: p += 2; break;
                case 0x0C: p += 3; break;
                case 0x0E: if (depth + ret.size() > 8) return; ret.push(p + 5); p = ptr(d, p + 1); break;  // call
                case 0x0F: if (ret.isEmpty()) return; p = ret.pop(); break;  // return
                case 0x10: p += 4; break;
                case 0x11: p = ptr(d, p + 1); break;                 // the first of two turns
                case 0x12: p += 6; break;                            // jumpifmoveturn: go on
                case 0x13: p = ptr(d, p + 1); break;                 // goto
                case 0x19: p += 4; break;
                case 0x1B: case 0x26: case 0x27: p += 7; break;
                case 0x1C: p += 6; break;
                case 0x1D: p += 5; break;
                case 0x1F: p += 6 + 2 * (d[p + 5] & 0xFF); break;   // createsoundtask
                case 0x21: p += 8; break;                            // jumpargeq: go on
                case 0x24: p = ptr(d, p + 1); break;                 // jumpifcontest: a contest takes it
                case 0x25: p += 4; break;
                default: return;                                     // not known: stop here (what was read stays)
            }
        }
    }

    /** writes gbaart/fx/<tag>.png (frames side by side) for every picture a move loads, and contestfx.js:
     *  XDContestFx({"<move>":[frames,[tag,w,h,count],...],...}). True when it was written. */
    private static boolean moveFx(byte[] d, File folder, File dir) {
        int pics = findTagTable(d, 6), pals = findTagTable(d, 4), anims = findMoveAnims(d);
        if (pics < 0 || pals < 0 || anims < 0) return false;
        java.util.HashMap<Integer, Integer> picAt = new java.util.HashMap<>(), palAt = new java.util.HashMap<>();
        for (int i = 0; i < 400; i++) {
            int tg = u16(d, pics + 8 * i + 6);
            if (tg != 10000 + i) break;
            picAt.put(tg, pics + 8 * i);
        }
        for (int i = 0; i < 400; i++) {  // the palettes skip tags (pictures that share one), so by tag, not by place
            int tg = u16(d, pals + 8 * i + 4);
            if (tg < 10000 || tg >= 10500 || ptr(d, pals + 8 * i) < 0) break;
            palAt.put(tg, pals + 8 * i);
        }
        File fx = new File(dir, "fx");
        fx.mkdirs();
        java.util.HashMap<Integer, int[]> made = new java.util.HashMap<>();  // tag -> {w, h, count}
        StringBuilder js = new StringBuilder("window.XDContestFx&&XDContestFx({");
        int moves = 0;
        for (int m = 1; m < 355; m++) {
            int s = ptr(d, anims + 4 * m);
            if (s < 0) continue;
            Walk w = new Walk();
            walk(d, s, w, 0);
            StringBuilder list = new StringBuilder();
            int n = 0;
            for (int tag : w.tags) {
                if (n >= 3) break;
                int[] got = made.get(tag);
                if (got == null && picAt.containsKey(tag) && palAt.containsKey(tag)) {
                    int[] wh = w.size.containsKey(tag) ? w.size.get(tag) : new int[] {16, 16};
                    int pe = picAt.get(tag);
                    byte[] g = lz(d, ptr(d, pe));
                    int palPtr = ptr(d, palAt.get(tag));
                    byte[] pb = lz(d, palPtr);
                    if (pb == null && palPtr >= 0 && palPtr + 32 <= d.length) pb = java.util.Arrays.copyOfRange(d, palPtr, palPtr + 32);
                    int tilesPer = wh[0] / 8 * (wh[1] / 8), size = u16(d, pe + 4);
                    int count = g == null || tilesPer == 0 ? 0 : Math.min(Math.min(size, g.length) / 32 / tilesPer, 16);
                    if (count > 0 && pb != null && pb.length >= 32) {
                        int[] pal = palette(pb, 0, 16, true), px = new int[wh[0] * count * wh[1]];
                        for (int f = 0; f < count; f++) {
                            int[] one = tiles(g, f * tilesPer * 32, tilesPer, wh[0] / 8, pal, 0);
                            for (int y = 0; y < wh[1]; y++) System.arraycopy(one, y * wh[0], px, y * wh[0] * count + f * wh[0], wh[0]);
                        }
                        png(new File(fx, tag + ".png"), px, wh[0] * count, wh[1]);
                        got = new int[] {wh[0], wh[1], count};
                    } else {
                        got = new int[] {0, 0, 0};
                    }
                    made.put(tag, got);
                }
                if (got == null || got[2] == 0) continue;
                list.append(",[").append(tag).append(',').append(got[0]).append(',').append(got[1]).append(',').append(got[2]).append(']');
                n++;
            }
            js.append(moves++ == 0 ? "" : ",").append('"').append(m).append("\":[").append(Math.max(24, Math.min(w.frames, 240))).append(list).append(']');
        }
        js.append("});\n");
        try {
            writeFile(new File(folder, "contestfx.js"), js.toString().getBytes(StandardCharsets.UTF_8));
        } catch (java.io.IOException e) {
            return false;
        }
        return true;
    }

}
