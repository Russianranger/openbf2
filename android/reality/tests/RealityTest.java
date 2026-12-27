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
        assertEquals(32, RealityData.checked(game).maps.get(0).size);
        assertTrue(read(game, "mods/pr/AI/AIDefault.ai").contains("setMaxNBots 15"));
        assertEquals(60, Graphics.fpsCap(game));
        assertEquals(TouchSettings.TOUCH_AUTO, TouchSettings.load(a).touchMode);
        flow.pause().stop().destroy();
    }
}
