# FlipClock desktop simulator

Build from the repository root with CMake 3.16 or later and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/scene_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/scene_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the configure command.

The optional directory argument selects the output folder. The simulator writes 160 numbered PPM frames at 50 ms intervals and five named stills. Matching files are overwritten. It starts at 12:59:56, crosses the hour and switches to 12-hour time at 5.5 seconds. The device reads its RTC instead.

On Windows, run ./tools/simulator/make_images.ps1 in PowerShell with ImageMagick 7 on PATH to generate the GIF and PNGs in docs/images.

The tests cover time adjustment, midnight rollover and display format, deterministic frames, palette cycling, byte order, partial strips, buffer guards and both output sizes.
