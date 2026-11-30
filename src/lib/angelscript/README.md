# AngelScript

[Vendored libraries](../README.md)

AngelScript (`2.39.0 WIP`) compiles and runs `.as` policy scripts for CircuitAI's [script layer](../../circuit/script/README.md). [ScriptManager.cpp](../../circuit/script/ScriptManager.cpp) owns the engine, add-on registration, and contexts; [Scheduler.cpp](../../circuit/scheduler/Scheduler.cpp) calls `asThreadCleanup()` when worker threads exit.

## Layout and build notes

| Path | Role and build behavior |
| --- | --- |
| [include/angelscript.h](include/angelscript.h) | Public C++ API header (on the include path via [CMakeLists.txt](../../../CMakeLists.txt)). |
| [source](source) | Compiler, bytecode VM, and platform calling conventions. Recoil's recursive glob compiles all `.cpp` files under `#ifdef` guards; `CMakeLists.txt` explicitly adds `as_callfunc_x64_msvc_asm.asm` (non-ARM64 MSVC) and `as_callfunc_arm64_xcode.S` (Apple ARM64). |
| [jit/as_jit.h](jit/as_jit.h) | `asCJITCompiler` declaration (`JIT_NO_SCRIPT_CALLS` and related flags). Platform emitters under [platform/angelscript/jit](../../../platform/angelscript/jit) compile only when `CIRCUIT_AS_JIT` is enabled. |
| [add_on](add_on) | Bundled extensions; all `.cpp` files (including `autowrapper/generator/generateheader.cpp`) are collected by Recoil's recursive `src/` glob. |

## Add-ons used by CircuitAI

| Add-on | Role and CircuitAI usage |
| --- | --- |
| `scriptstdstring` | Registers `string` and split/join helpers in `ScriptManager.cpp`. |
| `scriptarray` | Registers default `array<T>`; used directly by `FactoryScript.cpp` and `InitScript.cpp`. |
| `scriptdictionary` | Registers string-keyed `dictionary`; used by `SetupScript.cpp` and `InitScript.cpp`. |
| `scriptmath` | Registers scalar math functions; bundled `scriptmathcomplex` is unused. |
| `scriptbuilder` | Preprocesses and loads script files into modules via `ScriptManager.cpp`. |
| `aatc` | Registers templated STL-style containers (`aatc_CONFIG_USE_ASADDON_SERIALIZER` is `0`, so `aatc_serializer.cpp` compiles empty). |

Unregistered add-ons compiled by the recursive glob but never registered or called by CircuitAI: `autowrapper`, `contextmgr`, `datetime`, `debugger`, `scriptany`, `scriptfile`, `scriptgrid`, `scripthandle`, `scripthelper`, `serializer`, `weakref`.

## Local patches

- [include/angelscript.h](include/angelscript.h): Defines `VARIABLE_IS_NOT_USED` (`// Custom CircuitAI change`).
- [add_on/scriptbuilder/scriptbuilder.h](add_on/scriptbuilder/scriptbuilder.h), [scriptbuilder.cpp](add_on/scriptbuilder/scriptbuilder.cpp): Adds `SetReadFunc` and `LoadScriptSectionVFS` so `game_config` scripts load through Recoil's VFS.
- [add_on/aatc/aatc_container_mapped_templated_shared_method.hpp](add_on/aatc/aatc_container_mapped_templated_shared_method.hpp): Local `opIndex` fix.
- Minor warning and portability cleanups across add-ons and [source/as_scriptfunction.cpp](source/as_scriptfunction.cpp).
