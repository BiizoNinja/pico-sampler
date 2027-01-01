# Pico Sampler

A sample-based hardware sampler and sequencer built around the Raspberry Pi Pico W and PCM5102A I2S DAC.

Pico Sampler is an ongoing hardware and firmware project focused on building a compact, standalone sampling instrument inspired by dedicated hardware samplers.

The current prototype supports sample chopping, physical pad triggering, multiple playback modes, overlapping audio voices, and recording and looping pad performances.

Written in C using the Raspberry Pi Pico SDK, the project explores embedded audio development, digital signal processing, multicore programming, and real-time event sequencing.

## Project Status

**Working breadboard prototype**

The audio engine and core sequencer functionality are implemented. Physical pad controls, playback modes, master volume control, and sequence recording are operational.

The next development stages include completing the OLED interface, implementing SD-card sample storage, and designing dedicated hardware.

## Features

### Audio Engine

- I2S audio output through the PCM5102A DAC.
- 44.1 kHz, signed 16-bit PCM audio playback.
- WAV samples converted into C source files and compiled into firmware.
- Configurable sample chopping with individual start positions and lengths.
- Eight software voice slots supporting overlapping playback.
- Four playback modes:
  - **One-shot:** Plays the assigned sample chop once.
  - **Gate:** Plays while the corresponding pad is held.
  - **Loop:** Repeats the assigned chop until stopped or retriggered.
  - **Reverse:** Plays the assigned chop backwards.
- Fade-in and fade-out handling to reduce playback clicks.
- Potentiometer-controlled master output level.
- Audio processing delegated to the Pico's second core.

### Sequencer

- Recording of pad presses and releases.
- Four-beat count-in before recording.
- Looping playback of recorded sequences.
- Overdubbing while a sequence is playing.
- Adjustable tempo from 40 to 240 BPM.
- Quantization options:
  - Off
  - 1/4
  - 1/8
  - 1/16
  - 1/32
- Configurable pattern length from 1 to 8 bars.
- Metronome with an accented first beat.
- Undo and clear-pattern functionality.
- Dedicated physical record/control and playback buttons.
- LED indicators for sequencer states.

### Sample Conversion

Samples are embedded directly into the firmware as C source files.

A Python utility converts compatible WAV files into C arrays for compilation.

Supported input format:

- Mono audio
- 44,100 Hz sample rate
- 16-bit signed PCM

## Hardware

### Current Prototype

| Component | Purpose |
|---|---|
| Raspberry Pi Pico W | Main microcontroller |
| PCM5102A | I2S digital-to-analog conversion |
| Tactile push buttons | Sample pad and sequencer input |
| LEDs | Sequencer status indication |
| Potentiometer | Master output level |
| Breadboards and jumper wires | Prototype interconnections |
| External audio output | Headphones, amplifier or speaker |

The current application uses four physical sample pads, while the audio engine supports up to eight simultaneous software voices.

### I2S Connections

| PCM5102A | Pico W GPIO |
|---|---|
| BCK / BCLK | GPIO 7 |
| LRCK / LCK | GPIO 8 |
| DIN | GPIO 6 |
| GND | GND |
| VIN | Appropriate module supply |

Check the requirements of your particular PCM5102A breakout before connecting its power pin.

### Control Connections

| Control | Pico W GPIO |
|---|---|
| Pad 1 | GPIO 17 |
| Pad 2 | GPIO 19 |
| Pad 3 | GPIO 21 |
| Pad 4 | GPIO 22 |
| Pad mode button | GPIO 11 |
| Master volume potentiometer | GPIO 26 (ADC0) |
| Sequencer control button | GPIO 14 |
| Sequencer playback button | GPIO 13 |
| Control/status LED | GPIO 15 |
| Playback LED | GPIO 12 |

These assignments describe the current prototype firmware and are subject to change during hardware development.

## Software and Development Tools

- C
- Raspberry Pi Pico SDK 2.3.1
- Pico Extras
- CMake
- Python 3
- Git
- Raspberry Pi Pico toolchain 15_2_Rel1
- picotool 2.3.1

### Project Structure

```text
pico-sampler/
│
├── audio/
│   ├── *.wav
│   └── wav_to_c.py
│
├── include/
│   ├── audio_engine.h
│   ├── sequencer.h
│   └── ...
│
├── sample_src/
│   └── sample_4.c
│
├── src/
│   ├── main.c
│   ├── audio_engine.c
│   ├── sequencer.c
│   ├── oled.c
│   └── ui.c
│
├── CMakeLists.txt
├── pico_sdk_import.cmake
├── pico_extras_import.cmake
└── readme.md
```

`audio/` contains original WAV samples and the conversion utility.

`sample_src/` contains generated C source files containing embedded audio data.

`include/` contains header files and module interfaces.

`src/` contains the main application, audio engine, sequencer, and display/UI modules.

## Building

### Requirements

- Raspberry Pi Pico W
- Raspberry Pi Pico SDK
- Pico Extras
- CMake
- ARM GCC toolchain
- Python 3

### Configuration

The current CMake configuration targets the Raspberry Pi Pico W.

Check the following settings in `CMakeLists.txt`:

```cmake
set(PICO_BOARD pico_w CACHE STRING "Board type")

set(PICO_EXTRAS_PATH
    C:/pico/pico-extras
    CACHE PATH "Path to pico-extras"
)
```

Change `PICO_EXTRAS_PATH` to match your local Pico Extras installation.

The checked-in configuration uses Pico SDK 2.3.1, toolchain 15_2_Rel1 and picotool 2.3.1.

### Compile

Configure the project:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build
```

Flash the generated UF2 firmware to the Pico W using BOOTSEL mode.

## Adding Samples

Samples are currently compiled into the firmware. Runtime SD-card loading is planned for a future development stage.

### 1. Prepare a WAV file

The converter expects:

- Mono audio
- 44.1 kHz
- 16-bit signed PCM

### 2. Convert the WAV file

```bash
python audio/wav_to_c.py audio/sample.wav sample_src/sample.c
```

### 3. Include the generated source

Add the generated C file to the executable's source list in `CMakeLists.txt`.

Include its corresponding header in the application and configure the sample and chop boundaries.

Rebuild the firmware to include the new sample.

## Development Roadmap

The following roadmap distinguishes implemented functionality from planned development.

### Audio Engine

- [x] I2S audio output through PCM5102A
- [x] DAC tone testing
- [x] WAV-to-C conversion utility
- [x] Playback of compiled-in WAV samples
- [x] Individual sample chop triggering
- [x] One-shot, Gate, Loop and Reverse modes
- [x] Multiple simultaneous software voices
- [x] Master output level control
- [x] Basic fade handling
- [ ] SD-card sample loading
- [ ] Runtime sample and chop management
- [ ] Sample recording
- [ ] Additional sample manipulation

### Sequencer

- [x] Record pad-trigger events
- [x] Loop recorded sequences
- [x] Four-beat count-in
- [x] Overdub
- [x] Adjustable BPM
- [x] Quantization
- [x] Configurable pattern length
- [x] Metronome
- [x] Undo and clear pattern
- [ ] Persistent pattern saving and loading
- [ ] Advanced sequencing and editing controls

### User Interface

- [x] Basic physical pad input
- [x] Pad playback-mode selection
- [x] Potentiometer-based master volume
- [x] Sequencer buttons and status LEDs
- [ ] Complete OLED interface integration
- [ ] Rotary encoder input and navigation
- [ ] Menu and screen-state system
- [ ] Sample browser
- [ ] Pad configuration and sample editing screens
- [ ] Sequencer settings and status screens

### Hardware and Enclosure

- [x] Breadboard-based working prototype
- [ ] Dedicated control PCB
- [ ] Integrated Pico W, DAC and SD-card hardware
- [ ] Final power and audio-output design
- [ ] 3D-printed enclosure
- [ ] Internal mounting and wiring
- [ ] Fully assembled standalone instrument

### Future Expansion

- [ ] MIDI input and output
- [ ] Additional performance controls
- [ ] Save and load projects
- [ ] Storage and memory management for longer samples and larger projects

## Design Direction

The intended final instrument is a compact standalone sampler with:

- Physical sample pads, buttons and rotary controls.
- An OLED display for sample browsing, editing and sequencer feedback.
- SD-card storage for samples and project data.
- A custom PCB integrating the microcontroller, DAC, storage and controls.
- A dedicated 3D-printed enclosure.

The design takes inspiration from hardware samplers such as the Boss SP-303, with an emphasis on hands-on sample manipulation and pattern-based performance.

## Project Goals

This project serves as a practical exploration of:

- Embedded C and microcontroller programming.
- I2S audio communication.
- PIO, DMA and buffered audio output.
- Multicore processing on the RP2040.
- Digital audio representation and sample playback.
- Real-time audio processing.
- Event-driven sequencing and quantization.
- PCB design and embedded hardware integration.

---

Built around the Raspberry Pi Pico W.

**Work in progress.**