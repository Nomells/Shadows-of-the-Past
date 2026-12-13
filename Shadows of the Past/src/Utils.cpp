#include "Utils.h"

namespace Utils {

    void DrawCircleOnImage(Image* img, int cx, int cy, int r, Color col) {
        for (int y = -r; y <= r; y++) {
            for (int x = -r; x <= r; x++) {
                if (x * x + y * y <= r * r) {
                    int px = cx + x;
                    int py = cy + y;
                    if (px >= 0 && px < img->width && py >= 0 && py < img->height) {
                        ImageDrawPixel(img, px, py, col);
                    }
                }
            }
        }
    }

    void DrawTextureTiled(Texture2D texture, Rectangle source, Rectangle dest,
        Vector2 origin, float rotation,
        float scale, Color tint) {
        if ((texture.id <= 0) || (scale <= 0.0f)) return;
        if ((source.width == 0) || (source.height == 0)) return;

        int tw = (int)(source.width * scale);
        int th = (int)(source.height * scale);

        if ((dest.width < tw) && (dest.height < th)) {
            DrawTexturePro(texture, source, dest, origin, rotation, tint);
            return;
        }

        for (int dy = 0; dy < (int)dest.height; dy += th) {
            for (int dx = 0; dx < (int)dest.width; dx += tw) {
                Rectangle src = source;
                Rectangle dst = { dest.x + dx, dest.y + dy,
                                  (float)tw, (float)th };

                if (dst.x + dst.width > dest.x + dest.width)
                    dst.width = dest.x + dest.width - dst.x;
                if (dst.y + dst.height > dest.y + dest.height)
                    dst.height = dest.y + dest.height - dst.y;

                if (dst.width > 0 && dst.height > 0)
                    DrawTexturePro(texture, src, dst, origin, rotation, tint);
            }
        }
    }

}