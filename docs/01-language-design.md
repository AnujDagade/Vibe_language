# Chapter 1: Language Design & Philosophy

Welcome to the **Vibe** programming language! Vibe is an educational, statically-typed, object-oriented language inspired by Java and C, specifically engineered to teach language design and compiler construction from first principles.

---

## 1. Why Create a New Programming Language?

When learning compilers, students often encounter one of two extremes:
1. **Toy Calculators**: Languages that only parse `1 + 2 * 3`. While simple, they don't teach functions, types, memory layout, arrays, or object models.
2. **Industrial Monsters (LLVM, GCC, Rust, OpenJDK)**: Multi-million line codebases with complex optimization passes, garbage collectors, and platform backends that overwhelm beginners.

**Vibe fills the sweet spot**:
- A real, readable, Java-like language with classes, constructors, methods, arrays, recursion, control flow, and standard I/O.
- Compact enough that you can read and understand the entire compiler in an afternoon.
- Powerful enough to **compile its own compiler** (self-hosting).

---

## 2. Core Language Philosophy

### 2.1 Familiar, Explicit Syntax (The Java Heritage)
Vibe uses C/Java-style syntax with braces `{}` and explicit types:

```java
class Greeter {
    string prefix;

    Greeter(string prefix) {
        this.prefix = prefix;
    }

    void greet(string name) {
        println(this.prefix + ", " + name + "!");
    }
}
```

Why?
- **Readability**: Code is unambiguous to human readers and parsers.
- **Predictable Grammar**: Avoids significant whitespace complexities (like Python's indent tokens) or ambiguous syntax.

### 2.2 Transpilation to C: The Ultimate Bridge
Instead of generating raw x86_64 or ARM machine code directly, Vibe compiles to **standard ISO C (C11)**:

```
[Vibe Code] ---> [Vibe Compiler (vibec)] ---> [Standard C] ---> [GCC / Clang] ---> [Native Binary]
```

**Why this is the best design for learning:**
1. **Human-Inspectable Target**: You can open `output.c` and immediately see what your compiler generated! If your object layout or loop has a bug, you can read the C code directly.
2. **Instant Portability**: Vibe runs anywhere GCC or Clang runs: Linux, macOS, Windows, BSD, Raspberry Pi.
3. **World-Class Optimization Free of Charge**: By targeting C, GCC's powerful optimizer (`-O2`, `-O3`) automatically handles register allocation, loop unrolling, and vectorization for your language!

---

## 3. The Type System

Vibe is **statically typed**. Every variable, parameter, and expression type is verified at compile-time:

| Vibe Type | Target C Type | Size / Semantics |
|---|---|---|
| `int` | `int64_t` | 64-bit signed two's-complement integer |
| `bool` | `int` | 0 (`false`) or 1 (`true`) |
| `char` | `char` | 8-bit character |
| `string` | `char*` | Immutable heap-allocated UTF-8 string |
| `void` | `void` | Return type for side-effecting methods |
| `T[]` | `VibeArray_T*` | Dynamic-length heap array with `.length` |
| `ClassName` | `ClassName*` | Heap-allocated struct pointer |

### Why 64-Bit Integers by Default?
In 32-bit vs 64-bit languages, subtle overflow bugs occur when standard integers are only 32-bit. Vibe uses `int64_t` across the board, matching modern CPU word sizes and avoiding integer overflow in recursion (e.g., computing factorials or high Fibonacci numbers).

---

## 4. Object Model

Vibe implements a clean, class-based object model:
- **Classes** define fields (data) and methods (behavior).
- **Constructors** initialize instances via `new ClassName(args)`.
- **`this`** references the current instance.
- **Memory Layout**: A class instance is a heap-allocated C `struct`:

```
Vibe:
class Point {
    int x;
    int y;
}

Translates to C:
struct Point {
    int64_t x;
    int64_t y;
};
```

When you call `p.distance(q)`, the method translates to a C function where `this` is passed as the first parameter:
```c
int64_t Point_distance(Point* this_, Point* q);
```

This is known as **static method dispatch**, exactly how C++ and Java implement non-virtual methods under the hood!

---

## 5. Arrays with Bounds Knowledge

In C, raw arrays do not know their own length. In Vibe, arrays are first-class objects:
```java
int[] numbers = new int[10];
int len = numbers.length;   // 10
```

Each array is represented as a compact structure:
```c
typedef struct {
    int64_t length;
    int64_t* data;
} VibeArray_int;
```
This guarantees that any method receiving an array can safely query `.length` without needing a second parameter.

---

## 6. What's Next?
In **[Chapter 2: Lexical Analysis](02-lexer.md)**, we'll dive into the first phase of the compiler: how source code text is converted into a stream of structured tokens.
