# SDL2 Threading Service

`Proteus::proteus-threading-sdl2` is an optional static library that exposes
SDL2 thread and mutex primitives through a C ABI in
`<proteus/threading.h>`. It also exposes millisecond thread sleep. Build-only
consumers do not need this target.

Threads receive a C callback and caller-owned userdata. The callback and
userdata must remain valid until the callback returns. A created thread handle
must be passed exactly once to either `proteus_thread_join` or
`proteus_thread_detach`; both operations consume the wrapper. Join optionally
returns the callback result. Detach releases the wrapper without waiting.

Mutexes support blocking lock, try-lock, unlock, and destruction. Try-lock
reports `PROTEUS_SYNC_BUSY` when another thread owns the mutex. Condition
variables support wait, signal, and broadcast. A wait atomically releases and
reacquires the supplied mutex; callers must hold that mutex and recheck their
predicate in a loop. The caller must ensure a mutex is unlocked and unused
before destroying it, and ensure no waiters or signalers remain before
destroying a condition variable. SDL errors are available through
`proteus_threading_error()`.

This first slice does not provide semaphores, cancellation, thread
priority/affinity, or a platform-independent error message lifetime. It has
not been run on console hardware. Console SDKs may
impose additional threading and lifecycle constraints that need device tests.
