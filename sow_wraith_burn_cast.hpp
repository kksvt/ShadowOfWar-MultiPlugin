#pragma once
// Retired v10.36-v10.38 cast-start trial. Intentionally installs no hooks.
// v10.39 restores the user-confirmed v10.35 Wraith Burn implementation.
// Kept as an inert compatibility file when extracting over an older package.
namespace sow::wraith_burn_cast {
inline bool AnyHook() { return false; }
inline bool Install() { return false; }
inline bool Remove() { return true; }
}
