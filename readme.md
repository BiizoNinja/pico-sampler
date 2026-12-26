# Pico Sampler

A sample-based audio sampler and sequencer built around the Raspberry Pi Pico W and PCM5102A I2S DAC.

The project aims to develop a compact hardware sampler capable of playing audio samples, triggering individual sample chops, recording sequences, and playing them back in a loop.

Written in C using the Raspberry Pi Pico SDK, this project also serves as an exploration of embedded audio development, digital signal processing, and real-time systems.

## Current Features

- I2S audio output through the PCM5102A DAC.
- Playback of WAV samples compiled into firmware.
- Support for mono, 44.1 kHz, signed 16-bit PCM audio.
- Python utility for converting WAV files into C source files.
- Triggering individual chops from audio samples.
- Recording sequences of sample triggers.
- Looping playback of recorded sequences.

## Hardware

| Component | Description |
|---|---|
| Microcontroller | Raspberry Pi Pico W |
| DAC | PCM5102A I2S DAC module |
| Audio output | External amplifier and speaker |

### I2S Connections

| PCM5102A | Pico W |
|---|---|
| BCK | GPIO 7 |
| LRCK | GPIO 8 |
| DIN | GPIO 6 |
| GND | GND |
| VIN | Appropriate module supply |

## Software and Tools

- C
- Raspberry Pi Pico SDK
- Pico Extras
- CMake
- Python 3
- Git

## Project Structure

`audio/` contains the original WAV files and conversion utility.

`sample_src/` contains the generated C source files holding the audio sample data.

`include/` contains the corresponding headers and interfaces for the sample data, sequencer, and trigger system.

`src/` contains the main application, sequencer implementation and audio engine.

## Building

1. Install the Raspberry Pi Pico SDK and Pico Extras.
2. Configure the project using CMake.
3. Build the project using your preferred build system.
4. Flash the generated UF2 firmware to the Pico W.

## Converting WAV Files

Audio samples are converted into C source files before compilation.

Run the conversion script with the input WAV file and desired output C file:

    python audio/wav_to_c.py audio/{sample_name}.wav sample_src/{sample_name}.c

The converter currently expects mono, 44.1 kHz, signed 16-bit PCM WAV audio.

After conversion, ensure the generated C files are included in the executable's source list in `CMakeLists.txt`.

## Development Roadmap

- [x] I2S audio output
- [x] DAC tone test
- [x] WAV-to-C conversion utility
- [x] Playback of compiled-in audio samples
- [x] Trigger individual sample chops
- [x] Record sequences of sample triggers
- [x] Loop recorded sequence playback
- [ ] Multiple simultaneous sample voices
- [ ] Sample recording and manipulation
- [ ] More advanced sequencing controls
- [ ] MIDI input and output
- [ ] LCD interface
- [ ] Physical button and velocity-pad controls
- [ ] Enclosure and standalone hardware integration

## Project Goals

The project explores several areas of embedded audio development:

- Digital audio sampling and quantization
- I2S communication
- DMA and PIO on the RP2040
- Audio buffering and real-time playback
- Digital signal processing
- Event-based sequencing
- Embedded C and hardware interfacing

## Status

**Work in progress.**

The sampler currently supports compiled-in WAV sample playback, individual sample chop triggering, recording sequences of chops, and looping playback of recorded sequences.

Further development will focus on expanding the audio engine, improving sequencing functionality, and integrating a physical user interface.

---

Built with the Raspberry Pi Pico W.
