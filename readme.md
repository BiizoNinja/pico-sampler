# Pico Sampler

A sample-based audio sampler and sequencer built around the Raspberry Pi Pico W and PCM5102A I2S DAC.

Pico Sampler is an ongoing hardware and software project focused on building a compact, standalone sampling instrument. The current prototype plays audio samples, divides a sample into chops, triggers those chops through physical controls, and records and loops pad performances.

The firmware is written in C with the Raspberry Pi Pico SDK. The project is also an exploration of embedded audio, real-time processing, digital signal processing, and hardware interface design.

> **Project status:** Working breadboard prototype. The audio engine and core sequencing features are implemented. The next development stage is the OLED-based user interface, followed by SD-card sample storage and custom hardware.

## Current features

### Audio engine

- I2S audio output through the PCM5102A DAC.
- 44.1 kHz, signed 16-bit PCM sample playback.
- WAV samples converted into C source files and compiled into firmware.
- Sample chopping with configurable start positions and lengths.
- Eight software voice slots for overlapping playback.
- Four pad playback modes:
  - **One-shot:** plays the assigned chop once.
  - **Gate:** plays while the pad is held.
  - **Loop:** repeats the assigned chop until stopped or retriggered.
  - **Reverse:** plays the assigned chop backwards.
- Short fade-in and fade-out handling to reduce clicks.
- Master output level controlled by a potentiometer.
- Audio processing runs on the Pico's second core.

### Sequencer

- Record pad presses and releases into a sequence.
- Four-beat count-in before recording.
- Looping sequence playback.
- Overdub while a sequence is playing.
- Adjustable tempo from 40 to 240 BPM.
- Quantization options: off, 1/4, 1/8, 1/16 and 1/32.
- Configurable pattern length from 1 to 8 bars.
- Metronome with an accented first beat.
- Undo and clear-pattern functions.
- Physical record/control and playback buttons with status LEDs.

### Sample conversion

- Python utility for converting WAV files into C source files.
- The converter expects mono, 44.1 kHz, signed 16-bit PCM WAV files.

## Hardware

### Current prototype

| Component | Role |
|---|---|
| Raspberry Pi Pico W | Main microcontroller |
| PCM5102A I2S DAC | Digital-to-analog audio output |
| Breadboards and jumper wires | Prototype interconnections |
| Tactile push buttons | Pad and sequencer input |
| LEDs | Sequencer state indication |
| Potentiometer | Master output level |
| Audio output stage | Headphone, amplifier or speaker connection, depending on the test setup |

The current firmware configures four physical sample pads. The audio engine supports up to eight simultaneous software voices.

### I2S connections

The current CMake configuration assigns the I2S pins as follows:

| PCM5102A | Pico W GPIO |
|---|---:|
| BCK / BCLK | 7 |
| LRCK / LCK | 8 |
| DIN | 6 |
| GND | GND |
| VIN | Appropriate supply for the DAC module |

Check the requirements of your particular PCM5102A breakout before connecting its power pin.

### Current control connections

The current application uses these GPIO assignments:

| Control | Pico W GPIO |
|---|---:|
| Pad 1 | 17 |
| Pad 2 | 19 |
| Pad 3 | 21 |
| Pad 4 | 22 |
| Pad mode button | 11 |
| Master level potentiometer wiper | 26 (ADC0) |
| Sequencer control button | 14 |
| Sequencer playback button | 13 |
| Control/status LED | 15 |
| Playback LED | 12 |

These pin assignments describe the current prototype firmware and are subject to change during the UI and PCB stages.

## Software and tools

- C
- Raspberry Pi Pico SDK
- Pico Extras
- CMake
- Python 3
- Git

The checked-in CMake configuration currently specifies Pico SDK 2.3.1, Pico toolchain 15_2_Rel1 and picotool 2.3.1. The Pico Extras path is configured locally in `CMakeLists.txt` and should be adjusted to match your development environment.

## Project structure

```text
pico-sampler/
├── audio/          # Source WAV files and WAV-to-C conversion utility
├── include/        # Header files and module interfaces
├── sample_src/     # Generated C sample data
├── src/            # Main application, audio engine and sequencer
├── CMakeLists.txt
├── pico_sdk_import.cmake
├── pico_extras_import.cmake
└── README.md
```

## Building

1. Install the Raspberry Pi Pico SDK and Pico Extras.
2. Make sure CMake can locate the SDK and Pico Extras.
3. Check the local `PICO_EXTRAS_PATH` setting in `CMakeLists.txt`.
4. Configure and build the project with CMake and your preferred build system.
5. Flash the generated UF2 firmware to the Raspberry Pi Pico W.

The project currently targets the Raspberry Pi Pico W.

## Adding a sample

Samples are currently compiled into the firmware. They are not loaded from an SD card yet.

Convert a WAV file into a C source file:

```bash
python audio/wav_to_c.py audio/<sample_name>.wav sample_src/<sample_name>.c
```

The input file must be:

- Mono
- 44,100 Hz
- 16-bit signed PCM

Add the generated `.c` file to the executable's source list in `CMakeLists.txt`, include its generated header in the application, and configure the sample and chop boundaries in the application.

## Development roadmap

The roadmap reflects the current firmware and hardware prototype. Checked items are implemented in the current codebase. Unchecked items are planned or still in progress.

### Audio engine

- [x] I2S audio output through PCM5102A
- [x] DAC tone test
- [x] WAV-to-C conversion utility
- [x] Playback of compiled-in WAV samples
- [x] Trigger individual sample chops
- [x] One-shot, gate, loop and reverse playback modes
- [x] Multiple simultaneous software voices
- [x] Master output level control
- [x] Basic fade handling to reduce playback clicks
- [ ] SD-card sample loading
- [ ] Runtime sample and chop management
- [ ] Sample recording
- [ ] Additional sample manipulation tools

### Sequencer

- [x] Record pad-trigger events
- [x] Loop recorded sequences
- [x] Count-in
- [x] Overdub
- [x] Adjustable BPM
- [x] Quantization
- [x] Configurable pattern length
- [x] Metronome
- [x] Undo and clear pattern
- [ ] Persistent pattern saving and loading
- [ ] More advanced sequencing and editing controls

### User interface and controls

- [x] Basic physical pad input
- [x] Pad playback-mode selection
- [x] Potentiometer-based master level control
- [x] Sequencer buttons and status LEDs
- [ ] OLED display integration
- [ ] Rotary encoder input and navigation
- [ ] Menu and screen-state system
- [ ] Sample browser
- [ ] Pad configuration and sample editing screens
- [ ] Sequencer status and settings screens
- [ ] Final pad and button layout

### Hardware and enclosure

- [x] Breadboard-based working prototype
- [ ] Dedicated control and interface PCB
- [ ] Integrated Pico W, DAC and SD-card hardware
- [ ] Final power and audio-output design
- [ ] 3D-printed enclosure
- [ ] Mounting and internal wiring
- [ ] Fully assembled standalone instrument

### Future expansion

- [ ] MIDI input and output
- [ ] Additional performance controls
- [ ] Save and load projects
- [ ] Review memory and storage limits for longer samples and larger projects

## Design direction

The intended final instrument is a compact standalone sampler with:

- Physical sample pads, buttons, knobs and rotary encoder controls.
- An OLED display for browsing, editing and sequencer feedback.
- SD-card storage for sample loading and project data.
- A custom PCB integrating the microcontroller, audio DAC, storage and controls.
- A 3D-printed enclosure.

The exact control layout, display interface and storage architecture will be finalized as the prototype develops.

## Project goals

This project is a practical exploration of:

- Embedded C and microcontroller programming.
- I2S audio communication.
- PIO, DMA and buffered audio output.
- Multicore processing on the RP2040.
- Digital audio representation and sample playback.
- Real-time event handling.
- Sequencing, quantization and timing.
- PCB design and embedded hardware integration.

---

Built around the Raspberry Pi Pico W.
