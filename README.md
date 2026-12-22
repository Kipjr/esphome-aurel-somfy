# ESPHome Aurel Somfy RTS receiver

ESPHome external component for receiving Somfy RTS frames with the Aurel RTX-MID-3V transceiver. The component is designed for ESP32-C3 and ESP-IDF.

## Hardware

- ESP32-C3-MINI module / development board
- Aurel RTX-MID-3V transceiver
- 433.42 MHz antenna suitable for the Somfy RTS frequency

### Wiring

| ESP32-C3 GPIO | Aurel / board signal | Direction |
|---|---|---|
| GPIO0 | DATA OUT | Input, interrupt driven |
| GPIO1 | ACT | Status LED output (as configured in the example) |
| GPIO8 | DATA IN | Output, held LOW |
| GPIO10 | TX/RX | Output, held LOW for receive mode |
| 3V3 | ENABLE | Must be held HIGH |
| 3V3 | VCC | RTX-MID-3V supply |
| GND | GND | Common ground |

The RTX-MID-3V accepts 2.1–3.6 V supply. Its DATA OUT logic level follows VCC and is suitable for a 3.3 V ESP32-C3 input when powered from 3.3 V. Add a 100 nF decoupling capacitor close to the transceiver supply pins.

The module's ENABLE pin is not one of the four ESP32 GPIO signals listed above. Connect ENABLE to 3V3 for continuous operation. TX/RX LOW selects receiver mode. DATA IN is held LOW to prevent transmission. GPIO1 is used as the ESPHome status LED; remove the `status_led:` section if ACT is not connected to an LED or is connected to a different circuit.

The RTX-MID-3V is a 433.92 MHz variant by default. Somfy RTS commonly uses 433.42 MHz. Confirm that your transceiver is the 433.42 MHz variant; the manufacturer lists frequency variants as order-specific. A 433.92 MHz module may not receive Somfy RTS reliably.

## ESPHome

This repository targets ESPHome 2026.12.2 or newer. The example uses ESP-IDF, which is the ESP32-C3 default framework in current ESPHome releases.

Clone this repository and place `somfy-sniffer.yaml` and the `components/` directory in the same ESPHome configuration directory. Create `secrets.yaml` with:

```yaml
wifi_ssid: "your-wifi-ssid"
wifi_password: "your-wifi-password"
```

Compile and install:

```shell
esphome compile somfy-sniffer.yaml
esphome run somfy-sniffer.yaml
```

## Home Assistant entities

| Entity | Description |
|---|---|
| Somfy Address | 24-bit transmitter address |
| Somfy Control Code | RTS command (1=My/Stop, 2=Up, 4=Down, etc.) |
| Somfy Rolling Code | 16-bit rolling counter |

The receiver uses a GPIO interrupt to timestamp DATA OUT edges. Pulse decoding and frame publication run in the ESPHome main loop. Invalid checksums are discarded.

## Notes

- The RF decoder is based on the Somfy RTS receiver implementation originally adapted from [walterbrebels/somfy-rts](https://github.com/walterbrebels/somfy-rts).
- The component is receive-only. GPIO8 and GPIO10 are held LOW.
- The receiver queue is bounded. Very high interrupt load can cause pulse loss.
