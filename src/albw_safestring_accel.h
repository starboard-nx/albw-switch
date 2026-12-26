#pragma once

// Native C++ acceleration for ALBW's hot sead::SafeString / SarcArchive /
// overworld submesh-scanner loops.
//
// Real-Switch hitch profiles (FieldLight16 Kakariko 41 ms, FieldLight18 Hyrule
// Castle 35-42 ms, FieldLight21 Blacksmith 32 ms) showed 25-35 ms of Core-0
// area-crossing stall caused by Whole-AOT indirect `blx r1` calls into
// `sead::SafeStringBase<char>::assureTerminationImpl` (empty `bx lr`) executing
// 2-3 times per character inside submesh scanners (`slit_on`/`slit_off`,
// `before`/`after`), the area-name table scan, `MapField`'s inlined `include`,
// `SafeString::{rfindIndex,include,findIndex,isEqual,comparen}`, and
// `sead::SarcArchive::convertPathToEntryID`.
//
// Architecture:
//   1. Strictly fail-closed ARM32 instruction fingerprinting across all 12
//      accelerated functions + 7 map actor factory prologues across all 5
//      regions (EU/NA/JP/KR/TW). Unknown revisions stay 100% untouched.
//   2. Always-on direct vtable hook on `SarcArchive::convertPathToEntryID`
//      (2 vtable slots).
//   3. Zero-per-frame-overhead Scoped `SafeStringBase<char>::vtable[2]`
//      acceleration: only while inside one of the 7 Map Terrain Actor
//      factories, `MapFixed::onCreate`, or the virtual `rfindIndex` caller is
//      `SafeStringBase<char>::vtable[2]` redirected to `kSafeStringAccelHookPc`.
//      Outside those area-load scopes, normal 60 Hz gameplay incurs zero AOT
//      exits. Nested and concurrent scopes use unique per-slot exit PCs
//      (`kScopeExitBasePc + slot * 4`) guarded by a mutex.
//   4. Every accelerated `SafeString` call verifies the object's vtable
//      `assureTerminationImpl` slot: `SafeStringBase` (`bx lr`) and any other
//      `bx lr` override run natively; `BufferedSafeStringBase<char>` performs
//      its exact trailing-NUL write; any unknown overriding vtable falls back
//      cleanly to guest ARM32 execution.

#include "albw_build_signatures.h"
#include "starboard_title_hooks.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>

namespace StarboardTitle {

class AlbwSafeStringAccelerator {
  public:
    // Synthetic hook PCs in [0xFFFF0160 .. 0xFFFF01E4] (disjoint from
    // AlbwRuntimeHooks 0xFFFF0110..0xFFFF0154).
    static constexpr uint32_t kSarcConvertPathHookPc = 0xFFFF0160U;
    static constexpr uint32_t kSafeStringAccelHookPc = 0xFFFF0164U;
    static constexpr uint32_t kScopeEntryBasePc = 0xFFFF0168U;
    static constexpr uint32_t kScopeEntryCount = 9U; // 7 map factories + MapFixed::onCreate + RfindCallerVirtual
    static constexpr uint32_t kScopeExitBasePc = 0xFFFF01A0U;
    static constexpr uint32_t kScopeSlotCount = 16U;
    static constexpr uint32_t kArchiveGetFileHookPc = 0xFFFF01E0U;

    static constexpr int32_t kMaxSafeStringLen = 262144;
    static constexpr uint32_t kArmBxLr = 0xE12FFF1EU;
    static constexpr uint32_t kScopeStateMagic = 0x41535331U; // "ASS1"
    static constexpr uint32_t kScopeStateVersion = 1U;
    static constexpr size_t kScopeStateSize = 4U + 4U + 2U + 2U + kScopeSlotCount * 4U; // 76 bytes

    struct Stats {
        bool SignaturesVerified = false;
        bool SarcSlotAPatched = false;
        bool SarcSlotBPatched = false;
        bool ArchiveGetFileSlotAPatched = false;
        bool ArchiveGetFileSlotBPatched = false;
        uint32_t ScopeHooksPatched = 0U;
        uint64_t ScopeEnters = 0U;
        uint64_t ScopeExits = 0U;
        uint64_t ScopeOverflowPassthroughs = 0U;
        uint64_t ScopeWriteFallbackHits = 0U;
        uint64_t SarcConvertPathHits = 0U;
        uint64_t SarcConvertPathFallbacks = 0U;
        uint64_t ArchiveGetFileHits = 0U;
        uint64_t ArchiveGetFileFallbacks = 0U;
        uint64_t SlitScannerHits = 0U;
        uint64_t BeforeAfterScannerHits = 0U;
        uint64_t AreaTableScannerHits = 0U;
        uint64_t MapFieldIncludeHits = 0U;
        uint64_t RfindIndexHits = 0U;
        uint64_t IncludeHits = 0U;
        uint64_t FindIndexHits = 0U;
        uint64_t IsEqualHits = 0U;
        uint64_t ComparenHits = 0U;
        uint64_t AssurePassthroughs = 0U;
        uint64_t OverrideFallbacks = 0U;
    };

    AlbwSafeStringAccelerator() noexcept = default;

    [[nodiscard]] static constexpr bool HandlesPc(uint32_t pc) noexcept {
        if (pc == kSarcConvertPathHookPc || pc == kSafeStringAccelHookPc ||
            pc == kArchiveGetFileHookPc) {
            return true;
        }
        if (pc >= kScopeEntryBasePc && pc < kScopeEntryBasePc + kScopeEntryCount * 4U &&
            ((pc - kScopeEntryBasePc) & 3U) == 0U) {
            return true;
        }
        if (pc >= kScopeExitBasePc && pc < kScopeExitBasePc + kScopeSlotCount * 4U &&
            ((pc - kScopeExitBasePc) & 3U) == 0U) {
            return true;
        }
        return false;
    }

    [[nodiscard]] bool HasPatchedHooks() const noexcept {
        return mSarcSlotAPatched.load(std::memory_order_relaxed) ||
               mSarcSlotBPatched.load(std::memory_order_relaxed) ||
               mArchiveGetFileSlotAPatched.load(std::memory_order_relaxed) ||
               mArchiveGetFileSlotBPatched.load(std::memory_order_relaxed) ||
               mScopeHooksPatched.load(std::memory_order_relaxed) > 0U;
    }

    [[nodiscard]] bool IsVerified() const noexcept {
        return mSignaturesVerified.load(std::memory_order_acquire);
    }

    [[nodiscard]] uint32_t ActiveScopeCount() const noexcept {
        return mScopeActiveCount.load(std::memory_order_acquire);
    }

    [[nodiscard]] Stats GetStats() const noexcept {
        Stats s{};
        s.SignaturesVerified = mSignaturesVerified.load(std::memory_order_relaxed);
        s.SarcSlotAPatched = mSarcSlotAPatched.load(std::memory_order_relaxed);
        s.SarcSlotBPatched = mSarcSlotBPatched.load(std::memory_order_relaxed);
        s.ArchiveGetFileSlotAPatched = mArchiveGetFileSlotAPatched.load(std::memory_order_relaxed);
        s.ArchiveGetFileSlotBPatched = mArchiveGetFileSlotBPatched.load(std::memory_order_relaxed);
        s.ScopeHooksPatched = mScopeHooksPatched.load(std::memory_order_relaxed);
        s.ScopeEnters = mScopeEnters.load(std::memory_order_relaxed);
        s.ScopeExits = mScopeExits.load(std::memory_order_relaxed);
        s.ScopeOverflowPassthroughs = mScopeOverflowPassthroughs.load(std::memory_order_relaxed);
        s.ScopeWriteFallbackHits = mScopeWriteFallbackHits.load(std::memory_order_relaxed);
        s.SarcConvertPathHits = mSarcConvertPathHits.load(std::memory_order_relaxed);
        s.SarcConvertPathFallbacks = mSarcConvertPathFallbacks.load(std::memory_order_relaxed);
        s.ArchiveGetFileHits = mArchiveGetFileHits.load(std::memory_order_relaxed);
        s.ArchiveGetFileFallbacks = mArchiveGetFileFallbacks.load(std::memory_order_relaxed);
        s.SlitScannerHits = mSlitScannerHits.load(std::memory_order_relaxed);
        s.BeforeAfterScannerHits = mBeforeAfterScannerHits.load(std::memory_order_relaxed);
        s.AreaTableScannerHits = mAreaTableScannerHits.load(std::memory_order_relaxed);
        s.MapFieldIncludeHits = mMapFieldIncludeHits.load(std::memory_order_relaxed);
        s.RfindIndexHits = mRfindIndexHits.load(std::memory_order_relaxed);
        s.IncludeHits = mIncludeHits.load(std::memory_order_relaxed);
        s.FindIndexHits = mFindIndexHits.load(std::memory_order_relaxed);
        s.IsEqualHits = mIsEqualHits.load(std::memory_order_relaxed);
        s.ComparenHits = mComparenHits.load(std::memory_order_relaxed);
        s.AssurePassthroughs = mAssurePassthroughs.load(std::memory_order_relaxed);
        s.OverrideFallbacks = mOverrideFallbacks.load(std::memory_order_relaxed);
        return s;
    }

    [[nodiscard]] size_t SaveScopeState(uint8_t* out, size_t capacity) const noexcept {
        std::lock_guard<std::mutex> lock(mScopeMutex);
        uint16_t inUseMask = 0U;
        uint16_t activeCount = 0U;
        for (uint32_t i = 0U; i < kScopeSlotCount; ++i) {
            if (mScopeSlots[i].InUse) {
                inUseMask = static_cast<uint16_t>(inUseMask | (1U << i));
                ++activeCount;
            }
        }
        if (activeCount == 0U || out == nullptr || capacity < kScopeStateSize) {
            return 0U;
        }
        StarboardCtr::WriteLe32(out + 0U, kScopeStateMagic);
        StarboardCtr::WriteLe32(out + 4U, kScopeStateVersion);
        StarboardCtr::WriteLe16(out + 8U, activeCount);
        StarboardCtr::WriteLe16(out + 10U, inUseMask);
        for (uint32_t i = 0U; i < kScopeSlotCount; ++i) {
            StarboardCtr::WriteLe32(out + 12U + i * 4U,
                                    mScopeSlots[i].InUse ? mScopeSlots[i].OrigLr : 0U);
        }
        return kScopeStateSize;
    }

    [[nodiscard]] bool RestoreScopeState(const uint8_t* data, size_t size) noexcept {
        std::lock_guard<std::mutex> lock(mScopeMutex);
        mScopeSlots = {};
        mScopeActiveCount.store(0U, std::memory_order_release);
        if (data == nullptr || size != kScopeStateSize) {
            return false;
        }
        const uint32_t magic = StarboardCtr::ReadLe32(data + 0U);
        const uint32_t version = StarboardCtr::ReadLe32(data + 4U);
        const uint16_t activeCount = StarboardCtr::ReadLe16(data + 8U);
        const uint16_t inUseMask = StarboardCtr::ReadLe16(data + 10U);
        if (magic != kScopeStateMagic || version != kScopeStateVersion) {
            return false;
        }
        uint16_t maskCount = 0U;
        std::array<ScopeSlot, kScopeSlotCount> parsed{};
        for (uint32_t i = 0U; i < kScopeSlotCount; ++i) {
            const bool inUse = ((inUseMask & (1U << i)) != 0U);
            const uint32_t origLr = StarboardCtr::ReadLe32(data + 12U + i * 4U);
            if (inUse) {
                if (origLr == 0U) {
                    return false;
                }
                parsed[i].InUse = true;
                parsed[i].OrigLr = origLr;
                ++maskCount;
            }
        }
        if (maskCount != activeCount || activeCount > kScopeSlotCount) {
            return false;
        }
        mScopeSlots = parsed;
        mScopeActiveCount.store(activeCount, std::memory_order_release);
        return true;
    }

    void NoteStateRestored() noexcept {
        std::lock_guard<std::mutex> lock(mScopeMutex);
        mScopeSlots = {};
        mScopeActiveCount.store(0U, std::memory_order_release);
        mVerificationSettled.store(false, std::memory_order_release);
        mSignaturesVerified.store(false, std::memory_order_release);
        mSarcSlotAPatched.store(false, std::memory_order_release);
        mSarcSlotBPatched.store(false, std::memory_order_release);
        mArchiveGetFileSlotAPatched.store(false, std::memory_order_release);
        mArchiveGetFileSlotBPatched.store(false, std::memory_order_release);
        mScopeHooksPatched.store(0U, std::memory_order_release);
        mMapFixedPatched = {};
        mMapFactoryPatched = {};
        mRfindCallerPatched = false;
        mHostWriteContext = nullptr;
        mHostWriteBytesFn = nullptr;
    }

    template <typename Memory>
    bool EnsureVerified(Memory& memory, const AlbwBuildInfo& build) noexcept {
        if (mVerificationSettled.load(std::memory_order_acquire)) {
            return mSignaturesVerified.load(std::memory_order_acquire);
        }
        std::lock_guard<std::mutex> lock(mScopeMutex);
        if (mVerificationSettled.load(std::memory_order_relaxed)) {
            return mSignaturesVerified.load(std::memory_order_relaxed);
        }
        if (!HasCompleteBuildFields(build)) {
            mSignaturesVerified.store(false, std::memory_order_release);
            mVerificationSettled.store(true, std::memory_order_release);
            return false;
        }
        bool anyUnmapped = false;
        const bool ok = VerifyInstructionFingerprints(memory, build, anyUnmapped);
        if (anyUnmapped) {
            return false;
        }
        mSignaturesVerified.store(ok, std::memory_order_release);
        mVerificationSettled.store(true, std::memory_order_release);
        std::fprintf(stderr, "ALBW_SAFESTRING_ACCEL verified=%d region=%s\n",
                     ok ? 1 : 0, AlbwBuildRegionName(build.Region));
        return ok;
    }

    template <typename Memory>
    void SyncPatches(Memory& memory, const AlbwBuildInfo& build, uint64_t* patchWrites) noexcept {
        if (!EnsureVerified(memory, build)) {
            return;
        }

        std::lock_guard<std::mutex> lock(mScopeMutex);

        // Capture the host-writable TitleCheatMemory callback (backed by
        // NativeA32Memory::WriteHostBytes on Switch/desktop) so scoped
        // .rodata vtable slot toggles in ExecuteScopeEntry/ExecuteScopeExit
        // succeed even when ExecuteLibraryNative passes a MemoryBus view that
        // enforces read-only .rodata permissions.
        if constexpr (std::is_same_v<std::remove_cvref_t<Memory>, StarboardCtr::TitleCheatMemory>) {
            if (memory.WriteHostBytesFn != nullptr && memory.Context != nullptr) {
                mHostWriteContext = memory.Context;
                mHostWriteBytesFn = memory.WriteHostBytesFn;
            }
        }

        // 1. Always-on SarcArchive::convertPathToEntryID and Archive::getFile
        //    vtable hooks (2 slots each).
        bool sarcA = mSarcSlotAPatched.load(std::memory_order_relaxed);
        bool sarcB = mSarcSlotBPatched.load(std::memory_order_relaxed);
        SyncOneSlot(memory, build.SarcConvertPathSlotA, build.SarcConvertPathPc,
                    kSarcConvertPathHookPc, true, sarcA, patchWrites);
        SyncOneSlot(memory, build.SarcConvertPathSlotB, build.SarcConvertPathPc,
                    kSarcConvertPathHookPc, true, sarcB, patchWrites);
        mSarcSlotAPatched.store(sarcA, std::memory_order_relaxed);
        mSarcSlotBPatched.store(sarcB, std::memory_order_relaxed);

        bool archA = mArchiveGetFileSlotAPatched.load(std::memory_order_relaxed);
        bool archB = mArchiveGetFileSlotBPatched.load(std::memory_order_relaxed);
        SyncOneSlot(memory, build.ArchiveGetFileSlotA, build.ArchiveGetFilePc,
                    kArchiveGetFileHookPc, true, archA, patchWrites);
        SyncOneSlot(memory, build.ArchiveGetFileSlotB, build.ArchiveGetFilePc,
                    kArchiveGetFileHookPc, true, archB, patchWrites);
        mArchiveGetFileSlotAPatched.store(archA, std::memory_order_relaxed);
        mArchiveGetFileSlotBPatched.store(archB, std::memory_order_relaxed);

        // 2. Scope entry hooks: 7 Map Actor factories (.bss, automatically skipped
        //    until static constructors write the expected factory PCs),
        //    4 MapFixed::onCreate vtable slots, and 1 RfindCallerVirtual slot.
        uint32_t patchedScopeHooks = 0U;
        for (size_t i = 0U; i < build.MapFactorySlots.size(); ++i) {
            const uint32_t hookPc = kScopeEntryBasePc + static_cast<uint32_t>(i) * 4U;
            SyncOneSlot(memory, build.MapFactorySlots[i], build.MapFactoryOrigPcs[i],
                        hookPc, true, mMapFactoryPatched[i], patchWrites);
            if (mMapFactoryPatched[i]) {
                ++patchedScopeHooks;
            }
        }
        const uint32_t mapFixedHookPc = kScopeEntryBasePc + 7U * 4U;
        for (size_t i = 0U; i < build.MapFixedOnCreateSlots.size(); ++i) {
            SyncOneSlot(memory, build.MapFixedOnCreateSlots[i], build.MapFixedOnCreatePc,
                        mapFixedHookPc, true, mMapFixedPatched[i], patchWrites);
            if (mMapFixedPatched[i]) {
                ++patchedScopeHooks;
            }
        }
        const uint32_t rfindVirtHookPc = kScopeEntryBasePc + 8U * 4U;
        SyncOneSlot(memory, build.RfindCallerVirtualSlot, build.RfindCallerVirtualPc,
                    rfindVirtHookPc, true, mRfindCallerPatched, patchWrites);
        if (mRfindCallerPatched) {
            ++patchedScopeHooks;
        }
        mScopeHooksPatched.store(patchedScopeHooks, std::memory_order_relaxed);

        // 3. Reconcile SafeStringBase<char>::vtable[2]: outside an active scope
        //    (including immediately after restoring a legacy or idle savestate),
        //    ensure the slot holds the native `bx lr` address so normal 60 Hz
        //    gameplay has zero AOT-exit overhead. When restored mid-scope
        //    (mScopeActiveCount > 0), keep or restore the scoped accelerator
        //    hook PC intact until ExecuteScopeExit drains mScopeActiveCount to 0.
        if (memory.IsMapped(build.SafeStringBaseAssureSlot, 4U)) {
            const uint32_t activeCount = mScopeActiveCount.load(std::memory_order_acquire);
            const uint32_t wantPc = (activeCount > 0U)
                                        ? kSafeStringAccelHookPc
                                        : build.SafeStringBaseAssurePc;
            uint32_t cur = 0U;
            if (ReadU32(memory, build.SafeStringBaseAssureSlot, cur) &&
                cur != wantPc &&
                (cur == build.SafeStringBaseAssurePc || cur == kSafeStringAccelHookPc)) {
                if (WriteRoU32(memory, build.SafeStringBaseAssureSlot, wantPc) &&
                    patchWrites != nullptr) {
                    ++(*patchWrites);
                }
            }
        }
    }

    template <typename GuestState, typename Memory>
    bool ExecuteHook(uint32_t pc, GuestState& state, Memory& memory,
                     const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        if (!HandlesPc(pc)) {
            return false;
        }
        if (!EnsureVerified(memory, build)) {
            // Even if a savestate somehow entered a synthetic PC while
            // unverified, fail safely if we know the original target.
            return false;
        }

        if (pc == kSarcConvertPathHookPc) {
            return ExecuteSarcConvertPath(state, memory, build, nextPc);
        }
        if (pc == kArchiveGetFileHookPc) {
            return ExecuteArchiveGetFile(state, memory, build, nextPc);
        }
        if (pc == kSafeStringAccelHookPc) {
            return ExecuteSafeStringAccel(state, memory, build, nextPc);
        }
        if (pc >= kScopeEntryBasePc && pc < kScopeEntryBasePc + kScopeEntryCount * 4U) {
            const uint32_t entryIdx = (pc - kScopeEntryBasePc) >> 2U;
            return ExecuteScopeEntry(entryIdx, state, memory, build, nextPc);
        }
        if (pc >= kScopeExitBasePc && pc < kScopeExitBasePc + kScopeSlotCount * 4U) {
            const uint32_t slotIdx = (pc - kScopeExitBasePc) >> 2U;
            return ExecuteScopeExit(slotIdx, state, memory, build, nextPc);
        }
        return false;
    }

  private:
    struct ScopeSlot {
        bool InUse = false;
        uint32_t OrigLr = 0U;
    };

    struct FingerprintEntry {
        uint32_t Addr = 0U;
        uint32_t ExpectedWord = 0U;
    };

    template <typename Memory>
    [[nodiscard]] static bool ReadU8(Memory& memory, uint32_t addr, uint8_t& out) noexcept {
        return memory.Read8(addr, &out);
    }

    template <typename Memory>
    [[nodiscard]] static bool ReadU16(Memory& memory, uint32_t addr, uint16_t& out) noexcept {
        return memory.Read16(addr, &out);
    }

    template <typename Memory>
    [[nodiscard]] static bool ReadU32(Memory& memory, uint32_t addr, uint32_t& out) noexcept {
        return memory.Read32(addr, &out);
    }

    template <typename Memory>
    [[nodiscard]] static bool WriteU8(Memory& memory, uint32_t addr, uint8_t value) noexcept {
        return memory.Write8(addr, value);
    }

    template <typename Memory>
    [[nodiscard]] static bool WriteU32(Memory& memory, uint32_t addr, uint32_t value) noexcept {
        return memory.Write32(addr, value);
    }

    // Write a 32-bit word into read-only .rodata (SafeStringBase<char>::vtable[2]).
    // Must be called with mScopeMutex held. Uses WriteGuestU32Host first; if a
    // MemoryBus-backed TitleCheatMemory rejects the .rodata write, falls back to
    // the NativeA32Memory host-write callback captured in SyncPatches and verifies
    // the write via readback through the active memory view.
    template <typename Memory>
    [[nodiscard]] bool WriteRoU32(Memory& memory, uint32_t addr, uint32_t value) const noexcept {
        if (StarboardCtr::WriteGuestU32Host(memory, addr, value)) {
            uint32_t rb = 0U;
            if (ReadU32(memory, addr, rb) && rb == value) {
                return true;
            }
        }
        if constexpr (std::is_same_v<std::remove_cvref_t<Memory>, StarboardCtr::TitleCheatMemory>) {
            if (mHostWriteBytesFn != nullptr && mHostWriteContext != nullptr &&
                (mHostWriteBytesFn != memory.WriteHostBytesFn ||
                 mHostWriteContext != memory.Context)) {
                std::array<uint8_t, 4U> bytes{};
                StarboardCtr::WriteLe32(bytes.data(), value);
                if (mHostWriteBytesFn(mHostWriteContext, addr, std::span<const uint8_t>(bytes))) {
                    uint32_t rb = 0U;
                    if (ReadU32(memory, addr, rb) && rb == value) {
                        mScopeWriteFallbackHits.fetch_add(1U, std::memory_order_relaxed);
                        return true;
                    }
                }
            }
        }
        return false;
    }

    template <typename GuestState>
    static bool Branch(GuestState& state, uint32_t* nextPc, uint32_t targetPc) noexcept {
        state.r[15] = targetPc;
        if (nextPc != nullptr) {
            *nextPc = targetPc;
        }
        return true;
    }

    template <typename Memory>
    static void SyncOneSlot(Memory& memory, uint32_t slotAddr, uint32_t origPc,
                            uint32_t hookPc, bool wantHook, bool& patchedFlag,
                            uint64_t* patchWrites) noexcept {
        if (slotAddr == 0U || origPc == 0U || !memory.IsMapped(slotAddr, 4U)) {
            patchedFlag = false;
            return;
        }
        (void)StarboardCtr::SyncVtableSlot(
            memory, StarboardCtr::VtableSlotSpec{slotAddr, origPc, hookPc},
            wantHook, patchedFlag, patchWrites);
    }

    [[nodiscard]] static constexpr bool HasCompleteBuildFields(const AlbwBuildInfo& b) noexcept {
        if (b.SafeStringBaseVtable == 0U || b.SafeStringBaseAssureSlot == 0U ||
            b.SafeStringBaseAssurePc == 0U || b.BufferedSafeStringAssurePc == 0U ||
            b.SafeStringRfindIndexPc == 0U || b.SafeStringIncludePc == 0U ||
            b.SafeStringFindIndexPc == 0U || b.SafeStringIsEqualPc == 0U ||
            b.SafeStringComparenPc == 0U || b.SarcConvertPathSlotA == 0U ||
            b.SarcConvertPathSlotB == 0U || b.SarcConvertPathPc == 0U ||
            b.SlitScannerPc == 0U || b.BeforeAfterScannerPc == 0U ||
            b.BeforeAfterBeforeObj == 0U || b.BeforeAfterAfterObj == 0U ||
            b.AreaTableScannerPc == 0U || b.AreaTableAddr == 0U ||
            b.MapFieldIncludeBlxPc == 0U || b.MapFixedOnCreatePc == 0U ||
            b.RfindCallerVirtualSlot == 0U || b.RfindCallerVirtualPc == 0U ||
            b.ArchiveGetFileSlotA == 0U || b.ArchiveGetFileSlotB == 0U ||
            b.ArchiveGetFilePc == 0U) {
            return false;
        }
        for (uint32_t s : b.MapFixedOnCreateSlots) {
            if (s == 0U) return false;
        }
        for (size_t i = 0U; i < b.MapFactorySlots.size(); ++i) {
            if (b.MapFactorySlots[i] == 0U || b.MapFactoryOrigPcs[i] == 0U) return false;
        }
        return true;
    }

    template <typename Memory>
    [[nodiscard]] static bool VerifyInstructionFingerprints(
        Memory& memory, const AlbwBuildInfo& b, bool& anyUnmapped) noexcept {
        anyUnmapped = false;
        const std::array<FingerprintEntry, 80> checks{{
            // SafeStringBase<char>::assureTerminationImpl
            {b.SafeStringBaseAssurePc + 0x00U, kArmBxLr},
            // BufferedSafeStringBase<char>::assureTerminationImpl (exact 6 words)
            {b.BufferedSafeStringAssurePc + 0x00U, 0xE2800004U},
            {b.BufferedSafeStringAssurePc + 0x04U, 0xE3A01000U},
            {b.BufferedSafeStringAssurePc + 0x08U, 0xE8900005U},
            {b.BufferedSafeStringAssurePc + 0x0CU, 0xE2400001U},
            {b.BufferedSafeStringAssurePc + 0x10U, 0xE7C21000U},
            {b.BufferedSafeStringAssurePc + 0x14U, kArmBxLr},
            // SafeStringBase<char>::rfindIndex
            {b.SafeStringRfindIndexPc + 0x00U, 0xE92D47F0U},
            {b.SafeStringRfindIndexPc + 0x04U, 0xE1A04001U},
            {b.SafeStringRfindIndexPc + 0x08U, 0xE24DD008U},
            {b.SafeStringRfindIndexPc + 0x1CU, 0xE12FFF31U},
            {b.SafeStringRfindIndexPc + 0xC8U, 0xE12FFF31U},
            // SafeStringBase<char>::include
            {b.SafeStringIncludePc + 0x00U, 0xE92D4FF0U},
            {b.SafeStringIncludePc + 0x04U, 0xE1A04001U},
            {b.SafeStringIncludePc + 0x08U, 0xE24DD00CU},
            {b.SafeStringIncludePc + 0x1CU, 0xE12FFF31U},
            {b.SafeStringIncludePc + 0xC4U, 0xE12FFF31U},
            // SafeStringBase<char>::findIndex
            {b.SafeStringFindIndexPc + 0x00U, 0xE92D4FF0U},
            {b.SafeStringFindIndexPc + 0x04U, 0xE1A04001U},
            {b.SafeStringFindIndexPc + 0x08U, 0xE24DD00CU},
            {b.SafeStringFindIndexPc + 0x1CU, 0xE12FFF31U},
            {b.SafeStringFindIndexPc + 0xC8U, 0xE12FFF31U},
            // SafeStringBase<char>::isEqual
            {b.SafeStringIsEqualPc + 0x00U, 0xE92D4070U},
            {b.SafeStringIsEqualPc + 0x04U, 0xE1A04000U},
            {b.SafeStringIsEqualPc + 0x08U, 0xE5900000U},
            {b.SafeStringIsEqualPc + 0x18U, 0xE12FFF31U},
            {b.SafeStringIsEqualPc + 0x3CU, 0xE12FFF31U},
            // SafeStringBase<char>::comparen
            {b.SafeStringComparenPc + 0x00U, 0xE92D41F0U},
            {b.SafeStringComparenPc + 0x04U, 0xE1A05000U},
            {b.SafeStringComparenPc + 0x08U, 0xE1A06001U},
            {b.SafeStringComparenPc + 0x1CU, 0xE12FFF31U},
            {b.SafeStringComparenPc + 0x40U, 0xE12FFF31U},
            // SarcArchive::convertPathToEntryID
            {b.SarcConvertPathPc + 0x00U, 0xE92D4FF0U},
            {b.SarcConvertPathPc + 0x04U, 0xE1A04000U},
            {b.SarcConvertPathPc + 0x08U, 0xE1A07001U},
            {b.SarcConvertPathPc + 0x0CU, 0xE24DD00CU},
            // SlitScanner
            {b.SlitScannerPc + 0x00U, 0xE92D4FF1U},
            {b.SlitScannerPc + 0x04U, 0xE24DD010U},
            {b.SlitScannerPc + 0x08U, 0xE3A06000U},
            {b.SlitScannerPc + 0x64U, 0xE12FFF31U},
            {b.SlitScannerPc + 0x1F8U, 0xE59D0010U},
            {b.SlitScannerPc + 0x2ECU, 0xE59D0008U},
            // BeforeAfterScanner
            {b.BeforeAfterScannerPc + 0x00U, 0xE92D4FF7U},
            {b.BeforeAfterScannerPc + 0x04U, 0xE24DD018U},
            {b.BeforeAfterScannerPc + 0x08U, 0xE59F5390U},
            {b.BeforeAfterScannerPc + 0xD4U, 0xE12FFF31U},
            {b.BeforeAfterScannerPc + 0x220U, 0xE59D0020U},
            {b.BeforeAfterScannerPc + 0x3D4U, 0xE3760001U},
            // AreaTableScanner
            {b.AreaTableScannerPc + 0x00U, 0xE92D4FF0U},
            {b.AreaTableScannerPc + 0x04U, 0xE24DD014U},
            {b.AreaTableScannerPc + 0x08U, 0xE1A0A000U},
            {b.AreaTableScannerPc + 0x74U, 0xE12FFF31U},
            {b.AreaTableScannerPc + 0xB4U, 0xE12FFF31U},
            {b.AreaTableScannerPc + 0x118U, 0xE12FFF31U},
            // MapField inlined include blx
            {b.MapFieldIncludeBlxPc - 0x08U, 0xE58D107CU},
            {b.MapFieldIncludeBlxPc - 0x04U, 0xE5981008U},
            {b.MapFieldIncludeBlxPc + 0x00U, 0xE12FFF31U},
            {b.MapFieldIncludeBlxPc + 0x04U, 0xE59D1078U},
            {b.MapFieldIncludeBlxPc + 0xC8U, 0xE3500000U},
            // MapFixed::onCreate & RfindCallerVirtual prologues
            {b.MapFixedOnCreatePc + 0x00U, 0xE92D41F0U},
            {b.MapFixedOnCreatePc + 0x04U, 0xE1A04000U},
            {b.MapFixedOnCreatePc + 0x08U, 0xE1A08001U},
            {b.RfindCallerVirtualPc + 0x00U, 0xE92D41F0U},
            {b.RfindCallerVirtualPc + 0x04U, 0xE24DD068U},
            {b.RfindCallerVirtualPc + 0x08U, 0xE59000F0U},
            // Map actor factory prologues (representative subset + checked below)
            {b.MapFactoryOrigPcs[0], 0xE92D4010U},
            {b.MapFactoryOrigPcs[1], 0xE92D41F0U},
            {b.MapFactoryOrigPcs[4], 0xE92D4070U},
            // Archive::getFile exact 12-word prologue (identical across EU/NA/JP/KR/TW)
            {b.ArchiveGetFilePc + 0x00U, 0xE92D40F0U},
            {b.ArchiveGetFilePc + 0x04U, 0xE24DDF47U},
            {b.ArchiveGetFilePc + 0x08U, 0xE1A04003U},
            {b.ArchiveGetFilePc + 0x0CU, 0xE1A07C41U},
            {b.ArchiveGetFilePc + 0x10U, 0xE1A03841U},
            {b.ArchiveGetFilePc + 0x14U, 0xE5CD7110U},
            {b.ArchiveGetFilePc + 0x18U, 0xE1A0C441U},
            {b.ArchiveGetFilePc + 0x1CU, 0xE5CD3111U},
            {b.ArchiveGetFilePc + 0x20U, 0xE3A06000U},
            {b.ArchiveGetFilePc + 0x24U, 0xE5CDC112U},
            {b.ArchiveGetFilePc + 0x28U, 0xE2805004U},
            {b.ArchiveGetFilePc + 0x2CU, 0xE5CD1113U},
        }};

        for (const FingerprintEntry& e : checks) {
            if (!memory.IsMapped(e.Addr, 4U)) {
                anyUnmapped = true;
                return false;
            }
            uint32_t word = 0U;
            if (!ReadU32(memory, e.Addr, word)) {
                anyUnmapped = true;
                return false;
            }
            if (word != e.ExpectedWord) {
                return false;
            }
        }
        // Check remaining 4 factory prologues (MapDungeon, MapLoruleCastle, MapPartsFixed, MapSagesPlace).
        constexpr std::array<size_t, 4> kOtherFactoryIndices{{2U, 3U, 5U, 6U}};
        for (size_t idx : kOtherFactoryIndices) {
            const uint32_t addr = b.MapFactoryOrigPcs[idx];
            if (!memory.IsMapped(addr, 4U)) {
                anyUnmapped = true;
                return false;
            }
            uint32_t word = 0U;
            if (!ReadU32(memory, addr, word)) {
                anyUnmapped = true;
                return false;
            }
            if (word != 0xE92D4010U) {
                return false;
            }
        }
        // Verify SafeStringBase<char>::vtable[2] slot itself holds expected PC.
        if (!memory.IsMapped(b.SafeStringBaseAssureSlot, 4U)) {
            anyUnmapped = true;
            return false;
        }
        uint32_t slotWord = 0U;
        if (!ReadU32(memory, b.SafeStringBaseAssureSlot, slotWord)) {
            anyUnmapped = true;
            return false;
        }
        if (slotWord != b.SafeStringBaseAssurePc && slotWord != kSafeStringAccelHookPc) {
            return false;
        }
        return true;
    }

    // Verify and execute `strObj->assureTerminationImpl()` natively when the
    // object's vtable slot[2] is a verified `bx lr` or `BufferedSafeStringBase<char>`.
    // Returns false if any read fails or if an unknown subclass overrides
    // `assureTerminationImpl` (caller must fall back to guest code).
    template <typename Memory>
    [[nodiscard]] static bool AssureSafeStringTermination(
        Memory& memory, const AlbwBuildInfo& build, uint32_t strObjAddr) noexcept {
        if (strObjAddr == 0U || (strObjAddr & 3U) != 0U) {
            return false;
        }
        uint32_t vtable = 0U;
        if (!ReadU32(memory, strObjAddr, vtable) || vtable == 0U || (vtable & 3U) != 0U) {
            return false;
        }
        uint32_t slot2 = 0U;
        if (!ReadU32(memory, vtable + 8U, slot2)) {
            return false;
        }
        if (slot2 == build.SafeStringBaseAssurePc || slot2 == kSafeStringAccelHookPc) {
            return true;
        }
        if (slot2 == build.BufferedSafeStringAssurePc) {
            uint32_t strTop = 0U;
            uint32_t bufSize = 0U;
            if (!ReadU32(memory, strObjAddr + 4U, strTop) ||
                !ReadU32(memory, strObjAddr + 8U, bufSize) ||
                strTop == 0U || bufSize == 0U) {
                return false;
            }
            return WriteU8(memory, strTop + bufSize - 1U, 0U);
        }
        // Accept any other subclass whose vtable[2] in .text is a pure `bx lr`.
        if (StarboardCtr::CodeSegmentMap::IsAddressInRange(
                slot2, build.Segments.TextAddress, build.Segments.TextSize, 4U, 4U)) {
            uint32_t insn = 0U;
            if (ReadU32(memory, slot2, insn) && insn == kArmBxLr) {
                return true;
            }
        }
        return false;
    }

    // Exact match to sead::SafeStringBase<char>::calcLength() (caps at 262144
    // inclusive; if no NUL byte is found in [0..262144], returns length 0).
    template <typename Memory>
    [[nodiscard]] static bool ReadGuestSafeStringBytes(
        Memory& memory, uint32_t cstrAddr, std::string& out) noexcept {
        out.clear();
        if (cstrAddr == 0U) {
            return false;
        }
        for (int32_t i = 0; i <= kMaxSafeStringLen; ++i) {
            uint8_t ch = 0U;
            if (!ReadU8(memory, cstrAddr + static_cast<uint32_t>(i), ch)) {
                return false;
            }
            if (ch == 0U) {
                return true;
            }
            out.push_back(static_cast<char>(ch));
        }
        // Exceeded 262144 bytes without NUL -> guest calcLength returns 0.
        out.clear();
        return true;
    }

    // Exact match to sead::SafeStringBase<char>::isEqual (inclusive 0..262144).
    template <typename Memory>
    [[nodiscard]] static bool IsEqualGuest(
        Memory& memory, uint32_t ptrA, uint32_t ptrB, bool& outEqual) noexcept {
        if (ptrA == ptrB) {
            outEqual = true;
            return true;
        }
        if (ptrA == 0U || ptrB == 0U) {
            return false;
        }
        for (int32_t i = 0; i <= kMaxSafeStringLen; ++i) {
            uint8_t a = 0U;
            uint8_t b = 0U;
            if (!ReadU8(memory, ptrA + static_cast<uint32_t>(i), a) ||
                !ReadU8(memory, ptrB + static_cast<uint32_t>(i), b)) {
                return false;
            }
            if (a != b) {
                outEqual = false;
                return true;
            }
            if (a == 0U) {
                outEqual = true;
                return true;
            }
        }
        outEqual = false;
        return true;
    }

    // Exact match to sead::SafeStringBase<char>::comparen (signed `ldrsb` byte
    // ordering, pointer equality shortcut, clamp n > 262144 -> 262144, n <= 0 -> 0).
    template <typename Memory>
    [[nodiscard]] static bool CompareNGuest(
        Memory& memory, uint32_t ptrA, uint32_t ptrB, int32_t n, int32_t& outCmp) noexcept {
        if (ptrA == ptrB) {
            outCmp = 0;
            return true;
        }
        if (n > kMaxSafeStringLen) {
            n = kMaxSafeStringLen;
        }
        if (n <= 0) {
            outCmp = 0;
            return true;
        }
        if (ptrA == 0U || ptrB == 0U) {
            return false;
        }
        for (int32_t i = 0; i < n; ++i) {
            uint8_t ua = 0U;
            if (!ReadU8(memory, ptrA + static_cast<uint32_t>(i), ua)) {
                return false;
            }
            const int8_t a = static_cast<int8_t>(ua);
            uint8_t ub = 0U;
            if (!ReadU8(memory, ptrB + static_cast<uint32_t>(i), ub)) {
                return false;
            }
            const int8_t b = static_cast<int8_t>(ub);
            if (a == 0 && b == 0) {
                outCmp = 0;
                return true;
            }
            if (a == 0) {
                outCmp = -1;
                return true;
            }
            if (b == 0) {
                outCmp = 1;
                return true;
            }
            if (a < b) {
                outCmp = -1;
                return true;
            }
            if (a > b) {
                outCmp = 1;
                return true;
            }
        }
        outCmp = 0;
        return true;
    }

    // Exact match to guest `getSubmeshName(model, idx)` (0x00584B9C EU).
    template <typename Memory>
    [[nodiscard]] static bool ReadSubmeshNamePtr(
        Memory& memory, uint32_t modelAddr, uint32_t idx,
        uint32_t& outPtr, bool& outIsEmpty) noexcept {
        outPtr = 0U;
        outIsEmpty = false;
        if (modelAddr == 0U) {
            return false;
        }
        uint32_t count = 0U;
        uint32_t arrPtr = 0U;
        uint32_t resWrap = 0U;
        if (!ReadU32(memory, modelAddr + 0x5CU, count) || idx >= count ||
            !ReadU32(memory, modelAddr + 0x64U, arrPtr) || arrPtr == 0U ||
            !ReadU32(memory, modelAddr + 0x50U, resWrap) || resWrap == 0U) {
            return false;
        }
        uint32_t submesh = 0U;
        uint32_t obj = 0U;
        uint32_t resModel = 0U;
        uint16_t nameIdx = 0U;
        uint16_t nameCount = 0U;
        if (!ReadU32(memory, arrPtr + idx * 4U, submesh) || submesh == 0U ||
            !ReadU32(memory, submesh + 0x90U, obj) || obj == 0U ||
            !ReadU32(memory, resWrap + 0x08U, resModel) || resModel == 0U ||
            !ReadU16(memory, obj + 0x04U, nameIdx) ||
            !ReadU16(memory, resModel + 0x88U, nameCount)) {
            return false;
        }
        if (static_cast<int32_t>(nameCount) <= static_cast<int32_t>(nameIdx)) {
            outIsEmpty = true;
            return true;
        }
        uint32_t tablePtr = 0U;
        if (!ReadU32(memory, resModel + 0x8CU, tablePtr) || tablePtr == 0U) {
            return false;
        }
        const uint32_t entryOffset = 20U + static_cast<uint32_t>(nameIdx) * 12U;
        return ReadU32(memory, tablePtr + entryOffset, outPtr) && outPtr != 0U;
    }

    template <typename GuestState, typename Memory>
    [[nodiscard]] static bool PopCalleeRegsAndReturn(
        GuestState& state, Memory& memory, uint32_t* nextPc,
        uint32_t localBytes, uint32_t firstReg, uint32_t lastReg) noexcept {
        const uint32_t base = state.r[13] + localBytes;
        std::array<uint32_t, 12> saved{};
        const uint32_t count = (lastReg - firstReg) + 1U;
        for (uint32_t i = 0U; i < count; ++i) {
            if (!ReadU32(memory, base + i * 4U, saved[i])) {
                return false;
            }
        }
        uint32_t retPc = 0U;
        if (!ReadU32(memory, base + count * 4U, retPc)) {
            return false;
        }
        for (uint32_t i = 0U; i < count; ++i) {
            state.r[firstReg + i] = saved[i];
        }
        state.r[13] = base + (count + 1U) * 4U;
        return Branch(state, nextPc, retPc);
    }

    [[nodiscard]] static uint32_t OrigPcForScopeEntry(
        const AlbwBuildInfo& build, uint32_t entryIdx) noexcept {
        if (entryIdx < build.MapFactoryOrigPcs.size()) {
            return build.MapFactoryOrigPcs[entryIdx];
        }
        if (entryIdx == 7U) {
            return build.MapFixedOnCreatePc;
        }
        if (entryIdx == 8U) {
            return build.RfindCallerVirtualPc;
        }
        return 0U;
    }

    template <typename GuestState, typename Memory>
    bool ExecuteScopeEntry(uint32_t entryIdx, GuestState& state, Memory& memory,
                           const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t origPc = OrigPcForScopeEntry(build, entryIdx);
        if (origPc == 0U) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mScopeMutex);
        uint32_t freeSlot = kScopeSlotCount;
        for (uint32_t i = 0U; i < kScopeSlotCount; ++i) {
            if (!mScopeSlots[i].InUse) {
                freeSlot = i;
                break;
            }
        }
        if (freeSlot >= kScopeSlotCount) {
            mScopeOverflowPassthroughs.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, origPc);
        }
        const uint32_t prevActive = mScopeActiveCount.load(std::memory_order_relaxed);
        if (prevActive == 0U) {
            uint32_t curSlot = 0U;
            if (!ReadU32(memory, build.SafeStringBaseAssureSlot, curSlot) ||
                (curSlot != build.SafeStringBaseAssurePc && curSlot != kSafeStringAccelHookPc) ||
                !WriteRoU32(memory, build.SafeStringBaseAssureSlot, kSafeStringAccelHookPc)) {
                mScopeOverflowPassthroughs.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, origPc);
            }
        }
        mScopeSlots[freeSlot].InUse = true;
        mScopeSlots[freeSlot].OrigLr = state.r[14];
        mScopeActiveCount.store(prevActive + 1U, std::memory_order_release);
        mScopeEnters.fetch_add(1U, std::memory_order_relaxed);
        state.r[14] = kScopeExitBasePc + freeSlot * 4U;
        return Branch(state, nextPc, origPc);
    }

    template <typename GuestState, typename Memory>
    bool ExecuteScopeExit(uint32_t slotIdx, GuestState& state, Memory& memory,
                          const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        if (slotIdx >= kScopeSlotCount) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mScopeMutex);
        if (!mScopeSlots[slotIdx].InUse) {
            return false;
        }
        const uint32_t origLr = mScopeSlots[slotIdx].OrigLr;
        mScopeSlots[slotIdx].InUse = false;
        mScopeSlots[slotIdx].OrigLr = 0U;
        uint32_t curActive = mScopeActiveCount.load(std::memory_order_relaxed);
        if (curActive > 0U) {
            --curActive;
            mScopeActiveCount.store(curActive, std::memory_order_release);
        }
        if (curActive == 0U) {
            (void)WriteRoU32(memory, build.SafeStringBaseAssureSlot, build.SafeStringBaseAssurePc);
        }
        mScopeExits.fetch_add(1U, std::memory_order_relaxed);
        return Branch(state, nextPc, origLr);
    }

    // Direct vtable hook for `Archive::getFile(this, type4cc, name, outSize)`
    // (EU 0x003FF0B8 / NA 0x003FF0D8 / JP 0x00400488 / KR 0x003FF3B8 / TW 0x003FF200).
    // Formats `<prefix>/<type4cc>/<name>` (or `<type4cc>/<name>` when inline
    // prefix at `this+0x3C` is "."), hashes and binary-searches embedded
    // `SarcArchiveRes` at `this+4`, and returns `dataBase + dataStart` while
    // updating `*outSize` identically to guest ARM32.
    template <typename GuestState, typename Memory>
    bool ExecuteArchiveGetFile(GuestState& state, Memory& memory,
                               const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const auto fallbackGuest = [&]() noexcept -> bool {
            mArchiveGetFileFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, build.ArchiveGetFilePc);
        };

        const uint32_t archiveThis = state.r[0];
        const uint32_t type4cc = state.r[1];
        const uint32_t nameCstr = state.r[2];
        const uint32_t outSizePtr = state.r[3];
        if (archiveThis == 0U || nameCstr == 0U) {
            return fallbackGuest();
        }

        const uint32_t sarcRes = archiveThis + 4U;
        uint32_t sfatHdr = 0U;
        uint32_t hashKey = 0U;
        uint32_t sfntBase = 0U;
        uint32_t entryCountRaw = 0U;
        uint32_t entriesBase = 0U;
        uint32_t dataBase = 0U;
        if (!ReadU32(memory, sarcRes + 0x04U, sfatHdr) || sfatHdr == 0U ||
            !ReadU32(memory, sfatHdr + 0x08U, hashKey) ||
            !ReadU32(memory, sarcRes + 0x08U, sfntBase) ||
            !ReadU32(memory, sarcRes + 0x0CU, entryCountRaw) ||
            !ReadU32(memory, sarcRes + 0x10U, entriesBase) ||
            !ReadU32(memory, sarcRes + 0x14U, dataBase)) {
            return fallbackGuest();
        }
        const int32_t entryCount = static_cast<int32_t>(entryCountRaw);
        if (entryCount <= 0 || entriesBase == 0U) {
            return fallbackGuest();
        }

        char typeBuf[5] = {
            static_cast<char>((type4cc >> 24U) & 0xFFU),
            static_cast<char>((type4cc >> 16U) & 0xFFU),
            static_cast<char>((type4cc >> 8U) & 0xFFU),
            static_cast<char>(type4cc & 0xFFU),
            '\0',
        };
        size_t typeLen = 0U;
        while (typeLen < 4U && typeBuf[typeLen] != '\0') {
            ++typeLen;
        }

        // Read inline prefix at this + 0x3C (bounded to 64 bytes by Archive::mount).
        char prefixBuf[64]{};
        size_t prefixLen = 0U;
        bool prefixTerminated = false;
        for (size_t i = 0U; i < sizeof(prefixBuf); ++i) {
            uint8_t ub = 0U;
            if (!ReadU8(memory, archiveThis + 0x3CU + static_cast<uint32_t>(i), ub)) {
                return fallbackGuest();
            }
            if (ub == 0U) {
                prefixTerminated = true;
                break;
            }
            prefixBuf[prefixLen++] = static_cast<char>(ub);
        }
        if (!prefixTerminated) {
            return fallbackGuest();
        }
        const bool dotPrefix = (prefixLen == 1U && prefixBuf[0] == '.');

        // Read name C-string up to 255 bytes (guest sead::snprintf caps output at 255).
        char nameBuf[256]{};
        size_t nameLen = 0U;
        bool nameTerminated = false;
        for (size_t i = 0U; i < 255U; ++i) {
            uint8_t ub = 0U;
            if (!ReadU8(memory, nameCstr + static_cast<uint32_t>(i), ub)) {
                return fallbackGuest();
            }
            if (ub == 0U) {
                nameTerminated = true;
                break;
            }
            nameBuf[nameLen++] = static_cast<char>(ub);
        }
        if (!nameTerminated) {
            return fallbackGuest();
        }

        const size_t fullLen =
            dotPrefix ? (typeLen + 1U + nameLen) : (prefixLen + 1U + typeLen + 1U + nameLen);
        if (fullLen >= 255U) {
            return fallbackGuest();
        }

        char fullPath[256]{};
        size_t pos = 0U;
        if (!dotPrefix) {
            if (prefixLen > 0U) {
                std::memcpy(fullPath + pos, prefixBuf, prefixLen);
                pos += prefixLen;
            }
            fullPath[pos++] = '/';
        }
        if (typeLen > 0U) {
            std::memcpy(fullPath + pos, typeBuf, typeLen);
            pos += typeLen;
        }
        fullPath[pos++] = '/';
        if (nameLen > 0U) {
            std::memcpy(fullPath + pos, nameBuf, nameLen);
            pos += nameLen;
        }
        fullPath[pos] = '\0';

        // Exact signed-byte hash loop matching 0x003FDB10 (`ldrsb` + `mla`).
        uint32_t hash = 0U;
        for (size_t i = 0U; i < pos; ++i) {
            const uint32_t signedChar =
                static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(fullPath[i])));
            hash = hash * hashKey + signedChar;
        }

        // Exact binary search matching 0x003FDB28..0x003FDBE4.
        int32_t lo = 0;
        int32_t hi = entryCount;
        int32_t mid = -1;
        bool foundHash = false;
        for (int32_t iter = 0; iter < 64; ++iter) {
            const int32_t sum = lo + hi;
            mid = sum / 2;
            if (mid < 0 || mid >= entryCount) {
                return fallbackGuest();
            }
            uint32_t entryHash = 0U;
            if (!ReadU32(memory, entriesBase + static_cast<uint32_t>(mid) * 16U, entryHash)) {
                return fallbackGuest();
            }
            if (entryHash == hash) {
                foundHash = true;
                break;
            }
            if (entryHash < hash) {
                if (lo == mid) {
                    // entryId == -1: return 0 WITHOUT modifying *outSize.
                    state.r[0] = 0U;
                    mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                lo = mid;
            } else {
                if (hi == mid) {
                    state.r[0] = 0U;
                    mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                hi = mid;
            }
        }
        if (!foundHash) {
            return fallbackGuest();
        }

        int32_t entryId = -1;
        uint32_t flags = 0U;
        if (!ReadU32(memory, entriesBase + static_cast<uint32_t>(mid) * 16U + 4U, flags)) {
            return fallbackGuest();
        }
        if (flags == 0U) {
            entryId = mid;
        } else {
            const int32_t startIdx = mid - static_cast<int32_t>(flags >> 24U) + 1;
            if (startIdx < 0) {
                return fallbackGuest();
            }
            int32_t idx = startIdx;
            bool matched = false;
            while (idx < entryCount) {
                const uint32_t entryAddr = entriesBase + static_cast<uint32_t>(idx) * 16U;
                uint32_t entryHash = 0U;
                uint32_t entryFlags = 0U;
                if (!ReadU32(memory, entryAddr, entryHash) ||
                    !ReadU32(memory, entryAddr + 4U, entryFlags)) {
                    return fallbackGuest();
                }
                if (entryHash != hash) {
                    state.r[0] = 0U;
                    mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                const uint32_t nameWordOff = entryFlags & 0x00FFFFFFU;
                if (sfntBase + nameWordOff > dataBase) {
                    state.r[0] = 0U;
                    mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                const uint32_t namePtr = sfntBase + (nameWordOff << 2U);
                bool eq = true;
                for (size_t i = 0U; i <= pos; ++i) {
                    uint8_t gb = 0U;
                    if (!ReadU8(memory, namePtr + static_cast<uint32_t>(i), gb)) {
                        return fallbackGuest();
                    }
                    if (gb != static_cast<uint8_t>(fullPath[i])) {
                        eq = false;
                        break;
                    }
                }
                if (eq) {
                    entryId = idx;
                    matched = true;
                    break;
                }
                ++idx;
            }
            if (!matched) {
                // Exact match to 0x003FDC0C returning `idx` (`entryCount`), which
                // then causes getFileImpl (0x003FD924) to see `entryId >= entryCount`,
                // write 0 to `*outSize` (if non-null), and return 0.
                entryId = idx;
            }
        }

        if (entryId == -1) {
            state.r[0] = 0U;
            mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, state.r[14]);
        }

        uint32_t outSizeVal = 0U;
        uint32_t resultPtr = 0U;
        if (entryId >= 0 && entryId < entryCount) {
            const uint32_t entryAddr = entriesBase + static_cast<uint32_t>(entryId) * 16U;
            uint32_t dataStart = 0U;
            uint32_t dataEndOff = 0U;
            if (!ReadU32(memory, entryAddr + 8U, dataStart) ||
                !ReadU32(memory, entryAddr + 12U, dataEndOff)) {
                return fallbackGuest();
            }
            if (dataStart <= dataEndOff) {
                outSizeVal = dataEndOff - dataStart;
                resultPtr = dataBase + dataStart;
            }
        }
        if (outSizePtr != 0U) {
            if (!WriteU32(memory, outSizePtr, outSizeVal)) {
                return fallbackGuest();
            }
        }
        state.r[0] = resultPtr;
        mArchiveGetFileHits.fetch_add(1U, std::memory_order_relaxed);
        return Branch(state, nextPc, state.r[14]);
    }

    // Direct vtable hook for `sead::SarcArchive::convertPathToEntryID(this, path)`.
    template <typename GuestState, typename Memory>
    bool ExecuteSarcConvertPath(GuestState& state, Memory& memory,
                                const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const auto fallbackGuest = [&]() noexcept -> bool {
            mSarcConvertPathFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, build.SarcConvertPathPc);
        };

        const uint32_t sarcThis = state.r[0];
        const uint32_t pathObj = state.r[1];
        if (sarcThis == 0U || !AssureSafeStringTermination(memory, build, pathObj)) {
            return fallbackGuest();
        }

        uint32_t sfatHdr = 0U;
        uint32_t hashKey = 0U;
        uint32_t pathCstr = 0U;
        uint32_t entryCountRaw = 0U;
        uint32_t entriesBase = 0U;
        uint32_t sfntBase = 0U;
        uint32_t dataEnd = 0U;
        if (!ReadU32(memory, sarcThis + 0x2CU, sfatHdr) || sfatHdr == 0U ||
            !ReadU32(memory, sfatHdr + 0x08U, hashKey) ||
            !ReadU32(memory, pathObj + 0x04U, pathCstr) || pathCstr == 0U ||
            !ReadU32(memory, sarcThis + 0x34U, entryCountRaw) ||
            !ReadU32(memory, sarcThis + 0x38U, entriesBase) ||
            !ReadU32(memory, sarcThis + 0x30U, sfntBase) ||
            !ReadU32(memory, sarcThis + 0x3CU, dataEnd)) {
            return fallbackGuest();
        }
        const int32_t entryCount = static_cast<int32_t>(entryCountRaw);
        if (entryCount <= 0 || entriesBase == 0U) {
            return fallbackGuest();
        }

        // Exact signed-byte hash loop (`ldrsb` + `mla`): h = h * hashKey + (int8_t)c.
        uint32_t hash = 0U;
        for (uint32_t i = 0U; i <= static_cast<uint32_t>(kMaxSafeStringLen); ++i) {
            uint8_t ub = 0U;
            if (!ReadU8(memory, pathCstr + i, ub)) {
                return fallbackGuest();
            }
            if (ub == 0U) {
                break;
            }
            const uint32_t signedChar =
                static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(ub)));
            hash = hash * hashKey + signedChar;
            if (i == static_cast<uint32_t>(kMaxSafeStringLen)) {
                return fallbackGuest();
            }
        }

        // Exact binary search matching 0x00493624..0x004936D0.
        int32_t lo = 0;
        int32_t hi = entryCount;
        int32_t mid = -1;
        bool foundHash = false;
        for (int32_t iter = 0; iter < 64; ++iter) {
            const int32_t sum = lo + hi;
            mid = sum / 2; // Truncation toward zero matches `add r0, r0, r0, lsr #31; asr #1`.
            if (mid < 0 || mid >= entryCount) {
                return fallbackGuest();
            }
            uint32_t entryHash = 0U;
            if (!ReadU32(memory, entriesBase + static_cast<uint32_t>(mid) * 16U, entryHash)) {
                return fallbackGuest();
            }
            if (entryHash == hash) {
                foundHash = true;
                break;
            }
            if (entryHash < hash) {
                if (lo == mid) {
                    state.r[0] = 0xFFFFFFFFU;
                    mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                lo = mid;
            } else {
                if (hi == mid) {
                    state.r[0] = 0xFFFFFFFFU;
                    mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, state.r[14]);
                }
                hi = mid;
            }
        }

        if (!foundHash) {
            return fallbackGuest();
        }

        uint32_t flags = 0U;
        if (!ReadU32(memory, entriesBase + static_cast<uint32_t>(mid) * 16U + 4U, flags)) {
            return fallbackGuest();
        }
        if (flags == 0U) {
            state.r[0] = static_cast<uint32_t>(mid);
            mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, state.r[14]);
        }

        const int32_t startIdx = mid - static_cast<int32_t>(flags >> 24U) + 1;
        if (startIdx < 0) {
            return fallbackGuest();
        }
        int32_t idx = startIdx;
        while (idx < entryCount) {
            const uint32_t entryAddr = entriesBase + static_cast<uint32_t>(idx) * 16U;
            uint32_t entryHash = 0U;
            uint32_t entryFlags = 0U;
            if (!ReadU32(memory, entryAddr, entryHash) ||
                !ReadU32(memory, entryAddr + 4U, entryFlags)) {
                return fallbackGuest();
            }
            if (entryHash != hash) {
                state.r[0] = 0xFFFFFFFFU;
                mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, state.r[14]);
            }
            const uint32_t nameWordOff = entryFlags & 0x00FFFFFFU;
            if (sfntBase + nameWordOff > dataEnd) {
                state.r[0] = 0xFFFFFFFFU;
                mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, state.r[14]);
            }
            const uint32_t namePtr = sfntBase + (nameWordOff << 2U);
            bool eq = false;
            if (!IsEqualGuest(memory, pathCstr, namePtr, eq)) {
                return fallbackGuest();
            }
            if (eq) {
                state.r[0] = static_cast<uint32_t>(idx);
                mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, state.r[14]);
            }
            ++idx;
        }

        // Exact match to guest 0x00493670 / 0x00493774 -> returns `idx` (`entryCount`).
        state.r[0] = static_cast<uint32_t>(idx);
        mSarcConvertPathHits.fetch_add(1U, std::memory_order_relaxed);
        return Branch(state, nextPc, state.r[14]);
    }

    // Scoped `SafeStringBase<char>::vtable[2]` dispatcher.
    template <typename GuestState, typename Memory>
    bool ExecuteSafeStringAccel(GuestState& state, Memory& memory,
                                const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];

        if (lr == build.SlitScannerPc + 0x68U) {
            return HandleSlitScanner(state, memory, build, nextPc);
        }
        if (lr == build.BeforeAfterScannerPc + 0xD8U) {
            return HandleBeforeAfterScanner(state, memory, build, nextPc);
        }
        if (lr == build.AreaTableScannerPc + 0x78U ||
            lr == build.AreaTableScannerPc + 0xB8U ||
            lr == build.AreaTableScannerPc + 0x11CU) {
            return HandleAreaTableScanner(state, memory, build, nextPc);
        }
        if (lr == build.MapFieldIncludeBlxPc + 0x04U) {
            return HandleMapFieldInclude(state, memory, build, nextPc);
        }
        if (lr == build.SafeStringRfindIndexPc + 0x20U) {
            return HandleRfindIndex(state, memory, build, nextPc, false);
        }
        if (lr == build.SafeStringRfindIndexPc + 0xCCU) {
            return HandleRfindIndex(state, memory, build, nextPc, true);
        }
        if (lr == build.SafeStringIncludePc + 0x20U) {
            return HandleIncludeOrFindIndex(state, memory, build, nextPc, false, false);
        }
        if (lr == build.SafeStringIncludePc + 0xC8U) {
            return HandleIncludeOrFindIndex(state, memory, build, nextPc, false, true);
        }
        if (lr == build.SafeStringFindIndexPc + 0x20U) {
            return HandleIncludeOrFindIndex(state, memory, build, nextPc, true, false);
        }
        if (lr == build.SafeStringFindIndexPc + 0xCCU) {
            return HandleIncludeOrFindIndex(state, memory, build, nextPc, true, true);
        }
        if (lr == build.SafeStringIsEqualPc + 0x1CU ||
            lr == build.SafeStringIsEqualPc + 0x40U) {
            return HandleIsEqual(state, memory, build, nextPc);
        }
        if (lr == build.SafeStringComparenPc + 0x20U ||
            lr == build.SafeStringComparenPc + 0x44U) {
            return HandleComparen(state, memory, build, nextPc);
        }

        // Any other caller of SafeStringBase<char>::assureTerminationImpl -> exact `bx lr`.
        mAssurePassthroughs.fetch_add(1U, std::memory_order_relaxed);
        return Branch(state, nextPc, lr);
    }

    template <typename GuestState, typename Memory>
    bool HandleSlitScanner(GuestState& state, Memory& memory,
                           const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t sp = state.r[13];
        const int32_t curIdx = static_cast<int32_t>(state.r[6]);
        const int32_t submeshCount = static_cast<int32_t>(state.r[10]);
        uint32_t modelAddr = 0U;
        uint32_t curNamePtr = 0U;
        if (!ReadU32(memory, sp + 0x10U, modelAddr) ||
            !ReadU32(memory, sp + 0x04U, curNamePtr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        std::string name;
        name.reserve(64U);
        for (int32_t i = curIdx; i < submeshCount; ++i) {
            uint32_t namePtr = 0U;
            bool isEmpty = false;
            if (i == curIdx) {
                namePtr = curNamePtr;
            } else if (!ReadSubmeshNamePtr(memory, modelAddr, static_cast<uint32_t>(i),
                                           namePtr, isEmpty)) {
                state.r[6] = static_cast<uint32_t>(i);
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, build.SlitScannerPc + 0x3CU);
            }
            if (!isEmpty) {
                if (!ReadGuestSafeStringBytes(memory, namePtr, name)) {
                    if (i == curIdx) {
                        mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                        return Branch(state, nextPc, lr);
                    }
                    state.r[6] = static_cast<uint32_t>(i);
                    mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, build.SlitScannerPc + 0x3CU);
                }
                const std::string_view sv(name);
                if (sv.starts_with("slit_on")) {
                    state.r[6] = static_cast<uint32_t>(i);
                    mSlitScannerHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, build.SlitScannerPc + 0x1F8U);
                }
                if (sv.starts_with("slit_off")) {
                    state.r[6] = static_cast<uint32_t>(i);
                    mSlitScannerHits.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, build.SlitScannerPc + 0x2ECU);
                }
            }
        }

        // No more matches -> exact epilogue: add sp, #20; pop {r4..r11, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 20U, 4U, 11U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        mSlitScannerHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleBeforeAfterScanner(GuestState& state, Memory& memory,
                                  const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t sp = state.r[13];
        const int32_t curIdx = static_cast<int32_t>(state.r[11]);
        uint32_t countRaw = 0U;
        uint32_t curNamePtr = 0U;
        uint32_t modelAddr = 0U;
        uint32_t beforeCstr = 0U;
        uint32_t afterCstr = 0U;
        if (!ReadU32(memory, sp + 0x00U, countRaw) ||
            !ReadU32(memory, sp + 0x0CU, curNamePtr) ||
            !ReadU32(memory, sp + 0x1CU, modelAddr) ||
            !AssureSafeStringTermination(memory, build, build.BeforeAfterBeforeObj) ||
            !AssureSafeStringTermination(memory, build, build.BeforeAfterAfterObj) ||
            !ReadU32(memory, build.BeforeAfterBeforeObj + 0x04U, beforeCstr) ||
            !ReadU32(memory, build.BeforeAfterAfterObj + 0x04U, afterCstr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        std::string beforeStr;
        std::string afterStr;
        if (!ReadGuestSafeStringBytes(memory, beforeCstr, beforeStr) ||
            !ReadGuestSafeStringBytes(memory, afterCstr, afterStr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        const int32_t submeshCount = static_cast<int32_t>(countRaw);
        std::string name;
        name.reserve(64U);
        for (int32_t i = curIdx; i < submeshCount; ++i) {
            uint32_t namePtr = 0U;
            bool isEmpty = false;
            if (i == curIdx) {
                namePtr = curNamePtr;
            } else if (!ReadSubmeshNamePtr(memory, modelAddr, static_cast<uint32_t>(i),
                                           namePtr, isEmpty)) {
                state.r[11] = static_cast<uint32_t>(i);
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, build.BeforeAfterScannerPc + 0xB0U);
            }
            if (isEmpty) {
                name.clear();
            } else if (!ReadGuestSafeStringBytes(memory, namePtr, name)) {
                if (i == curIdx) {
                    mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, lr);
                }
                state.r[11] = static_cast<uint32_t>(i);
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, build.BeforeAfterScannerPc + 0xB0U);
            }
            if (name.find(beforeStr) != std::string::npos) {
                state.r[11] = static_cast<uint32_t>(i);
                mBeforeAfterScannerHits.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, build.BeforeAfterScannerPc + 0x220U);
            }
            if (name.find(afterStr) != std::string::npos) {
                state.r[11] = static_cast<uint32_t>(i);
                state.r[6] = 0U; // cmn r6, #1 -> NE -> apply visibility
                mBeforeAfterScannerHits.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, build.BeforeAfterScannerPc + 0x3D4U);
            }
        }

        // Exact epilogue: add sp, #36; pop {r4..r11, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 36U, 4U, 11U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        mBeforeAfterScannerHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleAreaTableScanner(GuestState& state, Memory& memory,
                                const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t inputObj = state.r[10];
        const int32_t curIdx = static_cast<int32_t>(state.r[11]);
        uint32_t tblCountRaw = 0U;
        uint32_t tblBase = 0U;
        if (!AssureSafeStringTermination(memory, build, inputObj) ||
            !ReadU32(memory, build.AreaTableAddr + 0x00U, tblCountRaw) ||
            !ReadU32(memory, build.AreaTableAddr + 0x04U, tblBase) ||
            tblBase == 0U) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t inputCstr = 0U;
        std::string inputStr;
        if (!ReadU32(memory, inputObj + 0x04U, inputCstr) ||
            !ReadGuestSafeStringBytes(memory, inputCstr, inputStr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        const int32_t tblCount = static_cast<int32_t>(tblCountRaw);
        std::string entryStr;
        entryStr.reserve(64U);
        uint32_t matchEntryAddr = 0U;
        for (int32_t i = curIdx; i < tblCount; ++i) {
            if (i < 0) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            const uint32_t entryAddr = tblBase + static_cast<uint32_t>(i) * 24U;
            const uint32_t entryStrObj = entryAddr + 4U;
            uint32_t entryCstr = 0U;
            uint8_t firstByte = 0U;
            if (!ReadU32(memory, entryStrObj + 4U, entryCstr) ||
                !ReadU8(memory, entryCstr, firstByte)) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            if (firstByte == 0U) {
                continue;
            }
            if (!AssureSafeStringTermination(memory, build, entryStrObj) ||
                !ReadU32(memory, entryStrObj + 4U, entryCstr) ||
                !ReadGuestSafeStringBytes(memory, entryCstr, entryStr)) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            if (inputStr.find(entryStr) != std::string::npos) {
                matchEntryAddr = entryAddr;
                break;
            }
        }

        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 20U, 4U, 11U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        state.r[0] = matchEntryAddr;
        mAreaTableScannerHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleMapFieldInclude(GuestState& state, Memory& memory,
                               const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t sp = state.r[13];
        uint32_t hayObj = 0U;
        uint32_t maxPosRaw = 0U;
        const uint32_t ndlObj = state.r[10];
        const int32_t startPos = static_cast<int32_t>(state.r[5]);
        const int32_t ndlLen = static_cast<int32_t>(state.r[11]);
        if (!ReadU32(memory, sp + 0xA8U, hayObj) ||
            !ReadU32(memory, sp + 0x9CU, maxPosRaw) ||
            !AssureSafeStringTermination(memory, build, ndlObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t hayCstr = 0U;
        uint32_t ndlCstr = 0U;
        if (!ReadU32(memory, hayObj + 0x04U, hayCstr) ||
            !ReadU32(memory, ndlObj + 0x04U, ndlCstr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        const int32_t maxPos = static_cast<int32_t>(maxPosRaw);
        uint32_t result = 0U;
        for (int32_t pos = startPos; pos <= maxPos; ++pos) {
            int32_t cmp = 0;
            if (!CompareNGuest(memory, hayCstr + static_cast<uint32_t>(pos), ndlCstr, ndlLen, cmp)) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            if (cmp == 0) {
                result = (pos != -1) ? 1U : 0U;
                break;
            }
        }
        state.r[0] = result;
        mMapFieldIncludeHits.fetch_add(1U, std::memory_order_relaxed);
        return Branch(state, nextPc, build.MapFieldIncludeBlxPc + 0xC8U);
    }

    template <typename GuestState, typename Memory>
    bool HandleRfindIndex(GuestState& state, Memory& memory,
                          const AlbwBuildInfo& build, uint32_t* nextPc,
                          bool fromInnerLoop) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t thisObj = state.r[10];
        const uint32_t tokenObj = state.r[4];
        if (!AssureSafeStringTermination(memory, build, tokenObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        if (!fromInnerLoop && !AssureSafeStringTermination(memory, build, thisObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t thisCstr = 0U;
        uint32_t tokenCstr = 0U;
        if (!ReadU32(memory, thisObj + 0x04U, thisCstr) ||
            !ReadU32(memory, tokenObj + 0x04U, tokenCstr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        int32_t found = -1;
        if (!fromInnerLoop) {
            std::string hay;
            std::string ndl;
            if (!ReadGuestSafeStringBytes(memory, thisCstr, hay) ||
                !ReadGuestSafeStringBytes(memory, tokenCstr, ndl)) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            if (ndl.size() <= hay.size()) {
                const size_t pos = hay.rfind(ndl);
                if (pos != std::string::npos) {
                    found = static_cast<int32_t>(pos);
                }
            }
        } else {
            const int32_t startPos = static_cast<int32_t>(state.r[5]);
            const int32_t tokenLen = static_cast<int32_t>(state.r[9]);
            for (int32_t pos = startPos; pos >= 0; --pos) {
                int32_t cmp = 0;
                if (!CompareNGuest(memory, thisCstr + static_cast<uint32_t>(pos),
                                   tokenCstr, tokenLen, cmp)) {
                    mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, lr);
                }
                if (cmp == 0) {
                    found = pos;
                    break;
                }
            }
        }

        // Exact epilogue: add sp, #8; pop {r4..r10, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 8U, 4U, 10U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        state.r[0] = static_cast<uint32_t>(found);
        mRfindIndexHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleIncludeOrFindIndex(GuestState& state, Memory& memory,
                                  const AlbwBuildInfo& build, uint32_t* nextPc,
                                  bool returnIndex, bool fromInnerLoop) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t thisObj = state.r[10];
        const uint32_t tokenObj = state.r[4];
        if (!AssureSafeStringTermination(memory, build, tokenObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        if (!fromInnerLoop && !AssureSafeStringTermination(memory, build, thisObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t thisCstr = 0U;
        uint32_t tokenCstr = 0U;
        if (!ReadU32(memory, thisObj + 0x04U, thisCstr) ||
            !ReadU32(memory, tokenObj + 0x04U, tokenCstr)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        int32_t found = -1;
        if (!fromInnerLoop) {
            std::string hay;
            std::string ndl;
            if (!ReadGuestSafeStringBytes(memory, thisCstr, hay) ||
                !ReadGuestSafeStringBytes(memory, tokenCstr, ndl)) {
                mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                return Branch(state, nextPc, lr);
            }
            if (ndl.size() <= hay.size()) {
                const size_t pos = hay.find(ndl);
                if (pos != std::string::npos) {
                    found = static_cast<int32_t>(pos);
                }
            }
        } else {
            const int32_t startPos = static_cast<int32_t>(state.r[5]);
            const int32_t maxPos = static_cast<int32_t>(state.r[11]);
            const int32_t tokenLen = static_cast<int32_t>(state.r[9]);
            for (int32_t pos = startPos; pos <= maxPos; ++pos) {
                int32_t cmp = 0;
                if (!CompareNGuest(memory, thisCstr + static_cast<uint32_t>(pos),
                                   tokenCstr, tokenLen, cmp)) {
                    mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
                    return Branch(state, nextPc, lr);
                }
                if (cmp == 0) {
                    found = pos;
                    break;
                }
            }
        }

        // Exact epilogue for both `include` and `findIndex`: add sp, #12; pop {r4..r11, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 12U, 4U, 11U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        if (returnIndex) {
            state.r[0] = static_cast<uint32_t>(found);
            mFindIndexHits.fetch_add(1U, std::memory_order_relaxed);
        } else {
            state.r[0] = (found != -1) ? 1U : 0U;
            mIncludeHits.fetch_add(1U, std::memory_order_relaxed);
        }
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleIsEqual(GuestState& state, Memory& memory,
                       const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t lhsObj = state.r[4];
        const uint32_t rhsObj = state.r[5];
        const bool fromRhsBlx = (lr == build.SafeStringIsEqualPc + 0x40U);
        if ((!fromRhsBlx && !AssureSafeStringTermination(memory, build, lhsObj)) ||
            !AssureSafeStringTermination(memory, build, rhsObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t lhsCstr = 0U;
        uint32_t rhsCstr = 0U;
        bool eq = false;
        if (!ReadU32(memory, lhsObj + 0x04U, lhsCstr) ||
            !ReadU32(memory, rhsObj + 0x04U, rhsCstr) ||
            !IsEqualGuest(memory, lhsCstr, rhsCstr, eq)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        // Exact epilogue: pop {r4, r5, r6, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 0U, 4U, 6U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        state.r[0] = eq ? 1U : 0U;
        mIsEqualHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    template <typename GuestState, typename Memory>
    bool HandleComparen(GuestState& state, Memory& memory,
                        const AlbwBuildInfo& build, uint32_t* nextPc) noexcept {
        const uint32_t lr = state.r[14];
        const uint32_t lhsObj = state.r[5];
        const uint32_t rhsObj = state.r[6];
        const int32_t n = static_cast<int32_t>(state.r[4]);
        const bool fromRhsBlx = (lr == build.SafeStringComparenPc + 0x44U);
        if ((!fromRhsBlx && !AssureSafeStringTermination(memory, build, lhsObj)) ||
            !AssureSafeStringTermination(memory, build, rhsObj)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        uint32_t lhsCstr = 0U;
        uint32_t rhsCstr = 0U;
        int32_t cmp = 0;
        if (!ReadU32(memory, lhsObj + 0x04U, lhsCstr) ||
            !ReadU32(memory, rhsObj + 0x04U, rhsCstr) ||
            !CompareNGuest(memory, lhsCstr, rhsCstr, n, cmp)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }

        // Exact epilogue: pop {r4, r5, r6, r7, r8, pc}.
        if (!PopCalleeRegsAndReturn(state, memory, nextPc, 0U, 4U, 8U)) {
            mOverrideFallbacks.fetch_add(1U, std::memory_order_relaxed);
            return Branch(state, nextPc, lr);
        }
        state.r[0] = static_cast<uint32_t>(cmp);
        mComparenHits.fetch_add(1U, std::memory_order_relaxed);
        return true;
    }

    mutable std::mutex mScopeMutex;
    std::array<ScopeSlot, kScopeSlotCount> mScopeSlots{};
    std::array<bool, 7> mMapFactoryPatched{};
    std::array<bool, 4> mMapFixedPatched{};
    bool mRfindCallerPatched = false;
    void* mHostWriteContext = nullptr;
    bool (*mHostWriteBytesFn)(void* ctx, uint32_t addr, std::span<const uint8_t> bytes) noexcept = nullptr;

    std::atomic<uint32_t> mScopeActiveCount{0U};
    std::atomic<bool> mVerificationSettled{false};
    std::atomic<bool> mSignaturesVerified{false};
    std::atomic<bool> mSarcSlotAPatched{false};
    std::atomic<bool> mSarcSlotBPatched{false};
    std::atomic<bool> mArchiveGetFileSlotAPatched{false};
    std::atomic<bool> mArchiveGetFileSlotBPatched{false};
    std::atomic<uint32_t> mScopeHooksPatched{0U};

    std::atomic<uint64_t> mScopeEnters{0U};
    std::atomic<uint64_t> mScopeExits{0U};
    std::atomic<uint64_t> mScopeOverflowPassthroughs{0U};
    mutable std::atomic<uint64_t> mScopeWriteFallbackHits{0U};
    std::atomic<uint64_t> mSarcConvertPathHits{0U};
    std::atomic<uint64_t> mSarcConvertPathFallbacks{0U};
    std::atomic<uint64_t> mArchiveGetFileHits{0U};
    std::atomic<uint64_t> mArchiveGetFileFallbacks{0U};
    std::atomic<uint64_t> mSlitScannerHits{0U};
    std::atomic<uint64_t> mBeforeAfterScannerHits{0U};
    std::atomic<uint64_t> mAreaTableScannerHits{0U};
    std::atomic<uint64_t> mMapFieldIncludeHits{0U};
    std::atomic<uint64_t> mRfindIndexHits{0U};
    std::atomic<uint64_t> mIncludeHits{0U};
    std::atomic<uint64_t> mFindIndexHits{0U};
    std::atomic<uint64_t> mIsEqualHits{0U};
    std::atomic<uint64_t> mComparenHits{0U};
    std::atomic<uint64_t> mAssurePassthroughs{0U};
    std::atomic<uint64_t> mOverrideFallbacks{0U};
};

} // namespace StarboardTitle
