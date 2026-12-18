# ESP32-CAM · OV2640 → GC9A01

**31.77 FPS with live LCD output** on a classic dual-core ESP32. This repository documents the experiments from V1 through V44. The final firmware restores the V42 video path and its build settings. The OV2640 supplies native 240 × 240 RGB565 frames. The CPU prepares four rows at a time while SPI DMA sends the previous block.

## Results at a glance

| Test on hardware | FPS | What it measures |
|---|---:|---|
| [V1](results/measurements.csv) | 12.51 | Initial sequential pipeline with QVGA capture |
| [V26 retest](results/v26-retest.csv) | 19.49 | Sequential output at 24 MHz requested XCLK |
| [V27](results/v27-overlap.csv) | 29.90 | Overlapped output at the same requested clock |
| [V40](results/v40-camera.csv) | 32.01 | Camera only, no LCD work |
| [V41](results/v41-overlap.csv) | 19.59 | Camera task and display work on Core 1 |
| **[V42](results/v42-overlap.csv)** | **31.77** | Camera task on Core 0, display work on Core 1 |
| [V43](results/v43-overlap.csv) | 31.10 | Lower clock, 15 long gaps over six windows |
| [V44](results/v44-overlap.csv) | 29.91 | Lower clock, 7 long gaps over four windows |

### What changed

- **2.54× the initial throughput** across the full sequence of clock, geometry and software changes. This comparison combines several variables.
- **53.4% higher throughput** from V26 to V27 with overlapping preparation and transfer. The sensor can capture concurrently even in the sequential output test.
- **62.3% higher throughput** after separating the camera task from LCD work in V42, comparing the first three windows of V41 and V42.

### Why V42 is the reference

The operator reported smooth motion. The six measured windows delivered 5,722 valid frames in 180.114 s with zero application errors. [22 of 5,716 capture intervals](results/v42-gaps.csv) exceeded 50 ms (0.385%). The longest was 93.342 ms. V43 and V44 reduced the observed gap rate at lower throughput. The benchmark measures completed application cycles and camera timestamps. It cannot certify lossless capture or measure optical LCD latency.

[All datasets](results/) · [Camera settings](Camera/camera.cpp) · [Transfer loop](main/stream.hpp) · [Host test](test.cpp)

## Live video pipeline

~~~mermaid
flowchart LR
    A["OV2640<br/>240 × 240 RGB565"] --> B["I2S capture and DMA<br/>Internal SRAM"]
    B --> C["PSRAM<br/>2 × 115,200 bytes"]
    C --> D["Contiguous rows<br/>480 bytes each"]
    D --> E["SRAM buffers<br/>1 or 2 in use"]
    E --> F["40 MHz SPI DMA<br/>GC9A01"]
~~~

V21 copies all 480 bytes per camera row. Earlier QVGA tests copied 480 bytes starting 80 bytes into each 640-byte row. Each display frame carries 115,200 bytes. At 40 MHz the theoretical minimum SPI transmission time is **23.04 ms**.

| Mode in [main.cpp](main/main.cpp) | CSV label | Behavior |
|---|---|---|
| 0 | camera | Acquire, validate, and return the frame buffer. The current firmware skips LCD initialization. |
| 1 | serial | Wait for each transfer to finish before copying the next block. |
| 2 | overlap | Alternate between two buffers so copying and SPI transmission can overlap. |

Both display modes use DMA and allow camera capture to continue during display updates. The firmware allocates two internal buffers in all three modes.

## On-board results

FPS values are averages of the readings printed by the firmware. Each [CSV row](results/measurements.csv) covers about 30 seconds after a 2-second warm-up. Consecutive windows may come from the same boot. V7 timed out before producing a valid sample.

| Run | CPU (MHz) | CLKRC | Capture | Output or change | FPS | Observed warning |
|---|---:|---:|---|---|---:|---|
| V1 | 160 | 3 | QVGA | Serial, 16 rows | 12.51 | — |
| V2 | 160 | 3 | QVGA | Camera only | 12.51 | — |
| V3 | 160 | 3 | QQVGA | Camera only | 12.51 | — |
| V4 | 160 | 2 | QQVGA | Camera only | 16.62 | VSYNC |
| V5 | 160 | 2 | QVGA | Camera only | 16.64 | VSYNC |
| V6 | 160 | 2 | QVGA | Skip LCD initialization | 16.63 | VSYNC |
| V7 | 160 | 1 | QVGA | Camera only | — | VSYNC and timeout |
| V8 | 240 | 1 | QVGA | Camera only | 24.94 | VSYNC |
| V9 | 240 | 1 | QVGA | Serial, 16 rows | 24.94 | VSYNC |
| V10 | 240 | 1 | QVGA | Double buffering, 16 rows | 12.51 | Repeated EOF |
| V11 | 240 | 1 | QVGA | SPI ISR on core 1 | 12.50 | Repeated EOF |
| V12 | 240 | 1 | QVGA | -O2, white flash LED off | 12.51 | Repeated EOF |
| V13 | 240 | 1 | QVGA | Double buffering, 8 rows | 12.44 | Repeated EOF |
| V14 | 240 | 1 | QVGA | Serial, 8 rows | 24.94 | VSYNC |
| V15 | 240 | 1 | QVGA | Double buffering, 4 rows | 12.51 | Repeated EOF |
| V16 | 240 | 1 | QVGA | Double buffering, 4 rows, solid white | 25.01 | No camera warnings observed |
| V17 | 240 | 1 | QVGA | Double buffering, pattern in SRAM | 24.93 | VSYNC |
| V18 | 240 | 1 | QVGA | Double buffering, pattern in PSRAM | 24.94 | VSYNC |
| V19 | 240 | 1 | QVGA | 60 distinct PSRAM blocks, repeated pattern | 25.01 | No camera warnings observed |
| V20 | 240 | 1 | QVGA | Contiguous camera bytes, incorrect geometry | 25.01 | No camera warnings observed |
| V21 | 240 | 1 | 240 × 240 | Live square capture, double buffering, 4 rows | 24.94 | VSYNC |
| V22 | 240 | 1 | 240 × 240 | Live square capture, sequential, 4 rows | 24.94 | VSYNC |
| V23 | 240 | 1 | 240 × 240 | Double buffering, test allocation disabled | 24.94 | VSYNC |
| V24 | 240 | 1 | 240 × 240 | Double buffering, 24 MHz XCLK requested | 29.86 | VSYNC |
| V25 | 240 | 1 | 240 × 240 | Sequential, 24 MHz XCLK requested | 19.87 | VSYNC |
| V26 | 240 | 1 | 240 × 240 | Sequential retest with timestamps | 19.49 | VSYNC |
| V27 | 240 | 1 | 240 × 240 | Overlap with timestamps | 29.90 | VSYNC |
| V28 | 240 | 1 | 240 × 240 | Camera only with timestamps | 29.84 | VSYNC |
| V29 | 240 | 1 | 240 × 240 | Camera only, 20 MHz XCLK requested | 24.93 | VSYNC |
| V30 | 240 | 1 | 240 × 240 | Camera only with gap logging | 25.01 | None observed |
| V31 | 240 | 1 | 240 × 240 | Camera only, gap logging at 24 MHz | 29.81 | VSYNC |
| V32 | 240 | 0 | 240 × 240 | Camera only, 14 MHz XCLK requested | N/A | FB-SIZE, timeout |
| V33 | 240 | 0 | 240 × 240 | Camera only, 12 MHz XCLK requested | 29.96 | VSYNC |
| V34 | 240 | 0 | 240 × 240 | Camera only, 13 MHz XCLK requested | 32.29 | VSYNC |
| V35 | 240 | 0 | 240 × 240 | Camera only, 13.5 MHz XCLK requested | 0.00 | Repeated VSYNC overflows and timeouts |
| V36-A | 240 | 0 | 240 × 240 | Extended 13 MHz capture | 32.29 | VSYNC |

QVGA is 320 × 240 and QQVGA is 160 × 120. The QQVGA runs used a separate frame size check with display output disabled. V21 expects 240 × 240 frames. V1–V12 refer to historical experiments. The [v13 tag](https://github.com/Arhyaj/esp32-cam-gc9a01-benchmark/tree/v13) preserves the eight-row double-buffered configuration.

### Controlled comparison with eight-row blocks

With the CPU at 240 MHz, `CLKRC = 1`, compiler optimization at `-O2`, and the SPI interrupt handler on core 1, reducing the queue depth from two to one restored throughput to 24.94 FPS.

| Run | Windows | Mean wait (ms) | Mean output (ms) | FPS |
|---|---:|---:|---:|---:|
| V13 · Overlapped | 2 | 55.926 | 24.466 | 12.44 |
| V14 · Sequential | 3 | 2.332 | 37.755 | 24.94 |

In V14, display output took 13.29 ms longer and the camera wait fell by 53.59 ms. Each window completed 749 frames. The log showed one `EV-VSYNC-OVF` before the first sample and no visible `EV-EOF-OVF` warnings. The cause of the capture slowdown during overlap remains open. The monitor identified the build as `d94b474-dirty` (ELF prefix `6165fef79`), with local changes relative to V13.

### Reading the measurements

- **fps** counts valid frames completed per second. Display modes wait for the final transfer. Optical refresh rate and end-to-end latency are outside the scope of this measurement.
- **get_ms** measures the average wait inside `esp_camera_fb_get()`. Capture may start before the call.
- **output_ms** measures the average time from receiving a frame buffer to completing output, including copying and waiting for DMA.
- **errors** counts null captures and frames with invalid format, dimensions, or length. A zero count can coexist with dropped driver events.
- **EV-EOF-OVF / EV-VSYNC-OVF** indicate that the driver could not queue a receive or synchronization event. The log groups repeated warnings. PSRAM contention remains a hypothesis.

## Hardware and wiring

The test setup uses an ESP32-D0WD-V3, an OV2640 with XCLK set to 20 MHz through V23 and 24 MHz from V24 through V28, 20 MHz in V29 and V30, 24 MHz in V31, 14 MHz in V32, 12 MHz in V33, 13 MHz in V34 and 13.5 MHz in V35 and 13 MHz in V36-A, 2 MB of PSRAM at 40 MHz, and a 240 × 240 GC9A01 LCD. See the [camera pin map](Camera/camera.h) and [display initialization](Bsp/screen.cpp).

| LCD signal | ESP32 GPIO |
|---|---:|
| MOSI / SDA | 13 |
| SCLK / SCL | 14 |
| CS | 15 |
| DC | 2 |
| RST | 12 |
| BLK | Left disconnected on the tested module |

GPIO 4 controls the onboard white flash LED. The firmware drives it low during display initialization. The tested LCD keeps its backlight on with BLK disconnected. Other modules may require different wiring.

## Build and flash

Use **ESP-IDF 5.5.2** with the **esp32** target. The component manager resolves the versions in [dependencies.lock](dependencies.lock), including esp32-camera 2.1.4. Run these commands in an ESP-IDF terminal with Git available.

~~~powershell
git clone https://github.com/Arhyaj/esp32-cam-gc9a01-benchmark.git
cd esp32-cam-gc9a01-benchmark
idf.py build
~~~

In VS Code, open the project root with the Espressif extension. On a fresh clone, [sdkconfig.defaults](sdkconfig.defaults) enables PSRAM, a 240 MHz CPU clock, `-O2`, camera Core 0, a 24,576-byte DMA limit and a 100 Hz FreeRTOS tick. If you already have an `sdkconfig`, check the settings with `idf.py menuconfig`. The board has 4 MB of flash and the firmware header specifies 2 MB, which triggers a boot warning.

For the USB-to-serial adapter used here, connect GPIO0 to GND and press RST to enter the bootloader. Replace COM5 with your local port.

~~~powershell
idf.py -p COM5 -b 115200 flash
~~~

Remove the GPIO0–GND jumper, start the monitor, and press RST. Press `Ctrl + ]` to exit.

~~~powershell
idf.py -p COM5 monitor
~~~

## Run the crop test on a PC

From the repository root with GCC and PowerShell, run the following.

~~~powershell
g++ -std=c++17 -O2 -Wall -Wextra -I Bsp test.cpp -o test.exe
.\test.exe
~~~

The test compares all 240 rows against an independent reference and checks that each simulated transfer finishes before its buffer is reused. The final four-row configuration passed for native 240 × 240 and center-cropped 320 × 240 input at both queue depths. Physical DMA behavior and capture stability require on-board tests.

## Memory access experiments

### V15 · Double buffering with four-row blocks

Both 30.068-second windows completed 376 frames, with a 55.242 ms wait and 24.723 ms output time (ELF prefix `5843355df`). Repeated `EV-EOF-OVF` warnings persisted with 4, 8, and 16 rows per block (V15, V13, and V12). The two four-row output buffers occupy 3,840 bytes in total. The camera's receive DMA buffer remains at 30,720 bytes across these configurations.

### V16 · Solid white output

The camera continues capturing into PSRAM. SPI sends the same number of bytes, but `memset` fills the DMA buffer with white pixels. Four 30.028-second windows each completed 751 frames with no visible overflow warnings (ELF prefix `d286b1163`).

| Run | Mean wait (ms) | Mean output (ms) | FPS |
|---|---:|---:|---:|
| V15 · Live image | 55.242 | 24.723 | 12.51 |
| V16 · Solid white | 15.510 | 24.466 | 25.01 |

The wait fell by 39.732 ms, roughly one capture period. This test changes memory access, the copy operation, and its timing, so it cannot isolate PSRAM bandwidth. V16 FPS counts capture cycles completed with a white frame sent to the LCD.

### V17 · Repeated pattern in internal SRAM

The firmware confirmed that the 1,920-byte block was in internal DRAM at `0x3ffb5430` (ELF prefix `0ac839536`). It copied the same block 60 times per display frame while the camera continued capturing into PSRAM. Five windows completed 3,743 capture and pattern transfer cycles in 150.140 seconds. The average wait was 15.643 ms and output took 24.462 ms. One `EV-VSYNC-OVF` appeared before the first sample. No EOF warnings appeared in the log.

V15 and V17 both use `memcpy`. They differ in source memory and the number of distinct addresses read per frame.

### V18 · Repeated pattern in PSRAM

The board confirmed that the 1,920-byte pattern was in external RAM at `0x3f84be04` (ELF prefix `38f5d98d4`). Despite the variable name `internalImage`, the allocation uses `MALLOC_CAP_SPIRAM`. The display receives the same four rows 60 times per frame while capture continues.

| Source | Mean FPS | Wait (ms) | Output (ms) |
|---|---:|---:|---:|
| V17 · SRAM | 24.93 | 15.643 | 24.462 |
| V18 · PSRAM | 24.94 | 15.369 | 24.715 |

Each of the three 30.028-second windows completed 749 frames. The log showed one `EV-VSYNC-OVF` before the first sample and no visible `EV-EOF-OVF`. Reusing a small block in PSRAM sustained the frame rate. Cache hits were not measured.
### V19 · Same pattern across 60 distinct PSRAM blocks

The board confirmed a 115,200-byte allocation at 0x3f84be04 (ELF prefix 3bd4a8fc4). Each frame reads 60 consecutive blocks of 1,920 bytes, all initialized with the same pattern. The camera continues to capture QVGA frames independently.

| Run | Source | Distinct bytes read per frame | Mean wait (ms) | Mean output (ms) | FPS |
|---|---|---:|---:|---:|---:|
| V15 | Live center crop | 115,200 | 55.242 | 24.723 | 12.51 |
| V18 | One repeated block | 1,920 | 15.369 | 24.715 | 24.94 |
| V19 | 60 consecutive blocks | 115,200 | 15.2615 | 24.717 | 25.01 |

All four V19 windows completed 751 cycles in 30.028 seconds each. No camera overflows were visible in the supplied log. The 25.01 FPS figure describes capture with synthetic display output. The best correctly cropped live video result remains 24.94 FPS.

Increasing the working set by a factor of 60 did not reproduce V15's slowdown. V15 reads 480 bytes per row at a 640-byte stride from a camera frame buffer, whereas V19 reads consecutive bytes from a separate allocation. V20 tests the latter access pattern on the camera buffer itself.

### V20 · Contiguous reads from the live camera buffer

The ELF prefix was ad57ab815. V20 passes fb->buf as both source arguments to stream240. The MEMORY log still describes the separate 115,200-byte test allocation, which remains allocated but no longer supplies the display pixels.

Each of four 30.028-second windows completed 751 frames at 25.01 FPS. Mean camera wait was 15.273 ms and mean output time was 24.70425 ms. All error counters were zero and the supplied log showed no EOF or VSYNC overflow warnings.

The transfer consumes the first 115,200 bytes of the QVGA frame, equivalent to 180 camera rows. The display interprets them as 240 rows of 240 pixels. This is a throughput control with incorrect geometry. Compared with V15, both the row stride and the starting offset changed. The results do not isolate either factor or establish a cache mechanism.

### V21 · Square sensor output with double buffering

The OV2640 delivered 240 × 240 RGB565 frames (ELF prefix 4a02fb94c). Each of the four 30.028-second windows completed 749 frames. The mean camera wait was 15.373 ms and mean display output took 24.714 ms. The log showed one EV-VSYNC-OVF before the first measurement, no visible EOF overflows and zero invalid frames counted by the application.

Compared with V14, the output stage took 13.041 ms less per frame (34.5%). Capture dimensions, block size and queue depth all changed. V22 isolates queue depth.

The two camera frame buffers now use 230,400 bytes in total, down from 307,200 bytes in QVGA. The separate 115,200-byte test allocation is still present. The MEMORY diagnostic describes that allocation, not either camera buffer.

### V22 · Sequential control for V21

The only firmware change was the number of outstanding SPI transfers allowed by the application. Both runs used a 240 MHz CPU, 40 MHz SPI, CLKRC = 1, and 60 blocks of 1,920 bytes per frame.

| Run | Mean camera wait (ms) | Mean output (ms) | Frames per window | FPS |
|---|---:|---:|---:|---:|
| V22 · Sequential | 3.707 | 36.378 | 749 | 24.94 |
| V21 · Overlapped | 15.373 | 24.714 | 749 | 24.94 |

Each run covered four consecutive windows. Overlap saved 11.664 ms per frame in the output stage (1.472× speedup). Camera wait increased by about 11.666 ms, leaving overall throughput unchanged at the reported precision. Wait time does not measure idle CPU time. Both logs showed one EV-VSYNC-OVF before the first sample, no visible EOF overflows and zero application errors. V22 ELF prefix was f247d4e13.

### V23 · Double buffering without the test allocation

V23 (ELF prefix 6670b7f1d) retains the V21 display path and skips allocation and initialization of the 115,200-byte test pattern. The camera still allocates two 115,200-byte frame buffers. The 112.5 KiB saving refers to the omitted allocation. Free heap was not measured.

All four consecutive 30.028-second windows reported 749 frames, 24.94 FPS, 15.381 ms waiting for capture, 24.706 ms for display output and zero application errors. The log showed one EV-VSYNC-OVF before the first window and no visible EOF overflow warnings. Throughput matched V21 at the reported precision. The 0.008 ms difference in output time is too small to establish a speed improvement.

### V24 · Camera clock experiment

The only firmware change from V23 was the requested XCLK, from 20 to 24 MHz. The boot log confirmed CLKRC = 1 and ELF prefix 0c5c1d743. The physical clock frequency was not measured.

| Run | Requested XCLK | Frames / elapsed time | FPS | Mean wait (ms) | Mean output (ms) |
|---|---:|---:|---:|---:|---:|
| V23 | 20 MHz | 2,996 / 120.112 s | 24.94 | 15.381 | 24.706 |
| V24 | 24 MHz | 3,584 / 120.044 s | 29.86 | 8.771 | 24.718 |

Throughput increased by 19.69% using total frame counts and elapsed times. Four consecutive windows ranged from 29.79 to 29.92 FPS. The log showed one EV-VSYNC-OVF before the first measurement, no visible EOF overflow warnings and zero application errors. These measurements cover completed transfers. They do not establish optical refresh rate or lossless capture.

### V25 · Sequential versus overlapped output

Only the mode changed between these builds. Both requested 24 MHz XCLK and used native 240 × 240 RGB565. FPS uses total frames divided by total elapsed time across four windows.

| Version | Mode | Frames / time | FPS | Mean get (ms) | Mean output (ms) |
|---|---|---:|---:|---:|---:|
| V24 | overlap | 3,584 / 120.044 s | 29.86 | 8.771 | 24.718 |
| V25 | serial | 2,386 / 120.079 s | 19.87 | 14.220 | 36.104 |

Overlapping preparation and SPI transfer increased throughput by 50.3%. Sequential output alone took longer than the 33.49 ms available per frame at V24 throughput. The extra 14.22 ms per acquisition measures time spent inside the capture call. These averages cannot establish how many frames were skipped. Both logs show one EV-VSYNC-OVF before the first result and zero application errors.

### V26 · Incomplete frames during sequential capture

[Diagnostic sample](results/v26-diagnostic.csv) · ELF SHA-256 prefix `4103d1356`. V26 adds capture timestamp intervals to V25. The first boot produced repeated FB-SIZE warnings and capture timeouts. The driver expected 115,200 bytes per RGB565 frame and reported short frames including 103,680 bytes.

Only three frames passed validation in 32.770 s. Both intervals exceeded 50 ms and the longest was 7,406.323 ms. Seven application errors occurred in that window. The get_ms average includes successful calls only. This failed run is excluded from throughput comparisons.

The [sequential retest](results/v26-retest.csv) delivered 2,341 valid frames in 120.109 s (19.49 FPS) with zero application errors. One EV-VSYNC-OVF appeared before the first result. Each window uses its first valid frame as a reference, leaving 2,337 intervals across four windows. Of these, 1,196 (51.18%) exceeded 50 ms. The longest lasted 132.711 ms. These counts describe gaps between delivered frames. They do not measure the number of dropped frames or explain the initial failure.

### V27 · Frame timing with overlapped LCD output

The only firmware change from V26 was switching mode 1 to mode 2. Both used a requested 24 MHz XCLK. Rates use total frames divided by measured seconds. Each window contributes one fewer interval than valid frames.

| Run | Frames / seconds | FPS | Gaps over 50 ms | Longest gap |
|---|---:|---:|---:|---:|
| [V26 serial retest](results/v26-retest.csv) | 2,341 / 120.109 | 19.49 | 1,196 / 2,337 (51.18%) | 132.711 ms |
| [V27 overlap](results/v27-overlap.csv) | 4,486 / 150.055 | 29.90 | 7 / 4,481 (0.16%) | 99.366 ms |

Throughput rose 53.4%. Window three recorded 900 frames with a maximum gap of 33.355 ms. The other four windows each had at least one gap over 50 ms. All five reported zero application errors. One EV-VSYNC-OVF appeared before the first result. The driver throttles overflow messages, so the log cannot establish an exact overflow count or link a warning to a specific gap.

### V28 · Do long gaps persist without LCD output?

Mode 0 skips LCD initialization and pixel transfers. The [four camera-only windows](results/v28-camera.csv) delivered 3,582 frames in 120.044 s (29.84 FPS). Nine of 3,578 intervals exceeded 50 ms (0.25%), compared with seven of 4,481 (0.16%) in V27. Both runs had a longest gap near 99.37 ms. Neither reported application errors. One EV-VSYNC-OVF was visible before the first V28 result.

Long gaps occur even without LCD transfers. These short runs do not establish the cause or show a reliable difference in gap rates. In each V28 window, adding twice the long gap count to the frame count gives 900. This is consistent with gaps spanning three nominal 30 FPS periods. Individual timestamps are needed to check that interpretation.

### V29 · Camera clock control

Only the requested XCLK changed. Both runs used mode 0 and CLKRC 0x01.

| Run | XCLK | Frames / seconds | FPS | Gaps over 50 ms | Longest gap |
|---|---:|---:|---:|---:|---:|
| [V28](results/v28-camera.csv) | 24 MHz | 3,582 / 120.044 | 29.84 | 9 / 3,578 (0.25%) | 99.371 ms |
| [V29](results/v29-camera.csv) | 20 MHz | 3,743 / 150.140 | 24.93 | 6 / 3,738 (0.16%) | 119.289 ms |

Every window still contained a long gap. Both maxima span approximately three nominal frame periods. With only 15 long gaps across two runs, the difference in rates is inconclusive. V29 logged one visible EV-VSYNC-OVF before the first result and zero application errors. Recording each gap and its position within the window would help test whether the pauses recur at a consistent point.

### V30 · Logging individual gaps

After each summary, the firmware prints up to 16 lines in the form GAP,index,end_seconds,duration_ms for intervals strictly over 50 ms. The index starts at 1 per window. The summary counts all qualifying intervals.

The [four reported windows](results/v30-camera.csv) covered 120.112 measured seconds and 3,004 valid frames. None of the 3,000 within-window intervals exceeded 50 ms. The maximum was 40.010 ms, so no GAP lines were expected. This run did not exercise the positive logging path or establish that the pauses observed in V29 had been resolved.

### V30.1 · Repeatability at 20 MHz

The [retest](results/v30-retest.csv) used unchanged V30 firmware. The two submitted blocks contain four and two windows. Together with the initial four, all ten windows reported 751 frames in 30.028 seconds each. Across 300.280 measured seconds, 7,510 frames yielded 7,500 within-window intervals. None exceeded 50 ms, the longest was 40.010 ms and the application counted zero errors. The test excludes warm-up and gaps between windows. The planned three sets of four additional windows are incomplete.

### V31 · Timing of individual gaps at 24 MHz

The [three windows](results/v31-camera.csv) delivered 2,684 frames in 90.033 s with zero application errors. [Eight gaps](results/v31-gaps.csv) exceeded 50 ms across 2,681 intervals (0.30%). All lasted 99.347–99.374 ms, close to three nominal frame periods. Each window had 900 minus twice its gap count in delivered frames. This is consistent with two missed deliveries per gap.

Gap end times reset each window. Within-window spacings were 1.901, 6.869 and 8.770 s in window 1, 1.901 s in window 2 and 8.770 s in window 3. Five spacings cannot establish periodicity. The single visible EV-VSYNC-OVF warning has no timestamp tying it to a specific gap.

### V32 · Incomplete frames at 14 MHz requested XCLK and CLKRC 0

ELF prefix 5cc67e15e. The [diagnostic counts](results/v32-diagnostic.csv) cover the supplied boot excerpt through the first timeout at 5 s. All 137 size warnings reported 111,360 bytes instead of 115,200. The shortfall of 3,840 bytes equals eight RGB565 rows, matching the configured lines per DMA half-buffer. This does not identify the cause. The driver excludes short frames from its delivery queue. No benchmark window completed in the excerpt, so valid FPS are unknown.

### V33 · Control run with CLKRC 0

Reducing requested XCLK from 14 to 12 MHz while keeping CLKRC at 0 yielded [1,798 valid frames in 60.020 s](results/v33-camera.csv). Each window had [one gap over 50 ms](results/v33-gaps.csv), for two in 1,796 intervals (0.11%). One EV-VSYNC-OVF appeared before the first result. Neither window reported application errors. The excerpt contains no firmware hash.

V31 requested 24 MHz with CLKRC 1, giving the same nominal 12 MHz internal clock. Both runs approached 30 FPS. The short V33 run shows capture can work with CLKRC 0 but cannot establish a stable upper limit or explain V32.

### V34 · Capture above 30 FPS

At 13 MHz requested XCLK and CLKRC 0, [five camera-only windows](results/v34-camera.csv) delivered 4,848 valid frames in 150.150 s. All exceeded 32 FPS. Windows 1 and 4 reached 32.50 FPS with no gaps above 50 ms. LCD throughput at this clock remains untested.

The [16 long intervals](results/v34-gaps.csv) represent 0.33% of 4,843 measured intervals. They lasted 91.625–91.649 ms and occurred in four groups of 5, 4, 3 and 4. Within each group, successive gap ends were 400 ms apart to the nearest millisecond, about 13 nominal frame periods. All five windows satisfy frames + 2 × long_intervals = 976. One EV-VSYNC-OVF appeared after the first summary. The log does not establish a cause. No application errors were counted.

### V35 · No valid frames at 13.5 MHz requested XCLK

Only the requested camera clock changed from V34. With CLKRC 0 and the LCD disabled, [three complete windows](results/v35-diagnostic.csv) recorded 24 application errors and zero valid frames in 96.720 measured seconds. The log shows repeated EV-VSYNC-OVF warnings and capture timeouts roughly 4.03 s apart. Warm-up attempts and the unfinished fourth window are excluded from these totals.

The printed zero timings are placeholders because no valid frames were delivered. No intervals could be measured. This run establishes a failure at this setting, not a universal clock limit. V34 reached 32.29 FPS with occasional gaps at 13 MHz.

### V36-A · Extended 13 MHz run

Mode 0 skips LCD SPI initialization. The reported jumper length was about 10 cm. [Selected window metrics](results/v36a-windows.csv) cover 41 windows and 1,231.234 measured seconds, excluding warm-up. The mean reported FPS was 32.29. The first five windows closely match V34 and are not pooled with it.

[All 130 gaps](results/v36a-gaps.csv) lasted 91.625–91.649 ms. 23 windows had no gaps and 18 had at least one. Of 112 consecutive gap pairs within windows, 96 were 400 ms apart, 3 were 800 ms apart and 13 were 5.630–6.031 s apart. The application reported zero errors despite repeated driver overflow warnings. Timing alone cannot identify the cause. A control run with the LCD physically disconnected can test for electrical effects.

### V37 · Camera task on Core 1

Use menuconfig to select Camera configuration → Camera task pinned to core → CORE1 (CONFIG_CAMERA_CORE1=y). The benchmark also runs on Core 1. Camera-only mode, requested 13 MHz XCLK and CLKRC 0 remain unchanged. The repository defaults still select Core 0.

The [selected log lines](results/v37-diagnostic.txt) show a brownout after camera initialization followed by TG1WDT_SYS_RESET. Both boots used ELF prefix 1ddc245cb. The cause of the voltage dip remains unknown. After restart the firmware delivered 2,914 valid frames in 90.090 s (32.35 FPS), with seven gaps over 50 ms across 2,911 intervals. One VSYNC overflow was visible. Repeat after verifying supply stability before comparing core affinity.

#### V37 retest

The [15 new windows](results/v37-camera.csv) contain 14,572 frames in 450.450 s with zero application errors. One EV-VSYNC-OVF was visible. The earlier startup diagnostic is excluded.

| First 15 windows | FPS | Gaps over 50 ms | Windows with gaps |
|---|---:|---:|---|
| [V36-A Core 0](results/v36a-windows.csv) | 32.30 | 44 | 2, 3, 5, 7, 8, 10, 13, 15 |
| [V37 Core 1](results/v37-gaps.csv) | 32.35 | 34 | 2, 3, 5, 7, 8, 10, 13, 15 |

The two runs differ in gap count but share the same affected windows. On Core 1, 22 of 26 within-window gap spacings were 400 ms. A single pair of runs cannot establish a causal effect of task placement.

### V38 · Six-row DMA blocks

For this test select CONFIG_CAMERA_CORE1=y and CONFIG_CAMERA_DMA_BUFFER_SIZE_MAX=24576 in menuconfig. The final defaults select Core 0, so set Core 1 explicitly for this historical test. The boot log matches ELF prefix a79e3a423. Camera-only mode used a requested 13 MHz XCLK and CLKRC 0.

| First eight windows | Effective DMA bytes | Rows per half | Frames / seconds | FPS | Gaps over 50 ms | Maximum (ms) |
|---|---:|---:|---:|---:|---:|---:|
| [V37](results/v37-camera.csv) | 30,720 | 8 | 7,774 / 240.240 | 32.36 | 17 | 91.694 |
| [V38](results/v38-camera.csv) | 23,040 | 6 | 7,774 / 240.240 | 32.36 | 17 | 91.843 |

Comparing [V37 gaps](results/v37-gaps.csv) and [V38 gaps](results/v38-gaps.csv), 16 of 17 end times match to the printed millisecond within the same window. The smaller buffer saved 7,680 bytes without an observed improvement in pacing. Both runs reported zero application errors and one visible EV-VSYNC-OVF in this excerpt. The event queue still holds one pending event because the DMA buffer still has two halves.

### V39 · FreeRTOS tick rate

Use the V38 menuconfig settings with CONFIG_FREERTOS_HZ=1000. The compiled ELF prefix d7cd09862 matches the boot log. Both tests used camera-only capture with 13 MHz requested XCLK on Core 1 and a 24,576-byte DMA limit.

| First two windows (60.060 s) | Valid frames | FPS | Gaps over 50 ms | Application errors |
|---|---:|---:|---:|---:|
| [V38 at 100 Hz](results/v38-camera.csv) | 1,948 | 32.43 | 2 / 1,946 | 0 |
| [V39 at 1,000 Hz](results/v39-camera.csv) | 1,876 | 31.24 | 38 / 1,874 | 0 |

The [V39 gap log](results/v39-gaps.csv) lists only the first 16 events per window. The summaries include all 20 and 18 events. Spacings of 400 ms persisted. One EV-VSYNC-OVF was visible. These short runs favor the 100 Hz setting but cannot establish the cause of the recurring gaps.

### V40 · Camera-only capture at 12.8 MHz

To reproduce, set CONFIG_FREERTOS_HZ=100, CONFIG_CAMERA_CORE1=y and CONFIG_CAMERA_DMA_BUFFER_SIZE_MAX=24576 in menuconfig. Keep mode 0, CLKRC 0 and two frame buffers. The submitted excerpt contains no boot hash.

| First eight windows | Requested XCLK | FPS | Gaps over 50 ms | Longest interval |
|---|---:|---:|---:|---:|
| [V38](results/v38-camera.csv) | 13 MHz | 32.36 | 17 / 7,766 | 91.843 ms |
| [V40](results/v40-camera.csv) | 12.8 MHz | 32.01 | 0 / 7,680 | 31.254 ms |

All ten V40 windows delivered 961 valid frames each, totaling 9,610 in 300.190 measured seconds. No application errors or driver warnings appeared in the excerpt. Each window uses the first frame as its reference. Warm-up and time between windows are excluded. This test does not measure LCD output or establish repeatability across boots.

### V41 · LCD output with the camera task on Core 1

The only source change from V40 was mode 0 to mode 2. Use CONFIG_CAMERA_CORE1=y, CONFIG_CAMERA_DMA_BUFFER_SIZE_MAX=24576 and CONFIG_FREERTOS_HZ=100 in menuconfig. The benchmark task and SPI interrupt also use Core 1. The submitted excerpt has no ELF hash.

[Three windows](results/v41-overlap.csv) delivered 1,765 frames in 90.113 s. Of 1,762 intervals, 960 exceeded 50 ms (54.48%). The maximum was 124.486 ms. The driver reported repeated VSYNC overflows despite zero application errors. The LCD output stage averaged about 29.76 ms, including any preemption during that stage.

Each window counted 320 gaps. The [first 16 per window](results/v41-gaps.csv) ended about 93.75 ms apart, roughly three nominal frame periods. This cadence is consistent with 320 events in 30 seconds. Only the first 48 events across the three windows have individual timings. Testing the camera task on Core 0 with all other settings unchanged would isolate the effect of task placement.

### V42 · Separate camera and display work

Use CONFIG_CAMERA_CORE0=y, CONFIG_CAMERA_DMA_BUFFER_SIZE_MAX=24576 and CONFIG_FREERTOS_HZ=100 in menuconfig with mode 2, CLKRC 0 and 12.8 MHz requested XCLK. The local build configuration matches these settings. The submitted excerpt has no ELF hash.

| First three windows | FPS | Gaps over 50 ms | Longest interval |
|---|---:|---:|---:|
| [V41 Core 1](results/v41-overlap.csv) | 19.59 | 960 / 1,762 | 124.486 ms |
| [V42 Core 0](results/v42-overlap.csv) | 31.79 | 10 / 2,860 | 93.342 ms |

Across all six V42 windows, 5,722 valid frames arrived in 180.114 measured seconds. The application reported zero errors. [All 22 gaps](results/v42-gaps.csv) lasted 93.320–93.342 ms. Each window had 961 minus twice the gap count in delivered frames. Repeated spacings of approximately 7.59, 1.75 and 15.65 seconds suggest a cycle near 25 seconds. Continuous timestamps are needed to verify it across window boundaries.

### V43 · Reducing XCLK with live LCD output

Use the V42 menuconfig settings above. Only the requested XCLK changed. The operator reported smooth motion on V42. The V43 excerpt contains one EV-VSYNC-OVF before the first result and no ELF hash.

| Six windows each | Frames / seconds | FPS | Gaps over 50 ms | Longest gap | Mean output |
|---|---:|---:|---:|---:|---:|
| [V42 at 12.8 MHz](results/v42-overlap.csv) | 5,722 / 180.114 | 31.77 | 22 / 5,716 (0.385%) | 93.342 ms | 24.716 ms |
| [V43 at 12.5 MHz](results/v43-overlap.csv) | 5,604 / 180.174 | 31.10 | 15 / 5,598 (0.268%) | 95.524 ms | 24.720 ms |

Both runs reported zero application errors. [V43 gaps](results/v43-gaps.csv) occurred in every window. The lower clock yielded fewer long intervals in this sample, but the longest was slightly longer. Repeat across boots before attributing the difference to XCLK.

### V44 · Live display at 12 MHz

With the V42 menuconfig settings, [four windows](results/v44-overlap.csv) delivered 3,590 frames in 120.040 s with zero application errors. [Seven gaps](results/v44-gaps.csv) exceeded 50 ms across 3,586 intervals. Each lasted 99.409 ms. One EV-VSYNC-OVF appeared before the first result. The first four V42 windows delivered 3,814 frames in 120.076 s with 15 gaps. The shorter gap count at 12 MHz came with lower throughput.

## Reproduce the V13–V14 comparison

Start with tag `v13` or `v14` to restore the eight-row configuration.

1. Keep eight rows per block in [display_config.hpp](Bsp/display_config.hpp). Hold lighting, scene, clock frequencies, and wiring constant.
2. Select `mode = 2` for V13 or `mode = 1` for V14. Build and flash after each change.
3. Record at least three windows per mode, driver warnings, and any visible image defects.
4. Compare FPS and output time. Measuring dropped events precisely requires additional driver instrumentation.

The next platform comparison will use the same input sequence on Zynq and RK3566 and measure in-memory processing separately from display output.
