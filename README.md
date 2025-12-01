# SES Simulation

## Project overview
- Simulates up to 15 processes exchanging messages with the SES causal-ordering algorithm.
- Uses vector clocks to ensure causal delivery: a message is delivered when VT[j] == VC[j] + 1 and VT[k] <= VC[k] for all k ≠ j (j = sender).
- Components: Boost.Asio networking, per-process SES state, logger per process.

## Requirements
- C++17, CMake (≥3.16).
- Libraries: Boost (system, Asio), nlohmann::json, spdlog.

## Build instructions
```sh
mkdir -p build
cd build
cmake ..
cmake --build .
```

## Configuration file
- File: `config.json`.
- Structure:
```json
{
  "peers": [
    { "id": 0, "host": "127.0.0.1", "port": 5000 },
    { "id": 1, "host": "127.0.0.1", "port": 5001 },
    "... more peers up to 14 ..."
  ]
}
```
- To run across machines, set each peer’s `host` to the reachable IP of that machine and choose open ports. Ensure every process uses the same config file.

## Running 15 processes locally
In separate terminals (or backgrounded), run with unique IDs:
```sh
./ses_sim --id 0  --config config.json
./ses_sim --id 1  --config config.json
./ses_sim --id 2  --config config.json
...
./ses_sim --id 14 --config config.json
```
Each process listens on its configured host/port and connects to peers with higher IDs to avoid duplicates.

## Logs
- Per-process logs are written to `logs/process_<id>.log`.
- Each line includes wall-clock timestamp, event type (SEND/RECV/BUFFER/DELIVER/UNBUFFER), from/to/seq, and the vector clock (e.g., `[0,1,2,...]`).
- Use these to verify causal delivery and buffering behavior.

## SES implementation notes
- Sending: increments local clock[id], stamps the message with the vector clock, logs SEND, and transmits via length-prefixed JSON frames.
- Receiving: raw JSON is deserialized, message is buffered, and try_deliver scans the buffer. A message is deliverable if `VT[j] == VC[j] + 1` and `VT[k] <= VC[k]` for all other k. Upon delivery, local clock merges with the message timestamp (element-wise max). Delivered and buffering actions are logged.
- Console UI (during run): type `c` for current clock, `b` for buffer summary, `q` to request shutdown.

## Demo guide
- Build once: `cmake --build ./build`.
- Start peers:
  - Full 15 peers: `./run_peers.sh -c config.json`
  - Small demo (3 peers): `./run_peers.sh -c config_demo.json 0 1 2`
  - Override binary: `SES_BIN=./build/ses_sim ./run_peers.sh ...`
- Live monitoring:
  - Tail selected logs: `./scripts/monitor_logs.sh 0 1 2` (adjust IDs)
  - Or `tail -F logs/process_*.log`
- Foreground interaction (keyboard UI):
  - Run one peer in foreground: `./build/ses_sim --id 0 --config config.json`
  - Commands: `c` (clock), `b` (buffer summary), `q` (quit)
- Message load (per requirement):
  - Each peer sends 150 messages to every other peer with random 50–150 ms intervals.
- Stopping:
  - If started via `run_peers.sh`: `cut -d: -f2 run_logs/pids | xargs kill`
