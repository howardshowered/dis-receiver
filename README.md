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

## UML

### Component / dependency diagram

The open-dis dependency is quarantined inside a single library (`dis7_decoder`);
everything else links only the DIS-free `dis_report` interface.

```mermaid
graph TD
    subgraph exe[Executables]
        receiver[dis_receiver<br/>main.cc]
        sender[dis_sender<br/>sender_main.cc]
    end
    subgraph libs[Libraries]
        decoder[dis7_decoder<br/>dis7_decoder.cc · dis7_signal.cc]
        report[dis_report<br/>entity_state_report.cc · signal_report.cc]
    end
    opendis[(OpenDIS::OpenDIS7<br/>vcpkg)]

    receiver --> decoder
    sender --> decoder
    decoder --> report
    decoder -.->|PRIVATE| opendis

    classDef dis fill:#fde,stroke:#c69
    class decoder,opendis dis
```

Pink nodes are the only ones that touch open-dis headers.

### Class diagram

```mermaid
classDiagram
    class EntityStateReport {
        +uint8 protocol_version
        +uint16 site, application, entity
        +uint8 force_id
        +char[12] marking
        +uint8/uint16 kind..extra
        +double location_x/y/z
        +float velocity_x/y/z
        +float psi/theta/phi
        +uint32 timestamp
    }
    class SignalReport {
        +uint8 protocol_version
        +uint16 site, application, entity, radio_id
        +uint16 encoding_scheme, tdl_type
        +uint32 sample_rate
        +uint16 data_length_bits, samples
        +uint32 data_byte_count
        +uint8[64] data
    }
    class Dis7Codec {
        <<dis7_decoder.cc / dis7_signal.cc>>
        +DecodeDis7EntityState(data, len, *report) bool
        +EncodeDis7EntityState(report, *buf, cap) uint
        +DecodeDis7Signal(data, len, *report) bool
        +EncodeDis7Signal(report, *buf, cap) uint
    }
    class Printers {
        <<entity_state_report.cc / signal_report.cc>>
        +TrimMarking(chars, len) string
        +PrintEntityStateReport(report, out)
        +PrintSignalReport(report, out)
    }

    Dis7Codec ..> EntityStateReport : fills / reads
    Dis7Codec ..> SignalReport : fills / reads
    Printers ..> EntityStateReport : reads
    Printers ..> SignalReport : reads
    Dis7Codec ..> DIS_DataStream : uses (open-dis)
```

### Sequence diagram — receive path

```mermaid
sequenceDiagram
    participant Net as UDP socket
    participant Main as main.cc
    participant Codec as Dis7Codec
    participant Out as stdout

    loop until SIGINT
        Net->>Main: recvfrom() datagram
        alt length < kPduHeaderSize
            Main-->>Main: drop (too short)
        else
            Main->>Main: pduType = buffer[2]
            alt pduType == 1 (Entity State)
                Main->>Codec: DecodeDis7EntityState(buffer, len, &report)
                Codec-->>Main: true + EntityStateReport
                Main->>Out: PrintEntityStateReport(report)
            else pduType == 26 (Signal)
                Main->>Codec: DecodeDis7Signal(buffer, len, &report)
                Codec-->>Main: true + SignalReport
                Main->>Out: PrintSignalReport(report)
            else other
                Main-->>Main: ignore
            end
        end
    end
```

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

## Prerequisites

- A C++17 compiler (MSVC, GCC, or Clang)
- CMake ≥ 3.21
- [vcpkg](https://github.com/microsoft/vcpkg) with `VCPKG_ROOT` set in your
  environment

## Building

Dependencies (`open-dis-cpp`, `gtest`) are declared in `vcpkg.json` and built
automatically in vcpkg manifest mode. Configure and build with the preset:

```sh
cmake --preset default     # vcpkg installs deps, then configures
cmake --build --preset default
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

GoogleTest comes from vcpkg and tests are built by default (`BUILD_TESTING=ON`):

```sh
ctest --preset default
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
