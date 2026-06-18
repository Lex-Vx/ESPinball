#pragma once

#include "PinballTable.hpp"

class PinballGame {
public:
  uint32_t score = 0;
  uint8_t ballsRemaining = 5;
  bool gameOver = false;

  void begin(PinballTable* table) {
    score = 0;
    ballsRemaining = table ? table->rules.startingBalls : 5;
    gameOver = false;

    if (table) {
      table->resetBallToPlunger();
    }
  }

  void update(PinballTable& table) {
    if (gameOver) return;

    if (table.events.bumperHit) {
      score += table.rules.bumperScore;
    }

    if (table.events.leftSlingshotHit) {
      score += table.rules.slingshotScore;
    }

    if (table.events.rightSlingshotHit) {
      score += table.rules.slingshotScore;
    }

    if (table.events.launched) {
      score += table.rules.launchScore;
    }

    if (table.events.dropTargetHit) {
      handleDropTargetHit(table);
    }

    if (table.events.shooterLaneSensorHit) {
      table.activateShooterLaneGate();
    }

    if (table.events.drained) {
      handleDrain(table);
    }

    updateDropTargetGroups(table);
  }

private:
  void handleDropTargetHit(PinballTable& table) {
    const size_t targetIndex = table.events.dropTargetIndex;
    if (targetIndex >= table.dropTargetCount) return;

    score += table.rules.dropTargetScore;

    const uint8_t groupIndex = table.dropTargets[targetIndex].group;
    if (groupIndex == 255 || groupIndex >= table.dropTargetGroupCount) return;

    DropTargetGroup& group = table.dropTargetGroups[groupIndex];
    bool allDown = true;

    for (size_t offset = 0; offset < group.targetCount; ++offset) {
      const size_t groupedTargetIndex = group.firstTarget + offset;
      if (groupedTargetIndex >= table.dropTargetCount) {
        allDown = false;
        break;
      }

      if (table.dropTargets[groupedTargetIndex].active) {
        allDown = false;
        break;
      }
    }

    if (allDown && !group.resetPending) {
      score += table.rules.dropTargetGroupCompleteScore;
      table.events.dropTargetGroupComplete = true;
      table.events.dropTargetGroupIndex = groupIndex;
      group.resetPending = true;
      group.resetTimer = group.resetDelay;
    }
  }

  void handleDrain(PinballTable& table) {
    if (ballsRemaining > 0) {
      ballsRemaining--;
    }

    if (ballsRemaining == 0) {
      gameOver = true;
      table.ball.active = false;
    } else {
      table.resetBallToPlunger();
    }
  }

  void updateDropTargetGroups(PinballTable& table) {
    for (size_t groupIndex = 0; groupIndex < table.dropTargetGroupCount; ++groupIndex) {
      DropTargetGroup& group = table.dropTargetGroups[groupIndex];
      if (!group.resetPending) continue;

      if (group.resetTimer > 0) {
        group.resetTimer--;
        continue;
      }

      for (size_t i = 0; i < group.targetCount; ++i) {
        const size_t targetIndex = group.firstTarget + i;
        if (targetIndex < table.dropTargetCount) {
          table.dropTargets[targetIndex].active = true;
        }
      }

      group.resetPending = false;
    }
  }
};
