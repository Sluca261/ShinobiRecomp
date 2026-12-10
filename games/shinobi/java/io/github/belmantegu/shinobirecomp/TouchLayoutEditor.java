package io.github.belmantegu.shinobirecomp;

import android.app.AlertDialog;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.Locale;

/** Launcher-side editor. It edits the same normalized layout consumed by the native touch runtime. */
final class TouchLayoutEditor {
    private static final int[] BITS = {8, 2, 1, 4, 256, 512, 128, 64, 1024, 2048};
    private static final int[] LABELS = {4, 2, 1, 3, 87, 103, 6, 5, 8, 9};
    private static final int[] WORDS = {1, 3, 4, 2, 0, 0, 5, 0, 0, 0};
    private static final String[] NAMES = {"Y", "B", "A", "X", "ZL", "ZR", "R", "L", "+", "−"};

    private TouchLayoutEditor() {}

    static void show(Context context, ConfigStore config) {
        EditorView editor = new EditorView(context, config.rawValue("touch_layout"));
        LinearLayout panel = new LinearLayout(context);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(dp(context, 14), dp(context, 10), dp(context, 14), dp(context, 8));
        TextView hint = new TextView(context);
        hint.setText("Arraste os botões para reposicionar. Toque em um botão para selecioná-lo e ajuste tamanho e transparência abaixo.");
        hint.setTextColor(0xffdddddd);
        hint.setTextSize(14);
        panel.addView(hint, new LinearLayout.LayoutParams(-1, -2));
        panel.addView(editor, new LinearLayout.LayoutParams(-1, 0, 1));

        TextView sizeLabel = new TextView(context);
        sizeLabel.setTextColor(0xffffffff);
        sizeLabel.setTextSize(13);
        panel.addView(sizeLabel);
        SeekBar size = new SeekBar(context);
        size.setMax(100);
        panel.addView(size, new LinearLayout.LayoutParams(-1, -2));
        TextView alphaLabel = new TextView(context);
        alphaLabel.setTextColor(0xffffffff);
        alphaLabel.setTextSize(13);
        panel.addView(alphaLabel);
        SeekBar alpha = new SeekBar(context);
        alpha.setMax(29);
        panel.addView(alpha, new LinearLayout.LayoutParams(-1, -2));

        Runnable sync = () -> {
            int i = editor.selected();
            sizeLabel.setText("Tamanho de " + NAMES[i]);
            alphaLabel.setText("Transparência de " + NAMES[i]);
            size.setProgress(Math.round((editor.radius(i) - 0.025f) / 0.155f * 100));
            alpha.setProgress(Math.round((editor.opacity(i) - 0.05f) / 0.29f * 29));
        };
        size.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onProgressChanged(SeekBar b, int p, boolean user) {
                if (user) editor.setRadius(editor.selected(), 0.025f + 0.155f * p / 100f);
            }
            public void onStartTrackingTouch(SeekBar b) {}
            public void onStopTrackingTouch(SeekBar b) {}
        });
        alpha.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onProgressChanged(SeekBar b, int p, boolean user) {
                if (user) editor.setOpacity(editor.selected(), 0.05f + 0.01f * p);
            }
            public void onStartTrackingTouch(SeekBar b) {}
            public void onStopTrackingTouch(SeekBar b) {}
        });
        editor.setSelectionListener(sync);
        sync.run();

        AlertDialog dialog = new AlertDialog.Builder(context)
                .setTitle("Personalizar controles")
                .setView(panel)
                .setPositiveButton("Salvar", (d, w) -> {
                    config.setRaw("touch_layout", editor.serialize());
                })
                .setNeutralButton("Restaurar padrão", (d, w) -> {
                    editor.reset();
                    sync.run();
                })
                .setNegativeButton("Cancelar", null)
                .create();
        dialog.setOnShowListener(d -> {
            dialog.getWindow().setLayout(-1, -1);
            dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(v -> {
                editor.reset();
                sync.run();
            });
            editor.requestLayout();
        });
        dialog.show();
        dialog.getWindow().setLayout(-1, -1);
    }

    private static int dp(Context c, float v) {
        return Math.round(v * c.getResources().getDisplayMetrics().density);
    }

    private static final class EditorView extends View {
        private final float[] x = new float[10], y = new float[10], r = new float[10], a = new float[10];
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private int selected;
        private int dragging = -1;
        private Runnable selectionListener;

        EditorView(Context c, String saved) {
            super(c);
            setLayerType(View.LAYER_TYPE_SOFTWARE, null);
            reset();
            load(saved);
        }

        int selected() { return selected; }
        float radius(int i) { return r[i]; }
        float opacity(int i) { return a[i]; }
        void setSelectionListener(Runnable r) { selectionListener = r; }
        void setRadius(int i, float value) { r[i] = clamp(value, .025f, .18f); invalidate(); }
        void setOpacity(int i, float value) { a[i] = clamp(value, .05f, .34f); invalidate(); }

        void reset() {
            float[] dx = {.905f,.775f,.775f,.905f,.955f,.955f,.955f,.045f,.545f,.455f};
            float[] dy = {.74f,.86f,.60f,.47f,.35f,.25f,.07f,.07f,.07f,.07f};
            float[] dr = {.105f,.090f,.080f,.075f,.050f,.050f,.045f,.045f,.040f,.040f};
            for (int i=0;i<10;i++) { x[i]=dx[i]; y[i]=dy[i]; r[i]=dr[i]; a[i]=.20f; }
            selected = 0;
            invalidate();
        }

        private void load(String raw) {
            if (raw == null || raw.trim().isEmpty()) return;
            try {
                String[] entries = raw.split(";");
                if (entries.length != 10) return;
                float[] nx=new float[10], ny=new float[10], nr=new float[10], na=new float[10];
                boolean[] seen=new boolean[10];
                for (String entry : entries) {
                    String[] v=entry.split(",");
                    if (v.length != 6 && v.length != 7) return;
                    int bit=Integer.decode(v[3].trim());
                    int index=-1;
                    for(int i=0;i<10;i++) if(BITS[i]==bit) index=i;
                    if(index<0 || seen[index]) return;
                    seen[index]=true;
                    nx[index]=Float.parseFloat(v[0]); ny[index]=Float.parseFloat(v[1]);
                    nr[index]=Float.parseFloat(v[2]); na[index]=v.length==7?Float.parseFloat(v[6]):.20f;
                    if(nx[index]<.02f||nx[index]>.98f||ny[index]<.02f||ny[index]>.98f||
                       nr[index]<.025f||nr[index]>.18f||na[index]<.05f||na[index]>.34f) return;
                }
                for(int i=0;i<10;i++){if(!seen[i])return;x[i]=nx[i];y[i]=ny[i];r[i]=nr[i];a[i]=na[i];}
            } catch(Exception ignored) { reset(); }
        }

        String serialize() {
            StringBuilder out=new StringBuilder();
            for(int i=0;i<10;i++){
                if(i>0)out.append(';');
                out.append(String.format(Locale.US,"%.4f,%.4f,%.4f,%d,%d,%d,%.2f",
                    x[i],y[i],r[i],BITS[i],WORDS[i],LABELS[i],a[i]));
            }
            return out.toString();
        }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            float w=getWidth(), h=getHeight();
            c.drawColor(0xff151922);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0xff252d39);
            c.drawRoundRect(new RectF(8,8,w-8,h-8),18,18,paint);
            // Left thumbstick reference zone.
            paint.setColor(0x557f91a8);
            c.drawCircle(w*.15f,h*.72f,h*.12f,paint);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(2);
            paint.setColor(0x887f91a8);
            c.drawCircle(w*.15f,h*.72f,h*.12f,paint);
            for(int i=0;i<10;i++){
                float cx=x[i]*w, cy=y[i]*h, rad=r[i]*h;
                paint.setStyle(Paint.Style.FILL);
                int alpha=Math.round((i==selected?.36f:a[i]) * 255);
                paint.setColor((alpha<<24)|0x00e7edf5);
                c.drawCircle(cx,cy,rad,paint);
                paint.setStyle(Paint.Style.STROKE);
                paint.setStrokeWidth(i==selected?4:2);
                paint.setColor(i==selected?0xfff3c969:0xffd9e0ea);
                c.drawCircle(cx,cy,rad,paint);
                paint.setStyle(Paint.Style.FILL);
                paint.setColor(0xffffffff);
                paint.setTextAlign(Paint.Align.CENTER);
                paint.setTextSize(Math.max(12,rad*(NAMES[i].length()>1?.55f:.8f)));
                c.drawText(NAMES[i],cx,cy+paint.getTextSize()*.35f,paint);
            }
            paint.setStyle(Paint.Style.FILL);
            paint.setTextAlign(Paint.Align.LEFT);
            paint.setTextSize(12);
            paint.setColor(0xffaeb9c8);
            c.drawText("Toque e arraste • selecione para ajustar",dp(getContext(),12),h-dp(getContext(),12),paint);
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            float w=Math.max(1,getWidth()), h=Math.max(1,getHeight());
            if(e.getActionMasked()==MotionEvent.ACTION_DOWN){
                float px=e.getX(),py=e.getY(),best=Float.MAX_VALUE;
                dragging=-1;
                for(int i=0;i<10;i++){
                    float d=(float)Math.hypot((px-x[i]*w)*h/w,py-y[i]*h);
                    if(d<r[i]*h*1.6f && d<best){best=d;dragging=i;}
                }
                if(dragging>=0){
                    selected=dragging;
                    if(selectionListener!=null)selectionListener.run();
                    invalidate();
                    return true;
                }
                return true;
            }
            if(e.getActionMasked()==MotionEvent.ACTION_MOVE && dragging>=0){
                x[dragging]=clamp(e.getX()/w,.02f,.98f);
                y[dragging]=clamp(e.getY()/h,.02f,.98f);
                invalidate();
                return true;
            }
            if(e.getActionMasked()==MotionEvent.ACTION_UP || e.getActionMasked()==MotionEvent.ACTION_CANCEL){
                dragging=-1; performClick(); return true;
            }
            return true;
        }
        @Override public boolean performClick(){super.performClick();return true;}
        private static float clamp(float v,float lo,float hi){return Math.max(lo,Math.min(hi,v));}
    }
}
