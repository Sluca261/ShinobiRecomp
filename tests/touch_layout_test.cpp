// The drawn touch layout (runtime/src/touch_layout.cpp): hit-testing and the stick's full-tilt button. Standalone:
//   g++ -std=c++20 -Iruntime/include -Iruntime/src -DTOUCH_TEST_GAME=\"castlevania-full\" tests/touch_layout_test.cpp
//       runtime/src/touch_layout.cpp
// (and again with \"wonder\"), or through CMake (-DNX_TESTS=ON, ctest). Exit code 0: every case passed.
// docs/castlevania/studies/touch-stick-1510.md: Castlevania's stick pushed forward used to hold Y (attack).
#include <cmath>
#include <cstdio>
#include <cstring>

#include <nx/game.h>

#include "touch_layout.h"

#ifndef TOUCH_TEST_GAME
#define TOUCH_TEST_GAME "castlevania-full"
#endif
const nx::game::Info nx::game::kInfo = {TOUCH_TEST_GAME, "test", 0, "", ""};

using namespace nx::plat;

namespace {
int g_failed = 0;
#define EXPECT(cond)                                                       \
    do {                                                                   \
        if (!(cond)) std::printf("FAIL line %d: %s\n", __LINE__, #cond), g_failed++; \
    } while (0)

// ControlLayout.defaults() / toNative() (the launcher's layout, without the stick): bit, x, y, r.
const TouchButton kCastlevania[] = {
    {0.87f, 0.5f, 0.085f, kX},     {0.87f, 0.86f, 0.095f, kB},    {0.787f, 0.68f, 0.09f, kY},
    {0.953f, 0.68f, 0.095f, kA},   {0.955f, 0.3f, 0.07f, kZR},    {0.835f, 0.3f, 0.07f, kZL},
    {0.95f, 0.1f, 0.058f, kR},     {0.05f, 0.1f, 0.058f, kL},     {0.548f, 0.085f, 0.06f, kPlus},
    {0.452f, 0.085f, 0.06f, kMinus}, {0.5f, 0.085f, 0.045f, kTouchMenu},
};
}  // namespace

int main() {
    TouchButton persisted[4]{};
    size_t persisted_count = 0;
    EXPECT(touch_parse_layout("0.955,0.35,0.05,256,0,87;0.955,0.25,0.05,512,0,103",
                              persisted, 4, persisted_count));
    EXPECT(persisted_count == 2);
    EXPECT(persisted[0].button == kZL && persisted[0].label == kLabZL);
    EXPECT(persisted[1].button == kZR && persisted[1].label == kLabZR);
    EXPECT(touch_parse_layout("0.955,0.35,0.05,256,0,87,0.12;0.955,0.25,0.05,512,0,103,0.30",
                              persisted, 4, persisted_count));
    EXPECT(std::fabs(persisted[0].alpha - 0.12f) < 0.001f);
    EXPECT(std::fabs(persisted[1].alpha - 0.30f) < 0.001f);
    EXPECT(!touch_parse_layout("0.5,0.5,0.05,256,0,87,0.50", persisted, 4, persisted_count));
    EXPECT(!touch_parse_layout("0.5,0.5,0.05,256,0,87;0.6,0.5,0.05,256,0,87",
                               persisted, 4, persisted_count));
    EXPECT(!touch_parse_layout("0.5,0.5,0.01,256,0,87", persisted, 4, persisted_count));
    TouchButton full_layout[10]{};
    size_t full_count = 0;
    EXPECT(touch_parse_layout(
        "0.905,0.74,0.105,8,1,4,0.20;0.775,0.86,0.09,2,3,2,0.20;"
        "0.775,0.60,0.08,1,4,1,0.20;0.905,0.47,0.075,4,2,3,0.20;"
        "0.955,0.35,0.05,256,0,87,0.20;0.955,0.25,0.05,512,0,103,0.20;"
        "0.955,0.07,0.045,128,5,6,0.20;0.045,0.07,0.045,64,0,5,0.20;"
        "0.545,0.07,0.04,1024,0,8,0.20;0.455,0.07,0.04,2048,0,9,0.20",
        full_layout, 10, full_count));
    EXPECT(full_count == 10);
    EXPECT(full_layout[0].button == kY && full_layout[0].label == kLabY);
    EXPECT(full_layout[4].button == kZL && full_layout[4].label == kLabZL);
    EXPECT(full_layout[5].button == kZR && full_layout[5].label == kLabZR);
    EXPECT(full_layout[9].button == kMinus && full_layout[9].label == kLabMinus);
    const bool wonder = std::strcmp(TOUCH_TEST_GAME, "wonder") == 0;
    size_t n = 0;
    const TouchButton* defaults = touch_buttons(n);
    if (std::strcmp(TOUCH_TEST_GAME, "shinobi") == 0) {
        EXPECT(n == 10);
        bool has_zl = false, has_zr = false;
        for (size_t i = 0; i < n; i++) {
            has_zl |= defaults[i].button == kZL && defaults[i].label == kLabZL;
            has_zr |= defaults[i].button == kZR && defaults[i].label == kLabZR;
        }
        EXPECT(has_zl && has_zr);
        EXPECT(touch_hit(0.955f, 0.35f, 2340.f / 1080.f) == kZL);
        EXPECT(touch_hit(0.955f, 0.25f, 2340.f / 1080.f) == kZR);
    }
    // Before the launcher sends a layout: Wonder's fixed one dashes at full tilt, every other game has nothing.
    EXPECT(touch_stick_full_tilt() == (wonder ? kY : 0));

    touch_set_layout(kCastlevania, sizeof kCastlevania / sizeof kCastlevania[0]);
    touch_buttons(n);
    EXPECT(n == sizeof kCastlevania / sizeof kCastlevania[0]);
    // A run-time layout: full tilt holds nothing (Castlevania's Y is attack).
    EXPECT(touch_stick_full_tilt() == 0);

    // The buttons hit where they are drawn (S23: 2340x1080).
    const float aspect = 2340.f / 1080.f;
    EXPECT(touch_hit(0.787f, 0.68f, aspect) == kY);
    EXPECT(touch_hit(0.953f, 0.68f, aspect) == kA);
    EXPECT(touch_hit(0.87f, 0.86f, aspect) == kB);
    EXPECT(touch_hit(0.835f, 0.3f, aspect) == kZL);  // ZL is a separate input from ZR.
    EXPECT(kLabZL == 7 + 16 * 5 && kLabZR == 7 + 16 * 6);
    // The stick's region (centre 0.15, 0.72, the thumb's travel all round) hits no button.
    for (float a = 0; a < 6.3f; a += 0.1f)
        for (float r = 0; r <= 0.2f; r += 0.02f) {
            float x = 0.15f + std::cos(a) * r / aspect, y = 0.72f + std::sin(a) * r;
            if (touch_hit(x, y, aspect)) {
                std::printf("FAIL: stick region (%.3f, %.3f) hits a button\n", x, y);
                g_failed++;
            }
        }

    // Back to no run-time layout.
    touch_set_layout(nullptr, 0);
    EXPECT(touch_stick_full_tilt() == (wonder ? kY : 0));

    if (g_failed) return 1;
    std::printf("touch_layout_test (%s): all passed\n", TOUCH_TEST_GAME);
    return 0;
}
