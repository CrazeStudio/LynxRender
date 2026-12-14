package git.artdeell.gl4eswrapper;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.opengl.EGL14;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.opengl.GLES20;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

public class MainActivity extends Activity {

    private static final String RECOMMENDED_ENV =
            "LIBGL_NOERROR=1\nLTW_NEVER_FLUSH_BUFFERS=1\nLTW_COHERENT_DYNAMIC_STORAGE=1";

    private static class GpuInfo {
        String renderer = "Unavailable";
        String vendor = "Unavailable";
        String version = "Unavailable";
        boolean hasIndirectMd = false;
        boolean hasBufferStorage = false;
        boolean hasClipCull = false;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        GpuInfo gpu = probeGpu();

        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(Color.parseColor("#0B0F17"));
        scroll.setFillViewport(true);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(20);
        root.setPadding(pad, dp(28), pad, dp(28));
        scroll.addView(root);

        // Header
        TextView badge = new TextView(this);
        badge.setText("FCL PLUGIN ACTIVE  •  CRAZESTUDIO");
        badge.setTextColor(Color.parseColor("#38BDF8"));
        badge.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        badge.setTypeface(Typeface.DEFAULT_BOLD);
        badge.setPadding(dp(10), dp(4), dp(10), dp(4));
        badge.setBackground(pillDrawable("#13263A", "#1E3A5F"));
        LinearLayout.LayoutParams badgeLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        badgeLp.bottomMargin = dp(10);
        root.addView(badge, badgeLp);

        TextView title = new TextView(this);
        title.setText("Lynx Renderer");
        title.setTextColor(Color.WHITE);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 28);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        root.addView(title);

        TextView subtitle = new TextView(this);
        subtitle.setText("PC-grade OpenGL-to-GLES backend for CrazeLauncher, Fold Craft Launcher, Zalith & MojoLauncher.");
        subtitle.setTextColor(Color.parseColor("#94A3B8"));
        subtitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        LinearLayout.LayoutParams subLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        subLp.topMargin = dp(4);
        subLp.bottomMargin = dp(18);
        root.addView(subtitle, subLp);

        // Card 1: Device Silicon
        LinearLayout gpuCard = createCard("Device Silicon & Extensions");
        addRow(gpuCard, "GPU Renderer", gpu.renderer);
        addRow(gpuCard, "GPU Vendor", gpu.vendor);
        addRow(gpuCard, "GLES Version", gpu.version);
        addRow(gpuCard, "MultiDraw Indirect", gpu.hasIndirectMd ? "Supported (Hardware)" : "Emulated Fallback");
        addRow(gpuCard, "Buffer Storage", gpu.hasBufferStorage ? "Supported" : "Staging Ring");
        addRow(gpuCard, "Clip/Cull Distance", gpu.hasClipCull ? "Supported" : "Unavailable");
        root.addView(gpuCard, cardParams());

        // Card 2: Thermal & Safety Guard
        LinearLayout safetyCard = createCard("Phone Protection & Thermal Guard");
        addRow(safetyCard, "Thermal Status", getThermalLabel());
        addRow(safetyCard, "Watchdog Guard", "Active (Batched Indirect Draws)");
        addRow(safetyCard, "Shader Cache Cap", "256 MB Max");
        addRow(safetyCard, "Plugin Binary", "libltw.so (Lynx:libltw.so:libltw.so)");
        root.addView(safetyCard, cardParams());

        // Card 3: Launcher Env Quick Copy
        LinearLayout envCard = createCard("Recommended Launcher Env");
        TextView envText = new TextView(this);
        envText.setText(RECOMMENDED_ENV);
        envText.setTextColor(Color.parseColor("#CBD5E1"));
        envText.setTypeface(Typeface.MONOSPACE);
        envText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        envText.setPadding(dp(12), dp(10), dp(12), dp(10));
        envText.setBackground(roundedBox("#090D14", "#1E293B", 10));
        LinearLayout.LayoutParams envLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        envLp.topMargin = dp(6);
        envLp.bottomMargin = dp(12);
        envCard.addView(envText, envLp);

        Button copyBtn = new Button(this);
        copyBtn.setText("Copy Env Variables");
        copyBtn.setAllCaps(false);
        copyBtn.setTextColor(Color.WHITE);
        copyBtn.setTypeface(Typeface.DEFAULT_BOLD);
        copyBtn.setBackground(roundedBox("#0284C7", "#38BDF8", 10));
        copyBtn.setOnClickListener(v -> {
            ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
            if (cm != null) {
                cm.setPrimaryClip(ClipData.newPlainText("Lynx Env", RECOMMENDED_ENV));
                Toast.makeText(this, "Copied Lynx env variables", Toast.LENGTH_SHORT).show();
            }
        });
        envCard.addView(copyBtn);
        root.addView(envCard, cardParams());

        setContentView(scroll);
    }

    private LinearLayout createCard(String heading) {
        LinearLayout card = new LinearLayout(this);
        card.setOrientation(LinearLayout.VERTICAL);
        int p = dp(16);
        card.setPadding(p, p, p, p);
        card.setBackground(roundedBox("#111827", "#1F2937", 14));

        TextView h = new TextView(this);
        h.setText(heading);
        h.setTextColor(Color.parseColor("#F8FAFC"));
        h.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        h.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams hLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        hLp.bottomMargin = dp(10);
        card.addView(h, hLp);
        return card;
    }

    private void addRow(LinearLayout card, String label, String value) {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams rowLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        rowLp.bottomMargin = dp(6);

        TextView l = new TextView(this);
        l.setText(label);
        l.setTextColor(Color.parseColor("#94A3B8"));
        l.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        LinearLayout.LayoutParams lLp = new LinearLayout.LayoutParams(
                0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.0f);
        row.addView(l, lLp);

        TextView v = new TextView(this);
        v.setText(value);
        v.setTextColor(Color.parseColor("#E2E8F0"));
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        v.setGravity(Gravity.END);
        LinearLayout.LayoutParams vLp = new LinearLayout.LayoutParams(
                0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.3f);
        row.addView(v, vLp);

        card.addView(row, rowLp);
    }

    private LinearLayout.LayoutParams cardParams() {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(14);
        return lp;
    }

    private GradientDrawable roundedBox(String fillHex, String strokeHex, int radiusDp) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(Color.parseColor(fillHex));
        d.setStroke(dp(1), Color.parseColor(strokeHex));
        d.setCornerRadius(dp(radiusDp));
        return d;
    }

    private GradientDrawable pillDrawable(String fillHex, String strokeHex) {
        return roundedBox(fillHex, strokeHex, 20);
    }

    private int dp(int value) {
        return (int) TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, value, getResources().getDisplayMetrics());
    }

    private String getThermalLabel() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q) {
            return "API < 29 (Safe Fallback)";
        }
        PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
        if (pm == null) return "Unknown";
        int status = pm.getCurrentThermalStatus();
        switch (status) {
            case PowerManager.THERMAL_STATUS_NONE:
                return "Cool (Full Gate 1.0x)";
            case PowerManager.THERMAL_STATUS_LIGHT:
                return "Light (Full Gate 1.0x)";
            case PowerManager.THERMAL_STATUS_MODERATE:
                return "Warm (Trim BG Threads)";
            case PowerManager.THERMAL_STATUS_SEVERE:
                return "Hot (FSR 0.85x Recommended)";
            case PowerManager.THERMAL_STATUS_CRITICAL:
            case PowerManager.THERMAL_STATUS_EMERGENCY:
            case PowerManager.THERMAL_STATUS_SHUTDOWN:
                return "Critical (FSR 0.70x Protection)";
            default:
                return "Normal";
        }
    }

    private GpuInfo probeGpu() {
        GpuInfo info = new GpuInfo();
        EGLDisplay dpy = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY);
        if (dpy == EGL14.EGL_NO_DISPLAY) return info;
        int[] vers = new int[2];
        if (!EGL14.eglInitialize(dpy, vers, 0, vers, 1)) return info;

        int[] cfgAttribs = {
                EGL14.EGL_RENDERABLE_TYPE, EGL14.EGL_OPENGL_ES2_BIT,
                EGL14.EGL_SURFACE_TYPE, EGL14.EGL_PBUFFER_BIT,
                EGL14.EGL_NONE
        };
        EGLConfig[] configs = new EGLConfig[1];
        int[] numCfg = new int[1];
        if (!EGL14.eglChooseConfig(dpy, cfgAttribs, 0, configs, 0, 1, numCfg, 0) || numCfg[0] == 0) {
            EGL14.eglTerminate(dpy);
            return info;
        }

        int[] ctxAttribs = {EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE};
        EGLContext ctx = EGL14.eglCreateContext(dpy, configs[0], EGL14.EGL_NO_CONTEXT, ctxAttribs, 0);
        if (ctx == EGL14.EGL_NO_CONTEXT) {
            int[] ctx2 = {EGL14.EGL_CONTEXT_CLIENT_VERSION, 2, EGL14.EGL_NONE};
            ctx = EGL14.eglCreateContext(dpy, configs[0], EGL14.EGL_NO_CONTEXT, ctx2, 0);
        }

        int[] surfAttribs = {EGL14.EGL_WIDTH, 1, EGL14.EGL_HEIGHT, 1, EGL14.EGL_NONE};
        EGLSurface surf = EGL14.eglCreatePbufferSurface(dpy, configs[0], surfAttribs, 0);
        if (ctx != EGL14.EGL_NO_CONTEXT && surf != EGL14.EGL_NO_SURFACE
                && EGL14.eglMakeCurrent(dpy, surf, surf, ctx)) {
            String r = GLES20.glGetString(GLES20.GL_RENDERER);
            String v = GLES20.glGetString(GLES20.GL_VENDOR);
            String ver = GLES20.glGetString(GLES20.GL_VERSION);
            String exts = GLES20.glGetString(GLES20.GL_EXTENSIONS);
            if (r != null) info.renderer = r;
            if (v != null) info.vendor = v;
            if (ver != null) info.version = ver;
            if (exts != null) {
                info.hasIndirectMd = exts.contains("GL_EXT_multi_draw_indirect");
                info.hasBufferStorage = exts.contains("GL_EXT_buffer_storage");
                info.hasClipCull = exts.contains("GL_EXT_clip_cull_distance");
            }
            EGL14.eglMakeCurrent(dpy, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT);
        }

        if (surf != EGL14.EGL_NO_SURFACE) EGL14.eglDestroySurface(dpy, surf);
        if (ctx != EGL14.EGL_NO_CONTEXT) EGL14.eglDestroyContext(dpy, ctx);
        EGL14.eglTerminate(dpy);
        return info;
    }
}
