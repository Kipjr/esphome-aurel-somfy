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

## ESPHome

Use `example-esp32-c3-mini.yaml` as the starting configuration. It includes the local component and a JSON configuration block.

The JSON object configures:
- Aurel driver and transmit enable.
- Pulse acceptance limits and raw RF diagnostics.
- Somfy RTS protocol enablement.
- Up to 16 devices with unique 24-bit addresses, 16-bit rolling codes and per-device keys.
- Device persistence.

Transmission is disabled by default. Set `radio.transmit_enabled` to `true` only after checking the device address, rolling code and hardware frequency.

## Send commands

Use the custom ESPHome automation action:

```yaml
script:
  - id: somfy_living_room_up
    then:
      - somfy_sniffer.send_command:
          address: 0x123456
          command: 2
```

RTS command values:

| Value | Command |
|---:|---|
| 1 | My / Stop |
| 2 | Up |
| 4 | Down |
| 8 | Prog / pairing |

The action increments the target device rolling code and commits it to NVS before transmitting. It rejects unknown/disabled devices and refuses to wrap a rolling code at 65535. Each device has its own counter.

## Persistence and diagnostics

The device registry is loaded from NVS. JSON device configuration seeds new entries. After changes, the component stores both a binary registry and a JSON representation in NVS. The JSON configuration in YAML remains the provisioning/import source; it is not rewritten on the ESPHome host filesystem.

Enable `debug.raw_rf` in JSON to log captured edge durations. Valid received frames log address, command and rolling code. Treat rolling-code logs as sensitive.

## Current implementation boundaries

- The implemented protocol is Somfy RTS (56-bit frame, checksum, obfuscation and Manchester encoding).
- Telis Uno and Amy 1 are supported only when the exact remote/motor variant uses Somfy RTS. io-homecontrol variants are not RTS and are not supported by this implementation.
- The current transmitter emits one RTS frame per action. It has not yet been verified against a physical motor. Test with a spare motor before relying on it.
- PROG is a transmitted RTS command. Pairing still requires the motor to be placed in its pairing mode; the radio cannot discover an RTS address from a motor.
- The pulse filter currently applies configured minimum and maximum durations. Timing tolerance, repeat suppression, protocol plugin discovery and advanced signal statistics remain future work.

## CI

GitHub Actions validates the example YAML and compiles the ESP32-C3 firmware. CI compilation does not replace over-the-air testing with the physical Aurel board and Somfy motor.
