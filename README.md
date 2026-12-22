# ESPHome Aurel Somfy RTS receiver

ESPHome external component for receiving Somfy RTS frames with the Aurel RTX-MID-3V transceiver. The component targets the Nodo-Shop RFLink32 board with its fixed, soldered ESP32-C3 connections and uses ESP-IDF.

## Hardware

- Nodo-Shop RFLink32 board
- Aurel RTX-MID-3V, 433.42 MHz variant
- 433.42 MHz antenna

### Fixed RFLink32 connections

Do not change these GPIO assignments. They match the RFLink32 PCB connections documented by Nodo-Shop.

| ESP32-C3 GPIO | RFLink32 signal | Aurel RTX-MID-3V signal | ESPHome behaviour |
|---|---|---|---|
| GPIO0 | DATA OUT | DATA OUT | Input, edge interrupt |
| GPIO1 | ACT | ENABLE | Output HIGH to enable the RF module |
| GPIO8 | DATA IN | DATA IN | Output LOW; transmit path unused |
| GPIO10 | TX/RX | TX/RX | Output LOW for receive mode |

The component drives GPIO1 (ACT/ENABLE) HIGH during setup. It drives GPIO8 (DATA IN) and GPIO10 (TX/RX) LOW. GPIO0 receives the demodulated signal.

The RFLink32 and RTX-MID-3V are designed for the 3.3 V module. Do not apply 5 V to the RTX-MID-3V. The module supply and logic levels are provided by the RFLink32 PCB. Do not add external wiring to the soldered RF module pins.

The installed 433.42 MHz variant matches the commonly used Somfy RTS frequency.

## ESPHome configuration

The ready-to-use ESP32-C3-mini example is `example-esp32-c3-mini.yaml`. It targets ESPHome 2026.12.2 or newer and uses ESP-IDF.

Keep `components/`, `example-esp32-c3-mini.yaml`, and `secrets.yaml` in the same ESPHome configuration directory. Create `secrets.yaml` with unique values:

```yaml
wifi_ssid: "your-wifi-ssid"
wifi_password: "your-wifi-password"
wifi_ap_password: "a-unique-fallback-password"
ota_password: "a-unique-ota-password"
api_encryption_key: "GENERATE_A_32_BYTE_BASE64_KEY"
```

Generate the API encryption key with:

```sh
openssl rand -base64 32
```

Do not commit `secrets.yaml`. Use a unique fallback AP password and OTA password. Home Assistant native API traffic is encrypted with the configured key.

Compile and install:

```sh
esphome config example-esp32-c3-mini.yaml
esphome compile example-esp32-c3-mini.yaml
esphome run example-esp32-c3-mini.yaml
```

## Home Assistant entities

| Entity | Description |
|---|---|
| Somfy Address | 24-bit transmitter address |
| Somfy Control Code | RTS command (1=My/Stop, 2=Up, 4=Down, etc.) |
| Somfy Rolling Code | 16-bit rolling counter |

The receiver uses a GPIO interrupt to timestamp DATA OUT edges. Pulse decoding and frame publication run in the ESPHome main loop. Invalid checksums are discarded.

## Security notes

- The native API uses encryption.
- OTA updates require a password.
- The fallback access point requires a password stored in `secrets.yaml`.
- The component does not transmit RF frames. DATA IN is held LOW and TX/RX is held LOW.
- Rolling codes are security-relevant. Restrict access to Home Assistant and avoid exposing diagnostic entities or device logs to untrusted users.
- GitHub Actions uses read-only repository permissions and immutable action references.

## Implementation notes

- The RF decoder is based on the Somfy RTS receiver implementation originally adapted from [walterbrebels/somfy-rts](https://github.com/walterbrebels/somfy-rts).
- The receiver queue is bounded. Very high interrupt load can cause pulse loss.
- RFLink32 wiring reference: [Nodo-Shop RFLink32 manual](https://www.nodo-shop.nl/nl/attachment/63-assembly-and-use-rflink-esp32-v13-en-nlpdf).
