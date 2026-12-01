# CircuitAI source guide

[Repository README](../README.md)

CircuitAI is a native skirmish AI loaded by the Recoil RTS engine. For a C++ contributor, the main path through this tree is from an engine event to a manager's decision, then to the task or unit action that issues an engine command.

| Start here | What you will find |
| --- | --- |
| [circuit](circuit/README.md) | The AI instance, manager APIs, tasks, unit actions, game observations, and scripting integration. Start here to trace or change AI behavior. |
| [lib](lib/README.md) | Vendored libraries shipped with the AI, their CircuitAI callers, build notes, and local patches. |

## Engine entry points

| File | Contents and connections |
| --- | --- |
| [AIExport.h](AIExport.h) | Declares `init`, `release`, and `handleEvent` for the engine's C interface and checks that the source is being built as a skirmish AI library. |
| [AIExport.cpp](AIExport.cpp) | Creates and retains one `CCircuitAI` and its generated engine callback wrapper per skirmish AI ID, and initializes and releases per-AI `CProfiler` names. `handleEvent` forwards each event topic and payload to the matching instance. `release` destroys the instance before its wrapper. The exports translate C++ exceptions into return codes. |

The exported `init` creates an instance. The engine's separate `EVENT_INIT` goes through `handleEvent` and initializes the AI's runtime state. Follow [`CCircuitAI::HandleEvent`](circuit/CircuitAI.cpp) through `eventHandler` (starting at `HandleGameEvent` and switching to `HandleEndEvent` or `HandleResignEvent`) and use the [runtime guide](circuit/README.md) for the next layer.

## Find a change by what it affects

| If you want to trace… | Start with… |
| --- | --- |
| A profile setting, its defaults, or which scripts load | [Setup](circuit/setup/README.md), [script integration](circuit/script/README.md), and the [profile guide](../doc/Profile.md). The checkout supplies those files in [data/config](../data/config) and [data/script](../data/script). |
| Why a unit gets a particular job | The relevant [manager](circuit/module/README.md), then its [task family](circuit/task/README.md). For script-controlled choices, follow the corresponding [script adapter](circuit/script/README.md). |
| Which factory the AI builds next | [Factory choice](circuit/module/README.md#choosing-and-using-factories), then [follow the builder task](circuit/task/builder/README.md#following-a-build) through the construction order and completion. |
| What an existing factory produces | [Opening orders and ongoing production](circuit/module/README.md#choosing-and-using-factories), then the [stationary task guide](circuit/task/static/README.md) for the recruit task and its engine orders. |
| A movement order, build location, or threat estimate | [Unit actions](circuit/unit/action/README.md) and [path queries](circuit/terrain/path/README.md), [terrain](circuit/terrain/README.md) for placement, or [maps](circuit/map/README.md) for visibility and threat. |
| How the engine builds this library | [Native build](../README.md#native-build) and [CMakeLists.txt](../CMakeLists.txt). The optional just-in-time compiler uses platform-specific sources under [platform](../platform/angelscript/jit). |
