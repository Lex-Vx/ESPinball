# Digital Pinball Engine

A data-driven digital pinball engine for the ESP32-S3 N16R8 with a 240×320 ILI9341 display.

The engine separates reusable runtime systems from authored table definitions. It currently includes one compiled starter table and is being developed toward support for multiple tables, runtime table loading, and a visual table editor.

## Current features

* Fixed-step pinball physics
* Flippers and plunger
* Rails, ramps, gates, bumpers, slingshots, and drop targets
* Lower, ramp, and upper playfield layers
* Sensor-driven table transitions
* Runtime table validation
* Definition-driven playfield geometry and artwork
* Dirty-region rendering
* Configurable table rules and scoring

## Hardware

* ESP32-S3 N16R8
* ILI9341 display
* 3 momentary push-buttons
* 240×320 portrait orientation
* 
* //TO DO: Add support for a back display, a pcm5102 i2s module, and DRV2605L haptic 
* // driver module - potentially adding solenoids along with the vibration.

## Documentation

See the [Digital Pinball Engine Guide](docs/Digital_Pinball_Engine_Guide.md).

## Project status

The engine/table separation is complete for compiled table definitions. The next milestone is validating the architecture with additional tables before implementing filesystem-loaded `.tbl` files.
