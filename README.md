# mavlink_hub_presence_monitor

A plugin for [mavlink_hub](https://github.com/bayukael/mavlink_hub) that listens to a single Mavlink endpoint and reports the incoming MAVLink message frequency per sender `SYS_ID`.

The agent is loaded by `mavlink_hub` as a runtime plugin (`.so`). It exposes a single `PresenceMonitorAgent` that:

- connects to one named Mavlink endpoint (obtained through the manager's resource requester at start time),
- registers a listener on that endpoint and accounts **every** incoming MAVLink message, grouped by the sender's `SYS_ID` (read from the decoded message, `packet.msg.sysid`), and
- reports the incoming message frequency (Hz) per distinct `SYS_ID`, plus a total, via the SDK `Agent report()`.

There is **no message-type filtering**: HEARTBEATs, SYS_STATUS, or any other message are all counted, so no traffic is silently ignored.

## Overview / purpose

We want to confirm that the `byte_transport` implementations (e.g. `serial_byte_transport`, `udp_byte_transport`) can communicate with a real autopilot (e.g. a Pixhawk). To do that we run `mavlink_hub` with a transport loaded, add an endpoint that connects to the real device, and listen for the MAVLink messages that endpoint receives. Previously there was no `mavlink_hub` Agent that could listen to arbitrary MAVLink messages (`mavlink_hub_gz_agent` only handles `HIL_ACTUATOR_CONTROLS` and ignores everything else). `mavlink_hub_presence_monitor` fills that gap with a general-purpose "listener" agent.

Grouping by `SYS_ID` matters because on a future UDP endpoint shared with QGroundControl (QGC), the same port may receive traffic from both the autopilot **and** QGC. Reporting per-`SYS_ID` distinguishes which sender produced the traffic.

## Data flow

```
MAVLink endpoint (listener thread)
        │ every decoded incoming message  (packet.msg)
        ▼
PresenceMonitorAgent listener callback ──► PresenceMonitorReport::note(packet.msg.sysid)
        │                                  (creates a counter per distinct SYS_ID + one total)
        ▼
Agent::report() ──► PresenceMonitorReport::build()  (single-line per-SYS_ID frequency report)
```

- `PresenceMonitorAgent::doStart()` requests the Mavlink endpoint by name (`IManagerResourceRequester::requestMavlinkEndpoint`), then registers an incoming-message listener (`IMavlinkEndpointUser::createListener`). The returned `MavlinkEndpointToken` is kept alive for the agent's lifetime and released in `doStop()`.
- The endpoint invokes the listener callback on its own thread, so no separate receive thread is needed. Because `PresenceMonitorReport` is thread-safe, the callback (`note`) and a report request (`build`) can run on different threads safely.
- `PresenceMonitorReport` reuses the same `FrequencyCounter` sliding-window rate measurement used by `mavlink_hub_gz_agent` (thread-safe, injectable clock); the only delta over a single counter is a mutex-guarded map of counters keyed by `sysid`.

All plugin types (`PresenceMonitorAgent`, `PresenceMonitorConfig`, `PresenceMonitorAgentDefinition`, `PresenceMonitorReport`, `FrequencyCounter`) live in the `pendarlab::app::mavlink_hub::plugin` namespace, reflecting that this repository is an application-side mavlink_hub plugin rather than part of the SDK.

## Report

`PresenceMonitorAgent` overrides the SDK `Agent`'s `report()` with a single-line frequency report. It is built by `PresenceMonitorReport` from the total incoming rate and one rate per distinct `SYS_ID` that has produced traffic.

Format: a single line of `|key:value|` segments separated by `|`. Rates are **Hz with one decimal place** (a stream with no measurable traffic reads `0.0`).

```
|all:<total_hz>|<sysid>:<freq_hz>|...
```

- `all` is the incoming-message frequency over all messages, regardless of `SYS_ID`.
- Each `<sysid>:<freq_hz>` entry is the incoming frequency attributed to that sender. `SYS_ID`s are listed in ascending order.
- Only `SYS_ID`s that have produced at least one message appear. A `SYS_ID` seen once reads `0.0` (a single timestamp has no span to measure).

For example, the following means a total of 30.5 Hz, with 23.5 Hz from SYS_ID 1 and 6.5 Hz from SYS_ID 122:

```
|all:30.5|1:23.5|122:6.5|
```

Each rate is measured over a sliding window of the five most recent events, so the report always reflects recent activity. Reading the report does not reset the window.

## Communication

The agent communicates with the autopilot exclusively through `pendarlab::sdk::mavlink_hub::IMavlinkEndpointUser`, which provides `createListener()` (and `writeMessage()`, unused here). `pendarlab::sdk::mavlink_hub::Agent` is designed so that the agent can obtain an `IMavlinkEndpointUser` by making a request through `IManagerResourceRequester`, which is provided by the `mavlink_hub` app when it calls `PresenceMonitorAgentDefinition::create()`.

## Building and installing

### Prerequisites

- CMake (>= 3.13) and a C++17 compiler.
- The `mavlink_hub_sdk` and its transitive dependencies installed and discoverable by CMake. **The SDK does not automatically deal with its own dependencies**, so you must set `CMAKE_PREFIX_PATH` so `find_package` can locate the SDK's transitive dependencies (e.g. `mavlink_endpoint`, `byte_transport`). See "Configure and build" below.
- GoogleTest (`find_package(GTest CONFIG REQUIRED)`); on Debian/Ubuntu install `libgtest-dev`.

### Configure and build

From the project root (the directory containing this `README.md`):

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="<prefix(es) of the SDK and its dependencies>"
cmake --build build
```

Set `<prefix(es)>` to the install prefix (or prefixes, semicolon-separated) of `mavlink_hub_sdk` and all its transitive dependencies. The SDK's CMake config pulls in its transitive dependencies but cannot resolve them on its own. A convenient way to produce a single such prefix is to build the `deps` bundle of `mavlink_hub_package_set` and point `CMAKE_PREFIX_PATH` at its install prefix.

The build produces a shared library in your build directory:

```
libmavlink_hub_presence_monitor.so
```

### Running the tests

The build compiles four GoogleTest executables:

```bash
ctest --test-dir build
# or run each directly:
./build/PresenceMonitorReportTest
./build/PresenceMonitorAgentDefinitionParseConfigTest
./build/PresenceMonitorAgentReportTest
./build/PresenceMonitorAgentListenerTest
```

`PresenceMonitorReportTest` verifies the per-`SYS_ID` accounting, the report format, and thread-safety using the injectable clock (deterministic frequencies, plus concurrent `note`/`build`). `PresenceMonitorAgentListenerTest` drives a mocked endpoint user with real incoming packets and verifies the agent starts, wires a listener, and counts every message by its sender `SYS_ID`.

### Making the plugin available to mavlink_hub

`mavlink_hub` loads agent plugins at runtime using `dlopen`, then looks up the exported factory symbol by name. This plugin exports:

```c
extern "C" const PresenceMonitorAgentDefinition* getPresenceMonitorAgentDefinition();
```

To make `mavlink_hub` able to load the `PresenceMonitorAgent`, provide `mavlink_hub` with:

1. The path to the built shared library — the `libmavlink_hub_presence_monitor.so` produced by the build (or a copy placed somewhere `mavlink_hub` can find).
2. The factory symbol name `getPresenceMonitorAgentDefinition`.
3. A name to register the agent under (used to reference this agent definition when spawning a `PresenceMonitorAgent`).

The agent's `extern "C"` entry point is in `src/PresenceMonitorAgentDefinition.cpp`.

## Configuration

When `mavlink_hub` spawns a `PresenceMonitorAgent`, it provides a flat string key/value config map that is parsed by `PresenceMonitorAgentDefinition::parseConfig()`. Invalid values are reported as parse errors (the agent is not created).

### Required fields

| Key | Description |
| --- | --- |
| `mavlink_endpoint_name` | Name of the Mavlink endpoint (registered in `mavlink_hub`) to listen on. |

## Configuration example

The flat key/value form below is exactly the agent config `mavlink_hub` feeds the parser (keys map directly onto the agent entry's JSON config).

```json
{
  "mavlink_endpoint_name": "pixhawk_serial"
}
```

The agent connects to the `pixhawk_serial` endpoint and reports the incoming message frequency per distinct sender `SYS_ID` (plus the total) through `Agent::report()`.

## License

This repository is released under the BSD 3-Clause License (SPDX: `BSD-3-Clause`). The full terms are in [`LICENSE`](./LICENSE).
