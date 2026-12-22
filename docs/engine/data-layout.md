# Portable binary data layout

`proteus/endian.h` provides C-compatible, inline 16-, 32-, and 64-bit reads and
writes for big-endian and little-endian byte sequences. The helpers access the
buffer as bytes, so the source or destination may be unaligned. They never
reinterpret a byte buffer as an integer pointer and do not depend on the host's
native byte order.

Use these helpers for file and wire formats whose byte order is specified.
They do not define C/C++ struct layout, padding, floating-point encoding,
pointer serialization, or GPU cache-management rules. Serialize fields
individually; do not write a native struct directly to disk or a network frame.

The framed TCP adapters use the shared big-endian helpers for all 16- and
32-bit header fields. Console GPU upload paths retain their backend-specific
tiling, alignment, and cache maintenance requirements.

`endian_helpers_unaligned` verifies exact bytes and read/write round trips at
offsets that are not naturally aligned. Cross SDKs compile and link a separate
consumer probe. Those checks validate byte conversion, not target execution or
GPU cache coherency.
