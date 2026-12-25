# syspulse

A lightweight, real-time hardware and system monitor for Linux, written in C.

SysPulse reads its data straight from `/proc` and `/sys`, with no daemons and no
dependencies beyond `ncurses`. It refreshes once per second in a terminal UI.

> **Status:** early development (v0.1.0). Developed and tested on Fedora.

## Features

- **System**: uptime
- **CPU**: vendor, model, physical cores, logical CPUs, total usage and
  per-core usage
- **Memory**: RAM and swap, in use / total, with usage bars
- **GPU** (AMD and Intel): core clock, memory clock (AMD) and load (AMD)
- **Temperatures**: every sensor exposed under `/sys/class/hwmon`
  (CPU, NVMe, GPU, ...), grouped by chip
- **Color-coded bars and temperatures**: green, yellow at 70% (70 °C for
  temperatures) and red at 90% (85 °C for temperatures)
- Clean exit with `q`, `Ctrl+C` or `SIGTERM`; the terminal is always restored

## Requirements

- Linux (uses `/proc` and `/sys`)
- GCC (C17) and `make`
- ncurses development files

On Fedora:

```bash
sudo dnf install gcc make ncurses-devel
```

On Debian/Ubuntu:

```bash
sudo apt install build-essential libncurses-dev
```

## Build and run

```bash
git clone https://github.com/levisenandrade/syspulse.git
cd syspulse
make
./syspulse
```

Or build and run in one step:

```bash
make run
```

Other targets:

| Command | What it does |
|---|---|
| `make` | Builds the `syspulse` executable |
| `make run` | Builds (if needed) and runs it |
| `make clean` | Removes object files, dependency files and the executable |

## Usage

| Key | Action |
|---|---|
| `q` | Quit |
| `Ctrl+C` | Quit |

The screen refreshes every second. If the terminal is too small, the lines that
do not fit are simply cut.

## Supported hardware

| Feature | Source | Notes |
|---|---|---|
| Uptime | `/proc/uptime` | |
| CPU info | `/proc/cpuinfo` | On ARM and some VMs, physical cores fall back to the number of logical CPUs |
| CPU usage | `/proc/stat` | Computed from the difference between two readings |
| Memory and swap | `/proc/meminfo` | Uses `MemAvailable`, not `MemFree` |
| Temperatures | `/sys/class/hwmon/hwmon*/temp*_input` | Unreadable sensors are skipped |
| GPU, AMD | `/sys/class/drm/card*/device` | Clocks from `hwmon` (`freq1_input`, `freq2_input`) with `pp_dpm_*` as a fallback; load from `gpu_busy_percent` |
| GPU, Intel | `/sys/class/drm/card*` | Core clock from `gt_cur_freq_mhz` (the `i915` driver) |
| GPU, NVIDIA | n/a | Detected, but not supported yet: the proprietary driver needs NVML |

Missing hardware is never an error. A machine with no sensors or no GPU simply
shows "No sensors found" or "No GPU found".

## Project structure

```
syspulse/
├── Makefile
├── include/        # Public headers
│   ├── cpu_usage.h   # CPU usage monitor (keeps the previous reading)
│   ├── cpuinfo.h     # CPU vendor, model and core count
│   ├── gpu.h         # GPU clocks and load
│   ├── hwmon.h       # Temperature sensors
│   ├── meminfo.h     # RAM and swap
│   ├── sysfs.h       # Small helpers to read /sys files
│   ├── ui.h          # ncurses interface
│   └── uptime.h
└── src/            # Implementations, plus main.c
```

The code follows one simple rule: **collection is separate from display**. Every
module exposes a `get_*` function that fills a struct and returns `0` on
success, or `-1` on error. Only `ui.c` knows about ncurses.

## How CPU usage is computed

`/proc/stat` holds counters that only grow. A single reading says nothing about
the current load, so the monitor keeps the previous reading and uses the
difference:

```
usage = 100 * (Δtotal - Δidle) / Δtotal
```

where `idle` is `idle + iowait` and `total` is the sum of the first eight
fields. The first reading only stores a reference, so the first frame shows 0%.

## Configuration

There is no config file yet. These values are constants in the source:

| Constant | File | Default |
|---|---|---|
| `REFRESH_MS` | `src/main.c` | `1000` (refresh interval, in ms) |
| `TEMP_WARN_C`, `TEMP_CRIT_C` | `src/ui.c` | `70.0`, `85.0` (°C) |

## Roadmap

- [ ] CPU frequency per core
- [ ] Fan speeds
- [ ] Disk usage and I/O
- [ ] Network throughput
- [ ] NVIDIA GPU support through NVML
- [ ] Top processes
- [ ] Command-line options (`getopt`) and CSV logging
- [ ] Unit tests with fake `/proc` and `/sys` trees

## License

MIT. See [LICENSE](LICENSE).
