package io.github.sami16kazah.openbf2;

import android.system.Os;
import android.util.DisplayMetrics;
import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import org.libsdl.app.SDLActivity;

/** [CHOSEN, not recovered] The PR client lives for one session in :prgame. */
abstract class RealityHost extends SDLActivity {
    private PrMatch match;

    @Override protected String[] getLibraries() {
        return new String[]{"SDL3", "dice_py27", "bf2_client_pr"};
    }
    @Override protected String getMainFunction() { return "main"; }

    @Override public void loadLibraries() {
        try {
            File game = SetupActivity.gameDir(this);
            match = RealityData.checked(game);
            File home = getDir("reality", MODE_PRIVATE);
            File state = new File(home, "state");
            File settings = new File(home, "pr-server.con"), maps = new File(home, "pr-maps.con");
            match.writeServer(settings, maps);
            int quality = Graphics.current(game);
            Graphics.applyToProfiles(state, quality);
            PrMatch.applyShaders(game, quality == 2);
            Os.setenv("HOME", home.getAbsolutePath(), true);
            Os.setenv("XDG_DATA_HOME", state.getAbsolutePath(), true);
            Os.setenv("XDG_CACHE_HOME", new File(home, "cache").getAbsolutePath(), true);
            Os.setenv("SDL_ENABLE_SCREEN_KEYBOARD", "0", true);
            Os.setenv("BF2_METAL_SKIP_REFUSED_DRAWS", "1", true);
            Os.setenv("BF2_UNLOCK_ALL", "0", true);
            Os.setenv("BF2_SPREAD", "100", true);
            Os.setenv("BF2_SKIP_MIP_LEVELS", Graphics.skipMipLevels(quality), true);
            Os.setenv("BF2_VIDEO_SCHEME", Integer.toString(Graphics.scheme(quality)), true);
            Os.setenv("BF2_VIEW_DISTANCE", Graphics.viewDistance(quality), true);
            Os.setenv("BF2_FPS_CAP", Integer.toString(Graphics.fpsCap(game)), true);
            Os.setenv("BF2_PR_TIME_LIMIT", Integer.toString(match.minutes * 60), true);
            Os.setenv("THOR_PR_MAP_COUNT", Integer.toString(match.maps.size()), true);
            Os.setenv("THOR_BOT_ROUTING", getIntent().getBooleanExtra("assistedBots", false) ? "1" : "0", true);
            com.mackillergr.bf2.BotActivityView.configure(getIntent());
            Os.setenv("THOR_PR_RESULTS", PrCareer.sessionPrefix(this), true);
            // Upstream tests for presence of the trace flag. "0" would enable it.
            if (getIntent().getBooleanExtra("trace", false)) Os.setenv("BF2_PR_TRACE", "1", true);
            else Os.unsetenv("BF2_PR_TRACE");
            Os.setenv("BF2_PR_SERVER", settings.getAbsolutePath(), true);
            Os.setenv("BF2_PR_MAPS", maps.getAbsolutePath(), true);
        } catch (Exception e) {
            throw new IllegalStateException("Project Reality setup failed. " + e.getMessage(), e);
        }
        super.loadLibraries();
    }

    @Override protected String[] getArguments() {
        DisplayMetrics display = new DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(display);
        int w = Math.max(display.widthPixels, display.heightPixels);
        int h = Math.min(display.widthPixels, display.heightPixels);
        List<String> args = new ArrayList<>(Arrays.asList("+modPath", "mods/pr", "+fullscreen", "1",
                "+szx", Integer.toString(w), "+szy", Integer.toString(h), "+restart", "1"));
        args.addAll(match.arguments());
        return args.toArray(new String[0]);
    }

    @Override protected void onDestroy() {
        try { super.onDestroy(); }
        finally {
            if (android.app.Application.getProcessName().equals(getPackageName() + ":prgame"))
                android.os.Process.killProcess(android.os.Process.myPid());
        }
    }
}
