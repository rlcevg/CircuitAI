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
- `CIRCUIT_AS_JIT`: enables the optional AngelScript JIT for x86 and x86-64.
- `CIRCUIT_PROFILING`: enables Tracy profiling instrumentation.

After configuring Recoil, build with `cmake --build <engine-build-dir> --target CircuitAI`.
Recoil names the target after the checkout directory and the resulting library
`SkirmishAI` with the platform's prefix and extension.

For a manual install into a Recoil engine directory, place the built library
and the contents of [`data/`](data/) together under `AI/Skirmish/BARb/stable/`.
Recoil uses the short name `BARb` and version `stable` from `AIInfo.lua` when
CircuitAI looks up its bundled `config/` and `script/` directories.

## Historical Spring build notes

The [legacy Vagrantfile](Vagrantfile) provisions an older Spring 104 / GCC 5.4 /
Ubuntu Xenial environment. That setup is historical and cannot compile the
current C++20 codebase. It was used by running `vagrant up`
([Vagrant docs](https://docs.vagrantup.com/v2/)) in this directory; the first run
installed all dependencies and compiled CircuitAI, and later builds were done
manually following the Vagrantfile.

The original requirements were gcc 5.4+, spring 104.0-dev and, optionally, SDL2.
The native AI build process is described in the Spring RTS
[wiki](https://springrts.com/wiki/AI:Development:Lang:Cpp). The original Linux
steps were:

```
$ git clone https://github.com/spring/spring.git
$ cd spring && git checkout maintenance
$ git clone https://github.com/rlcevg/CircuitAI.git AI/Skirmish/CircuitAI
$ cmake . && make CircuitAI
```

### Spring-era installation

Put the AI files into the engine's AI directory; see CppTestAI or Shard for
reference. An example location of `libSkirmishAI.so` on Linux, from the Spring-era
notes, is
`/home/<user>/.spring/engine/<engine version>/AI/Skirmish/CircuitAI/<AI version>/libSkirmishAI.so`.

### Spring-era Linux troubleshooting

If the AI is dead when a match starts, ensure that `libSkirmishAI.so` is compatible
with `AI/Interfaces/C/0.1/libAIInterface.so` (for example, replace the latter with
your own build).
