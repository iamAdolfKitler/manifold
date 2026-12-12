# Manifold — Coupled Thermodynamic + Kinematic Engine Simulator

An interactive, GPU-accelerated **Internal Combustion Engine Simulator, Acoustic Dyno Bench, and Drivetrain Testbed** powered by **[NoGravity (`libnogravity`)](https://github.com/iamAdolfKitler/nogravity)**, targeting **macOS (Apple Silicon / Metal)** and **Windows (Vulkan / Direct3D 12)** via **SDL3 (`SDL_gpu` + `SDL_AudioStream`)**.

![Manifold Carbon Pit-Wall — Porsche 911 GT3 RS Straight-Cut](docs/screenshots/gt3rs_seq.png)

---

## Visual Showcase

| Lexus LFA `4.8L 1LR-GUE V10` | Honda `RA620H 1.6L V6 Turbo Hybrid` |
| :---: | :---: |
| ![Lexus LFA V10](docs/screenshots/lfa_v10.png) | ![Honda RA620H V6T](docs/screenshots/ra620h_v6t.png) |

| Ferrari `12Cilindri 6.5L V12` | Porsche `911 GT3 RS Straight-Cut` |
| :---: | :---: |
| ![Ferrari 12Cilindri V12](docs/screenshots/12cilindri_v12.png) | ![Porsche GT3 RS Straight-Cut](docs/screenshots/gt3rs_seq.png) |

---

## Key Engineering Capabilities

- **True Coupled Multi-Cylinder Physics (`nogravity::EngineSimulator`)**:
  - Open-system First Law gas dynamics per cylinder (`wiebe_combustion` heat release, `woschni_htc` wall heat transfer, compressible `orifice_mass_flow` intake & exhaust valves, and temperature-dependent gas properties $\gamma(T), c_p, c_v$).
  - Exact slider-crank piston-conrod kinematics across **Inline**, **180° Boxer / Flat**, and **Vee** cylinder banks (`60°`, `65°`, `72°`, `90°`), plus Chen-Flynn + windage friction, starter cranking dynamics, and ECU deceleration fuel cut-off (`DFCO`).
  - Analytical reflected-inertia driveline clutch & `6/7/8`-speed gearbox solver tailored per vehicle chassis (`vehicle_mass_kg`, `drag_area_cda`, `wheel_radius_m`, `final_drive`, and `clutch_max_torque_nm`).

- **44.1 kHz Physical Waveguide Acoustic Synthesizer**:
  - `12`-channel per-cylinder primary exhaust header delay lines feeding dual bank collectors, H/X-pipe coupling, midpipe, and tailpipe waveguides.
  - Combines choked exhaust blowdown shockwaves, bipolar pumping waves, stroke-to-stroke combustion dispersion, block/valvetrain mechanical transients, and Helmholtz airbox induction growl.
  - Includes **straight-cut sequential gearbox tooth-mesh whine** (`GT3R`, `F1-H`, `CADI`, `COY`) and **turbocharger compressor spool + blow-off flutter** (`RA620H V6T`).

- **Carbon Motorsport (`GT3 / Pit-Wall`) GPU Cockpit**:
  - `16`-segment progressive RPM shift-light LED strip, hero `END` / `ALL` engine cutaway, per-cylinder firing indicators (`C1–C12`), twin `TACHOMETER` & `SPEED` gauges, vertical `THROTTLE` & `CLUTCH` pedals, boost/VE/SCFM/AFR/fuel bars, and a 4-panel bottom telemetry dock (`Audio Waveform`, `Dyno Torque & Power`, `Cyl 1 P-V Loop`, `720° Valves / P / T`).

---

## Included Engine Lineup (13 Architectures)

| # | Preset | Architecture | Displacement | CR | Redline | Gearbox | Special Audio / Traits |
| :-: | :--- | :--- | :---: | :---: | :---: | :--- | :--- |
| `1` | `2.0L I4` | 4-Cyl Inline | `2.0 L` | `11.2:1` | `7,800 RPM` | 6-Speed (`FD 4.30`) | Staggered 4-2-1 primaries |
| `2` | `2.5L BOXER-4` | 4-Cyl 180° Boxer | `2.5 L` | `9.5:1` | `7,200 RPM` | 6-Speed AWD (`FD 3.90`) | Unequal-length (UEL) Boxer rumble |
| `3` | `3.0L V6` | 6-Cyl 60° Vee | `3.0 L` | `11.4:1` | `8,200 RPM` | 6-Speed GT (`FD 3.73`) | Asymmetrical twin 3-into-1 collectors |
| `4` | `5.2L V8` | 8-Cyl 90° Crossplane | `5.2 L` | `11.2:1` | `8,000 RPM` | 6-Speed (`FD 3.55`) | Crossplane `L-L-L` bank burble + H-pipe |
| `5` | `3.0L V10` | 10-Cyl 72° F1 Vee | `3.0 L` | `12.8:1` | `12,500 RPM` | 6-Speed F1 (`FD 4.65`) | `2.5x` bank warble + `5x` F1 howl |
| `6` | `6.2L V12` | 12-Cyl 60° Exotic Vee | `6.2 L` | `12.0:1` | `9,200 RPM` | 6-Speed (`FD 3.42`) | Matched 6-into-1 Italian headers |
| `7` | `4.8L LFA V10` | Lexus LFA `1LR-GUE` 72° V10 | `4.8 L` | `12.0:1` | `9,500 RPM` | 6-Speed Aisin (`FD 3.42`) | Yamaha surge chamber + equal-length headers |
| `8` | `4.0L GT3 RS` | Porsche 911 GT3 RS Flat-6 | `4.0 L` | `13.3:1` | `9,000 RPM` | 6-Speed PDK (`FD 4.19`) | Equal-length motorsport titanium Flat-6 |
| `9` | `4.0L GT3-SEQ` | 911 GT3 RS Straight-Cut | `4.0 L` | `13.3:1` | `9,000 RPM` | 6-Speed Dog-Ring `SEQ` (`FD 4.10`) | **Straight-cut sequential gear whine** |
| `10` | `RA620H V6T` | Honda F1 `RA620H` V6 Turbo | `1.6 L` | `12.5:1` | `13,500 RPM` | 8-Speed F1 `SEQ` (`FD 4.25`) | **3.1 bar turbo boost, spool whistle & BOV** |
| `11` | `6.5L 12CILINDRI` | Ferrari `F140HD` 65° V12 | `6.5 L` | `13.5:1` | `9,500 RPM` | 8-Speed F1 DCT (`FD 3.44`) | Maranello `6`-into-1 headers |
| `12` | `5.5L CADI V8` | Cadillac `V-Series.R` `LMC55R` | `5.5 L` | `12.2:1` | `8,800 RPM` | 7-Speed Xtrac `SEQ` (`FD 3.35`) | Endurance crossplane V8 + Xtrac whine |
| `13` | `5.4L COYOTE V8` | Ford Coyote Hypercar/GT3 V8 | `5.4 L` | `12.0:1` | `8,200 RPM` | 6-Speed Race `SEQ` (`FD 3.62`) | DOHC Coyote V8 growl + race transaxle |

---

## Build & Run

### Prerequisites
- **SDL3** and **FreeType 2** (`brew install sdl3 freetype` on macOS)
- All required **NoGravity** thermodynamic & slider-crank physics sources are bundled in `vendor/nogravity/`—no external physics engine setup required.

### Compile & Launch (macOS)
```bash
cd manifold
make -j8
make run
```

### CMake Build (macOS / Windows)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### CLI Options
```bash
./build/Manifold --preset 9 --dyno          # Launch Honda RA620H on a dyno sweep
./build/Manifold --test-behavior --no-audio # Automated 13-engine behavior & shift verification
./build/Manifold --preset 8 --screenshot out.png --smoke-test 180
```

---

## Controls

- **Throttle**: `W` (open) / `Q` (close) / `Z` or `Backspace` (snap to `0%`) / hold `Space` (`85%`) / drag `THR` bar or click `-10%`, `IDLE`, `+10%`
- **Clutch & Gearbox**: Drag `CLT` bar · `Up` / `Down` or click `[-]` / `[+]` in `SYSTEMS & GEARBOX` (`N`, `1`–`8`)
- **Ignition & Starter**: `I` (toggle ignition / fuel cut) · hold `S` or click `STARTER` (crank from `0 RPM`)
- **Dyno & Sim**: `D` (dyno brake) · `H` (hold target RPM) · click `DYNO PULL` (automated WOT sweep) · drag `SIM SPEED` / `DYNO TARGET` dials
- **Engine Switcher**: Click any card in `ENGINES (13)`, or press `1`–`9`, `0`, `-`, `=`, or `[` / `]`
- **View & Audio**: `V` (`VIEW: END` / `VIEW: ALL` cutaway) · `M` (mute) · `R` (reset) · drag `VOL`, `CONV`, `+HF`, `-LF`, `-HF`, `LVL` dials
