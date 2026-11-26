#pragma once
// Shared FX identity/fire-state/signature helpers. The rejected green overlay is retired.
#include "sow_wraith_burn.hpp"

namespace sow::wraith_burn_visuals {
struct Identity {
    Address stats = 0, actor = 0, manager = 0;
    std::uint32_t handle = 0;
};
inline bool Live(const Identity& id) {
    const auto actor = At<Address>(id.stats, 0x28);
    const auto stats = At<Address>(id.actor, 0x26A8);
    const auto manager = At<Address>(id.stats, 0x2F0);
    const auto handle = At<std::uint32_t>(id.actor, 0x2BFC);
    return id.stats && id.actor && id.manager && actor.readable && actor.value == id.actor &&
        stats.readable && stats.value == id.stats && manager.readable && manager.value == id.manager &&
        handle.readable && handle.value == id.handle;
}
inline bool Burning(Address manager) {
    const auto begin = At<Address>(manager, 0), end = At<Address>(manager, 8);
    if (!begin.readable || !end.readable || end.value < begin.value ||
        (end.value - begin.value) % 0x20 || (end.value - begin.value) / 0x20 > 256) return false;
    for (Address entry = begin.value; entry < end.value; entry += 0x20) {
        const auto record = At<Address>(entry, 0);
        if (!record.readable) return false;
        const auto name = ReadRecord(record.value);
        if (name.Named("OnFire_KnockedDown") || name.Named("OnFire") ||
            name.Named("Wraith_OnFire_KnockedDown") || name.Named("Wraith_OnFire")) return true;
    }
    return false;
}
template<std::size_t N> inline bool Signature(Address address, const unsigned char (&expected)[N]) {
    const auto bytes = Read<std::array<unsigned char, N>>(address);
    return bytes.readable && std::memcmp(bytes.value.data(), expected, N) == 0;
}
} // namespace sow::wraith_burn_visuals
