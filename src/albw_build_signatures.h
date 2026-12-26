#pragma once

// Verified EUR / USA / JPN / KOR / TWN build signatures, vtable slots, global
// manager pointers, and callee addresses for A Link Between Worlds (3DS).
// Unknown builds fail 10-word signature verification and are left untouched.

#include "starboard_build_signature.h"

#include <array>
#include <cstdint>

namespace StarboardTitle {

enum class AlbwBuildRegion : uint8_t {
    Unknown = 0,
    Europe = 1,
    NorthAmerica = 2,
    Japan = 3,
    Korea = 4,
    Taiwan = 5,
};

[[nodiscard]] constexpr const char* AlbwBuildRegionName(AlbwBuildRegion region) noexcept {
    switch (region) {
    case AlbwBuildRegion::Europe: return "EU";
    case AlbwBuildRegion::NorthAmerica: return "NA";
    case AlbwBuildRegion::Japan: return "JP";
    case AlbwBuildRegion::Korea: return "KR";
    case AlbwBuildRegion::Taiwan: return "TW";
    case AlbwBuildRegion::Unknown:
    default: return "Unknown";
    }
}

inline constexpr StarboardCtr::CodeSegmentMap kAlbwEuNaKrTwSegments{
    0x00100000U, 0x00593000U, // .text   [0x00100000 .. 0x00693000)
    0x00693000U, 0x0006C000U, // .rodata [0x00693000 .. 0x006FF000)
    0x006FF000U, 0x000B1000U, // .data   [0x006FF000 .. 0x007B0000)
};

inline constexpr StarboardCtr::CodeSegmentMap kAlbwJpSegments{
    0x00100000U, 0x00595000U, // .text   [0x00100000 .. 0x00695000)
    0x00695000U, 0x0006C000U, // .rodata [0x00695000 .. 0x00701000)
    0x00701000U, 0x000B1000U, // .data   [0x00701000 .. 0x007B2000)
};

struct AlbwBuildInfo {
    AlbwBuildRegion Region = AlbwBuildRegion::Unknown;
    StarboardCtr::CodeSegmentMap Segments{};
    std::array<StarboardCtr::SignatureWord, 10> Words{};

    // RenderCameraStereo::vtable[6] (getCamera) + pre/post cull return PCs.
    uint32_t RenderCameraStereoGetCameraSlot = 0U;
    uint32_t RenderCameraStereoGetCameraOrigPc = 0U;
    uint32_t FrustumPath1PreLr = 0U;
    uint32_t FrustumPath1PostLr = 0U;
    uint32_t FrustumPath2PreLr = 0U;
    uint32_t FrustumPath2PostLr = 0U;

    // sead::LookAtCamera::vtable[4] (doUpdateMatrix) + GameCamera caller LR.
    uint32_t LookAtCameraDoUpdateMatrixSlot = 0U;
    uint32_t LookAtCameraDoUpdateMatrixOrigPc = 0U;
    uint32_t GameCameraUpdateLookAtRetLr = 0U;

    // Global manager pointers and verified vtables.
    uint32_t EventMgrStaticPtr = 0U;
    uint32_t StageMgrStaticPtr = 0U;
    uint32_t PlayerMgrStaticPtr = 0U;
    uint32_t CameraMgrStaticPtr = 0U;
    uint32_t GameCameraVtable = 0U;
    uint32_t CameraQuakeVtable = 0U;
    uint32_t EventFlagMgrStaticPtr = 0U;
    uint32_t UiMgrStaticPtr = 0U;
    uint32_t FieldMapVtable = 0U;

    // Direct guest menu actions (PauseMenu::vtable[20] + callees) and
    // overworld BorderPreloadTrigger::vtable anti-thrash hook.
    uint32_t PauseMenuVtableSlot = 0U;
    uint32_t PauseMenuCalcOrigPc = 0U;
    uint32_t PauseMenuCanTogglePc = 0U;
    uint32_t UiMgrOpenPauseMenuPc = 0U;
    uint32_t UiMgrClosePauseMenuPc = 0U;
    uint32_t PauseMenuChangeStatePc = 0U;
    uint32_t FieldMapChangeStatePc = 0U;
    uint32_t MainSystemChangeStatePc = 0U;
    uint32_t UiMgrCanOpenWarpPc = 0U;
    uint32_t PlayerMgrTryUseBellPc = 0U;
    uint32_t FieldMapPlacePinAnimatedPc = 0U;
    uint32_t FieldMapRefreshPinStockPc = 0U;
    uint32_t FieldMapSavePinsPc = 0U;
    uint32_t BorderPreloadTriggerVtableSlot = 0U;
    uint32_t BorderPreloadTriggerCalcOrigPc = 0U;
    uint32_t DungeonMapVtable = 0U;
    uint32_t DungeonMapResetToPlayerFloorPc = 0U;
    uint32_t SkipBtnChangeStatePc = 0U;
    // Native 3DS Item-Menu world freeze + 40% BGM ducking (GameMgr::setPause
    // + SoundMgr::enterItemMenu / exitItemMenu, verified across all 5 regions).
    uint32_t GameMgrStaticPtr = 0U;
    uint32_t SoundMgrStaticPtr = 0U;
    uint32_t GameMgrSetPausePc = 0U;
    uint32_t SoundMgrEnterItemMenuPc = 0U;
    uint32_t SoundMgrExitItemMenuPc = 0U;
    // CullMgr synchronous camera-cut stale-entry clear (all 5 regions).
    uint32_t CullMgrStaticPtr = 0U;
    uint32_t CullMgrVtable = 0U;
    // FieldMap::vtable[3] (FieldMap::calc) original PC for savestate-safe
    // post-base::calc pan tracking before FieldMap::updatePan updates panes.
    uint32_t FieldMapCalcOrigPc = 0U;
    // PlayerAction 178-entry descriptor table in .data (16-byte stride,
    // +0x04 flags bit 0x100 = native silent invulnerability, all 5 regions).
    uint32_t ActionTableAddr = 0U;

    // sead::SafeString / SarcArchive / Map submesh-scanner native acceleration
    // (verified across all 5 regions: EU/NA/JP/KR/TW; 0 on unverified builds so they fail closed).
    uint32_t SafeStringBaseVtable = 0U;
    uint32_t SafeStringBaseAssureSlot = 0U;
    uint32_t SafeStringBaseAssurePc = 0U;
    uint32_t BufferedSafeStringAssurePc = 0U;
    uint32_t SafeStringRfindIndexPc = 0U;
    uint32_t SafeStringIncludePc = 0U;
    uint32_t SafeStringFindIndexPc = 0U;
    uint32_t SafeStringIsEqualPc = 0U;
    uint32_t SafeStringComparenPc = 0U;
    uint32_t SarcConvertPathSlotA = 0U;
    uint32_t SarcConvertPathSlotB = 0U;
    uint32_t SarcConvertPathPc = 0U;
    uint32_t SlitScannerPc = 0U;
    uint32_t BeforeAfterScannerPc = 0U;
    uint32_t BeforeAfterBeforeObj = 0U;
    uint32_t BeforeAfterAfterObj = 0U;
    uint32_t AreaTableScannerPc = 0U;
    uint32_t AreaTableAddr = 0U;
    uint32_t MapFieldIncludeBlxPc = 0U;
    uint32_t MapFixedOnCreatePc = 0U;
    std::array<uint32_t, 4> MapFixedOnCreateSlots{};
    uint32_t RfindCallerVirtualSlot = 0U;
    uint32_t RfindCallerVirtualPc = 0U;
    std::array<uint32_t, 7> MapFactorySlots{};
    std::array<uint32_t, 7> MapFactoryOrigPcs{};
    // Archive::getFile (vtable[2] on Archive subclasses, 2 slots across all 5 regions).
    uint32_t ArchiveGetFileSlotA = 0U;
    uint32_t ArchiveGetFileSlotB = 0U;
    uint32_t ArchiveGetFilePc = 0U;
    // FlowRunner::vtable[7] (isEventDone) + RailMgr static pointer (all 5 regions)
    // for authentic FieldLight_A17 Gulley reverse rail-walk exit.
    uint32_t FlowRunnerIsEventDoneVtableSlot = 0U;
    uint32_t FlowRunnerIsEventDoneOrigPc = 0U;
    uint32_t RailMgrStaticPtr = 0U;
};

inline constexpr std::array<AlbwBuildInfo, 5> kAlbwKnownBuilds{{
    // Europe v0 (CTR-P-BZLP, 00040000000EC400)
    {
        AlbwBuildRegion::Europe,
        kAlbwEuNaKrTwSegments,
        {{
            {0x001312BCU, 0xE92D4FF0U},
            {0x00131454U, 0xE12FFF32U},
            {0x00131490U, 0xEB0B2746U},
            {0x001317DCU, 0xE12FFF32U},
            {0x00132148U, 0xE12FFF32U},
            {0x002D4028U, 0xE59005F8U},
            {0x00351BCCU, 0xE5900184U},
            {0x003FB1B0U, 0xE92D40F0U},
            {0x0055A3A0U, 0xE3510000U},
            {0x006E634CU, 0x0055A388U},
        }},
        0x006E6344U, // RenderCameraStereo::vtable[6]
        0x0055A3A0U, // RenderCameraStereo::getCamera
        0x00131458U, // Path 1 Pre-Cull LR
        0x00131580U, // Path 1 Post-Cull LR
        0x001317E0U, // Path 2 Pre-Cull LR
        0x0013214CU, // Path 2 Post-Cull LR
        0x006F5118U, // sead::LookAtCamera::vtable[4]
        0x0057DA98U, // sead::LookAtCamera::doUpdateMatrix
        0x00121BCCU, // GameCamera call-site LR
        0x00712450U, // EventMgr*
        0x00709DF8U, // StageMgr*
        0x0070FB60U, // PlayerMgr*
        0x00708998U, // CameraMgr*
        0x006C57FCU, // GameCamera vtable
        0x006E3498U, // CameraQuake vtable
        0x0070B728U, // EventFlagMgr*
        0x007142C8U, // UiMgr*
        0x006F1A4CU, // FieldMap vtable
        0x006F1864U, // PauseMenu::vtable[20]
        0x00442C6CU, // PauseMenu::calc
        0x005740B0U, // PauseMenu::canTogglePause
        0x00518F7CU, // UiMgr::openPauseMenu
        0x0051C524U, // UiMgr::closePauseMenu
        0x0066C864U, // StateMgr<PauseMenu>::changeState
        0x0066CC30U, // StateMgr<FieldMap>::changeState
        0x0066C3FCU, // StateMgr<MainSystem>::changeState
        0x0058D860U, // UiMgr::canOpenMenu
        0x00290490U, // PlayerMgr::tryUseBell
        0x00446A40U, // FieldMap::placePinAnimated
        0x004486D8U, // FieldMap::refreshPinStock
        0x00446800U, // FieldMap::savePinsToPlayerData
        0x006EBB10U, // BorderPreloadTrigger::vtable
        0x004C5D00U, // BorderPreloadTrigger::calc
        0x006F2618U, // DungeonMap vtable
        0x00466AF0U, // DungeonMap::resetToPlayerFloor
        0x0066F290U, // StateMgr<Cm_SkipB>::changeState
        0x00712468U, // GameMgr*
        0x00711F50U, // SoundMgr*
        0x0014AE1CU, // GameMgr::setPause
        0x004EC710U, // SoundMgr::enterItemMenu
        0x004EC604U, // SoundMgr::exitItemMenu
        0x0070B928U, // g_CullMgr
        0x006EF67CU, // CullMgr vtable
        0x0044B23CU, // FieldMap::calc (vtable[3])
        0x007111A8U, // PlayerAction descriptor table (178 entries, .data)
        0x006F5988U, // sead::SafeStringBase<char> vtable
        0x006F5990U, // sead::SafeStringBase<char>::vtable[2] (assureTerminationImpl)
        0x006916C4U, // SafeStringBase<char>::assureTerminationImpl (bx lr)
        0x00691BA8U, // BufferedSafeStringBase<char>::assureTerminationImpl
        0x00691540U, // SafeStringBase<char>::rfindIndex
        0x006916C8U, // SafeStringBase<char>::include
        0x006919B0U, // SafeStringBase<char>::findIndex
        0x0069185CU, // SafeStringBase<char>::isEqual
        0x006918E4U, // SafeStringBase<char>::comparen
        0x006D6908U, // SarcArchive::convertPathToEntryID vtable slot A
        0x006F673CU, // SarcArchive::convertPathToEntryID vtable slot B
        0x004935C4U, // SarcArchive::convertPathToEntryID
        0x004D188CU, // slit_on/slit_off submesh visibility scanner
        0x001340A4U, // before/after submesh visibility scanner
        0x0070C890U, // static SafeString("before")
        0x0070C898U, // static SafeString("after")
        0x001B975CU, // area-name table substring scanner
        0x0070C4B0U, // area-name table header (count, basePtr)
        0x004D20B4U, // MapField inlined SafeString::include blx r1
        0x004D2D48U, // MapFixed::onCreate
        {{0x006D3D7CU, 0x006D3E34U, 0x006DBCA8U, 0x006EC0B0U}},
        0x006DF784U, // rfindIndex virtual caller vtable slot
        0x0030CC5CU, // rfindIndex virtual caller
        {{0x007669CCU, 0x00766D34U, 0x00766764U, 0x007676D4U, 0x00768564U, 0x0076793CU, 0x00767E0CU}},
        {{0x0060A720U, 0x0060A74CU, 0x0060299CU, 0x006069BCU, 0x006069E8U, 0x00604B58U, 0x00604BB8U}},
        0x006D7864U, // Archive::getFile vtable slot A
        0x006EFF24U, // Archive::getFile vtable slot B
        0x003FF0B8U, // Archive::getFile
        0x006DF76CU, // FlowRunner::vtable[7] (isEventDone)
        0x0030A590U, // FlowRunner::isEventDone
        0x0070C8E0U, // RailMgr*
    },
    // North America v0 (CTR-P-BZLE, 00040000000EC300)
    {
        AlbwBuildRegion::NorthAmerica,
        kAlbwEuNaKrTwSegments,
        {{
            {0x001312BCU, 0xE92D4FF0U},
            {0x00131454U, 0xE12FFF32U},
            {0x00131490U, 0xEB0B274EU},
            {0x001317DCU, 0xE12FFF32U},
            {0x00132148U, 0xE12FFF32U},
            {0x002D404CU, 0xE59005F8U},
            {0x00351BF0U, 0xE5900184U},
            {0x003FB1D0U, 0xE92D40F0U},
            {0x0055A3C8U, 0xE3510000U},
            {0x006E634CU, 0x0055A3B0U},
        }},
        0x006E6344U, // RenderCameraStereo::vtable[6]
        0x0055A3C8U, // RenderCameraStereo::getCamera
        0x00131458U, // Path 1 Pre-Cull LR
        0x00131580U, // Path 1 Post-Cull LR
        0x001317E0U, // Path 2 Pre-Cull LR
        0x0013214CU, // Path 2 Post-Cull LR
        0x006F5118U, // sead::LookAtCamera::vtable[4]
        0x0057DAC0U, // sead::LookAtCamera::doUpdateMatrix
        0x00121BCCU, // GameCamera call-site LR
        0x00712450U, // EventMgr*
        0x00709DF8U, // StageMgr*
        0x0070FB60U, // PlayerMgr*
        0x00708998U, // CameraMgr*
        0x006C57FCU, // GameCamera vtable
        0x006E3498U, // CameraQuake vtable
        0x0070B728U, // EventFlagMgr*
        0x007142C8U, // UiMgr*
        0x006F1A4CU, // FieldMap vtable
        0x006F1864U, // PauseMenu::vtable[20]
        0x00442C8CU, // PauseMenu::calc
        0x005740D8U, // PauseMenu::canTogglePause
        0x00518FA4U, // UiMgr::openPauseMenu
        0x0051C54CU, // UiMgr::closePauseMenu
        0x0066C88CU, // StateMgr<PauseMenu>::changeState
        0x0066CC58U, // StateMgr<FieldMap>::changeState
        0x0066C424U, // StateMgr<MainSystem>::changeState
        0x0058D888U, // UiMgr::canOpenMenu
        0x00290468U, // PlayerMgr::tryUseBell
        0x00446A68U, // FieldMap::placePinAnimated
        0x00448700U, // FieldMap::refreshPinStock
        0x00446828U, // FieldMap::savePinsToPlayerData
        0x006EBB10U, // BorderPreloadTrigger::vtable
        0x004C5D28U, // BorderPreloadTrigger::calc
        0x006F2618U, // DungeonMap vtable
        0x00466B18U, // DungeonMap::resetToPlayerFloor
        0x0066F2B8U, // StateMgr<Cm_SkipB>::changeState
        0x00712468U, // GameMgr*
        0x00711F50U, // SoundMgr*
        0x0014AE1CU, // GameMgr::setPause
        0x004EC738U, // SoundMgr::enterItemMenu
        0x004EC62CU, // SoundMgr::exitItemMenu
        0x0070B928U, // g_CullMgr
        0x006EF67CU, // CullMgr vtable
        0x0044B264U, // FieldMap::calc (vtable[3])
        0x007111A8U, // PlayerAction descriptor table (178 entries, .data)
        0x006F5988U, // sead::SafeStringBase<char> vtable
        0x006F5990U, // sead::SafeStringBase<char>::vtable[2] (assureTerminationImpl)
        0x006916ECU, // SafeStringBase<char>::assureTerminationImpl (bx lr)
        0x00691BD0U, // BufferedSafeStringBase<char>::assureTerminationImpl
        0x00691568U, // SafeStringBase<char>::rfindIndex
        0x006916F0U, // SafeStringBase<char>::include
        0x006919D8U, // SafeStringBase<char>::findIndex
        0x00691884U, // SafeStringBase<char>::isEqual
        0x0069190CU, // SafeStringBase<char>::comparen
        0x006D6908U, // SarcArchive::convertPathToEntryID vtable slot A
        0x006F673CU, // SarcArchive::convertPathToEntryID vtable slot B
        0x004935ECU, // SarcArchive::convertPathToEntryID
        0x004D18B4U, // slit_on/slit_off submesh visibility scanner
        0x001340A4U, // before/after submesh visibility scanner
        0x0070C890U, // static SafeString("before")
        0x0070C898U, // static SafeString("after")
        0x001B975CU, // area-name table substring scanner
        0x0070C4B0U, // area-name table header (count, basePtr)
        0x004D20DCU, // MapField inlined SafeString::include blx r1
        0x004D2D70U, // MapFixed::onCreate
        {{0x006D3D7CU, 0x006D3E34U, 0x006DBCA8U, 0x006EC0B0U}},
        0x006DF784U, // rfindIndex virtual caller vtable slot
        0x0030CC80U, // rfindIndex virtual caller
        {{0x007669CCU, 0x00766D34U, 0x00766764U, 0x007676D4U, 0x00768564U, 0x0076793CU, 0x00767E0CU}},
        {{0x0060A748U, 0x0060A774U, 0x006029C4U, 0x006069E4U, 0x00606A10U, 0x00604B80U, 0x00604BE0U}},
        0x006D7864U, // Archive::getFile vtable slot A
        0x006EFF24U, // Archive::getFile vtable slot B
        0x003FF0D8U, // Archive::getFile
        0x006DF76CU, // FlowRunner::vtable[7] (isEventDone)
        0x0030A5B4U, // FlowRunner::isEventDone
        0x0070C8E0U, // RailMgr*
    },
    // Japan v0 (CTR-P-BZLJ, 00040000000EC200)
    {
        AlbwBuildRegion::Japan,
        kAlbwJpSegments,
        {{
            {0x00131544U, 0xE92D4FF0U},
            {0x001316DCU, 0xE12FFF32U},
            {0x00131718U, 0xEB0B2B98U},
            {0x00131A64U, 0xE12FFF32U},
            {0x001323D0U, 0xE12FFF32U},
            {0x002D53ACU, 0xE59005F8U},
            {0x00352F50U, 0xE5900184U},
            {0x003FC580U, 0xE92D40F0U},
            {0x0055BE98U, 0xE3510000U},
            {0x006E83B0U, 0x0055BE80U},
        }},
        0x006E83A8U, // RenderCameraStereo::vtable[6]
        0x0055BE98U, // RenderCameraStereo::getCamera
        0x001316E0U, // Path 1 Pre-Cull LR
        0x00131808U, // Path 1 Post-Cull LR
        0x00131A68U, // Path 2 Pre-Cull LR
        0x001323D4U, // Path 2 Post-Cull LR
        0x006F718CU, // sead::LookAtCamera::vtable[4]
        0x0057F590U, // sead::LookAtCamera::doUpdateMatrix
        0x00121BCCU, // GameCamera call-site LR
        0x00714458U, // EventMgr*
        0x0070BDF8U, // StageMgr*
        0x00711B68U, // PlayerMgr*
        0x0070A998U, // CameraMgr*
        0x006C77FCU, // GameCamera vtable
        0x006E54FCU, // CameraQuake vtable
        0x0070D728U, // EventFlagMgr*
        0x007162D0U, // UiMgr*
        0x006F3AC0U, // FieldMap vtable
        0x006F38D8U, // PauseMenu::vtable[20]
        0x004441D0U, // PauseMenu::calc
        0x00575BA8U, // PauseMenu::canTogglePause
        0x0051A780U, // UiMgr::openPauseMenu
        0x0051DD28U, // UiMgr::closePauseMenu
        0x0066E5C4U, // StateMgr<PauseMenu>::changeState
        0x0066E990U, // StateMgr<FieldMap>::changeState
        0x0066E15CU, // StateMgr<MainSystem>::changeState
        0x0058F44CU, // UiMgr::canOpenMenu
        0x00291654U, // PlayerMgr::tryUseBell
        0x00448018U, // FieldMap::placePinAnimated
        0x00449CB0U, // FieldMap::refreshPinStock
        0x00447DD8U, // FieldMap::savePinsToPlayerData
        0x006EDB74U, // BorderPreloadTrigger::vtable
        0x004C7504U, // BorderPreloadTrigger::calc
        0x006F468CU, // DungeonMap vtable
        0x00468128U, // DungeonMap::resetToPlayerFloor
        0x00670FF0U, // StateMgr<Cm_SkipB>::changeState
        0x00714470U, // GameMgr*
        0x00713F58U, // SoundMgr*
        0x0014B0C8U, // GameMgr::setPause
        0x004EDF14U, // SoundMgr::enterItemMenu
        0x004EDE08U, // SoundMgr::exitItemMenu
        0x0070D928U, // g_CullMgr
        0x006F16E0U, // CullMgr vtable
        0x0044C814U, // FieldMap::calc (vtable[3])
        0x007131B0U, // PlayerAction descriptor table (178 entries, .data)
        0x006F79FCU, // sead::SafeStringBase<char> vtable
        0x006F7A04U, // sead::SafeStringBase<char>::vtable[2] (assureTerminationImpl)
        0x006936F8U, // SafeStringBase<char>::assureTerminationImpl (bx lr)
        0x00693BDCU, // BufferedSafeStringBase<char>::assureTerminationImpl
        0x00693574U, // SafeStringBase<char>::rfindIndex
        0x006936FCU, // SafeStringBase<char>::include
        0x006939E4U, // SafeStringBase<char>::findIndex
        0x00693890U, // SafeStringBase<char>::isEqual
        0x00693918U, // SafeStringBase<char>::comparen
        0x006D896CU, // SarcArchive::convertPathToEntryID vtable slot A
        0x006F87B0U, // SarcArchive::convertPathToEntryID vtable slot B
        0x00494D14U, // SarcArchive::convertPathToEntryID
        0x004D3090U, // slit_on/slit_off submesh visibility scanner
        0x0013432CU, // before/after submesh visibility scanner
        0x0070E890U, // static SafeString("before")
        0x0070E898U, // static SafeString("after")
        0x001B9D44U, // area-name table substring scanner
        0x0070E4B0U, // area-name table header (count, basePtr)
        0x004D38B8U, // MapField inlined SafeString::include blx r1
        0x004D454CU, // MapFixed::onCreate
        {{0x006D5DE0U, 0x006D5E98U, 0x006DDD0CU, 0x006EE114U}},
        0x006E17E8U, // rfindIndex virtual caller vtable slot
        0x0030DFE0U, // rfindIndex virtual caller
        {{0x007689D4U, 0x00768D3CU, 0x0076876CU, 0x007696DCU, 0x0076A56CU, 0x00769944U, 0x00769E14U}},
        {{0x0060C480U, 0x0060C4ACU, 0x006046FCU, 0x0060871CU, 0x00608748U, 0x006068B8U, 0x00606918U}},
        0x006D98C8U, // Archive::getFile vtable slot A
        0x006F1F98U, // Archive::getFile vtable slot B
        0x00400488U, // Archive::getFile
        0x006E17D0U, // FlowRunner::vtable[7] (isEventDone)
        0x0030B914U, // FlowRunner::isEventDone
        0x0070E8E0U, // RailMgr*
    },
    // Korea v0 (CTR-P-BZLK, 0004000000115800)
    {
        AlbwBuildRegion::Korea,
        kAlbwEuNaKrTwSegments,
        {{
            {0x001312E4U, 0xE92D4FF0U},
            {0x0013147CU, 0xE12FFF32U},
            {0x001314B8U, 0xEB0B27FCU},
            {0x00131804U, 0xE12FFF32U},
            {0x00132170U, 0xE12FFF32U},
            {0x002D42A8U, 0xE59005F8U},
            {0x00351E7CU, 0xE5900184U},
            {0x003FB4B0U, 0xE92D40F0U},
            {0x0055A76CU, 0xE3510000U},
            {0x006E634CU, 0x0055A754U},
        }},
        0x006E6344U, // RenderCameraStereo::vtable[6]
        0x0055A76CU, // RenderCameraStereo::getCamera
        0x00131480U, // Path 1 Pre-Cull LR
        0x001315A8U, // Path 1 Post-Cull LR
        0x00131808U, // Path 2 Pre-Cull LR
        0x00132174U, // Path 2 Post-Cull LR
        0x006F5118U, // sead::LookAtCamera::vtable[4]
        0x0057DE64U, // sead::LookAtCamera::doUpdateMatrix
        0x00121BF4U, // GameCamera call-site LR
        0x00712450U, // EventMgr*
        0x00709DF8U, // StageMgr*
        0x0070FB60U, // PlayerMgr*
        0x00708998U, // CameraMgr*
        0x006C57FCU, // GameCamera vtable
        0x006E3498U, // CameraQuake vtable
        0x0070B728U, // EventFlagMgr*
        0x007142F8U, // UiMgr*
        0x006F1A4CU, // FieldMap vtable
        0x006F1864U, // PauseMenu::vtable[20]
        0x00442F50U, // PauseMenu::calc
        0x0057447CU, // PauseMenu::canTogglePause
        0x00519348U, // UiMgr::openPauseMenu
        0x0051C8F0U, // UiMgr::closePauseMenu
        0x0066CCE8U, // StateMgr<PauseMenu>::changeState
        0x0066D0B4U, // StateMgr<FieldMap>::changeState
        0x0066C880U, // StateMgr<MainSystem>::changeState
        0x0058DC2CU, // UiMgr::canOpenMenu
        0x00290734U, // PlayerMgr::tryUseBell
        0x00446D24U, // FieldMap::placePinAnimated
        0x00448998U, // FieldMap::refreshPinStock
        0x00446AE4U, // FieldMap::savePinsToPlayerData
        0x006EBB10U, // BorderPreloadTrigger::vtable
        0x004C60B4U, // BorderPreloadTrigger::calc
        0x006F2618U, // DungeonMap vtable
        0x00466DB0U, // DungeonMap::resetToPlayerFloor
        0x0066F714U, // StateMgr<Cm_SkipB>::changeState
        0x00712468U, // GameMgr*
        0x00711F50U, // SoundMgr*
        0x0014AE50U, // GameMgr::setPause
        0x004ECAD8U, // SoundMgr::enterItemMenu
        0x004EC9CCU, // SoundMgr::exitItemMenu
        0x0070B928U, // g_CullMgr
        0x006EF67CU, // CullMgr vtable
        0x0044B4FCU, // FieldMap::calc (vtable[3])
        0x007111A8U, // PlayerAction descriptor table (178 entries, .data)
        0x006F5988U, // sead::SafeStringBase<char> vtable
        0x006F5990U, // sead::SafeStringBase<char>::vtable[2] (assureTerminationImpl)
        0x00691B48U, // SafeStringBase<char>::assureTerminationImpl (bx lr)
        0x0069202CU, // BufferedSafeStringBase<char>::assureTerminationImpl
        0x006919C4U, // SafeStringBase<char>::rfindIndex
        0x00691B4CU, // SafeStringBase<char>::include
        0x00691E34U, // SafeStringBase<char>::findIndex
        0x00691CE0U, // SafeStringBase<char>::isEqual
        0x00691D68U, // SafeStringBase<char>::comparen
        0x006D6908U, // SarcArchive::convertPathToEntryID vtable slot A
        0x006F673CU, // SarcArchive::convertPathToEntryID vtable slot B
        0x004938F4U, // SarcArchive::convertPathToEntryID
        0x004D1C40U, // slit_on/slit_off submesh visibility scanner
        0x001340CCU, // before/after submesh visibility scanner
        0x0070C890U, // static SafeString("before")
        0x0070C898U, // static SafeString("after")
        0x001B998CU, // area-name table substring scanner
        0x0070C4B0U, // area-name table header (count, basePtr)
        0x004D2468U, // MapField inlined SafeString::include blx r1
        0x004D3110U, // MapFixed::onCreate
        {{0x006D3D7CU, 0x006D3E34U, 0x006DBCA8U, 0x006EC0B0U}},
        0x006DF784U, // rfindIndex virtual caller vtable slot
        0x0030CEE4U, // rfindIndex virtual caller
        {{0x007669FCU, 0x00766D64U, 0x00766794U, 0x00767704U, 0x00768594U, 0x0076796CU, 0x00767E3CU}},
        {{0x0060ABA4U, 0x0060ABD0U, 0x00602DF0U, 0x00606E40U, 0x00606E6CU, 0x00604FACU, 0x0060500CU}},
        0x006D7864U, // Archive::getFile vtable slot A
        0x006EFF24U, // Archive::getFile vtable slot B
        0x003FF3B8U, // Archive::getFile
        0x006DF76CU, // FlowRunner::vtable[7] (isEventDone)
        0x0030A818U, // FlowRunner::isEventDone
        0x0070C8E0U, // RailMgr*
    },
    // Taiwan v0 (CTR-P-BZLZ, 0004000000115700)
    {
        AlbwBuildRegion::Taiwan,
        kAlbwEuNaKrTwSegments,
        {{
            {0x001312E4U, 0xE92D4FF0U},
            {0x0013147CU, 0xE12FFF32U},
            {0x001314B8U, 0xEB0B278EU},
            {0x00131804U, 0xE12FFF32U},
            {0x00132170U, 0xE12FFF32U},
            {0x002D416CU, 0xE59005F8U},
            {0x00351D18U, 0xE5900184U},
            {0x003FB2F8U, 0xE92D40F0U},
            {0x0055A594U, 0xE3510000U},
            {0x006E634CU, 0x0055A57CU},
        }},
        0x006E6344U, // RenderCameraStereo::vtable[6]
        0x0055A594U, // RenderCameraStereo::getCamera
        0x00131480U, // Path 1 Pre-Cull LR
        0x001315A8U, // Path 1 Post-Cull LR
        0x00131808U, // Path 2 Pre-Cull LR
        0x00132174U, // Path 2 Post-Cull LR
        0x006F5118U, // sead::LookAtCamera::vtable[4]
        0x0057DC8CU, // sead::LookAtCamera::doUpdateMatrix
        0x00121BF4U, // GameCamera call-site LR
        0x00712450U, // EventMgr*
        0x00709DF8U, // StageMgr*
        0x0070FB60U, // PlayerMgr*
        0x00708998U, // CameraMgr*
        0x006C57FCU, // GameCamera vtable
        0x006E3498U, // CameraQuake vtable
        0x0070B728U, // EventFlagMgr*
        0x007142F8U, // UiMgr*
        0x006F1A4CU, // FieldMap vtable
        0x006F1864U, // PauseMenu::vtable[20]
        0x00442DDCU, // PauseMenu::calc
        0x005742A4U, // PauseMenu::canTogglePause
        0x00519170U, // UiMgr::openPauseMenu
        0x0051C718U, // UiMgr::closePauseMenu
        0x0066CB10U, // StateMgr<PauseMenu>::changeState
        0x0066CEDCU, // StateMgr<FieldMap>::changeState
        0x0066C6A8U, // StateMgr<MainSystem>::changeState
        0x0058DA54U, // UiMgr::canOpenMenu
        0x002904F0U, // PlayerMgr::tryUseBell
        0x00446BB8U, // FieldMap::placePinAnimated
        0x0044882CU, // FieldMap::refreshPinStock
        0x00446978U, // FieldMap::savePinsToPlayerData
        0x006EBB10U, // BorderPreloadTrigger::vtable
        0x004C5EDCU, // BorderPreloadTrigger::calc
        0x006F2618U, // DungeonMap vtable
        0x00466C48U, // DungeonMap::resetToPlayerFloor
        0x0066F53CU, // StateMgr<Cm_SkipB>::changeState
        0x00712468U, // GameMgr*
        0x00711F50U, // SoundMgr*
        0x0014AE50U, // GameMgr::setPause
        0x004EC900U, // SoundMgr::enterItemMenu
        0x004EC7F4U, // SoundMgr::exitItemMenu
        0x0070B928U, // g_CullMgr
        0x006EF67CU, // CullMgr vtable
        0x0044B390U, // FieldMap::calc (vtable[3])
        0x007111A8U, // PlayerAction descriptor table (178 entries, .data)
        0x006F5988U, // sead::SafeStringBase<char> vtable
        0x006F5990U, // sead::SafeStringBase<char>::vtable[2] (assureTerminationImpl)
        0x00691970U, // SafeStringBase<char>::assureTerminationImpl (bx lr)
        0x00691E54U, // BufferedSafeStringBase<char>::assureTerminationImpl
        0x006917ECU, // SafeStringBase<char>::rfindIndex
        0x00691974U, // SafeStringBase<char>::include
        0x00691C5CU, // SafeStringBase<char>::findIndex
        0x00691B08U, // SafeStringBase<char>::isEqual
        0x00691B90U, // SafeStringBase<char>::comparen
        0x006D6908U, // SarcArchive::convertPathToEntryID vtable slot A
        0x006F673CU, // SarcArchive::convertPathToEntryID vtable slot B
        0x0049371CU, // SarcArchive::convertPathToEntryID
        0x004D1A68U, // slit_on/slit_off submesh visibility scanner
        0x001340CCU, // before/after submesh visibility scanner
        0x0070C890U, // static SafeString("before")
        0x0070C898U, // static SafeString("after")
        0x001B9794U, // area-name table substring scanner
        0x0070C4B0U, // area-name table header (count, basePtr)
        0x004D2290U, // MapField inlined SafeString::include blx r1
        0x004D2F38U, // MapFixed::onCreate
        {{0x006D3D7CU, 0x006D3E34U, 0x006DBCA8U, 0x006EC0B0U}},
        0x006DF784U, // rfindIndex virtual caller vtable slot
        0x0030CDA8U, // rfindIndex virtual caller
        {{0x007669FCU, 0x00766D64U, 0x00766794U, 0x00767704U, 0x00768594U, 0x0076796CU, 0x00767E3CU}},
        {{0x0060A9CCU, 0x0060A9F8U, 0x00602C18U, 0x00606C68U, 0x00606C94U, 0x00604DD4U, 0x00604E34U}},
        0x006D7864U, // Archive::getFile vtable slot A
        0x006EFF24U, // Archive::getFile vtable slot B
        0x003FF200U, // Archive::getFile
        0x006DF76CU, // FlowRunner::vtable[7] (isEventDone)
        0x0030A6DCU, // FlowRunner::isEventDone
        0x0070C8E0U, // RailMgr*
    },
}};

static_assert(StarboardCtr::ValidateBuildSignatureTable(kAlbwKnownBuilds, 6U, true),
              "kAlbwKnownBuilds must have strictly ascending immutable .text/.rodata signatures with >=6 word separation");

} // namespace StarboardTitle
