#include "PinballConfig.hpp"
#include "PinballMath.hpp"
#include "PinballTypes.hpp"
#include "PinballTable.hpp"
#include "StarterTableDefinition.hpp"
#include "PinballGame.hpp"
#include "PinballInput.hpp"
#include "PinballPhysics.hpp"
#include "PinballRenderer.hpp"

PinballTable table;
PinballGame game;
PinballInput input;
PinballPhysics physics;
PinballRenderer renderer;

uint32_t lastPhysicsUs = 0;
uint32_t lastDrawMs = 0;

constexpr uint32_t DRAW_INTERVAL_MS = 20;
constexpr uint8_t MAX_PHYSICS_STEPS_PER_LOOP = 8;

void setup() {
  Serial.begin(115200);
  delay(200);

  const TableLoadResult loadResult = table.begin(STARTER_TABLE);
  if (!loadResult) {
    Serial.print("Table load failed: ");
    Serial.print(tableLoadErrorName(loadResult.error));
    Serial.print(" object=");
    Serial.print(static_cast<uint8_t>(loadResult.object));
    Serial.print(" index=");
    Serial.println(loadResult.index);

    while (true) {
      delay(1000);
    }
  }

  game.begin(&table);
  input.begin();
  renderer.begin();

  lastPhysicsUs = micros();
  lastDrawMs = millis();

  Serial.println("Digital Pinball started.");
}

void loop() {
  input.update(table);

  const uint32_t nowUs = micros();
  uint8_t physicsSteps = 0;

  while (static_cast<uint32_t>(nowUs - lastPhysicsUs) >= PHYSICS_DT_US &&
         physicsSteps < MAX_PHYSICS_STEPS_PER_LOOP) {
    physics.update(table, game);
    game.update(table);
    lastPhysicsUs += PHYSICS_DT_US;
    physicsSteps++;
  }

  if (physicsSteps == MAX_PHYSICS_STEPS_PER_LOOP &&
      static_cast<uint32_t>(nowUs - lastPhysicsUs) >= PHYSICS_DT_US) {
    lastPhysicsUs = nowUs;
  }

  const uint32_t nowMs = millis();
  if (static_cast<uint32_t>(nowMs - lastDrawMs) >= DRAW_INTERVAL_MS) {
    renderer.draw(table, game);
    lastDrawMs += DRAW_INTERVAL_MS;

    if (static_cast<uint32_t>(nowMs - lastDrawMs) >= DRAW_INTERVAL_MS) {
      lastDrawMs = nowMs;
    }
  }
}
