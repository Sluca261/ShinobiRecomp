// Drawn touch controls (docs/nvn/ANDROID-PORT.md A4): a fixed layout of round buttons per game, hit-tested by
// platform_android_input.cpp and drawn by the NVN present pass (nvn_present.cpp) over the picture.
//
// Super Mario Bros. Wonder, landscape: A (jump, the big one) at the bottom right with B (jump), Y (dash, action) and
// X (action) around it; ZR (roll), R, L, + and - along the top. The left half is the stick (platform_android_input.cpp):
// it appears where the thumb lands, and pushed nearly all the way it also holds Y, so running needs no second thumb.
// Games without a layout here keep their own touch handling (Hades: zones around the thumb).
//
// Elsewhere touch_overlay() draws nothing, except with NX_OVERLAY_DEMO=1 (the buttons at rest), to check the look
// on the Mac with NX_PRESENT_TEST.
#include "touch_layout.h"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include <nx/game.h>

namespace nx::plat {

namespace {

// x, y: 0..1 across the landscape screen; r: a fraction of the screen height.
const TouchButton kWonder[] = {
    {0.905f, 0.74f, 0.105f, kA},     {0.775f, 0.86f, 0.085f, kB},    {0.775f, 0.60f, 0.085f, kY},
    {0.905f, 0.47f, 0.075f, kX},     {0.955f, 0.25f, 0.055f, kZR},   {0.955f, 0.07f, 0.045f, kR},
    {0.045f, 0.07f, 0.045f, kL},     {0.545f, 0.07f, 0.040f, kPlus}, {0.455f, 0.07f, 0.040f, kMinus},
};

// Shinobi: Y (weak attack) and B (jump) at the bottom right, X (strong attack) and A (kunai) around
// them. ZL and ZR are independent shoulder buttons; L/R and +/- remain available at the top.
const TouchButton kShinobi[] = {
    {0.905f, 0.74f, 0.105f, kY, 1, kLabY},     {0.775f, 0.86f, 0.090f, kB, 3, kLabB},
    {0.775f, 0.60f, 0.080f, kA, 4, kLabA},    {0.905f, 0.47f, 0.075f, kX, 2, kLabX},
    {0.955f, 0.35f, 0.050f, kZL, 0, kLabZL},  {0.955f, 0.25f, 0.050f, kZR, 0, kLabZR},
    {0.955f, 0.07f, 0.045f, kR, 5, kLabR},    {0.045f, 0.07f, 0.045f, kL, 0, kLabL},
    {0.545f, 0.07f, 0.040f, kPlus, 0, kLabPlus}, {0.455f, 0.07f, 0.040f, kMinus, 0, kLabMinus},
};

constexpr size_t kCustomMax = 32;
TouchButton g_custom[kCustomMax];
std::atomic<size_t> g_custom_count{0};
std::atomic<bool> g_java_draws{false};

std::once_flag g_config_once;

bool parse_number(const char*& p, char delimiter, float& value) {
    char* end = nullptr;
    value = std::strtof(p, &end);
    if (end == p || !std::isfinite(value)) return false;
    p = end;
    if (*p != delimiter) return false;
    ++p;
    return true;
}

bool parse_integer(const char*& p, char delimiter, uint64_t& value) {
    char* end = nullptr;
    const int base = (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) ? 16 : 10;
    value = std::strtoull(p, &end, base);
    if (end == p) return false;
    p = end;
    if (*p != delimiter) return false;
    ++p;
    return true;
}

void load_config_layout() {
#if defined(__ANDROID__)
    std::call_once(g_config_once, [] {
        const std::string raw = setting("touch_layout");
        if (raw.empty()) return;
        TouchButton parsed[kCustomMax]{};
        size_t count = 0;
        if (touch_parse_layout(raw.c_str(), parsed, kCustomMax, count) && count) touch_set_layout(parsed, count);
    });
#endif
}

}  // namespace

bool touch_parse_layout(const char* text, TouchButton* out, size_t capacity, size_t& count) {
    count = 0;
    if (!text || !*text || !out || !capacity) return false;
    const char* p = text;
    while (*p) {
        if (count >= capacity) return false;
        TouchButton b{};
        uint64_t button = 0, word = 0, label = 0;
        if (!parse_number(p, ',', b.x) || !parse_number(p, ',', b.y) || !parse_number(p, ',', b.r) ||
            !parse_integer(p, ',', button) || !parse_integer(p, ',', word)) return false;
        char* end = nullptr;
        label = std::strtoull(p, &end, (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) ? 16 : 10);
        if (end == p || word > 255 || label > 255 || button == 0) return false;
        p = end;
        b.alpha = 0.20f;  // default for older six-field values
        if (*p == ',') {
            ++p;
            char* alpha_end = nullptr;
            b.alpha = std::strtof(p, &alpha_end);
            if (alpha_end == p || !std::isfinite(b.alpha)) return false;
            p = alpha_end;
        }
        if (*p == ';') ++p;
        else if (*p != '\0') return false;
        if (b.x < 0.02f || b.x > 0.98f || b.y < 0.02f || b.y > 0.98f ||
            b.r < 0.025f || b.r > 0.18f || b.alpha < 0.05f || b.alpha > 0.34f) return false;
        for (size_t i = 0; i < count; ++i) if (out[i].button == button) return false;
        b.button = button;
        b.word = static_cast<uint8_t>(word);
        b.label = static_cast<uint8_t>(label);
        out[count++] = b;
    }
    return count > 0;
}

void touch_set_layout(const TouchButton* buttons, size_t count) {
    count = count < kCustomMax ? count : kCustomMax;
    g_custom_count = 0;  // readers see no layout while it changes (a few microseconds, on resume only)
    for (size_t i = 0; i < count; i++) g_custom[i] = buttons[i];
    g_custom_count = count;
}
void touch_set_java_draws(bool on) { g_java_draws = on; }
bool touch_java_draws() { return g_java_draws; }

const TouchButton* touch_buttons(size_t& count) {
    load_config_layout();
    if (size_t n = g_custom_count) {
        count = n;
        return g_custom;
    }
    static const bool wonder = std::strcmp(game::kInfo.id, "wonder") == 0;
    static const bool shinobi = std::strcmp(game::kInfo.id, "shinobi") == 0;
    if (shinobi) {
        count = sizeof kShinobi / sizeof kShinobi[0];
        return kShinobi;
    }
    count = wonder ? sizeof kWonder / sizeof kWonder[0] : 0;
    return wonder ? kWonder : nullptr;
}

uint64_t touch_stick_full_tilt() {
    if (g_custom_count) return 0;  // the player's own layout: the stick only moves
    static const bool wonder = std::strcmp(game::kInfo.id, "wonder") == 0;
    return wonder ? kY : 0;
}

uint64_t touch_hit(float x, float y, float aspect) {
    size_t n = 0;
    const TouchButton* b = touch_buttons(n);
    uint64_t best = 0;
    float best_d = 1e9f;
    for (size_t k = 0; k < n; k++) {
        float d = std::hypot((x - b[k].x) * aspect, y - b[k].y) / b[k].r;
        if (d < 1.35f && d < best_d) best = b[k].button, best_d = d;  // a little past the drawn edge still counts
    }
    return best;
}

#if !defined(__ANDROID__)
size_t touch_overlay(OverlayShape* out, size_t max) {
    static const bool demo = std::getenv("NX_OVERLAY_DEMO") != nullptr;
    if (!demo) return 0;
    size_t n = 0, k = 0;
    const TouchButton* b = touch_buttons(n);
    for (; k < n && k < max; k++) out[k] = {b[k].x, b[k].y, b[k].r, b[k].alpha + 2.f * b[k].label};
    if (k < max) out[k++] = {0.15f, 0.72f, 0.12f, 0.10f};  // where the stick usually goes
    return k;
}
#endif

}  // namespace nx::plat
