package io.github.sami16kazah.openbf2;

import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.util.Log;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.UUID;

/** [CHOSEN, not recovered] Offline PR history for this installation. BFHQ has its own store. */
final class PrCareer {
    private PrCareer() {}
    private static File inbox(Context c) { return c.getDir("pr-results", Context.MODE_PRIVATE); }
    static String sessionPrefix(Context c) { return new File(inbox(c), UUID.randomUUID().toString()).getPath(); }

    static final class Record {
        long rounds, wins, draws, kills, deaths, score, teamwork, seconds, maps, best, bestKills, bestTeam;
        final List<String> recent = new ArrayList<>();
        int added, rejected;
        private static String count(long n, String singular) {
            return n + " " + (n == 1 ? singular : singular + ("loss".equals(singular) ? "es" : "s"));
        }
        String headline() {
            return rounds == 0 ? "Your first completed round starts your PR record."
                    : count(rounds, "round") + "    ·    " + count(wins, "win") + "    ·    " + count(score, "point");
        }
        private static String medal(String title, String goal, long progress, long target) {
            return (progress >= target ? "★  " + title + "   ·   Earned"
                    : "☆  " + title + "   ·   " + Math.max(0, progress) + " / " + target)
                    + "\n     " + goal + "\n\n";
        }
        String details() {
            String ratio = deaths == 0 ? "—" : String.format(Locale.US, "%.2f", (double)kills / deaths);
            StringBuilder text = new StringBuilder("LOCAL CO-OP    /    PROJECT REALITY\n\n");
            text.append(headline()).append("\n").append(count(rounds - wins - draws, "loss")).append("    ·    ")
                .append(count(draws, "draw")).append("    ·    ").append(count(maps, "map")).append("\n")
                .append(count(kills, "kill")).append("    ·    ").append(count(deaths, "death")).append("    ·    ").append(ratio)
                .append(" K/D\n").append(teamwork).append(" teamwork    ·    Best round  ").append(best)
                .append("\nPlay time    ").append(seconds / 3600).append(" h  ").append(seconds / 60 % 60)
                .append(" min\n\nACHIEVEMENTS\n\n")
                .append(medal("First deployment", "Finish a co-op round", rounds, 1))
                .append(medal("Victory", "Win a round", wins, 1))
                .append(medal("Squad support", "Earn 5 teamwork points in one round", bestTeam, 5))
                .append(medal("Marksman", "Score 10 kills in one round", bestKills, 10))
                .append(medal("Field rotation", "Finish rounds on 3 different maps", maps, 3))
                .append(medal("Veteran", "Finish 25 rounds", rounds, 25));
            if (!recent.isEmpty()) text.append("RECENT ROUNDS\n\n");
            for (String line : recent) text.append(line).append("\n\n");
            if (rejected > 0) text.append(rejected).append(" invalid result files skipped.\n");
            return text.append("Only completed local PR rounds count. BF2 ranks, awards and unlocks stay separate.").toString();
        }
    }

    private static ContentValues decode(File receipt) throws IOException {
        if (receipt.length() > 512) return null;
        String text = new String(Files.readAllBytes(receipt.toPath()), StandardCharsets.US_ASCII);
        String[] p = text.trim().split("\t", -1);
        if (p.length != 11 || !"PR1".equals(p[0]) || !RealityData.mapFolder(p[2]) || !text.endsWith("\n")) return null;
        try {
            long ended = Long.parseLong(p[1]);
            int size = Integer.parseInt(p[3]), team = Integer.parseInt(p[4]), winner = Integer.parseInt(p[5]);
            int score = Integer.parseInt(p[6]), support = Integer.parseInt(p[7]);
            int kills = Integer.parseInt(p[8]), deaths = Integer.parseInt(p[9]), seconds = Integer.parseInt(p[10]);
            if (ended < 1 || size < 1 || size > 128 || team < 1 || team > 2 || winner < 0 || winner > 2
                    || kills < 0 || deaths < 0 || seconds < 1 || seconds > 86400) return null;
            ContentValues row = new ContentValues();
            row.put("id", receipt.getName());
            row.put("ended", ended);
            row.put("level", p[2]);
            row.put("layer", size);
            row.put("outcome", winner == 0 ? 0 : team == winner ? 1 : -1);
            row.put("score", score);
            row.put("support", support);
            row.put("kills", kills);
            row.put("deaths", deaths);
            row.put("seconds", seconds);
            return row;
        } catch (NumberFormatException e) { return null; }
    }

    static synchronized Record read(Context context) throws IOException {
        Record record = new Record();
        File dbFile = new File(context.getDir("reality", Context.MODE_PRIVATE), "local-rounds.sqlite");
        try (SQLiteDatabase db = SQLiteDatabase.openOrCreateDatabase(dbFile, null)) {
            db.execSQL("CREATE TABLE IF NOT EXISTS results (id TEXT PRIMARY KEY, ended INTEGER,"
                + "level TEXT COLLATE NOCASE, layer INTEGER, outcome INTEGER, score INTEGER,"
                + "support INTEGER, kills INTEGER, deaths INTEGER, seconds INTEGER)");
            File[] pending = inbox(context).listFiles((dir, name) -> name.matches("[a-f0-9-]{36}-[0-9]+\\.round"));
            if (pending != null && pending.length > 0) {
                List<File> applied = new ArrayList<>();
                db.beginTransaction();
                try {
                    for (File receipt : pending) {
                        ContentValues row = decode(receipt);
                        if (row == null) { record.rejected++; continue; }
                        if (db.insertWithOnConflict("results", null, row, SQLiteDatabase.CONFLICT_IGNORE) != -1)
                            record.added++;
                        applied.add(receipt);
                    }
                    db.setTransactionSuccessful();
                } finally { db.endTransaction(); }
                // File names double as primary keys if the process exits between commit and deletion.
                for (File file : applied)
                    if (!file.delete()) Log.w("ThorPR", "Saved PR result will be checked again on next launch");
            }
            try (Cursor c = db.rawQuery("SELECT COUNT(*), SUM(outcome=1), SUM(outcome=0), SUM(kills),"
                    + "SUM(deaths), SUM(score), SUM(support), SUM(seconds), COUNT(DISTINCT level),"
                    + "MAX(score), MAX(kills), MAX(support) FROM results", null)) {
                if (c.moveToFirst()) {
                    record.rounds = c.getLong(0); record.wins = c.getLong(1); record.draws = c.getLong(2);
                    record.kills = c.getLong(3); record.deaths = c.getLong(4); record.score = c.getLong(5);
                    record.teamwork = c.getLong(6); record.seconds = c.getLong(7); record.maps = c.getLong(8);
                    record.best = c.getLong(9); record.bestKills = c.getLong(10); record.bestTeam = c.getLong(11);
                }
            }
            try (Cursor c = db.rawQuery("SELECT level,layer,outcome,score,kills,deaths,support FROM results "
                    + "ORDER BY ended DESC, rowid DESC LIMIT 8", null)) {
                while (c.moveToNext()) {
                    String result = c.getInt(2) == 1 ? "Win" : c.getInt(2) == 0 ? "Draw" : "Loss";
                    record.recent.add(result + "    ·    " + c.getString(0).replace('_', ' ') + "    /    " + c.getInt(1)
                        + "\n" + c.getInt(3) + " pts    ·    " + c.getInt(4) + " kills    ·    " + c.getInt(5)
                        + " deaths    ·    " + c.getInt(6) + " teamwork");
                }
            }
        }
        return record;
    }
}
