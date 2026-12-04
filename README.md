# OptiMap

**A compiler that lowers LLVM IR to a custom 24-bit Processor-in-Memory (pPIM) ISA, searching loop, layout and tile strategies and mapping matrices to `(Bank, Row, Offset)`.**

> Course project: built for the Compiler Design coursework hackathon, VIT Chennai, [Spring 2025].

```
C++ matmul ─▶ LLVM IR ─▶ pPIM IR ─▶ Strategy search ─▶ Cost model ─▶ Memory mapping ─▶ 24-bit ISA
                                    (loops, layouts,   (lookup →      (Bank, Row,        (hex + physical
                                     tile sizes)        heuristic →    Offset)             address trace)
                                          ▲             MLP)
                                          └──── execution cost logged, history + model updated ────┘
```

## What it does

- **Lowers LLVM IR to a 24-bit pPIM ISA** through a pPIM-specific IR that sits between LLVM IR and code generation.
- **Searches strategies per operation.** It generates every valid combination of loop order, layout and tile size for a matrix operation, filters out semantically invalid ones, and picks the lowest-cost candidate.
- **Estimates cost in three tiers.** It checks recorded history first, then a heuristic estimator, then a small MLP for strategies it has never seen.
- **Maps memory to the hardware.** Logical matrix accesses become `(Bank, Row, Offset)` addresses compatible with row-parallel pPIM execution.
- **Keeps a feedback loop.** Execution cost is logged, and strategy history and the cost model are updated from it.

Every emitted instruction is logged with its type, hex encoding and physical address, so the generated code can be inspected end to end.

## Pipeline

1. **Input:** compile C++ matrix code to LLVM IR, parse matrix operations and extract shapes.
2. **IR:** convert parsed operations into pPIM-specific IR instructions.
3. **Strategy generation:** enumerate loop orders, layouts and tile sizes, and filter invalid ones.
4. **Cost estimation:** look up known strategies in `nss_memory.json`, fall back to the heuristic estimator, then to the MLP. Select the lowest-cost strategy.
5. **Memory mapping:** map logical access to `(Bank, Row, Offset)`.
6. **Code emission:** encode IR into 24-bit binary instructions and log them.
7. **Feedback:** log execution cost and update strategy history and the cost model.
8. **Output:** emit the instruction stream and save memory and logs.

## Build and run

Dependencies (macOS):

```bash
xcode-select --install
brew install cmake git llvm
```

```bash
mkdir -p build && cd build
cmake ..
make
./OptiMap
```

This runs the full pipeline on `matrix_mul.ll`: IR parsing, strategy selection and 24-bit code generation.

## Repository structure

```
OptiMap/
 ├── data/            # JSON memory store (compiler_memory.json, nss_memory.json)
 ├── include/         # Headers (IR, strategy, NSS, cost model, ...)
 ├── logs/            # ISA traces
 ├── src/             # Source for each module
 ├── CMakeLists.txt
 ├── matrix_mul.ll    # Example LLVM IR input
 └── README.md
```

## Use cases

- Hardware-software co-design experiments for memory-centric accelerators
- Simulation and testing of pPIM and similar architectures
- Experiments with learned cost models in compilers

## Status

Prototype built within a course hackathon. Tested on matrix multiplication; not yet benchmarked against baseline strategies or run on physical pPIM hardware.

## License and acknowledgements

MIT License. Uses [nlohmann/json](https://github.com/nlohmann/json) for the persistent memory store. Thanks to Niels Lohmann for maintaining it.
