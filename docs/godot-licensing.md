# Godot licensing and Proteus editor design

Godot Engine is distributed under the MIT license. Its official license page
says modified or unmodified Godot code may be redistributed, including in
commercial products and under a different product license, provided the
Godot copyright notice and license statement are included. Godot also bundles
third-party components with separate notices and terms. The Godot documentation
describes the same notice requirements and notes that games made with the
engine may use their own license.

- [Godot Engine license](https://godotengine.org/license/)
- [Godot documentation: complying with licenses](https://docs.godotengine.org/en/stable/about/complying_with_licenses.html)

This project takes visual and workflow inspiration from Godot's editor. The
current Proteus Editor implementation is original code and uses no Godot source,
icons, artwork, or bundled assets. A Godot-like node hierarchy or project
workflow does not by itself make Proteus code a derivative of Godot; any future
source reuse must be reviewed file by file and preserve applicable MIT and
third-party notices. Keep Godot-specific integration downstream of the Runtime
and Workbench alpha gates. A planned module reuse does not mean a Godot library
has been imported or built for Proteus. See the [file-format and Godot reuse
plan](file-format-dependencies.md) for the per-platform dependency matrix,
SCons integration steps, renderer/shader constraints, and explicit unsupported
feature policy.

Projects made with Proteus are not required by the Godot license to use MIT.
Proteus templates currently default the project metadata license field to MIT
as an editable starting value; users should choose a license appropriate to
their project. This document is an engineering summary, not legal advice.

## Editor design boundary

Use Godot as a reference for discoverable workflows: project setup, file and
scene panels, an inspector, a central viewport, build/run controls, and a
separate manager area for SDK and portlib operations. Implement these with
Proteus-owned UI, assets, scene formats, and Engine APIs. Do not copy Godot's
branding or imply compatibility with Godot project files. If Godot code is
reused later, add its copyright/license text and audit all included third-party
components before shipping.
