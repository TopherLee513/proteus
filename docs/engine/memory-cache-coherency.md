# Memory and device cache coherency

Proteus keeps cache operations next to the graphics or device API that owns the
resource. The aligned CPU allocator in `proteus/memory.h` only guarantees
pointer alignment and matching release. It does not promise that an allocation
is GPU-addressable, DMA-safe, cache coherent, or suitable for a particular
console heap.

## Current renderer behavior

| Backend | CPU-written resource handling | GPU cache handling | Evidence and limits |
| --- | --- | --- | --- |
| GX (GameCube/Wii) | Texture storage is flushed with libogc `DCFlushRange`. | `GX_InvalidateTexAll` is issued before use. | Source and devkitPPC compile/link evidence. Hardware visibility is unverified. |
| GX2 (Wii U) | Texture and geometry uploads use GX2 CPU invalidation modes. | Resource-specific `GX2Invalidate` modes are used for textures, buffers, and render targets. | Renderer and WUT headers confirm the mode names. No Wii U hardware run is recorded. |
| RSX (PS3) | Textures, meshes, and render targets use `rsxMemalign` storage. | `rsxInvalidateTextureCache` is issued before textured draws; command submission has its own flush/fence operations. | The installed PSL1GHT headers inspected here expose GPU texture/vertex-cache invalidation and command-buffer flush operations, not a matching generic PPU data-cache range API. PPU-to-RSX visibility and runtime behavior remain unverified. |
| Linux | Native allocations rely on the host/driver resource API. | Backend/driver owns synchronization. | No general CPU pointer-to-GPU contract is exposed by the Engine allocator. |

The Console SDK APIs have different range, alignment, ownership, and direction
rules. For example, libogc requires 32-byte-aligned cache ranges, while WUT
documents range rounding. GX2's `GX2Invalidate` takes a resource class and is
not a replacement for the CPU cache functions. RSX texture cache invalidation
does not establish that CPU writes reached RSX-visible memory.

## API boundary

There is no public `proteus_memory_flush_for_gpu()` or
`proteus_memory_invalidate_from_gpu()` API yet. A universal function would
either hide backend-specific allocation requirements or report success for
PS3 semantics that are not established by the available headers and tests.
Graphics backends must allocate resources through their native API and perform
the required synchronization there. A future shared API needs a concrete
resource/heap contract and verified semantics for each platform before it is
added.

## Open validation

- Run texture create/update/draw/readback tests on GameCube/Wii, Wii U, and PS3
  hardware or a suitable emulator.
- Establish the PPU cache and RSX shared-memory rules for the selected PSL1GHT
  version, then test CPU upload visibility and GPU-to-CPU readback.
- Add cache/range behavior tests only for APIs whose alignment and ownership
  contracts are documented by the corresponding SDK.

