#pragma once

#include <Arduino.h>

// ============================================================
// Digital Pinball - Placeholder Hardware Configuration
// Adjust these pins to match your ESP32 + ILI9341 wiring.
// ============================================================

constexpr int TFT_BL = 9;  // display LED / backlight
constexpr int TFT_CS = 10;
constexpr int TFT_MOSI = 11;
constexpr int TFT_SCK = 12;
constexpr int TFT_RST = 13;
constexpr int TFT_DC = 14;
constexpr int TFT_MISO = -1;  // not connected / not used

constexpr int PIN_LEFT_FLIPPER = 1;
constexpr int PIN_RIGHT_FLIPPER = 2;
constexpr int PIN_PLUNGER = 42;

// Portrait ILI9341 dimensions after rotation.
constexpr int SCREEN_W = 240;
constexpr int SCREEN_H = 320;
constexpr int TFT_ROTATION = 2;

// Physics tuning.
constexpr float PHYSICS_HZ = 120.0f;
constexpr float PHYSICS_DT = 1.0f / PHYSICS_HZ;
constexpr uint32_t PHYSICS_DT_US = 1000000UL / 120UL;
constexpr int PHYSICS_SUBSTEPS = 2;

constexpr float GRAVITY_Y = 800.0f;
constexpr float GLOBAL_DAMPING = 0.9985f;
constexpr float MAX_BALL_SPEED = 850.0f;

static constexpr float BALL_SPIN_DAMPING = 0.992f;
static constexpr float BALL_MAX_SPIN = 24.0f;

static constexpr float RAIL_CONTACT_FRICTION = 0.009f;
static constexpr float RUBBER_CONTACT_FRICTION = 0.035f;
static constexpr float BUMPER_CONTACT_FRICTION = 0.050f;
static constexpr float BUMPER_TANGENT_DAMPING = 0.96f;
static constexpr float BALL_SPIN_TRANSFER = 0.18f;
static constexpr float BUMPER_MAX_EXIT_SPEED = 380.0f;


constexpr float FLIPPER_RISE_SPEED = 24.0f;
constexpr float FLIPPER_FALL_SPEED = 20.0f;

// Original was 0.85. This is only a small reduction.
// Tip speed becomes:
//   38 * 24 * 0.78 = ~711 px/s
// instead of:
//   38 * 25 * 0.85 = ~808 px/s
static constexpr float FLIPPER_SURFACE_VELOCITY_SCALE = 0.76f;

// Keep flipper shots strong enough to reach the upper playfield.
// This is only slightly below the global cap.
static constexpr float FLIPPER_MAX_EXIT_SPEED = 800.0f;

// Base/pivot power shaping.
// The lower ~18% of the flipper should not behave like a launcher.
// Full power is reached by about 72% of the flipper length, so tip shots
// stay strong.
static constexpr float FLIPPER_BASE_DEAD_ZONE_T = 0.14f;
static constexpr float FLIPPER_FULL_POWER_T = 0.72f;

// Minimum powered contribution near the base once past the dead zone.
// This prevents the whole lower half from becoming useless.
static constexpr float FLIPPER_MIN_ACTIVE_POWER = 0.18f;

// Do not heavily nerf restitution.
// The moving flipper surface already provides most of the shot energy.
static constexpr float FLIPPER_ACTIVE_RESTITUTION = 0.36f;
static constexpr float FLIPPER_HELD_RESTITUTION = 0.30f;

// Keep this lively enough for bounce passes.
// Your 0.52 was not crazy for the current feel.
static constexpr float FLIPPER_DOWN_RESTITUTION = 0.40f;

static constexpr float FLIPPER_ACTIVE_TANGENT_DAMPING = 0.96f;
static constexpr float FLIPPER_HELD_TANGENT_DAMPING = 0.98f;
static constexpr float FLIPPER_DOWN_TANGENT_DAMPING = 0.995f;

static constexpr float FLIPPER_SOFT_BOUNCE_THRESHOLD = 6.0f;
static constexpr float FLIPPER_TANGENT_DAMPING_MIN_IMPACT = 24.0f;
// Plunger tuning.
constexpr float PLUNGER_CHARGE_RATE = 2.0f;
constexpr float PLUNGER_MAX_CHARGE = 1.0f;
constexpr float PLUNGER_MIN_LAUNCH = 320.0f;
constexpr float PLUNGER_MAX_LAUNCH = 920.0f;

// Rendering.
constexpr bool DEBUG_GRID_DEFAULT = false;
constexpr uint16_t COLOR_BG = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_LIGHTGREY = 0xdefb;
constexpr uint16_t COLOR_GREY = 0x8410;
constexpr uint16_t COLOR_DARK = 0x4208;
constexpr uint16_t COLOR_RED = 0xF800;
constexpr uint16_t COLOR_GREEN = 0x07e0;
constexpr uint16_t COLOR_DARKGREEN = 0x2464;
constexpr uint16_t COLOR_BLUE = 0x001F;
constexpr uint16_t COLOR_CYAN = 0x07FF;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_ORANGE = 0xFD20;
constexpr uint16_t COLOR_MAGENTA = 0xF81F;
constexpr uint16_t COLOR_RAMP_SURFACE = 0x4A69;  // muted steel blue-grey
constexpr uint16_t COLOR_RAMP_SHADOW = 0x2104;   // dark soft shadow
constexpr uint16_t COLOR_RAMP_STRIPE = 0x9CF3;   // light grey-blue
constexpr uint16_t COLOR_RAMP_RAIL = 0xC618;     // light grey
