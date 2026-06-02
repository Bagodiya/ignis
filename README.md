# ignis

A small, statically-typed, compiled language built on **MLIR**. Source is parsed and
type-checked, lowered into a custom MLIR dialect (`ignis`), optimized by a hand-written
pass, progressively lowered through the standard dialects (`arith`, `scf`, `cf`, `func`,
`memref`) to the LLVM dialect, translated to LLVM IR, and then either **JIT-executed**
through MLIR's `ExecutionEngine` or **compiled to a native executable**.

The focus is the compiler architecture, not the surface syntax: a custom dialect defined in
ODS/TableGen with verifiers, custom assembly and folders; a multi-stage dialect-conversion
pipeline; a real optimization pass (constant folding + dead-code elimination); and both a
JIT and an AOT backend.

## Pipeline

```
ignis source (.ig)
      │  lexer + Pratt/recursive-descent parser
      ▼
   typed AST  ──►  semantic analysis (types, scopes, diagnostics)
      │  IRGen (OpBuilder)
      ▼
  ignis dialect IR
      │  --ignis-fold  (folders)   +   --ignis-dce  (custom DCE)
      ▼
  ignis dialect IR (optimized)
      │  --lower-ignis  (dialect conversion)
      ▼
  arith / scf / cf / func / memref
      │  scf→cf, *→LLVM, reconcile-unrealized-casts
      ▼
  LLVM dialect ──► translate ──► LLVM IR
      │                               │
      ▼ ExecutionEngine (ORC)         ▼ object file → clang link
   JIT: run main()                 AOT: ./program
```

Three tools fall out of this:

| Tool | Role |
|---|---|
| `ignis` | front-to-back driver: `run` (JIT), `build` (AOT), `emit-ir`, `interp` |
| `ignis-opt` | runs ignis passes on textual IR (round-trip + FileCheck tests) |
| `ignis-translate` | LLVM dialect → LLVM IR (FileCheck tests of the final stage) |

## The language

Types are `int` (`i64`), `float` (`f64`) and `bool` (`i1`). A program is a list of functions;
execution starts at `main() -> int`, whose return value becomes the process exit code.

```rust
fn fib(n: int) -> int {
  var a = 0;
  var b = 1;
  var i = 0;
  while i < n {
    var t = a + b;
    a = b;
    b = t;
    i = i + 1;
  }
  return a;
}

fn main() -> int {
  let r = fib(10);
  print(r);          // prints 55
  return r;          // exit code 55
}
```

* `let` is immutable (stays an SSA value); `var` is mutable (a `memref.alloca` scalar slot
  with load/store), which keeps `if`/`while` regions free of loop-carried SSA bookkeeping.
* `&&` / `||` short-circuit (lowered through an `ignis.if` over a bool slot).
* `print(x)` works for `int`/`float`/`bool` and lowers to a call into a tiny C runtime.
* `return` appears once, as the final statement of a function body. Early returns inside
  `if`/`while` are intentionally not supported — `scf` has no early-exit, so branch results
  are produced by assigning to a `var` and returning it at the end. This keeps the lowering
  a clean structured-control-flow conversion.

## Building

`ignis` builds against an installed **MLIR/LLVM** (developed against LLVM/MLIR 20+; the MLIR
C++ and pass-factory names drift between releases — if a name here differs from your install,
check that version's headers or the MLIR *Toy* tutorial shipped with it). You need an MLIR
build/install that exports `MLIRConfig.cmake` — i.e. LLVM configured with
`-DLLVM_ENABLE_PROJECTS=mlir` (and `-DLLVM_ENABLE_RTTI` matching how you build this project).

```sh
cmake -G Ninja -S . -B build \
  -DMLIR_DIR=/path/to/llvm-install/lib/cmake/mlir \
  -DLLVM_DIR=/path/to/llvm-install/lib/cmake/llvm \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The binaries land in `build/bin/`. Match MLIR's build flags (`-fno-rtti` unless
`LLVM_ENABLE_RTTI`, same C++ standard) or the build will fail to link.

## Usage

```sh
build/bin/ignis run     examples/fib.ig          # JIT-compile and execute
build/bin/ignis build   examples/fib.ig -o fib   # native executable
build/bin/ignis interp  examples/fib.ig          # tree-walking interpreter (oracle)

build/bin/ignis emit-ir examples/fib.ig --emit=ast     # AST dump
build/bin/ignis emit-ir examples/fib.ig --emit=ignis   # ignis dialect (after optimize)
build/bin/ignis emit-ir examples/fib.ig --emit=llvm    # final LLVM IR
```

`-O0` / `-O2` select the optimization level for both backends (default `-O2`).

## One program through every stage

Source (`test/e2e/add.ig`):

```rust
fn main() -> int { let a = 2; let b = 3; let c = a + b; print(c); return c; }
```

After IRGen — the `ignis` dialect:

```mlir
func.func @main() -> i64 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.binary add %0, %1 : i64
  ignis.print %2 : i64
  ignis.return %2 : i64
}
```

After `--ignis-optimize` (fold + DCE) — the add folds, dead constants vanish:

```mlir
func.func @main() -> i64 {
  %0 = ignis.const 5 : i64
  ignis.print %0 : i64
  ignis.return %0 : i64
}
```

After `--lower-ignis` — `ignis.const`→`arith.constant`, `ignis.print`→`func.call
@ignis_print_int`, `ignis.return`→`func.return`; the upstream passes then take it to the LLVM
dialect, and `ignis-translate` emits LLVM IR with `call void @ignis_print_int(i64 5)` and
`ret i64 5`.

`ignis run add.ig` prints `5` and exits `5`; `ignis build add.ig -o add && ./add` does the
same; the interpreter oracle agrees.

## Testing

The regression suite mirrors how MLIR itself is tested — lit + FileCheck IR tests per stage,
plus end-to-end execution tests run under **both** backends and checked against the
interpreter oracle.

```sh
cmake --build build --target check-ignis
```

* `test/Dialect/` — dialect round-trip and verifier-rejection (`-verify-diagnostics`).
* `test/Transforms/` — fold collapses constant arithmetic; DCE removes dead pure ops.
* `test/Conversion/` — `--lower-ignis` produces the expected `arith`/`scf`; final LLVM IR.
* `test/Frontend/` — parse-error, type-error and immutability diagnostics.
* `test/e2e/` — each `.ig` runs under JIT, AOT and the interpreter; outputs must match.

## Benchmarks

`bench/bench.py` times the same program under the interpreter, the `-O0`/`-O2` JIT and the
AOT binary. The point is to show the JIT/AOT speedup over a naive tree-walking interpreter,
not to win a contest.

```sh
IGNIS=build/bin/ignis python3 bench/bench.py examples/primes.ig
```

## Layout

```
include/ignis/   ODS (IgnisDialect.td, IgnisOps.td, Passes.td), AST/Lexer/Parser/Sema/IRGen
lib/Frontend/    lexer, parser, semantic analysis, interpreter oracle
lib/Dialect/     dialect, ops, verifiers, folders, constant materializer
lib/IRGen/       AST → ignis dialect (OpBuilder)
lib/Transforms/  --ignis-fold, --ignis-dce, pipeline registration
lib/Conversion/  --lower-ignis (ignis → arith/scf/func/memref)
lib/Backend/     JIT (ExecutionEngine), AOT (object + link), LLVM IR translation
tools/           ignis, ignis-opt, ignis-translate
runtime/         ignis_runtime.c (ignis_print_int/float/bool)
test/            lit + FileCheck IR tests and e2e execution tests
examples/        fib, gcd, primes, float
bench/           timing harness
```

## Troubleshooting

* **Missing `*.h.inc` / TableGen include errors** — a generated-target dependency is missing,
  or the build include dir omits `${PROJECT_BINARY_DIR}/include`.
* **Link errors for `create...Pass` / dialect symbols** — the matching `MLIR*` component
  library isn't in `target_link_libraries`.
* **Crash on startup / RTTI mismatch** — built with different RTTI/EH/C++-standard than MLIR;
  `HandleLLVMOptions` plus matching `LLVM_ENABLE_RTTI` fixes it.
* **JIT can't find `ignis_print_*`** — the runtime symbols are linked directly into the
  `ignis` driver (see `lib/Backend/JIT.cpp`); for AOT they are compiled and linked in.
* **Pass-factory name not found** — names drift across LLVM versions; check the installed
  headers for that release.
