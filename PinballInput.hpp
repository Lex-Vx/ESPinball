#pragma once

#include "PinballConfig.hpp"
#include "PinballTable.hpp"

class PinballInput {
public:
  void begin() {
    pinMode(PIN_LEFT_FLIPPER, INPUT_PULLUP);
    pinMode(PIN_RIGHT_FLIPPER, INPUT_PULLUP);
    pinMode(PIN_PLUNGER, INPUT_PULLUP);
  }

  void update(PinballTable& table) {
    const bool leftPressed = digitalRead(PIN_LEFT_FLIPPER) == LOW;
    const bool rightPressed = digitalRead(PIN_RIGHT_FLIPPER) == LOW;
    const bool plungerPressed = digitalRead(PIN_PLUNGER) == LOW;

    table.setLeftFlipper(leftPressed);
    table.setRightFlipper(rightPressed);
    table.setPlungerCharging(
      plungerPressed && table.isBallInShooterLane());
  }
};
