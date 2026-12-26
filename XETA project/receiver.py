import struct
import serial

SECRET_KEY = (0x00010203, 0x04050607, 0x08090A0B, 0x0C0D0E0F)


def xtea_encrypt_block(v0, v1, key):
  sum_val = 0
  delta = 0x9E3779B9
  mask = 0xFFFFFFFF
  for _ in range(32):
    v0 = (
        v0 + ((((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum_val + key[sum_val & 3]))
    ) & mask
    sum_val = (sum_val + delta) & mask
    v1 = (
        v1
        + ((((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum_val + key[(sum_val >> 11) & 3]))
    ) & mask
  return v0, v1


def xtea_ctr_crypt(data_bytes, key, nonce):
  out = bytearray()
  counter = 0
  for i in range(0, len(data_bytes), 8):
    b0, b1 = xtea_encrypt_block(nonce, counter, key)
    ks = struct.pack(">II", b0, b1)
    chunk = data_bytes[i : i + 8]
    for j in range(len(chunk)):
      out.append(chunk[j] ^ ks[j])
    counter += 1
  return bytes(out)


# 1. Test Vectors Verification
v1 = xtea_encrypt_block(0, 0, (0, 0, 0, 0))
v2 = xtea_encrypt_block(0x41424344, 0x45464748, SECRET_KEY)
print("=== PYTHON TEST-VECTOR CHECK ===")
print(f"Vector 1 -> CT: {v1[0]:08X} {v1[1]:08X}")
print(f"Vector 2 -> CT: {v2[0]:08X} {v2[1]:08X}")
print("================================\n")

# 2. Yahan apna COM port likhein (maslan COM3, COM4, ya COM5)
PORT = "COM6"
ser = serial.Serial(PORT, 115200, timeout=2)
print(f"ESP32 se encrypted sensor data receive ho raha hai ({PORT})...\n")

while True:
  line = ser.readline().decode("utf-8", errors="ignore").strip()
  if line.startswith("DATA|"):
    parts = line.split("|")
    nonce = int(parts[1], 16)
    cipher_bytes = bytes.fromhex(parts[2])
    decrypted = xtea_ctr_crypt(cipher_bytes, SECRET_KEY, nonce).decode(
        "utf-8", errors="ignore"
    )
    print(f"[Encrypted Received] Nonce: {parts[1]} | Hex: {parts[2]}")
    print(f"[Decrypted Sensor]   {decrypted}\n")