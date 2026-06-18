#pragma once

#include <Arduino_GFX_Library.h>
#include "PinballTable.hpp"
#include "PinballGame.hpp"

class PinballRenderer {
public:
  Arduino_DataBus* bus = nullptr;
  Arduino_GFX* gfx = nullptr;
  bool debugGrid = DEBUG_GRID_DEFAULT;

  void begin() {
    if (TFT_BL >= 0) {
      pinMode(TFT_BL, OUTPUT);
      digitalWrite(TFT_BL, HIGH);
    }

    bus = new Arduino_ESP32SPI(
      TFT_DC,
      TFT_CS,
      TFT_SCK,
      TFT_MOSI,
      TFT_MISO);

    gfx = new Arduino_ILI9341(
      bus,
      TFT_RST,
      TFT_ROTATION,
      false);

    gfx->begin();
    delay(100);

    tileBuffer = new uint16_t[TILE_W * TILE_H];

    if (!tileBuffer) {
      Serial.println("Failed to allocate tileBuffer.");
      return;
    }

    gfx->fillScreen(COLOR_BG);
    firstFrame = true;
  }

  void draw(const PinballTable& table, const PinballGame& game) {
    if (!gfx || !tileBuffer) return;

    if (firstFrame) {
      renderRectBuffered(table, Rect{ 0, 0, SCREEN_W, SCREEN_H });
      drawHudDirect(game, true);
      capturePreviousState(table, game);
      firstFrame = false;
      return;
    }

    Rect dirty[MAX_DIRTY_RECTS];
    size_t dirtyCount = 0;

    addRect(dirty, dirtyCount, ballBounds(prevBallPos, prevBallRadius));
    addRect(dirty, dirtyCount, ballBounds(table.ball.pos, table.ball.radius));

    if (table.ball.layer != prevBallLayer) {
      addRect(dirty, dirtyCount, ballBounds(table.ball.pos, table.ball.radius));

      for (size_t i = 0; i < table.rampSegmentCount; ++i) {
        addRect(dirty, dirtyCount, rampSegmentBounds(table.ramps[i]));
      }

      addRect(dirty, dirtyCount, upperPlatformBounds(table.upperPlatform));
    }

    for (size_t i = 0; i < table.flipperCount; ++i) {
      const Vec2 currentTip = table.flippers[i].tip();

      const bool flipperMoved =
        fabsf(currentTip.x - prevFlipperTip[i].x) > 0.5f || fabsf(currentTip.y - prevFlipperTip[i].y) > 0.5f || fabsf(table.flippers[i].pivot.x - prevFlipperPivot[i].x) > 0.5f || fabsf(table.flippers[i].pivot.y - prevFlipperPivot[i].y) > 0.5f || fabsf(table.flippers[i].radius - prevFlipperRadius[i]) > 0.01f;

      if (flipperMoved) {
        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(
            prevFlipperPivot[i],
            prevFlipperTip[i],
            prevFlipperRadius[i] + CAPSULE_VISUAL_RADIUS_BIAS));

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(
            table.flippers[i].pivot,
            currentTip,
            table.flippers[i].radius + CAPSULE_VISUAL_RADIUS_BIAS));
      }
    }

    for (size_t i = 0; i < table.gateCount; ++i) {
      if (table.gates[i].active != prevGateActive[i]) {
        const Gate& g = table.gates[i];

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(g.a, g.b, g.radius + CAPSULE_VISUAL_RADIUS_BIAS + 1.0f));
      }
    }

    for (size_t i = 0; i < table.dropTargetCount; ++i) {
      if (table.dropTargets[i].active != prevDropTargetActive[i]) {
        const DropTarget& t = table.dropTargets[i];

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(t.a, t.b, t.radius + CAPSULE_VISUAL_RADIUS_BIAS + 2.0f));
      }
    }

    if (fabsf(table.plunger.charge - prevPlungerCharge) > 0.001f || table.plunger.charging != prevPlungerCharging) {
      addRect(dirty, dirtyCount, Rect{ 236, 245, 4, 55 });
    }

    for (size_t i = 0; i < table.bumperCount; ++i) {
      if (table.bumpers[i].lit != prevBumperLit[i]) {
        addRect(dirty, dirtyCount, circleBounds(table.bumpers[i].pos, table.bumpers[i].radius + 4));
      }
    }

    for (size_t i = 0; i < table.upperBumperCount; ++i) {
      if (table.upperBumpers[i].lit != prevUpperBumperLit[i]) {
        addRect(
          dirty,
          dirtyCount,
          circleBounds(table.upperBumpers[i].pos, table.upperBumpers[i].radius + 4));
      }
    }

    for (size_t i = 0; i < table.slingshotCount; ++i) {
      if (table.slingshots[i].lit != prevSlingshotLit[i]) {
        const Slingshot& s = table.slingshots[i];

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(s.wallA0, s.wallA1, s.radius + CAPSULE_VISUAL_RADIUS_BIAS));

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(s.wallB0, s.wallB1, s.radius + CAPSULE_VISUAL_RADIUS_BIAS));

        addRect(
          dirty,
          dirtyCount,
          capsuleBounds(s.kick0, s.kick1, s.radius + CAPSULE_VISUAL_RADIUS_BIAS + 2.0f));
      }
    }

    mergeDirtyRects(dirty, dirtyCount);

    for (size_t i = 0; i < dirtyCount; ++i) {
      renderRectBuffered(table, dirty[i]);
    }

    if (game.score != prevScore || game.ballsRemaining != prevBallsRemaining || game.gameOver != prevGameOver) {
      drawHudDirect(game, true);
    }
    capturePreviousState(table, game);
  }

private:
  struct Rect {
    int x;
    int y;
    int w;
    int h;
  };

  static constexpr int TILE_W = 96;
  static constexpr int TILE_H = 64;
  static constexpr size_t MAX_DIRTY_RECTS = 16;
  static constexpr float CAPSULE_VISUAL_RADIUS_BIAS = 0.35f;

  // Fake light coming from upper-left.
  // Already normalized closely enough for this use.
  static constexpr float CAPSULE_LIGHT_X = -0.25f;
  static constexpr float CAPSULE_LIGHT_Y = -0.53f;

  // Bevel thresholds. Larger values make the center/base color wider.
  // Smaller values make the highlight/shadow bands stronger.
  static constexpr float CAPSULE_HIGHLIGHT_THRESHOLD = 0.11f;
  static constexpr float CAPSULE_SHADOW_THRESHOLD = 0.01f;

  uint16_t* tileBuffer = nullptr;
  bool firstFrame = true;

  Vec2 prevBallPos;
  float prevBallRadius = 0.0f;
  BallLayer prevBallLayer = BallLayer::Lower;
  bool prevGateActive[PinballTable::MAX_GATES] = {};

  Vec2 prevFlipperPivot[PinballTable::MAX_FLIPPERS];
  Vec2 prevFlipperTip[PinballTable::MAX_FLIPPERS];
  float prevFlipperRadius[PinballTable::MAX_FLIPPERS] = {};
  bool prevDropTargetActive[PinballTable::MAX_DROP_TARGETS] = {};
  bool prevBumperLit[PinballTable::MAX_BUMPERS] = {};
  bool prevSlingshotLit[PinballTable::MAX_SLINGSHOTS] = {};

  float prevPlungerCharge = 0.0f;
  bool prevPlungerCharging = false;
  bool prevUpperBumperLit[PinballTable::MAX_UPPER_BUMPERS] = {};

  uint32_t prevScore = 0;
  uint8_t prevBallsRemaining = 0;
  bool prevGameOver = false;

  void capturePreviousState(const PinballTable& table, const PinballGame& game) {
    prevBallPos = table.ball.pos;
    prevBallRadius = table.ball.radius;
    prevBallLayer = table.ball.layer;
    for (size_t i = 0; i < table.flipperCount; ++i) {
      prevFlipperPivot[i] = table.flippers[i].pivot;
      prevFlipperTip[i] = table.flippers[i].tip();
      prevFlipperRadius[i] = table.flippers[i].radius;
    }

    for (size_t i = 0; i < table.gateCount; ++i) {
      prevGateActive[i] = table.gates[i].active;
    }

    for (size_t i = 0; i < table.dropTargetCount; ++i) {
      prevDropTargetActive[i] = table.dropTargets[i].active;
    }

    for (size_t i = 0; i < table.bumperCount; ++i) {
      prevBumperLit[i] = table.bumpers[i].lit;
    }

    for (size_t i = 0; i < table.upperBumperCount; ++i) {
      prevUpperBumperLit[i] = table.upperBumpers[i].lit;
    }

    for (size_t i = 0; i < table.slingshotCount; ++i) {
      prevSlingshotLit[i] = table.slingshots[i].lit;
    }

    prevPlungerCharge = table.plunger.charge;
    prevPlungerCharging = table.plunger.charging;

    prevScore = game.score;
    prevBallsRemaining = game.ballsRemaining;
    prevGameOver = game.gameOver;
  }

  void renderRectBuffered(const PinballTable& table, Rect area) {
    area = clampRect(area);
    if (!rectValid(area)) return;

    for (int y = area.y; y < area.y + area.h; y += TILE_H) {
      for (int x = area.x; x < area.x + area.w; x += TILE_W) {
        Rect tile = clampRect(Rect{ x, y, min(TILE_W, area.x + area.w - x), min(TILE_H, area.y + area.h - y) });
        renderTile(table, tile);
      }
    }
  }

  void renderTile(const PinballTable& table, const Rect& tile) {
    drawBackgroundBuffered(table, tile);

    if (debugGrid) drawGridBuffered(tile);

    drawRailsBuffered(table, tile);
    drawSlingshotsBuffered(table, tile);
    drawBumpersBuffered(table, tile);
    drawGatesBuffered(table, tile);
    drawDropTargetsBuffered(table, tile);
    drawFlippersBuffered(table, tile);
    drawPlungerBuffered(table, tile);

    if (table.ball.layer == BallLayer::Lower) {
      // Ball is below ramp/platform.
      drawBallBuffered(table.ball, tile);
      drawUpperPlatformBuffered(table, tile);
      drawRampsBuffered(table, tile);
    } else if (table.ball.layer == BallLayer::Ramp) {
      // Ball is on ramp, platform is hinted.
      drawUpperPlatformBuffered(table, tile);
      drawRampsBuffered(table, tile);
      drawBallBuffered(table.ball, tile);
    } else {
      // Ball is on upper platform.
      drawUpperPlatformBuffered(table, tile);
      drawRampsBuffered(table, tile);
      drawUpperBumpersBuffered(table, tile);
      drawBallBuffered(table.ball, tile);
    }
    gfx->draw16bitRGBBitmap(tile.x, tile.y, tileBuffer, tile.w, tile.h);
  }


  void drawHudDirect(const PinballGame& game, bool clearFirst) {
    
    if (clearFirst) {
      gfx->fillRect(0, 0, SCREEN_W, 30, COLOR_BG);
    }

    gfx->setTextSize(1);
    gfx->setTextColor(COLOR_WHITE, COLOR_BG);
    gfx->setCursor(12, 14);
    gfx->print("Score ");
    gfx->print(game.score);

    gfx->setCursor(150, 14);
    gfx->print("Balls ");
    gfx->print(game.ballsRemaining);

    if (game.gameOver) {
      gfx->setTextSize(2);
      gfx->setTextColor(COLOR_RED, COLOR_BG);
      gfx->setCursor(65, 150);
      gfx->print("GAME OVER");
    } else if (prevGameOver) {
      gfx->fillRect(55, 140, 140, 36, COLOR_BG);
    }
    
  }

  void fillBuffer(int w, int h, uint16_t color) {
    const int n = w * h;
    for (int i = 0; i < n; ++i) tileBuffer[i] = color;
  }

  void drawBackgroundBuffered(const PinballTable& table, const Rect& tile) {
    for (int localY = 0; localY < tile.h; ++localY) {
      const int screenY = tile.y + localY;

      const uint16_t* src =
        table.playfieldArt + screenY * table.playfieldWidth + tile.x;

      uint16_t* dst =
        tileBuffer + localY * tile.w;

      for (int localX = 0; localX < tile.w; ++localX) {
        dst[localX] = pgm_read_word(&src[localX]);
      }
    }
  }

  Vec2 lerpVec2(const Vec2& a, const Vec2& b, float t) const {
    return a + (b - a) * t;
  }

  float edgeFunction(const Vec2& a, const Vec2& b, const Vec2& p) const {
    return (p.x - a.x) * (b.y - a.y) - (p.y - a.y) * (b.x - a.x);
  }

  bool pointInTriangle(const Vec2& p, const Vec2& a, const Vec2& b, const Vec2& c) const {
    const float e0 = edgeFunction(a, b, p);
    const float e1 = edgeFunction(b, c, p);
    const float e2 = edgeFunction(c, a, p);

    const bool hasNeg = (e0 < 0.0f) || (e1 < 0.0f) || (e2 < 0.0f);
    const bool hasPos = (e0 > 0.0f) || (e1 > 0.0f) || (e2 > 0.0f);

    return !(hasNeg && hasPos);
  }

  bool pointInRampQuad(const Vec2& p,
                       const Vec2& left0,
                       const Vec2& left1,
                       const Vec2& right0,
                       const Vec2& right1) const {
    return pointInTriangle(p, left0, right0, right1) || pointInTriangle(p, left0, right1, left1);
  }

  void fillQuadBuffered(const Rect& tile,
                        const Vec2& left0,
                        const Vec2& left1,
                        const Vec2& right0,
                        const Vec2& right1,
                        uint16_t color) {
    const float minXf = fminf(fminf(left0.x, left1.x), fminf(right0.x, right1.x));
    const float maxXf = fmaxf(fmaxf(left0.x, left1.x), fmaxf(right0.x, right1.x));
    const float minYf = fminf(fminf(left0.y, left1.y), fminf(right0.y, right1.y));
    const float maxYf = fmaxf(fmaxf(left0.y, left1.y), fmaxf(right0.y, right1.y));

    const int x0 = max(tile.x, (int)floorf(minXf));
    const int y0 = max(tile.y, (int)floorf(minYf));
    const int x1 = min(tile.x + tile.w - 1, (int)ceilf(maxXf));
    const int y1 = min(tile.y + tile.h - 1, (int)ceilf(maxYf));

    if (x1 < x0 || y1 < y0) return;

    for (int py = y0; py <= y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;

      for (int px = x0; px <= x1; ++px) {
        const Vec2 p(float(px) + 0.5f, float(py) + 0.5f);

        if (pointInRampQuad(p, left0, left1, right0, right1)) {
          row[px - tile.x] = color;
        }
      }
    }
  }

  void fillQuadDitheredBuffered(const Rect& tile,
                                const Vec2& left0,
                                const Vec2& left1,
                                const Vec2& right0,
                                const Vec2& right1,
                                uint16_t color,
                                uint8_t coverage) {
    const float minXf = fminf(fminf(left0.x, left1.x), fminf(right0.x, right1.x));
    const float maxXf = fmaxf(fmaxf(left0.x, left1.x), fmaxf(right0.x, right1.x));
    const float minYf = fminf(fminf(left0.y, left1.y), fminf(right0.y, right1.y));
    const float maxYf = fmaxf(fmaxf(left0.y, left1.y), fmaxf(right0.y, right1.y));

    const int x0 = max(tile.x, (int)floorf(minXf));
    const int y0 = max(tile.y, (int)floorf(minYf));
    const int x1 = min(tile.x + tile.w - 1, (int)ceilf(maxXf));
    const int y1 = min(tile.y + tile.h - 1, (int)ceilf(maxYf));

    if (x1 < x0 || y1 < y0) return;

    for (int py = y0; py <= y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;

      for (int px = x0; px <= x1; ++px) {
        const Vec2 p(float(px) + 0.5f, float(py) + 0.5f);

        if (!pointInRampQuad(p, left0, left1, right0, right1)) continue;

        // 75% fill pattern. This keeps the ramp readable without becoming a flat slab.
        if (ditherPasses(px, py, coverage)) {
          row[px - tile.x] = color;
        }
      }
    }
  }

  void fillUpperPlatformBuffered(const Rect& tile, const UpperPlatform& p, uint8_t coverage) {
    if (!p.active) return;

    const int cx = (int)roundf(p.center.x);
    const int cy = (int)roundf(p.center.y);
    const int r = (int)roundf(p.radius);
    const int holeR = (int)roundf(p.holeRadius);

    const int x0 = max(tile.x, cx - r);
    const int y0 = max(tile.y, cy - r);
    const int x1 = min(tile.x + tile.w - 1, cx + r);
    const int y1 = min(tile.y + tile.h - 1, cy + r);

    const int rSq = r * r;
    const int holeRSq = holeR * holeR;

    for (int py = y0; py <= y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;

      for (int px = x0; px <= x1; ++px) {
        const int dx = px - cx;
        const int dy = py - cy;

        if (dx * dx + dy * dy > rSq) continue;

        const int hdx = px - (int)roundf(p.holePos.x);
        const int hdy = py - (int)roundf(p.holePos.y);

        // Transparent hole: do not draw platform pixels here.
        if (hdx * hdx + hdy * hdy <= holeRSq) continue;

        if (ditherPasses(px, py, coverage)) {
          row[px - tile.x] = p.surfaceColor;
        }
      }
    }
  }

  Rect upperPlatformBounds(const UpperPlatform& p) const {
    const int pad = 8;
    const int r = (int)ceilf(p.radius) + pad;

    return clampRect(Rect{
      (int)floorf(p.center.x) - r,
      (int)floorf(p.center.y) - r,
      r * 2 + 1,
      r * 2 + 1 });
  }
  /*
  void drawSensorsDebugBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.sensorCount; ++i) {
      const Sensor& s = table.sensors[i];

      if (!s.active) continue;

      bool eligible = false;

      switch (s.type) {
        case SensorType::ShooterLaneExit:
          eligible = table.ball.layer == BallLayer::Lower;
          break;

        case SensorType::RampEntry:
          eligible = table.ball.layer == BallLayer::Lower;
          break;

        case SensorType::RampExitToUpper:
          eligible = table.ball.layer == BallLayer::Ramp;
          break;

        case SensorType::UpperHoleDrop:
          eligible = table.ball.layer == BallLayer::Upper;
          break;
      }

      const uint16_t c = eligible ? COLOR_RED : darken565(COLOR_RED);

      if (!rectsIntersect(tile, circleBounds(s.pos, s.radius))) continue;

      const int cx = (int)roundf(s.pos.x);
      const int cy = (int)roundf(s.pos.y);
      const int r = max(1, (int)roundf(s.radius));

      drawCircleBuffered(tile, cx, cy, r, c);

      // Crosshair center marker.
      drawLineBuffered(tile, cx - 3, cy, cx + 3, cy, c);
      drawLineBuffered(tile, cx, cy - 3, cx, cy + 3, c);

      // Tiny index tick marks so you can distinguish sensors by count:
      // sensor 0 = no extra tick, sensor 1 = one tick, etc.
      for (size_t tick = 0; tick < i; ++tick) {
        const int tx = cx + 5 + int(tick * 2);
        setPixelBuffered(tile, tx, cy, c);
      }
    }
  } */


  void drawUpperPlatformBuffered(const PinballTable& table, const Rect& tile) {
    if (!table.upperPlatform.active) return;

    const bool upperActive = table.ball.layer == BallLayer::Upper;
    const bool rampActive = table.ball.layer == BallLayer::Ramp;

    // Show faintly before the ball reaches it, but full strength on Upper.
    // If you want it hidden on Lower, change this line to:
    // const uint8_t coverage = upperActive ? 3 : 0;
    const uint8_t coverage = upperActive ? 3 : 1;

    if (coverage == 0) return;

    const UpperPlatform& p = table.upperPlatform;

    if (!rectsIntersect(tile, upperPlatformBounds(p))) return;

    const uint16_t railColor = upperActive ? COLOR_RAMP_RAIL : darken565(COLOR_RAMP_RAIL);
    const uint16_t rimDark = upperActive ? COLOR_DARK : darken565(COLOR_DARK);
    const uint16_t rimLight = upperActive ? COLOR_LIGHTGREY : darken565(COLOR_LIGHTGREY);

    // Soft shadow under the upper platform.
    UpperPlatform shadow = p;
    shadow.center += Vec2(2.0f, 3.0f);
    shadow.holePos += Vec2(2.0f, 3.0f);
    shadow.surfaceColor = p.shadowColor;

    fillUpperPlatformBuffered(tile, shadow, coverage);

    // Platform surface.
    fillUpperPlatformBuffered(tile, p, coverage);

    // Hole rim.
    drawCircleBuffered(
      tile,
      (int)roundf(p.holePos.x),
      (int)roundf(p.holePos.y),
      (int)roundf(p.holeRadius),
      rimDark);

    drawCircleBuffered(
      tile,
      (int)roundf(p.holePos.x),
      (int)roundf(p.holePos.y),
      max(1, (int)roundf(p.holeRadius) - 2),
      rimLight);

    // Upper platform border rails.
    for (size_t i = 0; i < table.upperPlatformRailCount; ++i) {
      const Rail& r = table.upperPlatformRails[i];

      if (rectsIntersect(tile, capsuleBounds(r.a, r.b, r.radius + CAPSULE_VISUAL_RADIUS_BIAS))) {
        drawCapsuleBuffered(tile, r.a, r.b, r.radius, railColor);
      }
    }
  }

  void setPixelBuffered(const Rect& tile, int x, int y, uint16_t color) {
    if (x < tile.x || y < tile.y || x >= tile.x + tile.w || y >= tile.y + tile.h) return;
    tileBuffer[(y - tile.y) * tile.w + (x - tile.x)] = color;
  }

  uint16_t lighten565(uint16_t c) const {
    uint16_t r = (c >> 11) & 0x1F;
    uint16_t g = (c >> 5) & 0x3F;
    uint16_t b = c & 0x1F;

    // Move 60% toward white.
    // The previous 35% is subtle on RGB565, especially on white/bright rails.
    r = r + ((31 - r) * 60) / 100;
    g = g + ((63 - g) * 60) / 100;
    b = b + ((31 - b) * 60) / 100;

    return (r << 11) | (g << 5) | b;
  }

  uint16_t darken565(uint16_t c) const {
    uint16_t r = (c >> 11) & 0x1F;
    uint16_t g = (c >> 5) & 0x3F;
    uint16_t b = c & 0x1F;

    // Keep 55% of the original brightness.
    r = (r * 55) / 100;
    g = (g * 55) / 100;
    b = (b * 55) / 100;

    return (r << 11) | (g << 5) | b;
  }

  void drawLineBuffered(const Rect& tile, int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
      setPixelBuffered(tile, x0, y0, color);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) {
        err += dy;
        x0 += sx;
      }
      if (e2 <= dx) {
        err += dx;
        y0 += sy;
      }
    }
  }

  void drawRectBuffered(const Rect& tile, int x, int y, int w, int h, uint16_t color) {
    drawLineBuffered(tile, x, y, x + w - 1, y, color);
    drawLineBuffered(tile, x, y + h - 1, x + w - 1, y + h - 1, color);
    drawLineBuffered(tile, x, y, x, y + h - 1, color);
    drawLineBuffered(tile, x + w - 1, y, x + w - 1, y + h - 1, color);
  }

  void fillRectBuffered(const Rect& tile, int x, int y, int w, int h, uint16_t color) {
    int x0 = max(x, tile.x);
    int y0 = max(y, tile.y);
    int x1 = min(x + w, tile.x + tile.w);
    int y1 = min(y + h, tile.y + tile.h);

    for (int py = y0; py < y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;
      for (int px = x0; px < x1; ++px) {
        row[px - tile.x] = color;
      }
    }
  }

  void drawCircleBuffered(const Rect& tile, int cx, int cy, int r, uint16_t color) {
    int x = -r;
    int y = 0;
    int err = 2 - 2 * r;

    do {
      setPixelBuffered(tile, cx - x, cy + y, color);
      setPixelBuffered(tile, cx - y, cy - x, color);
      setPixelBuffered(tile, cx + x, cy - y, color);
      setPixelBuffered(tile, cx + y, cy + x, color);
      int e2 = err;
      if (e2 <= y) err += ++y * 2 + 1;
      if (e2 > x || err > y) err += ++x * 2 + 1;
    } while (x < 0);
  }

  void fillCircleBuffered(const Rect& tile, int cx, int cy, int r, uint16_t color) {
    const int r2 = r * r;
    int y0 = max(cy - r, tile.y);
    int y1 = min(cy + r, tile.y + tile.h - 1);
    int xMinTile = tile.x;
    int xMaxTile = tile.x + tile.w - 1;

    for (int y = y0; y <= y1; ++y) {
      int dy = y - cy;
      int dxLimit = (int)sqrtf((float)(r2 - dy * dy));
      int x0 = max(cx - dxLimit, xMinTile);
      int x1 = min(cx + dxLimit, xMaxTile);
      for (int x = x0; x <= x1; ++x) {
        tileBuffer[(y - tile.y) * tile.w + (x - tile.x)] = color;
      }
    }
  }

  void drawThickLineBuffered(const Rect& tile, int x0, int y0, int x1, int y1, int thickness, uint16_t color) {
    if (thickness <= 1) {
      drawLineBuffered(tile, x0, y0, x1, y1, color);
      return;
    }

    const float dx = float(x1 - x0);
    const float dy = float(y1 - y0);
    const float len = sqrtf(dx * dx + dy * dy);
    if (len <= 0.001f) return;

    const float nx = -dy / len;
    const float ny = dx / len;
    const int half = thickness / 2;

    for (int i = -half; i <= half; ++i) {
      int ox = (int)roundf(nx * i);
      int oy = (int)roundf(ny * i);
      drawLineBuffered(tile, x0 + ox, y0 + oy, x1 + ox, y1 + oy, color);
    }
  }

  void drawCapsuleBuffered(const Rect& tile, const Vec2& a, const Vec2& b, float radius, uint16_t color) {
    const Vec2 ab = b - a;
    const float abLenSq = lengthSq(ab);

    if (abLenSq <= 0.000001f) {
      fillCircleBuffered(tile, (int)a.x, (int)a.y, (int)ceilf(radius), color);
      return;
    }

    // Slight raster bias makes radius-1 and radius-2 rails read as continuous
    // filled capsules instead of thin broken diagonal strokes.
    const float drawRadius = radius + CAPSULE_VISUAL_RADIUS_BIAS;
    const float drawRadiusSq = drawRadius * drawRadius;

    const uint16_t highlightColor = lighten565(color);
    const uint16_t shadowColor = darken565(color);

    const int x0 = max(tile.x, (int)floorf(fminf(a.x, b.x) - drawRadius - 1.0f));
    const int y0 = max(tile.y, (int)floorf(fminf(a.y, b.y) - drawRadius - 1.0f));
    const int x1 = min(tile.x + tile.w - 1, (int)ceilf(fmaxf(a.x, b.x) + drawRadius + 1.0f));
    const int y1 = min(tile.y + tile.h - 1, (int)ceilf(fmaxf(a.y, b.y) + drawRadius + 1.0f));

    if (x1 < x0 || y1 < y0) return;

    const float highlightCutoff = drawRadius * CAPSULE_HIGHLIGHT_THRESHOLD;
    const float shadowCutoff = drawRadius * CAPSULE_SHADOW_THRESHOLD;

    for (int py = y0; py <= y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;

      for (int px = x0; px <= x1; ++px) {
        // Pixel-center sampling gives cleaner diagonals than integer-point sampling.
        const Vec2 p(float(px) + 0.5f, float(py) + 0.5f);

        const Vec2 ap = p - a;
        float t = dot(ap, ab) / abLenSq;
        t = clampFloat(t, 0.0f, 1.0f);

        const Vec2 closest = a + ab * t;
        const Vec2 delta = p - closest;
        const float distSq = lengthSq(delta);

        if (distSq > drawRadiusSq) continue;

        // Cheap fixed-light bevel.
        // No sqrt, no alpha blend, no second capsule pass.
        const float shade = delta.x * CAPSULE_LIGHT_X + delta.y * CAPSULE_LIGHT_Y;

        uint16_t shadedColor = color;

        if (shade > highlightCutoff) {
          shadedColor = highlightColor;
        } else if (shade < shadowCutoff) {
          shadedColor = shadowColor;
        }

        row[px - tile.x] = shadedColor;
      }
    }
  }

  void drawGridBuffered(const Rect& tile) {
    for (int x = 0; x < SCREEN_W; x += 20) {
      drawLineBuffered(tile, x, 0, x, SCREEN_H - 1, COLOR_DARK);
    }
    for (int y = 0; y < SCREEN_H; y += 20) {
      drawLineBuffered(tile, 0, y, SCREEN_W - 1, y, COLOR_DARK);
    }
  }

  void drawRailsBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.railCount; ++i) {
      const Rail& r = table.rails[i];
      if (rectsIntersect(tile, capsuleBounds(r.a, r.b, r.radius + CAPSULE_VISUAL_RADIUS_BIAS))) {
        drawCapsuleBuffered(tile, r.a, r.b, r.radius, r.color);
      }
    }
  }

  void drawSlingshotsBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.slingshotCount; ++i) {
      const Slingshot& s = table.slingshots[i];

      const float wallVisualRadius = s.radius + CAPSULE_VISUAL_RADIUS_BIAS;
      const float kickVisualRadius = s.radius + 1.0f + CAPSULE_VISUAL_RADIUS_BIAS;

      if (rectsIntersect(tile, capsuleBounds(s.wallA0, s.wallA1, wallVisualRadius))) {
        drawCapsuleBuffered(tile, s.wallA0, s.wallA1, s.radius, COLOR_LIGHTGREY);
      }

      if (rectsIntersect(tile, capsuleBounds(s.wallB0, s.wallB1, wallVisualRadius))) {
        drawCapsuleBuffered(tile, s.wallB0, s.wallB1, s.radius, COLOR_LIGHTGREY);
      }

      const uint16_t kickColor = s.lit ? s.litColor : s.color;

      if (rectsIntersect(tile, capsuleBounds(s.kick0, s.kick1, kickVisualRadius))) {
        drawCapsuleBuffered(tile, s.kick0, s.kick1, s.radius + 1.0f, kickColor);
      }
    }
  }

  void drawGatesBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.gateCount; ++i) {
      const Gate& g = table.gates[i];

      if (!g.active) continue;

      const float visualRadius = g.radius + CAPSULE_VISUAL_RADIUS_BIAS;

      if (rectsIntersect(tile, capsuleBounds(g.a, g.b, visualRadius))) {
        drawCapsuleBuffered(tile, g.a, g.b, g.radius, g.color);
      }
    }
  }

  void drawDropTargetsBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.dropTargetCount; ++i) {
      const DropTarget& t = table.dropTargets[i];

      const uint16_t c = t.active ? t.color : t.downColor;
      const float visualRadius = t.radius + CAPSULE_VISUAL_RADIUS_BIAS;

      if (rectsIntersect(tile, capsuleBounds(t.a, t.b, visualRadius))) {
        drawCapsuleBuffered(tile, t.a, t.b, t.radius, c);
      }
    }
  }

  void drawUpperBumpersBuffered(const PinballTable& table, const Rect& tile) {
    if (table.ball.layer != BallLayer::Upper) return;

    for (size_t i = 0; i < table.upperBumperCount; ++i) {
      const Bumper& b = table.upperBumpers[i];

      if (!rectsIntersect(tile, circleBounds(b.pos, b.radius + 3))) continue;

      const uint16_t c = b.lit ? b.litColor : b.color;

      fillCircleBuffered(
        tile,
        (int)b.pos.x,
        (int)b.pos.y,
        (int)b.radius,
        c);

      drawCircleBuffered(
        tile,
        (int)b.pos.x,
        (int)b.pos.y,
        (int)b.radius + 2,
        COLOR_ORANGE);
    }
  }

  void drawBumpersBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.bumperCount; ++i) {
      const Bumper& b = table.bumpers[i];
      if (!rectsIntersect(tile, circleBounds(b.pos, b.radius + 3))) continue;
      const uint16_t c = b.lit ? b.litColor : b.color;
      fillCircleBuffered(tile, (int)b.pos.x, (int)b.pos.y, (int)b.radius, c);
      drawCircleBuffered(tile, (int)b.pos.x, (int)b.pos.y, (int)b.radius + 2, COLOR_ORANGE);
    }
  }

  void drawRampSegmentBuffered(const Rect& tile, const RampSegment& r, uint8_t coverage) {
    if (!r.active || coverage == 0) return;

    const uint16_t surfaceColor = (coverage <= 1) ? darken565(r.surfaceColor) : r.surfaceColor;
    const uint16_t shadowColor = (coverage <= 1) ? darken565(r.shadowColor) : r.shadowColor;
    const uint16_t railColor = (coverage <= 1) ? darken565(r.railColor) : r.railColor;
    const uint16_t stripeColor = (coverage <= 1) ? darken565(r.stripeColor) : r.stripeColor;

    const Vec2 shadowOffset(2.0f, 3.0f);

    const Vec2 sl0 = r.left0 + shadowOffset;
    const Vec2 sl1 = r.left1 + shadowOffset;
    const Vec2 sr0 = r.right0 + shadowOffset;
    const Vec2 sr1 = r.right1 + shadowOffset;

    fillQuadDitheredBuffered(tile, sl0, sl1, sr0, sr1, shadowColor, coverage);
    fillQuadDitheredBuffered(tile, r.left0, r.left1, r.right0, r.right1, surfaceColor, coverage);

  // Crossbars.
    for (int i = 1; i <= 3; ++i) {
      const float t = float(i) * 0.25f;

      Vec2 left = lerpVec2(r.left0, r.left1, t);
      Vec2 right = lerpVec2(r.right0, r.right1, t);

      Vec2 across = right - left;
      const float acrossLen = length(across);

      if (acrossLen > 0.001f) {
        Vec2 dir = across / acrossLen;

        left += dir * 5.0f;
        right -= dir * 5.0f;

        drawLineBuffered(
          tile,
          (int)roundf(left.x),
          (int)roundf(left.y),
          (int)roundf(right.x),
          (int)roundf(right.y),
          stripeColor);
      }
    }


    // Side rail shadows.
    drawCapsuleBuffered(
      tile,
      r.left0 + Vec2(1.0f, 1.0f),
      r.left1 + Vec2(1.0f, 1.0f),
      r.railRadius,
      shadowColor);

    drawCapsuleBuffered(
      tile,
      r.right0 + Vec2(1.0f, 1.0f),
      r.right1 + Vec2(1.0f, 1.0f),
      r.railRadius,
      shadowColor);

    // Side rails.
    drawCapsuleBuffered(
      tile,
      r.left0,
      r.left1,
      r.railRadius,
      railColor);

    drawCapsuleBuffered(
      tile,
      r.right0,
      r.right1,
      r.railRadius,
      railColor);

    // Entrance/exit lips: visual only.
    Vec2 entryMid = (r.left0 + r.right0) * 0.5f;
    Vec2 exitMid = (r.left1 + r.right1) * 0.5f;

    Vec2 entryAcross = normalize(r.right0 - r.left0);
    Vec2 exitAcross = normalize(r.right1 - r.left1);

    if (lengthSq(entryAcross) > 0.00001f) {
      Vec2 a = entryMid - entryAcross * 7.0f;
      Vec2 b = entryMid + entryAcross * 7.0f;

      drawLineBuffered(
        tile,
        (int)roundf(a.x),
        (int)roundf(a.y),
        (int)roundf(b.x),
        (int)roundf(b.y),
        stripeColor);
    }

    if (lengthSq(exitAcross) > 0.00001f) {
      Vec2 a = exitMid - exitAcross * 6.0f;
      Vec2 b = exitMid + exitAcross * 6.0f;

      drawLineBuffered(
        tile,
        (int)roundf(a.x),
        (int)roundf(a.y),
        (int)roundf(b.x),
        (int)roundf(b.y),
        stripeColor);
    }
  }

  void drawRampsBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.rampSegmentCount; ++i) {
      const RampSegment& r = table.ramps[i];

      if (!r.active) continue;

      uint8_t rampCoverage = 1;  // 25% while inactive/lower

      if (table.ball.layer == BallLayer::Ramp || table.ball.layer == BallLayer::Upper) {
        rampCoverage = 3;  // 75% while active
      }

      if (rectsIntersect(tile, rampSegmentBounds(r))) {
        drawRampSegmentBuffered(tile, r, rampCoverage);
      }
    }
  }

  void drawFlippersBuffered(const PinballTable& table, const Rect& tile) {
    for (size_t i = 0; i < table.flipperCount; ++i) {
      const Flipper& f = table.flippers[i];

      const Vec2 tip = f.tip();
      const float visualRadius = f.radius + CAPSULE_VISUAL_RADIUS_BIAS;

      if (rectsIntersect(tile, capsuleBounds(f.pivot, tip, visualRadius))) {
        drawCapsuleBuffered(tile, f.pivot, tip, f.radius, f.color);
      }
    }
  }

  void drawPlungerBuffered(const PinballTable& table, const Rect& tile) {
    const Plunger& p = table.plunger;
    drawRectBuffered(tile, 236, 245, 4, 55, COLOR_RED);
    int fillH = (int)(p.charge * 51.0f);
    if (fillH > 0) {
      fillRectBuffered(tile, 236, 298 - fillH, 4, fillH, COLOR_RED);
    }
  }

  void drawBallBuffered(const Ball& ball, const Rect& tile) {
    const float r = ball.radius;
    const float outlineR = r + 1.15f;

    if (!rectsIntersect(tile, circleBounds(ball.pos, outlineR))) return;

    const float cx = ball.pos.x;
    const float cy = ball.pos.y;

    const int x0 = max(tile.x, (int)floorf(cx - outlineR - 1.0f));
    const int y0 = max(tile.y, (int)floorf(cy - outlineR - 1.0f));
    const int x1 = min(tile.x + tile.w - 1, (int)ceilf(cx + outlineR + 1.0f));
    const int y1 = min(tile.y + tile.h - 1, (int)ceilf(cy + outlineR + 1.0f));

    const float outlineRSq = outlineR * outlineR;
    const float bodyRSq = r * r;

    const uint16_t outlineColor = COLOR_DARK;
    const uint16_t bodyColor = COLOR_LIGHTGREY;
    const uint16_t shadeColor = COLOR_GREY;
    const uint16_t highlightColor = COLOR_WHITE;

    // Small highlight offset toward your fake light direction.
    // Keep this subtle so the ball stays readable at speed.
    const float hx = cx + CAPSULE_LIGHT_X * r * 0.35f;
    const float hy = cy + CAPSULE_LIGHT_Y * r * 0.35f;
    const float highlightR = max(1.15f, r * 0.28f);
    const float highlightRSq = highlightR * highlightR;

    // Shadow spot opposite the fake light direction.
    const float sx = cx - CAPSULE_LIGHT_X * r * 0.35f;
    const float sy = cy - CAPSULE_LIGHT_Y * r * 0.35f;
    const float shadowR = max(1.25f, r * 0.34f);
    const float shadowRSq = shadowR * shadowR;

    for (int py = y0; py <= y1; ++py) {
      uint16_t* row = tileBuffer + (py - tile.y) * tile.w;

      for (int px = x0; px <= x1; ++px) {
        const float fx = float(px) + 0.5f;
        const float fy = float(py) + 0.5f;

        const float dx = fx - cx;
        const float dy = fy - cy;
        const float dSq = dx * dx + dy * dy;

        if (dSq > outlineRSq) continue;

        uint16_t c;

        if (dSq > bodyRSq) {
          c = outlineColor;
        } else {
          c = bodyColor;

          // Very small shadow patch near the opposite rim.
          const float sdx = fx - sx;
          const float sdy = fy - sy;
          const float sSq = sdx * sdx + sdy * sdy;

          if (sSq < shadowRSq && dSq > bodyRSq * 0.35f) {
            c = shadeColor;
          }

          // Small highlight patch near the light-facing side.
          const float hdx = fx - hx;
          const float hdy = fy - hy;
          const float hSq = hdx * hdx + hdy * hdy;

          if (hSq < highlightRSq) {
            c = highlightColor;
          }
        }

        row[px - tile.x] = c;
      }
    }
  }

  Rect clampRect(Rect r) const {
    if (r.x < 0) {
      r.w += r.x;
      r.x = 0;
    }
    if (r.y < 0) {
      r.h += r.y;
      r.y = 0;
    }
    if (r.x + r.w > SCREEN_W) r.w = SCREEN_W - r.x;
    if (r.y + r.h > SCREEN_H) r.h = SCREEN_H - r.y;
    if (r.w < 0) r.w = 0;
    if (r.h < 0) r.h = 0;
    return r;
  }

  Rect expandRect(Rect r, int amount) const {
    r.x -= amount;
    r.y -= amount;
    r.w += amount * 2;
    r.h += amount * 2;
    return clampRect(r);
  }

  Rect ballBounds(const Vec2& p, float radius) const {
    const int r = (int)ceilf(radius) + 4;
    return clampRect(Rect{ (int)floorf(p.x) - r, (int)floorf(p.y) - r, r * 2 + 1, r * 2 + 1 });
  }

  Rect circleBounds(const Vec2& p, float radius) const {
    const int r = (int)ceilf(radius) + 4;
    return clampRect(Rect{ (int)floorf(p.x) - r, (int)floorf(p.y) - r, r * 2 + 1, r * 2 + 1 });
  }

  Rect rampSegmentBounds(const RampSegment& r) const {
    const float pad = r.railRadius + 6.0f;

    const float minXf = fminf(fminf(r.left0.x, r.left1.x), fminf(r.right0.x, r.right1.x)) - pad;
    const float maxXf = fmaxf(fmaxf(r.left0.x, r.left1.x), fmaxf(r.right0.x, r.right1.x)) + pad;
    const float minYf = fminf(fminf(r.left0.y, r.left1.y), fminf(r.right0.y, r.right1.y)) - pad;
    const float maxYf = fmaxf(fmaxf(r.left0.y, r.left1.y), fmaxf(r.right0.y, r.right1.y)) + pad;

    const int x0 = (int)floorf(minXf);
    const int y0 = (int)floorf(minYf);
    const int x1 = (int)ceilf(maxXf);
    const int y1 = (int)ceilf(maxYf);

    return clampRect(Rect{ x0, y0, x1 - x0 + 1, y1 - y0 + 1 });
  }

  Rect capsuleBounds(const Vec2& a, const Vec2& b, float radius) const {
    const int pad = (int)ceilf(radius) + 6;
    const int minX = (int)floorf(fminf(a.x, b.x)) - pad;
    const int minY = (int)floorf(fminf(a.y, b.y)) - pad;
    const int maxX = (int)ceilf(fmaxf(a.x, b.x)) + pad;
    const int maxY = (int)ceilf(fmaxf(a.y, b.y)) + pad;
    return clampRect(Rect{ minX, minY, maxX - minX + 1, maxY - minY + 1 });
  }

  bool rectValid(const Rect& r) const {
    return r.w > 0 && r.h > 0;
  }

  bool rectsIntersect(const Rect& a, const Rect& b) const {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
  }

  Rect unionRect(const Rect& a, const Rect& b) const {
    const int x0 = min(a.x, b.x);
    const int y0 = min(a.y, b.y);
    const int x1 = max(a.x + a.w, b.x + b.w);
    const int y1 = max(a.y + a.h, b.y + b.h);
    return clampRect(Rect{ x0, y0, x1 - x0, y1 - y0 });
  }

  void addRect(Rect* dirty, size_t& dirtyCount, Rect r) {
    r = expandRect(clampRect(r), 2);
    if (!rectValid(r)) return;

    if (dirtyCount >= MAX_DIRTY_RECTS) {
      dirty[0] = unionRect(dirty[0], r);
      return;
    }

    dirty[dirtyCount++] = r;
  }

  void mergeDirtyRects(Rect* dirty, size_t& dirtyCount) {
    bool changed = true;

    while (changed) {
      changed = false;

      for (size_t i = 0; i < dirtyCount; ++i) {
        for (size_t j = i + 1; j < dirtyCount; ++j) {
          Rect expandedI = expandRect(dirty[i], 6);
          Rect expandedJ = expandRect(dirty[j], 6);

          if (rectsIntersect(expandedI, expandedJ)) {
            dirty[i] = unionRect(dirty[i], dirty[j]);
            dirty[j] = dirty[dirtyCount - 1];
            dirtyCount--;
            changed = true;
            break;
          }
        }
        if (changed) break;
      }
    }
  }

  bool ditherPasses(int x, int y, uint8_t coverage) const {
    const uint8_t pattern = uint8_t((x + y) & 3);

    switch (coverage) {
      case 1: return pattern == 0;  // 25%
      case 2: return pattern < 2;   // 50%
      case 3: return pattern != 0;  // 75%
      default: return true;         // 100%
    }
  }
};
