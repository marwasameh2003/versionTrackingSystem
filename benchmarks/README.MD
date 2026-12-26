# Benchmark hypotheses and results

The two predictions below guided the choice of experiments. All three stores ran in every experiment. Each hypothesis focuses on the operation whose cost we expected to change.

The tables show results from the Windows run `local_20261225_225420_817998`. For each trial, we divided total operation time by the number of operations. Each table entry is the median of those averages across five seeds, in nanoseconds per operation (ns/op).

## H1 — Does a longer history slow down Delta Chain reads?

**Prediction.** With 256 keys and no branching, we expected Delta Chain to take longer to read a historical value after 4,096 updates than after 256 updates.

**Why.** Delta Chain stores one change per version. A read follows parent links until it finds the requested key or reaches V0. A longer chain gives the search more records to check, especially when the key has never been assigned.

**How we tested it.** We kept the number of keys at 256 so the chance of updating any particular key stayed the same. Every update used the latest version as its parent (0% branching). We varied the number of updates and measured 4,096 historical reads in each trial. See the orange Delta line in the upper-right panel of `updates.svg`.

**What would count against H1?** If the median read time at 4,096 updates were equal to or lower than at 256 updates, the results would not support H1.

| Updates | Versions including V0 | Delta Chain read (ns/op) |
|---:|---:|---:|
| 256 | 257 | 407.76 |
| 1,024 | 1,025 | 740.48 |
| 4,096 | 4,097 | 978.93 |

**Result.** The median rose from 407.76 to 978.93 ns per read, about 2.40 times the initial value. The result supports H1 for this workload. A lookup can stop at a recent match, so a sixteenfold increase in history length need not produce a sixteenfold increase in read time.

## H2 — Which update time grows faster as the number of keys increases?

**Prediction.** With 1,024 updates, we expected the percentage increase in update time to be larger for Full Copy than for Persistent Tree as the number of keys increased from 32 to 4,096.

**Why.** Full Copy copies every key slot for each new version. Persistent Tree creates only the nodes along the path to the changed key. Going from 32 to 4,096 keys increases the number of copied slots from 32 to 4,096, while the tree path grows from 6 to 13 nodes.

**How we tested it.** We kept the history at 1,024 updates, used uniform writes and disabled branching. We changed only the number of available keys. This is what "Key capacity" means in `keys.svg`. The upper-left panel shows update time. Delta Chain appears alongside the other two stores as a reference because it adds one fixed-size record per update.

**What would count against H2?** If Full Copy’s update time increased by the same percentage as Persistent Tree’s or by a smaller percentage, the results would not support H2.

| Keys | Full Copy (ns/op) | Persistent Tree (ns/op) | Delta Chain (ns/op) |
|---:|---:|---:|---:|
| 32 | 314.26 | 2,318.46 | 27.44 |
| 256 | 1,316.21 | 2,424.02 | 28.71 |
| 1,024 | 5,354.00 | 2,812.79 | 29.10 |
| 4,096 | 25,675.49 | 3,567.77 | 29.20 |

**Result.** Dividing each store’s time at 4,096 keys by its time at 32 keys gives 81.70× for Full Copy and 1.54× for Persistent Tree. This supports H2. Full Copy was faster at 32 and 256 keys, while Persistent Tree was faster at 1,024 and 4,096. H2 compares how much the times grew across the range.

## Additional experiments

The baseline uses 256 keys, 1,024 updates, uniform writes and no branches. Each experiment changes one factor. Every version remains available, and reads sample version/key pairs uniformly.

- **Write locality** (`hot_pct.svg`). With 90% probability, a write targets the first 25 keys. Otherwise it selects from all 256. Delta read time rose from 740.48 to 1,595.78 ns as most reads still targeted rarely updated keys.
- **Branching** (`branch_pct.svg`). With probability 0%, 10% or 50%, a write selects a parent older than the latest version when possible. Delta read time fell from 740.48 to 58.74 ns between the endpoints. Older parents can shorten lookup paths while the number of records stays fixed.

## Reproduce the measurements

Follow the [setup instructions](../README.md#reproduce-tests-data-and-plots) and run `py -u benchmarks/run.py` from the project root on Windows. Each run produces a dated folder and ZIP under `results/`. To check the tables, filter `summary.csv` to `hot_pct = 0` and `branch_pct = 0`. Use `query_ns_median` for H1 and `update_ns_median` for H2.

## Measurement notes

Each raw.csv row represents a separate process. Five fixed seeds give different histories per configuration, paired across implementations. Jobs are shuffled with seed 618. The first 64 updates and immediate reads warm a disposable store. C++ steady_clock times construction, all updates, then reads including output buffering. Build includes initialization and writes. Per-operation times are batch averages, with throughput in operations per second. Single initialization timings are noisy and may round to zero. Trace generation, verification and printing are excluded. All 4096 answers are checked against replayed full snapshots after sampling process memory. The Full run is a consistency check against its own replay. Unit tests independently check expected values.

Payload estimates count live version records, including V0. Full counts inner vector objects and optional slots. Delta counts three integers per record. Tree counts root pointers and one node per path level per update using a matching layout. All capacities are powers of two. Estimates omit spare capacity, control blocks, allocator overhead and the store object. Process high water includes traces, answer buffers and warm-up through the end of reads, before the reference replay. Linux uses VmHWM and Windows uses PeakWorkingSetSize. Hardware lines after MemTotal on Linux give cgroup memory limit in bytes and CPU quota/period. Shared host timing can fluctuate. Min and max describe observed variation across seeds, not confidence intervals. Failures and 60-second timeouts appear in raw.csv. The SVG charts vary one horizontal factor at a time and use the baseline for the others.
