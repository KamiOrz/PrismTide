#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <esp_timer.h>
#include <math.h>
#include "scenes.h"

namespace {
constexpr int kScreen = 240;
constexpr int kSceneWidth = 112;
constexpr int kSceneHeight = 72;
constexpr int kFrameUs = 33333;
constexpr int kBoostPin = 21;
constexpr int kBacklightPin = 13;
constexpr int kBootPin = 0;
constexpr int kVolumeDownPin = 39;

TFT_eSPI lcd;
TFT_eSprite scene(&lcd);
TFT_eSprite frame(&lcd);
Preferences preferences;

bool singleFace = true;
bool flipPyramid = false;
uint8_t singleRotation = 0;
scenes::Id activeScene = scenes::Aquarium;
uint64_t sceneStartedAt;

struct Button {
    explicit Button(uint8_t gpio) : pin(gpio) {}

    const uint8_t pin;
    bool stable = HIGH;
    bool last = HIGH;
    uint32_t changedAt = 0;

    bool changed(uint32_t now) {
        const bool reading = digitalRead(pin);
        if (reading != last) {
            last = reading;
            changedAt = now;
        }
        if (reading == stable || now - changedAt < 35) return false;
        stable = reading;
        return true;
    }
};

Button boot{kBootPin};
Button volumeDown{kVolumeDownPin};

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
}

struct Palette {
    uint16_t glow;
    uint16_t shade;
    uint16_t body;
    uint16_t light;
};

constexpr Palette cyan{rgb(0, 62, 79), rgb(3, 115, 136), rgb(9, 204, 219), rgb(177, 255, 253)};
constexpr Palette pink{rgb(79, 9, 49), rgb(143, 14, 88), rgb(248, 49, 157), rgb(255, 200, 226)};
constexpr Palette blue{rgb(8, 27, 93), rgb(27, 70, 168), rgb(88, 147, 255), rgb(193, 226, 255)};

void drawFish(int x, int y, int direction, float scale, float facing, float phase, const Palette& color) {
    const auto px = [=](float offset) { return x + lroundf(offset * scale * facing) * direction; };
    const auto py = [=](float offset) { return y + lroundf(offset * scale); };
    const int wag = lroundf(2.5f * sinf(phase));
    const int tail = px(-20 + 2 * cosf(phase));
    const int upper = py(-7 + wag);
    const int lower = py(7 + wag);

    scene.fillTriangle(px(-6), y, tail, upper, tail, lower, color.glow);
    scene.drawLine(px(-8), y, tail, upper, color.body);
    scene.drawLine(px(-8), y, tail, lower, color.body);
    scene.drawLine(px(-8), y, tail, py(wag), color.shade);
    scene.drawLine(tail, upper, px(-16), py(wag), color.shade);
    scene.drawLine(px(-16), py(wag), tail, lower, color.shade);

    scene.fillTriangle(px(-8), py(-3), px(-6), py(-10), px(4), py(-4), color.shade);
    scene.drawLine(px(-6), py(-10), px(2), py(-5), color.body);
    scene.fillTriangle(px(-3), py(3), px(-8), py(10), px(5), py(4), color.shade);
    scene.drawLine(px(-8), py(10), px(3), py(5), color.body);
    const int width = max(2L, lroundf(11 * scale * facing));
    const int height = max(2L, lroundf(5 * scale));
    scene.fillEllipse(x, y, width + 1, height + 1, color.glow);
    scene.fillEllipse(x, y, width, height, color.shade);
    scene.drawEllipse(x, y, width, height, color.body);
    scene.drawLine(px(-7), py(1), px(2), py(1), color.body);
    scene.drawLine(px(-5), py(-2), px(3), py(-2), color.light);
    scene.drawLine(px(3), py(3), px(5), py(1), color.body);
    scene.drawPixel(px(7), py(-1), color.light);
    scene.drawPixel(px(9), y, color.body);
}

void drawPlants(double t, int rootX, int stems, const Palette& color) {
    constexpr int rootY = 64;
    for (int i = 0; i < stems; ++i) {
        const int x = rootX + 2 * i;
        const int h = 7 + (i * 9) % 13;
        const int bend = lround(3 * sin(1.35 * t + i + rootX));
        const int tip = x + bend + 2 * i - stems;
        scene.drawLine(x, rootY, x + bend / 2, rootY - h / 2, color.glow);
        scene.drawLine(x + bend / 2, rootY - h / 2, tip, rootY - h, color.shade);
        scene.drawLine(tip, rootY - h, tip + 1, rootY - h + 2, color.body);
        scene.drawLine(x + bend / 2, rootY - h / 2, tip - 3, rootY - h / 2 - 3, color.shade);
    }
}

float phaseAt(double seconds, double rate) {
    return fmod(seconds * rate, 2 * PI);
}

void drawAquarium(double t) {
    scene.fillSprite(TFT_BLACK);
    const float drift = phaseAt(t, 0.9);
    const float schoolOrbit = phaseAt(t, 0.67);
    const float schoolTail = phaseAt(t, 10);
    const float tail = phaseAt(t, 8);
    const float fishScale = singleFace ? 1.30f : 1.0f;

    // Sparse light keeps the LCD background dark under the reflector.
    for (int i = 0; i < 21; ++i) {
        const float age = fmod(t * (4.5 + i % 4) + i * 13, 56);
        const int x = 25 + (i * 31) % 62 + lroundf(2 * sinf(drift + i));
        const int y = 62 - static_cast<int>(age);
        const auto& color = i % 5 == 0 ? pink : cyan;
        if (i % 3 == 0 && age < 49) {
            scene.drawCircle(x, y, 1 + (age > 27), color.shade);
            scene.drawPixel(x, y - 1 - (age > 27), color.body);
        } else {
            scene.drawPixel(x, y, color.glow);
        }
    }

    for (int i = 0; i < 6; ++i) {
        const int y = 65 + i;
        const int halfWidth = 30 - i * 4;
        scene.drawFastHLine(56 - halfWidth, y, 2 * halfWidth, i == 0 ? cyan.shade : cyan.glow);
    }
    for (int i = -3; i <= 3; ++i) {
        scene.drawLine(56 + i * 10, 65, 56 + i * 4, 70, cyan.shade);
    }
    drawPlants(t, 30, 5, cyan);
    drawPlants(t + 1, 73, 5, pink);

    for (int i = 0; i < 4; ++i) {
        const float orbit = schoolOrbit + i * (singleFace ? 0.34f : 0.26f);
        const float velocity = cosf(orbit);
        const int x = 56 + lroundf(27 * sinf(orbit));
        const int y = 17 + (i % 2) * 5 + lroundf(5 * cosf(orbit));
        drawFish(x, y, velocity >= 0 ? 1 : -1, (0.34f + i * 0.035f) * fishScale,
                 0.44f + 0.56f * fabsf(velocity), schoolTail + i, blue);
    }

    const float orbit = phaseAt(t, 0.44);
    const float velocity = cosf(orbit);
    drawFish(56 + lroundf(28 * sinf(orbit + PI)), 47 + lroundf(5 * -velocity),
             velocity < 0 ? 1 : -1, 0.71f * fishScale, 0.35f + 0.65f * fabsf(velocity), tail + 2, pink);
    drawFish(56 + lroundf(32 * sinf(orbit)), 31 + lroundf(4 * velocity),
             velocity >= 0 ? 1 : -1, 0.93f * fishScale, 0.35f + 0.65f * fabsf(velocity), tail, cyan);
}

int rotatedIndex(int x, int y, uint8_t rotation) {
    switch (rotation) {
        case 1: return x * kScreen + (kScreen - 1 - y);
        case 2: return (kScreen - 1 - y) * kScreen + (kScreen - 1 - x);
        case 3: return (kScreen - 1 - x) * kScreen + y;
        default: return y * kScreen + x;
    }
}

void composeFrame() {
    frame.fillSprite(TFT_BLACK);
    // Both sprites use the same native RGB565 byte order.
    const auto* source = static_cast<const uint16_t*>(scene.getPointer());
    auto* target = static_cast<uint16_t*>(frame.getPointer());
    for (int y = 0; y < kSceneHeight; ++y) {
        for (int x = 0; x < kSceneWidth; ++x) {
            const uint16_t color = source[y * kSceneWidth + x];
            if (!color) continue;
            if (singleFace) {
                const int dx = (kScreen - kSceneWidth * 2) / 2 + 2 * x;
                const int dy = (kScreen - kSceneHeight * 2) / 2 + 2 * y;
                target[rotatedIndex(dx, dy, singleRotation)] = color;
                target[rotatedIndex(dx + 1, dy, singleRotation)] = color;
                target[rotatedIndex(dx, dy + 1, singleRotation)] = color;
                target[rotatedIndex(dx + 1, dy + 1, singleRotation)] = color;
            } else {
                const int dx = (kScreen - kSceneWidth) / 2 + x;
                const int dy = 10 + (flipPyramid ? kSceneHeight - 1 - y : y);
                for (uint8_t rotation = 0; rotation < 4; ++rotation) {
                    target[rotatedIndex(dx, dy, rotation)] = color;
                }
            }
        }
    }
}

void reportLayout() {
    Serial.printf("AQUARIUM layout=%s pyramid_flip=%u single_rotation=%u\n",
                  singleFace ? "single" : "pyramid", unsigned(flipPyramid),
                  unsigned(singleRotation) * 90);
}

void reportScene() {
    Serial.printf("SCENE index=%u/%u name=%s\n", unsigned(activeScene) + 1,
                  unsigned(scenes::Count), scenes::name(activeScene));
}

void updateControls() {
    const uint32_t now = millis();
    static uint32_t bootPressedAt;
    static bool layoutChangedWhileHeld;
    unsigned advance = 0;
    bool toggleLayout = false;
    if (boot.changed(now)) {
        if (boot.stable == LOW) {
            bootPressedAt = now;
            layoutChangedWhileHeld = false;
        } else if (!layoutChangedWhileHeld) {
            if (now - bootPressedAt >= 650) toggleLayout = true;
            else ++advance;
        }
    }
    if (boot.stable == LOW && !layoutChangedWhileHeld && now - bootPressedAt >= 650) {
        layoutChangedWhileHeld = true;
        toggleLayout = true;
    }
    bool changeOrientation = volumeDown.changed(now) && volumeDown.stable == LOW;
    while (Serial.available()) {
        const int command = Serial.read();
        advance += command == 'n' || command == 'N';
        toggleLayout |= command == 'm' || command == 'M';
        changeOrientation |= command == 'o' || command == 'O';
    }

    if (advance) {
        activeScene = static_cast<scenes::Id>((activeScene + advance) % scenes::Count);
        sceneStartedAt = esp_timer_get_time();
        reportScene();
    }
    if (toggleLayout) {
        singleFace = !singleFace;
        preferences.putBool("single", singleFace);
    }
    if (changeOrientation) {
        if (singleFace) {
            singleRotation = (singleRotation + 1) % 4;
            preferences.putUChar("rotation", singleRotation);
        } else {
            flipPyramid = !flipPyramid;
            preferences.putBool("flip", flipPyramid);
        }
    }
    if (toggleLayout || changeOrientation) reportLayout();
}

uint64_t nextFrame;
uint64_t reportAt;
uint32_t frameCount;
uint32_t dropped;
uint64_t workTotal;
uint64_t workMax;
}  // namespace

void setup() {
    pinMode(kBoostPin, OUTPUT);
    digitalWrite(kBoostPin, HIGH);
    pinMode(kBootPin, INPUT_PULLUP);
    pinMode(kVolumeDownPin, INPUT_PULLUP);
    Serial.begin(115200);

    preferences.begin("cyber-aquarium", false);
    singleFace = preferences.getBool("single", true);
    flipPyramid = preferences.getBool("flip", false);
    singleRotation = preferences.getUChar("rotation", 0) % 4;

    lcd.init();
    lcd.setRotation(0);
    lcd.invertDisplay(true);
    lcd.fillScreen(TFT_BLACK);
    pinMode(kBacklightPin, OUTPUT);
    digitalWrite(kBacklightPin, HIGH);

    frame.setColorDepth(16);
    scene.setColorDepth(16);
    if (!frame.createSprite(kScreen, kScreen) || !scene.createSprite(kSceneWidth, kSceneHeight)) {
        Serial.println("ERROR aquarium sprite allocation");
        while (true) delay(1000);
    }

    // Use the board's previously validated 80 MHz transfer rate after LCD init.
    lcd.startWrite();
    auto& spi = lcd.getSPIinstance();
    spi.endTransaction();
    spi.beginTransaction(SPISettings(80000000, MSBFIRST, SPI_MODE3));
    sceneStartedAt = nextFrame = reportAt = esp_timer_get_time();
    reportLayout();
    reportScene();
}

void loop() {
    updateControls();
    const uint64_t start = esp_timer_get_time();
    if (start < nextFrame) {
        const uint64_t wait = nextFrame - start;
        if (wait > 1500) delay((wait - 500) / 1000);
        else delayMicroseconds(wait);
        return;
    }

    const double seconds = (start - sceneStartedAt) / 1000000.0;
    if (activeScene == scenes::Aquarium) drawAquarium(seconds);
    else scenes::draw(scene, activeScene, seconds);
    composeFrame();
    frame.pushSprite(0, 0);

    const uint64_t done = esp_timer_get_time();
    const uint64_t work = done - start;
    workTotal += work;
    workMax = max(workMax, work);
    ++frameCount;
    nextFrame += kFrameUs;
    if (done > nextFrame) {
        const uint64_t missed = (done - nextFrame + kFrameUs - 1) / kFrameUs;
        dropped += missed;
        nextFrame += missed * kFrameUs;
    }
    if (done - reportAt >= 2000000) {
        Serial.printf("DISPLAY scene=%s layout=%s fps=%.2f mean_ms=%.2f max_ms=%.2f dropped=%u\n",
                      scenes::name(activeScene), singleFace ? "single" : "pyramid",
                      frameCount * 1000000.0 / (done - reportAt),
                      workTotal / (1000.0 * frameCount), workMax / 1000.0, dropped);
        reportAt = done;
        frameCount = dropped = 0;
        workTotal = workMax = 0;
    }
}
