# v10.61 cleanup

## Removed

- Old stealth-command observation probe detours and its configuration.
- Unused command LOS crowding trial and native sampled trace.
- Superseded activation, perception and planner observation hooks, their switches,
  and the old per-second cooldown/planner sampling callbacks.
- Retired group-play snapshot observer in the command module.
- Green Undead_OnFire overlay implementation and its switch. Gameplay testing
  showed that it stacked green over ordinary orange fire instead of replacing it.
- Console initialization's QuickEdit-disabling override. Mouse selection/copy
  now follows console-host settings without the plugin blocking it.

The full source package omits seven retired trial/observer headers. When updating
an older checkout, those seven files may be deleted; hooks.cpp no longer includes
or references them. They are listed in RELEASE-NOTES.txt. Keeping unused copies
on disk does not install them, provided old explicit project entries are removed.

## Retained

The working group command/rally, close candidate override, native target cooldown
bypass and target-selection promotion retain their gameplay code. These trials
are not declared universal circling fixes; uncertainty is insufficient reason to
remove a potentially useful active change during a conservative cleanup.
The release/enrage fallback remains behind SOW_ENABLE_COMMAND_RAGE_RECOVERY,
as previously requested.

sow_grunt_command_probe.hpp now contains only shared buddy registry/allegiance
helpers and the BuffFn type. sow_wraith_burn_visuals.hpp now contains only shared
FX identity, live fire-state and signature helpers. Both are still dependencies
of working features; their old observation/overlay hooks have been removed.
Blue body flames still require sow_wraith_burn_fx_probe.hpp ownership tracking;
that hook is retained despite its historical probe name. Wraith Burn audit hooks
remain available behind its disabled diagnostics switch for future regressions.

Cheating Death code/settings remain byte-identical to v10.60's test preset.
Elven Light branding and defender normalization gameplay are unchanged. This
cleanup does not enable defender repair or turn off the current Cheating Death
diagnostics. No live DLL replacement is performed by preparing the package.

## Validation

The retired overlay fixture is no longer applicable. Existing FX ownership and
cooldown fixtures drop only tests/helpers for removed observer/overlay code;
their working gameplay assertions remain. The retained regression suite includes
23 fixtures covering Cheating Death, Wraith Burn/blue rendering ownership,
branding, ring behavior, group/rally, cooldown, priority, close attack and optional
rage fallback. Full hooks.cpp compiler checks use MSVC x64 C++20 /W4 /WX with
and without the optional rage macro. Console copying requires a real console-host
test; the source no longer calls SetConsoleMode.
