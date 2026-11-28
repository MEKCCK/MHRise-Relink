package io.github.iamwilmar.mhriseport;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.stream.Stream;

public final class ModFilesProfileRootsTest {
    private static void check(boolean ok, String message) {
        if (!ok) throw new AssertionError(message);
    }

    public static void main(String[] args) throws Exception {
        Path base = Files.createTempDirectory(new File(args[0]).toPath(), "profile-mod-roots-");
        try {
            File usData = base.resolve("us-data").toFile();
            File jpData = base.resolve("jp-data").toFile();
            File usMods = new File(usData, "mods");
            File jpMods = new File(jpData, "mods");
            Files.createDirectories(new File(usMods, "us-mod").toPath());
            Files.createDirectories(new File(jpMods, "jp-mod").toPath());

            check(ModFiles.selectProfileRoot(usData).equals(usMods), "US profile root");
            check(ModFiles.selectProfileRoot(jpData).equals(jpMods), "JP profile root is independent of US mods");
            ModFiles.setSharedRoot(ModFiles.selectProfileRoot(usData));
            check(ModFiles.list(usData).get(0).dir.equals(new File(usMods, "us-mod")), "US lists its own mods");
            ModFiles.setSharedRoot(ModFiles.selectProfileRoot(jpData));
            check(ModFiles.list(jpData).get(0).dir.equals(new File(jpMods, "jp-mod")), "JP lists its own mods");

            File privateData = base.resolve("private").toFile();
            Files.createDirectories(privateData.toPath());
            Files.write(new File(privateData, "mods_directory.txt").toPath(), jpMods.getAbsolutePath().getBytes("UTF-8"));
            ModFiles.restoreSharedRoot(privateData, usData);
            check(ModFiles.modsDir(jpData).equals(jpMods), "saved JP root survives activity recreation");
            System.out.println("ModFilesProfileRootsTest OK");
        } finally {
            try (Stream<Path> paths = Files.walk(base)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> {
                    try { Files.deleteIfExists(path); }
                    catch (IOException e) { throw new java.io.UncheckedIOException(e); }
                });
            }
        }
    }
}
