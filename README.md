# DIS Receiver

A small C++17 application that listens on a UDP port for DIS (Distributed
Interactive Simulation) PDUs and unmarshals **DIS-7 (IEEE 1278.1-2012) Entity
State PDUs (type 1)** and **Signal PDUs (type 26)** using the
[open-dis-cpp](https://github.com/open-dis/open-dis-cpp) library.

## How it works

```
UDP datagram ─► main.cc reads the pduType header byte (@2)
                   │
                   ├─ pduType == 1  ─► DecodeDis7EntityState() ─► EntityStateReport
                   ├─ pduType == 26 ─► DecodeDis7Signal()      ─► SignalReport
                   └─ otherwise     ─► ignore
                                          │
                                          ▼
                                 PrintXxxReport()  (POD ─► stdout)
```

The Entity State path builds a `DIS::EntityStatePdu`, hands the raw bytes to
`DIS::DataStream` in big-endian (network) order, and calls `pdu.unmarshal(stream)`
— the library's own unmarshalling. (DIS-7 ships no `IncomingMessage`/`PduBank`,
so manual `DataStream` unmarshalling is the supported path.)

open-dis-cpp's dis7 tree has **no `SignalPdu` class**, so the Signal path parses
the type-26 PDU field-by-field with `DIS::DataStream` (still using the library's
big-endian primitive marshalling).

Each path copies the extracted fields into a DIS-free POD (`EntityStateReport` /
`SignalReport`). Those structs are the only thing the socket code and tests see,
so `main.cc` / `sender_main.cc` and the report tests include no open-dis headers.

## Files

| File | Purpose |
|------|---------|
| `src/pdu_common.h`           | Shared PDU constants (protocol version, type ids) |
| `src/entity_state_report.*`  | `EntityStateReport` POD + printer (no DIS deps) |
| `src/signal_report.*`        | `SignalReport` POD + printer (no DIS deps) |
| `src/dis7_decoder.cc`        | DIS-7 Entity State un/marshalling (open-dis) |
| `src/dis7_signal.cc`         | DIS-7 Signal PDU un/marshalling (DataStream) |
| `src/main.cc`                | Receiver: UDP socket + dispatch |
| `src/sender_main.cc`         | Test sender: builds & sends sample PDUs |
| `tests/*_test.cc`            | GoogleTest unit tests |
| `.clang-format`              | Google C++ style |

## Building open-dis-cpp first

```sh
git clone https://github.com/open-dis/open-dis-cpp.git
cd open-dis-cpp
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=../opendis-install
cmake --build build --config Release
cmake --install build --config Release
```

This installs headers (`dis7/`, `dis7/utils/`, …) and the `OpenDIS7` library.

## Building this app

```sh
cmake -S . -B build -DOPENDIS_ROOT=/path/to/opendis-install
cmake --build build --config Release
```

On Windows the binaries are `build/Release/dis_receiver.exe` and
`build/Release/dis_sender.exe`.

## Running

```sh
dis_receiver            # listens on UDP 3000
dis_receiver 62040      # custom port
```

Sample output:

```
----- Entity State PDU (DIS v7) -----
  Entity ID      : 1:1:42
  Marking        : "JET-7"
  Force ID       : 1
  Entity Type    : 1.1.225.1.0.0.0
  Location (m)   : x=4379820.00 y=110480.00 z=4842690.00
  Velocity (m/s) : x=12.00 y=0.00 z=0.00
  Orientation    : psi=0.10 theta=0.20 phi=0.30
  Timestamp      : 0
----- Signal PDU (DIS v7) -----
  Radio Ref ID   : 1:1:42
  Radio ID       : 1
  Encoding Scheme: 0x2014
  TDL Type       : 0
  Sample Rate    : 8000 Hz
  Samples        : 8
  Data Length    : 64 bits (8 bytes)
  Data           : 10 20 30 40 50 60 70 80
```

## Test sender

`dis_sender` builds sample DIS-7 PDUs with the same encoders and sends them to
`127.0.0.1` so you can exercise the receiver end-to-end. In one terminal start
the receiver, in another run the sender:

```sh
dis_receiver 3000        # terminal 1
dis_sender 3000          # terminal 2: sends an Entity State + a Signal PDU
dis_sender 3000 es       # only the Entity State PDU
dis_sender 3000 signal   # only the Signal PDU
```

## Tests

GoogleTest is fetched automatically at configure time (`BUILD_TESTING=ON`):

```sh
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `report_test`        — `TrimMarking` + printer formatting (no DIS deps)
- `dis7_decoder_test`  — marshal a DIS-7 ESPDU, decode it, assert fields
- `signal_report_test` — encode/decode a DIS-7 Signal PDU, assert fields & bytes

## Formatting

Code follows the Google C++ Style Guide (`.clang-format`). Reformat with:

```sh
clang-format -i src/*.cc src/*.h tests/*.cc
```

## Note on API names

This targets the mainstream `open-dis/open-dis-cpp` headers (`dis7/EntityStatePdu.h`,
`dis7/utils/DataStream.h`, …). The getter names used here (`getEntityID`,
`getEntityLocation`, `getEntityOrientation` → `EulerAngles`,
`getMarking().getCharacters()`, etc.) match that tree. A divergent fork may need
include-path or getter-name tweaks, isolated to `dis7_decoder.cc`.

That tree has no `SignalPdu` class, which is why the Signal PDU (type 26) is
parsed by hand in `dis7_signal.cc` against the IEEE 1278.1 wire layout. If your
fork *does* provide `dis7/SignalPdu.h`, that file is where you'd switch to it.
