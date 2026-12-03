# OpenMotoRacer for Android

## Build
1. Unpack the SDL2 2.32.10 source to `android/SDL2/`.
2. Write `android/local.properties`: `sdk.dir=/path/to/Android/Sdk` (NDK 27.2, CMake 3.22.1).
3. With JDK 17 and Gradle 8.13: `gradle assembleRelease`.

The APK is `app/build/outputs/apk/release/app-release.apk`, signed with the debug key (for testing).
It holds no game data.

Optional icon, from your own copy of the game (needs Pillow):
`python3 icon.py "<game folder>/goggame-1207658895.ico"`, then build. It is the publisher's art:
do not share an APK that carries it.

## Play
Copy your installed GOG game folder (`game.EXE`, `data/`, `02.wav`-`13.wav`) to the device.
On first start press "Pick game folder" and choose it. The files are copied into the app.

Menus work by touch. In a race there are controls on the screen: a stick on the left that steers by
degrees (it comes to where the thumb lands), gas, brake and turbo on the right, pause at the top.
There are no gear buttons: use the automatic gearbox. On a dirt bike the stick pushed far over
makes it slide, as a joystick does in the game. A gamepad or a keyboard works too. Back is the
game's Escape.

A race fills a wide screen: more is seen to the sides. Menus stay 4:3.
