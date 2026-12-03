# Chapter 5: Self-Hosting & The Fixed-Point Proof

One of the most fascinating milestones in computer science is **self-hosting**: when a programming language is mature and powerful enough to compile its own compiler.

---

## 1. The Chicken-and-Egg Paradox

Consider this paradox:
1. To run a Vibe compiler written in Vibe, you need a Vibe compiler to compile it.
2. But before you have a Vibe compiler, how do you compile the first one?

This is known as **The Bootstrapping Problem**.

Historically, every major programming language had to solve this:
- The first C compiler was written in B or assembly.
- The first Go compiler (`gc`) was written in C before being converted to Go (Go 1.5).
- The first Rust compiler was written in OCaml before being rewritten in Rust.

### The Solution: The Bootstrap Compiler
To bootstrap Vibe, we wrote **two compilers**:
1. `bootstrap/` (written in **C**): A reference bootstrap compiler (`vibec-boot`) that converts Vibe to C.
2. `self/Compiler.vibe` (written in **Vibe**): The real, self-hosting compiler written in Vibe itself!

---

## 2. The 3-Stage Bootstrapping Pipeline

Here is the exact cycle that runs when you type `make self-host`:

```
 [bootstrap/*.c] --(compiled with GCC)--> [vibec-boot (executable)]
                                                    │
                                                    ▼
 [self/Compiler.vibe] --(compiled by vibec-boot)--> [build/vibec.c]
                                                           │
                                                    (compiled with GCC)
                                                           │
                                                           ▼
                                               [build/vibec (Stage 1 Native)]
                                                           │
                                                           ▼
 [self/Compiler.vibe] --(compiled by Stage 1 vibec)--> [build/vibec_stage2.c]
                                                           │
                                                    (compiled with GCC)
                                                           │
                                                           ▼
                                               [build/vibec2 (Stage 2 Native)]
                                                           │
                                                           ▼
 [self/Compiler.vibe] --(compiled by Stage 2 vibec2)-> [build/vibec_stage3.c]
                                                           │
                                                           ▼
                                          Compare vibec_stage2.c & vibec_stage3.c
                                                  (Bit-for-bit identical!)
```

### Why Stage 2 and Stage 3?
- **Stage 1 (`build/vibec`)**: Built by the C bootstrap compiler. It might inherit bugs or quirks from the C implementation.
- **Stage 2 (`build/vibec2`)**: Built by the Vibe compiler itself! The C bootstrap is no longer involved.
- **Stage 3 (`build/vibec_stage3.c`)**: Built by Stage 2. When Stage 2 compiles the compiler, the generated C code must match Stage 3 **bit-for-bit**:

$$\text{vibec\_stage2.c} \equiv \text{vibec\_stage3.c}$$

This is the **fixed point** ($f(x) = x$). It mathematically proves that:
1. The compiler correctly implements the full Vibe language specification.
2. The compiler is stable, deterministic, and free of bootstrap contamination.

---

## 3. How to Verify Self-Hosting Yourself

You can run the full self-hosting verification anytime by running:
```bash
make clean && make self-host
```

Watch the output:
```
==> Stage 1: Compiling self/Compiler.vibe with bootstrap compiler...
gcc -O2 -w build/vibec.c -o build/vibec
==> Stage 2: Compiling self/Compiler.vibe with native Vibe compiler...
Successfully compiled self/Compiler.vibe -> build/vibec_stage2.c
gcc -O2 -w build/vibec_stage2.c -o build/vibec2
==> Stage 3: Verifying self-hosting fixed point...
Successfully compiled self/Compiler.vibe -> build/vibec_stage3.c
SUCCESS: Stage 2 and Stage 3 outputs are bit-for-bit identical!
```

---

## 4. Key Takeaways for Language Designers

1. **Keep the language minimal until self-hosting works**: Don't add complex features (like generics or macros) before the core language can bootstrap itself.
2. **Transparent intermediate representation**: Transpiling to C allows you to inspect every stage of code generation and diagnose bootstrap discrepancies with simple tools like `diff` and `gcc`.
3. **Determinism is mandatory**: A compiler must never produce non-deterministic output (e.g. iterating over un-ordered hash tables without sorting keys). Bit-for-bit reproducibility is your best defense against insidious bugs.

Congratulations! You now understand the full lifecycle of language design, compiler engineering, and self-hosting.
