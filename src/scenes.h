#pragma once

#include <TFT_eSPI.h>

namespace scenes {
enum Id : uint8_t {
    Aquarium, Saturn, Jellyfish, Portal, Fireworks, RainCity, Moonrise, Rocket, Butterfly, Lotus, Count
};

const char* name(Id id);
void draw(TFT_eSprite& canvas, Id id, double seconds);
}
