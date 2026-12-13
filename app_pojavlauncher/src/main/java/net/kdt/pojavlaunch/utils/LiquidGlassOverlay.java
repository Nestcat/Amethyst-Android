package net.kdt.pojavlaunch.utils;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.Build;
import android.util.AttributeSet;
import android.view.View;

import net.kdt.pojavlaunch.R;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;

public class LiquidGlassOverlay extends View {

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF bounds = new RectF();

    private float cornerRadius;
    private final Api33 api33 = Build.VERSION.SDK_INT >= 33 ? new Api33() : null;

    public LiquidGlassOverlay(Context context) {
        super(context);
        initialize();
    }

    public LiquidGlassOverlay(Context context, AttributeSet attrs) {
        super(context, attrs);
        initialize();
    }

    private void initialize() {
        setWillNotDraw(false);
        setClickable(false);
        setFocusable(false);
        setImportantForAccessibility(
                IMPORTANT_FOR_ACCESSIBILITY_NO
        );

        cornerRadius = 22f * getResources()
                .getDisplayMetrics().density;
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);

        if (Build.VERSION.SDK_INT >= 33 &&
                canvas.isHardwareAccelerated()) {
            api33.draw(this, canvas, paint, bounds);
        }
    }

    private static class Api33 {

        private android.graphics.RuntimeShader shader;
        private boolean initialized;
        private boolean failed;

        private void initialize(Context context) {
            if (initialized || failed) return;

            initialized = true;

            try {
                InputStream stream = context.getResources()
                        .openRawResource(R.raw.liquid_glass_shader);

                BufferedReader reader = new BufferedReader(
                        new InputStreamReader(stream)
                );

                StringBuilder source = new StringBuilder();
                String line;

                while ((line = reader.readLine()) != null) {
                    source.append(line).append('\n');
                }

                reader.close();

                shader = new android.graphics.RuntimeShader(
                        source.toString()
                );

            } catch (Exception | LinkageError error) {
                failed = true;
                shader = null;
            }
        }

        void draw(
                LiquidGlassOverlay view,
                Canvas canvas,
                Paint paint,
                RectF bounds
        ) {
            initialize(view.getContext());

            if (shader == null) return;

            try {
                float width = view.getWidth();
                float height = view.getHeight();

                if (width <= 0 || height <= 0) return;

                shader.setFloatUniform(
                        "resolution", width, height
                );

                shader.setFloatUniform("time", 0f);

                paint.setShader(shader);

                bounds.set(0, 0, width, height);

                canvas.save();
                canvas.clipRect(bounds);
                canvas.drawRoundRect(
                        bounds,
                        view.cornerRadius,
                        view.cornerRadius,
                        paint
                );
                canvas.restore();

            } catch (RuntimeException error) {
                paint.setShader(null);
            }
        }
    }
}
