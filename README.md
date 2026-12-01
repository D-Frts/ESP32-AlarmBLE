# ESP32-AlarmBLE

**Embedded firmware for a motorcycle alarm system controlled via Bluetooth Low Energy (BLE).**

> **Project Status:** Incomplete — Experimental development discontinued before the planned functionality was fully implemented.

## Overview

ESP32-AlarmBLE is the embedded component of the AlarmBLE project. It was developed to run on an ESP32 microcontroller and provide the hardware interface and control logic for a motorcycle alarm system.

The firmware implements a Bluetooth Low Energy (BLE) GATT server, allowing an external application to communicate with the device, configure alarm settings, and control its operating state.

The system also integrates an ADXL345 accelerometer for motion detection, digital inputs for ignition monitoring, and digital outputs for controlling the siren, indicators, and ignition-blocking interface.

This repository contains the firmware developed during the project. Some planned features were not completed, and the implementation should be considered experimental rather than production-ready.

## Features

### Bluetooth Low Energy Communication

- BLE GATT server implementation.
- Dedicated services for alarm control and device settings.
- Read and write operations for supported characteristics.
- Configurable device name.
- Configurable six-digit pairing PIN.
- BLE security configuration using Secure Connections, MITM protection, and bonding.

### Alarm Control

- Remote alarm activation and deactivation.
- Ignition input monitoring.
- Ignition-blocking output control.
- Configurable motion sensor monitoring.
- Independent siren and indicator activation settings.
- Visual and audible feedback when activating or deactivating the alarm.
- Repeated alarm signaling with periodic silent intervals.

### Motion Detection

- ADXL345 accelerometer integration.
- Three-axis acceleration monitoring.
- Reference position capture when the alarm is activated.
- Movement detection based on configurable tolerance.

### Persistent Storage

The ESP32 Preferences library is used to preserve device configuration across restarts, including:

- Alarm operating state.
- Motion sensor state.
- Siren and indicator settings.
- BLE device name.
- Pairing PIN.
- Accelerometer reference values.
- Ignition-blocking state.

### Real-Time Task Management

The firmware uses FreeRTOS tasks to separate BLE communication, sensor monitoring, input monitoring, and alarm control operations.

## Hardware

### Main Components

| Component | Description |
|---|---|
| ESP32 | Main microcontroller |
| ADXL345 | Three-axis accelerometer |
| Siren | Audible alarm output |
| Indicators | Visual alarm signaling |
| Ignition input | Monitors ignition state |
| Ignition-blocking interface | Digital output for an external blocking circuit |

The project configuration targets the **ESP32 DOIT DevKit V1** board.

### GPIO Configuration

The following GPIO assignments are defined in the firmware:

| GPIO | Function | Direction |
|---|---|---|
| GPIO 23 | Ignition monitoring | Input |
| GPIO 2 | Ignition blocking control | Output |
| GPIO 16 | Indicator 1 | Output |
| GPIO 17 | Indicator 2 | Output |
| GPIO 4 | Siren control | Output |

The ADXL345 communicates with the ESP32 through the I²C interface.

> **Hardware note:** These assignments describe the firmware configuration. Appropriate external driver circuits and electrical protection are required when interfacing with motorcycle electrical systems. The GPIO outputs must not directly drive high-current automotive loads.

## BLE GATT Architecture

The firmware exposes two BLE services.

### Alarm System Service

**Service UUID:**

`c1715fe0-c403-4b5f-aa02-63358a2a8a3d`

| Characteristic | UUID | Properties | Description |
|---|---|---|---|
| Alarm State | `c1715fe1-c403-4b5f-aa02-63358a2a8a3d` | Read / Write | General alarm activation state |
| ADXL345 State | `c1715fe2-c403-4b5f-aa02-63358a2a8a3d` | Read / Write | Motion sensor activation state |
| Blinkers State | `c1715fe3-c403-4b5f-aa02-63358a2a8a3d` | Read / Write | Indicator signaling configuration |
| Siren State | `c1715fe4-c403-4b5f-aa02-63358a2a8a3d` | Read / Write | Siren signaling configuration |

### Settings Service

**Service UUID:**

`c0940420-da0b-4614-b657-b7edbf7c63c7`

| Characteristic | UUID | Properties | Description |
|---|---|---|---|
| Device Name | `c0940421-da0b-4614-b657-b7edbf7c63c7` | Read / Write | BLE device name configuration |
| PassKey | `c0940422-da0b-4614-b657-b7edbf7c63c7` | Read / Write | Six-digit pairing PIN configuration |

The characteristics use read and write operations. BLE notifications and indications are not enabled in the current implementation.

An additional Assault Detector characteristic was considered during development but was not implemented as an active GATT characteristic.

## Alarm Operation

The alarm logic combines ignition monitoring and optional motion detection.

When the alarm is activated:

1. The current accelerometer readings are stored as the reference position.
2. The firmware monitors the ignition input.
3. If motion detection is enabled, subsequent accelerometer readings are compared against the stored reference.
4. An ignition input trigger or detected movement can initiate the alarm sequence.

When triggered, the firmware activates the siren and indicators.

The current alarm signaling logic operates in the following cycle:

- 2 minutes of audible and visual signaling.
- 30 seconds of silence.
- The cycle repeats until the alarm is deactivated.

The siren and indicators can also be independently enabled or disabled through the BLE interface.

## Software Architecture

The firmware is organized around FreeRTOS tasks.

| Task | Responsibility |
|---|---|
| `vServerBLE` | Initializes the BLE server, GATT services, characteristics, and security configuration |
| `vSetupADXL345` | Initializes and configures the accelerometer |
| `vRetrieveLastState` | Retrieves previously stored configuration |
| `vInputsMonitor` | Monitors ignition input and accelerometer readings |
| `vAlarmMonitor` | Coordinates alarm state transitions and trigger conditions |
| `vAlarmBlock` | Controls the ignition-blocking output |
| `vAlarmONOFF` | Generates activation and deactivation feedback |
| `vAlarmTriggered` | Executes the repeated alarm signaling sequence |

A FreeRTOS mutex is used to coordinate access to shared state between tasks and BLE callbacks.

The BLE server is assigned to core 0, while the input and alarm monitoring tasks are pinned to core 1.

## Project Structure

```text
ESP32-AlarmBLE/
│
├── .vscode/
│   ├── extensions.json
│   └── settings.json
│
├── include/
│   └── README
│
├── lib/
│   └── README
│
├── src/
│   └── main.cpp
│
├── platformio.ini
└── README.md
```

### Main Files

- **src/main.cpp:** Contains the firmware implementation, BLE services and callbacks, sensor integration, persistent storage, and alarm control logic.
- **platformio.ini:** Defines the PlatformIO environment, target board, framework, serial monitor speed, and project dependencies.

## Development Environment

The project was configured using:

| Component | Configuration |
|---|---|
| IDE / Build System | PlatformIO |
| Platform | Espressif 32 |
| Board | ESP32 DOIT DevKit V1 |
| Framework | Arduino |
| Language | C++ |
| Serial Monitor | 115200 baud |

### Dependencies

The following libraries are declared in `platformio.ini`:

- ESP32 BLE Arduino (`^1.0.1`)
- Adafruit Unified Sensor (`^1.1.4`)
- Adafruit ADXL345 (`^1.3.1`)

## Building the Project

Clone the repository:

```bash
git clone https://github.com/D-Frts/ESP32-AlarmBLE.git
```

Open the project directory in Visual Studio Code with PlatformIO installed.

Build the firmware using the PlatformIO build command:

```bash
pio run
```

To upload the firmware to a connected ESP32:

```bash
pio run --target upload
```

To access the serial output:

```bash
pio device monitor
```

The configured serial monitor speed is **115200 baud**.

## Project Status and Limitations

This repository documents an experimental embedded system developed as part of the AlarmBLE project.

The firmware contains implementations for BLE communication, accelerometer monitoring, persistent configuration, ignition input monitoring, and alarm output control.

However, development was discontinued before all planned functionality was completed.

Some elements remain incomplete or require further validation, including the planned assault detection feature and aspects of task initialization and BLE characteristic handling.

The repository should therefore be treated as a record of the implemented development work, not as a finished or safety-validated motorcycle security product.

## Related Project

**AlarmBLE** — Companion application developed with .NET MAUI, providing the user interface for monitoring and controlling the embedded alarm system through Bluetooth Low Energy.

[View AlarmBLE Repository](https://github.com/D-Frts/AlarmBle)

## License

No license has been specified for this repository.

## Author

**D-Frts**

GitHub: https://github.com/D-Frts
