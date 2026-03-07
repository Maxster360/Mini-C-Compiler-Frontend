# Mini-C Compiler Frontend

A complete compiler frontend for a subset of the C language, built from scratch in C++17. Implements all stages of compilation from lexical analysis through LLVM IR code generation, with optimization passes and benchmarking.

Built as part of a Compiler Design course project to demonstrate core compiler theory concepts including recursive-descent parsing, abstract syntax trees, semantic analysis, and intermediate code generation.

## Features

- **Lexical Analysis** — Tokenizes Mini-C source into a typed token stream with full source location tracking
- **Recursive-Descent Parser** — Parses tokens into a fully-typed Abstract Syntax Tree (AST) with error recovery
- **Semantic Analysis** — Scoped symbol table with type checking across expressions, statements, and functions
- **Optimization Passes** — Constant folding, dead code elimination, and register allocation analysis
- **LLVM IR Generation** — Emits valid LLVM IR (.ll files) using the alloca/load/store memory model
- **Benchmarking** — Per-phase timing statistics to measure compile-time impact of each optimization pass
- **CI/CD** — Automated build and test pipeline via GitHub Actions

## Supported Language Features (Mini-C)

```c
// Types: int, float, char, void
// Control flow: if/else, while, for
// Functions: declarations, definitions, recursion
// Operators: +, -, *, /, %, ==, !=, <, >, <=, >=, &&, ||, !
// Other: extern declarations (e.g. printf), return statements

extern void printf(int value);

int factorial(int n) {
    if (n <= 1) {
        return 1;
    } else {
        return n * factorial(n - 1);
    }
}

int main() {
    int result;
    result = factorial(10);
    printf(result);
    return 0;
}
```

## Project Structure

```
Mini-C-Compiler-Frontend/
├── CMakeLists.txt              # Root build configuration
├── include/
│   ├── lexer/
│   │   ├── Token.h             # Token types and definitions
│   │   └── Lexer.h             # Lexer class declaration
│   ├── parser/
│   │   ├── AST.h               # AST node hierarchy + visitor pattern
│   │   └── Parser.h            # Recursive-descent parser
│   ├── semantic/
│   │   ├── SymbolTable.h       # Scoped symbol table
│   │   └── TypeChecker.h       # Type checking visitor
│   ├── codegen/
│   │   └── IRGenerator.h       # LLVM IR emission
│   └── optimizer/
│       ├── ConstantFolder.h    # Constant folding pass
│       ├── DeadCodeEliminator.h # Dead code elimination pass
│       └── PassManager.h       # Optimization pass manager
├── src/
│   ├── main.cpp                # Compiler driver with CLI + benchmarking
│   ├── lexer/
│   │   ├── Token.cpp
│   │   └── Lexer.cpp
│   ├── parser/
│   │   ├── AST.cpp
│   │   └── Parser.cpp
│   ├── semantic/
│   │   ├── SymbolTable.cpp
│   │   └── TypeChecker.cpp
│   ├── codegen/
│   │   └── IRGenerator.cpp
│   └── optimizer/
│       ├── ConstantFolder.cpp
│       ├── DeadCodeEliminator.cpp
│       └── PassManager.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── test_main.h             # Lightweight test framework
│   ├── test_lexer.cpp          # 14 lexer tests
│   ├── test_parser.cpp         # 15 parser tests
│   ├── test_codegen.cpp        # 16 codegen tests
│   └── test_optimizer.cpp      # 12 optimizer tests
├── examples/
│   ├── factorial.mc            # Recursive factorial
│   ├── fibonacci.mc            # Iterative Fibonacci
│   └── hello.mc                # Basic functions and loops
└── .github/
    └── workflows/
        └── ci.yml              # GitHub Actions CI pipeline
```

## Building

### Prerequisites

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.16 or higher

### Build Steps

```bash
# Clone the repository
git clone https://github.com/Maxster360/Mini-C-Compiler-Frontend.git
cd Mini-C-Compiler-Frontend

# Configure and build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure
```

## Usage

```bash
# Basic compilation (prints LLVM IR to stdout)
./build/mini-c examples/factorial.mc

# Save IR to file
./build/mini-c examples/factorial.mc -o output.ll

# Print token stream (lexer output)
./build/mini-c examples/hello.mc --emit-tokens

# Print AST (parser output)
./build/mini-c examples/hello.mc --emit-ast

# Compile with optimization statistics
./build/mini-c examples/fibonacci.mc --stats

# Disable optimizations
./build/mini-c examples/factorial.mc -O0

# Full pipeline: compile to native executable via LLVM
./build/mini-c examples/factorial.mc -o factorial.ll
llc factorial.ll -o factorial.s
gcc factorial.s -o factorial
./factorial
```

### CLI Options

| Option | Description |
|--------|-------------|
| `--emit-tokens` | Print lexer token stream and exit |
| `--emit-ast` | Print abstract syntax tree and exit |
| `--emit-ir` | Print LLVM IR (default behavior) |
| `-O0` | Disable optimization passes |
| `-O1` | Enable optimizations (default) |
| `--stats` | Print per-phase timing and optimization statistics |
| `-o <file>` | Write output to file instead of stdout |

## Compiler Architecture

The compiler follows the classic multi-phase pipeline:

```
Source Code (.mc)
       │
       ▼
┌─────────────┐
│    Lexer     │  Source → Token stream
└──────┬──────┘
       │
       ▼
┌─────────────┐
│   Parser     │  Tokens → Abstract Syntax Tree
└──────┬──────┘
       │
       ▼
┌─────────────┐
│  Semantic    │  Type checking + symbol resolution
│  Analysis    │
└──────┬──────┘
       │
       ▼
┌─────────────┐
│ Optimization │  Constant folding + dead code elimination
│   Passes     │
└──────┬──────┘
       │
       ▼
┌─────────────┐
│  Code Gen    │  AST → LLVM IR (.ll)
└──────┬──────┘
       │
       ▼
┌─────────────┐
│  Register    │  Virtual register analysis + spill estimation
│  Analysis    │
└─────────────┘
```

### Phase Details

**Lexer** — Hand-written scanner that produces tokens with type, value, and source location. Handles keywords, identifiers, numeric literals (int/float), character literals, string literals, operators, and delimiters.

**Parser** — Recursive-descent parser implementing the Mini-C grammar. Produces a typed AST using the visitor pattern. Handles operator precedence via precedence climbing.

**Semantic Analysis** — Two-pass analysis: first collects function declarations, then type-checks all expressions and statements. Uses a scoped symbol table with block-level variable shadowing.

**Optimization Passes** — Managed by a PassManager that runs each pass iteratively until convergence:
- *Constant Folding* — Evaluates compile-time constant expressions (e.g., `3 + 4` → `7`)
- *Dead Code Elimination* — Removes unreachable code after return statements and unused variable assignments

**Code Generation** — Traverses the AST and emits textual LLVM IR. Uses the alloca/load/store pattern for local variables (LLVM's `mem2reg` pass promotes these to SSA form). Generates proper function prologues, control flow (br/label), and extern declarations.

**Register Analysis** — Analyzes the generated IR to estimate virtual register usage, maximum live registers at any point, physical register requirements, and potential spills.

## Testing

The project includes 57 unit tests across all compiler stages:

```bash
# Run all tests
ctest --test-dir build --output-on-failure

# Run specific test suite
./build/test_lexer
./build/test_parser
./build/test_codegen
./build/test_optimizer
```

| Test Suite | Tests | Coverage |
|-----------|-------|----------|
| Lexer | 14 | Keywords, operators, literals, whitespace, errors |
| Parser | 15 | Expressions, statements, functions, error recovery |
| CodeGen | 16 | IR output for all language constructs |
| Optimizer | 12 | Constant folding, DCE, pass manager |

## Example Output

Compiling `examples/factorial.mc` produces:

```llvm
; ModuleID = 'examples/factorial.mc'
source_filename = "examples/factorial.mc"

declare void @printf(i32)

define i32 @factorial(i32 %n) {
entry:
  %n.addr = alloca i32
  store i32 %n, i32* %n.addr
  %t0 = load i32, i32* %n.addr
  %t1 = icmp sle i32 %t0, 1
  br i1 %t1, label %if.then, label %if.else

if.then:
  ret i32 1

if.else:
  %t2 = load i32, i32* %n.addr
  %t3 = load i32, i32* %n.addr
  %t4 = sub i32 %t3, 1
  %t5 = call i32 @factorial(i32 %t4)
  %t6 = mul i32 %t2, %t5
  ret i32 %t6
}

define i32 @main() {
entry:
  %i = alloca i32
  store i32 1, i32* %i
  br label %while.cond

while.cond:
  %t7 = load i32, i32* %i
  %t8 = icmp sle i32 %t7, 10
  br i1 %t8, label %while.body, label %while.end

while.body:
  %result = alloca i32
  %t9 = load i32, i32* %i
  %t10 = call i32 @factorial(i32 %t9)
  store i32 %t10, i32* %result
  %t11 = load i32, i32* %result
  call void @printf(i32 %t11)
  %t12 = load i32, i32* %i
  %t13 = add i32 %t12, 1
  store i32 %t13, i32* %i
  br label %while.cond

while.end:
  ret i32 0
}
```

## Technologies

- **Language:** C++17
- **Build System:** CMake 3.16+
- **Target IR:** LLVM IR (text format)
- **CI/CD:** GitHub Actions
- **Testing:** Custom lightweight test framework (no external dependencies)

## License

MIT License — see [LICENSE](LICENSE) for details.
