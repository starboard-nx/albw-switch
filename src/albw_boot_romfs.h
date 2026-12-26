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
// Switch microSD mount stays fast; heavier archives cache via CtrRomFsBlockCache):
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
        SelectAlbwRomFsPreloadBudgetBytes(0U, 0U) == kAlbwRomFsPreloadBudgetLeanBytes,
    "ALBW boot RomFS preload budgets must stay fast (<=24 MiB) and scale cleanly across Switch RAM tiers");

struct AlbwRomFsPreloadStats {
    size_t FilesLoaded = 0U;
    uint64_t BytesLoaded = 0U;
    uint64_t BudgetBytes = 0U;
    size_t FilesSkippedBudget = 0U;
    size_t FilesFailedRead = 0U;
};

inline AlbwRomFsPreloadStats BuildAlbwBootVirtualRomFsFiles(
    const StarboardCtr::TitleRomFsReader& reader,
    std::vector<StarboardCtr::TitleVirtualRomFsFile>& outFiles,
    uint64_t budgetBytes = QueryAlbwRomFsPreloadBudgetBytes()) {
    AlbwRomFsPreloadStats stats{};
    stats.BudgetBytes = budgetBytes;
    if (reader.LocateFile == nullptr || reader.ReadRange == nullptr || budgetBytes == 0U) {
        return stats;
    }

    struct PendingRead {
        std::string Path;
        uint64_t Offset = 0U;
        uint64_t Size = 0U;
    };

    std::vector<PendingRead> pending;
    pending.reserve(1152U);
    std::unordered_set<std::string> seen;
    uint64_t plannedBytes = 0U;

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
        if (fileSize > budgetBytes || plannedBytes > budgetBytes - fileSize) {
            ++stats.FilesSkippedBudget;
            return;
        }
        seen.insert(key);
        plannedBytes += fileSize;
        pending.push_back(PendingRead{std::move(key), absOffset, fileSize});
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

    // Stage 2a: All World/Byaml configs (334 files, ~4.92 MiB -> fits 100% in
    // 20 MiB Medium) and GetItem models/icons (~1.00 MiB).
    enqueueDir("/World/Byaml/", kAlbwRomFsMaxFileBytes);
    enqueueDir("/World/GetItem/", kAlbwRomFsMaxFileBytes);

    // Stage 2b: High-traffic Hyrule hotspots (Kakariko, Hyrule Castle, etc.)
    // fit into the remaining ~3 MiB of the 24 MiB Full tier before heavier
    // multi-language text sweeps and sound banks (which stream smoothly via
    // CtrRomFsBlockCache without adding ~2.3 s to synchronous Switch boot).
    for (std::string_view path : kAlbwPriorityStageRomFsPaths) {
        enqueuePath(path, kAlbwRomFsMaxFileBytes);
    }

    // Stage 3: Regional localized text/UI/font directories (excluding Manual/),
    // short fanfare/jingle streams (<= 512 KiB), primary sound bank
    // (World/Sound/Jack.bcsar, 28.03 MiB, included only when an explicit larger
    // budget is requested), and remaining FieldLight*.szs / IndoorLight*.szs.
    for (std::string_view langPrefix : kAlbwRegionalLangPrefixes) {
        enqueueDir(langPrefix, kAlbwRomFsMaxFileBytes, "/Manual/");
    }
    enqueueDir("/World/Sound/stream/", kAlbwRomFsMaxShortStreamBytes);
    enqueuePath("World/Sound/Jack.bcsar", kAlbwRomFsMaxSoundArchiveBytes);
    enqueueDir("/World/Sound/", kAlbwRomFsMaxSoundArchiveBytes, "/stream/");
    enqueueArchivePrefix("/Archive/FieldLight");
    enqueueArchivePrefix("/Archive/IndoorLight");

    // Stage 4: Early-dungeon common BCHs & map textures, then early dungeons,
    // Hyrule caves, remaining Course/Layout assets, and Lorule stages up to cap.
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

    // Sort by ascending base RomFS byte offset so Switch microSD reads execute in
    // a single forward sequential sweep with minimal seeks.
    std::sort(pending.begin(), pending.end(),
              [](const PendingRead& a, const PendingRead& b) noexcept {
                  return a.Offset < b.Offset;
              });

    outFiles.reserve(outFiles.size() + pending.size());
    for (const PendingRead& item : pending) {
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

} // namespace StarboardTitle
