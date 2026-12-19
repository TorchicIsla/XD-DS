package net.pokemonxdpc.port;

import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.hardware.display.DisplayManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.system.Os;
import android.util.Log;
import android.view.Display;
import android.view.KeyEvent;

import dev.encounter.borealis.BorealisActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * The game's activity (dual-screen fork). The game itself runs on this activity's screen (the Thor's top screen);
 * when the device has a second screen, the companion (companion/index.html) is shown there in a {@link CompanionPresentation}.
 *
 * Data: the game's stream overlay writer (games/xd/src/stream_overlay.cpp) runs while XD_COMPANION=1 and tells us its folder
 * in XD_COMPANION_DIR. The page is copied into that folder, so party.js, ui/, font/ and faces/ (made from the player's disc)
 * sit next to it, exactly as for the PC drop-in.
 */
public final class XdActivity extends BorealisActivity implements DisplayManager.DisplayListener {
    private static final String TAG = "XDcompanion";
    private final Handler handler = new Handler(Looper.getMainLooper());
    private DisplayManager displays;
    private CompanionPresentation companion;
    private boolean pageCopied;
    private boolean inFront = true; // between onStart and onStop: the bottom screen only shows then
    private static final int PICK_GBA = 0x5801, EXPORT_GBA = 0x5802, PICK_ROM = 0x5803, EXPORT_REPORT = 0x5804, EXPORT_BACKUP = 0x5805, PICK_BACKUP = 0x5806, PICK_DATA = 0x5807, EXPORT_DATA = 0x5808;

    private final Runnable poll = new Runnable() {
        @Override public void run() {
            update();
            handler.postDelayed(this, companion == null ? 500 : 3000);
        }
    };

    /* Select + B / L / R drive the companion (B: back, L / R: previous / next page); Select + the D-pad moves the companion's
       highlight and Select + A taps it. The game never sees those presses (0.5.9.1: nor the button itself, Select included).
       0.5.9: the button is a setting (the companion's ⚙ ▸ COMPANION ▸ CONTROLLER): Select, L3 or R3. L3 and R3 never reach the game.
       0.5.9.1: one button does both, no setting for it any more: a TAP (let go within kTapMs, nothing used on the companion
       meanwhile) moves the controller to the bottom screen until the next tap; a HOLD works the companion only while the button
       is down (pressing it moves the controller there at once, letting go brings it back). The badge shows while it's there. */
    private static final long kTapMs = 300;
    private int ctlKey = KeyEvent.KEYCODE_BUTTON_SELECT;
    private boolean ctlOn;
    private boolean selectHeld; // the controller is on the bottom screen (the button is held, or was tapped)
    private boolean ctlDown, ctlWasOn, ctlUsed; // the button is down; the controller was there before this press; the companion was used meanwhile
    private long ctlDownAt;
    private final java.util.HashSet<Integer> swallowed = new java.util.HashSet<>();

    /** From the companion's settings: "sel", "l3" or "r3" (the second value, the old HOLD / SWITCH choice, isn't used any more). */
    void setCompanionButton(String which, boolean tap) {
        final int key = "l3".equals(which) ? KeyEvent.KEYCODE_BUTTON_THUMBL : "r3".equals(which) ? KeyEvent.KEYCODE_BUTTON_THUMBR : KeyEvent.KEYCODE_BUTTON_SELECT;
        handler.post(() -> {
            if (key == ctlKey) return;
            ctlKey = key;
            setCtlOn(false);
            selectHeld = false;
            ctlDown = false;
        });
    }

    private void setCtlOn(boolean on) {
        if (ctlOn == on) return;
        ctlOn = on;
        if (companion != null) companion.key(on ? "on" : "off");
    }

    /* 0.5.9.1: fishing on the companion: while its line is out, A hooks the fish there instead of reaching the game. The page
       asks again at each cast and bite; without that the A goes back to the game by itself after a few seconds (a page that
       stopped answering can't keep it). */
    private volatile long fishAUntil;
    private boolean fishASwallowed;
    void setFishA(boolean want) { fishAUntil = want ? android.os.SystemClock.uptimeMillis() + 8000 : 0; }

    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        final int k = e.getKeyCode(), a = e.getAction();
        if (k == KeyEvent.KEYCODE_BUTTON_A && companion != null) {
            if (a == KeyEvent.ACTION_DOWN && android.os.SystemClock.uptimeMillis() < fishAUntil) {
                if (e.getRepeatCount() == 0) companion.key("fa");
                fishASwallowed = true;
                return true;
            }
            if (a == KeyEvent.ACTION_UP && fishASwallowed) { fishASwallowed = false; return true; }
        }
        if (k == ctlKey) {
            if (a == KeyEvent.ACTION_DOWN && e.getRepeatCount() == 0) { // (a press whose release was lost starts over)
                ctlDown = true; ctlWasOn = ctlOn; ctlUsed = false; ctlDownAt = e.getEventTime();
                setCtlOn(true); // the controller is the companion's at once, for a hold
            } else if (a == KeyEvent.ACTION_UP && ctlDown) {
                ctlDown = false;
                final boolean tap = !ctlUsed && e.getEventTime() - ctlDownAt < kTapMs;
                // a tap switches (on if it was off, off if it was on); a hold gives the controller back, unless it was switched here before
                setCtlOn(tap ? !ctlWasOn : ctlWasOn);
            }
            selectHeld = ctlOn;
            return true; // the button is the companion's (Select too: a press that switches screens isn't the game's Select)
        }
        final String name = keyName(k);
        final boolean ours = name != null;
        if (ours && companion != null && a == KeyEvent.ACTION_DOWN && (selectHeld || swallowed.contains(k))) {
            if (ctlDown) ctlUsed = true; // used while held: a hold, whatever its length
            if (e.getRepeatCount() == 0 || name.length() == 2) { // the D-pad repeats while held
                swallowed.add(k);
                companion.key(name);
            }
            return true;
        }
        if (ours && a == KeyEvent.ACTION_UP && swallowed.remove(k)) return true; // its press went to the companion
        return super.dispatchKeyEvent(e);
    }

    private static String keyName(int k) {
        switch (k) {
            case KeyEvent.KEYCODE_BUTTON_B: return "b";
            case KeyEvent.KEYCODE_BUTTON_L1: return "l";
            case KeyEvent.KEYCODE_BUTTON_R1: return "r";
            case KeyEvent.KEYCODE_BUTTON_A: return "a";
            case KeyEvent.KEYCODE_DPAD_UP: return "up";
            case KeyEvent.KEYCODE_DPAD_DOWN: return "dn";
            case KeyEvent.KEYCODE_DPAD_LEFT: return "lt";
            case KeyEvent.KEYCODE_DPAD_RIGHT: return "rt";
            default: return null;
        }
    }

    /* the D-pad as a hat (some controllers send it that way): with Select held it moves the companion's highlight */
    private int hatX, hatY;

    @Override
    public boolean dispatchGenericMotionEvent(android.view.MotionEvent e) {
        if (companion != null && (e.getSource() & android.view.InputDevice.SOURCE_JOYSTICK) != 0) {
            final int x = Math.round(e.getAxisValue(android.view.MotionEvent.AXIS_HAT_X)), y = Math.round(e.getAxisValue(android.view.MotionEvent.AXIS_HAT_Y));
            if (selectHeld && (x != 0 || y != 0)) {
                if (ctlDown) ctlUsed = true; // used while held: a hold
                if (x != hatX || y != hatY) companion.key(y < 0 ? "up" : y > 0 ? "dn" : x < 0 ? "lt" : "rt");
                hatX = x; hatY = y;
                return true;
            }
            final boolean was = hatX != 0 || hatY != 0;
            hatX = x; hatY = y;
            if (was && x == 0 && y == 0 && selectHeld) return true;
        }
        return super.dispatchGenericMotionEvent(e);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        displays = (DisplayManager) getSystemService(Context.DISPLAY_SERVICE);
        try {
            if (secondDisplay() != null) {
                Os.setenv("XD_COMPANION", "1", true);
                Os.setenv("XD_STREAM_OVERLAY_MOVING", "0", true); // moving pictures start a second program: not on a phone
            }
        } catch (Exception e) {
            Log.w(TAG, "setenv failed", e);
        }
        unpackPipelineList();
        super.onCreate(savedInstanceState);
        displays.registerDisplayListener(this, handler);
        handler.post(poll);
        handler.postDelayed(stats, 60_000);
    }

    /* 0.5.9 (logs, OPTIMIZATION_ROADMAP stage 1): once a minute, for comparing builds and Thor models: the battery (level,
       charging, temperature, the current drawn), Android's own thermal status and headroom (supported APIs: nothing is set,
       AYN's thermal control stays in charge), the app's memory as Android counts it (PSS, Java and native) and the device
       (model, memory size, so a Base, Pro or Max can be told apart in a report). Read on a background thread. */
    private final Runnable stats = new Runnable() {
        @Override
        public void run() {
            final Context app = getApplicationContext();
            new Thread(() -> {
                try { Log.i(TAG, statsLine(app)); } catch (Throwable t) { Log.w(TAG, "[device stats] failed", t); }
            }, "xd-stats").start();
            handler.postDelayed(this, 60_000);
        }
    };

    private static String statsLine(Context c) {
        final StringBuilder b = new StringBuilder("[device stats] ");
        final android.content.Intent bat = c.registerReceiver(null, new android.content.IntentFilter(android.content.Intent.ACTION_BATTERY_CHANGED));
        if (bat != null) {
            final int level = bat.getIntExtra(android.os.BatteryManager.EXTRA_LEVEL, -1), scale = bat.getIntExtra(android.os.BatteryManager.EXTRA_SCALE, 100);
            final int plugged = bat.getIntExtra(android.os.BatteryManager.EXTRA_PLUGGED, 0), temp = bat.getIntExtra(android.os.BatteryManager.EXTRA_TEMPERATURE, -1);
            b.append("battery ").append(scale > 0 && level >= 0 ? level * 100 / scale : -1).append('%')
             .append(plugged != 0 ? " (charging)" : " (on battery)");
            if (temp >= 0) b.append(", ").append(temp / 10).append('.').append(temp % 10).append(" C");
        }
        final android.os.BatteryManager bm = (android.os.BatteryManager) c.getSystemService(Context.BATTERY_SERVICE);
        if (bm != null) {
            final int ua = bm.getIntProperty(android.os.BatteryManager.BATTERY_PROPERTY_CURRENT_NOW);
            if (ua != Integer.MIN_VALUE && ua != 0) b.append(", current ").append(Math.abs(ua) >= 10000 ? ua / 1000 : ua).append(" mA");
        }
        final android.os.PowerManager pm = (android.os.PowerManager) c.getSystemService(Context.POWER_SERVICE);
        if (pm != null && android.os.Build.VERSION.SDK_INT >= 29) {
            final String[] names = {"none", "light", "moderate", "severe", "critical", "emergency", "shutdown"};
            final int st = pm.getCurrentThermalStatus();
            b.append(" | thermal ").append(st >= 0 && st < names.length ? names[st] : String.valueOf(st));
            if (android.os.Build.VERSION.SDK_INT >= 30) {
                final float head = pm.getThermalHeadroom(10);
                if (!Float.isNaN(head)) b.append(String.format(java.util.Locale.ROOT, ", headroom %.2f (1.00 = throttling)", head));
            }
        }
        final android.os.Debug.MemoryInfo mi = new android.os.Debug.MemoryInfo();
        android.os.Debug.getMemoryInfo(mi);
        b.append(" | app memory (PSS) ").append(mi.getTotalPss() / 1024).append(" MB: Java ")
         .append(mi.dalvikPss / 1024).append(", native ").append(mi.nativePss / 1024).append(", graphics ")
         .append(parseMb(mi.getMemoryStat("summary.graphics"))).append(" MB");
        final android.app.ActivityManager am = (android.app.ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE);
        if (am != null) {
            final android.app.ActivityManager.MemoryInfo m = new android.app.ActivityManager.MemoryInfo();
            am.getMemoryInfo(m);
            b.append(" | device ").append(android.os.Build.MANUFACTURER).append(' ').append(android.os.Build.MODEL)
             .append(", ").append(m.totalMem / (1024L * 1024L)).append(" MB total, ").append(m.availMem / (1024L * 1024L))
             .append(" MB free").append(m.lowMemory ? " (low)" : "");
        }
        return b.toString();
    }

    private static long parseMb(String kb) {
        try { return kb == null ? -1 : Long.parseLong(kb.trim()) / 1024; } catch (NumberFormatException e) { return -1; }
    }

    /* The bottom screen is a separate window: Android leaves it up when the app goes to the background or the device sleeps,
       so it is hidden here and shown again on return (the page is kept, so it comes back on the same screen). */
    @Override
    protected void onStart() {
        super.onStart();
        inFront = true;
        if (companion != null) companion.wake();
        update();
    }

    @Override
    protected void onStop() {
        inFront = false;
        if (companion != null) companion.sleep();
        super.onStop();
    }

    @Override
    protected void onDestroy() {
        closeTv();
        handler.removeCallbacks(poll);
        handler.removeCallbacks(stats);
        if (displays != null) displays.unregisterDisplayListener(this);
        hide();
        super.onDestroy();
    }

    /** The first screen that is not this activity's own: the Thor's bottom screen. */
    private Display secondDisplay() {
        Display own = getWindowManager().getDefaultDisplay();
        Display[] pres = displays.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION);
        for (Display d : pres) if (d.getDisplayId() != own.getDisplayId()) return d;
        for (Display d : displays.getDisplays()) if (d.getDisplayId() != own.getDisplayId()) return d;
        return null;
    }

    private void update() {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        Display d = secondDisplay();
        if (dir == null || d == null || isFinishing()) { if (d == null) hide(); return; }
        if (!pageCopied) pageCopied = copyPage(new File(dir, "companion.html"));
        if (companion != null && companion.getDisplay().getDisplayId() != d.getDisplayId()) hide();
        if (companion == null && pageCopied && inFront) {
            try {
                companion = new CompanionPresentation(this, d, "file://" + new File(dir, "companion.html").getAbsolutePath(), new File(dir));
                companion.show();
                Log.i(TAG, "companion on display " + d.getDisplayId() + " (" + d.getName() + ")");
            } catch (Exception e) {
                Log.e(TAG, "companion could not open on display " + d.getDisplayId(), e);
                companion = null;
            }
        }
    }

    private void hide() {
        if (companion != null) {
            try { companion.dismiss(); } catch (Exception ignored) { }
            companion = null;
        }
    }

    /** assets/companion/index.html -> <overlay folder>/companion.html (every start, so a new APK brings its new page); also
     *  the contest's top-screen page, contest_tv.html. */
    private boolean copyPage(File to) {
        copyAsset("companion/contest_tv.html", new File(to.getParentFile(), "contest_tv.html"));
        return copyAsset("companion/index.html", to);
    }

    /* 1.1 (a smaller download): the game's pipeline list (assets/initial_pipeline_cache.db, about 27 MB) now ships compressed
       in the APK (under 1 MB), so it is unpacked here once per install or update, before the game starts. Aurora and
       shader_prep.cpp open it by the relative name "initial_pipeline_cache.db", and SDL looks for a relative name in the
       app's internal storage (getFilesDir()) before the assets, so they read this plain copy with its fast seeks. If the
       unpack fails (a full device), nothing is lost: SDL falls back to the compressed asset, which works, only slower to
       read at start-up. A stamp of the APK's install time and version says when the copy is current. */
    private void unpackPipelineList() {
        final String name = "initial_pipeline_cache.db";
        final File out = new File(getFilesDir(), name);
        final File stampFile = new File(getFilesDir(), name + ".stamp");
        String stamp;
        try {
            final android.content.pm.PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), 0);
            stamp = info.lastUpdateTime + " " + info.getLongVersionCode();
        } catch (Exception e) {
            stamp = "unknown";
        }
        if (out.isFile() && stamp.equals(readSmall(stampFile))) {
            Log.i(TAG, "[pipeline list] unpacked copy is current (" + out.length() + " bytes)");
            return;
        }
        final long t0 = android.os.SystemClock.elapsedRealtime();
        final File part = new File(getFilesDir(), name + ".part");
        stampFile.delete(); // a copy without its stamp is unpacked again next start
        try (InputStream in = getAssets().open(name); OutputStream o = new FileOutputStream(part)) {
            copy(in, o);
        } catch (java.io.FileNotFoundException e) {
            // a build without the list: drop an old copy so it can't stand in for a missing one
            part.delete();
            out.delete();
            Log.w(TAG, "[pipeline list] not in this APK; shaders are compiled when first drawn");
            return;
        } catch (Exception e) {
            part.delete();
            Log.e(TAG, "[pipeline list] unpacking failed; the game reads the compressed copy in the APK instead", e);
            return;
        }
        if (!part.renameTo(out)) {
            part.delete();
            Log.e(TAG, "[pipeline list] couldn't put the unpacked copy in place; the game reads the copy in the APK instead");
            return;
        }
        try (OutputStream o = new FileOutputStream(stampFile)) {
            o.write(stamp.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        } catch (Exception e) {
            Log.w(TAG, "[pipeline list] couldn't write the stamp; it will be unpacked again next start", e);
        }
        Log.i(TAG, "[pipeline list] unpacked " + out.length() + " bytes to " + out.getPath() + " in "
                + (android.os.SystemClock.elapsedRealtime() - t0) + " ms");
    }

    private static String readSmall(File f) {
        try (InputStream in = new java.io.FileInputStream(f)) {
            final byte[] b = new byte[256];
            final int n = in.read(b);
            return n > 0 ? new String(b, 0, n, java.nio.charset.StandardCharsets.UTF_8) : "";
        } catch (Exception e) {
            return "";
        }
    }

    private boolean copyAsset(String name, File to) {
        try (InputStream in = getAssets().open(name); OutputStream out = new FileOutputStream(to)) {
            byte[] buf = new byte[16384];
            for (int n; (n = in.read(buf)) > 0; ) out.write(buf, 0, n);
            return true;
        } catch (Exception e) {
            Log.e(TAG, "copying " + name + " failed", e);
            return false;
        }
    }

    /* ---- 0.6.0: contests on the top screen. While a contest runs the game is paused (games/xd/src/stream_overlay.cpp opens
       an empty menu page) and this lays contest_tv.html over the game's picture; the companion runs the contest and sends
       each moment here ("Hoenn TV"). The page takes no touches or buttons: the controls are on the bottom screen. ---- */
    private android.webkit.WebView tv;
    private String tvLast;
    private boolean tvReady;

    /** a moment of the contest as JSON (already checked by the bridge), or null to take the TV away */
    void tv(final String json) {
        runOnUiThread(() -> {
            if (json == null) { closeTv(); return; }
            tvLast = json;
            if (tv == null) openTv();
            else if (tvReady) tv.evaluateJavascript("window.XDTv&&XDTv(" + json + ")", null);
        });
    }

    @android.annotation.SuppressLint("SetJavaScriptEnabled")
    private void openTv() {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null || !new File(dir, "contest_tv.html").exists()) return;
        android.webkit.WebView w = new android.webkit.WebView(this);
        w.setBackgroundColor(android.graphics.Color.BLACK);
        android.webkit.WebSettings ws = w.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setAllowFileAccess(true);
        ws.setAllowFileAccessFromFileURLs(true);      // gbaart/ and font/ beside the page
        ws.setAllowUniversalAccessFromFileURLs(true);
        ws.setCacheMode(android.webkit.WebSettings.LOAD_NO_CACHE);
        ws.setMediaPlaybackRequiresUserGesture(false); // the contest's music starts by itself
        w.setFocusable(false);                        // the controller stays with the game's window
        w.setFocusableInTouchMode(false);
        w.setOnTouchListener((v, e) -> true);
        tvReady = false;
        w.setWebViewClient(new android.webkit.WebViewClient() {
            @Override public void onPageFinished(android.webkit.WebView view, String url) {
                tvReady = true;
                if (tv == view && tvLast != null) view.evaluateJavascript("window.XDTv&&XDTv(" + tvLast + ")", null);
            }
        });
        addContentView(w, new android.view.ViewGroup.LayoutParams(android.view.ViewGroup.LayoutParams.MATCH_PARENT, android.view.ViewGroup.LayoutParams.MATCH_PARENT));
        tv = w;
        w.loadUrl("file://" + new File(dir, "contest_tv.html").getAbsolutePath());
        Log.i(TAG, "contest: the TV is on the top screen");
    }

    private void closeTv() {
        if (tv == null) return;
        android.webkit.WebView w = tv;
        tv = null;
        tvLast = null;
        try {
            android.view.ViewParent parent = w.getParent();
            if (parent instanceof android.view.ViewGroup) ((android.view.ViewGroup) parent).removeView(w);
            w.destroy();
        } catch (Exception ignored) { }
        Log.i(TAG, "contest: the TV is off");
    }

    /* ---- Gen 3 trade: the GBA save comes from (and goes back to) the phone through Android's file picker ---- */
    private File gbaDir() {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null) return null;
        File g = new File(dir, "gba");
        g.mkdirs();
        return g;
    }

    void pickGba() {
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, PICK_GBA);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    /** Pokédex entries from the player's Emerald ROM (GbaDexEntries): the ROM is read once and not kept. */
    void pickRom() {
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, PICK_ROM);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    private void readRom(Uri uri) {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null || dir.isEmpty()) return;
        final File folder = new File(dir);
        new Thread(() -> {
            String status;
            try (InputStream in = getContentResolver().openInputStream(uri)) {
                if (in == null) throw new IllegalArgumentException("The file couldn't be opened.");
                java.io.ByteArrayOutputStream buf = new java.io.ByteArrayOutputStream(0x1000000);
                byte[] b = new byte[1 << 16];
                for (int n; (n = in.read(b)) > 0; ) {
                    buf.write(b, 0, n);
                    if (buf.size() > 0x2000000) throw new IllegalArgumentException("That file is too big to be a GBA ROM.");
                }
                byte[] rom = buf.toByteArray();
                String js = GbaDexEntries.read(rom);
                writeText(new File(folder, "entries.js"), js);
                // 0.6.0: the MINIGAMES' Emerald sprites, ribbons, curtain and contest data (Emerald only; gbaart.js tells the page)
                try { writeText(new File(folder, "gbaart.js"), GbaArt.write(rom, folder)); } catch (Exception e) { Log.w(TAG, "ROM art", e); }
                status = "window.XDRom&&XDRom({\"ok\":1,\"t\":" + System.currentTimeMillis() + "});\n";
            } catch (Exception e) {
                String m = e instanceof IllegalArgumentException ? e.getMessage() : "The ROM couldn't be read.";
                status = "window.XDRom&&XDRom({\"ok\":0,\"t\":" + System.currentTimeMillis() + ",\"msg\":\"" + m.replace("\\", "").replace("\"", "'") + "\"});\n";
                Log.w(TAG, "ROM entries", e);
            }
            try { writeText(new File(folder, "rom.js"), status); } catch (Exception ignored) { }
        }, "xd-rom").start();
    }

    /* ---- ORRE DS's data file (orre_ds.json): picked like the GBA ROM, kept in the game's data folder (the companion
       folder's parent), read by the game at its next start (src/orre_ds_data_load.cpp). datafile.js tells the page. ---- */
    private File dataFolder() {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null || dir.isEmpty()) return null;
        return new File(dir).getParentFile();
    }

    private void dataStatus(boolean ok, String what, String msg) {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null || dir.isEmpty()) return;
        String m = msg == null ? "" : msg.replace("\\", "").replace("\"", "'").replace('\n', ' ').replace('\r', ' ');
        try {
            writeText(new File(dir, "datafile.js"), "window.XDDataFile&&XDDataFile({\"ok\":" + (ok ? 1 : 0) + ",\"what\":\"" + what + "\",\"t\":"
                    + System.currentTimeMillis() + ",\"msg\":\"" + m + "\"});\n");
        } catch (Exception ignored) { }
    }

    void pickData() {
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, PICK_DATA);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    /** SAVE A COPY: the file in use (the player's own, else the built-in copy the game wrote) out to where the player picks. */
    void exportData() {
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("application/json");
                i.putExtra(Intent.EXTRA_TITLE, "orre_ds.json");
                startActivityForResult(i, EXPORT_DATA);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    /** BUILT-IN: the player's file is put aside (orre_ds.off.json), so the next start uses the built-in values. */
    void removeData() {
        File f = dataFolder();
        if (f == null) return;
        File own = new File(f, "orre_ds.json");
        if (!own.exists()) { dataStatus(true, "off", ""); return; }
        File off = new File(f, "orre_ds.off.json");
        off.delete();
        if (own.renameTo(off)) dataStatus(true, "off", "");
        else dataStatus(false, "off", "The file couldn't be removed.");
    }

    private void readData(Uri uri, boolean export) {
        final File f = dataFolder();
        if (f == null) return;
        new Thread(() -> {
            try {
                if (export) {
                    File own = new File(f, "orre_ds.json"), def = new File(f, "orre_ds.default.json");
                    File from = own.exists() ? own : def;
                    if (!from.exists()) throw new IllegalArgumentException("Start the game once first: it writes the built-in file.");
                    try (InputStream in = new java.io.FileInputStream(from); OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                        if (out == null) throw new java.io.IOException("no file");
                        copy(in, out);
                    }
                    dataStatus(true, "saved", own.exists() ? "your file" : "the built-in file");
                    return;
                }
                java.io.ByteArrayOutputStream buf = new java.io.ByteArrayOutputStream();
                try (InputStream in = getContentResolver().openInputStream(uri)) {
                    if (in == null) throw new java.io.IOException("no file");
                    byte[] b = new byte[8192];
                    for (int n; (n = in.read(b)) > 0; ) {
                        buf.write(b, 0, n);
                        if (buf.size() > 256 * 1024) throw new IllegalArgumentException("That file is too big to be an XD: DS data file.");
                    }
                }
                String text = buf.toString("UTF-8");
                if (text.startsWith("\uFEFF")) text = text.substring(1);
                try {
                    new org.json.JSONObject(text);
                } catch (org.json.JSONException e) {
                    throw new IllegalArgumentException("That file isn't JSON: " + e.getMessage());
                }
                f.mkdirs();
                writeText(new File(f, "orre_ds.json"), text);
                dataStatus(true, "picked", displayName(uri));
            } catch (Exception e) {
                String m = e instanceof IllegalArgumentException ? e.getMessage() : "The file couldn't be " + (export ? "saved." : "read.");
                dataStatus(false, export ? "saved" : "picked", m);
                Log.w(TAG, "XD: DS data file", e);
            }
        }, "xd-datafile").start();
    }

    private static void writeText(File f, String s) throws java.io.IOException {
        File part = new File(f.getPath() + ".part");
        try (OutputStream out = new FileOutputStream(part)) { out.write(s.getBytes(java.nio.charset.StandardCharsets.UTF_8)); }
        if (!part.renameTo(f)) throw new java.io.IOException("rename");
    }

    /** SAVE A REPORT on the companion's status screen: the page's part, this app's recent log; the player picks where it goes. */
    void exportReport(String pageText) {
        String dir = null;
        try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
        if (dir == null || dir.isEmpty()) return;
        final File folder = new File(dir);
        new Thread(() -> {
            /* ask the game for a picture of the top screen; it lands in shot/f0.png within a moment */
            File shot = new File(new File(folder, "shot"), "f0.png");
            long asked = System.currentTimeMillis();
            try {
                writeText(new File(folder, "companion_shot.txt"), "1");
            } catch (Exception ignored) { }
            StringBuilder b = new StringBuilder();
            b.append("Pokemon XD Dual Screen report, ").append(new java.util.Date()).append("\n");
            b.append("device: ").append(android.os.Build.MANUFACTURER).append(' ').append(android.os.Build.MODEL)
             .append(", Android ").append(android.os.Build.VERSION.RELEASE).append("\n\n");
            b.append("==== companion page ====\n").append(pageText).append("\n\n");
            /* the test kit's MAP UNOWN ROOMS: one line per room (walkable ground, packed) */
            for (String pn : new String[] {"unown_places.txt", "legend_places.txt", "fish_water.txt"}) {
                File places = new File(folder, pn);
                if (!places.isFile() || places.length() <= 0 || places.length() >= 65536) continue;
                try {
                    byte[] pb = new byte[(int) places.length()];
                    try (java.io.DataInputStream in = new java.io.DataInputStream(new java.io.FileInputStream(places))) { in.readFully(pb); }
                    b.append("==== ").append(pn).append(" ====\n").append(new String(pb, "UTF-8")).append("\n");
                } catch (Exception e) {
                    b.append("(").append(pn).append(" could not be read: ").append(e.getMessage()).append(")\n\n");
                }
            }
            File maps = new File(folder, "unown_maps.txt");
            if (maps.isFile() && maps.length() > 0 && maps.length() < 8 * 1024 * 1024) {
                try {
                    byte[] mb = new byte[(int) maps.length()];
                    try (java.io.DataInputStream in = new java.io.DataInputStream(new java.io.FileInputStream(maps))) { in.readFully(mb); }
                    b.append("==== unown_maps.txt ====\n").append(new String(mb, "UTF-8")).append("\n");
                } catch (Exception e) {
                    b.append("(unown_maps.txt could not be read: ").append(e.getMessage()).append(")\n\n");
                }
            }
            /* 0.5.9.1: the start of this run too (the newest 800 lines below lose it after a few minutes of play, and with it the
               lines that say what was made at start-up: the routes, the grass, the mods): the first 250 lines (without the data mods' one-per-number lines) of the game's own log
               file of this run (logs/play_<date>_p<this process>.log; else the newest play log) */
            try {
                final String mine = "_p" + android.os.Process.myPid() + ".log";
                File best = null;
                for (File logs : new File[] {new File(getFilesDir(), "logs"), new File(folder.getParentFile(), "logs")}) {
                    final File[] all = logs.listFiles();
                    if (all == null) continue;
                    for (File f : all) {
                        final String n = f.getName();
                        if (!n.startsWith("play_") || !n.endsWith(".log")) continue;
                        if (n.endsWith(mine)) { best = f; break; }
                        if (best == null || f.lastModified() > best.lastModified()) best = f;
                    }
                    if (best != null && best.getName().endsWith(mine)) break;
                }
                if (best != null) {
                    b.append("==== start of this run (the first lines of ").append(best.getName()).append(") ====\n");
                    try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(new java.io.FileInputStream(best), "UTF-8"))) {
                        int n = 0, skipped = 0;
                        for (String line; n < 250 && (line = r.readLine()) != null; ) {
                            if (line.startsWith("[mods] data: ")) { skipped++; continue; } // each changed number of the data mods: hundreds of lines
                            b.append(line).append('\n');
                            n++;
                        }
                        if (skipped > 0) b.append("(").append(skipped).append(" \"[mods] data:\" lines left out)\n");
                    }
                    b.append('\n');
                } else {
                    b.append("(no log file of this run was found)\n\n");
                }
            } catch (Exception e) {
                b.append("(the start of this run could not be read: ").append(e.getMessage()).append(")\n\n");
            }
            /* 1.0: the run before this one, when it crashed or stopped: the end of its log, where the crash report wrote what
               happened and the calls that led there (the start of this run, above, never has it: after a crash the app is
               opened again, a new run with a new log) */
            try {
                final String mine = "_p" + android.os.Process.myPid() + ".log";
                File last = null;
                for (File logs : new File[] {new File(getFilesDir(), "logs"), new File(folder.getParentFile(), "logs")}) {
                    final File[] all = logs.listFiles();
                    if (all == null) continue;
                    for (File f : all) {
                        final String n = f.getName();
                        if (!n.startsWith("play_") || !n.endsWith(".log") || n.endsWith(mine)) continue;
                        if (last == null || f.lastModified() > last.lastModified()) last = f;
                    }
                }
                if (last != null && last.length() > 0) {
                    final java.util.ArrayDeque<String> tail = new java.util.ArrayDeque<>();
                    boolean crashed = false;
                    try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(new java.io.FileInputStream(last), "UTF-8"))) {
                        for (String line; (line = r.readLine()) != null; ) {
                            if (line.startsWith("*** Crash") || line.startsWith("*** Stopped")) crashed = true;
                            tail.addLast(line);
                            if (tail.size() > 200) tail.removeFirst();
                        }
                    }
                    if (crashed) {
                        b.append("==== the run before this one crashed: the end of ").append(last.getName()).append(" ====\n");
                        for (String line : tail) b.append(line).append('\n');
                        b.append('\n');
                    }
                }
            } catch (Exception e) {
                b.append("(the run before could not be read: ").append(e.getMessage()).append(")\n\n");
            }
            b.append("==== app log (newest last) ====\n");
            try {
                Process p = Runtime.getRuntime().exec(new String[]{"logcat", "-d", "-t", "800"});
                try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(p.getInputStream()))) {
                    for (String line; (line = r.readLine()) != null; ) b.append(line).append('\n');
                }
            } catch (Exception e) {
                b.append("(the log could not be read: ").append(e.getMessage()).append(")\n");
            }
            for (int i = 0; i < 40 && !(shot.isFile() && shot.lastModified() >= asked - 2000 && shot.length() > 0); i++) {
                try { Thread.sleep(100); } catch (InterruptedException ignored) { }
            }
            if (shot.isFile() && shot.length() > 0 && shot.length() < 12 * 1024 * 1024) {
                try {
                    byte[] png = new byte[(int) shot.length()];
                    try (java.io.DataInputStream in = new java.io.DataInputStream(new java.io.FileInputStream(shot))) { in.readFully(png); }
                    b.append("\n==== top screen (PNG, base64) ====\n").append(android.util.Base64.encodeToString(png, android.util.Base64.DEFAULT));
                } catch (Exception e) {
                    b.append("\n(the top screen picture could not be read: ").append(e.getMessage()).append(")\n");
                }
            } else {
                b.append("\n(no top screen picture)\n");
            }
            try {
                writeText(new File(folder, "report.txt"), b.toString());
            } catch (Exception e) {
                Log.e(TAG, "report", e);
                return;
            }
            runOnUiThread(() -> {
                try {
                    Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                    i.addCategory(Intent.CATEGORY_OPENABLE);
                    i.setType("text/plain");
                    i.putExtra(Intent.EXTRA_TITLE, "xd-dual-screen-report-" + new java.text.SimpleDateFormat("yyyyMMdd-HHmm", java.util.Locale.US).format(new java.util.Date()) + ".txt");
                    startActivityForResult(i, EXPORT_REPORT);
                } catch (Exception e) {
                    Log.e(TAG, "no file picker", e);
                }
            });
        }, "xd-report").start();
    }

    /* the companion's backup (settings, achievements, places, trades: the page's own storage, as JSON) */
    private String backupJson;

    void exportBackup(String json) {
        backupJson = json;
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("application/json");
                i.putExtra(Intent.EXTRA_TITLE, "xd-companion-backup-" + new java.text.SimpleDateFormat("yyyyMMdd", java.util.Locale.US).format(new java.util.Date()) + ".json");
                startActivityForResult(i, EXPORT_BACKUP);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    void pickBackup() {
        runOnUiThread(() -> {
            try {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, PICK_BACKUP);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    /* the home-screen icon (AndroidManifest activity-aliases): exactly one is on; the others off, without closing the app */
    static final String[] ICONS = {"Sunset", "Feathers", "Eclipse", "Calm"};

    void setIcon(String which) {
        boolean known = false;
        for (String n : ICONS) known |= n.equalsIgnoreCase(which);
        if (!known) return;
        final android.content.pm.PackageManager pm = getPackageManager();
        final String pkg = XdActivity.class.getPackage().getName();
        try {
            for (String n : ICONS) { // the new one on first, so there is always one icon
                if (!n.equalsIgnoreCase(which)) continue;
                pm.setComponentEnabledSetting(new android.content.ComponentName(this, pkg + ".Icon" + n),
                        android.content.pm.PackageManager.COMPONENT_ENABLED_STATE_ENABLED, android.content.pm.PackageManager.DONT_KILL_APP);
            }
            for (String n : ICONS) {
                if (n.equalsIgnoreCase(which)) continue;
                pm.setComponentEnabledSetting(new android.content.ComponentName(this, pkg + ".Icon" + n),
                        android.content.pm.PackageManager.COMPONENT_ENABLED_STATE_DISABLED, android.content.pm.PackageManager.DONT_KILL_APP);
            }
        } catch (Exception e) {
            Log.w(TAG, "app icon", e);
        }
    }

    void exportGba() {
        runOnUiThread(() -> {
            File g = gbaDir();
            if (g == null || !new File(g, "current.sav").exists()) return;
            String name = readName(g);
            String base = name.toLowerCase().endsWith(".sav") ? name.substring(0, name.length() - 4) : name;
            try {
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("application/octet-stream");
                i.putExtra(Intent.EXTRA_TITLE, base + ".traded.sav");
                startActivityForResult(i, EXPORT_GBA);
            } catch (Exception e) {
                Log.e(TAG, "no file picker", e);
            }
        });
    }

    private static String readName(File g) {
        try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.FileReader(new File(g, "name.txt")))) {
            String n = r.readLine();
            return n == null || n.isEmpty() ? "gba.sav" : n;
        } catch (Exception e) {
            return "gba.sav";
        }
    }

    private String displayName(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) return c.getString(0);
        } catch (Exception ignored) { }
        return "gba.sav";
    }

    private static void copy(InputStream in, OutputStream out) throws java.io.IOException {
        byte[] buf = new byte[16384];
        for (int n; (n = in.read(buf)) > 0; ) out.write(buf, 0, n);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == EXPORT_BACKUP || requestCode == PICK_BACKUP) {
            String dir = null;
            try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
            if (resultCode != RESULT_OK || data == null || data.getData() == null || dir == null) return;
            final File folder = new File(dir);
            final Uri uri = data.getData();
            final boolean export = requestCode == EXPORT_BACKUP;
            new Thread(() -> {
                String status;
                try {
                    if (export) {
                        try (OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                            if (out == null) throw new java.io.IOException("no file");
                            out.write((backupJson == null ? "{}" : backupJson).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                        }
                        status = "{\"ok\":1,\"what\":\"saved\",\"t\":" + System.currentTimeMillis() + "}";
                    } else {
                        java.io.ByteArrayOutputStream buf = new java.io.ByteArrayOutputStream();
                        try (InputStream in = getContentResolver().openInputStream(uri)) {
                            if (in == null) throw new java.io.IOException("no file");
                            byte[] b = new byte[8192];
                            for (int n; (n = in.read(b)) > 0; ) { buf.write(b, 0, n); if (buf.size() > 512 * 1024) throw new IllegalArgumentException("That file is too big to be a companion backup."); }
                        }
                        org.json.JSONObject o = new org.json.JSONObject(buf.toString("UTF-8"));
                        if (!"xd-companion".equals(o.optString("kind"))) throw new IllegalArgumentException("That file isn't a companion backup.");
                        status = "{\"ok\":1,\"what\":\"restore\",\"t\":" + System.currentTimeMillis() + ",\"data\":" + o.toString() + "}";
                    }
                } catch (Exception e) {
                    String m = e instanceof IllegalArgumentException ? e.getMessage() : "The backup couldn't be " + (export ? "saved." : "read.");
                    status = "{\"ok\":0,\"t\":" + System.currentTimeMillis() + ",\"msg\":\"" + m.replace("\\", "").replace("\"", "'") + "\"}";
                    Log.w(TAG, "companion backup", e);
                }
                try { writeText(new File(folder, "backup.js"), "window.XDBackup&&XDBackup(" + status + ");\n"); } catch (Exception ignored) { }
            }, "xd-backup").start();
            return;
        }
        if (requestCode == EXPORT_REPORT) {
            String dir = null;
            try { dir = Os.getenv("XD_COMPANION_DIR"); } catch (Exception ignored) { }
            if (resultCode != RESULT_OK || data == null || data.getData() == null || dir == null) return;
            try (InputStream in = new java.io.FileInputStream(new File(dir, "report.txt")); OutputStream out = getContentResolver().openOutputStream(data.getData(), "wt")) {
                if (out != null) copy(in, out);
            } catch (Exception e) {
                Log.e(TAG, "report copy failed", e);
            }
            return;
        }
        if (requestCode == PICK_DATA || requestCode == EXPORT_DATA) {
            if (resultCode == RESULT_OK && data != null && data.getData() != null) readData(data.getData(), requestCode == EXPORT_DATA);
            return;
        }
        if (requestCode == PICK_ROM) {
            if (resultCode == RESULT_OK && data != null && data.getData() != null) readRom(data.getData());
            return;
        }
        if (requestCode != PICK_GBA && requestCode != EXPORT_GBA) {
            super.onActivityResult(requestCode, resultCode, data);
            return;
        }
        File g = gbaDir();
        if (resultCode != RESULT_OK || data == null || data.getData() == null || g == null) return;
        Uri uri = data.getData();
        try {
            if (requestCode == PICK_GBA) {
                File part = new File(g, "current.sav.part");
                try (InputStream in = getContentResolver().openInputStream(uri); OutputStream out = new FileOutputStream(part)) {
                    if (in == null) return;
                    copy(in, out);
                }
                long len = part.length();
                if (len < 0x10000 || len > 0x40000) { part.delete(); Log.w(TAG, "not a GBA save size: " + len); return; }
                File cur = new File(g, "current.sav"); // a traded save not handed back yet stays kept
                if (cur.exists()) cur.renameTo(new File(g, "previous_" + System.currentTimeMillis() + ".sav"));
                File keep = new File(g, "picked_" + System.currentTimeMillis() + ".sav"); // the save as it was picked
                try (InputStream in = new java.io.FileInputStream(part); OutputStream out = new FileOutputStream(keep)) { copy(in, out); }
                try (OutputStream out = new FileOutputStream(new File(g, "name.txt"))) {
                    out.write(displayName(uri).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                }
                part.renameTo(new File(g, "current.sav"));
            } else {
                try (InputStream in = new java.io.FileInputStream(new File(g, "current.sav")); OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                    if (out == null) return;
                    copy(in, out);
                }
                try (OutputStream out = new FileOutputStream(new File(g, "exported.txt"))) {
                    out.write(String.valueOf(System.currentTimeMillis()).getBytes(java.nio.charset.StandardCharsets.US_ASCII));
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "GBA save copy failed", e);
        }
    }

    @Override public void onDisplayAdded(int displayId) { update(); }
    @Override public void onDisplayRemoved(int displayId) { update(); }
    @Override public void onDisplayChanged(int displayId) { }
}
