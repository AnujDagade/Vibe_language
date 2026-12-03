# Chapter 4: Code Generation & The Runtime System (The CodeGen)

The final phase of the compiler is **Code Generation (CodeGen)**.

The CodeGen traverses the Abstract Syntax Tree (AST) and produces target code: in Vibe's case, clean, portable, and readable C source code.

---

## 1. The Anatomy of Generated C Code

Every `.vibe` program compiles into a self-contained `.c` file with 6 distinct sections:

```
+-------------------------------------------------------+
| 1. Runtime Preamble                                   |
|    - Standard headers (#include <stdio.h>, ...)      |
|    - Built-in functions (print, intToString, etc.)   |
|    - Dynamic array structs and constructors          |
+-------------------------------------------------------+
| 2. Class Type Forward Declarations                    |
|    - typedef struct Foo Foo;                          |
+-------------------------------------------------------+
| 3. Struct Definitions (Memory Layout)                 |
|    - struct Foo { int64_t x; char* name; };          |
+-------------------------------------------------------+
| 4. Method Prototypes                                  |
|    - int64_t Foo_add(Foo* this_, int64_t a);          |
+-------------------------------------------------------+
| 5. Method Implementations                             |
|    - Full C function bodies generated from AST        |
+-------------------------------------------------------+
| 6. Main Entry Point (int main(int argc, char** argv)) |
|    - Converts argv into Vibe string[] array           |
|    - Calls the class's static main method             |
+-------------------------------------------------------+
```

Because all runtime functions and definitions are emitted inline in the generated C file, the output is **100% self-contained**: no external runtime `.so` or `.a` library files are needed! You can compile it with:
```bash
gcc -O2 output.c -o myprogram
```

---

## 2. Emitting Object-Oriented Code in C

How do classes, constructors, methods, and member access translate into C?

### 2.1 Struct Layout
Fields in a Vibe class map directly to fields in a C struct:

```java
// Vibe
class Person {
    string name;
    int age;
}
```
translates to:
```c
// C
typedef struct Person Person;
struct Person {
    char* name;
    int64_t age;
};
```

### 2.2 Instance Methods & The `this` Pointer
In object-oriented programming, instance methods have an implicit receiver object. Vibe translates instance methods by making `this_` the **first explicit argument**:

```java
// Vibe
class Counter {
    int count;

    void increment(int delta) {
        this.count = this.count + delta;
    }
}
```
translates to:
```c
// C
void Counter_increment(Counter* this_, int64_t delta) {
    this_->count = (this_->count + delta);
}
```

### 2.3 Constructors & Object Instantiation
A constructor allocates memory with `calloc` (which zero-initializes all fields), runs the constructor statements, and returns the pointer:

```c
// C
Counter* Counter_new(int64_t start) {
    Counter* this_ = (Counter*)calloc(1, sizeof(Counter));
    this_->count = start;
    return this_;
}
```

When Vibe executes `Counter c = new Counter(5);`, the CodeGen emits:
```c
Counter* c = Counter_new(5);
```

---

## 3. String Polymorphism: Handling `+`

In Vibe, the `+` operator is overloaded:
- `3 + 4` -> Integer addition (`7`)
- `"Age: " + intToString(25)` -> String concatenation (`"Age: 25"`)

In C, the raw `+` operator does not work on `char*` pointers (adding pointers produces invalid memory addresses!).

### The Type-Aware Check
During expression code generation, Vibe checks if either the left or right operand is a string (a string literal, a function returning string like `intToString()`, or a string variable).
- If neither is string: emits `(left + right)`
- If either is string: emits `vibe_concat(left, right)`!

Similarly, for `==` and `!=`:
- On integers: emits `(a == b)`
- On strings: emits `(strcmp(a, b) == 0)`

This gives Vibe natural Java-like string semantics with the speed of compiled C.

---

## 4. The Built-in Runtime Library

The runtime preamble provides safe, robust implementations of foundational routines:

| Vibe Function | C Implementation Details |
|---|---|
| `print(s)` | `printf("%s", s); fflush(stdout);` |
| `println(s)` | `printf("%s\n", s);` |
| `intToString(n)` | Allocates buffer, formats with `snprintf("%lld")` |
| `stringToInt(s)` | `atoll(s)` |
| `strlen(s)` | `s ? strlen(s) : 0` |
| `charAt(s, i)` | Bounds-checked index into `char*` buffer |
| `substring(s, start, end)` | Computes slice length, allocates new buffer, copies bytes |
| `readFile(path)` | Opens binary file, seeks to end to determine size, reads entire file into memory |
| `writeFile(path, content)` | Writes string directly to disk via `fopen(..., "wb")` |
| `readLine()` | Reads standard input line via `fgets`, strips trailing newline |

---

## 5. What's Next?
Now we understand how Vibe turns into machine code. But how can Vibe compile *itself*?
Read the climactic **[Chapter 5: Self-Hosting & The Fixed-Point Proof](05-self-hosting.md)**!
