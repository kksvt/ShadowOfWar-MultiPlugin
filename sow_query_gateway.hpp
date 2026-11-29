#pragma once
// Small native queries are called with stronger register-preservation assumptions
// than a general C++ function. Preserve non-return volatile state around policies.
#include "sow_entities.hpp"
#include <vector>

namespace sow {
struct QueryGateway {
    Address entry = 0;
    RUNTIME_FUNCTION unwind{};
    bool Create(Address target, bool floatResult = false, bool callerAsThirdArgument = false, bool callerAsFourthArgument = false) {
        if (entry || !target || (callerAsThirdArgument && callerAsFourthArgument)) return false;
        std::vector<unsigned char> code{0x51,0x52,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53,
            0x48,0x81,0xec,0x88,0,0,0}; // Six volatile GPRs, aligned shadow/XMM space.
        const auto xmm = [&](bool load, unsigned reg) {
            const unsigned char bytes[]{0xf3,0x0f,static_cast<unsigned char>(load?0x6f:0x7f),
                static_cast<unsigned char>(0x44+(reg<<3)),0x24,static_cast<unsigned char>(0x20+16*reg)};
            code.insert(code.end(),std::begin(bytes),std::end(bytes));
        };
        for (unsigned r = floatResult?1u:0u; r < 6; ++r) xmm(false,r);
        // Optional native return address in R8; original R8 is already saved.
        // At this point the entry stack is 0xB8 bytes above RSP.
        if(callerAsThirdArgument)code.insert(code.end(),{0x4c,0x8b,0x84,0x24,0xb8,0,0,0});
        // Three-argument natives can use R9 instead, retaining their original R8.
        if(callerAsFourthArgument)code.insert(code.end(),{0x4c,0x8b,0x8c,0x24,0xb8,0,0,0});
        code.insert(code.end(),{0x48,0xb8});
        for (unsigned i = 0; i < 8; ++i) code.push_back(static_cast<unsigned char>(target>>(8*i)));
        code.insert(code.end(),{0xff,0xd0});
        for (unsigned r = floatResult?1u:0u; r < 6; ++r) xmm(true,r);
        const unsigned char tail[]{0x48,0x81,0xc4,0x88,0,0,0,0x41,0x5b,0x41,0x5a,0x41,0x59,0x41,0x58,0x5a,0x59,0xc3};
        code.insert(code.end(),std::begin(tail),std::end(tail));
        if (code.size() > 0xe0) return false;
        auto* buffer = static_cast<unsigned char*>(VirtualAlloc(nullptr,256,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        if (!buffer) return false;
        std::memcpy(buffer,code.data(),code.size());
        // Unwind each volatile push as an eight-byte allocation. No nonvolatile
        // register is changed; XMM saves are volatile and need no unwind entries.
        const unsigned char info[]{1,17,8,0,17,1,17,0,10,2,8,2,6,2,4,2,2,2,1,2};
        std::memcpy(buffer+0xe0,info,sizeof(info));
        DWORD old = 0;
        if (!VirtualProtect(buffer,256,PAGE_EXECUTE_READ,&old) ||
            !FlushInstructionCache(GetCurrentProcess(),buffer,256)) {
            VirtualFree(buffer,0,MEM_RELEASE); return false;
        }
        entry = reinterpret_cast<Address>(buffer);
        unwind = {0,static_cast<DWORD>(code.size()),0xe0};
        if (!RtlAddFunctionTable(&unwind,1,entry)) {
            VirtualFree(buffer,0,MEM_RELEASE); entry=0; unwind={}; return false;
        }
        return true;
    }
    bool Remove() {
        if (!entry) return true;
        if (!RtlDeleteFunctionTable(&unwind)) return false;
        const bool ok = VirtualFree(reinterpret_cast<void*>(entry),0,MEM_RELEASE)!=0;
        if (ok) { entry=0; unwind={}; }
        return ok;
    }
    QueryGateway() = default;
    QueryGateway(const QueryGateway&) = delete;
    QueryGateway& operator=(const QueryGateway&) = delete;
};
} // namespace sow
