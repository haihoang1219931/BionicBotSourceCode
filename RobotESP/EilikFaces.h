#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

enum class FacePreset
{
    NORMAL = 0,
    HAPPY_ARCH,
    HAPPY_CHEVRON,
    GRIN_TEETH,
    LOVE_HEART,
    STAR_EYES,
    SURPRISED_WIDE,
    DIZZY_SPIRAL,
    DIZZY_X,
    ANGRY_FURROW,
    ANGRY_GRIT,
    UPSET_SAD,
    CRYING_TEARS,
    SHY_BLUSH,
    SLEEPY_HALF,
    CONFUSED,
    SHOOTING_GUN,
    COUNT
};

class EilikFaceRenderer
{
public:
    static constexpr int W = 128;
    static constexpr int H = 64;

    static void set_pixel(uint8_t *fb, int x, int y, bool on = true)
    {
        if (x < 0 || x >= W || y < 0 || y >= H)
            return;
        if (on)
            fb[(y / 8) * W + x] |= (1 << (y % 8));
        else
            fb[(y / 8) * W + x] &= ~(1 << (y % 8));
    }

    static void draw_line(uint8_t *fb, int x0, int y0, int x1, int y1, int thick = 1, bool on = true)
    {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true)
        {
            for (int ty = -thick / 2; ty <= thick / 2; ty++)
            {
                for (int tx = -thick / 2; tx <= thick / 2; tx++)
                {
                    set_pixel(fb, x0 + tx, y0 + ty, on);
                }
            }
            if (x0 == x1 && y0 == y1)
                break;
            int e2 = 2 * err;
            if (e2 >= dy)
            {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx)
            {
                err += dx;
                y0 += sy;
            }
        }
    }

    static void fill_circle(uint8_t *fb, int cx, int cy, int r, bool on = true)
    {
        for (int y = cy - r; y <= cy + r; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r)
                {
                    set_pixel(fb, x, y, on);
                }
            }
        }
    }

    static void fill_round_rect(uint8_t *fb, int x0, int y0, int w, int h, int r, bool on = true)
    {
        for (int y = y0; y < y0 + h; y++)
        {
            for (int x = x0; x < x0 + w; x++)
            {
                int dx = (x < x0 + r) ? (x0 + r - x) : ((x >= x0 + w - r) ? (x - (x0 + w - r - 1)) : 0);
                int dy = (y < y0 + r) ? (y0 + r - y) : ((y >= y0 + h - r) ? (y - (y0 + h - r - 1)) : 0);
                if (dx * dx + dy * dy <= r * r)
                    set_pixel(fb, x, y, on);
            }
        }
    }

    // ================= ANIMATED EYE PRIMITIVES =================
    static void draw_happy_arch(uint8_t *fb, int cx, int cy, int r = 13, int thick = 4)
    {
        for (int y = cy - r; y <= cy; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (d2 <= r * r && d2 >= (r - thick) * (r - thick))
                    set_pixel(fb, x, y, true);
            }
        }
    }

    static void draw_chevron_eye(uint8_t *fb, int cx, int cy, bool point_right)
    {
        int dir = point_right ? 1 : -1;
        draw_line(fb, cx - 7 * dir, cy - 8, cx + 6 * dir, cy, 3, true);
        draw_line(fb, cx + 6 * dir, cy, cx - 7 * dir, cy + 8, 3, true);
    }

    static void draw_heart_eye(uint8_t *fb, int cx, int cy, int pulse)
    {
        int r = 5 + pulse;
        fill_circle(fb, cx - r, cy - 3, r, true);
        fill_circle(fb, cx + r, cy - 3, r, true);
        int h = 10 + pulse * 2;
        for (int y = 0; y <= h; y++)
        {
            int span = h - y;
            for (int x = -span; x <= span; x++)
            {
                set_pixel(fb, cx + x, cy - 1 + y, true);
            }
        }
    }

    static void draw_star_eye(uint8_t *fb, int cx, int cy, int pulse)
    {
        int len = 11 + pulse * 2;
        draw_line(fb, cx, cy - len, cx, cy + len, 3, true);
        draw_line(fb, cx - len, cy, cx + len, cy, 3, true);
        int diag = 5 + pulse;
        draw_line(fb, cx - diag, cy - diag, cx + diag, cy + diag, 2, true);
        draw_line(fb, cx - diag, cy + diag, cx + diag, cy - diag, 2, true);
    }

    static void draw_spiral_eye(uint8_t *fb, int cx, int cy, float spin_offset)
    {
        for (float a = 0.0f; a < 4.5f * M_PI; a += 0.16f)
        {
            float r = a * 0.85f;
            int x = cx + static_cast<int>(cosf(a + spin_offset) * r);
            int y = cy + static_cast<int>(sinf(a + spin_offset) * r);
            fill_circle(fb, x, y, 1, true);
        }
    }

    static void draw_x_eye(uint8_t *fb, int cx, int cy, int s = 9)
    {
        draw_line(fb, cx - s, cy - s, cx + s, cy + s, 3, true);
        draw_line(fb, cx - s, cy + s, cx + s, cy - s, 3, true);
    }

    // ================= MOUTH PRIMITIVES =================
    static void draw_smile_u(uint8_t *fb, int cx, int cy, int r = 8)
    {
        for (int y = cy; y <= cy + r; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (d2 <= r * r && d2 >= (r - 3) * (r - 3))
                    set_pixel(fb, x, y, true);
            }
        }
    }

    static void draw_open_d_smile(uint8_t *fb, int cx, int cy, int r = 9)
    {
        for (int y = cy; y <= cy + r; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r)
                    set_pixel(fb, x, y, true);
            }
        }
    }

    static void draw_teeth_mouth(uint8_t *fb, int cx, int cy, int w = 28, int h = 10)
    {
        fill_round_rect(fb, cx - w / 2, cy, w, h, 4, true);
        for (int tx = cx - w / 2 + 6; tx < cx + w / 2 - 4; tx += 6)
        {
            draw_line(fb, tx, cy + 1, tx, cy + h - 2, 1, false);
        }
    }

    static void draw_frown(uint8_t *fb, int cx, int cy, int r = 8)
    {
        for (int y = cy - r; y <= cy; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (d2 <= r * r && d2 >= (r - 3) * (r - 3))
                    set_pixel(fb, x, y, true);
            }
        }
    }

    static void draw_w_mouth(uint8_t *fb, int cx, int cy)
    {
        draw_line(fb, cx - 8, cy, cx - 4, cy + 4, 2, true);
        draw_line(fb, cx - 4, cy + 4, cx, cy + 1, 2, true);
        draw_line(fb, cx, cy + 1, cx + 4, cy + 4, 2, true);
        draw_line(fb, cx + 4, cy + 4, cx + 8, cy, 2, true);
    }

    static void draw_crosshair_eye(uint8_t *fb, int cx, int cy, int r = 12)
    {
        // Outer ring
        for (int y = cy - r; y <= cy + r; y++)
        {
            for (int x = cx - r; x <= cx + r; x++)
            {
                int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
                if (d2 <= r * r && d2 >= (r - 2) * (r - 2))
                    set_pixel(fb, x, y, true);
            }
        }
        // Crosshair lines & center dot
        draw_line(fb, cx - r - 3, cy, cx + r + 3, cy, 2, true);
        draw_line(fb, cx, cy - r - 3, cx, cy + r + 3, 2, true);
        fill_circle(fb, cx, cy, 3, true);
    }

    // ================= MASTER ANIMATED RENDERER =================
    static void render(uint8_t *fb, FacePreset preset, int ox, int oy, bool blink, uint32_t tick)
    {
        memset(fb, 0, (W * H) / 8);

        int bounce = ((tick / 6) % 2 == 0) ? 0 : -2;
        int pulse = ((tick / 8) % 2 == 0) ? 0 : 1;

        const int lx = 38 + ox;
        const int rx = 90 + ox;
        const int ey = 28 + oy;
        const int my = 47 + oy;

        switch (preset)
        {
        case FacePreset::NORMAL:
        {
            int h = blink ? 4 : 24;
            fill_round_rect(fb, lx - 12, ey - h / 2, 24, h, blink ? 1 : 6, true);
            fill_round_rect(fb, rx - 12, ey - h / 2, 24, h, blink ? 1 : 6, true);
            break;
        }
        case FacePreset::HAPPY_ARCH:
            draw_happy_arch(fb, lx, ey + 5 + bounce, 13, 4);
            draw_happy_arch(fb, rx, ey + 5 + bounce, 13, 4);
            draw_smile_u(fb, 64 + ox, my - 3 + bounce, 7);
            break;

        case FacePreset::HAPPY_CHEVRON:
            draw_chevron_eye(fb, lx, ey + bounce, true);
            draw_chevron_eye(fb, rx, ey + bounce, false);
            draw_open_d_smile(fb, 64 + ox, my - 4 + bounce, 8);
            break;

        case FacePreset::GRIN_TEETH:
            draw_happy_arch(fb, lx, ey + 4 + bounce, 12, 4);
            draw_happy_arch(fb, rx, ey + 4 + bounce, 12, 4);
            draw_teeth_mouth(fb, 64 + ox, my - 4 + bounce, 30, 10);
            break;

        case FacePreset::LOVE_HEART:
            draw_heart_eye(fb, lx, ey + bounce, pulse);
            draw_heart_eye(fb, rx, ey + bounce, pulse);
            draw_open_d_smile(fb, 64 + ox, my - 3, 7);
            break;

        case FacePreset::STAR_EYES:
            draw_star_eye(fb, lx, ey + bounce, pulse);
            draw_star_eye(fb, rx, ey + bounce, pulse);
            fill_circle(fb, 64 + ox, my + 2, 4 + pulse, true);
            break;

        case FacePreset::SURPRISED_WIDE:
            fill_circle(fb, lx, ey, 14, true);
            fill_circle(fb, rx, ey, 14, true);
            fill_circle(fb, lx, ey, 5 - pulse, false);
            fill_circle(fb, rx, ey, 5 - pulse, false);
            fill_circle(fb, 64 + ox, my + 3, 4, true);
            break;

        case FacePreset::DIZZY_SPIRAL:
        {
            float spin = (tick % 32) * (2.0f * M_PI / 32.0f);
            draw_spiral_eye(fb, lx, ey, spin);
            draw_spiral_eye(fb, rx, ey, -spin);
            draw_w_mouth(fb, 64 + ox, my);
            break;
        }
        case FacePreset::DIZZY_X:
            draw_x_eye(fb, lx, ey, 9);
            draw_x_eye(fb, rx, ey, 9);
            fill_round_rect(fb, 56 + ox, my + 1, 16, 3, 1, true);
            break;

        case FacePreset::ANGRY_FURROW:
            fill_round_rect(fb, lx - 12, ey - 10, 24, 22, 5, true);
            fill_round_rect(fb, rx - 12, ey - 10, 24, 22, 5, true);
            for (int i = 0; i < 26; i++)
            {
                draw_line(fb, lx - 13 + i, ey - 12, lx - 13 + i, ey - 12 + (i * 10) / 26, 1, false);
                draw_line(fb, rx + 13 - i, ey - 12, rx + 13 - i, ey - 12 + (i * 10) / 26, 1, false);
            }
            draw_frown(fb, 64 + ox, my + 6, 7);
            break;

        case FacePreset::ANGRY_GRIT:
            fill_round_rect(fb, lx - 12, ey - 10, 24, 20, 4, true);
            fill_round_rect(fb, rx - 12, ey - 10, 24, 20, 4, true);
            for (int i = 0; i < 26; i++)
            {
                draw_line(fb, lx - 13 + i, ey - 12, lx - 13 + i, ey - 12 + (i * 11) / 26, 1, false);
                draw_line(fb, rx + 13 - i, ey - 12, rx + 13 - i, ey - 12 + (i * 11) / 26, 1, false);
            }
            draw_teeth_mouth(fb, 64 + ox, my - 3, 26, 9);
            break;
        case FacePreset::UPSET_SAD:
            fill_round_rect(fb, lx - 12, ey - 10, 24, 22, 6, true);
            fill_round_rect(fb, rx - 12, ey - 10, 24, 22, 6, true);
            for (int i = 0; i < 26; i++)
            {
                draw_line(fb, lx + 13 - i, ey - 12, lx + 13 - i, ey - 12 + (i * 10) / 26, 1, false);
                draw_line(fb, rx - 13 + i, ey - 12, rx - 13 + i, ey - 12 + (i * 10) / 26, 1, false);
            }
            draw_frown(fb, 64 + ox, my + 6, 8);
            break;
        case FacePreset::CRYING_TEARS:
        {
            fill_round_rect(fb, lx - 12, ey - 8, 24, 18, 5, true);
            fill_round_rect(fb, rx - 12, ey - 8, 24, 18, 5, true);
            for (int i = 0; i < 26; i++)
            {
                draw_line(fb, lx + 13 - i, ey - 10, lx + 13 - i, ey - 10 + (i * 8) / 26, 1, false);
                draw_line(fb, rx - 13 + i, ey - 10, rx - 13 + i, ey - 10 + (i * 8) / 26, 1, false);
            }
            // Animated falling teardrops
            int drop_y = (tick % 14);
            fill_round_rect(fb, lx - 8, ey + 10 + drop_y, 4, 6, 1, true);
            fill_round_rect(fb, rx + 4, ey + 10 + ((drop_y + 7) % 14), 4, 6, 1, true);
            draw_frown(fb, 64 + ox, my + 7, 6);
            break;
        }
        case FacePreset::SHY_BLUSH:
            fill_round_rect(fb, lx - 10, ey - 8, 20, 18, 8, true);
            fill_round_rect(fb, rx - 10, ey - 8, 20, 18, 8, true);
            draw_line(fb, lx - 16, ey + 13, lx - 12, ey + 17, 1, true);
            draw_line(fb, lx - 11, ey + 13, lx - 7, ey + 17, 1, true);
            draw_line(fb, rx + 7, ey + 13, rx + 11, ey + 17, 1, true);
            draw_line(fb, rx + 12, ey + 13, rx + 16, ey + 17, 1, true);
            draw_w_mouth(fb, 64 + ox, my - 1);
            break;
        case FacePreset::SLEEPY_HALF:
            fill_round_rect(fb, lx - 12, ey, 24, 11, 4, true);
            fill_round_rect(fb, rx - 12, ey, 24, 11, 4, true);
            fill_circle(fb, 64 + ox, my + 2, 3, true);
            break;
        case FacePreset::CONFUSED:
            fill_circle(fb, lx, ey, 12, true);
            fill_round_rect(fb, rx - 11, ey - 4, 22, 9, 3, true);
            draw_line(fb, 55 + ox, my + 3, 73 + ox, my - 1, 2, true);
            break;
        case FacePreset::SHOOTING_GUN:
        {
            // Recoil kick offset synced to tick
            int kick_y = ((tick / 3) % 2 == 0) ? -3 : 0;
            draw_crosshair_eye(fb, lx, ey + kick_y, 11);
            draw_crosshair_eye(fb, rx, ey + kick_y, 11);
            // Determined smirk + muzzle flash spark on beat
            draw_line(fb, 54 + ox, my + 2, 74 + ox, my - 1, 2, true);
            if ((tick / 3) % 2 == 0)
            {
                draw_star_eye(fb, 116, 48, 0); // Mini muzzle flash spark in corner
            }
            break;
        }
        default:
            break;
        }
    }
};