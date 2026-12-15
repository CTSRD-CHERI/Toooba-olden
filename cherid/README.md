# CHERI-D bare-metal Olden workloads

These drivers use the original treeadd, bisort, perimeter and TSP algorithms
with mode-1 ObjID-coloured allocations, independent of a private LLVM fork. The custom
instruction helpers encode Toooba's CSetTmode (0x1a), CSetTloc (0x18), and
CSetMTE (0x17). They were validated using CTSRD CHERI LLVM 13 revision
`c45239938ef27816bf169758f5f1b32639f6303c` and the bare-metal purecap SDK.
The public LLVM `ilmt` branch also contains custom-instruction support, but
these builds do not require its assembler or claim it is encoding-compatible.

## Build

Run from the source repository root, with Python 3 and a CHERI SDK:

```
python3 cherid/build.py --sdk /path/to/sdk --benchmark treeadd --levels 9 --output build/treeadd-objid.bin
python3 cherid/build.py --sdk /path/to/sdk --benchmark bisort --levels 7 --output build/bisort-objid.bin
python3 cherid/build.py --sdk /path/to/sdk --benchmark perimeter --output build/perimeter-objid.bin
python3 cherid/build.py --sdk /path/to/sdk --benchmark tsp --output build/tsp-objid.bin
python3 cherid/build.py --sdk /path/to/sdk --benchmark probe --output build/probe.bin
python3 cherid/build.py --sdk /path/to/sdk --negative --output build/negative-load.bin
python3 cherid/build.py --sdk /path/to/sdk --negative-store --output build/negative-store.bin
```

The SDK must contain `bin/clang`, `bin/ld.lld`, resource header
`cheri_init_globals.h`, and
`baremetal/baremetal-riscv64-purecap/riscv64-unknown-elf`.
The startup assembly and linker script are derived from Toooba-mibench2.
`.bin` outputs are ELF executables, not flat binary images. Build flags map
source and SDK debug paths to stable names to avoid recording local paths in
the committed ELF files.

The allocator packs up to 64 objects into each 4-KiB page; the last 64 bytes
store one ID byte per object. Objects are 16-byte aligned and bounded, with
mode=1, slot as Tloc, and nonzero expected ID=1. Allocations over 4032 bytes or
exhausting the fixed 2-MiB heap fail explicitly. `free` is a no-op; these drivers
do not need allocation reuse. These workloads use ID 1 throughout; they exercise
checked accesses and buffer reuse, rather than revocation or eight-bit ID
uniqueness. Current models compare
the full ID byte; early validation models compared only its low bit.

`--control` keeps the same packing and footer writes but omits colouring;
it is an experimental control, not a CHERI-D binary to publish in the suite.
`--algorithm-only` excludes allocation from timing; treeadd also performs an
untimed validation traversal first. `--repeats` sets treeadd/perimeter traversals
and TSP solves (default 4); bisort always performs its two checked sorts.
End-to-end timing includes construction and correctness checks.

## Validation and termination

Treeadd verifies every traversal sums to the number of allocated nodes.
Bisort validates traversal order, node count, and sum including the extra
sort value, in both directions. The two sorts use separate identically
initialised trees: the inherited algorithm fails a descending re-sort of an
already ascending tree at 511 nodes, including in a native host build. The
sort algorithm itself is unchanged by this port. Larger bisort inputs also
fail native validation (observed at levels=11), so this driver rejects
levels greater than 9; the study uses levels=7.

Perimeter links the original `MakeTree`, `CountTree` and `perimeter` routines.
The driver uses the original 4096-wide domain rather than Toronto's oversized
coordinate scale, which overflows the inherited `int x*x` geometry. Every leaf
is rasterised onto a `2**LEVELS` square grid, checking parent/child links and
leaf count. An independent count of exposed raster edges supplies the expected
perimeter for every repeated neighbour-walking traversal. The default is
levels=5, four traversals; supported levels are 3..7. Construction and the oracle
are included in end-to-end timing, excluded with `--algorithm-only`.

TSP links the unchanged original `tsp/src/tsp.c` heuristic. Instead of the
original libm/log/drand48 point generator, the driver constructs a balanced
`2**LEVELS-1` node tree with deterministic points `(i, (i*i+17*i+23)%97)`.
Each point is a separate bounded, ObjID-coloured allocation. A conquer threshold
of 16 exercises both conquer and recursive merge at the default levels=7
(127 points). Four solves run on the same immutable left/right tree. After every
solve, a separate checker requires exactly one visit to every original point,
unchanged coordinates, reciprocal next/prev links and closure at the start.
This proves a valid tour, not global optimality (Olden uses a heuristic). Only
`sqrt` is needed at runtime, implemented with the RISC-V D extension's `fsqrt.d`;
native checks use host libm. Supported levels are 3..9. Both timing modes include
the tour checks; `--algorithm-only` excludes allocation.

Run `python3 cherid/check_native.py` before simulation; it checks all four
algorithms over several sizes, including all supported sizes of the new drivers.

The probe verifies normal load/store access. Negative variants set expected
ID=2 (opposite low bit to stored 1), require a CHERI exception, and check that
the underlying value remains 123. Zero would bypass the ID check. The negative
store test therefore also verifies that a faulting store does not write data.
The observed exception is the core's ObjID `cheriExcSealViolation` path.

Run ELF-to-hex in the isolated simulator run directory so `Mem.hex` and its
`symbol_table.txt` remain together, then run Bluesim with `+tohost`.
Successful benchmarks return measured body cycles in `tohost >> 1`.
Probe success returns 0; negative-probe success returns `0x12345`.
Failures return `0x40000000 | error`; treat assertions, timeouts, unexpected
exceptions, and these high-bit results as failures even if the process exits 0.
There is no dependency on console output or host wall-clock timing.

Binaries belong in `CTSRD-CHERI/toooba-sim-benchmarks:CHERID` after validation;
keep generated ELF files and simulation outputs out of this source repository.
