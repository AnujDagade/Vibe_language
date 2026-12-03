CC = gcc
CFLAGS = -O2 -w

.PHONY: all bootstrap self-host test clean

all: bootstrap self-host

bootstrap:
	$(MAKE) -C bootstrap

self-host: bootstrap
	@mkdir -p build
	@echo "==> Stage 1: Compiling self/Compiler.vibe with bootstrap compiler..."
	./bootstrap/vibec-boot self/Compiler.vibe -o build/vibec.c
	$(CC) $(CFLAGS) build/vibec.c -o build/vibec
	@echo "==> Stage 2: Compiling self/Compiler.vibe with native Vibe compiler..."
	./build/vibec self/Compiler.vibe -o build/vibec_stage2.c
	$(CC) $(CFLAGS) build/vibec_stage2.c -o build/vibec2
	@echo "==> Stage 3: Verifying self-hosting fixed point..."
	./build/vibec2 self/Compiler.vibe -o build/vibec_stage3.c
	@cmp build/vibec_stage2.c build/vibec_stage3.c && echo "SUCCESS: Stage 2 and Stage 3 outputs are bit-for-bit identical!"
	@cp build/vibec2 build/vibec

test: bootstrap self-host
	./tests/run_tests.sh

clean:
	$(MAKE) -C bootstrap clean
	rm -rf build /tmp/vibe_*
