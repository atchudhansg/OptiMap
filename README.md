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

The current driver supplies only one candidate, so it does not yet compare alternative loop orders, layouts or tile sizes.

## Build and run

The current source references the `nlohmann/json` headers under `include/nlohmann/json/include`. In this repository, that path is a Git submodule entry but there is no `.gitmodules` mapping, so the dependency is not available in a clean checkout. The build is therefore not reproducible from the commands below until the JSON dependency is made available and the submodule configuration is fixed.

Once the dependency is available, use:

```bash
cmake -S . -B build
cmake --build build
```

```bash
(cd build && ./pPIMCompiler)
```

The executable is named `pPIMCompiler` by CMake. Run it from the `build` directory because `main.cpp` reads `../matrix_mul.ll`; it writes `nss_memory.json` to the current working directory.

## Repository structure

```
OptiMap/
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

Prototype built for a Compiler Design coursework hackathon. Exercised on a matrix-multiplication example; not benchmarked against alternative strategies and not run on physical pPIM hardware.

## License and acknowledgements

MIT License. Uses [nlohmann/json](https://github.com/nlohmann/json) for the persistent memory store. Thanks to Niels Lohmann for maintaining it.
