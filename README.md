# ESPHome Aurel Somfy RTS transceiver

ESPHome external component for Somfy RTS receive and transmit using the Aurel RTX-MID-3V 433.42 MHz variant on the Nodo-Shop RFLink32 ESP32-C3 board.

## Fixed hardware connections

| ESP32-C3 | RFLink32 / Aurel | Function |
|---|---|---|
| GPIO0 | DATA OUT | RX edge input |
| GPIO1 | ACT / ENABLE | HIGH enables the radio |
| GPIO8 | DATA IN | TX ASK/OOK data |
| GPIO10 | TX/RX | LOW receive, HIGH transmit |

Do not change these soldered GPIO assignments. The radio must be the 433.42 MHz variant for Somfy RTS.

## Configuration

Use `example-esp32-c3-mini.yaml`. The component automatically reads `components/somfy_sniffer/config/rflink.json` when ESPHome loads the component. ESPHome converts this file to a C++ string during code generation, so the JSON is embedded in the firmware image.

No LittleFS, SPIFFS, SD card, or separate file upload is required. Changes to `rflink.json` take effect after the firmware is compiled and installed.

An alternative JSON file can be supplied in YAML with `json_config: !include path/to/your.json`. If omitted, the repository's `config/rflink.json` is used.

Set `radio.transmit_enabled` to `true` only after verifying the configured addresses, rolling codes and keys. The component uses ESPHome's bundled JSON component. It does not depend on the ESP-IDF cJSON header.

## Home Assistant action

The YAML declares a native API user-defined action named `somfy_send_command`. After compiling and installing the firmware, Home Assistant exposes:

```yaml
action: esphome.somfy_rflink_somfy_send_command
data:
  address: 1193046
  command: 2
```

Use the decimal 24-bit Somfy address (1193046 is the example 0x123456) and command value:

| Value | Command |
|---:|---|
| 1 | My / Stop |
| 2 | Up |
| 4 | Down |
| 8 | Prog / pairing |

The action name uses the ESPHome node name, not the friendly name. If the node name changes, the Home Assistant action name changes too.

The internal ESPHome action `somfy_sniffer.send_command` is available for local automations. Before transmitting, the component checks that TX is enabled and the device exists and is enabled. It increments and persists that device's rolling code before transmission. It refuses to wrap at 65535.

## Persistence and diagnostics

The device registry is loaded from NVS. JSON device configuration seeds new entries. Binary and JSON representations are stored in NVS. The source JSON file is a provisioning/import file and is not modified on the ESPHome host.

Set `debug.raw_rf` to true to log raw pulse durations. Received frames and transmit operations log their address, command and rolling code. Treat rolling-code logs as sensitive.

## Protocol limits

- Somfy RTS only: 56-bit frame, checksum, obfuscation and Manchester encoding.
- Telis Uno and Amy 1 are supported only if the specific remote/motor variant uses RTS. io-homecontrol variants are not supported.
- Physical transmission has not been validated with a motor. Test with a spare motor.
- The current implementation sends one RTS frame per action. Advanced filtering, repeat suppression, protocol plugin registration and extended signal analysis remain incomplete.
