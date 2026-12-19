# Physics portlib consumer probes

These probes validate that the installed devkitPro portlib headers and archives can compile and resolve a minimal headless C++17 consumer. They create relocatable object files with `-nostdlib -r`; they do not produce a runnable game binary, rebuild upstream sources, verify an Engine adapter, or test a device.

Run from any working directory:

```sh
DEVKITPRO=/opt/devkitpro tests/portlib-probes/run-consumer-probe.sh ppc-box2d
DEVKITPRO=/opt/devkitpro tests/portlib-probes/run-consumer-probe.sh ppc-ode
DEVKITPRO=/opt/devkitpro tests/portlib-probes/run-consumer-probe.sh switch-bullet
```

An optional second argument chooses the output directory. The default is under `${TMPDIR:-/tmp}/proteus-portlib-probes/`. The PowerPC probes consume `ppc-box2d` (Box2D 2.4.1) and `ppc-ode` (ODE 0.16.4) packages. The Switch probe consumes `switch-bulletphysics` (Bullet 2.88) and its Dynamics, Collision, and LinearMath archives. Package availability can vary by local devkitPro installation.

`box2d-cmake-consumer/` independently checks an installed Box2D 2.4 package
with `find_package` and links a small target executable. `bullet-cmake-consumer/`
links the three built Bullet archives as a separate target executable; pass
`PROTEUS_BULLET_SOURCE_DIR` and `PROTEUS_BULLET_LIBRARY_DIR` when configuring.
For PS3, configure with `PROTEUS_PLATFORM=ps3`; the consumer automatically
adds the tracked `engine/compat/ps3/memory.h` compatibility include, matching
the Engine's Bullet recipe. This shim is scoped to Bullet targets and forwards
the legacy include to the SDK's standard `<string.h>` declarations.
These consumers do not run on the host or assert device runtime support.
