import wave
import sys
from pathlib import Path

input_file = Path(sys.argv[1])
output_file = Path(sys.argv[2])
sample_name = sys.argv[3]

with wave.open(str(input_file), "rb") as wav:
    channels = wav.getnchannels()
    sample_rate = wav.getframerate()
    sample_width = wav.getsampwidth()
    frames = wav.getnframes()

    if channels != 1:
        raise ValueError("Expected mono audio")

    if sample_rate != 44100:
        raise ValueError("Expected 44100 Hz")

    if sample_width != 2:
        raise ValueError("Expected 16-bit PCM")

    audio_data = wav.readframes(frames)

samples = [
    int.from_bytes(audio_data[i:i+2], "little", signed=True)
    for i in range(0, len(audio_data), 2)
]

with output_file.open("w") as f:
    f.write("#include <stdint.h>\n\n")
    f.write(f"const int16_t {sample_name}[] = {{\n")

    for i in range(0, len(samples), 12):
        f.write("    ")
        f.write(", ".join(map(str, samples[i:i+12])))
        f.write(",\n")

    f.write("};\n\n")
    f.write(f"const unsigned int {sample_name}_length = {len(samples)};\n")

print(f"Converted {len(samples)} samples")
print(f"Duration: {len(samples) / sample_rate:.2f} seconds")