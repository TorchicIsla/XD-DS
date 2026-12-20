package net.pokemonxdpc.port;

import android.annotation.SuppressLint;
import android.app.Presentation;
import android.content.Context;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Display;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

/** The bottom-screen companion: one WebView showing companion.html from the game's overlay folder. */
final class CompanionPresentation extends Presentation {
    private final String url;
    private final java.io.File folder;
    private final Context outer;
    private WebView web;

    CompanionPresentation(Context outer, Display display, String url, java.io.File folder) {
        super(outer, display);
        this.outer = outer;
        this.url = url;
        this.folder = folder;
    }

    /** window.XDNative in the page: tells the game which Pokemon's 3D models to draw next (companion_want.txt). */
    final class Bridge {
        @JavascriptInterface
        public void want(String rows) {
            if (rows == null || rows.length() > 4000 || !rows.matches("[0-9,is]*")) return;
            java.io.File tmp = new java.io.File(folder, "companion_want.txt.part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(rows.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "companion_want.txt"));
        }

        /** Gen 3 trade: pick the GBA save, hand the traded copy back, or ask the game for a trade ("xdBox,xdSlot,gbaSlot,nonce").
           Also the Emerald ROM ("rom") and ORRE DS's data file ("data", "dataexport", "dataoff"). */
        @JavascriptInterface
        public void gba(String action) {
            Context c = outer;
            if (!(c instanceof XdActivity)) return;
            if ("pick".equals(action)) ((XdActivity) c).pickGba();
            else if ("export".equals(action)) ((XdActivity) c).exportGba();
            else if ("rom".equals(action)) ((XdActivity) c).pickRom();
            else if ("data".equals(action)) ((XdActivity) c).pickData();          // ORRE DS's data file: pick
            else if ("dataexport".equals(action)) ((XdActivity) c).exportData();  // save a copy
            else if ("dataoff".equals(action)) ((XdActivity) c).removeData();     // back to the built-in values
        }

        /** The status screen's SAVE A REPORT: the page's own part; the app adds its log and offers to save the file. */
        @JavascriptInterface
        public void report(String pageText) {
            if (pageText == null || pageText.length() > 200000) return;
            if (outer instanceof XdActivity) ((XdActivity) outer).exportReport(pageText);
        }

        /** BACKUP / RESTORE in the settings: the page's storage as JSON out to a file, or a file picked to bring it back. */
        @JavascriptInterface
        public void backup(String json) {
            if (json == null || json.length() > 512 * 1024 || !(outer instanceof XdActivity)) return;
            if (json.isEmpty()) ((XdActivity) outer).pickBackup();
            else ((XdActivity) outer).exportBackup(json);
        }

        /** The app icon picked in the settings: "Sunset", "Feathers", "Eclipse" or "Calm". */
        @JavascriptInterface
        public void icon(String which) {
            if (which != null && which.matches("[A-Za-z]{1,10}") && outer instanceof XdActivity) ((XdActivity) outer).setIcon(which);
        }

        /** A copy of something the page keeps (its achievements) in the companion folder: keep_<name>.js, read back at start. */
        @JavascriptInterface
        public void keep(String name, String json) {
            if (name == null || json == null || !name.matches("[a-z]{1,10}") || json.length() > 65536) return;
            String clean;
            try { clean = new org.json.JSONObject(json).toString(); } catch (Exception e) { return; }
            java.io.File tmp = new java.io.File(folder, "keep_" + name + ".js.part");
            String js = "window.XDKeep&&XDKeep(\"" + name + "\"," + clean + ");\n";
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(js.getBytes(java.nio.charset.StandardCharsets.UTF_8));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "keep_" + name + ".js"));
        }

        /** 0.5.9 (logs): the page's own once-a-minute cost line, written to the log for reports. */
        @JavascriptInterface
        public void stats(String line) {
            if (line == null) return;
            android.util.Log.i("XDcompanion", "[companion page] " + line.replaceAll("[^\\x20-\\x7E]", "?").substring(0, Math.min(line.length(), 300)));
        }

        /** 0.5.9: the controller button for the bottom screen: "sel|l3|r3,0|1" (0 hold, 1 tap to switch). */
        @JavascriptInterface
        public void ctl(String line) {
            if (line == null || !line.matches("(sel|l3|r3),[01]") || !(outer instanceof XdActivity)) return;
            final String[] p = line.split(",");
            ((XdActivity) outer).setCompanionButton(p[0], "1".equals(p[1]));
        }

        /** Companion settings the game side reads (companion_settings.txt): "premake=1". */
        @JavascriptInterface
        public void setting(String lines) {
            if (lines == null || lines.length() > 400 || !lines.matches("([a-z]{1,20}=[01]\\n?)*")) return;
            java.io.File tmp = new java.io.File(folder, "companion_settings.txt.part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(lines.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "companion_settings.txt"));
        }

        /** Battle page taps: "kind,sel,target,row,nonce" (companion_battle.txt). */
        @JavascriptInterface
        public void battle(String line) {
            if (line == null || !line.matches("[mstxv],-?[0-9]{1,2},[0-9],[0-9]{1,5},[0-9]{1,15}")) return;
            java.io.File tmp = new java.io.File(folder, "companion_battle.txt.part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(line.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "companion_battle.txt"));
        }

        /** Mystery Gift: "jirachi|mew|celebi|wailmer,nonce" (companion_gift.txt); the game gives it once the player stands in the field. */
        @JavascriptInterface
        public void gift(String line) {
            if (line == null || !line.matches("(jirachi|mew|celebi|wailmer),[0-9]{1,15}")) return;
            java.io.File tmp = new java.io.File(folder, "companion_gift.txt.part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(line.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "companion_gift.txt"));
        }

        /** Achievement reward: "achievement id,nonce" (companion_claim.txt); the game puts the item in the Bag once the player stands in the field. */
        @JavascriptInterface
        public void claim(String line) {
            if (line == null || !line.matches("[A-Za-z0-9]{1,16},[0-9]{1,15}")) return;  // ids like dex100P have capitals
            writeRequest("companion_claim.txt", line);
        }

        /** Day Care: "send <party slot 0-5>|take|hatch|egg,nonce" (0.5.9.1: egg moves the Day Care's egg to the hatchery) (companion_daycare.txt); done once the player stands in the field. */
        @JavascriptInterface
        public void daycare(String line) {
            if (line == null || !line.matches("(send [0-5]|take|hatch|egg),[0-9]{1,15}")) return;
            writeRequest("companion_daycare.txt", line);
        }

        /** MINIGAMES fishing (0.5.9.1): a hooked fish "national number,level,spot 0-4,nonce" (companion_fish.txt); its wild battle
            starts in the game once the player stands in the field. */
        @JavascriptInterface
        public void fish(String line) {
            if (line == null || !line.matches("[0-9]{1,3},[0-9]{1,3},[0-4],[0-9]{1,15}")) return;
            writeRequest("companion_fish.txt", line);
        }

        /** 0.5.9.1: fishing as it goes (companion_fishfx.txt): "cast" (the hero holds out a rod), "bite" (the game's own "!" over him and
            a dip of the rod), "hook" (he pulls), "stop". */
        @JavascriptInterface
        public void fishFx(String what) {
            if (what == null || !what.matches("cast|bite|hook|stop")) return;
            writeRequest("companion_fishfx.txt", what);
        }

        /** 0.5.9.1: fishing: while a line is out the controller's A is the page's (XDKey('fa')), not the game's. */
        @JavascriptInterface
        public void fishA(boolean want) {
            if (outer instanceof XdActivity) ((XdActivity) outer).setFishA(want);
        }

        /** 0.5.9: fast travel and PURIFY NOW: "travel <floor>|purify,nonce" (companion_act.txt); done once the player stands in the field. */
        @JavascriptInterface
        public void act(String line) {
            if (line == null || !line.matches("(travel [0-9]{1,5}|purify|hard [01]),[0-9]{1,15}")) return;
            writeRequest("companion_act.txt", line);
        }

        /** 0.6.0: Orre Walker: "pick <pid>|collect|stop,nonce" (companion_steppal.txt); collecting waits for the field. */
        @JavascriptInterface
        public void steppal(String line) {
            if (line == null || !line.matches("(pick [0-9]{1,10}|collect|stop),[0-9]{1,15}")) return;
            writeRequest("companion_steppal.txt", line);
        }

        /** 0.6.0: contests: "begin <pid>|end <pid> <category 0-4> <rank 0-3> <place 1-4>|cancel,nonce" (companion_contest.txt).
           begin pauses the game once the player stands in the field; end gives the ribbon (if won) and lets the game go on. */
        @JavascriptInterface
        public void contest(String line) {
            if (line == null || !line.matches("(begin [0-9]{1,10}|end [0-9]{1,10} [0-4] [0-3] [1-4]|cancel),[0-9]{1,15}")) return;
            writeRequest("companion_contest.txt", line);
        }

        /** 0.5.9: a contest appeal's cry: "<species row>" (companion_cry.txt); the game plays that Pokemon's own cry. */
        @JavascriptInterface
        public void cry(String line) {
            if (line == null || !line.matches("[0-9]{1,4}")) return;
            writeRequest("companion_cry.txt", line);
        }

        /** 0.6.0: the contest on the top screen: one moment of it as a JSON object, or "off" to take the TV away. */
        @JavascriptInterface
        public void tv(String json) {
            if (!(outer instanceof XdActivity) || json == null || json.length() > 32768) return;
            if ("off".equals(json)) { ((XdActivity) outer).tv(null); return; }
            String clean;
            try { clean = new org.json.JSONObject(json).toString(); } catch (Exception e) { return; }
            ((XdActivity) outer).tv(clean);
        }

        /** Test kit (only acted on with the developer menu on): "nonce verb args" (companion_kit.txt). */
        @JavascriptInterface
        public void kit(String line) {
            if (line == null || !line.matches("[0-9]{1,15} [a-z0-9]{1,12}( [a-z0-9]{1,12}){0,3}")) return;
            writeRequest("companion_kit.txt", line);
        }

        /** The Developer menu switch: settings.ini's system.dev_menu for the next start (companion_devmenu.txt). */
        @JavascriptInterface
        public void devMenu(boolean on) {
            writeRequest("companion_devmenu.txt", on ? "1" : "0");
        }

        /** ORRE DS: the launcher is skipped at start; this asks for it once, at the next start (companion_launcher.txt, read by the launcher). */
        @JavascriptInterface
        public void launcherNext(boolean on) {
            if (on) writeRequest("companion_launcher.txt", "1");
            else new java.io.File(folder, "companion_launcher.txt").delete();
        }

        private void writeRequest(String name, String line) {
            java.io.File tmp = new java.io.File(folder, name + ".part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(line.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, name));
        }

        @JavascriptInterface
        public void trade(String line) {
            if (line == null || !line.matches("-?[0-9]{1,2},[0-9]{1,2},[0-9]{1,3},[0-9]{1,15}")) return;
            java.io.File tmp = new java.io.File(folder, "companion_trade.txt.part");
            try (java.io.FileOutputStream out = new java.io.FileOutputStream(tmp)) {
                out.write(line.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            } catch (Exception e) {
                return;
            }
            tmp.renameTo(new java.io.File(folder, "companion_trade.txt"));
        }
    }

    @SuppressLint("SetJavaScriptEnabled")
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Window w = getWindow();
        if (w != null) {
            // Touch works on the bottom screen, but the controller's buttons keep going to the game on the top screen.
            w.addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            w.setBackgroundDrawableResource(android.R.color.black);
        }
        makeWeb();
    }

    /** 1.0: the page's drawing process can end on its own (Android takes it back when memory runs low, or it crashes). Left
     *  to the default, that closes the whole app and the game with it, unsaved play and all. Instead the dead page is
     *  thrown away and a new one opened in its place (a few times at most, so a page that keeps failing stays black). */
    private int rebuilt = 0;

    @SuppressLint("SetJavaScriptEnabled")
    private void makeWeb() {
        web = new WebView(getContext());
        web.setBackgroundColor(Color.BLACK);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        s.setAllowFileAccessFromFileURLs(true);      // party.js, ui/, font/ and faces/ beside the page
        s.setAllowUniversalAccessFromFileURLs(true); // the game's letters (font/*.ttf) load as file:// fonts
        s.setCacheMode(WebSettings.LOAD_NO_CACHE);
        s.setMediaPlaybackRequiresUserGesture(false);
        web.setWebViewClient(new WebViewClient() {
            @android.annotation.TargetApi(26)  // Android 8 and later call this; older ones never do
            @Override
            public boolean onRenderProcessGone(WebView view, android.webkit.RenderProcessGoneDetail detail) {
                android.util.Log.w("XDcompanion", "[companion page] its drawing process ended ("
                        + (detail != null && detail.didCrash() ? "crashed" : "taken back by Android") + ")");
                if (view == web) web = null;
                try {
                    if (view.getParent() instanceof android.view.ViewGroup) ((android.view.ViewGroup) view.getParent()).removeView(view);
                    view.destroy();
                } catch (Exception ignored) { }
                if (rebuilt < 3 && isShowing()) {
                    rebuilt++;
                    try { makeWeb(); } catch (Exception e) { android.util.Log.w("XDcompanion", "[companion page] could not open it again: " + e); }
                }
                return true;  // handled: the app goes on
            }
        });
        web.addJavascriptInterface(new Bridge(), "XDNative");
        web.setOverScrollMode(WebView.OVER_SCROLL_NEVER);
        setContentView(web);
        web.loadUrl(url);
    }

    @Override
    public void dismiss() {
        if (web != null) { web.stopLoading(); web.destroy(); web = null; }
        super.dismiss();
    }

    /** A controller shortcut for the page (Select held + B, L or R): "b", "l" or "r". */
    /** The app went to the background or the screen went to sleep: take the page off the bottom screen and pause it (kept
     *  in memory, so it comes back where it was). */
    void sleep() {
        if (web != null) web.onPause();
        try { hide(); } catch (Exception ignored) { }
    }

    /** Back in front: the page shows again and carries on. */
    void wake() {
        try { show(); } catch (Exception ignored) { }
        if (web != null) web.onResume();
    }

    void key(String k) {
        if (web != null && k != null && k.matches("b|l|r|a|fa|up|dn|lt|rt|on|off"))
            web.evaluateJavascript("window.XDKey&&XDKey('" + k + "')", null);
    }
}
