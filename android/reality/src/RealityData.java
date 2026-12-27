package io.github.sami16kazah.openbf2;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** [CHOSEN, not recovered] Only imported, complete Project Reality co-op layers may be hosted. */
final class RealityData {
    static final int MAX_MAPS = 16;
    static final int[] LIMITS = {0, 10, 15, 20, 30, 45, 60, 90};
    interface Progress { void report(String text); }
    private RealityData() {}

    static void checkName(String name) {
        if (name == null || name.isEmpty() || name.equals(".") || name.equals("..")
                || name.indexOf('/') >= 0 || name.indexOf('\\') >= 0
                || name.indexOf('\0') >= 0 || name.indexOf('\r') >= 0 || name.indexOf('\n') >= 0)
            throw new IllegalArgumentException("Invalid import file name");
    }

    static boolean safe(String path) {
        try {
            for (String name : path.split("/", -1)) checkName(name);
            return true;
        } catch (IllegalArgumentException badName) { return false; }
    }

    static String destination(String path) {
        return PrImport.FOLDER + "/" + (path.equalsIgnoreCase("mod.desc") ? "mod.desc" : path);
    }

    static boolean mapFolder(String folder) {
        return folder.matches("[A-Za-z0-9_][A-Za-z0-9_.-]{0,127}");
    }

    private static File child(File folder, String name) {
        File file = new File(folder, name);
        if (file.exists()) return file;
        File[] entries = folder.listFiles();
        if (entries != null) for (File entry : entries)
            if (name.equalsIgnoreCase(entry.getName())) return entry;
        return file;
    }

    private static File aiScript(File game) {
        return child(child(new File(game, PrImport.FOLDER), "AI"), "AIDefault.ai");
    }

    static String issue(File game) {
        if (!PrImport.installed(game)) return "Import Project Reality 1.9 to begin.";
        File data = child(new File(game, PrImport.FOLDER), "openbf2");
        if (!child(data, "pylib-2.7.12.zip").isFile() || !child(data, "python").isDirectory())
            return "Missing Python files. Import the folder containing mods, python and pylib-2.7.12.zip.";
        if (!aiScript(game).isFile()) return "Missing PR AI defaults. Import a complete installation.";
        return "";
    }

    static List<PrMatch.Map> maps(File game) {
        List<PrMatch.Map> maps = new ArrayList<>();
        if (!issue(game).isEmpty()) return maps;
        for (PrMatch.Map map : PrMatch.maps(game)) {
            map.layers.removeIf(layer -> !layer.bots() || layer.size > 128);
            if (!map.layers.isEmpty()) maps.add(map);
        }
        return maps;
    }

    /** Validate again in the new SDL process. Never follow an address from an older match file. */
    static PrMatch checked(File game) throws IOException {
        PrMatch match = PrMatch.load(game);
        if (!match.address.isEmpty() || match.maps.isEmpty() || match.maps.size() > MAX_MAPS)
            throw new IOException("Select 1–16 local PR maps.");
        if (match.rounds < 1 || match.rounds > 5 || java.util.Arrays.binarySearch(LIMITS, match.minutes) < 0)
            throw new IOException("Invalid round settings.");
        List<PrMatch.Map> available = maps(game);
        for (PrMatch.Entry entry : match.maps) {
            PrMatch.Map map = PrMatch.map(available, entry.map);
            if (map == null || !mapFolder(entry.map) || !entry.mode.equals(PrMatch.COOP)
                    || map.layer(entry.mode, entry.size) == null)
                throw new IOException("An unavailable map or layer is in the rotation.");
        }
        return match;
    }

    static String schedule(List<PrMatch.Entry> entries) {
        StringBuilder result = new StringBuilder();
        for (PrMatch.Entry entry : entries)
            result.append(entry.map).append('/').append(entry.size).append('\n');
        return result.toString();
    }

    static List<PrMatch.Entry> restore(String saved, List<PrMatch.Map> maps) {
        List<PrMatch.Entry> entries = new ArrayList<>();
        for (String line : saved.split("\n")) {
            if (entries.size() >= MAX_MAPS) break;
            int index = line.indexOf('/');
            if (index < 1) continue;
            PrMatch.Map map = PrMatch.map(maps, line.substring(0, index));
            if (map == null) continue;
            try {
                int size = Integer.parseInt(line.substring(index + 1));
                if (map.layer(PrMatch.COOP, size) != null)
                    entries.add(new PrMatch.Entry(map.folder, PrMatch.COOP, size));
            } catch (NumberFormatException ignored) { /* skip stale selections */ }
        }
        return entries;
    }

    // Apply the override only inside our copy. Keep other PR script commands and line endings intact.
    static void bots(File game, int count, int skill) throws IOException {
        if (count < 1 || count >= PrMatch.MOST_PLAYERS || skill < 10 || skill > 100)
            throw new IllegalArgumentException("Choose 1–63 bots and skill between 10 and 100%.");
        File ai = aiScript(game);
        if (!ai.isFile() || ai.length() > (1 << 20)) throw new IOException("Invalid PR AI defaults.");
        String script = new String(Files.readAllBytes(ai.toPath()), StandardCharsets.ISO_8859_1);
        String begin = "rem [Thor PR bots]", end = "rem [/Thor PR bots]";
        String nl = script.contains("\r\n") ? "\r\n" : "\n";
        int old = script.indexOf(begin);
        if (old >= 0) {
            int after = script.indexOf(end, old);
            if (after < 0) throw new IOException("Incomplete bot settings in the imported AI script.");
            after += end.length();
            if (script.startsWith(nl, after)) after += nl.length();
            script = script.substring(0, old) + script.substring(after);
        }
        String block = begin + nl + "aiSettings.overrideMenuSettings 1" + nl
                + "aiSettings.setMaxNBots " + count + nl + "aiSettings.maxBotsIncludeHumans 0" + nl
                + "aiSettings.setBotSkill " + String.format(Locale.ROOT, "%.2f", skill / 100f) + nl + end + nl;
        java.util.regex.Matcher names = java.util.regex.Pattern.compile("(?im)^[ \\t]*run[ \\t]+BotNames\\.ai").matcher(script);
        int at = names.find() ? names.start() : script.length();
        if (at > 0 && script.charAt(at - 1) != '\n') block = nl + block;
        File tmp = new File(ai.getParentFile(), ai.getName() + ".thor.tmp");
        Files.write(tmp.toPath(), (script.substring(0, at) + block + script.substring(at)).getBytes(StandardCharsets.ISO_8859_1));
        Files.move(tmp.toPath(), ai.toPath(), StandardCopyOption.REPLACE_EXISTING);
    }
}
