#pragma once
#include "renderer.hpp"
#include "journey.hpp"
using namespace train;
constexpr unsigned ivory = 0xfaf2de, amber = 0xf3b766, ink = 0x0b171a, muted = 0xa5b6b4, sea = 0x79ccbe,
                   divider = 0x34484a, panel = 0x122326, red = 0xff967a;
inline float wrap(float x, float period) {
    return x - floorf(x / period) * period;
}
inline float random01(int i) {
    unsigned u = i * 0x9e3779b9u;
    u = (u ^ (u >> 16)) * 0x7feb352du;
    return (u ^ (u >> 15)) / 4294967296.f;
}
struct Camera {
    float x, y, z, horizon, focal;
    Pt project(float X, float Y, float Z) const {
        float k = focal / (Z - z);
        return {720 + (X - x) * k, horizon + (Y - y) * k};
    }
};
struct Scene {
    Renderer &r;
    float clock = 0, scroll = 0, zoom = 0;
    static constexpr float insideRatio = .5f;
    static Area inside(int part) {
        return {0,
                part == 0   ? 0.f
                : part == 1 ? .365f
                            : .703f,
                1,
                part == 0   ? .363f
                : part == 1 ? .334f
                            : .296f};
    }
    float railX = 0, width = 0, baseY = 0;
    bool lamp = true;
    void forestStrip(float pos, float ground, float w, float h, float alpha) {
        float start = -wrap(pos, w);
        for (float x = start; x < 1441; x += w)
            r.sprite(Renderer::Trees, {x - 2, ground - h, w + 4, h}, {}, {0xffffff, alpha});
    }
    void actor(float x, float bottom, float tall, int frame, int dir) {
        float w = tall * .75f;
        r.glow(x, bottom - 3, w * 1.32f, 28, {0x000000, .93f});
        r.sprite(Renderer::Walk, {x - w * .5f, bottom - tall, w, tall},
                 {frame * .25f + (dir < 0 ? .25f : 0), 0, dir * .25f, 1});
    }
    void grade(float fade = .86f) {
        r.rect(0, 0, 1440, 900, {0x020b0e, .72f}, 7);
        r.rect(0, 0, 1440, 215, {0x040e11, fade}, 4, 0, {0, 1, 1, -1});
        r.rect(0, 647, 1440, 253, {0x040c0f, fade}, 4);
        r.rect(0, 0, 1440, 900, {0x0c0602, .058f}, 6);
    }
    static Area car(int i) {
        return {0,
                i == 0   ? 0.f
                : i == 1 ? 321 / 887.f
                         : 609 / 887.f,
                1,
                i == 0   ? 318 / 887.f
                : i == 1 ? 285 / 887.f
                         : 278 / 887.f};
    }
    static Area face(int i) {
        return {(i % 3) / 3.f + .002f, (i / 3) * .5f + .002f, 1 / 3.f - .004f, .496f};
    }
    void particles(float h, bool rain) {
        if (rain) {
            for (int i = 0; i < 420; i++) {
                float f = random01(i + 12), t = clock * (.7f + .7f * f);
                float x = wrap(random01(i + 121) * 1530 - t * 254, 1530),
                      y = wrap(random01(i + 93) * (h + 50) + t * 820, h + 50) - 40;
                r.line(x, y, x - 4 - 5 * f, y + 13 + 16 * f, .7 + f * .6, {0xc5edff, .13f + .21f * f});
            }
            if (wrap(clock, 12) < .09f)
                r.rect(0, 0, 1440, h, {0xe4faff, .17});
        } else
            for (int i = 0; i < 75; i++) {
                float x =
                    wrap(random01(i + 102) * 1440 - clock * (8 + random01(i) * 15) - scroll * .09f, 1440);
                float y = wrap(random01(i + 40) * h - clock * 7 + 6 * sinf(clock + i), h);
                r.glow(x, y, 4 + i % 6, 4 + i % 6, {0xffdc98, .24f + .24f * sinf(clock * .7f + i)});
            }
    }
    void catenary(Camera cam, float depth, float base, float step) {
        float k = cam.focal / (depth - cam.z);
        int lo = floorf((cam.x - 740 / k) / step), hi = ceilf((cam.x + 740 / k) / step);
        for (int i = lo; i <= hi; i++) {
            float x = i * step;
            auto a = cam.project(x, base, depth);
            {
                float ht = (300 + random01(i) * 25) * k, top = a.y - ht;
                r.rect(a.x - 4 * k, top, 8 * k, ht, 0x233233);
                r.rect(a.x - 35 * k, top + 15 * k, 70 * k, 6 * k, 0x1d292a);
                for (int j = -1; j <= 1; j += 2) {
                    float px = a.x + 28 * k * j, py = top + 10 * k;
                    r.rect(px - 3 * k, py - 3 * k, 6 * k, 10 * k, 0x15292b);
                    float ny = cam.project(x + step, base, depth).y - (290 + random01(i + 1) * 25) * k;
                    for (int s = 0; s < 12; s++) {
                        auto cable = [&](float f) { return py + (ny - py) * f + f * (1 - f) * 135 * k; };
                        r.line(px + step * k * s / 12, cable(s / 12.f), px + step * k * (s + 1) / 12,
                               cable((s + 1) / 12.f), 1.7 * k, {0x142123, .85});
                    }
                }
            }
        }
    }
    void landscape(const Game &g) {

        float t = clock;
        bool moving = g.mode == Running && !g.paused;
        float base = 672, camPush = zoom * 56 + 3 * sinf(t * .6f);
        Camera cam{scroll, 0, camPush, base - 180, 900};
        base = cam.project(0, 180, 900).y;
        float h = 900;
        float night = clamp(float((g.minutes - 1010) / 180.), 0.f, 1.f);
        float rain = clamp(float(std::min(g.km - 44, 121 - g.km) / 7.), 0.f, 1.f);
        int bg = g.km < 55 ? Renderer::City : g.km < 119 ? Renderer::Forest : Renderer::Alps;

        float bh = 775, bw = bh * 2.39;
        float u = .5f + .48f * sinf(scroll * .0003f + .82f);
        float shift = (bw - 1440) * u;
        auto backdrop = [&](int id, float opacity) {
            float factor = 1 + cam.z / 5000;
            r.sprite(id, {-shift - 720 * (factor - 1), -10 - 210 * (factor - 1), bw * factor, bh * factor},
                     {}, {0xffffff, opacity});
        };
        backdrop(bg, 1);
        if (g.km > 48 && g.km < 55)
            backdrop(Renderer::Forest, (g.km - 48) / 7);
        if (g.km > 112 && g.km < 119)
            backdrop(Renderer::Alps, (g.km - 112) / 7);
        r.rect(0, 0, 1440, h, {0x0a1d38, night * .63f});
        r.rect(0, 0, 1440, h, {0x162b32, rain * .24f});
        r.rect(0, base - 255, 1440, 300, {0xd7e7df, .25f}, 3);
        forestStrip(scroll * .31f, base + 18, 1170, bg == Renderer::City ? 132 : 258, .9);
        catenary(cam, 1230, 255, 1020);
        r.rect(0, base - 62, 1440, 100, {0x162522, .86}, 4);
        r.rect(0, base + 5, 1440, 300, 0x111b1c);
        // The ballast, sleepers and bridge deck occupy different depths.
        for (int j = 0; j < 3; j++) {
            float z = 890 - j * 68, step = 44 + j * 22;
            float y = cam.project(0, 189, z).y;
            int first = floor((cam.x - 1000) / step);
            for (int i = first; i < first + 58; i++) {
                auto a = cam.project(i * step, 189, z), b = cam.project(i * step + 25, 189, z - 38);
                if (a.x > 1460 || a.x < -40)
                    continue;
                r.quad(a, {a.x + 19, a.y}, b, {b.x - 19, b.y}, Color(j ? 0x243030 : 0x65574a, .7f));
                if (j == 2)
                    r.line(a.x, y, a.x + 12, y + 10 + random01(i) * 32, 5, 0x263331);
            }
        }
        // Railbed gravel stays locked to the track as the camera moves.
        for (int i = 0; i < 540; i++) {
            float px = wrap(random01(i + 703) * 1536 - scroll, 1536) - 36;
            float py = base + 7 + random01(i + 379) * 43;
            r.line(px, py, px + 4 + random01(i) * 12, py - 2, 2 + random01(i + 374) * 4,
                   {i % 2 ? 0x081211u : 0x62594cu, .56f});
        }
        r.rect(0, base - 2, 1440, 6, 0x4e4e48);
        r.rect(0, base - 2, 1440, 1.5, 0xc3a579);
        float w = width;
        int cars = 3 + __builtin_popcount((unsigned)(g.gear & 24));

        float nose = railX;
        baseY = base;
        float bob = moving ? sinf(t * 12) * .7f : 0;
        float stack = nose - w * .65f;
        for (int i = 0; i < 29; i++) {
            float f = wrap(t * .37f + i / 29.f, 1);
            float x = stack - f * (moving ? 370 : 90) + sinf(4 * f + i) * 9;
            float y = base - .17 * w - f * 120 + 8 * sinf(i * 5 + f * 3);
            float size = 35 + f * 180;
            r.glow(x, y, size * 1.5, size, {0x252b28, (1 - f) * .23f});
        }
        for (int i = cars - 1; i >= 0; --i) {
            int part = i < 3 ? i : ((i == 3 && g.flag(g.gear, 3)) ? 1 : 2);
            auto uv = car(part);
            float ch = w * uv.h * .5f, x = nose - w * (i + 1) + i * .022f * w, y = base - ch + bob;
            if (x > 1460 || x + w < -20)
                continue;
            r.sprite(Renderer::Cars, {x, y, w, ch}, uv, {0xffffff, 1 - zoom});
            if (zoom > 0) {
                auto in = inside(part);
                float height = w * in.h * insideRatio;
                r.sprite(Renderer::Inside, {x, base - height + bob, w, height}, in, {0xffffff, zoom});
                for (int j = 0; j < 4; j++)
                    r.glow(x + w * (.17f + .22f * j), base - height * .58f, w * .31f, height * .95f,
                           {0xffad43, (.13f + .03f * sinf(2 * t + i + j)) * zoom});
            }
            if (part == 1 && zoom < .4)
                for (int j = 0; j < 9; j++)
                    r.glow(x + w * (.154f + j * .09f), y + ch * .4, w * .14, ch * .87,
                           {0xffac37, .11f + night * .28f + .025f * sinf(i + j + t * 2)});
            if (moving && zoom < .35f) {
                float angle = scroll / (w * .018f);
                for (float ax : {.141f, .222f, .778f, .858f}) {
                    float cx = x + w * ax, cy = base - w * .018f;
                    r.line(cx, cy, cx + cosf(angle) * w * .012f, cy + sinf(angle) * w * .012f, 2,
                           {0xb6a18d, .55f});
                }
            }
            if (i > 2 && zoom < .4)
                r.label(part == 1 ? "餐 车" : "维 修", x + w * .5, y + ch * .68, 13, ivory, 1, .5);
        }
        if (lamp) {
            float head = nose - w * .055f, lightY = base - w * .11f;
            r.glow(head, lightY, w * .34, w * .33, {0xff9c38, .56});
            r.glow(head, lightY, 43, 48, {0xffecaa, .85});
            r.quad({head, lightY - 3}, {head + 430, lightY - 54}, {head + 430, lightY + 85},
                   {head, lightY + 6}, {0xffdfa1, .15f + .15f * night}, 0, 5, {1, 0, -1, 1});
        }
        // Foreground fencing races past the tracking camera.
        for (int i = -1; i < 10; i++) {
            float x = i * 200 - wrap(scroll * 1.65f, 200);
            float y = base + 49;
            r.rect(x, y - 19, 10, 100, 0x081213);
            r.line(x, y, x + 200, y, 5, 0x0a1415);
            r.line(x, y + 24, x + 200, y + 24, 3, 0x060e0f);
        }
        forestStrip(scroll * 1.72f, 975, 1370, 320, .97);
        {
            float f = clamp(1.f - float(g.lead()) / 43, 0.f, 1.f);
            r.rect(-80, -20, 200 + 1850 * f, 1000, {0xe2efec, .85f * f}, 3);
        }
        particles(h, rain > .35);
        grade();
    }
};
