# AC Dimmer PWM Control Module

An advanced firmware for the **Arduino Nano (ATmega328P)** designed to control the phase-cut dimming of an AC load using an incoming **PWM signal**. This project is built following **SOLID** and **Clean Code** principles to ensure modularity, readability, and ease of testing.

## 🚀 Key Features

*   **Non-Blocking Logic**: Efficiently handles AC phase control using hardware Timer1 and Pin Change Interrupts (PCINT) for PWM reading.
*   **SOLID Refactored**: The codebase is divided into clear service layers (Input Processing, Core Logic, Calibration, and Logging).
*   **Linear Output Scaling**: Maps the input range (0-100%) to a safe hardware output range (e.g., 40-90% brightness), ideal for motors or sensitive lamps.
*   **Hardware Calibration Mode**: Includes a built-in PWM generator. By jumping two pins, you can verify the entire signal chain without external equipment.
*   **Unit Tested**: Includes a native test suite to verify the dimming math on a host computer.

---

## ⚠️ SAFETY WARNING

**DANGER: HIGH VOLTAGE (110V/220V AC)**
This project involves working with mains electricity. 
*   **Risk of lethal electric shock.**
*   Ensure all AC connections are properly insulated.
*   Never touch the hardware while it is connected to the power outlet.
*   Use an isolation transformer or a module with opto-isolation (like the RobotDyn dimmer).

---

## 🔌 Hardware Configuration (Pinout)

| Arduino Pin | Name | Description |
| :--- | :--- | :--- |
| **D2** | **ZC** | Zero-Cross Detection Input (Interrupt INT0). |
| **D4** | **TRIAC** | TRIAC Trigger Output pulse. |
| **D8** | **PWM IN** | External PWM Signal Input (PCINT0). |
| **D6** | **PWM OUT**| Internal PWM Generator (Used for Calibration Loopback). |

---

## ⚙️ Configuration

Primary parameters can be adjusted at the top of `src/main.cpp`:

*   `CALIBRATION_MODE`: Uncomment to enable the internal PWM generator on pin **D6**. Connect **D6 to D8** to simulate an external input.
*   `OUTPUT_MIN_PERCENT`: The minimum brightness level (default: 40%).
*   `OUTPUT_MAX_PERCENT`: The maximum brightness level (default: 90%).

---

## 🛠️ Development and Testing

### Compilation and Upload
Using PlatformIO, run:
```bash
pio run -e nanoatmega328 -t upload
```

### Native Unit Tests
To verify the calculation logic on your development machine:
```bash
pio test -e native
```
*Note: If you see IntelliSense errors in VS Code regarding `unity.h`, run `Ctrl+Shift+P` -> `PlatformIO: Rebuild IntelliSense Index`.*

---

## 📊 Serial Monitoring
Monitor the system at **115200 baud**:
*   **Duty**: Displays the current mapped output percentage.
*   **Target**: (In Calibration Mode) Displays the generated PWM value.
*   **Ticks**: The calculated Timer1 count for phase delay.
*   **ZC Count**: Diagnostic counter for Zero-Cross pulses. High growth indicates healthy AC sync.

---
**Author**: Firmware Developer Agent  
**License**: MIT