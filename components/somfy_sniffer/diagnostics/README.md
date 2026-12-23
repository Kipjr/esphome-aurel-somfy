# Diagnostics and debugging

The original Somfy receiver/decoder is retained as the diagnostic decoder while
the RFLink-style radio, signal and protocol layers are developed.

Planned diagnostic streams:
- Raw edge durations and levels, with bounded capture buffers.
- Pulse timing histograms and rejected-pulse counters.
- Protocol candidate and frame decode results.
- Checksum failures and duplicate/repeat suppression.
- Decoded Somfy RTS address, command and rolling code.

Raw RF output and rolling-code logs are disabled by default in production
configuration. Enable them only during local diagnostics. Rolling codes are
security-relevant and must not be sent to public logs or telemetry.
