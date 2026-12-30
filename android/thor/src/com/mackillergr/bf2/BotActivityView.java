package com.mackillergr.bf2;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.system.ErrnoException;
import android.system.Os;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.TextView;

/** [CHOSEN] Read-only offline HUD shared by the two isolated SDL processes. */
public final class BotActivityView extends TextView implements Runnable {
    private static native long nativeSnapshot();
    private long last, updated;

    public static void configure(Intent intent) throws ErrnoException {
        if (!intent.hasExtra("earlyBots")) return;
        boolean early = intent.getBooleanExtra("earlyBots", false);
        android.util.Log.i("ThorBots", "Start=" + (early ? "immediate" : "with player")
                + " assisted=" + intent.getBooleanExtra("assistedBots", false)
                + " activity=" + intent.getBooleanExtra("botActivity", false));
        Os.setenv("THOR_BOT_START", early ? "1" : "0", true);
        if (intent.getBooleanExtra("botActivity", false)) Os.setenv("THOR_BOT_ACTIVITY", "1", true);
        else Os.unsetenv("THOR_BOT_ACTIVITY");
    }

    public static void attach(Activity activity) {
        if (!activity.getIntent().getBooleanExtra("botActivity", false)) return;
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(-2, -2, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        lp.topMargin = Math.round(8 * activity.getResources().getDisplayMetrics().density);
        activity.addContentView(new BotActivityView(activity), lp);
    }

    private BotActivityView(Activity activity) {
        super(activity);
        int unit = Math.round(4 * getResources().getDisplayMetrics().density);
        setTextSize(12);
        setTypeface(Typeface.DEFAULT_BOLD);
        setTextColor(0xfff4e2ae);
        setBackgroundColor(0xc0131d17);
        setPadding(3 * unit, unit, 3 * unit, unit);
        setGravity(Gravity.CENTER);
        setVisibility(GONE);
    }

    // Mirrors thorcoop::Activity. New arrivals without a movement sample are
    // deliberately not reported as stationary.
    static String label(long sample) {
        int total = (int)(sample & 1023);
        if (total == 0) return "";
        int up = (int)((sample >>> 10) & 1023);
        String title = "BOTS   " + up + "/" + total + " deployed";
        if ((sample & (1L << 40)) != 0) return title + "   ·   Waiting for you";
        int moving = (int)((sample >>> 20) & 1023);
        int still = (int)((sample >>> 30) & 1023);
        if (up > 0 && moving + still == 0) return title + "   ·   Measuring movement";
        return title + "   ·   " + moving + " moving   ·   " + still + " stationary";
    }

    @Override protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        post(this);
    }

    @Override protected void onDetachedFromWindow() {
        removeCallbacks(this);
        super.onDetachedFromWindow();
    }

    @Override public void run() {
        if (!isAttachedToWindow()) return;
        long now = SystemClock.uptimeMillis();
        long sample = nativeSnapshot();
        if (sample != last) {
            last = sample;
            updated = now;
            String message = label(sample);
            if (!message.contentEquals(getText())) setText(message);
            setVisibility(message.isEmpty() ? GONE : VISIBLE);
        } else if (now - updated > 5000) {
            setVisibility(GONE);
        }
        postDelayed(this, 500);
    }
}
