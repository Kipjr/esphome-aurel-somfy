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

## Device configuration

Devices are declared as an array under `somfy_sniffer.devices`. Every device has its own address, key, rolling code, motor type, frame length and travel calibration.

```yaml
somfy_sniffer:
  id: somfy_rts
  devices:
    - name: "Living room Blinds"
      address: 1193046
      rolling_code: 0
      key: 17
      enabled: true
      type: roller
      bit_length: 56
      up_time_ms: 18000
      down_time_ms: 18000
      tilt_time_ms: 7000
      linked_remotes: [1193047]
```

Supported motor types: `roller`, `venetian`, `awning`, `curtain`, and `garage`. The current position model is time-based. It does not read actual motor position from RTS.

| Setting | Meaning |
|---|---|
| `bit_length` | 56-bit standard RTS or 80-bit RTS extension frame |
| `up_time_ms` | Full travel time from closed to open |
| `down_time_ms` | Full travel time from open to closed |
| `tilt_time_ms` | Reserved tilt calibration for supported blind motors |
| `linked_remotes` | Physical remote addresses that control this device |

The registry supports up to 16 devices, 16 groups, 16 members per group and 7 linked remote addresses per device. NVS stores the device registry, group definitions, rolling codes and saved position configuration. The storage format migrates the previous version-1 device record.

## Home Assistant covers

Add a native cover for each configured device:

```yaml
cover:
  - platform: somfy_sniffer
    somfy_id: somfy_rts
    address: 1193046
    name: "Living room Blinds"
```

The cover supports open, close, stop and target position. Target position is estimated from the configured travel times. The component sends UP or DOWN and sends a stop/favourite command when the estimated target is reached.

For a standard 56-bit motor, stop uses the RTS MY command. For an 80-bit motor, the extended STOP command is used.

## Actions

### Send an RTS command

```yaml
action: esphome.somfy_rflink_somfy_send_command
data:
  address: 1193046
  command: 2
```

### Set a target position

Position is a float from 0.0 (closed) to 1.0 (open).

```yaml
action: esphome.somfy_rflink_somfy_set_position
data:
  address: 1193046
  position: 0.45
```

### Command values

| Value | Command |
|---:|---|
| 1 | My |
| 2 | Up |
| 3 | My + Up |
| 4 | Down |
| 5 | My + Down |
| 6 | Up + Down |
| 7 | My + Up + Down |
| 8 | Prog |
| 9 | Sun flag |
| 10 | Flag |
| 11 | Step down (80-bit only) |
| 12 | Toggle (80-bit only) |
| 139 | Step up (80-bit only) |
| 193 | Favourite (80-bit only) |
| 241 | Stop (80-bit only) |

The internal ESPHome group action is `somfy_sniffer.send_group_command`. A group definition contains its own address, rolling code and member addresses. The component sends one RTS frame using the group address and group rolling code. Configure the address that is paired with all member motors. Member addresses are used to keep their estimated positions in sync with group commands.

## Rolling-code safety

Before every transmission, the component increments and commits the device rolling code to NVS. Transmission is aborted if persistence fails. A rolling code at 65535 is not wrapped. Device JSON is provisioning input; NVS remains authoritative for the rolling code after initial import.

Do not set `transmit_enabled: true` until device addresses, keys and rolling codes are verified. Back up the registry before changing firmware or clearing NVS.

## Protocol scope and limitations

- Somfy RTS 56-bit frames: checksum, obfuscation and Manchester encoding.
- Somfy RTS 80-bit extension encoding for step, toggle, favourite and stop commands. Extension command values follow the reference implementation (StepUp 0x8B, Favorite 0xC1, Stop 0xF1).
- 80-bit transmission must be enabled per motor using `bit_length: 80`; many motors use only 56-bit RTS. 80-bit receive/decode is not implemented.
- Position is an estimate based on configured full-travel times. RTS has no motor-position feedback.
- Linked remote addresses are accepted in configuration and associated with the configured blind for received command state updates. Per-remote rolling-code persistence and a pairing workflow are not implemented yet.
- Group commands are expanded to individual device transmissions. RF collisions and receiver range still apply.
- Tilt calibration fields are stored, but motor-specific tilt movement and tilt cover entities are not implemented yet.
- Telis Uno and Amy 1 are supported only when the specific remote/motor variant uses RTS. io-homecontrol variants are not supported.
- Physical transmission has not been validated with a motor. Test with a spare motor first.

## ESPHome configuration

See `example-esp32-c3-mini.yaml`. The example uses the fixed RFLink32 GPIO mapping. TX is disabled by default.
