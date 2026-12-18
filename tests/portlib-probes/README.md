# Physics portlib consumer probes

These probes validate that the installed devkitPro portlib headers and archives can compile and resolve a minimal headless C++17 consumer. They create relocatable object files with `-nostdlib -r`; they do not produce a runnable game binary, rebuild upstream sources, verify an Engine adapter, or test a device.

Run from any working directory:

```sh
DEVKITPRO=/opt/devkitpro tests/portlib-probes/run-consumer-probe.sh ppc-box2d
DEVKITPRO=/opt/devkitpro tests/portlib-probes/run-consumer-probe.sh switch-bullet
```

An optional second argument chooses the output directory. The default is under `${TMPDIR:-/tmp}/proteus-portlib-probes/`. The PowerPC probe consumes the `ppc-box2d` package (Box2D 2.4.1) used by devkitPro's Wii/GameCube PowerPC toolchain. The Switch probe consumes `switch-bulletphysics` (Bullet 2.88) and its Dynamics, Collision, and LinearMath archives. Package availability can vary by local devkitPro installation.
