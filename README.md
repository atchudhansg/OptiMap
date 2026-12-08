# OptiMap

**A C++ course prototype exploring parts of a compiler-to-processor-in-memory (pPIM) workflow: it inspects a sample LLVM IR file, generates a simplified 24-bit instruction stream from hard-coded matrix dimensions, maps generated row indices to `(Bank, Row, Offset)`, and estimates instruction costs.**

> Course project: built for the Compiler Design coursework hackathon, VIT Chennai, Spring 2025.

```
Sample LLVM IR ─▶ Regex inspection
Hard-coded dimensions ─▶ Synthetic PROG/EXE records ─▶ 24-bit encoding + address mapping
                                                   └──▶ Heuristic cost estimate ─▶ JSON history / MLP update
```

## What it does

- **Inspects sample LLVM IR.** A small regex-based frontend reports selected `load`, `mul` and `store` instructions; it does not transform LLVM IR.
- **Generates a simplified instruction stream.** The current driver uses hard-coded matrix dimensions to generate simulated `PROG` and `EXE` records, then encodes them into a custom 24-bit format.
- **Maps generated row indices.** The prototype maps an instruction's encoded row field to a simple `(Bank, Row, Offset)` tuple; it does not model or execute physical pPIM hardware.
- **Estimates and records costs.** A heuristic counts instructions and row changes. The driver stores this estimate in JSON and updates a small MLP used to score candidates.
- **Exposes the output for inspection.** Each generated instruction is printed with its type, hex encoding and mapped address.

## Pipeline

1. **Input inspection:** read `matrix_mul.ll` and report selected load, multiply and store instructions.
2. **Synthetic instruction generation:** use dimensions currently defined in `main.cpp` to generate a simplified instruction sequence; these dimensions are not extracted from the LLVM IR.
3. **Cost scoring:** consult saved costs or score the configured candidate with the MLP, then estimate its instruction and row-switch cost.
4. **Address mapping and encoding:** encode generated records into 24-bit words and print their mapped bank, row and offset.
5. **Feedback:** save the estimated cost in JSON and update the MLP in memory. The MLP weights themselves are not persisted between runs.

The application driver supplies one hard-coded candidate. The C++ benchmark below separately exercises the same `StrategyGenerator` and `CostEstimator` classes with alternative loop orders and tile sizes.

## Build the application

The application depends on `nlohmann/json`, but its header path is an unmapped Git submodule in this repository. A clean checkout is missing that dependency, so the main application cannot currently be built from the commands below. Once the dependency is restored:

```bash
cmake -S . -B build
cmake --build build --target pPIMCompiler
(cd build && ./pPIMCompiler)
```

Run the executable from `build`: `main.cpp` reads `../matrix_mul.ll` and writes `nss_memory.json` to its working directory.

## C++ strategy-cost comparison

This benchmark runs OptiMap's C++ `StrategyGenerator`, `MemoryMapper`, and `CostEstimator`. For square matrix sizes 8, 16, and 32, the generator emits reads for `A[i,k]` and `B[k,j]`, plus one write for each completed `C[i,j]`. The mapper assigns each matrix to a bank and maps its row/column coordinates. The benchmark compares fixed `ijk` without tiling against all six loop orders, with no tiling or applicable tile sizes 4, 8, and 16; it selects the candidate with the lowest estimated cost.

The cost estimator counts instruction costs and row changes independently per bank. These are **model estimates**, not measured runtime, speedup, or physical pPIM results; the model does not simulate arithmetic throughput, concurrency, or hardware timing. The benchmark exercises OptiMap's C++ generation, mapping, and cost-model components directly; it does not invoke the LLVM IR frontend or full application driver.

The benchmark does not depend on `nlohmann/json`. From the repository root, build and run it with:

```bash
mkdir -p build
clang++ -std=c++17 -Iinclude \
  benchmarks/strategy_benchmark.cpp \
  src/IRInstruction.cpp src/StrategyGenerator.cpp \
  src/CostEstimator.cpp src/MemoryMapper.cpp \
  -o build/optimap_benchmark
./build/optimap_benchmark
```

The benchmark prints the table. To also update the results in this README:

```bash
./build/optimap_benchmark --update-readme
```

Recompile after source changes; earlier benchmark versions scored synthetic rows instead of matrix accesses.

<!-- OPTIMAP_BENCHMARK_START -->
| Matrix size (N) | Baseline (`ijk`, no tile) estimated cost | Best loop order | Tile size | Best estimated cost | Estimated-cost reduction |
|---:|---:|---|---:|---:|---:|
| 8 | 3421 | `ikj` | none | 2525 | 26.2% |
| 16 | 25917 | `ikj` | none | 18237 | 29.6% |
| 32 | 201853 | `ikj` | none | 138365 | 31.5% |
<!-- OPTIMAP_BENCHMARK_END -->

## Repository structure

```
OptiMap/
 ├── benchmarks/      # C++ strategy-cost benchmark
 ├── include/         # C++ headers
 ├── src/             # C++ source
 ├── matrix_mul.ll    # Sample LLVM IR input
 ├── CMakeLists.txt
 └── README.md
```

The current program prints its instruction trace to standard output and creates `nss_memory.json` in its working directory; generated data and trace files are not tracked in the repository.

## Intended exploration

- Hardware-software co-design experiments for memory-centric accelerators
- Simulation and testing of pPIM and similar architectures
- Experiments with learned cost models in compilers

## Status

Prototype built for a Compiler Design coursework hackathon. The C++ benchmark compares generated instruction-stream cost estimates across loop orders and tile sizes; no physical pPIM hardware or execution-time benchmark is included.

## License and acknowledgements

MIT License. Uses [nlohmann/json](https://github.com/nlohmann/json) for the persistent memory store. Thanks to Niels Lohmann for maintaining it.
