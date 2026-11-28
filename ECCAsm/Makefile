# ECCAsm -- nasm + g++ build
#
# -g -F dwarf / -g -no-pie keep the binaries friendly for edb:
# fixed addresses, full symbols for f_add, f_inv, pt_add, pt_mul...

NASM     := nasm -f elf64 -g -F dwarf
CXX      := g++
CXXFLAGS := -O2 -g -Wall -Wextra -no-pie

ASM_OBJS := field.o inverse.o

all: ecc_demo ecc_tests

%.o: %.asm
	$(NASM) $< -o $@

ecc_demo: main.cpp point.cpp ecc.h $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) main.cpp point.cpp $(ASM_OBJS) -o $@

ecc_tests: tests.cpp point.cpp ecc.h $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) tests.cpp point.cpp $(ASM_OBJS) -o $@

run: ecc_demo
	./ecc_demo

test: ecc_tests
	./ecc_tests

debug: ecc_demo
	flatpak run --filesystem=$(CURDIR) io.github.eteran.edb-debugger --run ./ecc_demo

gdb: ecc_demo
	gdb -q -x probe.gdb

GHIDRA_PROJ := ghidra_proj
ghidra: ecc_demo
	mkdir -p $(GHIDRA_PROJ)
	analyzeHeadless $(CURDIR)/$(GHIDRA_PROJ) ECC -import ecc_demo -overwrite \
		-scriptPath $(CURDIR) -postScript ExportDecomp.java $(CURDIR)/decomp.c
	@echo "--- decompiled asm layer written to decomp.c ---"

clean:
	rm -f $(ASM_OBJS) ecc_demo ecc_tests points.csv decomp.c
	rm -rf $(GHIDRA_PROJ)

.PHONY: all run test debug gdb ghidra clean
