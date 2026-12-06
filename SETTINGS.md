# Startup settings and hook lifecycle

Edit [sow_settings.hpp](sow_settings.hpp), rebuild x64 C++20 and restart.
All previous option names and values are retained. The categories are namespaces
under `sow::settings`; for example:

```cpp
sow::settings::commands::gruntCommandKey
sow::settings::masks::fell_rider::fellRiderDamageDiagnostics
sow::settings::cheat_death::cheatDeathChancePercent
```

| Namespace | Settings |
| --- | --- |
| `damage` | Grunt/wight multipliers, Ologs, debug player protection |
| `undead` | Wights, Raise Dead bridge, elemental weapons, guaranteed gear resurrection |
| `gear::isildur` | Resurrection multiplier and ally-hit Might |
| `grunts` | Aggression, revenant running and cooldown scale |
| `commands` | Attack/rally bindings, targeting helpers and optional rage recovery |
| `skills` | Multi-equip and Elven Light Brand |
| `wraith_burn` | Modifier, ranges, gameplay, blue FX and diagnostics |
| `cheat_death` | Chance/delay, repeat scars, Plague-Bringer and Stormbringer |
| `console` | Debug console and console command service |
| `masks` | General enable and shared mask diagnostics |
| `masks::empress` | Empress enable, chain damage, timers, rewards and indicators |
| `masks::fell_rider` | Domination, beast weights/range, rewards and indicators |
| `army` | Leader commands, reinforcements, recruitment and trait progression |
| `nemesis` | Mission generation and audit |
| `defenders` | Repair enable, forced Awe and diagnostics |
| `exports` | Uruk snapshots and hotkey |

Console tuning still changes the existing runtime configuration only. Startup
constants are not rewritten. `SOW_ENABLE_COMMAND_RAGE_RECOVERY` still controls
whether the experimental rage options and lifecycle entry are compiled in.

## Adding a hook/service

[hooks.cpp](hooks.cpp) has one `hookSteps` array. Each entry declares its name,
install adapter, remove adapter, required/optional status and optional enable
predicate. Add a provider before its consumers; there is no separate shutdown
list to maintain. Keep adapters near the table when they need extra cleanup.

[sow_hook_lifecycle.hpp](sow_hook_lifecycle.hpp) tracks every attempted install,
including a failed partial install. Required baseline failures clean up that
attempt and roll back previous steps in reverse order. Optional failures clean
up their partial state and then continue. Disabled entries are not attempted.
An unsuccessful removal stops cleanup, retaining that step and earlier providers;
`ShutdownSoWPlugin` returns false and the module must remain loaded. A later
shutdown call retries the remaining entries. Reinitialization refuses to install
over partially retained state. C++ exceptions use the same cleanup path; this
does not make native access violations recoverable.

The console writer is first and removed last. A console allocated by the plugin
is freed after its writer stops; an existing host console is left attached.
The shared sword FX provider has its own entry. Empress removes that provider
only when it installed it independently, so removing one consumer cannot stop
Fell Rider's service. The optional rage entry also detaches its callbacks.

Install and shutdown still require the loader to quiesce game threads. The table
does not make live detour removal safe while another thread executes a detour.
Public `InitHooks`, `RemoveHooks` and `ShutdownSoWPlugin` entry points are unchanged.
