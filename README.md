# ESPHome Aurel Somfy RTS transceiver

ESPHome external component for Somfy RTS receive and transmit using the Aurel RTX-MID-3V 433.42 MHz variant on the Nodo-Shop RFLink32 ESP32-C3 board.

## Fixed hardware connections

Do not change the soldered GPIO assignments.

| ESP32-C3 | RFLink32 | Aurel RTX-MID-3V | Function |
|---|---|---|---|
| GPIO0 | DATA OUT | DATA OUT | RX edge input |
| GPIO1 | ACT | ENABLE | HIGH enables the radio |
| GPIO8 | DATA IN | DATA IN | TX OOK data; LOW is carrier-off |
| GPIO10 | TX/RX | TX/RX | LOW receive, HIGH transmit |

The Aurel module requires ENABLE HIGH and TX/RX LOW for reception. For transmission, TX/RX is HIGH and DATA IN controls the ASK carrier. The module needs approximately 500 us to change mode. The Aurel 433.42 MHz variant is required for Somfy RTS.

## ESPHome configuration

Use `example-esp32-c3-mini.yaml`. The JSON device/radio settings are kept in `components/somfy_sniffer/config/rflink.json` and included by the YAML file. Add each Somfy RTS device with its unique 24-bit address, current 16-bit rolling code and remote key. Transmission is disabled by default; enable `radio.transmit_enabled` only after verifying the configuration.

## Home Assistant action

The example exposes `somfy_send_command` through the ESPHome native API. The action appears in Home Assistant as an ESPHome action. Pass:
- `address`: 24-bit decimal address, for example 1193046 (0x123456).
- `command`: RTS command value.

| Value | Command |
|---:|---|
| 1 | My / Stop |
| 2 | Up |
| 4 | Down |
| 8 | Prog / pairing |

The internal ESPHome action is also available as `somfy_sniffer.send_command` for local automations. The component increments the device rolling code and commits it to NVS before transmitting. It rejects unknown/disabled devices and refuses to wrap a rolling code at 65535.

## Persistence and diagnostics

The device registry is loaded from NVS. JSON device configuration seeds new entries. After changes, the component stores both a binary registry and a JSON representation in NVS. The JSON file remains the provisioning/import source and is not rewritten on the ESPHome host filesystem.

Enable `debug.raw_rf` in JSON to log captured edge durations. Valid received frames log address, command and rolling code. Treat rolling-code logs as sensitive.

## Current implementation boundaries

- Implemented protocol: Somfy RTS (56-bit frame, checksum, obfuscation and Manchester encoding).
- Telis Uno and Amy 1 work only when the exact remote/motor variant uses Somfy RTS. io-homecontrol variants are not supported.
- The transmitter currently emits one RTS frame per action. It has not been verified against a physical motor. Test with a spare motor first.
- PROG is a transmitted RTS command. Pairing requires the motor to be placed in pairing mode; RTS cannot discover a motor address.
- Filtering currently applies configured minimum and maximum pulse durations. Timing tolerance, repeat suppression, protocol plugin discovery and advanced signal statistics remain future work.

## CI

GitHub Actions validates the example YAML and compiles the ESP32-C3 firmware. CI compilation does not replace over-the-air testing with the physical Aurel board and Somfy motor.
