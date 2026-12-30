package io.github.sami16kazah.openbf2;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import com.mackillergr.bf2.BF2LogExporter;
import com.mackillergr.bf2.PadMenuFrame;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** [CHOSEN, not recovered] Separate PR 1.9 deployment, with no BF2 settings, credentials or awards. */
public final class SetupActivity extends Activity {
    private static final int INK = 0xff101713, PANEL = 0xff27312b, EDGE = 0xff475a4e;
    private static final int GOLD = 0xffdbb969, TEXT = 0xfff4f1e7, MUTED = 0xffc0cbbf;
    private static final int PICK = 608;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final List<Button> options = new ArrayList<>();
    private final List<Button> actions = new ArrayList<>();
    private SharedPreferences prefs;
    private Button mapButton, layerButton, botsButton, skillButton, capButton, graphicsButton, padButton, start, cancel;
    private TextView status, summary;
    private List<PrMatch.Map> maps = new ArrayList<>();
    private PrMatch.Map map;
    private PrMatch.Layer layer;
    private int bots, skill, fps, quality, touch, rounds, minutes, hud;
    private boolean trace, assisted, earlyBots, botActivity;
    private Button routingButton, startButton, activityButton;
    private final List<PrMatch.Entry> rotation = new ArrayList<>();
    private Button scheduleButton, roundsButton, limitButton, hudButton, traceButton;
    private TextView recordSummary;
    private PrCareer.Record record;
    private boolean showRecord;
    private File game;
    private boolean busy;
    private volatile boolean stopped, closing;
    private volatile PrFolder folder;
    private volatile PrImport installer;

    static File storage(Context c) {
        File root = c.getExternalFilesDir(null);
        return root == null ? c.getFilesDir() : root;
    }
    static File gameDir(Context c) { return new File(storage(c), "ProjectReality"); }
    static String buildName(Context c) throws Exception {
        return c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionName;
    }
    static String deviceSummary() { return Build.MANUFACTURER + " " + Build.MODEL + " / " + Build.HARDWARE; }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        game = gameDir(this);
        prefs = getSharedPreferences("reality", MODE_PRIVATE);
        bots = prefs.getInt("bots", 15);
        skill = prefs.getInt("skill", 50);
        quality = prefs.getInt("quality", 0);
        fps = prefs.getInt("cap", 60);
        touch = prefs.getInt("touch", TouchSettings.TOUCH_AUTO);
        rounds = prefs.getInt("rounds", 1);
        minutes = prefs.getInt("minutes", 0);
        hud = prefs.getInt("hud", 1);
        trace = prefs.getBoolean("trace", false);
        assisted = prefs.getBoolean("assistedBots", true);
        earlyBots = prefs.getBoolean("earlyBots", false);
        botActivity = prefs.getBoolean("botActivity", true);
        showRecord = state == null && getIntent().getBooleanExtra("career", false);

        LinearLayout root = column();
        root.setBackgroundColor(INK);
        root.setPadding(dp(16), dp(8), dp(16), dp(6));
        LinearLayout header = row(root);
        TextView title = label(header, "PROJECT REALITY   /   CO-OP", 19, GOLD);
        title.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        Button back = button(header, "Back to BF2", this::onBackPressed, false);
        back.setLayoutParams(new LinearLayout.LayoutParams(-2, dp(44)));
        LinearLayout columns = row(root);
        columns.setLayoutParams(new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout deploy = panel(columns), setup = panel(columns);
        label(deploy, "01     OFFLINE MATCH", 13, GOLD);
        summary = label(deploy, "Checking installed maps…", 14, MUTED);
        mapButton = option(deploy, this::pickMap);
        layerButton = option(deploy, this::pickLayer);
        scheduleButton = option(deploy, this::editRotation);
        botsButton = option(deploy, this::pickBots);
        routingButton = option(deploy, () -> { assisted = !assisted; redraw(); });
        startButton = option(deploy, () -> { earlyBots = !earlyBots; redraw(); });
        activityButton = option(deploy, () -> { botActivity = !botActivity; redraw(); });
        skillButton = option(deploy, () -> {
            String[] names = new String[10];
            for (int i = 0; i < names.length; i++) names[i] = (i + 1) * 10 + "%";
            choose("Bot skill", names, i -> skill = (i + 1) * 10);
        });
        roundsButton = option(deploy, () -> choose("Rounds on each map",
                new String[]{"1", "2", "3", "4", "5"}, i -> rounds = i + 1));
        limitButton = option(deploy, () -> {
            String[] names = new String[RealityData.LIMITS.length];
            for (int i = 0; i < names.length; i++) names[i] = timeLabel(RealityData.LIMITS[i]);
            choose("Round time limit", names, i -> minutes = RealityData.LIMITS[i]);
        });
        label(deploy, "The selected map opens the rotation. The list repeats until you leave the match.", 13, MUTED);
        label(setup, "02     PROJECT REALITY  1.9   /   PREVIEW", 13, GOLD);
        button(setup, "Service record and achievements", this::career, false);
        recordSummary = label(setup, "Loading local record…", 13, MUTED);
        Button add = button(setup, "Import PR or add maps", this::pick, false);
        actions.add(add);
        label(setup, "Choose the folder with mods, python and pylib-2.7.12.zip, or setup.exe and its .bin files. Your originals stay in place.", 13, MUTED);
        capButton = option(setup, () -> choose("Frame rate", Graphics.FPS_NAMES, i -> fps = Graphics.FPS_CAPS[i]));
        graphicsButton = option(setup, () -> choose("Native resolution  ·  Detail", Graphics.NAMES, i -> quality = i));
        padButton = option(setup, () -> choose("Touch controls", TOUCH, i -> touch = i));
        actions.add(button(setup, "Vehicle and flight controls", this::vehicles, false));
        hudButton = option(setup, () -> choose("Extra HUD information", HUD, i -> hud = i));
        traceButton = option(setup, () -> { trace = !trace; redraw(); });
        button(setup, "Export game logs", () -> BF2LogExporter.request(this), false);
        label(setup, "D-pad up opens spawn. Left opens squads. Tap B to crouch, hold for prone. In vehicles, D-pad down changes seat, X deploys smoke or flares and holding Y exits. Press Back twice to leave.", 13, MUTED);
        LinearLayout bottom = row(root);
        status = label(bottom, "", 13, TEXT);
        status.setMaxLines(3);
        status.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        start = button(bottom, "Deploy", this::play, true);
        start.setLayoutParams(new LinearLayout.LayoutParams(dp(150), dp(47)));
        cancel = button(bottom, "Stop import", this::stopImport, false);
        cancel.setLayoutParams(new LinearLayout.LayoutParams(dp(150), dp(47)));
        setContentView(PadMenuFrame.wrap(root));
        scan("");
    }

    @Override protected void onResume() {
        super.onResume();
        worker.execute(() -> {
            try {
                PrCareer.Record latest = PrCareer.read(this);
                post(() -> {
                    record = latest;
                    String headline = latest.headline();
                    if (latest.added > 0 && !latest.recent.isEmpty())
                        headline += "\nLast round    ·    " + latest.recent.get(0);
                    recordSummary.setText(headline);
                    if (showRecord) { showRecord = false; career(); }
                });
            } catch (Exception e) {
                android.util.Log.e("ThorPR", "PR record unavailable", e);
                post(() -> {
                    record = null;
                    showRecord = false;
                    recordSummary.setText("Unable to read PR results. They will be checked on the next launch.");
                });
            }
        });
    }
    private void career() {
        if (record == null) { status.setText(recordSummary.getText()); return; }
        PadMenuFrame.show(new AlertDialog.Builder(this).setTitle("PR service record")
                .setMessage(record.details()).setPositiveButton("Close", null).create());
    }

    private static String timeLabel(int minutes) { return minutes == 0 ? "Map default" : minutes + " min"; }
    private void vehicles() {
        TouchSettings config = TouchSettings.load(this);
        String[] controls = {
            "Turret sensitivity   /   " + config.turret + "%",
            "Flight sensitivity   /   " + config.flight + "%",
            "Invert flight pitch   /   " + (config.invertFlight ? "On" : "Off"),
            "Helicopter tilt assist   /   " + (config.heliTilt ? "On" : "Off")
        };
        choose("Vehicles   ·   Right stick and touch", controls, which -> {
            if (which < 2) {
                choose(which == 0 ? "Turret sensitivity" : "Flight sensitivity",
                    new String[]{"50%", "75%", "100%", "125%", "150%", "175%", "200%"}, i -> {
                        if (which == 0) config.turret = 50 + 25 * i;
                        else config.flight = 50 + 25 * i;
                        config.save(this);
                        vehicles();
                    });
            } else {
                if (which == 2) config.invertFlight = !config.invertFlight;
                else config.heliTilt = !config.heliTilt;
                config.save(this);
                vehicles();
            }
        });
    }
    private static final String[] HUD = {"Off", "Vehicle crew", "Crew and ammo", "Crew, ammo and FPS"};
    private static final String[] TOUCH = {"Show", "Auto-hide with controller", "Hide"};
    private void redraw() {
        boolean ready = map != null && layer != null;
        summary.setText(ready ? maps.size() + (maps.size() == 1 ? " co-op map" : " co-op maps")
                + "  /  " + PrImport.gb(PrImport.free(game)) + " free"
                : "No playable co-op maps installed");
        mapButton.setText(ready ? map.title : "Select map");
        layerButton.setText(ready ? layer.name : "Select co-op layer");
        if (ready) {
            PrMatch.Entry first = new PrMatch.Entry(map.folder, layer.mode, layer.size);
            if (rotation.isEmpty()) rotation.add(first);
            else rotation.set(0, first);
        }
        scheduleButton.setText("Map rotation   /   " + rotation.size() + (rotation.size() == 1 ? " map" : " maps"));
        roundsButton.setText("Rounds per map   /   " + rounds);
        limitButton.setText("Round limit   /   " + timeLabel(minutes));
        hudButton.setText("Extra HUD   /   " + HUD[hud]);
        traceButton.setText("Detailed script logs   /   " + (trace ? "On" : "Off"));
        botsButton.setText("Bots   /   " + bots + " total");
        routingButton.setText("Bot routing   /   " + (assisted ? "Assisted" : "Original"));
        startButton.setText("Bot start   /   " + (earlyBots ? "Immediate" : "Wait for me"));
        activityButton.setText("Bot activity   /   " + (botActivity ? "On" : "Off"));
        skillButton.setText("Bot skill   /   " + skill + "%");
        capButton.setText("Frame limit   /   " + (fps == 0 ? "Off" : fps + " FPS"));
        graphicsButton.setText("Native resolution   /   " + Graphics.NAMES[quality]);
        padButton.setText("Touch   /   " + TOUCH[touch]);
        for (Button b : options) b.setEnabled(!busy);
        for (Button b : actions) b.setEnabled(!busy);
        mapButton.setEnabled(ready && !busy);
        scheduleButton.setEnabled(ready && !busy);
        layerButton.setEnabled(ready && !busy && map.layers.size() > 1);
        start.setEnabled(ready && !busy);
        if (!busy) {
            SharedPreferences.Editor edit = prefs.edit().putInt("bots", bots).putInt("skill", skill)
                    .putInt("quality", quality).putInt("cap", fps).putInt("touch", touch)
                    .putInt("rounds", rounds).putInt("minutes", minutes).putInt("hud", hud).putBoolean("trace", trace)
                    .putBoolean("assistedBots", assisted).putBoolean("earlyBots", earlyBots)
                    .putBoolean("botActivity", botActivity);
            if (ready) edit.putString("map", map.folder).putInt("layer", layer.size)
                    .putString("rotation", RealityData.schedule(rotation));
            edit.apply();
        }
    }
    private void working(boolean active, boolean importing, String message) {
        busy = active;
        status.setText(message);
        start.setVisibility(importing ? View.GONE : View.VISIBLE);
        cancel.setVisibility(importing ? View.VISIBLE : View.GONE);
        if (importing) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        redraw();
    }
    private void scan(String note) {
        working(true, false, "Checking PR files…");
        worker.execute(() -> {
            List<PrMatch.Map> found = RealityData.maps(game);
            String issue = RealityData.issue(game);
            post(() -> {
                maps = found;
                map = PrMatch.map(maps, prefs.getString("map", ""));
                if (map == null && !maps.isEmpty()) map = maps.get(0);
                layer = map == null ? null : map.layer(PrMatch.COOP, prefs.getInt("layer", -1));
                if (layer == null && map != null) layer = map.layers.get(0);
                rotation.clear();
                rotation.addAll(RealityData.restore(prefs.getString("rotation", ""), maps));
                if (!rotation.isEmpty()) selectFirst();
                String text = !issue.isEmpty() ? issue : map == null ? "Add a co-op map with both archives and its description."
                        : "Ready for offline play. The first load can take several minutes.";
                working(false, false, note.isEmpty() ? text : note + "  " + text);
            });
        });
    }
    private void pickMap() {
        String[] names = new String[maps.size()];
        for (int i = 0; i < maps.size(); i++) names[i] = maps.get(i).title;
        choose("Installed co-op maps", names, i -> { map = maps.get(i); layer = map.layers.get(0); });
    }
    private void pickLayer() {
        String[] names = new String[map.layers.size()];
        for (int i = 0; i < names.length; i++) names[i] = map.layers.get(i).name;
        choose(map.title, names, i -> layer = map.layers.get(i));
    }
    private void selectFirst() {
        PrMatch.Entry first = rotation.get(0);
        map = PrMatch.map(maps, first.map);
        layer = map.layer(first.mode, first.size);
    }
    private String entryLabel(PrMatch.Entry entry) {
        PrMatch.Map level = PrMatch.map(maps, entry.map);
        return level.title + "   /   " + level.layer(entry.mode, entry.size).name.replace("Co-op with bots, ", "");
    }
    private void editRotation() {
        String[] entries = new String[rotation.size()];
        for (int i = 0; i < entries.length; i++)
            entries[i] = (i + 1) + "     " + entryLabel(rotation.get(i));
        AlertDialog.Builder dialog = new AlertDialog.Builder(this).setTitle("Map rotation  ·  " + entries.length + " / 16")
                .setItems(entries, (d, at) -> changeEntry(at)).setPositiveButton("Done", null);
        if (rotation.size() < RealityData.MAX_MAPS)
            dialog.setNeutralButton("Add map", (d, i) -> addEntry());
        PadMenuFrame.show(dialog.create());
    }
    private void addEntry() {
        String[] names = new String[maps.size()];
        for (int i = 0; i < names.length; i++) names[i] = maps.get(i).title;
        choose("Add a co-op map", names, at -> {
            PrMatch.Map level = maps.get(at);
            String[] layers = new String[level.layers.size()];
            for (int i = 0; i < layers.length; i++) layers[i] = level.layers.get(i).name;
            choose(level.title, layers, index -> {
                PrMatch.Layer choice = level.layers.get(index);
                rotation.add(new PrMatch.Entry(level.folder, choice.mode, choice.size));
                editRotation();
            });
        });
    }
    private void changeEntry(int at) {
        List<String> ops = new ArrayList<>();
        if (at > 0) ops.add("Start here");
        if (at > 1) ops.add("Move up");
        if (at + 1 < rotation.size()) ops.add("Move down");
        if (rotation.size() > 1) ops.add("Remove from rotation");
        if (ops.isEmpty()) { editRotation(); return; }
        choose(entryLabel(rotation.get(at)), ops.toArray(new String[0]), selected -> {
            switch (ops.get(selected)) {
                case "Start here": java.util.Collections.rotate(rotation, -at); break;
                case "Move up": java.util.Collections.swap(rotation, at, at - 1); break;
                case "Move down": java.util.Collections.swap(rotation, at, at + 1); break;
                case "Remove from rotation": rotation.remove(at); break;
                default: throw new IllegalStateException("Unknown rotation operation");
            }
            selectFirst();
            editRotation();
        });
    }
    private void pickBots() {
        String[] names = new String[PrMatch.MOST_PLAYERS - 1];
        for (int i = 0; i < names.length; i++) names[i] = (i + 1) + (i == 0 ? " bot" : " bots");
        AlertDialog dialog = new AlertDialog.Builder(this).setTitle("Bots across both teams")
                .setSingleChoiceItems(names, bots - 1, (d, i) -> { bots = i + 1; redraw(); d.dismiss(); })
                .setNegativeButton("Cancel", null).create();
        PadMenuFrame.show(dialog);
    }
    private void play() {
        if (busy || map == null || layer == null) return;
        working(true, false, "Preparing " + map.title + "…");
        PrMatch match = new PrMatch();
        match.name = getSharedPreferences("openbf2", MODE_PRIVATE).getString("player", "Player");
        match.maps.addAll(rotation);
        match.rounds = rounds;
        match.minutes = minutes;
        worker.execute(() -> {
            try {
                match.save(game);
                RealityData.checked(game);
                RealityData.bots(game, bots, skill);
                ModPython.apply(game);
                Graphics.setFpsCap(game, fps);
                Graphics.set(game, quality);
                TouchSettings settings = TouchSettings.load(this);
                settings.touchMode = touch;
                settings.save(this);
                post(() -> {
                    working(false, false, "Ready for offline play.");
                    startActivity(new Intent(this, GameActivity.class).putExtra("hud", hud).putExtra("trace", trace)
                            .putExtra("assistedBots", assisted).putExtra("earlyBots", earlyBots)
                            .putExtra("botActivity", botActivity));
                });
            } catch (Exception e) { post(() -> scan("Cannot deploy. " + e.getMessage())); }
        });
    }

    private void pick() {
        if (busy) return;
        startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), PICK);
    }
    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (BF2LogExporter.handleResult(this, request, result, data)) return;
        if (request != PICK || result != RESULT_OK || data == null || data.getData() == null || busy) return;
        stopped = false;
        working(true, true, "Scanning the selected folder…");
        Uri tree = data.getData();
        worker.execute(() -> {
            try {
                folder = PrFolder.find(SourceFolder.picked(getContentResolver(), tree), game);
                if (folder == null) installer = PrImport.open(getContentResolver(), tree, game);
                if (closing || stopped) { done("Import stopped."); return; }
                if (folder != null && folder.nothing()) { done("No new files found."); return; }
                post(this::confirmImport);
            } catch (Exception e) { done("Cannot read PR files. " + e.getMessage()); }
        });
    }
    private void confirmImport() {
        if (stopped) { worker.execute(() -> done("Import stopped.")); return; }
        Set<String> selected = new HashSet<>();
        boolean finishCore = installer != null && installer.coreLeft() > 0 && !installer.levels().isEmpty()
                && installer.levels().stream().allMatch(level -> level.installed);
        AlertDialog.Builder dialog = new AlertDialog.Builder(this);
        if (folder != null) {
            dialog.setTitle("Copy installed PR files?").setMessage(folder.maps() + " maps  /  "
                    + PrImport.gb(folder.size()) + " to copy  /  " + PrImport.gb(PrImport.free(game)) + " free");
        } else {
            List<PrImport.Level> levels = new ArrayList<>();
            for (PrImport.Level level : installer.levels()) if (!level.installed) levels.add(level);
            if (levels.isEmpty() && !finishCore) {
                worker.execute(() -> done("No new installer maps found."));
                return;
            }
            String[] labels = new String[levels.size()];
            for (int i = 0; i < levels.size(); i++) {
                PrImport.Level level = levels.get(i);
                labels[i] = level.folder.replace('_', ' ') + "  " + level.bots + "  /  " + PrImport.gb(level.size);
            }
            if (finishCore) {
                dialog.setTitle("Finish installing PR?").setMessage("The maps are present. Copy the remaining "
                        + PrImport.gb(installer.coreLeft()) + " of core files.");
            } else dialog.setTitle("Choose maps  ·  Core needs " + PrImport.gb(installer.coreLeft()))
                    .setMultiChoiceItems(labels, null, (d, at, on) -> {
                        String name = levels.get(at).folder.toLowerCase(Locale.ROOT);
                        if (on) selected.add(name); else selected.remove(name);
                    });
        }
        Runnable skip = () -> worker.execute(() -> done("Import cancelled."));
        PadMenuFrame.show(dialog.setOnCancelListener(d -> skip.run()).setNegativeButton("Cancel", (d, i) -> skip.run())
                .setPositiveButton("Import", (d, i) -> worker.execute(() -> transfer(selected, finishCore))).create());
    }
    private void transfer(Set<String> selected, boolean finishCore) {
        try {
            if (folder != null) folder.take(false, this::progress);
            else if (!selected.isEmpty() || finishCore)
                installer.install(selected, this::progress);
            else { done("Select at least one co-op map."); return; }
            done("Import complete.");
        } catch (Exception e) {
            done(stopped ? "Stopped. Select the same folder to resume." : "Import failed. " + e.getMessage());
        }
    }
    private void progress(String message) { post(() -> { if (!stopped && busy) status.setText(message); }); }
    private void stopImport() {
        stopped = true;
        PrFolder copy = folder;
        PrImport unpack = installer;
        if (copy != null) copy.stop = true;
        if (unpack != null) unpack.stop = true;
        status.setText("Stopping import…");
    }
    private void done(String message) {
        if (installer != null) installer.close();
        installer = null;
        folder = null;
        post(() -> scan(message));
    }
    private void post(Runnable action) {
        runOnUiThread(() -> { if (!closing && !isFinishing()) action.run(); });
    }
    @Override public void onBackPressed() {
        if (!busy) finish();
        else if (cancel.getVisibility() == View.VISIBLE) stopImport();
    }
    @Override protected void onDestroy() {
        closing = true;
        stopImport();
        worker.execute(() -> { if (installer != null) installer.close(); });
        worker.shutdown();
        super.onDestroy();
    }

    private interface Choice { void pick(int at); }
    private void choose(String title, String[] values, Choice choice) {
        PadMenuFrame.show(new AlertDialog.Builder(this).setTitle(title)
                .setItems(values, (d, i) -> { choice.pick(i); redraw(); })
                .setNegativeButton("Cancel", null).create());
    }
    private int dp(int value) { return Math.round(value * getResources().getDisplayMetrics().density); }
    private LinearLayout column() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        return box;
    }
    private LinearLayout row(LinearLayout parent) {
        LinearLayout box = new LinearLayout(this);
        box.setGravity(Gravity.CENTER_VERTICAL);
        parent.addView(box, -1, -2);
        return box;
    }
    private LinearLayout panel(LinearLayout parent) {
        ScrollView scroll = new ScrollView(this);
        LinearLayout.LayoutParams size = new LinearLayout.LayoutParams(0, -1, 1);
        size.setMargins(dp(3), dp(6), dp(3), dp(6));
        parent.addView(scroll, size);
        scroll.setBackgroundColor(0xff18231e);
        LinearLayout box = column();
        box.setPadding(dp(10), dp(6), dp(10), dp(8));
        scroll.addView(box, -1, -2);
        return box;
    }
    private TextView label(LinearLayout parent, String message, int size, int color) {
        TextView text = new TextView(this);
        text.setText(message);
        text.setTextColor(color);
        text.setTextSize(size);
        if (color == GOLD) text.setTypeface(Typeface.DEFAULT_BOLD);
        text.setPadding(dp(4), dp(5), dp(4), dp(5));
        parent.addView(text, -1, -2);
        return text;
    }
    private GradientDrawable tile(int color, int edge) {
        GradientDrawable tile = new GradientDrawable();
        tile.setColor(color);
        tile.setStroke(dp(1), edge);
        tile.setCornerRadius(dp(3));
        return tile;
    }
    private Button option(LinearLayout parent, Runnable action) {
        Button b = button(parent, "", action, false);
        options.add(b);
        return b;
    }
    private Button button(LinearLayout parent, String name, Runnable action, boolean primary) {
        Button b = new Button(this);
        b.setAllCaps(false);
        b.setText(name);
        b.setTextSize(15);
        b.setTextColor(primary ? INK : TEXT);
        b.setPadding(dp(12), dp(5), dp(12), dp(5));
        b.setMinHeight(dp(43));
        StateListDrawable states = new StateListDrawable();
        states.addState(new int[]{-android.R.attr.state_enabled}, tile(EDGE, PANEL));
        states.addState(new int[]{android.R.attr.state_pressed}, tile(primary ? TEXT : EDGE, GOLD));
        states.addState(new int[]{android.R.attr.state_focused}, tile(primary ? GOLD : EDGE, TEXT));
        states.addState(new int[0], tile(primary ? GOLD : PANEL, primary ? GOLD : EDGE));
        b.setBackground(states);
        b.setOnClickListener(v -> action.run());
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.bottomMargin = dp(4);
        parent.addView(b, lp);
        return b;
    }
}
