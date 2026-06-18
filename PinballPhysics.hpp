#pragma once

#include "PinballTable.hpp"
#include "PinballGame.hpp"

class PinballPhysics {
public:
  void update(PinballTable& table, PinballGame&) {
    table.events.clear();

    for (int i = 0; i < PHYSICS_SUBSTEPS; ++i) {
      const float dt =
        PHYSICS_DT / static_cast<float>(PHYSICS_SUBSTEPS);

      updateFlippers(table, dt);
      updatePlunger(table, dt);
      integrateBall(table.ball, dt);
      collideTable(table);
      checkDrain(table);
    }

    updateSensors(table);
    updateCooldowns(table);
  }

private:
  void integrateBall(Ball& ball, float dt) {
    if (!ball.active) return;

    ball.prevPos = ball.pos;

    ball.vel.y += GRAVITY_Y * dt;
    ball.pos += ball.vel * dt;
    ball.vel *= GLOBAL_DAMPING;

    ball.spin *= BALL_SPIN_DAMPING;

    if (ball.spin > BALL_MAX_SPIN) {
      ball.spin = BALL_MAX_SPIN;
    }

    if (ball.spin < -BALL_MAX_SPIN) {
      ball.spin = -BALL_MAX_SPIN;
    }

    limitVector(ball.vel, MAX_BALL_SPEED);
  }

  void updateSensors(PinballTable& table) {
    for (size_t i = 0; i < table.sensorCount; ++i) {
      Sensor& sensor = table.sensors[i];

      if (!sensor.active) {
        sensor.wasInside = false;
        continue;
      }

      bool eligible = false;

      switch (sensor.type) {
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

      if (!eligible) {
        sensor.wasInside = false;
        continue;
      }

      const float triggerRadius =
        sensor.radius + table.ball.radius;

      const Vec2 delta =
        table.ball.pos - sensor.pos;

      const float distSq =
        delta.x * delta.x + delta.y * delta.y;

      const bool inside =
        distSq <= triggerRadius * triggerRadius;

      switch (sensor.type) {
        case SensorType::ShooterLaneExit:
          if (inside && !sensor.wasInside) {
            table.events.shooterLaneSensorHit = true;
          }
          break;

        case SensorType::RampEntry:
          {
            if (inside) {
              if (sensor.linkedRampIndex < 0 || size_t(sensor.linkedRampIndex) >= table.rampSegmentCount) {
                break;
              }

              const RampSegment& entryRamp = table.ramps[sensor.linkedRampIndex];

              const Vec2 lowerMouth =
                (entryRamp.left0 + entryRamp.right0) * 0.5f;

              const Vec2 upperMouth =
                (entryRamp.left1 + entryRamp.right1) * 0.5f;

              const Vec2 rampAxis = upperMouth - lowerMouth;
              const float rampLenSq = lengthSq(rampAxis);

              if (rampLenSq <= 0.0001f) {
                break;
              }

              const float along =
                dot(table.ball.pos - lowerMouth, rampAxis) / rampLenSq;

              // The ball is physically far enough beyond the blocker to belong
              // to the ramp. Do not require a particular velocity or entry angle.
              if (along > 0.45f) {
                table.ball.layer = BallLayer::Ramp;

                // Preserve the shot's momentum, but move the ball slightly farther
                // into the ramp so it cannot remain touching the lower blocker.
                const Vec2 rampDir = rampAxis / sqrtf(rampLenSq);
                table.ball.pos += rampDir * 2.0f;
                table.ball.prevPos = table.ball.pos;

                for (size_t j = 0; j < table.sensorCount; ++j) {
                  table.sensors[j].wasInside = false;
                }

                continue;
              }
            }

            break;
          }

        case SensorType::RampExitToUpper:
          if (inside && !sensor.wasInside) {
            table.ball.layer = BallLayer::Upper;

            clearSensorStates(table);
            continue;
          }
          break;

        case SensorType::UpperHoleDrop:
          if (inside && length(table.ball.vel) <= sensor.maxTriggerSpeed) {

            table.ball.layer = BallLayer::Lower;
            table.ball.pos = sensor.dropPos;
            table.ball.prevPos = sensor.dropPos;
            table.ball.vel = sensor.dropVel;

            clearSensorStates(table);
            continue;
          }
          break;
      }

      sensor.wasInside = inside;
    }
  }

  void clearSensorStates(PinballTable& table) {
    for (size_t i = 0; i < table.sensorCount; ++i) {
      table.sensors[i].wasInside = false;
    }
  }

  void updateFlippers(PinballTable& table, float dt) {
    if (dt <= 0.0f) return;

    for (size_t i = 0; i < table.flipperCount; ++i) {
      Flipper& flipper = table.flippers[i];

      const float oldRotation =
        flipper.rotation;

      const float targetRotation =
        flipper.pressed
          ? flipper.maxRotation
          : 0.0f;

      const float speed =
        flipper.pressed
          ? FLIPPER_RISE_SPEED
          : FLIPPER_FALL_SPEED;

      const float maxStep =
        speed * dt;

      if (flipper.rotation < targetRotation) {
        flipper.rotation += maxStep;

        if (flipper.rotation > targetRotation) {
          flipper.rotation = targetRotation;
        }
      } else if (flipper.rotation > targetRotation) {
        flipper.rotation -= maxStep;

        if (flipper.rotation < targetRotation) {
          flipper.rotation = targetRotation;
        }
      }

      flipper.currentAngularVelocity =
        (flipper.rotation - oldRotation) / dt;

      if (!flipper.pressed) {
        flipper.currentAngularVelocity =
          -fabsf(flipper.currentAngularVelocity);
      } else {
        flipper.currentAngularVelocity =
          fabsf(flipper.currentAngularVelocity);
      }
    }
  }

  void updatePlunger(PinballTable& table, float dt) {
    Plunger& plunger = table.plunger;

    if (plunger.charging) {
      plunger.charge +=
        PLUNGER_CHARGE_RATE * dt;

      if (plunger.charge > PLUNGER_MAX_CHARGE) {
        plunger.charge = PLUNGER_MAX_CHARGE;
      }

      return;
    }

    if (plunger.charge > 0.02f && table.isBallInShooterLane()) {

      const float launchSpeed =
        PLUNGER_MIN_LAUNCH + (PLUNGER_MAX_LAUNCH - PLUNGER_MIN_LAUNCH) * plunger.charge;

      table.ball.active = true;
      table.ball.vel.x = -35.0f;
      table.ball.vel.y = -launchSpeed;

      table.events.launched = true;
    }

    plunger.charge = 0.0f;
  }

  void collideTable(PinballTable& table) {
    const bool lowerActive =
      table.ball.layer == BallLayer::Lower;

    const bool rampActive =
      table.ball.layer == BallLayer::Ramp;

    const bool upperActive =
      table.ball.layer == BallLayer::Upper;

    if (lowerActive) {
      for (size_t i = 0; i < table.railCount; ++i) {
        const Rail& rail = table.rails[i];

        collideBallCapsule(
          table.ball,
          rail.a,
          rail.b,
          rail.radius,
          rail.restitution,
          0.0f);
      }

      if (table.lowerRampEntrySegmentIndex >= 0 && static_cast<size_t>(table.lowerRampEntrySegmentIndex) < table.rampSegmentCount) {

        const RampSegment& ramp =
          table.ramps[table.lowerRampEntrySegmentIndex];

        if (ramp.active) {
          collideBallCapsule(
            table.ball,
            ramp.left0,
            ramp.left1,
            ramp.railRadius,
            ramp.restitution,
            0.0f);

          collideBallCapsule(
            table.ball,
            ramp.right0,
            ramp.right1,
            ramp.railRadius,
            ramp.restitution,
            0.0f);
        }
      }

      for (size_t i = 0; i < table.gateCount; ++i) {
        Gate& gate = table.gates[i];

        if (!gate.active) continue;

        collideBallCapsule(
          table.ball,
          gate.a,
          gate.b,
          gate.radius,
          gate.restitution,
          0.0f);
      }

      for (size_t i = 0;
           i < table.dropTargetCount;
           ++i) {

        DropTarget& target =
          table.dropTargets[i];

        if (!target.active) continue;

        const bool hit =
          collideBallCapsule(
            table.ball,
            target.a,
            target.b,
            target.radius,
            target.restitution,
            target.kick);

        if (hit) {
          target.active = false;

          table.events.dropTargetHit = true;
          table.events.dropTargetIndex = i;

          break;
        }
      }

      for (size_t i = 0;
           i < table.bumperCount;
           ++i) {

        Bumper& bumper =
          table.bumpers[i];

        const bool hit =
          collideBallCircle(
            table.ball,
            bumper.pos,
            bumper.radius,
            0.92f,
            bumper.kick);

        if (hit && bumper.cooldown == 0) {
          bumper.lit = true;
          bumper.cooldown = 12;

          table.events.bumperHit = true;
          table.events.bumperIndex = i;
        }
      }

      for (size_t i = 0;
           i < table.slingshotCount;
           ++i) {

        Slingshot& slingshot =
          table.slingshots[i];

        collideBallCapsule(
          table.ball,
          slingshot.wallA0,
          slingshot.wallA1,
          slingshot.radius,
          slingshot.restitution,
          0.0f);

        collideBallCapsule(
          table.ball,
          slingshot.wallB0,
          slingshot.wallB1,
          slingshot.radius,
          slingshot.restitution,
          0.0f);

        const bool ballWasOnKickFaceBody =
          slingshot.cooldown == 0 && isBallOnKickFaceBodyOnly(table.ball, slingshot.kick0, slingshot.kick1, slingshot.radius);

        const bool hitKickFace =
          collideBallCapsule(
            table.ball,
            slingshot.kick0,
            slingshot.kick1,
            slingshot.radius,
            slingshot.restitution,
            0.0f);

        if (hitKickFace && ballWasOnKickFaceBody) {

          table.ball.vel +=
            slingshot.kickDir * slingshot.kickStrength;

          limitVector(
            table.ball.vel,
            MAX_BALL_SPEED);

          slingshot.lit = true;
          slingshot.cooldown = 10;

          if (i == 0) {
            table.events.leftSlingshotHit = true;
          } else {
            table.events.rightSlingshotHit = true;
          }
        }
      }

      for (size_t i = 0;
           i < table.flipperCount;
           ++i) {

        collideBallFlipper(
          table.ball,
          table.flippers[i]);
      }
    }

    if (rampActive || upperActive) {
      for (size_t i = 0;
           i < table.rampSegmentCount;
           ++i) {

        const RampSegment& ramp =
          table.ramps[i];

        if (!ramp.active) continue;

        collideBallCapsule(
          table.ball,
          ramp.left0,
          ramp.left1,
          ramp.railRadius,
          ramp.restitution,
          0.0f);

        collideBallCapsule(
          table.ball,
          ramp.right0,
          ramp.right1,
          ramp.railRadius,
          ramp.restitution,
          0.0f);
      }
    }

    if (upperActive && table.upperPlatform.active) {

      for (size_t i = 0;
           i < table.upperPlatformRailCount;
           ++i) {

        const Rail& rail =
          table.upperPlatformRails[i];

        collideBallCapsule(
          table.ball,
          rail.a,
          rail.b,
          rail.radius,
          rail.restitution,
          0.0f);
      }

      for (size_t i = 0;
           i < table.upperBumperCount;
           ++i) {

        Bumper& bumper =
          table.upperBumpers[i];

        const bool hit =
          collideBallCircle(
            table.ball,
            bumper.pos,
            bumper.radius,
            0.92f,
            bumper.kick);

        if (hit && bumper.cooldown == 0) {
          bumper.lit = true;
          bumper.cooldown = 12;

          table.events.bumperHit = true;
          table.events.bumperIndex = i;
        }
      }
    }
  }

  bool collideBallCircle(
    Ball& ball,
    const Vec2& center,
    float radius,
    float restitution,
    float kick) {

    if (!ball.active) return false;

    Vec2 delta =
      ball.pos - center;

    const float minDist =
      ball.radius + radius;

    const float distSq =
      lengthSq(delta);

    if (distSq >= minDist * minDist) {
      return false;
    }

    float dist =
      sqrtf(distSq);

    Vec2 normal;

    if (dist > 0.00001f) {
      normal = delta / dist;
    } else {
      normal = Vec2(0.0f, -1.0f);
      dist = 0.0f;
    }

    const float penetration =
      minDist - dist;

    ball.pos +=
      normal * penetration;

    const float vIntoSurface =
      dot(ball.vel, normal);

    if (vIntoSurface < 0.0f) {
      ball.vel -=
        normal * ((1.0f + restitution) * vIntoSurface);
    }

    if (kick > 0.0f) {
      ball.vel += normal * kick;

      applyContactFrictionAndSpin(
        ball,
        normal,
        BUMPER_CONTACT_FRICTION,
        BUMPER_TANGENT_DAMPING);

      limitVector(
        ball.vel,
        BUMPER_MAX_EXIT_SPEED);
    } else {
      applyContactFrictionAndSpin(
        ball,
        normal,
        RUBBER_CONTACT_FRICTION,
        0.97f);

      limitVector(
        ball.vel,
        MAX_BALL_SPEED);
    }

    return true;
  }

  float smoothStep01(float x) const {
    x = clampFloat(x, 0.0f, 1.0f);

    return x * x * (3.0f - 2.0f * x);
  }

  float mixFloat(
    float a,
    float b,
    float t) const {

    return a + (b - a) * t;
  }

  bool isBallOnKickFaceBodyOnly(
    const Ball& ball,
    const Vec2& a,
    const Vec2& b,
    float capsuleRadius) const {

    if (!ball.active) return false;

    const Vec2 ab = b - a;
    const Vec2 ap = ball.pos - a;

    const float abLenSq =
      lengthSq(ab);

    if (abLenSq <= 0.000001f) {
      return false;
    }

    const float abLen =
      sqrtf(abLenSq);

    const float tRaw =
      dot(ap, ab) / abLenSq;

    const float endMargin =
      capsuleRadius / abLen;

    if (tRaw < -endMargin || tRaw > 1.0f + endMargin) {
      return false;
    }

    const float t =
      clampFloat(tRaw, 0.0f, 1.0f);

    const Vec2 closest =
      a + ab * t;

    const Vec2 delta =
      ball.pos - closest;

    const float triggerRadius =
      ball.radius + capsuleRadius;

    return lengthSq(delta) < triggerRadius * triggerRadius;
  }

  bool collideBallCapsule(
    Ball& ball,
    const Vec2& a,
    const Vec2& b,
    float capsuleRadius,
    float restitution,
    float kick) {

    if (!ball.active) return false;

    const Vec2 ab = b - a;
    const Vec2 ap = ball.pos - a;

    const float abLenSq =
      lengthSq(ab);

    if (abLenSq <= 0.000001f) {
      return false;
    }

    float t =
      dot(ap, ab) / abLenSq;

    t = clampFloat(t, 0.0f, 1.0f);

    const Vec2 closest =
      a + ab * t;

    const Vec2 delta =
      ball.pos - closest;

    const float minDist =
      ball.radius + capsuleRadius;

    const float distSq =
      lengthSq(delta);

    if (distSq >= minDist * minDist) {
      return false;
    }

    float dist =
      sqrtf(distSq);

    Vec2 normal;

    if (dist > 0.00001f) {
      normal = delta / dist;
    } else {
      normal =
        normalize(perpLeft(ab));

      if (lengthSq(normal) <= 0.00001f) {
        normal = Vec2(0.0f, -1.0f);
      }
    }

    const float penetration =
      minDist - dist;

    ball.pos +=
      normal * penetration;

    const float vIntoSurface =
      dot(ball.vel, normal);

    if (vIntoSurface < 0.0f) {
      ball.vel -=
        normal * ((1.0f + restitution) * vIntoSurface);
    }

    if (kick > 0.0f) {
      ball.vel += normal * kick;
    }

    const float contactFriction =
      kick > 0.0f
        ? RUBBER_CONTACT_FRICTION
        : RAIL_CONTACT_FRICTION;

    const float tangentDamping =
      kick > 0.0f
        ? 0.95f
        : 0.985f;

    applyContactFrictionAndSpin(
      ball,
      normal,
      contactFriction,
      tangentDamping);

    limitVector(
      ball.vel,
      MAX_BALL_SPEED);

    return true;
  }

  void collideBallFlipper(
    Ball& ball,
    const Flipper& flipper) {

    if (!ball.active) return;

    const Vec2 tip =
      flipper.tip();

    const Vec2 ab =
      tip - flipper.pivot;

    const float abLenSq =
      lengthSq(ab);

    if (abLenSq <= 0.000001f) {
      return;
    }

    const Vec2 ap =
      ball.pos - flipper.pivot;

    float t =
      dot(ap, ab) / abLenSq;

    t = clampFloat(t, 0.0f, 1.0f);

    const Vec2 closest =
      flipper.pivot + ab * t;

    const Vec2 delta =
      ball.pos - closest;

    const float minDist =
      ball.radius + flipper.radius;

    const float distSq =
      lengthSq(delta);

    if (distSq >= minDist * minDist) {
      return;
    }

    float dist =
      sqrtf(distSq);

    Vec2 normal;

    if (dist > 0.00001f) {
      normal = delta / dist;
    } else {
      normal =
        normalize(perpLeft(ab));

      if (lengthSq(normal) <= 0.00001f) {
        normal = Vec2(0.0f, -1.0f);
      }

      dist = 0.0f;
    }

    const float penetration =
      minDist - dist;

    ball.pos +=
      normal * penetration;

    Vec2 tangent(
      -normal.y,
      normal.x);

    if (lengthSq(tangent) <= 0.00001f) {
      tangent = Vec2(1.0f, 0.0f);
    } else {
      tangent = normalize(tangent);
    }

    const bool flipperMoving =
      fabsf(flipper.currentAngularVelocity) > 0.01f;

    float powerT =
      (t - FLIPPER_BASE_DEAD_ZONE_T) / max(0.0001f, FLIPPER_FULL_POWER_T - FLIPPER_BASE_DEAD_ZONE_T);

    const float shapedPower =
      smoothStep01(powerT);

    float flipperPower = 0.0f;

    if (t > FLIPPER_BASE_DEAD_ZONE_T) {
      flipperPower =
        mixFloat(
          FLIPPER_MIN_ACTIVE_POWER,
          1.0f,
          shapedPower);
    }

    const Vec2 arm =
      closest - flipper.pivot;

    const float angularVelocity =
      static_cast<float>(flipper.sign) * flipper.currentAngularVelocity * FLIPPER_SURFACE_VELOCITY_SCALE;

    Vec2 surfaceVelocity(
      -arm.y * angularVelocity,
      arm.x * angularVelocity);

    surfaceVelocity *= flipperPower;

    limitVector(
      surfaceVelocity,
      FLIPPER_MAX_EXIT_SPEED);

    const float surfaceNormalSpeed =
      dot(surfaceVelocity, normal);

    const bool flipperDrivingBall =
      flipper.pressed && flipperMoving && surfaceNormalSpeed > 0.0f && flipperPower > 0.0f;

    const Vec2 effectiveSurfaceVelocity =
      flipperDrivingBall
        ? surfaceVelocity
        : Vec2(0.0f, 0.0f);

    Vec2 relativeVelocity =
      ball.vel - effectiveSurfaceVelocity;

    float normalVelocity =
      dot(relativeVelocity, normal);

    float tangentVelocity =
      dot(relativeVelocity, tangent);

    float restitution;
    float tangentDamping;

    if (flipperDrivingBall) {
      restitution =
        FLIPPER_ACTIVE_RESTITUTION;

      tangentDamping =
        FLIPPER_ACTIVE_TANGENT_DAMPING;
    } else if (flipper.pressed) {
      restitution =
        FLIPPER_HELD_RESTITUTION;

      tangentDamping =
        FLIPPER_HELD_TANGENT_DAMPING;
    } else {
      restitution =
        FLIPPER_DOWN_RESTITUTION;

      tangentDamping =
        FLIPPER_DOWN_TANGENT_DAMPING;
    }

    const float impactSpeed =
      -normalVelocity;

    if (normalVelocity < -FLIPPER_SOFT_BOUNCE_THRESHOLD) {

      normalVelocity =
        -normalVelocity * restitution;
    } else if (normalVelocity < 0.0f) {
      normalVelocity = 0.0f;
    }

    if (impactSpeed > FLIPPER_TANGENT_DAMPING_MIN_IMPACT || flipperDrivingBall) {

      tangentVelocity *= tangentDamping;
    } else {
      tangentVelocity *= 0.998f;
    }

    relativeVelocity =
      normal * normalVelocity + tangent * tangentVelocity;

    ball.vel =
      relativeVelocity + effectiveSurfaceVelocity;

    if (flipperDrivingBall) {
      ball.spin +=
        tangentVelocity * 0.003f * flipperPower;

      if (ball.spin > BALL_MAX_SPIN) {
        ball.spin = BALL_MAX_SPIN;
      }

      if (ball.spin < -BALL_MAX_SPIN) {
        ball.spin = -BALL_MAX_SPIN;
      }
    }

    limitVector(
      ball.vel,
      FLIPPER_MAX_EXIT_SPEED);
  }

  void applyContactFrictionAndSpin(
    Ball& ball,
    const Vec2& normal,
    float friction,
    float tangentDamping) {

    if (!ball.active) return;

    Vec2 tangent(
      -normal.y,
      normal.x);

    if (lengthSq(tangent) <= 0.00001f) {
      return;
    }

    tangent = normalize(tangent);

    const float tangentVelocity =
      dot(ball.vel, tangent);

    const float spinSurfaceSpeed =
      ball.spin * ball.radius;

    const float slip =
      tangentVelocity - spinSurfaceSpeed;

    const float correction =
      slip * friction;

    ball.vel -=
      tangent * correction;

    ball.spin +=
      (correction * BALL_SPIN_TRANSFER) / max(1.0f, ball.radius);

    if (tangentDamping < 1.0f) {
      const float newTangentVelocity =
        dot(ball.vel, tangent) * tangentDamping;

      const Vec2 normalPart =
        normal * dot(ball.vel, normal);

      const Vec2 tangentPart =
        tangent * newTangentVelocity;

      ball.vel =
        normalPart + tangentPart;
    }

    if (ball.spin > BALL_MAX_SPIN) {
      ball.spin = BALL_MAX_SPIN;
    }

    if (ball.spin < -BALL_MAX_SPIN) {
      ball.spin = -BALL_MAX_SPIN;
    }
  }

  void checkDrain(PinballTable& table) {
    if (table.ball.layer != BallLayer::Lower) {
      return;
    }

    if (table.ball.pos.y > SCREEN_H + 20.0f) {

      table.events.drained = true;
    }
  }

  void updateCooldowns(PinballTable& table) {
    for (size_t i = 0;
         i < table.upperBumperCount;
         ++i) {

      Bumper& bumper =
        table.upperBumpers[i];

      if (bumper.cooldown > 0) {
        bumper.cooldown--;

        if (bumper.cooldown == 0) {
          bumper.lit = false;
        }
      }
    }

    for (size_t i = 0;
         i < table.bumperCount;
         ++i) {

      Bumper& bumper =
        table.bumpers[i];

      if (bumper.cooldown > 0) {
        bumper.cooldown--;

        if (bumper.cooldown == 0) {
          bumper.lit = false;
        }
      }
    }

    for (size_t i = 0;
         i < table.slingshotCount;
         ++i) {

      Slingshot& slingshot =
        table.slingshots[i];

      if (slingshot.cooldown > 0) {
        slingshot.cooldown--;

        if (slingshot.cooldown == 0) {
          slingshot.lit = false;
        }
      }
    }
  }
};