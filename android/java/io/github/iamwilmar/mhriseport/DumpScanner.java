package io.github.iamwilmar.mhriseport;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

// Reads already-extracted user files only. The selected profile is identified by the ExeFS main build ID and NPDM title ID.
final class DumpScanner {

    static final class Problem {
        private final String english, chinese;

        Problem(String english, String chinese) {
            this.english = english;
            this.chinese = chinese;
        }

        String text(boolean useChinese) {
            return useChinese ? chinese : english;
        }
    }

    static final class Result {
        Game.Profile profile;
        String exefs, romfs;
        final TreeMap<Integer, String> dlc = new TreeMap<>();
        Problem exefsProblem, romfsProblem;
        int unknownDlc;

        boolean ready() {
            return profile != null && exefs != null && romfs != null;
        }
    }

    private static final Pattern TITLE_ID = Pattern.compile("(?i)(?<![0-9a-f])(01[0-9a-f]{14})(?![0-9a-f])");
    private static final int MAX_DEPTH = 8, MAX_DIRS = 50000;

    private static final class ExefsCandidate {
        final File directory;
        final Game.Profile profile;
        ExefsCandidate(File directory, Game.Profile profile) { this.directory = directory; this.profile = profile; }
    }

    private static final class RomfsCandidate {
        final File directory;
        final Set<String> names;
        RomfsCandidate(File directory, Set<String> names) { this.directory = directory; this.names = names; }
    }

    private static final class DlcCandidate {
        final File directory;
        final long titleId;
        DlcCandidate(File directory, long titleId) { this.directory = directory; this.titleId = titleId; }
    }

    private final Result result = new Result();
    private final List<ExefsCandidate> exefsCandidates = new ArrayList<>();
    private final List<RomfsCandidate> romfsCandidates = new ArrayList<>();
    private final List<DlcCandidate> dlcCandidates = new ArrayList<>();
    private int visited;

    static Result scan(File root) {
        return scan(root, Game.US_1601);
    }

    static Result scan(File root, Game.Profile preferred) {
        DumpScanner scanner = new DumpScanner();
        scanner.visit(root, 0, -1);
        scanner.finish(preferred);
        return scanner.result;
    }

    private void visit(File dir, int depth, long tid) {
        if (dir == null || depth > MAX_DEPTH || ++visited > MAX_DIRS) return;
        String[] names = dir.list();
        if (names == null) return;
        Matcher m = TITLE_ID.matcher(dir.getName());
        if (m.find()) tid = Long.parseLong(m.group(1), 16);
        Set<String> set = new HashSet<>(Arrays.asList(names));
        if (set.contains("main") && set.contains("main.npdm")) checkExefs(dir);
        if (has(dir, set, "re_chunk_000.pak")) {
            romfsCandidates.add(new RomfsCandidate(dir, set));
            return;
        }
        if (has(dir, set, "re_dlc_000.pak")) {
            dlcCandidates.add(new DlcCandidate(dir, tid));
            return;
        }
        Arrays.sort(names);
        for (String name : names) {
            File sub = new File(dir, name);
            if (!name.startsWith(".") && sub.isDirectory()) visit(sub, depth + 1, tid);
        }
    }

    private void checkExefs(File dir) {
        byte[] npdm = read(new File(dir, "main.npdm"), 1 << 16);
        byte[] nso = read(new File(dir, "main"), 0x60);
        if (npdm == null || nso == null || npdm.length < 0x80 || nso.length < 0x60) return;
        if (!magic(npdm, 0, "META") || !magic(nso, 0, "NSO0")) {
            if (result.exefsProblem == null)
                result.exefsProblem = new Problem("The ExeFS in \"" + dir.getName() + "\" is encrypted or not an extracted ExeFS.",
                        "“" + dir.getName() + "”中的 ExeFS 仍加密或格式不正确。请选择已提取的 ExeFS。");
            return;
        }
        long aci = le(npdm, 0x70, 4);
        if (aci > Integer.MAX_VALUE || aci + 0x18 > npdm.length || !magic(npdm, (int) aci, "ACI0")) return;
        long appId = le(npdm, (int) aci + 0x10, 8);
        String buildId = buildId(nso);
        Game.Profile byBuild = Game.byBuildId(buildId);
        if (byBuild != null && byBuild.appId == appId) {
            exefsCandidates.add(new ExefsCandidate(dir, byBuild));
        } else if (result.exefsProblem == null) {
            Game.Profile byTitle = Game.byAppId(appId);
            if (byBuild != null) {
                result.exefsProblem = new Problem("The " + byBuild.englishName + " build ID does not match its NPDM title ID.",
                        byBuild.chineseName + "的 Build ID 与 NPDM 标题 ID 不匹配。");
            } else if (byTitle != null) {
                result.exefsProblem = new Problem("Unsupported " + byTitle.englishName + " build ID. Expected " + byTitle.version + ".",
                        byTitle.chineseName + "的 Build ID 不受支持；需要版本 " + byTitle.version + "。");
            } else {
                result.exefsProblem = new Problem("The ExeFS in \"" + dir.getName() + "\" belongs to an unsupported game.",
                        "“" + dir.getName() + "”中的 ExeFS 不属于受支持的游戏版本。");
            }
        }
    }

    private void finish(Game.Profile preferred) {
        ExefsCandidate selected = null;
        if (preferred != null) {
            for (ExefsCandidate candidate : exefsCandidates) {
                if (candidate.profile == preferred) { selected = candidate; break; }
            }
        }
        if (selected == null && !exefsCandidates.isEmpty()) selected = exefsCandidates.get(0);
        if (selected == null) return;

        result.profile = selected.profile;
        result.exefs = selected.directory.getPath();
        result.exefsProblem = null;
        for (RomfsCandidate candidate : romfsCandidates) {
            if (has(candidate.directory, candidate.names, result.profile.updateMarker)) {
                result.romfs = candidate.directory.getPath();
                result.romfsProblem = null;
                break;
            }
        }
        if (result.romfs == null && !romfsCandidates.isEmpty()) {
            result.romfsProblem = new Problem("The RomFS is missing update " + result.profile.version + ". Apply the update and extract it again.",
                    "RomFS 缺少 " + result.profile.version + " 更新。请应用更新后重新提取。");
        }
        for (DlcCandidate candidate : dlcCandidates) addDlc(candidate.directory, candidate.titleId, result.profile);
    }

    private static boolean has(File dir, Set<String> names, String marker) {
        if (marker == null) return false;
        int slash = marker.indexOf('/');
        if (slash < 0) return names.contains(marker);
        return names.contains(marker.substring(0, slash)) && new File(dir, marker).isFile();
    }

    private void addDlc(File dir, long tid, Game.Profile profile) {
        if (tid >= 0 && belongsToOtherProfile(tid, profile)) return;
        long index = tid >= 0 ? tid - profile.appId - 0x1000 : -1;
        File parent = dir.getParentFile();
        if ((index <= 0 || index >= 4096) && parent != null && parent.getName().equals("aoc")) {
            try {
                index = Integer.parseInt(dir.getName());
            } catch (NumberFormatException e) {
                index = -1;
            }
        }
        if (index > 0 && index < 4096) result.dlc.putIfAbsent((int) index, dir.getPath());
        else result.unknownDlc++;
    }


    private static boolean belongsToOtherProfile(long titleId, Game.Profile profile) {
        for (Game.Profile other : Game.PROFILES) {
            if (other == profile) continue;
            long index = titleId - other.appId - 0x1000;
            if (index > 0 && index < 4096) return true;
        }
        return false;
    }

    static void writePaths(File data, Result r) throws IOException {
        if (r == null || !r.ready()) throw new IOException("game profile is not ready");
        File tmp = new File(data, "rutas.txt.tmp");
        try (FileWriter w = new FileWriter(tmp)) {
            w.write("# Written by the app's start screen: where each part of the game files is.\n");
            w.write("profile=" + r.profile.id + "\n");
            w.write("exefs=" + r.exefs + "\n");
            w.write("romfs=" + r.romfs + "\n");
            for (Map.Entry<Integer, String> e : r.dlc.entrySet()) w.write("aoc " + e.getKey() + "=" + e.getValue() + "\n");
        }
        if (!tmp.renameTo(new File(data, "rutas.txt"))) throw new IOException("cannot write rutas.txt in " + data);
    }

    static Result load(File data) {
        Result r = new Result();
        String profileId = null;
        try (BufferedReader in = new BufferedReader(new FileReader(new File(data, "rutas.txt")))) {
            for (String line; (line = in.readLine()) != null; ) {
                int eq = line.indexOf('=');
                if (line.startsWith("#") || eq < 0) continue;
                String key = line.substring(0, eq), value = line.substring(eq + 1);
                if (key.equals("profile")) profileId = value;
                else if (key.equals("exefs")) r.exefs = value;
                else if (key.equals("romfs")) r.romfs = value;
                else if (key.startsWith("aoc ")) r.dlc.put(Integer.parseInt(key.substring(4)), value);
            }
        } catch (IOException | NumberFormatException e) {
            return null;
        }
        ExefsIdentity identity = identity(r.exefs);
        if (identity == null) return null;
        r.profile = Game.identify(identity.appId, identity.buildId);
        if (r.profile == null || (profileId != null && !profileId.equals(r.profile.id))) return null;
        String[] names = r.romfs == null ? null : new File(r.romfs).list();
        if (r.exefs == null || r.romfs == null || !new File(r.exefs, "main").isFile() || names == null
                || !has(new File(r.romfs), new HashSet<>(Arrays.asList(names)), r.profile.updateMarker)) return null;
        return r;
    }

    private static final class ExefsIdentity {
        final long appId;
        final String buildId;
        ExefsIdentity(long appId, String buildId) { this.appId = appId; this.buildId = buildId; }
    }

    private static ExefsIdentity identity(String directory) {
        if (directory == null) return null;
        byte[] npdm = read(new File(directory, "main.npdm"), 1 << 16);
        byte[] nso = read(new File(directory, "main"), 0x60);
        if (npdm == null || nso == null || npdm.length < 0x80 || nso.length < 0x60
                || !magic(npdm, 0, "META") || !magic(nso, 0, "NSO0")) return null;
        long aci = le(npdm, 0x70, 4);
        if (aci > Integer.MAX_VALUE || aci + 0x18 > npdm.length || !magic(npdm, (int) aci, "ACI0")) return null;
        return new ExefsIdentity(le(npdm, (int) aci + 0x10, 8), buildId(nso));
    }

    private static String buildId(byte[] nso) {
        StringBuilder build = new StringBuilder(40);
        for (int k = 0x40; k < 0x60; k++) build.append(String.format("%02x", nso[k] & 0xff));
        return build.toString();
    }

    private static byte[] read(File file, int max) {
        try (InputStream in = new FileInputStream(file)) {
            byte[] buf = new byte[max];
            int n = 0;
            for (int k; n < max && (k = in.read(buf, n, max - n)) > 0; ) n += k;
            return Arrays.copyOf(buf, n);
        } catch (IOException e) {
            return null;
        }
    }

    private static boolean magic(byte[] b, int at, String m) {
        if (at < 0 || at + 4 > b.length) return false;
        for (int k = 0; k < 4; k++) if (b[at + k] != m.charAt(k)) return false;
        return true;
    }

    private static long le(byte[] b, int at, int size) {
        long v = 0;
        for (int k = size - 1; k >= 0; k--) v = (v << 8) | (b[at + k] & 0xff);
        return v;
    }

    public static void main(String[] args) {
        Result r = scan(new File(args[0]));
        System.out.println("profile: " + (r.profile == null ? null : r.profile.id));
        System.out.println("exefs: " + r.exefs + (r.exefsProblem != null ? " — " + r.exefsProblem.text(false) : ""));
        System.out.println("romfs: " + r.romfs + (r.romfsProblem != null ? " — " + r.romfsProblem.text(false) : ""));
        System.out.println("dlc: " + r.dlc.size() + (r.dlc.isEmpty() ? "" : " (" + r.dlc.firstKey() + ".." + r.dlc.lastKey() + ")")
                + ", unknown: " + r.unknownDlc + ", ready: " + r.ready());
    }
}
