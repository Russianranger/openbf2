package com.mackillergr.bf2;

import android.content.Context;
import android.database.sqlite.SQLiteDatabase;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.SQLiteMode;
import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 33, manifest = Config.NONE)
@SQLiteMode(SQLiteMode.Mode.NATIVE)
public class OfflineCareerTest {
    private Context context;
    private File store;
    private File receipts;

    @Before public void prepare() {
        context = RuntimeEnvironment.getApplication();
        store = new File(context.getFilesDir(), "offline-career");
        receipts = new File(store, "receipts");
        assertTrue(receipts.mkdirs() || receipts.isDirectory());
    }

    private void receipt(int number, String value) throws Exception {
        File file = new File(receipts, String.format(java.util.Locale.US, "%032x.round", number));
        Files.write(file.toPath(), value.getBytes(StandardCharsets.US_ASCII));
    }

    @Test public void updateKeepsRankBadgeAndSpentCreditAndAggregatesWeaponsOnce() throws Exception {
        try (SQLiteDatabase db = SQLiteDatabase.openOrCreateDatabase(new File(store, "career.db"), null)) {
            db.execSQL("CREATE TABLE rounds (id TEXT PRIMARY KEY,score INTEGER,kills INTEGER,deaths INTEGER)");
            db.execSQL("INSERT INTO rounds VALUES ('old',501,8,3)");
            db.execSQL("CREATE TABLE awards (id INTEGER,level INTEGER,earned INTEGER,round_id TEXT,PRIMARY KEY(id,level))");
            db.execSQL("INSERT INTO awards VALUES (1031119,1,1700000000,'old')");
            db.execSQL("CREATE TABLE unlocks (id INTEGER PRIMARY KEY)");
            db.execSQL("INSERT INTO unlocks VALUES (11)");
            db.execSQL("CREATE TABLE progression (id INTEGER PRIMARY KEY,credits_earned INTEGER)");
            db.execSQL("INSERT INTO progression VALUES (1,1)");
            db.setVersion(2);
        }
        int[] old = OfflineCareer.snapshot(context);
        assertArrayEquals(new int[]{2,501,8,3,1,2,0,1,1,11,1031119,1,1700000000,0}, old);
        assertFalse(OfflineCareer.selectUnlock(context, 22));
        String detail = "3 300 7 2\nA 1031619 1 1701000000\nW 5 uspis_92fs 5 1 1560\n"
                + "W 5 rupis_baghira 2 1 1490\nW 10 kni_knife 0 0 7300\n";
        receipt(1, detail);
        int[] after = OfflineCareer.snapshot(context);
        assertArrayEquals(new int[]{2,801,15,5,2,3,1,1,2,11,1031119,1,1700000000,
            1031619,1,1701000000,2,5,7,2,3,9,0,0,7}, after);
        receipt(1, detail);
        assertArrayEquals(after, OfflineCareer.snapshot(context));
        assertTrue(OfflineCareer.selectUnlock(context, 22));
        assertFalse(OfflineCareer.selectUnlock(context, 33));
        assertTrue(OfflineCareer.summary(context).contains("USPIS 92FS   5 · 1 · 0:00:01"));
        receipt(2, "3 1 1 0\nW 5 uspis_92fs 1 0 973\n");
        int[] next = OfflineCareer.snapshot(context);
        assertArrayEquals(new int[]{5,8,2,4,9,0,0,7}, Arrays.copyOfRange(next, next.length - 8, next.length));
    }

    @Test public void usesMovieSlotsAndCombinesExplosivesBeforeRounding() throws Exception {
        receipt(1, "3 15 7 1\nW 11 c4_explosives 1 0 450\nW 12 usmin_claymore 2 1 375\n"
                + "W 15 at_mine 1 0 275\nW 13 grenade 2 0 3300\nW 14 shock 1 0 2100\n"
                + "W 17 grapple 0 0 2000\n");
        int[] stats = OfflineCareer.snapshot(context);
        assertArrayEquals(new int[]{3,10,1,0,2,11,4,1,1,12,2,0,3},
                Arrays.copyOfRange(stats, stats.length - 13, stats.length));
    }

    @Test public void acceptsOldReceiptsAndRejectsIncompleteOrDuplicateWeaponData() throws Exception {
        receipt(1, "1 150 2 3\n");
        receipt(2, "2 350 7 1\nA 1031119 1 1700000000\n");
        int[] before = OfflineCareer.snapshot(context);
        assertArrayEquals(new int[]{2,500,9,4,2,2,1,0,1,1031119,1,1700000000,0}, before);
        String[] bad = {"W 19 bad 1 2 3", "W 5 bad -1 0 0", "W 3 ..//xx 0 0 0",
                "W 0 x 0 0 0\nW 0 x 0 0 1", "W 5 x 0 0", "A 999 1 1700000000"};
        for (int i = 0; i < bad.length; ++i)
            receipt(3 + i, "3 1000 1 2\nA 1031406 1 1700000000\n" + bad[i] + "\n");
        assertArrayEquals(before, OfflineCareer.snapshot(context));
        assertTrue(OfflineCareer.summary(context).contains("could not be read"));
        assertEquals(bad.length, receipts.list().length);
    }
}
