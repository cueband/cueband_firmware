# Using InfiniSim with the CueBand firmware

[InfiniSim](https://github.com/InfiniTimeOrg/InfiniSim) runs the InfiniTime UI on a PC (SDL2),
so you can develop and test without hardware.

This fork is based on InfiniTime **1.10.0**, so you must use the **v1.10.0 tag of InfiniSim** —
current InfiniSim `main` tracks a newer InfiniTime with incompatible APIs.

The patch `infiniSim-cueband.patch` adapts InfiniSim v1.10.0 to build this fork. It:

- lets CMake build against this repository via `-DInfiniTime_DIR`
- adds the symptom diary storage (`SymptomController`) to the simulator build
- adjusts controller construction for this fork's constructor signatures
- adds `--selftest` (storage self-test) and `--uitest` (renders the symptom tracker
  flow and saves screenshots) modes to `main.cpp`
- lets the stub `NimbleController` accept the additional controller argument

## 1. Clone InfiniSim at v1.10.0

```sh
git clone https://github.com/InfiniTimeOrg/InfiniSim.git
cd InfiniSim
git checkout v1.10.0
git submodule update --init lv_drivers libpng
```

## 2. Apply the patch

Copy `doc/simulator/infiniSim-cueband.patch` from this repository and apply it in the
InfiniSim directory:

```sh
git apply /path/to/infiniSim-cueband.patch
```

## 3. Install build dependencies

- CMake, a C++ compiler, SDL2, libpng, pkg-config, `patch`, Python 3 + Pillow
- Node.js with `lv_font_conv@1.5.2` (font generation)

### macOS (Homebrew)

```sh
brew install cmake pkg-config sdl2 libpng node python3
pip3 install pillow
cd /path/to/InfiniSim && npm install lv_font_conv@1.5.2
```

(`patch` is preinstalled on macOS. If CMake cannot find SDL2 on Apple Silicon,
add `-DCMAKE_PREFIX_PATH=/opt/homebrew` to the cmake command in step 4.)

### Debian/Ubuntu

```sh
sudo apt install cmake g++ libsdl2-dev libpng-dev pkg-config patch python3-pil npm
cd InfiniSim && npm install lv_font_conv@1.5.2
```

## 4. Build

Point CMake at this firmware repository and define `CUEBAND_SIM_BUILD` (this selects the
minimal simulator configuration in `src/cueband.local.h`; hardware builds are unaffected):

```sh
mkdir build && cd build
cmake .. -DInfiniTime_DIR=/path/to/this/repository \
  -DCMAKE_CXX_FLAGS="-DCUEBAND_SIM_BUILD" -DCMAKE_C_FLAGS="-DCUEBAND_SIM_BUILD"
make -j
```

## 5. Run

```sh
./infinisim             # normal simulator window (keyboard/mouse controlled)
./infinisim --selftest  # storage self-test; headless, no display required
./infinisim --uitest    # renders the symptom tracker flow and saves PNG screenshots;
                        # requires a display (e.g. Xvfb on a headless machine)
```

The simulator uses `spiNorFlash.raw` in the working directory as emulated SPI flash
(littlefs filesystem).
