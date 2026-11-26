#pragma once
// Shared native buddy registry/allegiance helpers; obsolete observation hooks removed.
#include "sow_grunt_aggression.hpp"

namespace sow::grunt_command_probe {
using BuffFn = void(__fastcall*)(Address, Address, Address);
struct Range { Address begin = 0, end = 0; unsigned count = 0; bool valid = false; };
inline Range Registry(Address manager) {
    const auto begin = At<Address>(manager, 0), end = At<Address>(manager, 8);
    if (!begin.readable || !end.readable || end.value < begin.value ||
        (!begin.value && end.value) || (end.value - begin.value) % 0x90 ||
        end.value - begin.value > 512 * 0x90) return {};
    return {begin.value, end.value, unsigned((end.value - begin.value) / 0x90), true};
}
inline Address Manager() { return At<Address>(ring_might::Base(), 0x26FFC30).value; }
inline Address FindEntry(Address actor) {
    const auto list = Registry(Manager());
    if (!list.valid || !actor) return 0;
    for (unsigned i = 0; i < list.count; ++i) {
        const auto entry = list.begin + Address(i) * 0x90;
        if (At<Address>(entry, 0).value == actor) return entry;
    }
    return 0;
}
inline bool PlayerAlly(Address actor) {
    // Mirrors native IsPlayerAlly(stats) at RVA 366B88 for actor-backed stats.
    const auto a = At<std::uint8_t>(actor, 0x2700);
    const auto b = At<std::uint8_t>(actor, 0x23B8);
    const auto c = At<std::uint8_t>(actor, 0x2C04);
    return a.readable && b.readable && c.readable && (a.value || b.value || c.value);
}
} // namespace sow::grunt_command_probe
