# ESP32 Head Tracker (MPU6500 – SPI Version)

This project implements a **2‑axis head tracking system** using an **ESP32** and an **MPU6500 IMU** communicating over **SPI**.  
The system controls two servos (Yaw and Pitch) and includes filtering and smoothing logic for natural motion.

> ✅ Stable  
> ✅ Direct SPI driver (no external IMU libraries)  
> ✅ Pitch via Accelerometer  
> ✅ Yaw via Gyroscope integration  
> ✅ Low‑pass filtering + deadzone smoothing  

---

## Video:
[![VIDEO](https://i.ytimg.com/vi/QjObK8HCJo0/oar2.jpg?sqp=-oaymwEoCJUDENAFSFqQAgHyq4qpAxcIARUAAIhC2AEB4gEKCBgQAhgGOAFAAQ==&rs=AOn4CLDqGkiACGYDl59ZboJMo2yKgyhpHw&usqp=CCk)](https://www.youtube.com/shorts/QjObK8HCJo0)


---


# 📌 Hardware Configuration

## ✅ Communication Protocol

The MPU module operates in **SPI mode**.

Chip detected at boot:

```
WHO_AM_I = 0x70 → MPU6500
```

---

## 🔌 SPI Pinout (ESP32 Dev Module)

| MPU6500 Pin | ESP32 GPIO | Function |
|-------------|------------|----------|
| **VCC**     | 3.3V       | Power |
| **GND**     | GND        | Ground |
| **SCLK**    | GPIO 18    | SPI Clock |
| **SDI (MOSI)** | GPIO 23 | SPI MOSI |
| **SDO (MISO)** | GPIO 19 | SPI MISO |
| **NCS / CS** | GPIO 5    | Chip Select |

> ⚠️ NCS must connect to GPIO 5 (NOT directly to 3.3V).

---

## 🎮 Servo Connections

| Servo | ESP32 GPIO | Axis |
|--------|------------|------|
| Left / Right | GPIO 2 | **Yaw (Gyroscope based)** |
| Up / Down | GPIO 4 | **Pitch (Accelerometer based)** |

---

# ⚡ Power Recommendations

Servos must **NOT** be powered from the ESP32.

✅ Use external 5V supply  
✅ Minimum 2A recommended  
✅ All GNDs must be connected together  

Incorrect power wiring can cause:

- Brownouts
- Random resets
- Servo jitter

---

# 🧠 Motion Processing Logic

## 🎯 Axis Strategy

This version uses a hybrid approach:

| Axis | Sensor Used | Why |
|------|-------------|-----|
| Pitch (Up/Down) | Accelerometer | Stable absolute reference (gravity) |
| Yaw (Left/Right) | Gyroscope Z | Natural rotational movement |

### Why this works

- Accelerometer provides stable vertical reference.
- Gyroscope provides smooth rotational motion.
- Together they simulate natural VR head movement.

---

# 🔄 Yaw via Gyroscope (Rotation Based)

Yaw is calculated using:

```
yawAngle += gyroZ * dt
```

Where:

- `gyroZ` = angular velocity (°/s)
- `dt` = time delta in seconds

### Drift Handling

Because no magnetometer is present:

- Yaw may drift slowly over time.
- A small decay factor reduces long-term accumulation:

```
yawAngle *= 0.999;
```

This provides basic drift limiting.

---

# 🎛 Signal Filtering

## 1️⃣ Low‑Pass Filter (Pitch Stabilization)

```cpp
filteredPitch = filteredPitch + alpha * (pitch - filteredPitch);
```

Recommended alpha values:

| Alpha | Behavior |
|-------|----------|
| 0.05  | Very smooth |
| 0.1   | Balanced ✅ |
| 0.2   | Faster response |

---

## 2️⃣ Deadzone (Anti‑Jitter)

```cpp
if (abs(newValue - currentValue) > 1)
```

Prevents micro oscillations from moving servos.

---

## 3️⃣ Sensitivity Control

Yaw and Pitch are independently adjustable:

```cpp
float sensitivityYaw = 1.5;
float sensitivityFB  = 1.0;
```

### Recommended tuning

| Value | Effect |
|-------|--------|
| 1.5 | Sensitive |
| 1.0 | Natural ✅ |
| 0.7 | Smooth |
| 0.5 | Very soft |

---

# 🚀 Boot Sequence

On startup:

1. SPI initializes
2. MPU6500 wakes from sleep
3. WHO_AM_I is verified
4. System prints:

```
Inicializando MPU6500 (SPI directo)
WHO_AM_I = 0x70
MPU listo ✅
```

---

# 🧪 Example Serial Output

```
Pitch: -18.42 | Yaw: 12.53 | ServoLR: 108 | ServoFB: 72
```

---

# ✅ Current Capabilities

- Direct register-level SPI driver
- Stable pitch tracking
- Natural yaw rotation behavior
- Adjustable sensitivity
- Drift-limited yaw
- Smooth servo response
- No external IMU dependencies

---

# ⚠️ Limitations

Because this version does not use a magnetometer:

- Yaw is relative (not absolute)
- Long-term drift may occur
- Suitable for short/medium sessions

For absolute orientation tracking, consider:

- ICM‑20948 (recommended 9‑DOF replacement)
- BNO055 (integrated fusion sensor)

---

# 📈 Future Improvements (Optional)

- Complementary filter (gyro + accel fusion for pitch)
- Kalman filtering
- Button-based yaw reset
- Auto-centering when stationary
- Servo velocity ramp limiting
- Bluetooth telemetry output

---

# 📦 Requirements

- ESP32 Dev Module
- MPU6500 (SPI version)
- 2x Servos
- External 5V supply
- Arduino IDE (ESP32 core installed)

---

# 👨‍💻 Technical Summary

This project evolved from:

I2C + library-based implementation  
→ to  
Direct SPI driver  
→ to  
Hybrid accelerometer + gyroscope control  

The result is:

- More stable
- More predictable
- More natural head‑tracking behavior

---

# 📄 License

Open-source.  
Free for educational and personal use.

---

**Status: ✅ Fully operational – Gyro Yaw + Accel Pitch version**
