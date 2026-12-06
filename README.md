# Last Flight
A survival game where 4 people are on a plane that crashes into a mountain and become stranded on an island.

## Gameplay
- Tap anywhere on the island to move the selected survivor.
- Tap another survivor or their portrait to take control of them.
- Eat coconuts from palm trees, drink from the spring and loot supply crates from the wreck.
- Stay near the campfire at night or you will freeze.
- Survivors you are not controlling look after themselves.

## Building
The game is written in C++ using Android NativeActivity and OpenGL ES 2.0.

Requirements: JDK 17, Android SDK, Android NDK and Gradle 8.14.

```
gradle assembleRelease
```

The APK is generated at `app/build/outputs/apk/release`.
