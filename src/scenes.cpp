#include "scenes.h"

#include <math.h>

namespace {
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
}

constexpr uint16_t deepBlue = rgb(17, 35, 95);
constexpr uint16_t azure = rgb(55, 142, 255);
constexpr uint16_t cyan = rgb(20, 245, 230);
constexpr uint16_t aqua = rgb(7, 98, 122);
constexpr uint16_t violet = rgb(154, 92, 255);
constexpr uint16_t magenta = rgb(242, 52, 173);
constexpr uint16_t wine = rgb(120, 18, 92);
constexpr uint16_t white = rgb(213, 252, 255);
constexpr uint16_t gold = rgb(255, 192, 57);
constexpr uint16_t orange = rgb(238, 92, 35);
constexpr uint16_t mint = rgb(83, 255, 163);
constexpr int center = 56;

float cycle(double time, double seconds) {
    return fmod(time, seconds) / seconds;
}

void spark(TFT_eSprite& g, int x, int y, uint16_t color) {
    g.drawFastHLine(x - 1, y, 3, color);
    g.drawFastVLine(x, y - 1, 3, color);
    g.drawPixel(x, y, white);
}

void stars(TFT_eSprite& g, double t, int count) {
    const float pulse = cycle(t, 3.5) * 2 * PI;
    for (int i = 0; i < count; ++i) {
        const int x = 21 + (i * 17) % 71;
        const int y = 7 + (i * i * 11 + i * 13) % 54;
        if (i % 7 == 0 && sinf(pulse + i) > 0.5f) spark(g, x, y, azure);
        else g.drawPixel(x, y, i % 4 ? deepBlue : azure);
    }
}

void saturn(TFT_eSprite& g, double t) {
    stars(g, t, 26);
    const int y = 34 + lroundf(3 * sinf(cycle(t, 5) * 2 * PI));
    for (int layer = 0; layer < 3; ++layer) {
        const int rx = 34 - layer * 4;
        const int ry = 10 - layer * 2;
        g.drawEllipse(center, y, rx, ry, layer == 1 ? orange : gold);
    }
    g.fillCircle(center, y, 16, rgb(101, 43, 64));
    g.fillCircle(center - 3, y - 3, 13, rgb(188, 83, 64));
    for (int band = -11; band < 12; band += 4) {
        const int span = sqrtf(225 - band * band);
        g.drawFastHLine(center - span, y + band, span + span / 2, band % 3 ? orange : gold);
    }
    g.drawCircle(center, y, 16, orange);
    // Redraw only the near half of the rings across the planet.
    for (int layer = 0; layer < 3; ++layer) {
        int previous = y;
        for (int x = -33; x <= 33; ++x) {
            const float u = static_cast<float>(x) / (34 - 4 * layer);
            if (fabsf(u) > 1) continue;
            const int next = y + lroundf((10 - 2 * layer) * sqrtf(1 - u * u));
            if (x > -(34 - 4 * layer)) g.drawLine(center + x - 1, previous, center + x, next, layer == 1 ? orange : gold);
            previous = next;
        }
    }
    const float orbit = cycle(t, 7.5) * 2 * PI;
    const int mx = center + lroundf(28 * cosf(orbit));
    const int my = y + lroundf(24 * sinf(orbit));
    g.fillCircle(mx, my, 2, white);
}

void jellyfish(TFT_eSprite& g, double t) {
    const float wave = cycle(t, 3.1) * 2 * PI;
    for (int i = 0; i < 11; ++i) {
        const int y = 64 - 55 * cycle(t + i * 0.77, 8.1 + i % 3);
        g.drawPixel(26 + (i * 21) % 62, y, i % 3 ? aqua : cyan);
    }
    for (int n = 0; n < 2; ++n) {
        const float pulse = wave + n * 2.2f;
        const int x = (n ? 75 : 45) + lroundf(4 * sinf(pulse));
        const int y = (n ? 27 : 33) + lroundf(5 * cosf(pulse));
        const int width = (n ? 10 : 15) + lroundf(2 * sinf(pulse));
        const uint16_t edge = n ? violet : cyan;
        for (int thread = -2; thread <= 2; ++thread) {
            int px = x + thread * 4;
            for (int dy = 0; dy < (n ? 17 : 23); dy += 3) {
                const int nx = x + thread * 4 + lroundf(4 * sinf(pulse - 0.29f * dy + thread));
                g.drawLine(px, y + dy, nx, y + dy + 3, dy < 12 ? edge : (n ? wine : aqua));
                px = nx;
            }
        }
        g.fillEllipse(x, y, width, n ? 6 : 9, n ? wine : aqua);
        g.drawEllipse(x, y, width, n ? 6 : 9, edge);
        g.drawLine(x - width / 2, y - 3, x + width / 2, y - 3, white);
        g.drawEllipse(x, y + 3, width - 3, 3, edge);
    }
}

void portal(TFT_eSprite& g, double t) {
    stars(g, t, 11);
    const float turn = cycle(t, 6.0) * 2 * PI;
    for (int ring = 0; ring < 4; ++ring) {
        const float growth = cycle(t + ring * 0.52, 2.08);
        const int rx = 5 + lroundf(growth * 25);
        const int ry = 4 + lroundf(growth * 21);
        const uint16_t color = ring % 2 ? violet : cyan;
        const float start = turn * (ring % 2 ? -1 : 1) + ring;
        for (int arc = 0; arc < 21; ++arc) {
            if (arc % 7 == 0) continue;
            const float a = start + arc * 0.30f;
            const float b = a + 0.31f;
            g.drawLine(center + lroundf(rx * cosf(a)), 35 + lroundf(ry * sinf(a)),
                       center + lroundf(rx * cosf(b)), 35 + lroundf(ry * sinf(b)), color);
        }
    }
    const int dx = 4 + lroundf(3 * sinf(turn));
    g.fillTriangle(center, 28, center - dx, 35, center + dx, 35, white);
    g.fillTriangle(center, 42, center - dx, 35, center + dx, 35, magenta);
}

void fireworks(TFT_eSprite& g, double t) {
    const uint16_t colors[] = {gold, magenta, cyan};
    for (int burst = 0; burst < 3; ++burst) {
        const float age = cycle(t + burst * 0.9, 2.7);
        const int x = 35 + burst * 21;
        const int y = 21 + (burst % 2) * 8;
        if (age < 0.24f) {
            const int tip = 63 - lroundf((63 - y) * age / 0.24f);
            g.drawFastVLine(x, tip, 5, colors[burst]);
            g.drawPixel(x, tip, white);
            continue;
        }
        const float p = (age - 0.24f) / 0.76f;
        const float radius = 16 * p * (2 - p);
        for (int arm = 0; arm < 13; ++arm) {
            const float a = 2 * PI * arm / 13 + burst;
            const int dx = lroundf(radius * cosf(a));
            const int dy = lroundf(radius * sinf(a) + 8 * p * p);
            if (p > 0.76f && arm % 2) continue;
            g.drawLine(x + dx * 4 / 5, y + dy * 4 / 5, x + dx, y + dy, colors[burst]);
            if (p < 0.46f) g.drawPixel(x + dx, y + dy, white);
        }
    }
}

void rainCity(TFT_eSprite& g, double t) {
    constexpr int ground = 57;
    constexpr int heights[] = {17, 26, 19, 34, 27, 20, 28, 15};
    for (int b = 0; b < 8; ++b) {
        const int x = 20 + 9 * b;
        const int top = ground - heights[b];
        g.fillRect(x, top, 8, heights[b], rgb(13, 16, 44));
        g.drawFastVLine(x, top, heights[b], b % 2 ? wine : aqua);
        g.drawFastHLine(x, top, 8, b % 2 ? magenta : azure);
        for (int y = top + 4; y < ground - 2; y += 4) {
            g.drawFastHLine(x + 2 + (y % 3), y, 2, (b + y) % 3 ? azure : gold);
        }
        if (b == 3 || b == 6) g.drawFastVLine(x + 4, top - 5, 5, cyan);
    }
    for (int i = 0; i < 17; ++i) {
        const int x = 21 + (i * 19) % 69;
        const int y = 9 + 44 * cycle(t + i * 0.37, 0.65 + 0.14 * (i % 3));
        g.drawLine(x, y, x - 2, y + 4, i % 5 ? aqua : cyan);
    }
    const int train = 22 + 53 * cycle(t, 2.9);
    g.drawFastHLine(20, ground, 72, wine);
    g.drawFastHLine(train, ground - 1, 15, magenta);
    g.drawFastHLine(train, ground + 3, 12, rgb(71, 25, 106));
    g.drawPixel(train + 14, ground - 1, white);
}

void moonrise(TFT_eSprite& g, double t) {
    stars(g, t, 22);
    const float drift = sinf(cycle(t, 8) * 2 * PI);
    const int moonY = 26 - lroundf(6 * drift);
    g.fillCircle(65, moonY, 12, rgb(226, 194, 149));
    g.fillCircle(70, moonY - 3, 11, TFT_BLACK);
    g.fillTriangle(20, 56, 41, 29, 65, 56, deepBlue);
    g.fillTriangle(43, 56, 72, 37, 93, 56, rgb(14, 54, 94));
    g.drawLine(20, 56, 41, 29, violet);
    g.drawLine(41, 29, 53, 43, azure);
    g.drawLine(52, 50, 72, 37, azure);
    g.drawLine(72, 37, 93, 56, cyan);
    for (int i = 0; i < 5; ++i) {
        const int width = 7 + 2 * i;
        const int x = 61 + lroundf(3 * sinf(drift + i));
        g.drawFastHLine(x - width / 2, 58 + i * 2, width, i % 2 ? aqua : azure);
    }
}

void rocket(TFT_eSprite& g, double t) {
    const float p = cycle(t, 4.7);
    const int y = 51 - lroundf(33 * p * p);
    const int x = center + lroundf(3 * sinf(2 * PI * p));
    stars(g, t, 26);
    const int flame = 5 + lroundf(4 * cycle(t, 0.11));
    g.fillTriangle(x - 3, y + 7, x + 3, y + 7, x, y + 8 + flame, orange);
    g.fillTriangle(x - 2, y + 7, x + 2, y + 7, x, y + 11, gold);
    for (int i = 0; i < 11; ++i) {
        const float age = cycle(t + i * 0.19, 1.05);
        const int sx = x + lroundf(((i * 13) % 17 - 8) * age);
        const int sy = y + 14 + lroundf(18 * age);
        if (sy < 68) g.drawPixel(sx, sy, age < 0.55f ? gold : wine);
    }
    g.fillTriangle(x - 4, y + 1, x - 9, y + 8, x - 4, y + 7, magenta);
    g.fillTriangle(x + 4, y + 1, x + 9, y + 8, x + 4, y + 7, magenta);
    g.fillTriangle(x - 4, y - 6, x, y - 13, x + 4, y - 6, magenta);
    g.fillRect(x - 4, y - 6, 9, 14, white);
    g.drawFastVLine(x + 3, y - 5, 12, azure);
    g.fillCircle(x, y, 2, deepBlue);
    g.drawPixel(x - 1, y - 1, cyan);
}

void butterfly(TFT_eSprite& g, double t) {
    const float flight = cycle(t, 6) * 2 * PI;
    const int x = center + lroundf(9 * sinf(flight));
    const int y = 35 + lroundf(5 * cosf(flight));
    const int span = 9 + lroundf(12 * fabsf(cosf(cycle(t, 0.64) * PI)));
    for (int side : {-1, 1}) {
        const int tip = x + side * span;
        const int knee = x + side * span * 2 / 3;
        g.fillTriangle(x, y + 1, knee, y - 17, tip, y - 11, wine);
        g.fillTriangle(x, y + 1, tip, y - 11, tip, y + 1, wine);
        g.fillTriangle(x, y + 1, tip, y + 1, knee, y + 14, deepBlue);
        g.drawLine(x, y + 1, knee, y - 17, violet);
        g.drawLine(knee, y - 17, tip, y - 11, magenta);
        g.drawLine(tip, y - 11, tip, y + 1, magenta);
        g.drawLine(tip, y + 1, knee, y + 14, cyan);
        g.drawLine(knee, y + 14, x, y + 6, azure);
        g.drawLine(x, y + 2, tip, y - 7, violet);
        g.drawLine(x, y + 4, knee, y + 8, cyan);
        g.drawLine(x, y - 5, x + side * 5, y - 12, white);
        g.drawPixel(knee, y - 7, white);
    }
    g.drawFastVLine(x, y - 6, 15, white);
    for (int i = 0; i < 9; ++i) {
        const float age = cycle(t + i * 0.53, 3.2);
        const int sx = 25 + (i * 17) % 61;
        const int sy = 61 - 47 * age;
        if (age < 0.35f && i % 3 == 0) spark(g, sx, sy, magenta);
        else g.drawPixel(sx, sy, violet);
    }
}

void lotus(TFT_eSprite& g, double t) {
    const float pulse = cycle(t, 4.5) * 2 * PI;
    const int open = 15 + lroundf(6 * sinf(pulse));
    for (int i = 0; i < 3; ++i) {
        const int width = 7 + lroundf(20 * cycle(t + i * 1.4, 4.2));
        g.drawEllipse(center, 57, width, 2 + width / 8, i == 1 ? cyan : aqua);
    }
    g.drawFastVLine(center, 41, 15, mint);
    g.fillTriangle(center, 53, 37, 46, 48, 53, aqua);
    g.fillTriangle(center, 54, 73, 46, 66, 53, mint);
    for (int side : {-1, 1}) {
        const int x = center + side * open;
        g.fillTriangle(center, 44, x, 27, x, 36, wine);
        g.drawLine(center, 44, x, 27, magenta);
        g.drawLine(x, 27, x, 36, violet);
        g.drawLine(x, 36, center, 44, magenta);
        g.fillTriangle(center, 43, center + side * 9, 22, center + side * 10, 34, magenta);
    }
    g.fillTriangle(center - 6, 35, center, 20, center + 6, 35, rgb(250, 132, 173));
    g.fillTriangle(center - 6, 35, center + 6, 35, center, 44, magenta);
    g.drawFastVLine(center, 26, 10, gold);
    for (int i = 0; i < 5; ++i) {
        const int x = 36 + (i * 23) % 41;
        const int y = 38 - 26 * cycle(t + i * 0.73, 4.1);
        g.drawPixel(x, y, i % 2 ? gold : white);
    }
}
}  // namespace

namespace scenes {
namespace {
using Draw = void (*)(TFT_eSprite&, double);
struct Entry { const char* label; Draw draw; };
constexpr Entry entries[] = {
    {"aquarium", nullptr},
    {"saturn", saturn},
    {"jellyfish", jellyfish},
    {"portal", portal},
    {"fireworks", fireworks},
    {"rain_city", rainCity},
    {"moonrise", moonrise},
    {"rocket", rocket},
    {"butterfly", butterfly},
    {"lotus", lotus},
};
static_assert(sizeof(entries) / sizeof(entries[0]) == Count, "Scene table must match its IDs");
}  // namespace

const char* name(Id id) { return entries[id].label; }

void draw(TFT_eSprite& canvas, Id id, double seconds) {
    if (const Draw render = entries[id].draw) {
        canvas.fillSprite(TFT_BLACK);
        render(canvas, seconds);
    }
}
}
