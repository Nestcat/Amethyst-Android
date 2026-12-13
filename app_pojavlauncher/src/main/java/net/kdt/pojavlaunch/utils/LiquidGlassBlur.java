package net.kdt.pojavlaunch.utils;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.view.View;

public final class LiquidGlassBlur {

    private LiquidGlassBlur() {
    }

    public static Bitmap captureBlurredRegion(
            View root, View target, int radius) {

        if (root == null || target == null) return null;

        int targetWidth = target.getWidth();
        int targetHeight = target.getHeight();

        if (targetWidth <= 0 || targetHeight <= 0) return null;

        int[] rootLocation = new int[2];
        int[] targetLocation = new int[2];

        root.getLocationOnScreen(rootLocation);
        target.getLocationOnScreen(targetLocation);

        int cropX = targetLocation[0] - rootLocation[0];
        int cropY = targetLocation[1] - rootLocation[1];

        final float scale = 0.25f;

        int width = Math.max(1, Math.round(targetWidth * scale));
        int height = Math.max(1, Math.round(targetHeight * scale));

        Bitmap snapshot = Bitmap.createBitmap(
                width, height, Bitmap.Config.ARGB_8888);

        Canvas canvas = new Canvas(snapshot);
        canvas.scale(scale, scale);
        canvas.translate(-cropX, -cropY);
        root.draw(canvas);

        Bitmap blurred = blur(snapshot, radius);
        snapshot.recycle();

        return blurred;
    }

    public static Bitmap blur(Bitmap source, int radius) {
        if (source == null || source.isRecycled()) return null;

        int width = source.getWidth();
        int height = source.getHeight();

        if (width <= 0 || height <= 0) return null;

        int r = Math.max(1, Math.min(radius, 25));
        int[] input = new int[width * height];
        int[] temp = new int[input.length];
        int[] output = new int[input.length];

        source.getPixels(input, 0, width, 0, 0, width, height);

        int window = r * 2 + 1;

        for (int y = 0; y < height; y++) {
            int row = y * width;
            long a = 0, red = 0, green = 0, blue = 0;

            for (int k = -r; k <= r; k++) {
                int color = input[row + Math.max(0, Math.min(width - 1, k))];
                a += (color >>> 24) & 255;
                red += (color >>> 16) & 255;
                green += (color >>> 8) & 255;
                blue += color & 255;
            }

            for (int x = 0; x < width; x++) {
                temp[row + x] =
                        ((int) (a / window) << 24)
                        | ((int) (red / window) << 16)
                        | ((int) (green / window) << 8)
                        | (int) (blue / window);

                int remove = input[row + Math.max(0, x - r)];
                int add = input[row + Math.min(width - 1, x + r + 1)];

                a += ((add >>> 24) & 255) - ((remove >>> 24) & 255);
                red += ((add >>> 16) & 255) - ((remove >>> 16) & 255);
                green += ((add >>> 8) & 255) - ((remove >>> 8) & 255);
                blue += (add & 255) - (remove & 255);
            }
        }

        for (int x = 0; x < width; x++) {
            long a = 0, red = 0, green = 0, blue = 0;

            for (int k = -r; k <= r; k++) {
                int color = temp[Math.max(0, Math.min(height - 1, k)) * width + x];
                a += (color >>> 24) & 255;
                red += (color >>> 16) & 255;
                green += (color >>> 8) & 255;
                blue += color & 255;
            }

            for (int y = 0; y < height; y++) {
                output[y * width + x] =
                        ((int) (a / window) << 24)
                        | ((int) (red / window) << 16)
                        | ((int) (green / window) << 8)
                        | (int) (blue / window);

                int remove = temp[Math.max(0, y - r) * width + x];
                int add = temp[Math.min(height - 1, y + r + 1) * width + x];

                a += ((add >>> 24) & 255) - ((remove >>> 24) & 255);
                red += ((add >>> 16) & 255) - ((remove >>> 16) & 255);
                green += ((add >>> 8) & 255) - ((remove >>> 8) & 255);
                blue += (add & 255) - (remove & 255);
            }
        }

        Bitmap result = Bitmap.createBitmap(
                width, height, Bitmap.Config.ARGB_8888);

        result.setPixels(output, 0, width, 0, 0, width, height);
        return result;
    }
}
