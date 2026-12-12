# Verilog Compiler and Optimization Engine

Build on Linux with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`. Run `ctest --test-dir build --output-on-failure`. Compile a sample with `./build/eda_tool`, or use `./build/eda_tool --stdin < input.v > output.v`. Benchmark with `./build/eda_tool --benchmark`.

Supported grammar: one module with non-ANSI scalar input/output/wire declarations, continuous assignments, parentheses, unary NOT and binary AND/XOR/OR, and one-bit binary constants. Lexer handles line and block comments. Recursive-descent precedence parsing builds ASTs; semantic analysis checks ports, declarations, drivers, missing references and cycles. DAG IR interns equivalent expressions, folds constant expressions and removes unreachable nodes from generated netlists. CI reparses emitted Verilog and benchmarks 10,000 sample compilations.

Limitations: no vectors, procedural blocks, hierarchy, timing, full four-state semantics, external equivalence checking or full Verilog compliance. Generated __ir names may conflict with user identifiers; avoid that prefix. Benchmark is synthetic, not a comparison against commercial tools.
