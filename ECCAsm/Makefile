# ECCAsm -- nasm + g++ build
#
# -g -F dwarf / -g -no-pie keep the binaries friendly for edb:
# fixed addresses, full symbols for f_add, f_inv, pt_add, pt_mul...

NASM     := nasm -f elf64 -g -F dwarf
CXX      := g++
CXXFLAGS := -O2 -g -Wall -Wextra -no-pie

ASM_OBJS := field.o inverse.o point.o

all: ecc_demo ecc_tests

%.o: %.asm
	$(NASM) $< -o $@

ecc_demo: main.cpp ecc.h $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) main.cpp $(ASM_OBJS) -o $@

ecc_tests: tests.cpp ecc.h $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) tests.cpp $(ASM_OBJS) -o $@

run: ecc_demo
	./ecc_demo

test: ecc_tests
	./ecc_tests

debug: ecc_demo
	flatpak run --filesystem=$(CURDIR) io.github.eteran.edb-debugger --run ./ecc_demo

clean:
	rm -f $(ASM_OBJS) ecc_demo ecc_tests

.PHONY: all run test debug clean
