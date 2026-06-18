#pragma once

#include "TableDefinition.hpp"

class PinballTable {
public:
  static constexpr size_t MAX_RAILS = 64;
  static constexpr size_t MAX_RAMP_SEGMENTS = 32;
  static constexpr size_t MAX_BUMPERS = 4;
  static constexpr size_t MAX_UPPER_BUMPERS = 4;
  static constexpr size_t MAX_FLIPPERS = 4;
  static constexpr size_t MAX_SLINGSHOTS = 4;
  static constexpr size_t MAX_GATES = 8;
  static constexpr size_t MAX_SENSORS = 16;
  static constexpr size_t MAX_UPPER_PLATFORM_RAILS = 64;
  static constexpr size_t MAX_DROP_TARGETS = 12;
  static constexpr size_t MAX_DROP_TARGET_GROUPS = 4;

  Ball ball;

  Rail rails[MAX_RAILS];
  size_t railCount = 0;

  RampSegment ramps[MAX_RAMP_SEGMENTS];
  size_t rampSegmentCount = 0;

  Gate gates[MAX_GATES];
  size_t gateCount = 0;

  Sensor sensors[MAX_SENSORS];
  size_t sensorCount = 0;

  DropTarget dropTargets[MAX_DROP_TARGETS];
  size_t dropTargetCount = 0;

  DropTargetGroup dropTargetGroups[MAX_DROP_TARGET_GROUPS];
  size_t dropTargetGroupCount = 0;

  Bumper bumpers[MAX_BUMPERS];
  size_t bumperCount = 0;

  Bumper upperBumpers[MAX_UPPER_BUMPERS];
  size_t upperBumperCount = 0;

  Slingshot slingshots[MAX_SLINGSHOTS];
  size_t slingshotCount = 0;

  Flipper flippers[MAX_FLIPPERS];
  size_t flipperCount = 0;

  UpperPlatform upperPlatform;

  Rail upperPlatformRails[MAX_UPPER_PLATFORM_RAILS];
  size_t upperPlatformRailCount = 0;

  Plunger plunger;
  PlayfieldEvents events;
  TableRules rules;

  const uint16_t* playfieldArt = nullptr;
  uint16_t playfieldWidth = 0;
  uint16_t playfieldHeight = 0;

  int16_t shooterLaneGateIndex = -1;
  int16_t shooterLaneExitSensorIndex = -1;
  int16_t leftFlipperIndex = -1;
  int16_t rightFlipperIndex = -1;
  int16_t lowerRampEntrySegmentIndex = -1;

  Vec2 shooterLaneMin = Vec2(207.0f, 290.0f);

  TableLoadResult begin(const TableDefinition& definition) {
    const TableLoadResult validation = validateDefinition(definition);
    if (!validation) {
      return validation;
    }

    events.clear();
    applyDefinition(definition);
    loadDefinitionObjects(definition);
    initializeRuntimeState();
    resetBallToPlunger();
    return TableLoadResult::success();
  }

  void resetBallToPlunger() {
    ball.pos = plunger.ballRestPos;
    ball.prevPos = ball.pos;
    ball.vel = Vec2(0.0f, 0.0f);
    ball.radius = 5.0f;
    ball.mass = 1.0f;
    ball.restitution = 0.78f;
    ball.layer = BallLayer::Lower;
    ball.spin = 0.0f;
    ball.active = false;

    plunger.charge = 0.0f;
    plunger.charging = false;

    if (isValidGateIndex(shooterLaneGateIndex)) {
      gates[shooterLaneGateIndex].active = false;
    }

    if (isValidSensorIndex(shooterLaneExitSensorIndex)) {
      sensors[shooterLaneExitSensorIndex].wasInside = false;
    }

    resetAllDropTargets();
  }

  void setLeftFlipper(bool pressed) {
    if (isValidFlipperIndex(leftFlipperIndex)) {
      flippers[leftFlipperIndex].pressed = pressed;
    }
  }

  void setRightFlipper(bool pressed) {
    if (isValidFlipperIndex(rightFlipperIndex)) {
      flippers[rightFlipperIndex].pressed = pressed;
    }
  }

  void setPlungerCharging(bool charging) {
    plunger.charging = charging;
  }

  bool isBallInShooterLane() const {
    return ball.pos.x > shooterLaneMin.x &&
           ball.pos.y > shooterLaneMin.y;
  }

  void activateShooterLaneGate() {
    if (isValidGateIndex(shooterLaneGateIndex)) {
      gates[shooterLaneGateIndex].active = true;
    }
  }

private:
  template<typename T>
  static bool pointerCountConsistent(const T* pointer, size_t count) {
    return count == 0 || pointer != nullptr;
  }

  static bool validOptionalIndex(int16_t index, size_t count) {
    return index == -1 ||
           (index >= 0 && static_cast<size_t>(index) < count);
  }

  TableLoadResult validateDefinition(const TableDefinition& definition) const {
    if (definition.rules.startingBalls == 0) {
      return { TableLoadError::InvalidRules, TableObjectKind::None, 0 };
    }

    if (definition.playfieldArt == nullptr) {
      return { TableLoadError::MissingData, TableObjectKind::PlayfieldArt, 0 };
    }

    if (definition.playfieldWidth != SCREEN_W ||
        definition.playfieldHeight != SCREEN_H) {
      return { TableLoadError::InvalidPlayfieldDimensions, TableObjectKind::PlayfieldArt, 0 };
    }

    const TableLoadResult arrays = validateArrays(definition);
    if (!arrays) return arrays;

    if (!validOptionalIndex(definition.shooterLaneGateIndex, definition.gateCount) ||
        !validOptionalIndex(definition.shooterLaneExitSensorIndex, definition.sensorCount) ||
        !validOptionalIndex(definition.leftFlipperIndex, definition.flipperCount) ||
        !validOptionalIndex(definition.rightFlipperIndex, definition.flipperCount) ||
        !validOptionalIndex(definition.lowerRampEntrySegmentIndex, definition.rampSegmentCount)) {
      return { TableLoadError::InvalidReference, TableObjectKind::SemanticReference, 0 };
    }

    for (size_t i = 0; i < definition.sensorCount; ++i) {
      const Sensor& sensor = definition.sensors[i];

      if (!validOptionalIndex(sensor.linkedRampIndex, definition.rampSegmentCount) ||
          !validOptionalIndex(sensor.linkedGateIndex, definition.gateCount)) {
        return { TableLoadError::InvalidReference, TableObjectKind::Sensors, i };
      }
    }

    for (size_t i = 0; i < definition.dropTargetGroupCount; ++i) {
      const DropTargetGroup& group = definition.dropTargetGroups[i];
      const size_t first = group.firstTarget;
      const size_t count = group.targetCount;

      if (count == 0 || first >= definition.dropTargetCount ||
          count > definition.dropTargetCount - first) {
        return { TableLoadError::InvalidDropTargetGroup, TableObjectKind::DropTargetGroups, i };
      }
    }

    for (size_t i = 0; i < definition.dropTargetCount; ++i) {
      const uint8_t group = definition.dropTargets[i].group;
      if (group != 255 && group >= definition.dropTargetGroupCount) {
        return { TableLoadError::InvalidReference, TableObjectKind::DropTargets, i };
      }
    }

    return TableLoadResult::success();
  }

  TableLoadResult validateArrays(const TableDefinition& definition) const {
#define VALIDATE_ARRAY(pointer, count, capacity, kind) \
    do { \
      if (!pointerCountConsistent((pointer), (count))) \
        return { TableLoadError::MissingData, (kind), 0 }; \
      if ((count) > (capacity)) \
        return { TableLoadError::CountExceedsCapacity, (kind), (count) }; \
    } while (false)

    VALIDATE_ARRAY(definition.rails, definition.railCount, MAX_RAILS, TableObjectKind::Rails);
    VALIDATE_ARRAY(definition.ramps, definition.rampSegmentCount, MAX_RAMP_SEGMENTS, TableObjectKind::Ramps);
    VALIDATE_ARRAY(definition.upperPlatformRails, definition.upperPlatformRailCount, MAX_UPPER_PLATFORM_RAILS, TableObjectKind::UpperPlatformRails);
    VALIDATE_ARRAY(definition.flippers, definition.flipperCount, MAX_FLIPPERS, TableObjectKind::Flippers);
    VALIDATE_ARRAY(definition.bumpers, definition.bumperCount, MAX_BUMPERS, TableObjectKind::Bumpers);
    VALIDATE_ARRAY(definition.upperBumpers, definition.upperBumperCount, MAX_UPPER_BUMPERS, TableObjectKind::UpperBumpers);
    VALIDATE_ARRAY(definition.slingshots, definition.slingshotCount, MAX_SLINGSHOTS, TableObjectKind::Slingshots);
    VALIDATE_ARRAY(definition.dropTargets, definition.dropTargetCount, MAX_DROP_TARGETS, TableObjectKind::DropTargets);
    VALIDATE_ARRAY(definition.dropTargetGroups, definition.dropTargetGroupCount, MAX_DROP_TARGET_GROUPS, TableObjectKind::DropTargetGroups);
    VALIDATE_ARRAY(definition.gates, definition.gateCount, MAX_GATES, TableObjectKind::Gates);
    VALIDATE_ARRAY(definition.sensors, definition.sensorCount, MAX_SENSORS, TableObjectKind::Sensors);

#undef VALIDATE_ARRAY
    return TableLoadResult::success();
  }

  bool isValidGateIndex(int16_t index) const {
    return index >= 0 && static_cast<size_t>(index) < gateCount;
  }

  bool isValidSensorIndex(int16_t index) const {
    return index >= 0 && static_cast<size_t>(index) < sensorCount;
  }

  bool isValidFlipperIndex(int16_t index) const {
    return index >= 0 && static_cast<size_t>(index) < flipperCount;
  }

  void applyDefinition(const TableDefinition& definition) {
    rules = definition.rules;
    playfieldArt = definition.playfieldArt;
    playfieldWidth = definition.playfieldWidth;
    playfieldHeight = definition.playfieldHeight;
    shooterLaneMin = definition.shooterLaneMin;
    shooterLaneGateIndex = definition.shooterLaneGateIndex;
    shooterLaneExitSensorIndex = definition.shooterLaneExitSensorIndex;
    leftFlipperIndex = definition.leftFlipperIndex;
    rightFlipperIndex = definition.rightFlipperIndex;
    lowerRampEntrySegmentIndex = definition.lowerRampEntrySegmentIndex;
  }

  template<typename T>
  static void copyDefinitionArray(
    T* destination,
    const T* source,
    size_t count) {

    for (size_t i = 0; i < count; ++i) {
      destination[i] = source[i];
    }
  }

  void loadDefinitionObjects(const TableDefinition& definition) {
    railCount = definition.railCount;
    copyDefinitionArray(rails, definition.rails, railCount);

    rampSegmentCount = definition.rampSegmentCount;
    copyDefinitionArray(ramps, definition.ramps, rampSegmentCount);

    upperPlatform = definition.upperPlatform;

    upperPlatformRailCount = definition.upperPlatformRailCount;
    copyDefinitionArray(upperPlatformRails, definition.upperPlatformRails, upperPlatformRailCount);

    flipperCount = definition.flipperCount;
    copyDefinitionArray(flippers, definition.flippers, flipperCount);

    bumperCount = definition.bumperCount;
    copyDefinitionArray(bumpers, definition.bumpers, bumperCount);

    upperBumperCount = definition.upperBumperCount;
    copyDefinitionArray(upperBumpers, definition.upperBumpers, upperBumperCount);

    slingshotCount = definition.slingshotCount;
    copyDefinitionArray(slingshots, definition.slingshots, slingshotCount);

    dropTargetCount = definition.dropTargetCount;
    copyDefinitionArray(dropTargets, definition.dropTargets, dropTargetCount);

    dropTargetGroupCount = definition.dropTargetGroupCount;
    copyDefinitionArray(dropTargetGroups, definition.dropTargetGroups, dropTargetGroupCount);

    gateCount = definition.gateCount;
    copyDefinitionArray(gates, definition.gates, gateCount);

    sensorCount = definition.sensorCount;
    copyDefinitionArray(sensors, definition.sensors, sensorCount);

    plunger = definition.plunger;
  }

  void initializeRuntimeState() {
    for (size_t i = 0; i < flipperCount; ++i) {
      flippers[i].rotation = 0.0f;
      flippers[i].currentAngularVelocity = 0.0f;
      flippers[i].pressed = false;
    }

    for (size_t i = 0; i < bumperCount; ++i) {
      bumpers[i].lit = false;
      bumpers[i].cooldown = 0;
    }

    for (size_t i = 0; i < upperBumperCount; ++i) {
      upperBumpers[i].lit = false;
      upperBumpers[i].cooldown = 0;
    }

    for (size_t i = 0; i < slingshotCount; ++i) {
      slingshots[i].lit = false;
      slingshots[i].cooldown = 0;
    }

    for (size_t i = 0; i < sensorCount; ++i) {
      sensors[i].wasInside = false;
    }

    for (size_t i = 0; i < dropTargetGroupCount; ++i) {
      dropTargetGroups[i].resetPending = false;
      dropTargetGroups[i].resetTimer = 0;
    }

    plunger.charge = 0.0f;
    plunger.charging = false;
  }

  void resetAllDropTargets() {
    for (size_t groupIndex = 0; groupIndex < dropTargetGroupCount; ++groupIndex) {
      dropTargetGroups[groupIndex].resetPending = false;
      dropTargetGroups[groupIndex].resetTimer = 0;
    }

    for (size_t targetIndex = 0; targetIndex < dropTargetCount; ++targetIndex) {
      dropTargets[targetIndex].active = true;
    }
  }
};
