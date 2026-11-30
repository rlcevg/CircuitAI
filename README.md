# CircuitAI

A C++ skirmish AI for the Recoil RTS engine. This checkout's [AI metadata](data/AIInfo.lua)
identifies it in game as BARbarIAn (`BARb`, version `stable`).

Start with the [source guide](src/README.md) to find the code for a specific
behavior.

## Native build

Build the AI from a compatible Recoil source tree with this checkout at
`AI/Skirmish/CircuitAI`. Configure Recoil with `AI_TYPES=NATIVE` or `AI_TYPES=ALL`
and AWK available so it can build the C AI interface and generate the C++ AI
wrapper. The [AI CMake file](CMakeLists.txt) requests C++20, requires `ASM_MASM`
on non-ARM64 MSVC, and enables `ASM` on Apple ARM64. Optional CMake flags:

- `CIRCUIT_DEBUG` (non-MSVC): defines `DEBUG_VIS` (and links SDL2 on Windows).
- `CIRCUIT_AS_JIT`: compiles the AngelScript JIT compiler.
- `CIRCUIT_PROFILING`: enables Tracy profiling instrumentation.

After configuring Recoil, build with `cmake --build <engine-build-dir> --target CircuitAI`.
Recoil names the target after the checkout directory and the resulting library
`SkirmishAI` with the platform's prefix and extension.

## Historical Spring build notes

The [legacy Vagrantfile](Vagrantfile) provisions an older Spring 104 / GCC 5.4 /
Ubuntu Xenial environment. That setup is historical and cannot compile the
current C++20 codebase.
