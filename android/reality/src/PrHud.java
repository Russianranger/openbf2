package io.github.sami16kazah.openbf2;

import android.app.Activity;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.View;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import android.widget.TextView;

/** [CHOSEN, not recovered] Reads the existing local HUD snapshot. No extra JNI or render pass. */
final class PrHud {
    private static final String[] VEHICLES = {"TANK", "APC", "HELI", "LIGHT", "JET", "AA", "BOAT"};
    private final int level;
    private final TextView strip;
    private long since;
    private int startFrames, fps = -1;
    private int player = -1, weapon, seats, type, rate;

    PrHud(Activity activity, ViewGroup parent) {
        level = activity.getIntent().getIntExtra("hud", 1);
        strip = new TextView(activity);
        if (level == 0) return;
        int unit = Math.round(4 * activity.getResources().getDisplayMetrics().density);
        strip.setTextSize(12);
        strip.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        strip.setSingleLine(true);
        strip.setTextColor(0xfff4e2ae);
        strip.setBackgroundColor(0xc0131d17);
        strip.setPadding(3 * unit, unit, 3 * unit, unit);
        strip.setVisibility(View.GONE);
        RelativeLayout.LayoutParams params = new RelativeLayout.LayoutParams(-2, -2);
        params.addRule(RelativeLayout.CENTER_HORIZONTAL);
        params.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
        params.bottomMargin = 3 * unit;
        parent.addView(strip, params);
    }

    void update(boolean play, int hud, int[] state) {
        if (level == 0) return;
        // Ignore unrelated flags, weapon slot and the per-frame counter when comparing labels.
        int p = state[0] & 0x07ff091f, w = state[1] & 0xffff55;
        int s = state[2] & 0xffff, t = (state[3] >>> 16) & 15;
        if (!play || hud > 0 || (p & 24) != 8 || (p & 7) < 2) {
            since = 0;
            fps = player = -1;
            if (strip.getVisibility() == View.VISIBLE) strip.setVisibility(View.GONE);
            return;
        }
        if (level == 3) {
            long now = SystemClock.uptimeMillis(), elapsed = now - since;
            int frames = state[2] >>> 16;
            if (since == 0 || elapsed >= 1000) {
                fps = since == 0 || elapsed > 2500 ? -1
                        : Math.round(((frames - startFrames) & 65535) * 1000f / elapsed);
                since = now;
                startFrames = frames;
            }
        }
        if (player == p && weapon == w && seats == s && type == t && rate == fps) return;
        player = p;
        weapon = w;
        seats = s;
        type = t;
        rate = fps;
        String text = label(level, p, w, s, t, fps);
        if (!text.isEmpty()) strip.setText(text);
        strip.setVisibility(text.isEmpty() ? View.GONE : View.VISIBLE);
    }

    static String label(int level, int player, int weapon, int seats, int type, int fps) {
        if (level < 1 || (player & 24) != 8 || (player & 7) < 2) return "";
        boolean crew = (player & 7) == 3;
        if ((!crew || (player & 256) != 0) && (weapon & 4) != 0) return "";
        String line = "";
        if (crew) {
            int seat = (player >>> 16) & 15;
            int free = (seats & 255) & ~(seats >>> 8) & ~(1 << seat);
            line = (type >= 0 && type < VEHICLES.length ? VEHICLES[type] : "VEHICLE")
                    + "   F" + (seat + 1);
            if ((seats & 255) != 0 && ((player >>> 20) & 15) <= 8)
                line += free == 0 ? "   FULL" : "   " + Integer.bitCount(free) + " FREE";
            int category = (player >>> 24) & 7;
            if ((player & 2048) != 0) line += category == 2 || category == 3 ? "   X FLARES" : "   X SMOKE";
        }
        if (level >= 2 && (!crew || (player & 256) != 0) && (weapon & 65) == 65) {
            int rounds = (weapon >>> 8) & 255, mags = (weapon >>> 16) & 255;
            if (rounds != 255) {
                if (!line.isEmpty()) line += "   ";
                line += (weapon & 16) != 0 ? "RELOADING" : rounds + " RDS";
                if (mags != 255) line += "  /  " + mags + " MAG";
            }
        }
        if (level == 3 && fps >= 0) line += (line.isEmpty() ? "" : "   ") + fps + " FPS";
        return line;
    }
}
