package com.mackillergr.bf2;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;

/** [CHOSEN, not recovered] Primary ammo and spare magazines, independent of touch controls.
 * The game thread publishes a coherent snapshot. See PortShim/AndroidAmmo.h. */
final class AmmoReadout {
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path plate = new Path();
    private long snapshot;
    private int rounds, capacity;
    private String digits, reserve;
    private boolean reloading;

    AmmoReadout() {
        paint.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
    }

    boolean update(long value) {
        if (snapshot == value) return false;
        snapshot = value;
        capacity = (int)(value >>> 16) & 0xffff;
        rounds = (int)value & 0xffff;
        digits = Integer.toString(rounds);
        reserve = (value & (1L << 49)) != 0 ? "\u221e"
                : (value & (1L << 48)) != 0 ? Integer.toString((int)(value >>> 32) & 0xffff) : null;
        reloading = (value & (1L << 50)) != 0;
        return true;
    }

    void draw(Canvas canvas, int width, int height) {
        if (capacity == 0 || height <= 0 || width <= 0) return;
        float scale = Math.min(height / 720f, width / 800f);
        int countColor = rounds == 0 || (capacity > 1 && rounds * 10 <= capacity * 3)
                ? 0xffff9676 : 0xfff3efd5;
        paint.setTextSize(29);
        float numberWidth = Math.max(35, paint.measureText(digits));
        paint.setTextSize(21);
        float divider = numberWidth + 78;
        float w = divider + (reserve == null ? 0 : Math.max(68, paint.measureText(reserve) + 48));
        // Stay below the crouch control even when the virtual buttons are visible.
        int save = canvas.save();
        canvas.translate(width - (w + 8) * scale, height - 55 * scale);
        canvas.scale(scale, scale);
        plate.rewind();
        plate.moveTo(0, 12); plate.lineTo(12, 0); plate.lineTo(w, 0);
        plate.lineTo(w, 48); plate.lineTo(0, 48); plate.close();
        paint.setStyle(Paint.Style.FILL); paint.setColor(0xe01d2421); canvas.drawPath(plate, paint);
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1);
        paint.setColor(0xb4c4bd98); canvas.drawPath(plate, paint);
        paint.setStyle(Paint.Style.FILL);
        paint.setTextSize(29); paint.setColor(countColor);
        canvas.drawText(digits, 12, 30, paint);
        paint.setTextSize(12); paint.setColor(0xffd9cb9a);
        canvas.drawText(reloading ? "RELOAD" : "RDS", 18 + numberWidth, 29, paint);
        if (reserve != null) {
            paint.setColor(0x88c4bd98); canvas.drawRect(divider, 7, divider + 1, 32, paint);
            paint.setTextSize(21); paint.setColor(0xfff3efd5);
            canvas.drawText(reserve, divider + 8, 29, paint);
            paint.setTextSize(11); paint.setColor(0xffd9cb9a);
            canvas.drawText("MAGS", w - 34, 29, paint);
        }
        float step = (w - 20) / 24;
        int full = Math.min(24, (rounds * 24 + capacity - 1) / capacity);
        for (int i = 0; i < 24; i++) {
            paint.setColor(i < full ? countColor : 0xff555950);
            canvas.drawRect(11 + i * step, 36, 10 + (i + 1) * step, 41, paint);
        }
        canvas.restoreToCount(save);
    }
}
