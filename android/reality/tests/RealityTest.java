package io.github.sami16kazah.openbf2;

import android.content.Intent;
import android.os.Looper;
import android.view.View;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.widget.TextView;
import java.io.*;
import java.nio.file.Files;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.TimeUnit;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.*;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.Implements;
import org.robolectric.annotation.Implementation;
import org.robolectric.util.ReflectionHelpers;
import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 33, manifest = Config.NONE, qualifiers = "w850dp-h480dp-land")
public class RealityTest {
    private static void put(File base, String name, String contents) throws Exception {
        File file = new File(base, name);
        file.getParentFile().mkdirs();
        Files.write(file.toPath(), contents.getBytes(StandardCharsets.UTF_8));
    }
    private static String read(File base, String path) throws Exception {
        return new String(Files.readAllBytes(new File(base, path).toPath()), StandardCharsets.UTF_8);
    }
    private static File dir() throws Exception { return Files.createTempDirectory("pr-test").toFile(); }
    private static void fixture(File base) throws Exception {
        put(base, "mods/pr/mod.desc", "local fixture");
        put(base, "mods/pr/AI/AIDefault.ai", "rem keep\r\nrun BotNames.ai\r\n");
        put(base, "mods/pr/openbf2/python/example", "fixture");
        put(base, "mods/pr/openbf2/pylib-2.7.12.zip", "fixture");
        String path = "mods/pr/Levels/test_map/";
        put(base, path + "Info/test_map.desc", "<name>Test Town</name>"
                + "<mode type=\"gpm_cq\"><maptype players=\"16\"/></mode>"
                + "<mode type=\"gpm_coop\"><maptype players=\"32\" type=\"Infantry\"/>"
                + "<maptype players=\"64\"/><maptype players=\"64\"/></mode>");
        put(base, path + "Server.zip", "fixture");
        put(base, path + "Client.zip", "fixture");
    }
    @Test public void layersAreLocalAndComplete() throws Exception {
        File game = dir();
        assertTrue(RealityData.maps(game).isEmpty());
        fixture(game);
        List<PrMatch.Map> maps = RealityData.maps(game);
        assertEquals(1, maps.size());
        assertEquals(2, maps.get(0).layers.size());
        assertEquals(32, maps.get(0).layers.get(0).size);
        PrMatch match = new PrMatch();
        match.maps.add(new PrMatch.Entry("test_map", PrMatch.COOP, 64));
        match.save(game);
        PrMatch checked = RealityData.checked(game);
        assertTrue(checked.arguments().containsAll(Arrays.asList("+hostServer","1","test_map","gpm_coop","64","+ai")));
        assertFalse(checked.arguments().contains("+joinServer"));
        checked.writeServer(new File(game, "server"), new File(game, "levels"));
        assertTrue(read(game, "server").contains("sv.internet 0"));
        assertEquals("maplist.append \"test_map\" \"gpm_coop\" 64\n", read(game, "levels"));
        match.address = "127.0.0.1";
        match.save(game);
        try { RealityData.checked(game); fail("accepted a join"); } catch (IOException expected) {}
        assertTrue(new File(game, "mods/pr/Levels/test_map/Client.zip").delete());
        assertTrue(RealityData.maps(game).isEmpty());
        assertTrue(new File(game, "mods/pr/openbf2/pylib-2.7.12.zip").delete());
        assertFalse(RealityData.issue(game).isEmpty());
    }
    @Test public void rotationKeepsOrderAndRejectsStaleLayersAndLimits() throws Exception {
        File game = dir();
        fixture(game);
        List<PrMatch.Map> maps = RealityData.maps(game);
        PrMatch match = new PrMatch();
        match.rounds = 3;
        match.minutes = 20;
        match.maps.addAll(RealityData.restore("test_map/32\nmissing/64\ntest_map/16\ntest_map/64\n", maps));
        assertEquals("test_map/32\ntest_map/64\n", RealityData.schedule(match.maps));
        match.save(game);
        PrMatch checked = RealityData.checked(game);
        assertEquals(20, checked.minutes);
        checked.writeServer(new File(game, "server"), new File(game, "levels"));
        assertTrue(read(game, "server").contains("sv.roundsPerMap 3"));
        assertEquals("maplist.append \"test_map\" \"gpm_coop\" 32\n"
                + "maplist.append \"test_map\" \"gpm_coop\" 64\n", read(game, "levels"));
        match.minutes = 13;
        match.save(game);
        try { RealityData.checked(game); fail("bad time accepted"); } catch (IOException expected) {}
        match.minutes = 0;
        match.maps.add(new PrMatch.Entry("test_map", "gpm_cq", 16));
        match.save(game);
        try { RealityData.checked(game); fail("non co-op tail accepted"); } catch (IOException expected) {}
        match.maps.remove(2);
        while (match.maps.size() < 17) match.maps.add(match.maps.get(0));
        match.save(game);
        try { RealityData.checked(game); fail("too many layers"); } catch (IOException expected) {}
    }
    @Test public void careerCommitsCompleteResultsOnceAndSurvivesReopen() throws Exception {
        android.content.Context c = RuntimeEnvironment.getApplication();
        String base = PrCareer.sessionPrefix(c);
        String win = "PR1\t1800000000\ttest_map\t64\t1\t1\t25\t6\t10\t2\t320\n";
        File receipt = new File(base + "-1.round");
        File destination = receipt.getParentFile();
        put(destination, receipt.getName(), win);
        put(destination, receipt.getName() + ".part", win);
        put(destination, new File(base + "-2.round").getName(), "PR1\ttruncated");
        PrCareer.Record first = PrCareer.read(c);
        assertEquals(1, first.rounds);
        assertEquals(1, first.added);
        assertEquals(1, first.wins);
        assertEquals(1, first.rejected);
        assertTrue(first.details().contains("Marksman   ·   Earned"));
        assertTrue(first.details().contains("Squad support   ·   Earned"));
        assertFalse(receipt.exists());
        put(destination, receipt.getName(), win);
        put(destination, new File(base + "-3.round").getName(),
                "PR1\t1800000001\ttest_map\t32\t2\t1\t-4\t-2\t1\t4\t600\n");
        PrCareer.Record next = PrCareer.read(c);
        assertEquals(2, next.rounds);
        assertEquals(1, next.added);
        assertEquals(1, next.maps);
        assertEquals(21, next.score);
        assertEquals(4, next.teamwork);
        assertEquals(11, next.kills);
        assertEquals(6, next.deaths);
        assertEquals(920, next.seconds);
        assertTrue(next.recent.get(0).startsWith("Loss"));
        assertEquals(0, PrCareer.read(c).added);
        assertEquals(2, PrCareer.read(c).rounds);
    }
    @Test public void hudOnlyReportsAvailableDataAndClearsForSightsAndDeath() {
        int foot = 2 | 8, tank = 3 | 8 | 2048, ammo = 65 | (24 << 8) | (3 << 16);
        assertEquals("", PrHud.label(0, tank, ammo, 7, 0, 60));
        assertEquals("", PrHud.label(1, foot, ammo, 0, 15, 60));
        assertEquals("24 RDS  /  3 MAG", PrHud.label(2, foot, ammo, 0, 15, 60));
        assertEquals("", PrHud.label(3, foot, ammo | 4, 0, 15, 60));
        assertEquals("", PrHud.label(3, foot | 16, ammo, 0, 15, 60));
        assertEquals("", PrHud.label(2, foot, ammo | (255 << 8), 0, 15, 60));
        assertEquals("TANK   F1   1 FREE   X SMOKE", PrHud.label(2, tank, ammo, 0x307, 0, 60));
        assertEquals("HELI   F1   FULL   X FLARES   58 FPS",
                PrHud.label(3, tank | (3 << 24), 0, 0x303, 2, 58));
    }
    @Test public void repeatedSettingsStayInPr() throws Exception {
        File root = dir();
        File game = new File(root, "ProjectReality");
        fixture(game);
        put(root, "Game Files/mods/bf2/AI/AIDefault.ai", "stock");
        RealityData.bots(game, 15, 50);
        RealityData.bots(game, 63, 90);
        String changed = read(game, "mods/pr/AI/AIDefault.ai");
        assertEquals(1, changed.split("setMaxNBots", -1).length - 1);
        assertTrue(changed.contains("setMaxNBots 63\r\n"));
        assertTrue(changed.contains("setBotSkill 0.90\r\n"));
        assertTrue(changed.endsWith("run BotNames.ai\r\n"));
        assertEquals("stock", read(root, "Game Files/mods/bf2/AI/AIDefault.ai"));
        try { RealityData.bots(game, 64, 100); fail("allowed 64 bots"); } catch (IllegalArgumentException expected) {}
        assertEquals(changed, read(game, "mods/pr/AI/AIDefault.ai"));
    }
    @Test public void restrictFiles() {
        assertNull(PrImport.place("{app}/mods/pr/../bf2/test"));
        assertNull(PrImport.place("{app}/mods/pr/evil\\file"));
        assertNull(PrImport.place("{app}/mods/pr/tool.exe"));
        assertNull(PrImport.place("{app}/mods/bf2/mod.desc"));
        assertFalse(RealityData.mapFolder("other\"map"));
        assertEquals("mods/pr/mod.desc", PrImport.place("{app}/mods/pr/Mod.desc"));
        assertEquals("mods/pr/openbf2/python/test.py", PrImport.place("{app}/python/test.py"));
    }
    @Test public void copyNeverChangesOriginalsAndCanAddFiles() throws Exception {
        File pc = dir(), game = dir();
        put(pc, "mods/pr/Mod.desc", "fixture");
        put(pc, "mods/pr/AI/AIDefault.ai", "original");
        put(pc, "mods/pr/bin/dont-import.exe", "skip");
        put(pc, "python/example", "fixture");
        put(pc, "pylib-2.7.12.zip", "fixture");
        SourceFolder source = new SourceFolder() {
            Node node(File f) { return new Node(f.getPath(), f.getName(), f.isDirectory(), f.length()); }
            Node root() { return node(pc); }
            List<Node> list(String id) {
                List<Node> nodes = new ArrayList<>();
                for (File f : new File(id).listFiles()) nodes.add(node(f));
                return nodes;
            }
            InputStream open(Node file) throws IOException { return new FileInputStream(file.id); }
            Tail tail(Node file) { throw new AssertionError("Opened for writing"); }
            boolean delete(Node file) { throw new AssertionError("Deleted original"); }
        };
        PrFolder folder = PrFolder.find(source, game);
        assertNotNull(folder);
        folder.take(false, ignored -> {});
        assertEquals("", RealityData.issue(game));
        assertFalse(new File(game, "mods/pr/bin/dont-import.exe").exists());
        RealityData.bots(game, 23, 40);
        assertEquals("original", read(pc, "mods/pr/AI/AIDefault.ai"));
        assertTrue(PrFolder.find(source, game).nothing());
        put(pc, "mods/pr/levels/test/Client.zip", "new");
        PrFolder more = PrFolder.find(source, game);
        assertEquals(1, more.maps());
        more.take(false, ignored -> {});
        assertEquals("new", read(game, "mods/pr/levels/test/Client.zip"));
        assertTrue(read(game, "mods/pr/AI/AIDefault.ai").contains("setMaxNBots 23"));
    }
    @Implements(GameActivity.class)
    public static class InputSink {
        static final List<Integer> events = new ArrayList<>();
        @Implementation protected static void keyDown(int code) { events.add(code); }
        @Implementation protected static void keyUp(int code) { events.add(-code); }
    }
    private static void press(FpsPad pad, int code, boolean down) {
        pad.gamepadKey(new KeyEvent(down ? KeyEvent.ACTION_DOWN : KeyEvent.ACTION_UP, code));
    }
    private static void tick(FpsPad pad, long elapsed) {
        android.os.SystemClock.sleep(elapsed);
        ReflectionHelpers.setField(pad, "now", android.os.SystemClock.uptimeMillis());
        ReflectionHelpers.callInstanceMethod(pad, "service");
    }
    @Test @Config(shadows = InputSink.class)
    public void thorButtonsDriveThePrKeyQueue() {
        FpsPad pad = new FpsPad(RuntimeEnvironment.getApplication());
        ReflectionHelpers.setField(pad, "mode", TouchLayout.MODE_PLAY);
        ReflectionHelpers.setField(pad, "sit", TouchLayout.FOOT);
        List<Integer> sent = InputSink.events;
        sent.clear();
        tick(pad, 500);
        press(pad, KeyEvent.KEYCODE_DPAD_UP, true);
        press(pad, KeyEvent.KEYCODE_DPAD_UP, false);
        press(pad, KeyEvent.KEYCODE_DPAD_LEFT, true);
        press(pad, KeyEvent.KEYCODE_DPAD_LEFT, false);
        tick(pad, 230);
        assertTrue(sent.containsAll(Arrays.asList(KeyEvent.KEYCODE_ENTER, -KeyEvent.KEYCODE_ENTER,
                KeyEvent.KEYCODE_CAPS_LOCK, -KeyEvent.KEYCODE_CAPS_LOCK)));
        sent.clear();
        int b = KeyEvent.KEYCODE_BUTTON_B;
        press(pad, b, true);
        press(pad, b, false);
        tick(pad, 500);
        assertEquals(Arrays.asList(KeyEvent.KEYCODE_CTRL_LEFT), sent);
        press(pad, b, true);
        press(pad, b, false);
        tick(pad, 250);
        assertEquals(Arrays.asList(KeyEvent.KEYCODE_CTRL_LEFT, -KeyEvent.KEYCODE_CTRL_LEFT), sent);
        press(pad, b, true);
        tick(pad, 410);
        tick(pad, 90);
        press(pad, b, false);
        tick(pad, 220);
        assertTrue(sent.contains(KeyEvent.KEYCODE_Z));
        assertTrue(sent.contains(-KeyEvent.KEYCODE_Z));
        ReflectionHelpers.setField(pad, "cw", 2 << 14);
        press(pad, b, true);
        press(pad, b, false);
        tick(pad, 500);
        assertEquals(2, Collections.frequency(sent, KeyEvent.KEYCODE_Z));
    }
    @Test @Config(shadows = InputSink.class)
    public void crewButtonsSkipTakenSeatsAndCancelUnsafeExits() {
        FpsPad pad = new FpsPad(RuntimeEnvironment.getApplication());
        ReflectionHelpers.setField(pad, "mode", TouchLayout.MODE_PLAY);
        ReflectionHelpers.setField(pad, "sit", TouchLayout.TANK);
        int tank = 3 | 8 | 2048, y = KeyEvent.KEYCODE_BUTTON_Y;
        pad.setState(tank, 0, 0x307, 0);
        List<Integer> sent = InputSink.events;
        sent.clear();
        tick(pad, 500);
        press(pad, KeyEvent.KEYCODE_DPAD_DOWN, true);
        press(pad, KeyEvent.KEYCODE_DPAD_DOWN, false);
        press(pad, KeyEvent.KEYCODE_BUTTON_X, true);
        press(pad, KeyEvent.KEYCODE_BUTTON_X, false);
        tick(pad, 250);
        assertTrue(sent.contains(KeyEvent.KEYCODE_F3));
        assertTrue(sent.contains(KeyEvent.KEYCODE_X));
        assertFalse(sent.contains(KeyEvent.KEYCODE_R));
        sent.clear();
        press(pad, y, true);
        tick(pad, 120);
        press(pad, y, false);
        tick(pad, 700);
        press(pad, y, true);
        pad.setState(tank | (2 << 16), 0, 0x607, 0);
        tick(pad, 700);
        press(pad, y, false);
        press(pad, y, true);
        pad.onWindowFocusChanged(false);
        tick(pad, 700);
        assertFalse(sent.contains(KeyEvent.KEYCODE_E));
        ReflectionHelpers.setField(pad, "mode", TouchLayout.MODE_PLAY);
        press(pad, y, true);
        tick(pad, 700);
        tick(pad, 700);
        press(pad, y, false);
        assertEquals(1, Collections.frequency(sent, KeyEvent.KEYCODE_E));
        assertTrue(sent.contains(-KeyEvent.KEYCODE_E));
    }
    private static View find(View v, String label) {
        if (v instanceof TextView && ((TextView)v).getText().toString().startsWith(label)) return v;
        if (v instanceof ViewGroup) {
            ViewGroup g = (ViewGroup)v;
            for (int i = 0; i < g.getChildCount(); i++) {
                View child = find(g.getChildAt(i), label);
                if (child != null) return child;
            }
        }
        return null;
    }
    private static void settle(SetupActivity screen) throws Exception {
        ExecutorService executor = ReflectionHelpers.getField(screen, "worker");
        executor.submit(() -> {}).get(15, TimeUnit.SECONDS);
        Shadows.shadowOf(Looper.getMainLooper()).idle();
    }
    private static android.app.AlertDialog dialog() {
        Shadows.shadowOf(Looper.getMainLooper()).idle();
        android.app.AlertDialog d = org.robolectric.shadows.ShadowAlertDialog.getLatestAlertDialog();
        assertTrue(d.isShowing());
        return d;
    }
    private static void item(int index) {
        android.widget.ListView items = dialog().getListView();
        items.performItemClick(items.getAdapter().getView(index, null, items), index, index);
    }
    @Test public void rotationAndVehicleSettingsSurviveLauncherRecreation() throws Exception {
        File game = SetupActivity.gameDir(RuntimeEnvironment.getApplication());
        fixture(game);
        org.robolectric.android.controller.ActivityController<SetupActivity> flow =
                Robolectric.buildActivity(SetupActivity.class).setup();
        SetupActivity a = flow.get();
        settle(a);
        View root = a.getWindow().getDecorView();
        find(root, "Bot routing").performClick();
        find(root, "Bot start").performClick();
        find(root, "Bot activity").performClick();
        find(root, "Map rotation").performClick();
        dialog().getButton(android.app.AlertDialog.BUTTON_NEUTRAL).performClick();
        item(0);
        item(1);
        item(1);
        item(0); // Start with the second layer.
        dialog().getButton(android.app.AlertDialog.BUTTON_POSITIVE).performClick();
        Shadows.shadowOf(Looper.getMainLooper()).idle();
        find(root, "Rounds per map").performClick();
        item(2);
        find(root, "Round limit").performClick();
        item(3);
        find(root, "Vehicle and flight").performClick();
        item(0);
        item(4);
        item(2);
        dialog().dismiss();
        find(root, "Extra HUD").performClick();
        item(3);
        find(root, "Detailed script logs").performClick();
        assertTrue(((TextView)find(root, "Detailed script logs")).getText().toString().endsWith("On"));
        flow.pause().stop().destroy();
        flow = Robolectric.buildActivity(SetupActivity.class).setup();
        a = flow.get();
        settle(a);
        root = a.getWindow().getDecorView();
        find(root, "Deploy").performClick();
        settle(a);
        PrMatch match = RealityData.checked(game);
        assertEquals("test_map/64\ntest_map/32\n", RealityData.schedule(match.maps));
        assertEquals(3, match.rounds);
        assertEquals(20, match.minutes);
        assertEquals(150, TouchSettings.load(a).turret);
        assertTrue(TouchSettings.load(a).invertFlight);
        Intent launch = Shadows.shadowOf(a).getNextStartedActivity();
        assertEquals(3, launch.getIntExtra("hud", -1));
        assertTrue(launch.getBooleanExtra("trace", false));
        assertFalse(launch.getBooleanExtra("assistedBots", true));
        assertTrue(launch.getBooleanExtra("earlyBots", false));
        assertFalse(launch.getBooleanExtra("botActivity", true));
        flow.pause().stop().destroy();
    }
    @Test public void hudUpdatesWhenVisibleAndDropsStaleLabels() {
        android.app.Activity a = Robolectric.buildActivity(android.app.Activity.class).setup().get();
        a.getIntent().putExtra("hud", 3);
        android.widget.RelativeLayout parent = new android.widget.RelativeLayout(a);
        PrHud hud = new PrHud(a, parent);
        TextView strip = (TextView)parent.getChildAt(0);
        int[] state = {10, 65 | (20 << 8) | (1 << 16), 65530 << 16, 0};
        hud.update(true, -1, state);
        assertEquals("20 RDS  /  1 MAG", strip.getText().toString());
        android.os.SystemClock.sleep(1000);
        state[2] = 54 << 16;
        hud.update(true, -1, state);
        assertTrue(strip.getText().toString().endsWith("60 FPS"));
        hud.update(true, 2, state);
        assertEquals(View.GONE, strip.getVisibility());
        hud.update(true, -1, state);
        assertEquals(View.VISIBLE, strip.getVisibility());
        state[1] |= 4;
        hud.update(true, -1, state);
        assertEquals(View.GONE, strip.getVisibility());
        state[0] = 11;
        hud.update(true, -1, state);
        assertTrue(strip.getText().toString().startsWith("TANK"));
        hud.update(false, -1, state);
        assertEquals(View.GONE, strip.getVisibility());
    }
    @Test public void returningFromTheGameImportsAndShowsTheLastRound() throws Exception {
        org.robolectric.android.controller.ActivityController<SetupActivity> flow =
                Robolectric.buildActivity(SetupActivity.class).setup();
        SetupActivity screen = flow.get();
        settle(screen);
        View root = screen.getWindow().getDecorView();
        assertNotNull(find(root, "Your first completed round"));
        flow.pause();
        File result = new File(PrCareer.sessionPrefix(screen) + "-1.round");
        put(result.getParentFile(), result.getName(),
                "PR1\t1800000000\ttest_map\t64\t1\t1\t25\t6\t10\t2\t320\n");
        flow.resume();
        settle(screen);
        TextView line = (TextView)find(root, "1 round    ·    1 win");
        assertTrue(line.getText().toString().contains("Last round"));
        find(root, "Service record").performClick();
        assertNotNull(find(dialog().getWindow().getDecorView(), "LOCAL CO-OP"));
        dialog().dismiss();
        flow.pause().stop().destroy();
    }
    @Test public void launcherRequiresDataAndDeploysToDedicatedActivity() throws Exception {
        org.robolectric.android.controller.ActivityController<SetupActivity> flow =
                Robolectric.buildActivity(SetupActivity.class).setup();
        SetupActivity a = flow.get();
        settle(a);
        View root = a.getWindow().getDecorView();
        assertFalse(find(root, "Deploy").isEnabled());
        assertTrue(find(root, "Import PR").isEnabled());
        File game = SetupActivity.gameDir(a);
        fixture(game);
        flow.pause().stop().destroy();
        flow = Robolectric.buildActivity(SetupActivity.class).setup();
        a = flow.get();
        settle(a);
        root = a.getWindow().getDecorView();
        assertNotNull(find(root, "Test Town"));
        assertTrue(find(root, "Deploy").isEnabled());
        find(root, "Deploy").performClick();
        settle(a);
        Intent intent = Shadows.shadowOf(a).getNextStartedActivity();
        assertNotNull(intent);
        assertEquals(GameActivity.class.getName(), intent.getComponent().getClassName());
        assertTrue(intent.getBooleanExtra("assistedBots", false));
        assertFalse(intent.getBooleanExtra("earlyBots", true));
        assertTrue(intent.getBooleanExtra("botActivity", false));
        assertEquals(32, RealityData.checked(game).maps.get(0).size);
        assertTrue(read(game, "mods/pr/AI/AIDefault.ai").contains("setMaxNBots 15"));
        assertEquals(60, Graphics.fpsCap(game));
        assertEquals(TouchSettings.TOUCH_AUTO, TouchSettings.load(a).touchMode);
        flow.pause().stop().destroy();
    }
}
