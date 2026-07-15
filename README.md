# wav2header

Converts WAV files into C header files suitable for PWM audio playback on the Raspberry Pi Pico.

Resamples to a target rate, normalizes to 8-bit unsigned PCM, and emits a `uint8_t` array and a length `#define` — matching the format expected by the pico-pwm-audio firmware.

## Dependencies

- **libsamplerate** — for high-quality sinc resampling
- **dr_wav** (vendored in `include/dr_wav.h`) — single-header WAV reader

Install libsamplerate on Debian/Ubuntu:
```sh
sudo apt install libsamplerate-dev
```

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The binary is at `build/wav2header`.

## Usage

```
wav2header <input.wav> <output.h> [options]

Options:
  --rate <hz>     Target sample rate in Hz (default: 11000)
  --name <var>    C variable name prefix   (default: WAV_DATA)
  --loop-smooth   Append a smoothing sample to reduce click on looped playback
```

### Sample rates and PWM clock dividers

The Pico firmware clock is set to 176 MHz with a PWM wrap of 250, giving an effective tick rate of 704 kHz. The `clkdiv` setting controls the sample rate:

| Sample rate | `clkdiv` |
|-------------|----------|
| 11 kHz      | 8.0      |
| 22 kHz      | 4.0      |
| 44 kHz      | 2.0      |

### Examples

Convert at the default 11 kHz rate:
```sh
./build/wav2header alarm.wav alarm.h
```

Convert at 22 kHz with a custom variable name:
```sh
./build/wav2header alarm.wav alarm.h --rate 22050 --name ALARM
```

This produces a header usable in firmware:
```c
#include "alarm.h"   // defines ALARM_LENGTH and uint8_t ALARM[]
```

### Output format

```c
/*    File alarm.wav
 *    Sample rate 11000 Hz
 */
#define ALARM_LENGTH 12345

uint8_t ALARM[] = {
    128,130,135,141, ...
};
```

By default the array ends cleanly at the last sample. Pass `--loop-smooth` to append one extra value — the average of the first and last sample — which reduces the audible click when playback loops back to the start.
