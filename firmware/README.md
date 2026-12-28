# Archery Passport

Offline archery training for FoloToy AI Passport Standard and Motion. Built from the official ESP32-C3 baseline with ESP-IDF 5.5.3. This application uses the BSP, three buttons and a dedicated LVGL training interface. The hardware-test demo is excluded.

Use UP and DOWN to choose a preset, then OK to select a round and confirm parameters. Press OK to record each arrow and confirm a full end. Hold logical DOWN to undo or logical UP for the training menu. Flipping the display also swaps the two keys. History and the active draft stay on the badge.

Run the official [build and test workflow](docs/development/engineering/build-and-test.md). See [device constraints](docs/archery.md) before testing. A build does not verify hardware behavior.
