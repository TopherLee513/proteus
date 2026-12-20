# PlayStation 3 SPU toolchain

PS3 builds can use the PPU for the game/runtime and optionally compile separate
SPU worker programs. The SPU has 256 KiB of local store and moves data to and
from main memory through its DMA controller; it is a specialized coprocessor,
not a general replacement for PPU threads. Good candidates are independent,
batchable work such as audio transforms, animation/skin calculations, particle
updates, and selected image-processing tasks. Workloads need enough arithmetic
per transfer to repay DMA, dispatch, synchronization, and data-layout costs.

The installed PS3DEV toolchain exposes `spu-gcc` and `spu-g++` under
`$PS3DEV/spu/bin`, and the PPU-side `powerpc64-ps3-elf-embedspu` utility. The
SPU compiler can produce an SPU ELF; `embedspu` converts that image to a PPU
object for packaging with a PPU program. This is separate from the normal
Proteus PPU CMake profile. SPU support should remain optional and PS3-only, with
explicit data-transfer and fallback paths on other platforms.

## Verification

Run the local compile/link probe with:

```sh
cmake -DPS3DEV="$PS3DEV" \
  -DTEST_ROOT=/tmp/proteus-ps3-spu-probe \
  -P tests/ps3_spu_toolchain_probe.cmake
```

The probe builds and links a small SPU ELF, embeds it into a PPU object, and
links that object as a PPU relocatable object. It does not start the SPU,
validate DMA or synchronization, produce a runnable PS3 package, or measure
performance. Hardware execution remains an open validation step. The probe
uses the SDK paths supplied by the caller and does not install or modify SDK
files.

PSL1GHT documents SPU thread and raw-SPU APIs, including image import, thread
groups, and thread launch. Its headers and available libraries should be
checked per SDK revision before selecting a scheduling API. Proteus should
begin with a small job interface and explicit buffer ownership rather than
exposing PSL1GHT types in portable engine headers.

References: [PSL1GHT SPU API](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/sys/spu.h),
[PS3DEV toolchain](https://github.com/ps3dev/ps3dev/blob/main/README.md).
