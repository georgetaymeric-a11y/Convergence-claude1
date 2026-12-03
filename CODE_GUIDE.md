# Convergence: code guide for beginners

This repository holds the control software for a **sputtering deposition system**, a vacuum machine that deposits thin metal films onto wafers. It was developed at SPINTEC (CNRS/CEA). The machine has three vacuum chambers:

| Chamber name in code | What it is |
|---|---|
| `ll` | **Load-lock**: where wafers enter and leave the machine (a cassette with `number_of_slots` slots) |
| `robot` | **Transfer chamber**: a robot arm moves wafers between the other two chambers |
| `sputt` | **Sputtering chamber**: where films are deposited, using up to 8 plasma sources (targets such as Ta, Co, Ru…) |

There are also two shared pumps: `prim` (the primary/roughing pump) and `cryo_compressor` (it feeds the cryo pumps of each chamber).

The software is written mainly in **C99** (low-level device drivers and the controller daemon) and **C++/Qt5** (the graphical user interface).

---

## 1. The big picture

```
                 ┌──────────────────────────────────────────┐
                 │  client  (Qt GUI, operator's PC)         │
                 │  - shows the system, runs recipes        │
                 │  - drives the robot, plasma, gas, heat   │
                 └───────┬───────────────────▲──────────────┘
      TCP 3491: text     │                   │ UDP 3492: binary status
      requests such as   │                   │ broadcast every 200 ms
      "req_open_vent_v_ll"                   │
                 ┌───────▼───────────────────┴──────────────┐
                 │  controller  (C daemon)                  │
                 │  - owns the VACUUM: valves, pumps,       │
                 │    gauges, cryo temperatures             │
                 │  - enforces safety interlocks ("bans")   │
                 └───────┬──────────────────────────────────┘
                         │ Modbus / TCP / serial-over-IP
        RIO I/O modules, air-valve manifold, Pfeiffer gauges,
        VAT valve, cryo thermometers ...

   statusdumper ── listens to the same UDP broadcast and prints it (debug tool)
   shutter/     ── Arduino firmware that times the source shutters
```

The work is split in two:

* **`controller`** is the only program that touches the vacuum hardware. It runs non-stop, reads every sensor 5 times a second, broadcasts a compact status packet, and carries out commands, but **only if they are safe**.
* **`client`** is the operator interface. For vacuum actions it **asks** the controller. For the rest (wafer-handling robot, plasma power supplies, gas flow controllers, substrate heater, shutters) it talks to the devices itself.

---

## 2. Directory layout

| Path | Language | Role |
|---|---|---|
| `controller/` | C | `main()` of the vacuum controller daemon + its own `Makefile` |
| `common/` | C / C++ | Shared core: data model, network, status protocol, config file, device drivers, process (recipe) classes |
| `specific/` | C | Code **specific to this machine**: which chambers/pumps exist, their wiring, safety rules |
| `client/` | C / C++ (Qt) | The GUI: tabs, process runner, drivers for devices that only the client uses |
| `client.pro` / `Makefile` (root) | qmake | Project file for the client. The root `Makefile` is **generated** by `qmake` from `client.pro` |
| `ProcessEditor/` | C++ (Qt) | Separate small app for editing recipe (process) XML files |
| `statusdumper/` | C | Command-line tool that decodes and prints the controller's UDP status |
| `shutter/` | Arduino C++ | Firmware for an Arduino Micro that opens/closes the 8 source shutters on a timed schedule |
| `db/` | Python + JS | `gen_summary.py` turns process log files into an HTML report with interactive Chart.js plots |
| `qcustomplot-source/` | C++ | Third-party plotting library used by the GUI (GPL) |
| `cathode_voltage.py` | Python | Analysis script: fits a Gaussian to cathode voltages in log files at a given pressure |
| `add_copyright.sh` | Bash | Adds or updates the copyright header in every `.c`/`.h` file |
| `specific/requests.txt` | text | Reference list of the request names the controller accepts |
| `client/sputtering.ini` | INI | Example of the **configuration file** (IP addresses, ports, sources, wiring…) |
| `client/process.xml`, `common/process.xml` | XML | Example recipes |

---

## 3. Core concepts (read these first)

Everything is built around a few structs declared in **`common/convergence.h`**. Once you understand them, the rest of the code is easy to follow.

### 3.1 `struct workspace`: the global state

One `workspace` holds the whole machine model:

```c
struct workspace {
    void * specific;                 // program-specific extra state (controller_workspace or client_workspace)
    struct config_workspace * config;// parsed sputtering.ini
    int num_pumps;     struct pump ** pumps;
    int num_chambers;  struct chamber ** chambers;
    struct data_source * data_sources;   // linked list: "how to read each value"
    struct request * request_queue;      // linked list: "commands that can be executed"
    char * status; uint8_t status_len;   // binary status packet (max 255 bytes)
    ...
};
```

The pattern `ws->specific` appears everywhere: the shared code sees a generic `workspace`, and each program adds its own data behind the `void *` pointer:

* controller → `struct controller_workspace` (`controller/controller.h`): handles to RIO modules, the air-valve manifold, gauges…
* client → `struct client_workspace` (`client/client.h`): handles to the robot, MFCs, power supplies, PID…

### 3.2 `struct chamber`, `struct pump`, `struct chamber_link`

These are the vacuum components. Each one stores:

* **state values**: for example `fr_p` (pressure), `cryo_temp`, `closed_to_prim_v` (valve state), each paired with a `*_on` boolean that says whether the value is currently valid/readable;
* **function pointers**: for example `open_to_prim_v`, `start_cryo`, `get_ds_fr_p`. The shared code calls them without knowing how a given chamber is wired. This is how C emulates object-oriented "methods".

A `chamber_link` is the transfer valve between two chambers (`ll_robot`, `sputt_robot`).

Valve states use `enum component_states {state_on, state_offing, state_oning, state_off, state_undef}` from `common/states.h`.

### 3.3 Requests: how commands arrive

A `struct request` maps a **name** to a **function**:

```c
struct request { char * name; void (*func)(void *, char *); void * target; char * param; bool active; ... };
```

`create_requests()` (`common/requests.c`) builds names automatically from the component names, for example:

```
req_open_to_prim_v_ll      → ll->open_to_prim_v(ll, NULL)
req_start_cryo_sputt       → sputt->start_cryo(sputt, NULL)
req_open_trans_valve_ll_robot
req_start_prim
```

A request may carry a parameter after a colon: `req_name:value`.

### 3.4 Data sources: how values are read

A `struct data_source` maps a name to a **reader function** and the variable it fills (`data_target`). `create_data_sources()` (`specific/components.c`) registers one per value (`fr_p_ll`, `cryo_temp_sputt`, …). The controller simply walks the list and calls each `func` periodically.

### 3.5 Bans: safety interlocks

Before it opens a valve or starts a pump, each action calls a `ban_*()` function (`specific/bans.c`). If the ban returns `true`, the action is **silently refused**. Examples:

* `ban_open_to_prim_v`: do not open the chamber to the primary pump if the cryo valve is open, a transfer valve is open, or the chamber is at a *lower* pressure than the pump.
* `ban_open_to_cryo_v`: do not open the cryo valve if the pressure is above 0.1, the cryo pump is warmer than 30 K, or the vent/primary valve is open.

> ⚠️ `SKIP_BANS` in `controller/controller.h` disables all interlocks. Keep it at `0` on the real machine.

### 3.6 The status packet

`build_status()` (`common/status.c`) serializes every chamber and pump into one compact byte array: names as NUL-terminated strings, valve states as bytes, booleans packed 8 per byte, floats as raw bytes. The packet is limited to **255 bytes**, because its first byte is its length. `parse_status()` does the reverse on the receiving side (client, statusdumper).

If you add a field, you must add it **in the same order** in both `build_status()` and `parse_status()`, and in the chamber-specific `specific_build_status`/`specific_parse_status` if relevant.

---

## 4. The controller, step by step

`controller/controller.c` is short (~190 lines) and the best place to start reading:

```c
int main() {
    ws = create_workspace();             // common/common.c
    ws->config = get_configuration(CONFIG_FILE);   // common/config_parser.c
    init_ethernet(ws);       // TCP server on 3491 + UDP broadcast on 3492
    init_devices(ws);        // connect RIO1/RIO2, Pfeiffer, VAT, cryotemp, airdist  (specific/components.c)
    create_components(ws);   // 3 chambers, 2 pumps, 2 links                        (specific/components.c)
    init_components(ws);     // fill each chamber's function pointers             (specific/chamber_*.c, *_pump.c)
    config_components(ws);   // read wiring numbers from the config file          (specific/chamber_*.c)
    create_requests(ws);     // build the request list                            (common/requests.c)
    create_data_sources(ws); // build the data-source list                        (specific/components.c)

    pthread_create(get_data_thread);  // every 200 ms: get_data → build_status → send_status
    while (1) {
        take_requests(ws);   // read one text line from a TCP client, mark the request active
        treat_requests(ws);  // run the active requests (bans are checked inside)
    }
}
```

So there are **two threads**:

1. **Data thread**: polls the hardware, updates the structs and broadcasts the status.
2. **Main loop**: accepts text commands over TCP (one per line, acknowledged with byte `0x01`) and executes them.

---

## 5. The client (GUI)

Entry point: `client/main.cpp` → `MainWindow` (`client/mainwindow.cpp`), which creates these tabs:

| Tab | File | Purpose |
|---|---|---|
| System view | `systemviewtab.cpp`, `vacuumcomponent*.cpp` | Clickable diagram of valves, pumps and gauges (SVG icons in `client/images/`) |
| Process | `processtab.cpp`, `processrunner.cpp`, `processlogger.cpp`, `slotll.cpp` | Pick wafers in the cassette, load recipes, run them, log data |
| Wafer handling | `waferhandlingtab.cpp`, `waferhandlingclient.c` | Manual control of the lift, robot and substrate holder |
| Plasma power | `plasmapowertab.cpp`, `plasmapowerclient.c`, `powerrouterclient.c` | Plasma source power supplies and the relay "router" that assigns them to sources |
| Heating | `heatingtab.cpp`, `pid.c`, `optris.c`, `heat_ps.c` | Substrate heating: pyrometer + power supply + PID loop |
| Logging | `logtab.cpp` | Log display |

**`client/client.c`** is the glue layer between the GUI and the hardware:

* `init_client()` loads the config, builds the same chamber/pump model as the controller, and connects to every device.
* `launch_status_threads()` starts background threads that receive the controller's UDP status (`getControllerStatusThread`), and poll the RIO and the MFCs.
* There are many small functions named `<chamber><Thing>ChangeState(...)`, e.g. `llVentValveChangeState`, `sputtCryoPumpChangeState`. Each one sends the matching `req_...` string to the controller through `send_command_controllerclient()` (`client/controllerclient.c`).
* There are higher-level sequences such as `llPumpDown()`, `llVent()`, `sputtCryoCoolDown()`.

### Process recipes

A recipe is an XML file made of items (`common/processitem.cpp`):

| Item | Key attributes |
|---|---|
| `move` | `from`, `to` (`load-lock`, `sputtering`, …), `pressure`, `temp` |
| `layer` | `pressure`, `flow_Ar/O2/N2`, `time_pre`, `freq_sh`, `temp`, `psN_material`/`psN_regvalue` for up to 6 power supplies |
| `go` | `times`, `to`: loop back to an earlier step |
| `temp` | `temp_target`, `temp_ramp` |

`ProcessRunner::thread()` (`client/processrunner.cpp`) executes the items one by one: `treatMoveProcessItem`, `treatLayerProcessItem`, `treatGoProcessItem`, `treatTempProcessItem`. Recipes can be written with the separate **ProcessEditor** app.

---

## 6. Main functions: quick reference

### Shared core (`common/`)

| Function | File | What it does |
|---|---|---|
| `create_workspace()` | `common.c` | Allocates an empty `workspace` |
| `init_chamber_common()`, `init_pump()`, `new_link_chamber()` | `common.c` | Allocate components |
| `create_data_source()` | `common.c` | Adds a data source to the list (skips duplicates) |
| `dump_ws()`, `dump_p()` | `common.c` | Print the whole state / only pressures (debugging) |
| `create_request()`, `create_requests()` | `requests.c` | Build the list of accepted commands |
| `activate_request()`, `treat_requests()` | `requests.c` | Match an incoming string, then execute it |
| `build_status()`, `parse_status()` | `status.c` | Serialize / deserialize the status packet |
| `get_status()` | `status.c` | Receive one status packet from the UDP socket |
| `get_configuration()`, `get_string/int/float_value_config()` | `config_parser.c` | Read `key=value` settings from the `.ini` file |
| `init_comms()`, `send_comms()`, `recv_comms()`, `init_s_comms()`… | `comms.c` | Thin TCP/UDP client and server wrappers |
| `pdebug()` | `debugging.c` | Timestamped `printf` used for all logging |

### Device drivers (`common/` and `client/`)

Each driver follows the same pattern: `init_xxx(name, ip, …)` returns a `xxx_workspace *`, then you call `connect_xxx`, `launch_get_data_thread_xxx`, `get_…_xxx`, `set_…_xxx`.

| Driver | Hardware |
|---|---|
| `modbus.c` | Generic Modbus over TCP/UDP |
| `rio.c` | Remote digital/analog I/O modules (`rio1`, `rio2`) via Modbus: `get_all_data_rio`, `set_bit_rio` |
| `airdist.c` | Pneumatic valve manifold: `act_valve_airdist`, `read_valves_airdist` |
| `pfeiffer.c` | Pfeiffer pressure gauges: `get_p_pfeiffer` |
| `vat.c` | VAT pressure-control (throttle) valve |
| `cryotemp.c` | Cryo pump temperature readout |
| `mdx.c` | DC plasma power supply driven through RIO I/O |
| `heat_ps.c` | Heater power supply |
| `robot.c`, `waferhandling.c` | Wafer robot and named robot stations |
| `client/motor.c` | Stepper/servo motor controller (lift, holder): `home_motor`, `move…`, `set_velocity_motor` |
| `client/mfc.c` | Mass flow controllers (Ar, O2, N2 gas) |
| `client/aebus.c`, `aenavio.c`, `rfpp.c` | RF power supplies and matching network (AE-Bus protocol) |
| `client/optris.c` | Pyrometer (wafer temperature) |
| `client/pid.c` | PID temperature regulation |
| `client/shutterclient.c` | Talks to the Arduino shutter controller (port 3493) |

### Machine-specific (`specific/`)

| Function | File | What it does |
|---|---|---|
| `init_devices()` | `components.c` | Connects to every vacuum device using IPs from the config |
| `create_components()` | `components.c` | **Declares the machine topology**: 3 chambers, 2 pumps, 2 links |
| `init_components()`, `config_components()` | `components.c` | Call the per-chamber `init_*`/`config_*` functions below |
| `init_ll_chamber()`, `init_robot_chamber()`, `init_sputt_chamber()` | `chamber_*.c` | Fill the chamber's function pointers with its own `static` valve/pump functions |
| `init_prim_pump()`, `init_cryo_compressor_pump()` | `prim_pump.c`, `cryo_compressor_pump.c` | Same, for pumps |
| `ban_open_to_prim_v()` and the other `ban_*` functions | `bans.c` | Safety interlocks |
| `get_p_pfeiffer_ds()`, `get_valve_status_air_ds()`… | `data_sources.c` | Helpers that read a value into a data source |
| `simulate_fr_p()`, `simulate_cryo_temp()` | `simulator.c` | Fake readings for testing without hardware |
| `run_component()` | `components.c` | Switch a RIO output on/off (start/stop a pump) |

---

## 7. Quick start

### 7.1 Prerequisites

* Linux, `gcc`, `make`
* For the GUI: Qt 5 (`qtbase5-dev`, `libqt5svg5-dev`), `qmake`
* For the shutter firmware: `arduino-cli`
* For the Python scripts: `python3`, `numpy`, `scipy`

### 7.2 Configuration file

Both programs read **`/home/spintec-depot/.config/spintec/sputtering.ini`**, a path hard-coded as `CONFIG_FILE` in `common/config_parser.h`. Copy `client/sputtering.ini` there, or change the define, and adjust the IP addresses. The format is `key=value`, one per line.

### 7.3 Build

```bash
make -C controller
```

```bash
make -C statusdumper
```

```bash
qmake -o Makefile client.pro && make
```

```bash
make -C shutter
```

> **Known build issue:** the controller and statusdumper Makefiles use `-Werror`. With recent compilers (e.g. GCC 13), a `-Wformat-truncation` warning in `common/pfeiffer.c` stops the build. As a workaround, build without `-Werror`:
>
> ```bash
> make -C controller CFLAGS="-g -O0 -std=c99 -pthread -Wall -fno-strict-aliasing"
> ```
>
> Also note that `client.pro` lists `common/optris.*` and `common/pid.*`, but those files live in `client/`. Fix those paths before running `qmake`.

### 7.4 Run

1. Start `./controller/controller` on the machine connected to the vacuum hardware.
2. Run `./statusdumper/statusdumper --slow` to check that status packets arrive (`--only_p` prints only pressures).
3. Start the client GUI.

You can also send a command by hand, which is handy for testing:

```bash
printf 'req_close_vent_v_ll\n' | nc <controller_ip> 3491
```

Watch the controller's console: it prints `... activated`, then `executing request: ...`, or a `ban_...` message if the action was refused for safety.

---

## 8. Beginner's walkthrough: how a click becomes a valve opening

Let's follow **"open the load-lock vent valve"** from end to end:

1. **GUI**: in the System view tab the operator clicks the vent valve icon. `VacuumComponent` calls `llVentValveChangeState(c_ws, ...)` (`client/client.c`).
2. **Client → controller**: that function sends the text `req_open_vent_v_ll\n` over TCP port 3491 (`send_command_controllerclient`, `client/controllerclient.c`).
3. **Controller receives**: `take_requests()` reads the characters, and `activate_request()` finds the request named `req_open_vent_v_ll` and marks it `active`.
4. **Controller executes**: `treat_requests()` calls `ll->open_vent_v(ll, NULL)`. This is the `static open_vent_v()` in `specific/chamber_ll.c`.
5. **Safety**: that function first calls `ban_open_vent_v(chamber)`. If the action is allowed, it calls `act_valve_airdist(...)` to energize the pneumatic valve.
6. **Feedback**: within 200 ms the data thread reads the valve sensor through its data source, updates `ll->closed_vent_v`, rebuilds the status and broadcasts it over UDP.
7. **GUI updates**: the client's status thread runs `parse_status()`, and the icon changes colour (`valve_offing.svg` → `valve_on.svg`, …).

---

## 9. Common tasks: where to look

| I want to… | Go to |
|---|---|
| Change a safety rule | `specific/bans.c` |
| Change which valve/channel a chamber uses | The `config_*_chamber()` function in `specific/chamber_*.c`, and the `.ini` file |
| Add a new command to the controller | Add a function pointer in `struct chamber` (or use the chamber's `create_requests` hook), implement it in `specific/chamber_*.c`, and register it in `create_requests()` |
| Add a new value to the status | `struct chamber`/`pump` in `common/convergence.h`, plus `build_status()` **and** `parse_status()` in `common/status.c`, plus a data source in `create_data_sources()` |
| Add a new step type to recipes | `common/processitem.cpp` (names/attributes) and `client/processrunner.cpp` (`treat…ProcessItem`) |
| Add a GUI tab | Create a `QWidget` subclass in `client/`, add it in `MainWindow` and to `client.pro` |
| Test without hardware | Point data sources at `simulate_fr_p`/`simulate_cryo_temp` in `specific/simulator.c` |

---

## 10. Tips for reading the code

* **Follow the function pointers.** When you see `chamber->open_to_prim_v(...)`, the real code is a `static` function in `specific/chamber_<name>.c`, assigned in `init_<name>_chamber()`.
* **Names are built by concatenation.** `"req_open_vent_v_" + chamber->name` gives `req_open_vent_v_ll`. If you grep for the full string you will not find it. Grep for the prefix instead.
* **`*_on` flags** mean "this measurement is valid", not "the device is on".
* **`closed_*` fields** hold a `component_states` value, not a plain boolean.
* **Return values:** most C functions return `< 0` on error, and the caller usually just logs it with `pdebug`.
* **Threads:** drivers often start their own polling thread (`launch_get_data_thread_*`) and protect shared data with a `pthread_mutex_t`.
* `common/` and `ProcessEditor/` each have their own copy of `process.cpp`, `processitem.cpp`, … and **the copies differ**. When you edit one, check whether the other needs the same change.
* `specific/test.sh` is a leftover Bash scoping experiment and is not part of the system.
