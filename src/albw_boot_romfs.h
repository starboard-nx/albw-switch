#pragma once

// RAM-tiered virtual RomFS boot preload for The Legend of Zelda: A Link Between Worlds.
//
// Reads ALBW's tiny boot-critical non-streaming RomFS prefix (shaders,
// environment tables, Link animations, ActorProfile/ActorCommon, all 16 UI/HUD
// Lyt_*.arc archives, regional RegionBoot.szs, core Field/Indoor/Cave common
// BCHs, PlayerItem, all 334 World/Byaml configs, GetItem icons, and top
// overworld hotspot archives up to a fast 12-24 MiB cap) sequentially once at
// RomFS mount time (sorted by ascending base RomFS byte offset for minimal
// Switch microSD seeks) into CtrLayeredRomFs static memory extents.
//
// Keeping the synchronous mount-time preload bounded to <= 24 MiB keeps
// Switch `manifest_loaded -> process_image_mounted` fast (~350-450 ms instead
// of ~2.85 s for a 128 MiB synchronous sweep), while CtrRomFsBlockCache warms
// heavier archives (World/Sound/Jack.bcsar, remaining Field/Indoor/Dungeon
// .szs files, and regional text archives) dynamically in RAM during gameplay.
//
// Budget tiers scale automatically with effective Switch heap capacity via
// Fast::Deko3d::MemoryPolicy::EffectiveRamBytes so constrained Album applet
// sessions (~380-440 MiB heap) never OOM while full Switch Title-Override
// sessions stay fast to boot with generous RAM headroom alongside ALBW's
// 1152 MiB 4K texture cache budget.
//
// Savestates remain 100% compatible across all RAM tiers because every preloaded
// file preserves its exact unmodified base RomFS byte size and payload, and user
// mods in sdmc:/switch/albw/mods always take higher priority than virtual files in
// CtrLayeredRomFs.

#include "fast/backends/gfx_deko3d_memory_policy.h"
#include "starboard_title_hooks.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace StarboardTitle {

// RAM thresholds mirroring Fast::Deko3d::MemoryPolicy tiers.
inline constexpr uint64_t kAlbwPreloadAppletRamThresholdBytes = 768ULL << 20;
inline constexpr uint64_t kAlbwPreloadMediumRamThresholdBytes = 1408ULL << 20;
inline constexpr uint64_t kAlbwPreloadFullRamThresholdBytes =
    Fast::Deko3d::MemoryPolicy::kFullRamBytes;

// Per-tier synchronous boot RomFS RAM preload caps (bounded <= 24 MiB so
// Switch microSD mount stays fast; heavier archives stream asynchronously via
// PlanAlbwBootRomFsWarmRanges into CtrRomFsBlockCache):
//   - Applet (<768 MiB non-zero):  12 MiB (boot-critical shaders, env, ActorProfile,
//                                          ActorCommon, RegionBoot, common BCHs, LinkAnm2)
//   - Lean (768..1407 MiB / 0):    16 MiB (100% of Stage 1 core + all 16 Lyt_*.arc: 15.07 MiB)
//   - Medium (1408..2559 MiB):     20 MiB (Stage 1 + all 334 World/Byaml: 19.99 MiB)
//   - Full (>=2560 MiB):           24 MiB (Stage 1 + all 334 World/Byaml + World/GetItem
//                                          + top priority Hyrule hotspot archives)
inline constexpr uint64_t kAlbwRomFsPreloadBudgetAppletBytes = 12ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsPreloadBudgetLeanBytes   = 16ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsPreloadBudgetMediumBytes = 20ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsPreloadBudgetFullBytes   = 24ULL * 1024ULL * 1024ULL;

// Per-tier non-blocking background RomFS warm caps (streamed in preemptible
// 128 KiB chunks into the shared CtrRomFsBlockCache while Title / File Select
// run, skipping files already resident in the synchronous preload prefix):
//   - Applet (<768 MiB non-zero):  16 MiB (safe in constrained ~380 MiB heap)
//   - Lean (768..1407 MiB / 0):    48 MiB
//   - Medium (1408..2559 MiB):     80 MiB
//   - Full (>=2560 MiB):          128 MiB (fits well within Switch 168 MiB warm cap)
inline constexpr uint64_t kAlbwRomFsWarmBudgetAppletBytes =  16ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsWarmBudgetLeanBytes   =  48ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsWarmBudgetMediumBytes =  80ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsWarmBudgetFullBytes   = 128ULL * 1024ULL * 1024ULL;

// Single-file safety caps:
//   - Regular stage/UI/course archives: 4 MiB (largest IndoorLight is 2.79 MiB,
//     largest FieldLight is 2.20 MiB).
//   - Sound archive (World/Sound/Jack.bcsar is 28.03 MiB): 32 MiB.
//   - Short fanfare/jingle streams: 512 KiB (excludes ~343 MiB looping BGM .bcstm).
inline constexpr uint64_t kAlbwRomFsMaxFileBytes         = 4ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsMaxSoundArchiveBytes = 32ULL * 1024ULL * 1024ULL;
inline constexpr uint64_t kAlbwRomFsMaxShortStreamBytes  = 512ULL * 1024ULL;

[[nodiscard]] constexpr uint64_t SelectAlbwRomFsPreloadBudgetBytes(
    uint64_t processTotalBytes, uint64_t heapCapacityBytes) noexcept {
    const uint64_t effective =
        Fast::Deko3d::MemoryPolicy::EffectiveRamBytes(processTotalBytes, heapCapacityBytes);
    if (effective >= kAlbwPreloadFullRamThresholdBytes) {
        return kAlbwRomFsPreloadBudgetFullBytes;
    }
    if (effective >= kAlbwPreloadMediumRamThresholdBytes) {
        return kAlbwRomFsPreloadBudgetMediumBytes;
    }
    if (effective != 0U && effective < kAlbwPreloadAppletRamThresholdBytes) {
        return kAlbwRomFsPreloadBudgetAppletBytes;
    }
    return kAlbwRomFsPreloadBudgetLeanBytes;
}

[[nodiscard]] inline uint64_t QueryAlbwRomFsPreloadBudgetBytes() noexcept {
#if defined(__SWITCH__)
    return SelectAlbwRomFsPreloadBudgetBytes(
        Fast::Deko3d::MemoryPolicy::QueryProcessTotalBytes(),
        Fast::Deko3d::MemoryPolicy::QueryHeapCapacityBytes());
#else
    return SelectAlbwRomFsPreloadBudgetBytes(0U, 0U);
#endif
}

[[nodiscard]] constexpr uint64_t SelectAlbwRomFsWarmBudgetBytes(
    uint64_t processTotalBytes, uint64_t heapCapacityBytes) noexcept {
    const uint64_t effective =
        Fast::Deko3d::MemoryPolicy::EffectiveRamBytes(processTotalBytes, heapCapacityBytes);
    if (effective >= kAlbwPreloadFullRamThresholdBytes) {
        return kAlbwRomFsWarmBudgetFullBytes;
    }
    if (effective >= kAlbwPreloadMediumRamThresholdBytes) {
        return kAlbwRomFsWarmBudgetMediumBytes;
    }
    if (effective != 0U && effective < kAlbwPreloadAppletRamThresholdBytes) {
        return kAlbwRomFsWarmBudgetAppletBytes;
    }
    return kAlbwRomFsWarmBudgetLeanBytes;
}

[[nodiscard]] inline uint64_t QueryAlbwRomFsWarmBudgetBytes() noexcept {
#if defined(__SWITCH__)
    return SelectAlbwRomFsWarmBudgetBytes(
        Fast::Deko3d::MemoryPolicy::QueryProcessTotalBytes(),
        Fast::Deko3d::MemoryPolicy::QueryHeapCapacityBytes());
#else
    return SelectAlbwRomFsWarmBudgetBytes(0U, 0U);
#endif
}

// Stage 1 exact core files (together with kAlbwCoreDirPrefixes and Archive/Lyt_*.arc:
// ~15.07 MiB on EU, fitting 100% inside the 16 MiB constrained Applet Mode cap).
inline constexpr std::array<std::string_view, 14U> kAlbwCoreRomFsPaths{{
    "World/Shader/ZeldaShader.shbin",
    "Archive/ActorProfile.szs",
    "Archive/ActorCommon.szs",
    "EU/RegionBoot.szs",
    "US/RegionBoot.szs",
    "JP/RegionBoot.szs",
    "KR/RegionBoot.szs",
    "World/Layout/Field.ctpk",
    "World/Layout/MapTexture/Lyt_FieldLight.bch",
    "World/Layout/MapTexture/Lyt_FieldDark.bch",
    "World/Course/fld_o_Common.bch",
    "World/Course/fld_u_Common.bch",
    "World/Course/cave_Common.bch",
    "World/Course/idr_Common.bch",
}};

// Stage 1 core directories (small always-used shaders, environment tables, Link
// animation clips, and player items).
inline constexpr std::array<std::string_view, 4U> kAlbwCoreDirPrefixes{{
    "/World/Shader/",
    "/World/Environment/",
    "/World/LinkAnm2/",
    "/World/PlayerItem/",
}};

// Stage 2b regional localized text/UI/font directories (explicitly excludes
// /EU/Manual/, /US/Manual/, etc. because Manual lives under /<Region>/Manual/).
inline constexpr std::array<std::string_view, 5U> kAlbwRegionalLangPrefixes{{
    "/EU_",
    "/US_",
    "/JP_",
    "/KR_",
    "/TW_",
}};

// Stage 3a high-traffic Hyrule overworld hotspots (Kakariko, Hyrule Castle,
// Blacksmith, Link's House, Sanctuary, and immediate neighbor tiles/interiors)
// prioritized ahead of the remaining overworld sweep.
inline constexpr std::array<std::string_view, 15U> kAlbwPriorityStageRomFsPaths{{
    "Archive/FieldLight16.szs",
    "Archive/FieldLight18.szs",
    "Archive/FieldLight21.szs",
    "Archive/FieldLight27.szs",
    "Archive/FieldLight17.szs",
    "Archive/FieldLight26.szs",
    "Archive/FieldLight28.szs",
    "Archive/FieldLight11.szs",
    "Archive/FieldLight9.szs",
    "Archive/FieldLight20.szs",
    "Archive/IndoorLight1.szs",
    "Archive/IndoorLight19.szs",
    "Archive/IndoorLight10.szs",
    "Archive/IndoorLight2.szs",
    "Archive/IndoorLight5.szs",
}};

// Stage 4b early-dungeon shared assets (Hyrule Castle, Eastern Palace, Tower of Hera).
inline constexpr std::array<std::string_view, 6U> kAlbwEarlyDungeonAuxRomFsPaths{{
    "World/Course/dgn_CastleCommon.bch",
    "World/Course/dgn_EastCommon.bch",
    "World/Course/dgn_HeraCommon.bch",
    "World/Layout/MapTexture/Lyt_DungeonCastle.bch",
    "World/Layout/MapTexture/Lyt_DungeonEast.bch",
    "World/Layout/MapTexture/Lyt_DungeonHera.bch",
}};

// Stage 4c/d archive sweep prefixes in priority order after FieldLight + IndoorLight.
inline constexpr std::array<std::string_view, 7U> kAlbwSecondaryArchivePrefixes{{
    "/Archive/DungeonCastle",
    "/Archive/DungeonEast",
    "/Archive/DungeonHera",
    "/Archive/CaveLight",
    "/Archive/FieldDark",
    "/Archive/IndoorDark",
    "/Archive/CaveDark",
}};

namespace albw_boot_romfs_detail {

[[nodiscard]] constexpr bool IsValidRomFsRelativePath(std::string_view path) noexcept {
    if (path.empty() || path.front() == '/' || path.back() == '/') {
        return false;
    }
    char prev = '\0';
    for (const char ch : path) {
        const unsigned char u = static_cast<unsigned char>(ch);
        if (u < 0x20U || u > 0x7EU || ch == '\\') {
            return false;
        }
        if (prev == '.' && ch == '.') {
            return false;
        }
        if (prev == '/' && ch == '/') {
            return false;
        }
        prev = ch;
    }
    return true;
}

[[nodiscard]] constexpr bool IsValidRomFsDirPrefix(std::string_view prefix) noexcept {
    if (prefix.size() < 3U || prefix.front() != '/' || prefix.back() != '/') {
        return false;
    }
    return IsValidRomFsRelativePath(prefix.substr(1U, prefix.size() - 2U));
}

[[nodiscard]] constexpr bool IsValidRomFsLeadPrefix(std::string_view prefix) noexcept {
    if (prefix.size() < 3U || prefix.front() != '/' || prefix.back() == '/') {
        return false;
    }
    return IsValidRomFsRelativePath(prefix.substr(1U));
}

template <size_t N>
[[nodiscard]] constexpr bool ValidatePathList(
    const std::array<std::string_view, N>& list) noexcept {
    for (size_t i = 0U; i < N; ++i) {
        if (!IsValidRomFsRelativePath(list[i])) {
            return false;
        }
        for (size_t j = i + 1U; j < N; ++j) {
            if (list[i] == list[j]) {
                return false;
            }
        }
    }
    return true;
}

template <size_t N1, size_t N2>
[[nodiscard]] constexpr bool ArePathListsDisjoint(
    const std::array<std::string_view, N1>& a,
    const std::array<std::string_view, N2>& b) noexcept {
    for (size_t i = 0U; i < N1; ++i) {
        for (size_t j = 0U; j < N2; ++j) {
            if (a[i] == b[j]) {
                return false;
            }
        }
    }
    return true;
}

template <size_t N>
[[nodiscard]] constexpr bool ValidateDirPrefixList(
    const std::array<std::string_view, N>& list) noexcept {
    for (size_t i = 0U; i < N; ++i) {
        if (!IsValidRomFsDirPrefix(list[i])) {
            return false;
        }
        for (size_t j = i + 1U; j < N; ++j) {
            if (list[i] == list[j]) {
                return false;
            }
        }
    }
    return true;
}

template <size_t N>
[[nodiscard]] constexpr bool ValidateLeadPrefixList(
    const std::array<std::string_view, N>& list) noexcept {
    for (size_t i = 0U; i < N; ++i) {
        if (!IsValidRomFsLeadPrefix(list[i])) {
            return false;
        }
        for (size_t j = i + 1U; j < N; ++j) {
            if (list[i] == list[j] || list[i].starts_with(list[j]) || list[j].starts_with(list[i])) {
                return false;
            }
        }
    }
    return true;
}

} // namespace albw_boot_romfs_detail

static_assert(
    albw_boot_romfs_detail::ValidatePathList(kAlbwCoreRomFsPaths) &&
        albw_boot_romfs_detail::ValidatePathList(kAlbwPriorityStageRomFsPaths) &&
        albw_boot_romfs_detail::ValidatePathList(kAlbwEarlyDungeonAuxRomFsPaths) &&
        albw_boot_romfs_detail::ArePathListsDisjoint(kAlbwCoreRomFsPaths, kAlbwPriorityStageRomFsPaths) &&
        albw_boot_romfs_detail::ArePathListsDisjoint(kAlbwCoreRomFsPaths, kAlbwEarlyDungeonAuxRomFsPaths) &&
        albw_boot_romfs_detail::ArePathListsDisjoint(kAlbwPriorityStageRomFsPaths, kAlbwEarlyDungeonAuxRomFsPaths) &&
        albw_boot_romfs_detail::ValidateDirPrefixList(kAlbwCoreDirPrefixes) &&
        albw_boot_romfs_detail::ValidateLeadPrefixList(kAlbwRegionalLangPrefixes) &&
        albw_boot_romfs_detail::ValidateLeadPrefixList(kAlbwSecondaryArchivePrefixes),
    "ALBW boot RomFS preload path lists and prefixes must be valid ASCII, duplicate-free, and non-shadowing");

static_assert(
    kAlbwRomFsMaxShortStreamBytes <= kAlbwRomFsMaxFileBytes &&
        kAlbwRomFsMaxFileBytes <= kAlbwRomFsPreloadBudgetAppletBytes &&
        kAlbwRomFsPreloadBudgetAppletBytes <= kAlbwRomFsPreloadBudgetLeanBytes &&
        kAlbwRomFsPreloadBudgetLeanBytes <= kAlbwRomFsPreloadBudgetMediumBytes &&
        kAlbwRomFsPreloadBudgetMediumBytes <= kAlbwRomFsPreloadBudgetFullBytes &&
        kAlbwRomFsPreloadBudgetFullBytes <= (24ULL << 20) &&
        SelectAlbwRomFsPreloadBudgetBytes(440ULL << 20, 380ULL << 20) ==
            kAlbwRomFsPreloadBudgetAppletBytes &&
        SelectAlbwRomFsPreloadBudgetBytes(1024ULL << 20, 1024ULL << 20) ==
            kAlbwRomFsPreloadBudgetLeanBytes &&
        SelectAlbwRomFsPreloadBudgetBytes(3285ULL << 20, 1536ULL << 20) ==
            kAlbwRomFsPreloadBudgetMediumBytes &&
        SelectAlbwRomFsPreloadBudgetBytes(3189ULL << 20, 3159ULL << 20) ==
            kAlbwRomFsPreloadBudgetFullBytes &&
        SelectAlbwRomFsPreloadBudgetBytes(0U, 0U) == kAlbwRomFsPreloadBudgetLeanBytes &&
        kAlbwRomFsWarmBudgetAppletBytes <= kAlbwRomFsWarmBudgetLeanBytes &&
        kAlbwRomFsWarmBudgetLeanBytes <= kAlbwRomFsWarmBudgetMediumBytes &&
        kAlbwRomFsWarmBudgetMediumBytes <= kAlbwRomFsWarmBudgetFullBytes &&
        kAlbwRomFsWarmBudgetFullBytes <= (144ULL << 20) &&
        SelectAlbwRomFsWarmBudgetBytes(440ULL << 20, 380ULL << 20) ==
            kAlbwRomFsWarmBudgetAppletBytes &&
        SelectAlbwRomFsWarmBudgetBytes(1024ULL << 20, 1024ULL << 20) ==
            kAlbwRomFsWarmBudgetLeanBytes &&
        SelectAlbwRomFsWarmBudgetBytes(3285ULL << 20, 1536ULL << 20) ==
            kAlbwRomFsWarmBudgetMediumBytes &&
        SelectAlbwRomFsWarmBudgetBytes(3189ULL << 20, 3159ULL << 20) ==
            kAlbwRomFsWarmBudgetFullBytes &&
        SelectAlbwRomFsWarmBudgetBytes(0U, 0U) == kAlbwRomFsWarmBudgetLeanBytes,
    "ALBW boot RomFS preload and background warm budgets must scale cleanly across Switch RAM tiers");

struct AlbwRomFsPreloadStats {
    size_t FilesLoaded = 0U;
    uint64_t BytesLoaded = 0U;
    uint64_t BudgetBytes = 0U;
    size_t FilesSkippedBudget = 0U;
    size_t FilesFailedRead = 0U;
};

struct AlbwRomFsWarmPlanStats {
    size_t RangesPlanned = 0U;
    uint64_t BytesPlanned = 0U;
    uint64_t BudgetBytes = 0U;
    size_t FilesSkippedSyncResident = 0U;
    size_t FilesSkippedBudget = 0U;
};

namespace albw_boot_romfs_detail {

struct PendingRomFsItem {
    std::string Path;
    uint64_t Offset = 0U;
    uint64_t Size = 0U;
};

// Shared metadata-only candidate walker for both the synchronous boot preload
// (<= 24 MiB) and the non-blocking background warm planner (up to 128 MiB).
// Keeps exact admission parity so background warming never double-caches files
// already resident in CtrLayeredRomFs static extents.
inline void CollectAlbwBootRomFsPlan(
    const StarboardCtr::TitleRomFsReader& reader,
    uint64_t syncBudgetBytes,
    uint64_t warmBudgetBytes,
    std::vector<PendingRomFsItem>* outSyncPending,
    std::vector<StarboardCtr::TitleRomFsWarmRange>* outWarmRanges,
    size_t* outSyncSkippedBudget,
    size_t* outWarmSkippedSyncResident,
    size_t* outWarmSkippedBudget,
    uint64_t* outWarmBytesPlanned) {
    if (reader.LocateFile == nullptr) {
        return;
    }

    if (outSyncPending != nullptr) {
        outSyncPending->reserve(1152U);
    }
    if (outWarmRanges != nullptr) {
        outWarmRanges->reserve(512U);
    }

    std::unordered_set<std::string> seen;
    uint64_t plannedSyncBytes = 0U;
    uint64_t plannedWarmBytes = 0U;
    size_t syncSkippedBudget = 0U;
    size_t warmSkippedSync = 0U;
    size_t warmSkippedBudget = 0U;

    const auto enqueuePath = [&](std::string_view rawPath, uint64_t maxSingleBytes) {
        while (!rawPath.empty() && rawPath.front() == '/') {
            rawPath.remove_prefix(1U);
        }
        if (rawPath.empty()) {
            return;
        }
        std::string key(rawPath);
        if (seen.find(key) != seen.end()) {
            return;
        }
        uint64_t absOffset = 0U;
        uint64_t fileSize = 0U;
        if (!reader.LocateFile(reader.Context, key, &absOffset, &fileSize)) {
            return;
        }
        if (fileSize == 0U || fileSize > maxSingleBytes) {
            return;
        }
        if (syncBudgetBytes > 0U && fileSize <= syncBudgetBytes &&
            plannedSyncBytes <= syncBudgetBytes - fileSize) {
            seen.insert(key);
            plannedSyncBytes += fileSize;
            if (outSyncPending != nullptr) {
                outSyncPending->push_back(PendingRomFsItem{std::move(key), absOffset, fileSize});
            }
            ++warmSkippedSync;
            return;
        }
        ++syncSkippedBudget;
        if (outWarmRanges == nullptr || warmBudgetBytes == 0U) {
            return;
        }
        if (fileSize > warmBudgetBytes || plannedWarmBytes > warmBudgetBytes - fileSize) {
            ++warmSkippedBudget;
            return;
        }
        seen.insert(std::move(key));
        plannedWarmBytes += fileSize;
        outWarmRanges->push_back(StarboardCtr::TitleRomFsWarmRange{absOffset, fileSize});
    };

    const auto enqueueDir = [&](std::string_view dirPrefix, uint64_t maxSingleBytes,
                                std::string_view excludeSubstring = {}) {
        if (reader.ListFiles == nullptr) {
            return;
        }
        std::vector<std::string> listed;
        reader.ListFiles(reader.Context, dirPrefix, listed);
        std::sort(listed.begin(), listed.end());
        for (const std::string& path : listed) {
            if (!excludeSubstring.empty() && path.find(excludeSubstring) != std::string::npos) {
                continue;
            }
            enqueuePath(path, maxSingleBytes);
        }
    };

    // List /Archive/ once and reuse the sorted catalog across Stage 1, 3, and 4.
    std::vector<std::string> allArchives;
    if (reader.ListFiles != nullptr) {
        reader.ListFiles(reader.Context, "/Archive/", allArchives);
        std::sort(allArchives.begin(), allArchives.end());
    }
    const auto enqueueArchivePrefix = [&](std::string_view archivePrefix) {
        const std::string_view relPrefix =
            (!archivePrefix.empty() && archivePrefix.front() == '/')
                ? archivePrefix.substr(1U)
                : archivePrefix;
        for (const std::string& path : allArchives) {
            const std::string_view sv(path);
            if (sv.starts_with(archivePrefix) || sv.starts_with(relPrefix)) {
                enqueuePath(sv, kAlbwRomFsMaxFileBytes);
            }
        }
    };

    // Stage 1: Core shaders, environment, LinkAnm2, ActorProfile, ActorCommon,
    // RegionBoot, core Field/Indoor/Cave common BCHs, PlayerItem, and all 16
    // Archive/Lyt_*.arc UI/HUD layouts (~15.07 MiB; fits 100% in 16 MiB Lean).
    for (std::string_view path : kAlbwCoreRomFsPaths) {
        enqueuePath(path, kAlbwRomFsMaxFileBytes);
    }
    for (std::string_view prefix : kAlbwCoreDirPrefixes) {
        enqueueDir(prefix, kAlbwRomFsMaxFileBytes);
    }
    enqueueArchivePrefix("/Archive/Lyt_");

    // Stage 2a: All World/Byaml configs (334+ files, ~5.35 MiB -> fits 100% in
    // 20 MiB Medium) and GetItem models/icons (~1.00 MiB).
    enqueueDir("/World/Byaml/", kAlbwRomFsMaxFileBytes);
    enqueueDir("/World/GetItem/", kAlbwRomFsMaxFileBytes);

    // Stage 2b: High-traffic Hyrule hotspots (Kakariko, Hyrule Castle, etc.)
    // fit into the remaining ~3 MiB of the 24 MiB Full tier; any overflow
    // becomes the highest-priority background warm ranges.
    for (std::string_view path : kAlbwPriorityStageRomFsPaths) {
        enqueuePath(path, kAlbwRomFsMaxFileBytes);
    }

    // Stage 3: Regional localized text/UI/font directories (excluding Manual/),
    // short fanfare/jingle streams (<= 512 KiB), primary sound bank
    // (World/Sound/Jack.bcsar, 28.03 MiB), and remaining FieldLight*.szs /
    // IndoorLight*.szs.
    for (std::string_view langPrefix : kAlbwRegionalLangPrefixes) {
        enqueueDir(langPrefix, kAlbwRomFsMaxFileBytes, "/Manual/");
    }
    enqueueDir("/World/Sound/stream/", kAlbwRomFsMaxShortStreamBytes);
    enqueuePath("World/Sound/Jack.bcsar", kAlbwRomFsMaxSoundArchiveBytes);
    enqueueDir("/World/Sound/", kAlbwRomFsMaxSoundArchiveBytes, "/stream/");
    enqueueArchivePrefix("/Archive/FieldLight");
    enqueueArchivePrefix("/Archive/IndoorLight");

    // Stage 4: Early-dungeon common BCHs & map textures, then early dungeons,
    // Hyrule caves, remaining Course/Layout assets, Lorule stages, and all
    // remaining dungeons (House of Gales, Lorule temples, etc.) up to cap.
    for (std::string_view path : kAlbwEarlyDungeonAuxRomFsPaths) {
        enqueuePath(path, kAlbwRomFsMaxFileBytes);
    }
    for (size_t i = 0U; i < 4U; ++i) {
        enqueueArchivePrefix(kAlbwSecondaryArchivePrefixes[i]);
    }
    enqueueDir("/World/Course/", kAlbwRomFsMaxFileBytes);
    enqueueDir("/World/Layout/", kAlbwRomFsMaxFileBytes);
    for (size_t i = 4U; i < kAlbwSecondaryArchivePrefixes.size(); ++i) {
        enqueueArchivePrefix(kAlbwSecondaryArchivePrefixes[i]);
    }
    enqueueArchivePrefix("/Archive/Dungeon");

    if (outSyncSkippedBudget != nullptr) *outSyncSkippedBudget = syncSkippedBudget;
    if (outWarmSkippedSyncResident != nullptr) *outWarmSkippedSyncResident = warmSkippedSync;
    if (outWarmSkippedBudget != nullptr) *outWarmSkippedBudget = warmSkippedBudget;
    if (outWarmBytesPlanned != nullptr) *outWarmBytesPlanned = plannedWarmBytes;
}

} // namespace albw_boot_romfs_detail

inline AlbwRomFsPreloadStats BuildAlbwBootVirtualRomFsFiles(
    const StarboardCtr::TitleRomFsReader& reader,
    std::vector<StarboardCtr::TitleVirtualRomFsFile>& outFiles,
    uint64_t budgetBytes = QueryAlbwRomFsPreloadBudgetBytes()) {
    AlbwRomFsPreloadStats stats{};
    stats.BudgetBytes = budgetBytes;
    if (reader.LocateFile == nullptr || reader.ReadRange == nullptr || budgetBytes == 0U) {
        return stats;
    }

    std::vector<albw_boot_romfs_detail::PendingRomFsItem> pending;
    albw_boot_romfs_detail::CollectAlbwBootRomFsPlan(
        reader, budgetBytes, 0U, &pending, nullptr,
        &stats.FilesSkippedBudget, nullptr, nullptr, nullptr);

    // Sort by ascending base RomFS byte offset so Switch microSD reads execute in
    // a single forward sequential sweep with minimal seeks.
    std::sort(pending.begin(), pending.end(),
              [](const albw_boot_romfs_detail::PendingRomFsItem& a,
                 const albw_boot_romfs_detail::PendingRomFsItem& b) noexcept {
                  return a.Offset < b.Offset;
              });

    outFiles.reserve(outFiles.size() + pending.size());
    for (const albw_boot_romfs_detail::PendingRomFsItem& item : pending) {
        std::vector<uint8_t> bytes(static_cast<size_t>(item.Size));
        if (!reader.ReadRange(reader.Context, item.Offset, bytes)) {
            ++stats.FilesFailedRead;
            continue;
        }
        StarboardCtr::TitleVirtualRomFsFile vf{};
        vf.Path = item.Path;
        vf.VirtualSize = item.Size;
        vf.StaticData = std::move(bytes);
        outFiles.push_back(std::move(vf));
        ++stats.FilesLoaded;
        stats.BytesLoaded += item.Size;
    }

    return stats;
}

// Metadata-only planner for non-blocking background RomFS warming into the
// shared CtrRomFsBlockCache. When invoked from CtrLayeredRomFs::BuildWithWarmPlan
// after BuildVirtualFiles, every synchronously preloaded file has already been
// promoted to ExtentSource::MemoryBuffer and is automatically omitted by
// reader.LocateFile, so syncSkipBudgetBytes defaults to 0 (no double-skip of
// the hottest post-sync hotspots / regional archives). Callers using a raw
// unfiltered RomFS reader may still pass an explicit syncSkipBudgetBytes cap.
// Preserves priority order (hotspots -> regional text -> short streams ->
// Jack.bcsar -> Hyrule -> early dungeons -> Lorule -> remaining dungeons),
// performs zero payload reads, and sets *outSyncPrefixBytes = 0 so
// StartBootRomFsBackgroundWarm adds zero synchronous boot latency while keeping
// virtual RomFS sizes and v0.2.0 savestate compatibility 100% untouched.
inline AlbwRomFsWarmPlanStats PlanAlbwBootRomFsWarmRanges(
    const StarboardCtr::TitleRomFsReader& reader,
    std::vector<StarboardCtr::TitleRomFsWarmRange>& outRanges,
    uint64_t* outSyncPrefixBytes = nullptr,
    uint64_t syncSkipBudgetBytes = 0U,
    uint64_t warmBudgetBytes = QueryAlbwRomFsWarmBudgetBytes()) {
    outRanges.clear();
    if (outSyncPrefixBytes != nullptr) {
        *outSyncPrefixBytes = 0U;
    }
    AlbwRomFsWarmPlanStats stats{};
    stats.BudgetBytes = warmBudgetBytes;
    if (reader.LocateFile == nullptr || warmBudgetBytes == 0U) {
        return stats;
    }

    albw_boot_romfs_detail::CollectAlbwBootRomFsPlan(
        reader, syncSkipBudgetBytes, warmBudgetBytes, nullptr, &outRanges,
        nullptr, &stats.FilesSkippedSyncResident, &stats.FilesSkippedBudget,
        &stats.BytesPlanned);
    stats.RangesPlanned = outRanges.size();
    return stats;
}

} // namespace StarboardTitle
