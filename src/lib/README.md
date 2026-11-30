# Vendored libraries

[CircuitAI source guide](../README.md)

These libraries ship with [CircuitAI's native code](../circuit/README.md). [CMakeLists.txt](../../CMakeLists.txt) sets header search paths (`src/lib/` and `src/lib/angelscript/include/`), passes `-DLEMON_ONLY_TEMPLATES` on MSVC, and invokes Recoil's `configure_native_skirmish_ai` to recursively compile C and C++ sources under `src/` alongside explicit assembly and optional JIT sources.

| Folder | Version & build notes | CircuitAI callers |
| --- | --- | --- |
| [angelscript](angelscript/README.md) | AngelScript `2.39.0 WIP`; compiled engine, add-ons, and optional JIT (`CIRCUIT_AS_JIT`). | [Script integration](../circuit/script/README.md) and [scheduler](../circuit/scheduler/Scheduler.cpp) thread cleanup. |
| `asbind20` | `1.8.0`, header-only C++20 templates. | **Unused**; commented-out `AIFloat3` bindings remain in [InitScript.cpp](../circuit/script/InitScript.cpp) with a MinGW note. |
| `json` | JsonCpp `1.9.7` amalgamated ([json-forwards.h](json/json-forwards.h), [json.h](json/json.h), [jsoncpp.cpp](json/jsoncpp.cpp)). | Parses/merges `data/config` JSON parts and inline start-script `json` overrides in [SetupManager.cpp](../circuit/setup/SetupManager.cpp); read across `setup/`, `module/`, `map/`, `resource/`, `terrain/`, and `unit/`. |
| `kdtree` | nanoflann `1.3.2`, header-only ([nanoflann.hpp](kdtree/nanoflann.hpp)). | X/Z indexes for metal spots/clusters ([MetalData.cpp](../circuit/resource/MetalData.cpp)) and defence points ([DefenceData.cpp](../circuit/setup/DefenceData.cpp), query commented out); adapted by [Geometry.h](../circuit/util/math/Geometry.h). |
| `lemon` | LEMON `1.3.1` (SeqAn fork), header-only (no `.cc` files vendored; requires `-DLEMON_ONLY_TEMPLATES` on MSVC). | Includes 6 headers (`smart_graph.h`, `list_graph.h`, `adaptors.h`, `bfs.h`, `kruskal.h`, `dijkstra.h`) for [resource](../circuit/resource/README.md) and [military](../circuit/module/MilitaryManager.cpp) cluster/grid graphs. Headers backed by unvendored `.cc` files (LP/MIP solvers, `arg_parser.h`, `color.h` constants, `random.h` `rnd`) cannot link. |
| `triangulate` | Delaunator C++ port, header-only ([delaunator.hpp](triangulate/delaunator.hpp)). | Proposes edges between metal spots and clusters in [MetalData.cpp](../circuit/resource/MetalData.cpp) and [EnergyNode.cpp](../circuit/resource/EnergyNode.cpp). |

## Local CircuitAI patches

Preserve these modifications when updating vendored snapshots:

- **nanoflann** ([nanoflann.hpp](kdtree/nanoflann.hpp)): Adds `KNNCondResultSet` and the 5-argument predicate overload of `knnSearch`.
- **LEMON** ([bfs.h](lemon/bfs.h), [config.h](lemon/config.h)): Adds `Bfs::start(nm, em)` accepting both node and edge predicates; disables threading in `config.h` and applies C++20 allocator fixes from `0003-cpp20-compat-alloc.patch`.
- **AngelScript**: See [local patches](angelscript/README.md#local-patches).

## Library provenance

- [JsonCpp](https://github.com/open-source-parsers/jsoncpp) (amalgamated with upstream `amalgamate.py`)
- [nanoflann](https://github.com/jlblancoc/nanoflann)
- [soerendd/delaunator-cpp](https://github.com/soerendd/delaunator-cpp) (fork with fixes of [delfrrr/delaunator-cpp](https://github.com/delfrrr/delaunator-cpp))
- [SeqAn LEMON fork](https://github.com/seqan/lemon)
- [AngelScript](https://www.angelcode.com/angelscript/) ([GitHub mirror](https://github.com/anjo76/angelscript))
- [asbind20](https://github.com/HenryAWE/asbind20)
- CircuitAI's map area and chokepoint analyzer derives from [BWEM 1.4.1](https://bwem.sourceforge.net/) in [GridAnalyzer.h](../circuit/map/GridAnalyzer.h).
