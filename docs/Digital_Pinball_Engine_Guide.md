# Digital Pinball Engine Guide

This guide documents the current compiled-table architecture for the ESP32-S3 Digital Pinball engine. The core rule is:

> `TableDefinition` describes a table. `PinballTable` owns the live mutable copy. Input, physics, game logic, and rendering operate on that runtime state.

## Engine map

```text
TableDefinition (blueprint)
        | validate + copy
        v
PinballTable (live state)
        |
        +-- PinballInput changes controls
        +-- PinballPhysics moves/collides and emits events
        +-- PinballGame interprets events and changes score/state
        +-- PinballRenderer draws the current state
```

## File ownership

| File | Owns |
|---|---|
| `DigitalPinball.ino` | Startup, table selection, scheduling |
| `PinballConfig.hpp` | Hardware and engine-wide tuning |
| `PinballMath.hpp` | Vector math |
| `PinballTypes.hpp` | Shared object types, rules, layers, events |
| `TableDefinition.hpp` | Blueprint and load-result contract |
| `StarterTableDefinition.hpp` | Starter table content |
| `PinballTable.hpp` | Runtime storage, validation, loading, reset |
| `PinballPhysics.hpp` | Motion, collision, sensors, layers |
| `PinballGame.hpp` | Scoring, balls, target banks |
| `PinballInput.hpp` | GPIO to semantic controls |
| `PinballRenderer.hpp` | Drawing and dirty-region state |
| `TableArt.cpp/.h` | RGB565 PROGMEM art |

## Architecture rules

1. No starter coordinates in engine files.
2. Engine headers do not include a specific table definition.
3. Physics emits facts; game logic awards points.
4. Loop to runtime counts, never storage capacities.
5. Renderer obtains art through the loaded table.
6. Oversized or malformed definitions are rejected, not truncated.
7. Cross-object links are validated before loading.
8. Runtime code mutates `PinballTable`, never static definition arrays.
9. Optional features use zero counts, inactive flags, or `-1` semantic references.

## Creating a new table

1. Create `MyTableDefinition.hpp` and art files.
2. Define unique semantic index constants in a namespace.
3. Author arrays for rails, flippers, bumpers, sensors, etc.
4. Verify aggregate initializer field order in `PinballTypes.hpp`.
5. Assemble a `TableDefinition` with named assignments.
6. Use `nullptr` plus count `0` for omitted collections.
7. Set optional semantic references to `-1`.
8. Load it from the `.ino` with `table.begin(MY_TABLE)`.
9. Build both the starter and new table without engine edits.

## Adding a new table feature

Carry the feature vertically through the architecture:

1. Define authored properties, runtime state, physics, rendering, events, and rules.
2. Add or extend a type in `PinballTypes.hpp`.
3. Extend `TableDefinition` with safe defaults.
4. Add `MAX_*`, runtime storage, and count in `PinballTable`.
5. Add pointer/count, capacity, semantic, and link validation.
6. Copy definition data and explicitly initialize transient state.
7. Add physics behavior using runtime counts and layers.
8. Emit events for gameplay meaning.
9. Interpret those events in `PinballGame`.
10. Add initial rendering, draw order, dirty bounds, and previous-state capture.
11. Author one table that uses it and one that omits it.

## Validation contract

Loading is transactional. Validate before changing the live table:

- count/pointer consistency
- count <= `MAX_*`
- semantic indices in range or `-1`
- sensor links in range
- target group IDs and ranges
- rules policy
- art pointer and dimensions

## Physics checklist

- Use `table.*Count` loops.
- Respect `active` and `ball.active`.
- Decide valid ball layers.
- Correct penetration before reflecting velocity.
- Reflect only inward velocity.
- Apply restitution, kick, friction, spin, and speed limits deliberately.
- Clear sensor `wasInside` after teleports/layer transitions.

## Renderer checklist

For every mutable visible feature:

- draw it in the correct layer order
- track previous state
- dirty both old and new bounds
- redraw it in buffered/tiled paths
- capture current state after draw

## Test matrix

- Starter table loads and plays.
- Minimal second table loads and plays.
- Invalid references fail with the expected `TableLoadResult`.
- Optional omitted categories remain safe.
- Plunger, flippers, sensors, ramp layers, scoring, target banks, drains, and dirty redraw all pass smoke tests.

## Future `.tbl` path

Do not serialize the current raw pointers. Parse file bytes into owned temporary arrays, construct a `TableDefinition` view over them, validate, then commit to `PinballTable`. Use fixed-width integers, explicit versioning, and validated IDs/indices.
