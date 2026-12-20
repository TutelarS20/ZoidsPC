package org.zoidspc.app;

import android.system.Os;
import android.util.Log;
import android.widget.Toast;
import org.libsdl.app.SDLActivity;

import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;

public final class MainActivity extends SDLActivity {
    @Override protected String[] getLibraries() {
        return new String[]{"c++_shared", "SDL3", "main"};
    }

    @Override protected String getMainSharedObject() {
        // Uncompressed libraries are loaded directly from the APK.
        return "libmain.so";
    }

    @Override protected String[] getArguments() {
        if (!BuildConfig.DEBUG) return new String[0];
        String extra = getIntent().getStringExtra("args");
        ArrayList<String> args = new ArrayList<>();
        if (extra != null) {
            // The launcher is exported. Never accept paths or debug server options here.
            for (String arg : extra.split("[,\\s]+")) {
                if (arg.equals("--headless") || arg.equals("--direct") || arg.equals("--skip-movies")) args.add(arg);
            }
        }
        return args.toArray(new String[0]);
    }

    private void extract(String name, Path root) throws IOException {
        String[] children = getAssets().list(name);
        if (children == null) throw new IOException(name);
        Path dest = root.resolve(name);
        if (children.length == 0) {
            try (InputStream in = getAssets().open(name)) {
                Files.copy(in, dest);
            }
        } else {
            Files.createDirectory(dest);
            for (String child : children) extract(name + "/" + child, root);
        }
    }

    // SDL invokes this on its own thread before entering SDL_main.
    @Override protected void main() {
        try {
            long version = getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime;
            Path parent = getFilesDir().toPath();
            Path root = parent.resolve("resources-" + version);
            if (!Files.isRegularFile(root.resolve(".ready"))) {
                Path stage = Files.createTempDirectory(parent, ".extract-");
                extract("ui", stage);
                extract("scene", stage);
                String[] translations = getAssets().list("translations");
                if (translations != null && translations.length > 0) extract("translations", stage);
                extract("uv_channels", Files.createDirectory(stage.resolve("_internal")));
                String[] paint = getAssets().list("paint");
                if (paint != null && paint.length > 0) extract("paint", stage);
                Files.createFile(stage.resolve(".ready"));
                Files.move(stage, root, StandardCopyOption.ATOMIC_MOVE);
            }
            // Only discard old generated assets after the new tree is complete.
            try (java.nio.file.DirectoryStream<Path> dirs = Files.newDirectoryStream(parent)) {
                for (Path dir : dirs) {
                    String name = dir.getFileName().toString();
                    if (!dir.equals(root) && (name.matches("resources-[0-9]+") || name.matches("[.]extract-[0-9]+")))
                        DiscImport.clean(dir);
                }
            } catch (IOException e) { Log.w("ZoidsPC", "Old resources retained", e); }
            Os.setenv("ZOIDS_RESOURCE_BASE", root + "/", true);
            Os.setenv("ZOIDS_PAINT_SAVE_DIR", parent.toString(), true);
            if (getExternalFilesDir(null) != null) {
                Path paint = getExternalFilesDir(null).toPath().resolve("paint");
                if (Files.isRegularFile(paint.resolve(".ready-v6")))
                    Os.setenv("ZOIDS_PAINT_DIR", paint.toString(), true);
            }
            if (BuildConfig.DEBUG && getIntent().getBooleanExtra("gpu_profile", false))
                Os.setenv("ZOIDS_GPU_PROF", "1", true);
        } catch (Exception e) {
            Log.e("ZoidsPC", "Resource extraction failed", e);
            runOnUiThread(() -> Toast.makeText(getApplicationContext(),
                    "No se pudieron extraer los recursos de Zoids PC", Toast.LENGTH_LONG).show());
            return;
        }
        super.main();
    }
}
