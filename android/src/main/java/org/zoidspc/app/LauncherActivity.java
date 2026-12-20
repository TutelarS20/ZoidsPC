package org.zoidspc.app;

import android.app.Activity;
import android.content.Intent;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.util.TypedValue;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.lang.ref.WeakReference;
import java.nio.file.Path;

public final class LauncherActivity extends Activity {
    private static final int PICK_DISC = 10;
    private static final int GOLD = 0xffffbc17;
    private static final Job job = new Job();
    private Typeface heading, body;
    private TextView vs, bl, status;
    private Button play, choose;

    // Only the application context lives for the full duration of extraction.
    private static final class Job {
        volatile boolean busy;
        volatile String message = "";
        WeakReference<LauncherActivity> ui = new WeakReference<>(null);
        void update(String text) {
            message = text;
            new android.os.Handler(android.os.Looper.getMainLooper()).post(() -> {
                LauncherActivity screen = ui.get();
                if (screen != null) screen.refresh();
            });
        }
        void start(android.content.Context context, Uri uri) {
            if (busy) return;
            busy = true;
            update("Comprobando la imagen…");
            new Thread(() -> {
                String result;
                try { result = new DiscImport(this::update).install(context, uri); }
                catch (IOException e) { result = e.getMessage(); }
                catch (RuntimeException e) { result = "No se pudo leer el archivo. Elige una copia local."; }
                busy = false;
                update(result);
            }, "DiscImport").start();
        }
    }

    private int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }
    private TextView row(LinearLayout box, String label, int size, int color, int height, boolean button) {
        TextView v = button ? new Button(this) : new TextView(this);
        v.setText(label);
        v.setTextColor(color);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, size);
        v.setTypeface(button || size > 20 ? heading : body);
        v.setGravity(Gravity.CENTER_VERTICAL | (button ? Gravity.CENTER_HORIZONTAL : Gravity.START));
        v.setPadding(dp(12), dp(4), dp(12), dp(4));
        v.setMinHeight(dp(height));
        if (button) {
            v.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
                    color == Color.WHITE ? new int[]{0xff168cff,0xff0d4479} : new int[]{0xffffd144,0xffefa000}));
            v.setOnTouchListener((view, event) -> {
                view.setAlpha(event.getActionMasked()==MotionEvent.ACTION_DOWN ? .68f : 1f);
                return false;
            });
        }
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1,-2);
        lp.topMargin = dp(button ? 8 : 2);
        box.addView(v, lp);
        return v;
    }

    @Override protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        heading = Typeface.createFromAsset(getAssets(), "ui/fonts/ZenDots-Regular.ttf");
        body = Typeface.createFromAsset(getAssets(), "ui/fonts/NotoSans-Variable.ttf");
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xff051326);
        ImageView art = new ImageView(this);
        try (InputStream in = getAssets().open("ui/launcher.png")) {
            art.setImageBitmap(BitmapFactory.decodeStream(in));
        } catch (IOException ignored) {}
        art.setScaleType(ImageView.ScaleType.CENTER_CROP);
        root.addView(art, new FrameLayout.LayoutParams(-1,-1));
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_VERTICAL);
        box.setPadding(dp(26),dp(12),dp(26),dp(12));
        box.setBackground(new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
                new int[]{0xf0061426,0xeb061426,0x90061426}));
        scroll.addView(box);
        // Use the actual window, including when Android starts us in portrait.
        root.addView(scroll, new FrameLayout.LayoutParams(dp(382),-1,Gravity.START));
        root.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob) -> {
            int width = Math.min(dp(382), Math.round((r-l) * ((r-l) > (b-t) ? .54f : 1f)));
            if (scroll.getLayoutParams().width != width) {
                ViewGroup.LayoutParams lp = scroll.getLayoutParams();
                lp.width = width;
                scroll.setLayoutParams(lp);
            }
        });
        row(box,"ZOIDS VS III",25,GOLD,42,false);
        vs = row(box,"",15,Color.WHITE,34,false);
        bl = row(box,"",15,Color.WHITE,34,false);
        play = (Button)row(box,"JUGAR",17,0xff071729,52,true);
        choose = (Button)row(box,"IMPORTAR DISCO",15,Color.WHITE,50,true);
        status = row(box,"",14,0xffc6eaff,52,false);
        play.setOnClickListener(v -> {
            if (job.busy) return;
            startActivity(new Intent(this, MainActivity.class));
            finish();
        });
        choose.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT)
                .addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PICK_DISC));
        setContentView(root);
        getWindow().getInsetsController().hide(WindowInsets.Type.systemBars());
        getWindow().getInsetsController().setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }

    @Override protected void onResume() {
        super.onResume();
        job.ui = new WeakReference<>(this);
        refresh();
    }
    @Override protected void onPause() {
        job.ui.clear();
        super.onPause();
    }
    @Override protected void onActivityResult(int code, int result, Intent data) {
        super.onActivityResult(code, result, data);
        if (code == PICK_DISC && result == RESULT_OK && data != null && data.getData() != null)
            job.start(getApplicationContext(), data.getData());
    }
    private void refresh() {
        File dir = getExternalFilesDir(null);
        Path root = dir == null ? null : dir.toPath();
        boolean base = root != null && DiscImport.ready(root.resolve(DiscImport.VS), DiscImport.VS);
        boolean extra = root != null && DiscImport.ready(root.resolve(DiscImport.BL), DiscImport.BL);
        vs.setText(base ? "VS III   /   Instalado" : "VS III   /   Disco necesario");
        bl.setText(extra ? "Battle Legends   /   Instalado" : "Battle Legends   /   Opcional");
        play.setEnabled(base && !job.busy);
        play.setAlpha(play.isEnabled() ? 1 : .4f);
        choose.setEnabled(!job.busy);
        choose.setAlpha(job.busy ? .45f : 1);
        if (job.busy) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        status.setText(job.message.isEmpty() ? "Elige tu ISO, GCM o CISO. VS III incluye textos en inglés sin parchear el disco." : job.message);
    }
}
