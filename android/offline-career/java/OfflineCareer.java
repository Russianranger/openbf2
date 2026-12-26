package com.mackillergr.bf2;

import android.content.Context;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.util.AtomicFile;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Locale;
import java.util.UUID;

/** Local, device-wide soldier career. Only the app's offline listen server produces receipts. */
public final class OfflineCareer {
    private static final String MODULE = "bf2_offline_career.py";
    private static final String HEADER = "# OpenBF2 app-managed career module\n";
    private static final int[] POINTS = {0, 150, 500, 800, 2500, 5000, 8000, 20000, 50000};
    private static final String[] RANKS = {"Private", "Private First Class", "Lance Corporal",
        "Corporal", "Sergeant", "Staff Sergeant", "Gunnery Sergeant", "Master Sergeant",
        "Master Gunnery Sergeant"};

    private OfflineCareer() {}

    /** Restore stock script names during SAF import onto a case-sensitive filesystem. */
    public static String importName(File gameRoot, File directory, String source) {
        String prefix = gameRoot.getAbsolutePath() + File.separator;
        String parent = directory.getAbsolutePath();
        if (!parent.startsWith(prefix)) return source;
        String path = parent.substring(prefix.length()).toLowerCase(Locale.ROOT);
        String options;
        switch (path) {
            case "mods/bf2": options = "python"; break;
            case "python": options = "bf2"; break;
            case "python/bf2":
                options = "__init__.py Timer.py TriggerManager.py ObjectManager.py PlayerManager.py GameLogic.py stats";
                break;
            case "python/bf2/stats":
                options = "__init__.py stats.py endofround.py unlocks.py rank.py constants.py"
                        + " fragalyzer_log.py medals.py snapshot.py";
                break;
            case "mods/bf2/python": options = "game"; break;
            case "mods/bf2/python/game": options = "__init__.py scoringCommon.py gamemodes"; break;
            case "mods/bf2/python/game/gamemodes": options = "__init__.py gpm_coop.py gpm_cq.py"; break;
            default: options = ""; break;
        }
        for (String spelling : options.split(" "))
            if (spelling.equalsIgnoreCase(source)) return spelling;
        // The native Unix filesystem folds its BF2 asset paths. The embedded interpreter
        // resolves module filenames itself and must retain case, including custom modules.
        if ((path.equals("mods/bf2") || path.startsWith("mods/bf2/"))
                && !path.equals("mods/bf2/python") && !path.startsWith("mods/bf2/python/"))
            return source.toLowerCase(Locale.ROOT);
        return source;
    }

    private static File home(Context context) {
        return new File(context.getFilesDir(), "offline-career");
    }

    private static void ensureDirectory(File directory) throws IOException {
        if (!directory.isDirectory() && !directory.mkdirs() && !directory.isDirectory())
            throw new IOException("Could not create " + directory.getName());
    }

    private static void replace(File file, byte[] prefix, InputStream remainder) throws IOException {
        AtomicFile target = new AtomicFile(file);
        FileOutputStream output = target.startWrite();
        try {
            output.write(prefix);
            if (remainder != null) {
                byte[] buffer = new byte[8192];
                for (int n; (n = remainder.read(buffer)) != -1;) output.write(buffer, 0, n);
            }
            target.finishWrite(output);
        } catch (IOException | RuntimeException ex) {
            target.failWrite(output);
            throw ex;
        }
    }

    /** Run before starting offline co-op. The server config selects sv.adminScript bf2_offline_career. */
    public static synchronized void prepare(Context context, File modDir) throws IOException {
        File external = context.getExternalFilesDir(null);
        if (external == null) throw new IOException("The imported game folder is unavailable");
        File base = new File(external.getCanonicalFile(), "Game Files");
        File expected = new File(base, "mods/bf2");
        if (!expected.equals(modDir.getCanonicalFile()))
            throw new IOException("Import Battlefield 2 into the app to enable its offline career");
        File module = new File(new File(base, "admin"), MODULE);
        if (!module.equals(module.getCanonicalFile()))
            throw new IOException("Unexpected career module location");
        ensureDirectory(module.getParentFile());
        if (module.exists()) {
            try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                    new FileInputStream(module), StandardCharsets.UTF_8))) {
                if (!HEADER.trim().equals(reader.readLine()))
                    throw new IOException("A different admin script already uses " + MODULE);
            }
        }
        File store = home(context).getCanonicalFile();
        ensureDirectory(new File(store, "receipts"));
        // Android data directories contain package names, but still quote them as Python literals.
        String path = store.getPath().replace("\\", "\\\\").replace("'", "\\'");
        String prefix = HEADER + "CAREER_HOME = '" + path + "'\n";
        try (InputStream script = context.getAssets().open(MODULE)) {
            replace(module, prefix.getBytes(StandardCharsets.UTF_8), script);
        }
        replace(new File(store, "active"), UUID.randomUUID().toString()
                .getBytes(StandardCharsets.US_ASCII), null);
    }

    /** Retire the offline launch before entering an unrelated menu or LAN session. */
    public static synchronized void disarm(Context context) throws IOException {
        File active = new File(home(context), "active");
        if (active.exists() && !active.delete()) throw new IOException("Could not close offline career");
    }

    private static String readSession(File file) throws IOException {
        if (!file.isFile()) return "";
        if (file.length() > 80) throw new IOException("Invalid career session file");
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                new FileInputStream(file), StandardCharsets.US_ASCII))) {
            String line = reader.readLine();
            return line == null ? "" : line;
        }
    }

    // [CHOSEN, not recovered] The original local score ladder remains intact. First unlock
    // credit at Lance Corporal, then one per promotion. Only the seven stock kit guns are sold.
    private static final int[] RANK_IDS = {0, 1, 2, 3, 4, 5, 6, 7, 9};
    private static final int[] UNLOCK_IDS = {11, 22, 33, 44, 55, 66, 77};
    private static final int[] BADGES = {1031120, 1031119, 1031105, 1031113, 1031115, 1031121, 1031109,
        1031619, 1031406, 1032415};

    private static boolean contains(int[] values, int target) {
        for (int value : values) if (value == target) return true;
        return false;
    }

    private static int rank(long score) {
        int rank = 0;
        while (rank + 1 < POINTS.length && score >= POINTS[rank + 1]) rank++;
        return rank;
    }

    private static long scalar(SQLiteDatabase db, String sql) {
        try (Cursor c = db.rawQuery(sql, null)) {
            c.moveToFirst();
            return c.getLong(0);
        }
    }

    private static int earned(long score) {
        return Math.max(0, rank(score) - 1);
    }

    private static SQLiteDatabase openLedger(File store) throws IOException {
        ensureDirectory(store);
        SQLiteDatabase db = SQLiteDatabase.openOrCreateDatabase(new File(store, "career.db"), null);
        try {
            if (db.getVersion() != 3) {
                db.beginTransaction();
                try {
                    if (db.getVersion() > 3) throw new IOException("Career database needs a newer app");
                    if (db.getVersion() < 2) {
                        db.execSQL("CREATE TABLE IF NOT EXISTS rounds (id TEXT PRIMARY KEY, score INTEGER NOT NULL,"
                                + " kills INTEGER NOT NULL, deaths INTEGER NOT NULL)");
                        db.execSQL("CREATE TABLE awards (id INTEGER NOT NULL, level INTEGER NOT NULL,"
                                + " earned INTEGER NOT NULL, round_id TEXT NOT NULL, PRIMARY KEY(id,level))");
                        db.execSQL("CREATE TABLE unlocks (id INTEGER PRIMARY KEY)");
                        db.execSQL("CREATE TABLE progression (id INTEGER PRIMARY KEY, credits_earned INTEGER NOT NULL)");
                        long score = scalar(db, "SELECT COALESCE(SUM(score),0) FROM rounds");
                        db.execSQL("INSERT INTO progression VALUES (1,?)", new Object[]{earned(score)});
                        db.setVersion(2);
                    }
                    // Recheck after taking the writer lock. Launcher and game can both open it.
                    if (db.getVersion() < 3) {
                        db.execSQL("CREATE TABLE weapon_rounds (round_id TEXT NOT NULL, name TEXT NOT NULL,"
                                + " category INTEGER NOT NULL, kills INTEGER NOT NULL, deaths INTEGER NOT NULL,"
                                + " held_ms INTEGER NOT NULL, PRIMARY KEY(round_id,name))");
                        db.setVersion(3);
                    }
                    db.setTransactionSuccessful();
                } finally { db.endTransaction(); }
            }
            return db;
        } catch (RuntimeException | IOException ex) {
            db.close();
            throw ex;
        }
    }

    private static final class WeaponRow {
        final String name;
        final int category, kills, deaths, millis;

        WeaponRow(String[] fields) throws IOException {
            if (fields.length != 6 || !fields[2].matches("[a-z0-9_.-]{1,64}"))
                throw new IOException("Invalid weapon name");
            name = fields[2];
            category = Integer.parseInt(fields[1]);
            kills = Integer.parseInt(fields[3]);
            deaths = Integer.parseInt(fields[4]);
            millis = Integer.parseInt(fields[5]);
            if (category < 0 || category >= 19 || kills < 0 || deaths < 0 || millis < 0)
                throw new IOException("Invalid weapon totals");
        }
    }

    private static void importReceipt(SQLiteDatabase db, File receipt) throws IOException {
        if (receipt.length() > 16384) throw new IOException("Oversized offline round receipt");
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                new FileInputStream(receipt), StandardCharsets.US_ASCII))) {
            String line = reader.readLine();
            String[] fields = line == null ? new String[0] : line.split(" ", -1);
            boolean detailed = fields.length == 4 && "3".equals(fields[0]);
            if (!detailed && (fields.length != 4 || !("1".equals(fields[0]) || "2".equals(fields[0]))))
                throw new IOException("Unrecognized offline round receipt");
            boolean hasAwards = detailed || "2".equals(fields[0]);
            int score = Integer.parseInt(fields[1]);
            int kills = Integer.parseInt(fields[2]);
            int deaths = Integer.parseInt(fields[3]);
            if (kills < 0 || deaths < 0) throw new IOException("Invalid offline combat totals");
            ArrayList<int[]> awards = new ArrayList<>();
            java.util.Map<String, WeaponRow> weapons = new java.util.HashMap<>();
            while ((line = reader.readLine()) != null) {
                fields = line.split(" ", -1);
                if (detailed && "W".equals(fields[0])) {
                    WeaponRow row = new WeaponRow(fields);
                    if (weapons.size() >= 128 || weapons.put(row.name, row) != null)
                        throw new IOException("Duplicate or excessive weapon rows");
                    continue;
                }
                if (!hasAwards || awards.size() >= BADGES.length || fields.length != 4 || !"A".equals(fields[0]))
                    throw new IOException("Unexpected award entry");
                int id = Integer.parseInt(fields[1]), level = Integer.parseInt(fields[2]);
                int when = Integer.parseInt(fields[3]);
                if (!contains(BADGES, id) || level != 1 || when <= 0)
                    throw new IOException("Invalid earned award");
                awards.add(new int[]{id, level, when});
            }
            db.beginTransaction();
            try {
                String round = receipt.getName();
                try (Cursor existing = db.rawQuery("SELECT 1 FROM rounds WHERE id=?", new String[]{round})) {
                    if (!existing.moveToFirst()) {
                        db.execSQL("INSERT INTO rounds VALUES (?,?,?,?)", new Object[]{round, score, kills, deaths});
                        for (int[] award : awards)
                            db.execSQL("INSERT OR IGNORE INTO awards VALUES (?,?,?,?)",
                                    new Object[]{award[0], award[1], award[2], round});
                        for (WeaponRow row : weapons.values())
                            db.execSQL("INSERT INTO weapon_rounds VALUES (?,?,?,?,?,?)",
                                    new Object[]{round, row.name, row.category, row.kills, row.deaths, row.millis});
                        long total = scalar(db, "SELECT SUM(score) FROM rounds");
                        db.execSQL("UPDATE progression SET credits_earned=MAX(credits_earned,?) WHERE id=1",
                                new Object[]{earned(total)});
                    }
                }
                db.setTransactionSuccessful();
            } finally { db.endTransaction(); }
        }
    }

    private static boolean importPending(SQLiteDatabase db, File store) {
        File[] pending = new File(store, "receipts").listFiles((dir, name) -> name.matches("[0-9a-f]{32}\\.round"));
        boolean valid = true;
        if (pending != null) for (File file : pending) {
            try {
                importReceipt(db, file);
                file.delete(); // A replay after commit is harmless.
            } catch (FileNotFoundException ex) {
                if (file.exists()) valid = false; // The other app process may have finished importing it.
            } catch (IOException | NumberFormatException ex) {
                valid = false;
            }
        }
        return valid;
    }

    private static int credits(SQLiteDatabase db) {
        return (int)scalar(db, "SELECT credits_earned - (SELECT COUNT(*) FROM unlocks) FROM progression WHERE id=1");
    }

    private static final class Totals {
        final long score, kills, deaths, rounds;
        final int rank;
        Totals(SQLiteDatabase db) {
            try (Cursor c = db.rawQuery("SELECT COALESCE(SUM(score),0),COALESCE(SUM(kills),0),"
                    + "COALESCE(SUM(deaths),0),COUNT(*) FROM rounds", null)) {
                c.moveToFirst();
                score = c.getLong(0); kills = c.getLong(1); deaths = c.getLong(2); rounds = c.getLong(3);
                rank = rank(score);
            }
        }
    }

    private static int nativeInt(long value) {
        return (int)Math.max(Integer.MIN_VALUE, Math.min(Integer.MAX_VALUE, value));
    }

    // The installed Python mod uses raw weapon IDs. The in-game movie has
    // 13 columns, with the knife in slot 9 and a shared explosives slot.
    // Keep raw IDs for individual weapon history, merge before rounding time.
    private static final String WEAPON_STATS =
            "SELECT CASE category WHEN 10 THEN 9 WHEN 14 THEN 10 WHEN 13 THEN 12"
            + " WHEN 11 THEN 11 WHEN 12 THEN 11 WHEN 15 THEN 11 ELSE category END AS slot,"
            + " SUM(kills),SUM(deaths),SUM(held_ms)/1000 FROM weapon_rounds"
            + " WHERE category BETWEEN 0 AND 8 OR category BETWEEN 10 AND 15"
            + " GROUP BY slot ORDER BY slot";

    /** Snapshot v2 extends v1 with a count and (BFHQ slot, kills, deaths, seconds) rows. */
    static synchronized int[] snapshot(Context context) {
        File store = home(context);
        try (SQLiteDatabase db = openLedger(store)) {
            importPending(db, store);
            db.beginTransactionNonExclusive();
            try (Cursor guns = db.rawQuery("SELECT id FROM unlocks ORDER BY id", null);
                 Cursor badges = db.rawQuery("SELECT id,level,earned FROM awards ORDER BY id,level", null);
                 Cursor stats = db.rawQuery(WEAPON_STATS, null)) {
                Totals t = new Totals(db);
                int[] result = new int[10 + guns.getCount() + 3 * badges.getCount() + 4 * stats.getCount()];
                result[0] = 2; result[1] = nativeInt(t.score); result[2] = nativeInt(t.kills);
                result[3] = nativeInt(t.deaths); result[4] = nativeInt(t.rounds);
                result[5] = RANK_IDS[t.rank]; result[6] = credits(db);
                result[7] = guns.getCount(); result[8] = badges.getCount();
                int i = 9;
                while (guns.moveToNext()) result[i++] = guns.getInt(0);
                while (badges.moveToNext()) for (int col = 0; col < 3; ++col) result[i++] = badges.getInt(col);
                result[i++] = stats.getCount();
                while (stats.moveToNext())
                    for (int col = 0; col < 4; ++col) result[i++] = nativeInt(stats.getLong(col));
                db.setTransactionSuccessful();
                return result;
            } finally { db.endTransaction(); }
        } catch (IOException | RuntimeException ex) {
            android.util.Log.e("BF2Career", "Could not read offline soldier", ex);
            return null;
        }
    }

    static synchronized boolean selectUnlock(Context context, int id) {
        if (!contains(UNLOCK_IDS, id)) return false;
        File store = home(context);
        try (SQLiteDatabase db = openLedger(store)) {
            importPending(db, store);
            db.beginTransaction();
            try {
                try (Cursor c = db.rawQuery("SELECT 1 FROM unlocks WHERE id=?", new String[]{Integer.toString(id)})) {
                    if (c.moveToFirst()) return true; // Retry of a successful purchase.
                }
                if (credits(db) <= 0) return false;
                db.execSQL("INSERT INTO unlocks VALUES (?)", new Object[]{id});
                db.setTransactionSuccessful();
                return true;
            } finally { db.endTransaction(); }
        } catch (IOException | RuntimeException ex) {
            android.util.Log.e("BF2Career", "Could not select offline weapon", ex);
            return false;
        }
    }

    private static String countLabel(long value, String singular) {
        return value + " " + singular + (value == 1 ? "" : "s");
    }

    private static String weaponSummary(SQLiteDatabase db) {
        StringBuilder text = new StringBuilder();
        try (Cursor rows = db.rawQuery("SELECT name,SUM(kills),SUM(deaths),SUM(held_ms)/1000"
                + " FROM weapon_rounds GROUP BY name ORDER BY SUM(kills) DESC,SUM(held_ms) DESC,name", null)) {
            while (rows.moveToNext()) {
                if (text.length() == 0) text.append("\n\nWEAPONS  /  KILLS · DEATHS · TIME HELD");
                long seconds = rows.getLong(3);
                text.append(String.format(Locale.US, "\n%s   %d · %d · %d:%02d:%02d",
                        rows.getString(0).replace('_', ' ').toUpperCase(Locale.ROOT),
                        rows.getLong(1), rows.getLong(2), seconds / 3600, seconds / 60 % 60, seconds % 60));
            }
        }
        return text.toString();
    }

    /** Launcher and BFHQ both import completed rounds. Neither requires visiting the other. */
    public static synchronized String summary(Context context) {
        File store = home(context);
        try (SQLiteDatabase db = openLedger(store)) {
            boolean valid = importPending(db, store);
            Totals t = new Totals(db);
            String next = t.rank + 1 < POINTS.length ? "\nNext: " + RANKS[t.rank + 1]
                    + " at " + POINTS[t.rank + 1] + " points" : "";
            String registration = "";
            String active = readSession(new File(store, "active"));
            if (!active.isEmpty()) {
                registration = active.equals(readSession(new File(store, "registered")))
                        ? "\nThe offline server loaded career scoring for the last launch."
                        : "\nWaiting for the offline server to load career scoring.";
            }
            long badges = scalar(db, "SELECT COUNT(*) FROM awards");
            int available = credits(db);
            long weapons = scalar(db, "SELECT COUNT(*) FROM unlocks");
            return RANKS[t.rank] + " · " + countLabel(t.score, "career point") + "\n"
                    + countLabel(t.rounds, "completed round") + " · " + countLabel(t.kills, "kill")
                    + " · " + countLabel(t.deaths, "death") + next + "\n" + countLabel(badges, "badge")
                    + " · " + countLabel(available, "unlock credit") + " · " + countLabel(weapons, "weapon") + " unlocked"
                    + registration + (valid ? "" : "\nA round receipt could not be read.") + weaponSummary(db);
        } catch (IOException | RuntimeException ex) {
            return "Offline career unavailable: " + ex.getMessage();
        }
    }
}
