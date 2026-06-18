#pragma once

#include "TableDefinition.hpp"
#include "PinballConfig.hpp"
#include "TableArt.h"

namespace StarterTableIndex {
static constexpr int16_t SHOOTER_LANE_GATE = 0;
static constexpr int16_t SHOOTER_LANE_EXIT_SENSOR = 0;
static constexpr int16_t LEFT_FLIPPER = 0;
static constexpr int16_t RIGHT_FLIPPER = 1;
static constexpr int16_t LOWER_RAMP_ENTRY_SEGMENT = 0;
}

#ifndef ARRAY_COUNT
#define ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

static const TableRules STARTER_TABLE_RULES = TableRules();

static const Flipper STARTER_TABLE_FLIPPERS[] = {
  { Vec2(64.0f, 301.0f),
    38.0f,
    3.0f,
    degToRad(29.0f),
    0.0f,
    degToRad(62.0f),
    0.0f,
    -1,
    false,
    COLOR_RED },

  { Vec2(155.0f, 301.0f),
    38.0f,
    3.0f,
    degToRad(151.0f),
    0.0f,
    degToRad(62.0f),
    0.0f,
    1,
    false,
    COLOR_RED }
};

static const Bumper STARTER_TABLE_BUMPERS[] = {
  { Vec2(100.0f, 100.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 },

  { Vec2(160.0f, 120.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 },

  { Vec2(120.0f, 140.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 }
};

static const Bumper STARTER_TABLE_UPPER_BUMPERS[] = {
  { Vec2(151.0f, 157.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 },

  { Vec2(123.0f, 190.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 },

  { Vec2(179.0f, 190.0f),
    6.0f,
    275.0f,
    COLOR_YELLOW,
    COLOR_RED,
    false,
    0 }
};

static const Slingshot STARTER_TABLE_SLINGSHOTS[] = {
  { Vec2(39.0f, 226.0f),
    Vec2(43.0f, 258.0f),

    Vec2(43.0f, 258.0f),
    Vec2(66.0f, 276.0f),

    Vec2(66.0f, 276.0f),
    Vec2(39.0f, 226.0f),

    normalize(Vec2(0.85f, -0.55f)),

    1.0f,
    0.65f,
    275.0f,

    COLOR_BLUE,
    COLOR_CYAN,

    false,
    0 },

  { Vec2(180.0f, 226.0f),
    Vec2(176.0f, 258.0f),

    Vec2(176.0f, 258.0f),
    Vec2(153.0f, 276.0f),

    Vec2(153.0f, 276.0f),
    Vec2(180.0f, 226.0f),

    normalize(Vec2(-0.85f, -0.55f)),

    1.0f,
    0.65f,
    275.0f,

    COLOR_BLUE,
    COLOR_CYAN,

    false,
    0 }
};

static const DropTarget STARTER_TABLE_DROP_TARGETS[] = {
  { Vec2(10.0f, 65.0f),
    Vec2(10.0f, 75.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    0 },

  { Vec2(10.0f, 85.0f),
    Vec2(10.0f, 95.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    0 },

  { Vec2(10.0f, 105.0f),
    Vec2(10.0f, 115.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    0 },

  { Vec2(101.0f, 47.0f),
    Vec2(111.0f, 45.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    1 },

  { Vec2(127.0f, 46.0f),
    Vec2(137.0f, 48.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    1 },

  { Vec2(148.0f, 53.0f),
    Vec2(156.0f, 56.0f),
    50.0f,
    1.0f,
    0.7f,
    COLOR_GREEN,
    COLOR_DARKGREEN,
    true,
    1 }
};

static const DropTargetGroup STARTER_TABLE_DROP_TARGET_GROUPS[] = {
  { 0,
    3,
    false,
    0,
    45 },

  { 3,
    3,
    false,
    0,
    45 }
};

static const Gate STARTER_TABLE_GATES[] = {
  { Vec2(219.0f, 92.0f),
    Vec2(235.0f, 86.0f),
    1.0f,
    0.82f,
    COLOR_LIGHTGREY,
    false },

  { Vec2(4.0f, 198.0f),
    Vec2(16.0f, 213.0f),
    1.0f,
    0.82f,
    COLOR_LIGHTGREY,
    true },

  { Vec2(215.0f, 198.0f),
    Vec2(203.0f, 213.0f),
    1.0f,
    0.82f,
    COLOR_LIGHTGREY,
    true }
};

static const Sensor STARTER_TABLE_SENSORS[] = {
  { Vec2(219.0f, 75.0f),
    10.0f,
    true,
    false,
    SensorType::ShooterLaneExit,

    -1,
    StarterTableIndex::SHOOTER_LANE_GATE,

    Vec2(0.0f, 0.0f),
    Vec2(0.0f, 0.0f),
    0.0f },

  { Vec2(195.0f, 108.84f),
    8.0f,
    true,
    false,
    SensorType::RampEntry,

    StarterTableIndex::LOWER_RAMP_ENTRY_SEGMENT,
    -1,

    Vec2(0.0f, 0.0f),
    Vec2(0.0f, 0.0f),
    0.0f },

  { Vec2(182.0f, 139.5f),
    9.0f,
    true,
    false,
    SensorType::RampExitToUpper,

    3,
    -1,

    Vec2(0.0f, 0.0f),
    Vec2(0.0f, 0.0f),
    0.0f },

  { Vec2(193.0f, 226.0f),
    9.0f,
    true,
    false,
    SensorType::UpperHoleDrop,

    -1,
    -1,

    Vec2(193.0f, 226.0f),
    Vec2(0.0f, 0.0f),
    20.0f }
};

static const Rail STARTER_TABLE_RAILS[] = {
  // Outer cabinet and upper border.
  {
    Vec2(74.0f, 2.0f),
    Vec2(160.0f, 2.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(2.0f, 42.0f),
    Vec2(2.0f, 318.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(237.0f, 50.0f),
    Vec2(237.0f, 318.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(160.0f, 2.0f),
    Vec2(198.0f, 10.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(198.0f, 10.0f),
    Vec2(224.0f, 28.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(224.0f, 28.0f),
    Vec2(237.0f, 50.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(2.0f, 42.0f),
    Vec2(16.0f, 22.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(16.0f, 22.0f),
    Vec2(36.0f, 9.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(36.0f, 9.0f),
    Vec2(74.0f, 2.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.70f },

  // Plunger and shooter lane.
  {
    Vec2(217.0f, 286.0f),
    Vec2(233.0f, 286.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.75f },

  { Vec2(217.0f, 92.0f),
    Vec2(217.0f, 318.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  // Upper playfield arch.
  {
    Vec2(70.0f, 50.0f),
    Vec2(81.0f, 44.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(81.0f, 44.0f),
    Vec2(94.0f, 40.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(94.0f, 40.0f),
    Vec2(111.0f, 38.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(111.0f, 38.0f),
    Vec2(131.0f, 40.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(131.0f, 40.0f),
    Vec2(154.0f, 48.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  { Vec2(154.0f, 48.0f),
    Vec2(175.0f, 62.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.70f },

  // Drain guards.
  {
    Vec2(17.0f, 171.0f),
    Vec2(4.0f, 191.0f),
    1.0f,
    COLOR_MAGENTA,
    0.95f },

  { Vec2(202.0f, 171.0f),
    Vec2(215.0f, 191.0f),
    1.0f,
    COLOR_MAGENTA,
    0.95f },

  { Vec2(17.0f, 171.0f),
    Vec2(4.0f, 151.0f),
    1.0f,
    COLOR_MAGENTA,
    0.95f },

  { Vec2(202.0f, 171.0f),
    Vec2(215.0f, 151.0f),
    1.0f,
    COLOR_MAGENTA,
    0.95f },

  // Inlanes and return guides.
  {
    Vec2(17.0f, 214.0f),
    Vec2(23.0f, 273.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.65f },

  { Vec2(202.0f, 214.0f),
    Vec2(196.0f, 273.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.65f },

  { Vec2(23.0f, 273.0f),
    Vec2(62.0f, 298.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.60f },

  { Vec2(196.0f, 273.0f),
    Vec2(157.0f, 298.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.60f },

  // Bottom drain/outlane rails.
  {
    Vec2(2.0f, 286.0f),
    Vec2(47.0f, 318.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.80f },

  { Vec2(217.0f, 286.0f),
    Vec2(172.0f, 318.0f),
    2.0f,
    COLOR_LIGHTGREY,
    0.80f },

  // One-way lower ramp blocker.
  {
    Vec2(188.0f, 111.0f),
    Vec2(204.0f, 117.0f),
    1.0f,
    COLOR_LIGHTGREY,
    0.75f }
};

static const RampSegment STARTER_TABLE_RAMPS[] = {
  { Vec2(187.0f, 106.0f),
    Vec2(185.0f, 94.0f),

    Vec2(203.0f, 117.0f),
    Vec2(205.0f, 103.0f),

    1.0f,
    0.40f,

    COLOR_RAMP_SURFACE,
    COLOR_RAMP_SHADOW,
    COLOR_RAMP_STRIPE,
    COLOR_RAMP_RAIL,

    true },

  { Vec2(185.0f, 119.0f),
    Vec2(187.0f, 106.0f),

    Vec2(200.0f, 130.0f),
    Vec2(204.0f, 117.0f),

    1.0f,
    0.72f,

    COLOR_RAMP_SURFACE,
    COLOR_RAMP_SHADOW,
    COLOR_RAMP_STRIPE,
    COLOR_RAMP_RAIL,

    true },

  { Vec2(177.0f, 131.0f),
    Vec2(185.0f, 119.0f),

    Vec2(193.0f, 142.0f),
    Vec2(200.0f, 130.0f),

    1.0f,
    0.72f,

    COLOR_RAMP_SURFACE,
    COLOR_RAMP_SHADOW,
    COLOR_RAMP_STRIPE,
    COLOR_RAMP_RAIL,

    true },

  { Vec2(168.0f, 142.0f),
    Vec2(177.0f, 131.0f),

    Vec2(185.0f, 154.0f),
    Vec2(193.0f, 142.0f),

    1.0f,
    0.72f,

    COLOR_RAMP_SURFACE,
    COLOR_RAMP_SHADOW,
    COLOR_RAMP_STRIPE,
    COLOR_RAMP_RAIL,

    true }
};

static const UpperPlatform STARTER_TABLE_UPPER_PLATFORM = {
  Vec2(154.0f, 190.0f),
  66.0f,

  Vec2(193.0f, 226.0f),
  9.0f,
  20.0f,

  COLOR_RAMP_SURFACE,
  COLOR_RAMP_SHADOW,
  COLOR_RAMP_RAIL,

  true
};

static const Rail STARTER_TABLE_UPPER_PLATFORM_RAILS[] = {
  { Vec2(154.0f, 124.0f),
    Vec2(177.0f, 131.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(211.0f, 162.0f),
    Vec2(220.0f, 190.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(220.0f, 190.0f),
    Vec2(210.0f, 223.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(210.0f, 223.0f),
    Vec2(187.0f, 247.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(187.0f, 247.0f),
    Vec2(154.0f, 256.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(154.0f, 256.0f),
    Vec2(120.0f, 247.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(120.0f, 247.0f),
    Vec2(97.0f, 223.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(97.0f, 223.0f),
    Vec2(88.0f, 190.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(88.0f, 190.0f),
    Vec2(98.0f, 157.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(98.0f, 157.0f),
    Vec2(121.0f, 133.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  { Vec2(121.0f, 133.0f),
    Vec2(154.0f, 124.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  // Ramp-to-platform connector.
  {
    Vec2(193.0f, 142.0f),
    Vec2(211.0f, 162.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.72f },

  // Internal guide from below the hole toward the left platform wall.
  {
    Vec2(193.0f, 235.0f),
    Vec2(88.0f, 190.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.80f },

  // Lower ramp blocker rail rendered on the upper layer.
  {
    Vec2(188.0f, 111.0f),
    Vec2(204.0f, 117.0f),
    1.0f,
    COLOR_RAMP_RAIL,
    0.75f }
};

static const Plunger STARTER_TABLE_PLUNGER = {
  Vec2(226.0f, 282.0f),
  0.0f,
  false
};

static TableDefinition makeStarterTableDefinition() {
  TableDefinition definition;

  definition.rules = STARTER_TABLE_RULES;

  definition.playfieldArt = playfield;
  definition.playfieldWidth = SCREEN_W;
  definition.playfieldHeight = SCREEN_H;

  definition.shooterLaneMin = Vec2(207.0f, 28.0f);

  definition.shooterLaneGateIndex =
    StarterTableIndex::SHOOTER_LANE_GATE;

  definition.shooterLaneExitSensorIndex =
    StarterTableIndex::SHOOTER_LANE_EXIT_SENSOR;

  definition.leftFlipperIndex =
    StarterTableIndex::LEFT_FLIPPER;

  definition.rightFlipperIndex =
    StarterTableIndex::RIGHT_FLIPPER;

  definition.lowerRampEntrySegmentIndex =
    StarterTableIndex::LOWER_RAMP_ENTRY_SEGMENT;

  definition.rails = STARTER_TABLE_RAILS;
  definition.railCount =
    ARRAY_COUNT(STARTER_TABLE_RAILS);

  definition.ramps = STARTER_TABLE_RAMPS;
  definition.rampSegmentCount =
    ARRAY_COUNT(STARTER_TABLE_RAMPS);

  definition.upperPlatform =
    STARTER_TABLE_UPPER_PLATFORM;

  definition.upperPlatformRails =
    STARTER_TABLE_UPPER_PLATFORM_RAILS;

  definition.upperPlatformRailCount =
    ARRAY_COUNT(STARTER_TABLE_UPPER_PLATFORM_RAILS);

  definition.flippers = STARTER_TABLE_FLIPPERS;
  definition.flipperCount =
    ARRAY_COUNT(STARTER_TABLE_FLIPPERS);

  definition.bumpers = STARTER_TABLE_BUMPERS;
  definition.bumperCount =
    ARRAY_COUNT(STARTER_TABLE_BUMPERS);

  definition.upperBumpers = STARTER_TABLE_UPPER_BUMPERS;
  definition.upperBumperCount =
    ARRAY_COUNT(STARTER_TABLE_UPPER_BUMPERS);

  definition.slingshots = STARTER_TABLE_SLINGSHOTS;
  definition.slingshotCount =
    ARRAY_COUNT(STARTER_TABLE_SLINGSHOTS);

  definition.dropTargets = STARTER_TABLE_DROP_TARGETS;
  definition.dropTargetCount =
    ARRAY_COUNT(STARTER_TABLE_DROP_TARGETS);

  definition.dropTargetGroups =
    STARTER_TABLE_DROP_TARGET_GROUPS;

  definition.dropTargetGroupCount =
    ARRAY_COUNT(STARTER_TABLE_DROP_TARGET_GROUPS);

  definition.gates = STARTER_TABLE_GATES;
  definition.gateCount =
    ARRAY_COUNT(STARTER_TABLE_GATES);

  definition.sensors = STARTER_TABLE_SENSORS;
  definition.sensorCount =
    ARRAY_COUNT(STARTER_TABLE_SENSORS);

  definition.plunger = STARTER_TABLE_PLUNGER;

  return definition;
}

static const TableDefinition STARTER_TABLE =
  makeStarterTableDefinition();