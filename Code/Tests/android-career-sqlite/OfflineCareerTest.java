package com.mackillergr.bf2;
import android.content.Context;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.SQLiteMode;
import static org.junit.Assert.*;
@RunWith(RobolectricTestRunner.class)
@Config(sdk=33, manifest=Config.NONE)
@SQLiteMode(SQLiteMode.Mode.NATIVE)
public class OfflineCareerTest {
  private void write(File path, String value) throws Exception { Files.write(path.toPath(),value.getBytes(StandardCharsets.US_ASCII)); }
  @Test public void nativeLedgerReopenReplayAndRank() throws Exception {
    Context context=RuntimeEnvironment.getApplication();
    File store=new File(context.getFilesDir(),"offline-career");
    File receipts=new File(store,"receipts"); assertTrue(receipts.mkdirs());
    File first=new File(receipts,"00000000000000000000000000000001.round");
    write(first,"1 159 8 1\n");
    String expected=OfflineCareer.summary(context);
    assertTrue(expected,expected.contains("Private First Class · 159 career points"));
    assertTrue(expected,expected.contains("1 completed round · 8 kills · 1 death"));
    assertFalse(first.exists());
    assertEquals(expected,OfflineCareer.summary(context)); // close/reopen SQLiteDatabase
    write(first,"1 999 99 99\n");
    assertEquals(expected,OfflineCareer.summary(context)); // same ID may not change earned record
    assertFalse(first.exists());
    try(SQLiteDatabase db=SQLiteDatabase.openOrCreateDatabase(new File(store,"career.db"),null);
        Cursor c=db.rawQuery("SELECT COUNT(*),SUM(score),SUM(kills),SUM(deaths) FROM rounds",null)) {
      assertTrue(c.moveToFirst()); assertEquals(1,c.getLong(0)); assertEquals(159,c.getLong(1));
      assertEquals(8,c.getLong(2)); assertEquals(1,c.getLong(3));
    }
    write(new File(receipts,"00000000000000000000000000000002.round"),"1 -10 0 1\n");
    String changed=OfflineCareer.summary(context);
    assertTrue(changed,changed.startsWith("Private · 149 career points"));
    assertTrue(changed,changed.contains("2 completed rounds · 8 kills · 2 deaths"));
    write(new File(receipts,"00000000000000000000000000000003.round"),"1 100 -2 0\n");
    assertTrue(OfflineCareer.summary(context).contains("A round receipt could not be read"));
    write(new File(store,"active"),"launch-test");
    assertTrue(OfflineCareer.summary(context).contains("Waiting for the offline server"));
    write(new File(store,"registered"),"launch-test");
    assertTrue(OfflineCareer.summary(context).contains("loaded career scoring"));
    OfflineCareer.disarm(context);
    assertFalse(OfflineCareer.summary(context).contains("loaded career scoring"));
  }

  @Test public void upgradeThenAwardChooseRestartAndReplay() throws Exception {
    Context context = RuntimeEnvironment.getApplication();
    File store = new File(context.getFilesDir(), "offline-career");
    File receipts = new File(store, "receipts");
    assertTrue(receipts.mkdirs());
    // Recreate the exact 0.1.5 schema and carry forward a soldier near a promotion.
    try (SQLiteDatabase old = SQLiteDatabase.openOrCreateDatabase(new File(store, "career.db"), null)) {
      old.execSQL("CREATE TABLE rounds (id TEXT PRIMARY KEY, score INTEGER NOT NULL, kills INTEGER NOT NULL, deaths INTEGER NOT NULL)");
      old.execSQL("INSERT INTO rounds VALUES ('legacy',495,25,4)");
    }
    assertEquals(0, OfflineCareer.snapshot(context)[6]);
    assertFalse(OfflineCareer.selectUnlock(context, 11));
    File earned = new File(receipts,"00000000000000000000000000000010.round");
    write(earned,"2 12 5 1\nA 1031119 1 1796000000\n");
    // A BFHQ read imports without touching the launcher's summary.
    assertArrayEquals(new int[]{1,507,30,5,2,2,1,0,1,1031119,1,1796000000}, OfflineCareer.snapshot(context));
    assertFalse(OfflineCareer.selectUnlock(context, 555)); // expansion weapon
    assertTrue(OfflineCareer.selectUnlock(context, 22));
    assertTrue(OfflineCareer.selectUnlock(context, 22)); // repeated Flash callback
    assertFalse(OfflineCareer.selectUnlock(context, 33));
    int[] expected = {1,507,30,5,2,2,0,1,1,22,1031119,1,1796000000};
    assertArrayEquals(expected, OfflineCareer.snapshot(context));
    write(earned,"2 2000 15 0\nA 1031105 1 1796000000\n");
    assertArrayEquals(expected, OfflineCareer.snapshot(context)); // prior committed receipt ID wins
    File invalid = new File(receipts,"00000000000000000000000000000011.round");
    write(invalid,"2 800 10 1\nA 1031105 1 1796000000\nA 999 1 1796000000\n");
    assertArrayEquals(expected, OfflineCareer.snapshot(context)); // all-or-nothing
    assertTrue(invalid.delete());
    write(new File(receipts,"00000000000000000000000000000012.round"), "2 -15 0 1\n");
    int[] afterPenalty = OfflineCareer.snapshot(context);
    assertEquals(1, afterPenalty[7]); // a signed score adjustment cannot revoke the gun
    assertEquals(0, afterPenalty[6]);
    assertTrue(OfflineCareer.summary(context).contains("1 badge · 0 unlock credits · 1 weapon unlocked"));
  }

  // Optional handoff from the real APK Python/stock co-op probe to the ARM64 kit test.
  @Test public void stockRoundThroughOriginalDatabaseAndWeaponChoice() throws Exception {
    String source = System.getenv("BF2_STOCK_ROUND_RECEIPT");
    org.junit.Assume.assumeTrue(source != null && !source.isEmpty());
    File round = new File(source);
    assertTrue(round.isFile());
    assertTrue(round.getName().matches("[0-9a-f]{32}\\.round"));
    File out = new File(System.getenv("BF2_BFHQ_PROOF_DIR"));
    Files.createDirectories(out.toPath());
    Context context = RuntimeEnvironment.getApplication();
    File receipts = new File(context.getFilesDir(), "offline-career/receipts");
    assertTrue(receipts.mkdirs());
    write(new File(receipts,"00000000000000000000000000000001.round"), "1 350 0 0\n");
    assertEquals(0, OfflineCareer.snapshot(context)[6]);
    Files.copy(round.toPath(),new File(receipts, round.getName()).toPath());
    int[] before = OfflineCareer.snapshot(context);
    assertEquals(512, before[1]);
    assertEquals(1, before[6]); assertEquals(0, before[7]); assertEquals(1, before[8]);
    assertEquals(1031119, before[9]);
    assertTrue(OfflineCareer.selectUnlock(context,22));
    assertFalse(OfflineCareer.selectUnlock(context,11));
    int[] after = OfflineCareer.snapshot(context);
    assertEquals(0, after[6]); assertEquals(1, after[7]); assertEquals(22, after[9]);
    assertEquals(1031119, after[10]);
    Files.copy(round.toPath(),new File(receipts, round.getName()).toPath());
    assertArrayEquals(after, OfflineCareer.snapshot(context));
    writeSnapshot(new File(out,"before.txt"), before);
    writeSnapshot(new File(out,"after.txt"), after);
  }
  private void writeSnapshot(File target, int[] values) throws Exception {
    StringBuilder text = new StringBuilder();
    for (int value : values) {
      if (text.length() > 0) text.append(' ');
      text.append(value);
    }
    write(target, text.append('\n').toString());
  }
}
