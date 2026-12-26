# Lightweight Cryptography for IoT: XTEA-CTR on ESP32-S3

Implementation and benchmarking of the **XTEA (eXtended Tiny Encryption Algorithm)** lightweight block cipher in **CTR (Counter) mode** on an **ESP32-S3** microcontroller paired with a **DHT22** temperature and humidity sensor.

## Hardware Setup
- **Microcontroller:** ESP32-S3 Dev Module (240 MHz)
- **Sensor:** DHT22 (Temperature & Humidity)
- **Wiring:** `VCC` -> `3V3`, `GND` -> `GND`, `DATA` -> `GPIO 4`

## ESP32-S3 Benchmark Results (1000 Iterations Avg)

| Payload Size (Bytes) | Avg Execution Time (µs) | Throughput (KB/s) | Est. Energy (µJ) |
| :---: | :---: | :---: | :---: |
| 8 | 3.58 | 2232.77 | 0.946 |
| 16 | 6.86 | 2331.34 | 1.812 |
| 32 | 13.51 | 2368.44 | 3.567 |
| 64 | 26.81 | 2387.53 | 7.077 |
| 128 | 53.40 | 2397.09 | 14.097 |

## ESP32-S3 Memory Footprint (Arduino IDE Compiler Stats)

| Memory Metric | Measured Value | Utilization | Notes |
| :--- | :---: | :---: | :--- |
| **Flash (Program Storage)** | 317,616 bytes (~310.17 KB) | 24% / 1,310,720 bytes | Full sketch (XTEA-CTR + DHT22 + ESP32-S3 core) |
| **Static RAM (Globals)** | 22,000 bytes (~21.48 KB) | 6% / 327,680 bytes | 305,680 bytes remaining; no S-box tables |

## Benchmark Charts & Live Demo
![Execution Time](XETA%20project/xtea_execution_time.png)
![Throughput](XETA%20project/xtea_throughput.png)
![Live Receiver Demo](live%20CMD%20receiver.py.jpg)

## Files Included
- `sketch_dec12b.ino` — ESP32-S3 firmware for test-vector validation, benchmarking, and live encrypted DHT22 transmission.
- `receiver.py` — Python serial receiver for test-vector cross-check and real-time packet decryption.
- `plot_benchmarks.py` — Matplotlib script to generate execution time and throughput charts.
- `xtea_execution_time.png` & `xtea_throughput.png` — Performance visualization charts.
- 'live CMD receiver.py.jpg'_ Live recieving of data
