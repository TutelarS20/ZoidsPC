package org.zoidspc.app;

import android.app.Instrumentation;
import android.content.Context;
import android.net.Uri;
import android.os.Bundle;
import android.util.Log;
import java.io.File;
import android.content.ContextWrapper;

// Optional on-device test. Use an app-private, user-provided disc image.
public final class ImportSmoke extends Instrumentation {
    private String game;
    @Override public void onCreate(Bundle args) {
        game = args.getString("game", "gzse");
        start();
    }
    @Override public void onStart() {
        Bundle results = new Bundle();
        Context target = getTargetContext();
        if (game.equals("launcher")) {
            try {
                android.app.Activity a = startActivitySync(new android.content.Intent(target, LauncherActivity.class)
                        .addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK));
                waitForIdleSync();
                runOnMainSync(() -> {
                    android.view.View root = a.findViewById(android.R.id.content);
                    if (root.getWidth()<=root.getHeight()) {
                        int mode = android.view.View.MeasureSpec.EXACTLY;
                        root.measure(android.view.View.MeasureSpec.makeMeasureSpec(2400,mode),
                                android.view.View.MeasureSpec.makeMeasureSpec(1080,mode));
                        root.layout(0,0,2400,1080);
                    }
                    android.graphics.Bitmap b = android.graphics.Bitmap.createBitmap(960,432,android.graphics.Bitmap.Config.ARGB_8888);
                    android.graphics.Canvas canvas = new android.graphics.Canvas(b);
                    canvas.scale(960f / root.getWidth(), 432f / root.getHeight());
                    root.draw(canvas);
                    try (java.io.FileOutputStream out = a.openFileOutput("launcher-check.png",0)) {
                        b.compress(android.graphics.Bitmap.CompressFormat.PNG,100,out);
                    } catch (java.io.IOException e) { throw new IllegalStateException(e); }
                    a.finish();
                });
                results.putString("result", "launcher");
                finish(-1, results);
            } catch (Exception e) {
                results.putString("error", Log.getStackTraceString(e));
                finish(0, results);
            }
            return;
        }
        if (game.equals("gzvj")) {
            target = new ContextWrapper(target) {
                @Override public File getExternalFilesDir(String type) {
                    return new File(super.getExternalFilesDir(type), ".smoke-gzvj");
                }
            };
        }
        File image = new File(target.getExternalFilesDir(null),
                game.equals("gzvj") ? ".test-gzvj.iso" : ".test-gzse.iso");
        try {
            String message = new DiscImport(s -> Log.i("ImportSmoke", s)).install(target, Uri.fromFile(image));
            results.putString("result", message);
            finish(-1, results);
        } catch (Exception e) {
            results.putString("error", Log.getStackTraceString(e));
            finish(0, results);
        }
    }
}
