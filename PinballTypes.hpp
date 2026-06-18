#pragma once

#include "PinballConfig.hpp"
#include "PinballMath.hpp"

enum class SensorType : uint8_t {
  ShooterLaneExit,
  RampEntry,
  RampExitToUpper,
  UpperHoleDrop
};

struct TableRules {
  uint8_t startingBalls;
  uint16_t bumperScore;
  uint16_t slingshotScore;
  uint16_t launchScore;
  uint16_t dropTargetScore;
  uint16_t dropTargetGroupCompleteScore;

  TableRules()
    : startingBalls(5),
      bumperScore(100),
      slingshotScore(250),
      launchScore(10),
      dropTargetScore(500),
      dropTargetGroupCompleteScore(2500) {}
};


enum class BallLayer : uint8_t {
  Lower,
  Ramp,
  Upper
};

struct Ball {
  Vec2 pos;
  Vec2 prevPos;
  Vec2 vel;
  float radius;
  float mass;
  float restitution;
  bool active;
  BallLayer layer;
  float spin;
  Ball()
    : pos(120.0f, 260.0f), prevPos(pos), vel(0.0f, 0.0f), radius(4.0f), mass(1.0f), restitution(0.78f), active(true), layer(BallLayer::Lower), spin(0.0f) {}
};

struct Rail {
  Vec2 a;
  Vec2 b;
  float radius;
  uint16_t color;
  float restitution;
};

struct RampSegment {
  Vec2 left0;
  Vec2 left1;
  Vec2 right0;
  Vec2 right1;

  float railRadius;
  float restitution;

  uint16_t surfaceColor;
  uint16_t shadowColor;
  uint16_t stripeColor;
  uint16_t railColor;

  bool active;
};

struct Bumper {
  Vec2 pos;
  float radius;
  float kick;
  uint16_t color;
  uint16_t litColor;
  bool lit;
  uint8_t cooldown;
};

struct Flipper {
  Vec2 pivot;
  float length;
  float radius;
  float baseAngle;
  float rotation;
  float maxRotation;
  float currentAngularVelocity;
  int8_t sign;
  bool pressed;
  uint16_t color;

  Vec2 tip() const {
    const float angle = baseAngle + float(sign) * rotation;

    return Vec2(
      pivot.x + cosf(angle) * length,
      pivot.y + sinf(angle) * length);
  }
};

struct Slingshot {
  Vec2 wallA0;
  Vec2 wallA1;
  Vec2 wallB0;
  Vec2 wallB1;
  Vec2 kick0;
  Vec2 kick1;
  Vec2 kickDir;

  float radius;
  float restitution;
  float kickStrength;

  uint16_t color;
  uint16_t litColor;
  bool lit;
  uint8_t cooldown;
};

struct Gate {
  Vec2 a;
  Vec2 b;

  float radius;
  float restitution;

  uint16_t color;
  bool active;
};

struct Sensor {
  Vec2 pos;
  float radius;

  bool active;
  bool wasInside;

  SensorType type;

  int16_t linkedRampIndex;
  int16_t linkedGateIndex;

  Vec2 dropPos;
  Vec2 dropVel;
  float maxTriggerSpeed;
};

struct DropTarget {
  Vec2 a;
  Vec2 b;
  float kick;
  float radius;
  float restitution;
  uint16_t color;
  uint16_t downColor;

  bool active;
  uint8_t group;
};

struct DropTargetGroup {
  uint8_t firstTarget;
  uint8_t targetCount;

  bool resetPending;
  uint16_t resetTimer;
  uint16_t resetDelay;
};

struct Plunger {
  Vec2 ballRestPos;
  float charge;
  bool charging;
};

struct UpperPlatform {
  Vec2 center;
  float radius;

  Vec2 holePos;
  float holeRadius;
  float holeMaxSpeed;

  uint16_t surfaceColor;
  uint16_t shadowColor;
  uint16_t railColor;

  bool active;
};

struct PlayfieldEvents {
  bool bumperHit;
  uint8_t bumperIndex;

  bool leftSlingshotHit;
  bool rightSlingshotHit;

  bool shooterLaneSensorHit;

  bool dropTargetHit;
  uint8_t dropTargetIndex;
  bool dropTargetGroupComplete;
  uint8_t dropTargetGroupIndex;

  bool drained;
  bool launched;

  void clear() {
    bumperHit = false;
    bumperIndex = 255;

    leftSlingshotHit = false;
    rightSlingshotHit = false;

    shooterLaneSensorHit = false;

    dropTargetHit = false;
    dropTargetIndex = 255;
    dropTargetGroupComplete = false;
    dropTargetGroupIndex = 255;

    drained = false;
    launched = false;
  }
};
