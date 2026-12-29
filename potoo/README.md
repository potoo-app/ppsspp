# PPSSPP as Potoo's PSP engine

This branch is a PPSSPP release plus this folder, the `POTOO` option in the root `CMakeLists.txt` and one workflow. PPSSPP's own files stay as they are, so moving to its next release is a rebase.

It builds one library, `potoo-ppsspp`, that [Potoo](https://github.com/potoo-app/potoo) loads while a game runs. `potoo_engine.h` is everything Potoo sees of it. On a Mac a game runs in an app of its own instead, `mac/`, which is a window, sound and controls around the same library.

- **What a file is.** `potoo_engine_read` says it without starting a game, and `potoo-reader` is the same for a build host. It also unpacks a game's updates and add-ons. `read_test.py` checks each kind of file and damaged ones.
- **One game at a time.** `potoo_engine_end` stops every thread before it returns, and the next game can start in the same loaded copy or in a fresh one. `rounds.cpp` checks both by starting and quitting games over and over.
- **No network of its own.** `sockets.cpp` replaces the system's socket and name lookup calls inside the library. Ad hoc play goes through the room Potoo gives it (`lan.h`), and `lan.cpp` carries PPSSPP's relay transport over that room. The Mac app reaches it over a local socket (`lan_socket.h`).
- **Tests.** `mac/app_test.py` plays in the Mac app and quits it. `lan_pairs.py` runs PPSSPP's ad hoc tests, which were recorded on real PSPs, between consoles joined only by such a network, with as much delay as you ask for.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPOTOO=ON
ninja -C build potoo-ppsspp
```

On Linux, add `-DCMAKE_POSITION_INDEPENDENT_CODE=ON`. For an iPhone or iPad, add `-DCMAKE_TOOLCHAIN_FILE=cmake/Toolchains/ios.cmake -DIOS_PLATFORM=OS -DIOS_APP_STORE=ON`.
