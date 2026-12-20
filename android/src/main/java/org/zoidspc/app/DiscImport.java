package org.zoidspc.app;

import android.content.Context;
import android.net.Uri;
import java.io.*;
import java.nio.charset.Charset;
import java.nio.file.*;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.function.Consumer;

public final class DiscImport {
    static { System.loadLibrary("zoids_import"); }
    static final String VS = "data-vs3", BL = "data-pc";
    private static final String[] BL_FILES = {
        "zoid/all_tex/a03_E.tpl", "menu/picture/sz048.dat", "menu/picture/sz069.dat",
        "menu/demo/demosell00.dat", "menu/demo/demosell01.dat", "menu/demo/demosell02.dat", "zoids_data.txt"
    };
    private final Consumer<String> status;
    public DiscImport(Consumer<String> status) { this.status = status; }
    private native boolean convert(String source, String dest, boolean bl);
    private String decode(byte[] name) { return new String(name, Charset.forName("Shift_JIS")); }
    private void progress(int phase, int percent) {
        status.accept((phase == 1 ? "Extrayendo el disco" : "Preparando los archivos") + "   " + percent + "%");
    }

    static boolean ready(Path dir, String game) {
        if (game.equals(VS)) return Files.isDirectory(dir.resolve("menu")) && dir.resolve("etc/n_Zoid.dat").toFile().length() > 0;
        for (String f : BL_FILES) if (dir.resolve(f).toFile().length() == 0) return false;
        return true;
    }

    static void clean(Path dir) throws IOException {
        if (!Files.exists(dir)) return;
        Files.walkFileTree(dir, new SimpleFileVisitor<Path>() {
            @Override public FileVisitResult visitFile(Path file, BasicFileAttributes attr) throws IOException {
                Files.delete(file);
                return FileVisitResult.CONTINUE;
            }
            @Override public FileVisitResult postVisitDirectory(Path folder, IOException error) throws IOException {
                if (error != null) throw error;
                Files.delete(folder);
                return FileVisitResult.CONTINUE;
            }
        });
    }

    static String identify(InputStream input) throws IOException {
        DataInputStream in = new DataInputStream(input);
        byte[] header = new byte[0x440];
        try {
            in.readFully(header);
            if (new String(header, 0, 4, "US-ASCII").equals("CISO")) {
                long skip = 0x8000 - header.length;
                while (skip > 0) {
                    long n = in.skip(skip);
                    if (n == 0) { in.readByte(); n = 1; }
                    skip -= n;
                }
                in.readFully(header);
            }
        } catch (EOFException e) { throw new IOException("Imagen incompleta. Elige una ISO, GCM o CISO."); }
        if (java.nio.ByteBuffer.wrap(header).getInt(0x1c) != 0xc2339f3d ||
            new String(header, 0x200, 4, "US-ASCII").equals("NKIT"))
            throw new IOException("Imagen incompatible. Convierte RVZ o NKit a ISO antes de importar.");
        switch (new String(header, 0, 4, "US-ASCII")) {
            case "GZVJ": return VS;
            case "GZSE": case "GZSJ": return BL;
            default: throw new IOException("Elige un disco de VS III, Battle Legends o VS II de Japón.");
        }
    }

    // Never touch an existing installation. The game only sees complete directories.
    public synchronized String install(Context context, Uri uri) throws IOException {
        File storage = context.getExternalFilesDir(null);
        if (storage == null) throw new IOException("Almacenamiento no disponible.");
        Path root = storage.toPath(), stage = root.resolve(".zoids-import");
        File image = new File(context.getCacheDir(), "zoids-import.iso");
        clean(stage);
        Files.deleteIfExists(image.toPath());
        try {
            String game;
            try (InputStream raw = context.getContentResolver().openInputStream(uri)) {
                if (raw == null) throw new IOException("No se pudo abrir el disco.");
                BufferedInputStream in = new BufferedInputStream(raw, 65536);
                in.mark(65536);
                game = identify(in);
                in.reset();
                if (Files.exists(root.resolve(game))) throw new IOException(
                    ready(root.resolve(game), game) ? "Este juego ya está instalado." :
                    "La carpeta " + game + " está incompleta. Muévela antes de importar.");
                if (storage.getUsableSpace() < 4800000000L)
                    throw new IOException("Libera al menos 4,8 GB para la instalación.");
                byte[] buffer = new byte[262144];
                long total = 0;
                try (OutputStream out = new FileOutputStream(image)) {
                    for (int n; (n = in.read(buffer)) != -1;) {
                        total += n;
                        if (total > 1600000000L) throw new IOException("La imagen supera el tamaño de un disco de GameCube.");
                        out.write(buffer, 0, n);
                        if (total / 16777216 != (total-n) / 16777216)
                            status.accept("Leyendo el disco   " + total / 1048576 + " MB");
                    }
                }
            }
            Files.createDirectory(stage);
            status.accept("Extrayendo el disco…");
            if (!convert(image.toString(), stage.toString(), game.equals(BL)) || !ready(stage, game))
                throw new IOException("Extracción incompleta. Revisa la imagen y el espacio disponible.");
            if (Files.exists(root.resolve(game))) throw new IOException("El destino ya existe.");
            Files.move(stage, root.resolve(game), StandardCopyOption.ATOMIC_MOVE);
            return game.equals(VS) ? "VS III instalado." : "Battle Legends disponible en Mission Mode.";
        } finally {
            Files.deleteIfExists(image.toPath());
            clean(stage);
        }
    }
}
