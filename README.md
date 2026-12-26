# Version Tracking System

SE618 · Individual project · Track A

This C++17 command-line application keeps a history of integer settings. You can change one setting, read an earlier configuration, or start a separate branch from any saved version. All versions stay in memory until the program exits.

## Run on Windows

Open PowerShell in the folder containing `main.cpp`. Install a C++17 compiler such as MinGW-w64 and make sure `g++` is on PATH.

```powershell
g++ -std=c++17 -O2 main.cpp -o main.exe
.\main.exe
```

Choose **1** for Full Copy, **2** for Delta Chain, or **3** for Persistent Tree. Enter the number of keys. The next menu uses **1** to update, **2** to read, **3** to list the retained version range and **4** to exit.

## Try two branches

Choose store 3 and enter 3 keys. Start with empty V0. Enter each number in a row at a separate prompt, from left to right.

| Inputs in order | Action | Expected result |
|---|---|---|
| `1 0 0 30` | Set key 0 on V0 | V1 |
| `1 1 1 5` | Set key 1 on V1 | V2 |
| `1 1 0 100` | Set key 0 on V1 | V3 |
| `2 3 1` | Read key 1 on V3 | Missing |
| `2 2 1` | Read key 1 on V2 | 5 |
| `2 1 0` | Read key 0 on V1 | 30 |

V2 and V3 share parent V1. The update to key 1 belongs only to V2. V1 still holds its original value.

## Store API

The three headers in [src](src/) expose the same operations. For capacity N, valid keys run from 0 through N − 1.

- `update(parentVersion, key, value)` returns the new sequential version ID. All other keys keep their parent values.
- `get(versionID, key)` returns an `optional<int>`. An unset key returns `nullopt`. Zero is a valid stored value.
- `versionExists(id)` checks an ID. `getVersionCount()` includes V0.
- A nonpositive capacity raises `invalid_argument`. Invalid keys or version IDs passed to update or get raise `out_of_range`.

## Design and cost

V counts retained versions, D counts parent links to V0 and H is the maximum key tree height, ceil(log₂ N).

| Store | Amortized update | Worst-case read | Retained space |
|---|---|---|---|
| Full Copy | O(N) | O(1) | O(VN) |
| Delta Chain | O(1) | O(D + 1) | O(V) |
| Persistent Tree | O(H + 1) | O(H + 1) | O(V + (V − 1)(H + 1)) |

Full Copy duplicates the parent snapshot. Delta Chain stores one change and follows parent IDs until it finds the requested key. Persistent Tree creates a new root-to-leaf path and shares unchanged subtrees through immutable nodes. Growing the outer vector can add O(V) work to one update in any store.

## Reproduce tests, data and plots

Install Python 3.10 and run this setup command once.

```powershell
py -m pip install matplotlib
```

Run the entire experiment from the project root with one command.

```powershell
py -u benchmarks/run.py
```

On Linux, use `python3` in place of `py` with Matplotlib installed.

The runner compiles and runs [three unit suites and a differential test](tests/). It then runs 9 configurations × 3 stores × 5 seeds (42, 618, 2026, 7019, 9301). Each store receives the same workload for a given configuration and seed. Each trial checks 4,096 historical reads against a full snapshot replay after timing.

The baseline uses 256 keys, 1,024 updates, uniform writes and no branching. Each plot varies one setting while holding the others fixed.

| Plot | Settings |
|---|---|
| keys.svg | 32, 256, 1,024 and 4,096 keys |
| updates.svg | 256, 1,024 and 4,096 updates plus V0 |
| hot_pct.svg | 0% or 90% probability of targeting the first 25 keys, otherwise choose from all 256 |
| branch_pct.svg | 0%, 10% or 50% probability of selecting an older parent when available |

A successful run prints `135 validated trials` and saves a dated folder under `results/` plus a ZIP. Check `tests.txt` for correctness results and `machine.txt` for hardware and compiler details. Each row in `raw.csv` records one trial. The 27 rows in `summary.csv` report the median, minimum and maximum across five seeds. If a trial fails, inspect its status in the raw file and preserve the failed run.

The four SVG plots use a logarithmic vertical axis. Times are batch averages in nanoseconds per operation. Estimated retained payload counts stored data structures. Peak process memory includes the workload, warm-up and buffers through the read phase. See [benchmark hypotheses and measurement details](benchmarks/README.md) for limitations.

