import matplotlib.pyplot as plt

# Aapke ESP32-S3 Serial Monitor ke exact numbers
payload_sizes = [8, 16, 32, 64, 128]
exec_time_us = [3.58, 6.86, 13.51, 26.81, 53.40]
throughput_kbps = [2232.77, 2331.34, 2368.44, 2387.53, 2397.09]

# Chart 1: Payload Size vs Execution Time
plt.figure(figsize=(7, 4.5))
bars = plt.bar([str(s) for s in payload_sizes], exec_time_us, color="#2563EB")
plt.title("XTEA-CTR Execution Time on ESP32-S3 vs. Payload Size")
plt.xlabel("Sensor Payload Size (Bytes)")
plt.ylabel("Average Execution Time (µs)")
plt.grid(axis="y", linestyle="--", alpha=0.5)
for bar in bars:
  yval = bar.get_height()
  plt.text(
      bar.get_x() + bar.get_width() / 2,
      yval + 0.8,
      f"{yval:.2f}",
      ha="center",
      fontsize=9,
  )
plt.tight_layout()
plt.savefig("xtea_execution_time.png", dpi=300)

# Chart 2: Payload Size vs Throughput
plt.figure(figsize=(7, 4.5))
plt.plot(
    payload_sizes,
    throughput_kbps,
    marker="o",
    linewidth=2.5,
    color="#059669",
)
plt.title("XTEA-CTR Encryption Throughput on ESP32-S3")
plt.xlabel("Sensor Payload Size (Bytes)")
plt.ylabel("Throughput (KB/s)")
plt.xticks(payload_sizes)
plt.grid(True, linestyle="--", alpha=0.5)
plt.tight_layout()
plt.savefig("xtea_throughput.png", dpi=300)

print("saved!!!")