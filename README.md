# LD2410 Simple ESPHome Component

A minimal ESPHome custom component for HLK-LD2410S millimeter wave radar sensor. This component provides a simple and efficient way to integrate LD2410S radar sensors with ESPHome.

## Features

- **Minimal Data Frame Parsing**: Parses the 5-byte minimal data frame format (0x6E header)
- **Multiple Sensor Outputs**:
  - Distance measurement (0-800cm)
  - Energy level (0-100)
  - Presence detection (binary)
  - Static target detection (binary)
  - Dynamic target detection (binary)
- **UART Communication**: Simple serial communication interface
- **ESPHome Integration**: Fully compatible with ESPHome 2025+ standards
- **Low Memory Footprint**: Optimized for ESP32/ESP8266 devices
- **Real-time Operation**: Designed for real-time applications, not optimized for low-power scenarios

## Hardware Requirements

- HLK-LD2410S millimeter wave radar module
- ESP32 or ESP8266 development board
- UART connection (TX/RX pins)
- 3.3V power supply

## Power Consumption Note

**Important**: This component is designed for real-time applications and is **not optimized for low-power scenarios**. The implementation focuses on:

- **Continuous UART Communication**: The component actively polls UART data in the main loop
- **Real-time Processing**: Immediate parsing and publishing of sensor data
- **Always-on Operation**: No sleep modes or power-saving features implemented

If you require low-power operation, consider:
1. Using hardware sleep modes at the ESP level
2. Implementing custom power management logic
3. Exploring alternative components specifically designed for low-power applications

## Pin Connections

| LD2410S Pin | ESP32/ESP8266 Pin | Description |
|-------------|-------------------|-------------|
| VCC         | 3.3V              | Power supply |
| GND         | GND               | Ground |
| TX          | RX (GPIO4)        | LD2410 TX → ESP RX |
| RX          | TX (GPIO6)        | LD2410 RX → ESP TX |

**Note**: You can customize the GPIO pins in the configuration.

## Installation

### Method 1: Local Component (Recommended)

1. Clone or download this repository
2. Copy the `esphome/components/ld2410_simple` directory to your ESPHome configuration directory
3. Reference the component in your YAML configuration:

```yaml
external_components:
  - source:
      type: local
      path: ./ld2410_simple
```

### Method 2: Git Repository

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/yourusername/ld2410_simple-esphome.git
      ref: main
```

## Configuration Example

Here's a complete configuration example for the HLK-LD2410S sensor:

```yaml
esphome:
  name: hlk-2410s

substitutions:
  device_name: hlk-2410s

# Compatible with ESP32/ESP8266 (choose one)
esp32:
  board: esp32-c3-devkitm-1
  framework:
    type: arduino
    version: latest

logger:
  baud_rate: 0
  level: DEBUG  # Use for debugging, change to INFO for normal operation

uart:
  id: ld2410_uart
  tx_pin: 6  # ESP TX → LD2410 RX (customize your pin)
  rx_pin: 4  # ESP RX → LD2410 TX (customize your pin)
  baud_rate: 115200
  data_bits: 8
  parity: NONE
  stop_bits: 1

external_components:
  - source:
      type: local
      path: ./ld2410_simple

# Custom component: Core parser for LD2410 minimal data frame (6E header, 5-byte fixed format)
# Configure LD2410 external component
ld2410_simple:
  uart_id: ld2410_uart  # Bind UART component
  distance: ld2410_distance  # Bind distance sensor ID
  energy: ld2410_energy      # Bind energy sensor ID
  presence: ld2410_presence  # Bind presence sensor ID
  static_target: ld2410_static  # Bind static target sensor ID
  dynamic_target: ld2410_dynamic  # Bind dynamic target sensor ID

# Sensor definitions
sensor:
  - platform: "template"
    id: ld2410_distance
    name: "${device_name}_distance"
    unit_of_measurement: "cm"
    accuracy_decimals: 0
    icon: "mdi:ruler"
    state_class: "measurement"

  - platform: "template"
    id: ld2410_energy
    name: "${device_name}_energy"
    accuracy_decimals: 0
    icon: "mdi:signal"
    state_class: "measurement"

# Binary sensor definitions
binary_sensor:
  - platform: "template"
    id: ld2410_presence
    name: "${device_name}_presence"
    device_class: occupancy
    icon: "mdi:motion-sensor"

  - platform: "template"
    id: ld2410_static
    name: "${device_name}_static"
    icon: "mdi:account-outline"

  - platform: "template"
    id: ld2410_dynamic
    name: "${device_name}_dynamic"
    icon: "mdi:run"

# Network configuration
wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password

  ap:
    ssid: "hlk-ld2410s"
    password: !secret wifi_password

web_server:
  port: 80
  version: 3
  include_internal: true

api:
ota:
captive_portal:
```

## Data Frame Format

The component parses the following 5-byte minimal data frame format:

| Byte | Description | Values |
|------|-------------|---------|
| 0    | Frame header | 0x6E |
| 1    | Target status | 0x00: No target<br>0x01: Dynamic target<br>0x02: Static target<br>0x03: Both targets |
| 2-3  | Distance | Little-endian (0-800cm) |
| 4    | Energy | 0-100 |

## Configuration Buttons

The example configuration includes buttons for configuring the LD2410S module:

### Enter Configuration Mode Button
```yaml
button:
  - platform: template
    name: "LD2410S_enter_config"
    id: enter_config
    internal: true  # Hidden, internal use only
    on_press:
      - uart.write: [0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, 0xFF, 0x00, 0x01, 0x00, 0x04, 0x03, 0x02, 0x01]
      - delay: 100ms
```

### Set Reporting Frequency Button (2 seconds)
```yaml
button:
  - platform: template
    name: "LD2410S_report_2_sec"
    on_press:
      - button.press: enter_config
      - uart.write: [0xFD, 0xFC, 0xFB, 0xFA, 0x0A, 00, 0x70, 0x00, 0x08, 0x00, 0x20, 0x00, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01]
      - delay: 100ms
      - uart.write: [0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00, 0xFE, 0x00, 0x04, 0x03, 0x02, 0x01]
```

**Note**: This configuration sets the reporting frequency to 2 seconds. This component is designed for real-time applications and is not optimized for low-power scenarios.

## Debugging

Enable UART debug logging to monitor communication:

```yaml
uart:
  # ... other uart config
  debug:
    direction: BOTH  # Enable bidirectional debug logging
    dummy_receiver: true
    sequence:
      - lambda: UARTDebug::log_hex(direction, bytes, ':');  # Print in hexadecimal format
```

## Home Assistant Integration

Once configured, the sensors will automatically appear in Home Assistant with the following entities:

- `sensor.hlk_2410s_distance` - Distance measurement in cm
- `sensor.hlk_2410s_energy` - Energy level (0-100)
- `binary_sensor.hlk_2410s_presence` - Presence detection
- `binary_sensor.hlk_2410s_static` - Static target detection
- `binary_sensor.hlk_2410s_dynamic` - Dynamic target detection

## Troubleshooting

### No Data Received
1. Check UART pin connections (TX→RX, RX→TX)
2. Verify baud rate is set to 115200
3. Ensure LD2410S is powered with 3.3V
4. Check if the sensor is in the correct mode (should output 5-byte frames)

### Incorrect Data
1. Verify the data frame format matches the 5-byte minimal format
2. Check for electrical noise or interference
3. Ensure proper grounding

### Component Not Loading
1. Verify the component path in `external_components`
2. Check ESPHome version compatibility (requires ESPHome 2025+)
3. Look for compilation errors in the logs

## Component Architecture

This component follows ESPHome's modern component architecture:

- **Python Component** (`__init__.py`): Defines configuration schema and binds sensors
- **C++ Component** (`ld2410_simple.h`): Implements UART communication and data parsing
- **YAML Configuration**: User-facing configuration interface

## License

This project is open source and available under the MIT License.

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## Support

If you encounter any issues or have questions:
1. Check the troubleshooting section above
2. Open an issue on GitHub
3. Provide detailed information about your setup and the problem

## Acknowledgments

- HLK Electronics for the LD2410S millimeter wave radar module
- ESPHome community for the excellent framework
- All contributors and testers