#pragma once

#include "PinballTypes.hpp"

enum class TableObjectKind : uint8_t {
  None,
  PlayfieldArt,
  Rails,
  Ramps,
  UpperPlatformRails,
  Flippers,
  Bumpers,
  UpperBumpers,
  Slingshots,
  DropTargets,
  DropTargetGroups,
  Gates,
  Sensors,
  SemanticReference
};

enum class TableLoadError : uint8_t {
  None,
  MissingData,
  CountExceedsCapacity,
  InvalidReference,
  InvalidDropTargetGroup,
  InvalidPlayfieldDimensions,
  InvalidRules
};

struct TableLoadResult {
  TableLoadError error;
  TableObjectKind object;
  size_t index;

  constexpr bool ok() const {
    return error == TableLoadError::None;
  }

  constexpr explicit operator bool() const {
    return ok();
  }

  static constexpr TableLoadResult success() {
    return { TableLoadError::None, TableObjectKind::None, 0 };
  }
};

inline const char* tableLoadErrorName(TableLoadError error) {
  switch (error) {
    case TableLoadError::None: return "none";
    case TableLoadError::MissingData: return "missing data";
    case TableLoadError::CountExceedsCapacity: return "count exceeds capacity";
    case TableLoadError::InvalidReference: return "invalid reference";
    case TableLoadError::InvalidDropTargetGroup: return "invalid drop-target group";
    case TableLoadError::InvalidPlayfieldDimensions: return "invalid playfield dimensions";
    case TableLoadError::InvalidRules: return "invalid rules";
  }

  return "unknown";
}

struct TableDefinition {
  TableRules rules;

  const uint16_t* playfieldArt;
  uint16_t playfieldWidth;
  uint16_t playfieldHeight;

  Vec2 shooterLaneMin;

  int16_t shooterLaneGateIndex;
  int16_t shooterLaneExitSensorIndex;
  int16_t leftFlipperIndex;
  int16_t rightFlipperIndex;
  int16_t lowerRampEntrySegmentIndex;

  const Rail* rails;
  size_t railCount;

  const RampSegment* ramps;
  size_t rampSegmentCount;

  UpperPlatform upperPlatform;

  const Rail* upperPlatformRails;
  size_t upperPlatformRailCount;

  const Flipper* flippers;
  size_t flipperCount;

  const Bumper* bumpers;
  size_t bumperCount;

  const Bumper* upperBumpers;
  size_t upperBumperCount;

  const Slingshot* slingshots;
  size_t slingshotCount;

  const DropTarget* dropTargets;
  size_t dropTargetCount;

  const DropTargetGroup* dropTargetGroups;
  size_t dropTargetGroupCount;

  const Gate* gates;
  size_t gateCount;

  const Sensor* sensors;
  size_t sensorCount;

  Plunger plunger;

  TableDefinition()
    : rules(),
      playfieldArt(nullptr),
      playfieldWidth(0),
      playfieldHeight(0),
      shooterLaneMin(207.0f, 28.0f),
      shooterLaneGateIndex(-1),
      shooterLaneExitSensorIndex(-1),
      leftFlipperIndex(-1),
      rightFlipperIndex(-1),
      lowerRampEntrySegmentIndex(-1),
      rails(nullptr),
      railCount(0),
      ramps(nullptr),
      rampSegmentCount(0),
      upperPlatform(),
      upperPlatformRails(nullptr),
      upperPlatformRailCount(0),
      flippers(nullptr),
      flipperCount(0),
      bumpers(nullptr),
      bumperCount(0),
      upperBumpers(nullptr),
      upperBumperCount(0),
      slingshots(nullptr),
      slingshotCount(0),
      dropTargets(nullptr),
      dropTargetCount(0),
      dropTargetGroups(nullptr),
      dropTargetGroupCount(0),
      gates(nullptr),
      gateCount(0),
      sensors(nullptr),
      sensorCount(0),
      plunger() {}
};
