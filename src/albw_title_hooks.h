#pragma once

#include "albw_hooks_entry.h"
#include "albw_overworld_lod.h"
#include "ctr_title_profile.h"
#include "starboard_title_hooks.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace StarboardTitle {

// Strictly sorted DSP waveform fingerprints mapped to generic HD Rumble
// tactile presets (zero game audio data or symbol names).
inline constexpr std::array<StarboardCtr::DspHapticRule, 67> kAlbwDspHaptics{{
    {0x011f4834dd5df845ULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x0152c929dd94a170ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x053deca432d69ac5ULL, StarboardCtr::HdRumblePreset::WarpShimmer, 0.72F, 140U},
    {0x07ace18eb5d43f02ULL, StarboardCtr::HdRumblePreset::Explosion, 0.95F, 95U},
    {0x07f84cffde4c42ffULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x0a0a8a33aed01ecaULL, StarboardCtr::HdRumblePreset::WallClink, 0.66F, 55U},
    {0x0f6a0885a3bb821eULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x0fb2d68b267f3ceaULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0x10cf0b7dbd170479ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x131f0ecf2fb9f1b3ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x1376f0cee4969727ULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x1676352307cd2365ULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0x18782c65f5a17152ULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0x1c30e6abbf2186e4ULL, StarboardCtr::HdRumblePreset::Explosion, 0.95F, 95U},
    {0x1c737d6d25f12915ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0x1ce45611f477fdc0ULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x2251abd4c79f256eULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0x35893121f3493db3ULL, StarboardCtr::HdRumblePreset::WallClink, 0.66F, 55U},
    {0x397366aa7e1b5aceULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x3a78860af80d026eULL, StarboardCtr::HdRumblePreset::Explosion, 0.95F, 95U},
    {0x3bfb225ae5ff5a3eULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x3d6d6c225ee6d3a8ULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x3ffc6b4652d009e7ULL, StarboardCtr::HdRumblePreset::BreakShatter, 0.80F, 60U},
    {0x44a98a29e97a2a4fULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x4603d75cf6c1bd54ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0x47c029ed61284fbbULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x49ce5baab5de33d6ULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0x5377b2959d0eba54ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x53e530f7dead8216ULL, StarboardCtr::HdRumblePreset::WallClink, 0.66F, 55U},
    {0x58c11fb36566a97bULL, StarboardCtr::HdRumblePreset::WarpShimmer, 0.72F, 140U},
    {0x5dae8d0664aee203ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x619a3ddf3f9621c3ULL, StarboardCtr::HdRumblePreset::WallClink, 0.66F, 55U},
    {0x61b4f275b938a1f8ULL, StarboardCtr::HdRumblePreset::BreakShatter, 0.80F, 60U},
    {0x61f4d6af3324579fULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x626da14a6cdfe6b4ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x64136a6e435667b2ULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0x6422a1e6e30d15bdULL, StarboardCtr::HdRumblePreset::BreakShatter, 0.80F, 60U},
    {0x697c0dffe3899731ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x6cdc2da4f9cb3651ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0x7ac1caa98d0209b5ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x8be73e73a5b0ac99ULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0x8d2df33bfa396efbULL, StarboardCtr::HdRumblePreset::BreakShatter, 0.80F, 60U},
    {0x8e2f69af7c3e8e8fULL, StarboardCtr::HdRumblePreset::BreakShatter, 0.80F, 60U},
    {0x8e3e03d05d77be86ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0x9bdffc5f960b6ffcULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0x9faceca0bb632747ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0xa421fa2060ddecceULL, StarboardCtr::HdRumblePreset::CoinSparkle, 0.48F, 35U},
    {0xa85a5b6a82766a8aULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0xaaeb6c7acc46d918ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0xb2de4323b10fa3e2ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0xb3393ee9bca28b74ULL, StarboardCtr::HdRumblePreset::WarpShimmer, 0.72F, 140U},
    {0xb4ada02cee3a64f2ULL, StarboardCtr::HdRumblePreset::CoinSparkle, 0.48F, 35U},
    {0xbcf124603fd0e3adULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0xc829f67ca3863b91ULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0xcb77a89fb93151bbULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0xcf4b9ad95134d310ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0xd059e6d0e283a5cbULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0xd4d58bc763968031ULL, StarboardCtr::HdRumblePreset::CoinSparkle, 0.48F, 35U},
    {0xdf6431896a3958f8ULL, StarboardCtr::HdRumblePreset::PowerUpSweep, 0.80F, 160U},
    {0xe0de6645e1ff8e28ULL, StarboardCtr::HdRumblePreset::CrispSnap, 0.58F, 45U},
    {0xe11c54692be70768ULL, StarboardCtr::HdRumblePreset::LightTap, 0.42F, 55U},
    {0xe7578d739956f894ULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0xe85ec592e4a0a072ULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
    {0xe96780895e75c7bcULL, StarboardCtr::HdRumblePreset::DamageHit, 0.90F, 120U},
    {0xebde7ddc7f8a097cULL, StarboardCtr::HdRumblePreset::HeavyThud, 0.88F, 90U},
    {0xf130ef983ac24c7cULL, StarboardCtr::HdRumblePreset::WallClink, 0.66F, 55U},
    {0xf426b1eee6597f1cULL, StarboardCtr::HdRumblePreset::MediumImpact, 0.74F, 55U},
}};

static_assert([]() constexpr {
    for (size_t i = 1U; i < kAlbwDspHaptics.size(); ++i) {
        if (kAlbwDspHaptics[i - 1U].WaveformHash >= kAlbwDspHaptics[i].WaveformHash) {
            return false;
        }
    }
    return true;
}(), "kAlbwDspHaptics must be strictly sorted ascending by WaveformHash");

inline constexpr uint32_t kAlbwHidA = 1U << 0U;
inline constexpr uint32_t kAlbwHidStart = 1U << 3U;

inline constexpr Sm3dlNativeGame::CtrTitleProfile::UpperDrawProbe
MakeAlbwTwoRowHeartsProbe() noexcept {
    // Probe 4 (bit 4 = 16): Row-1 hearts shifted up by +14 px when MaxHp > 40
    // (11..20 hearts, Gm_MainGameSceneT_Position.bflan sets N_Position_00.ty =
    // +14.0 -> P_HeartInactive_00 at y=[204.84..220.81], 16x16 texture).
    // Strictly disjoint from all 1-row draws (hearts bottom=234.79, P_Effects_00
    // bottom>=223.61, stamina non-16x16, dungeon keys 32x32) and guaranteed to
    // fire on the very first heart batch for every (maxHearts in 11..20, any HP)
    // because the uniform batcher flushes <= 7 quads and Row 1 draws before Row 2.
    Sm3dlNativeGame::CtrTitleProfile::UpperDrawProbe p{};
    p.SrcLeft = 8.0F;
    p.SrcTop = 200.0F;
    p.SrcRight = 186.0F;
    p.SrcBottom = 219.5F;
    p.MinDrawWidth = 14.0F;
    p.MaxDrawWidth = 160.0F;
    p.MinDrawHeight = 14.0F;
    p.MaxDrawHeight = 19.0F;
    p.RequiredTextureWidth = 16U;
    p.RequiredTextureHeight = 16U;
    p.TexturedOnly = true;
    p.DepthlessOnly = true;
    return p;
}

inline Sm3dlNativeGame::CtrTitleProfile SelectProfile(std::optional<uint64_t> titleId) {
    using Sm3dl::Renderer::UiOverlayAnchor;
    using Sm3dl::Renderer::UiOverlayLayoutSpec;
    using Sm3dlNativeGame::CtrTitleProfile;
    using Sm3dlNativeGame::HudDialogReaction;
    using Sm3dlNativeGame::LowerScreenAutoAction;
    using Sm3dlNativeGame::UpperHudAction;

    auto p = Sm3dlNativeGame::GenericTitleProfile(titleId);
    p.Name = "albw";
    // Link's Awakening (Switch)-inspired 16:9 widescreen layout:
    //  - Top-left safe area (3.75% margin): Energy gauge + Heart containers
    //  - Top-right safe area (3.75% margin): compact [X] / [Y] slots + Rupees
    //    (Rupees aligns flush top-right when [X]/[Y] are not yet equipped)
    //  - Bottom-right safe area: compact context [A] prompt (Touch/Pick up/Throw)
    //  - Bottom-left: round native minimap (hidden during dialogue, events
    //    and non-gameplay screens)
    //  - + / - open the native Items / Gear / Map menu (albw_native_menu.h)
    //  - Full-screen BotW/Wind Waker-style cinema subtitles for story murals
    //  - Link's Awakening (Switch)-proportioned dialogue boxes (0.80x centered)
    p.WidescreenUpperScreen = true;
    p.BottomScreenPictureInPicture = true;
    p.BottomScreenCornerTopRight = false;
    p.FpsCounterTopLeft = false;
    p.BottomScreenCenteredOverlay = true;
    p.BottomScreenAutoHideAfterBoot = true;
    p.BottomScreenOverlayMinBootDraws = 10U;
    // The file menu builds up over its first few frames: waiting eight frames
    // opens right as the title logo finishes fading out with zero entry flicker
    // (monotonic lower-screen snapshot selection prevents stale-buffer flashes).
    p.BottomScreenOverlayBootEnterFrames = 8U;
    p.ZlZrAsShoulders = false;
    p.RightStickPansCamera = true;
    p.OverlayBaseTabLabel = "Map";
    // Keep base and boot modal layouts identical (top-aligned 61% height) with
    // uniform brightness across the whole backdrop (no half-screen dim seam)
    // while keeping the bottom Save Preview Bar unobstructed.
    p.OverlayBootLayout = {UiOverlayAnchor::Center, 0.61F, 0.025F, 0.020F, 0.0F, true, 0.05F, 0.0F};
    p.OverlayBaseLayout = p.OverlayBootLayout;
    // Items / Gear / Map are the native menu's (albw_native_menu.h): no
    // lower-screen tab is opened by hand and nothing is tapped for the player.
    p.OverlayStartOpensModal = false;
    p.OverlayStyledModalChrome = true;
    // The file menu and the prompts fade to black with the game: their
    // frame is the dark one, so no bright outline is left standing.
    p.OverlayModalDarkRim = true;
    p.OverlayHideTouchCursorHint = true;
    p.OverlayDisableVirtualCursor = true;
    // The overworld streams the next area's data on a loader thread during
    // play: the host reads it from the card on a worker so the game loop
    // keeps drawing (config/async_file_reads = 0 turns it off).
    p.AsyncBackgroundFileReads = true;
    p.FilterSkipsRightEye = true;
    // The minimap is the native round one (albw_native_menu.h); the corner
    // picture-in-picture of the lower screen stays off.
    p.CornerMinimap = {};

    // Link's Awakening (Switch)-sized dialogue boxes and wooden/stone signposts:
    // generous source bounds keep opening and closing scale animations matched
    // on every frame so the box never flashes full size while fading out.
    p.DialogTransform.Enabled = true;
    p.DialogTransform.SrcLeft = -96.0F;
    p.DialogTransform.SrcTop = 56.0F;
    p.DialogTransform.SrcRight = 496.0F;
    p.DialogTransform.SrcBottom = 312.0F;
    p.DialogTransform.AnchorX = 200.0F;
    p.DialogTransform.AnchorY = 236.0F;
    p.DialogTransform.TargetX = 200.0F;
    p.DialogTransform.TargetY = 228.0F;
    // Exact 2/3x dialogue scale maps 1 native 3DS pixel to 2.0 integer pixels
    // at 720p (3x) and 3.0 integer pixels at 1080p (4.5x) for crisp text.
    p.DialogTransform.Scale = 2.0F / 3.0F;
    p.DialogTransform.ApplyToTopDialog = true;
    p.DialogTransform.TopSrcTop = -64.0F;
    p.DialogTransform.TopSrcBottom = 136.0F;
    p.DialogTransform.TopAnchorY = 6.0F;
    p.DialogTransform.TopTargetY = 10.0F;
    // Gm_DungeonNameT.bflyt W_FloorNum_02 starts at ~182x41 during its 0.8x ->
    // 1.0x scale-in (164.8x51.2 base, ~227x51.2 for "House of Gales"), below
    // the default 220x42 threshold. Catch frame 0 of scale-in so stage banners
    // never flash oversized for 4 frames before snapping to 2/3x.
    p.DialogTransform.TopDialogMinWidth = 128.0F;
    p.DialogTransform.TopDialogMinHeight = 36.0F;
    // Extend only the narrow right-side choice-pill band up to y=24 so 4-choice
    // dialogue Option 1 scales identically to Options 2-4 without catching
    // centred item-get bubbles (such as Piece of Heart) hovering above Link.
    p.DialogTransform.ChoiceSrcLeft = 185.0F;
    p.DialogTransform.ChoiceSrcTop = 24.0F;
    p.DialogTransform.ChoiceSrcRight = 420.0F;
    p.DialogTransform.ChoiceSrcBottom = 196.0F;
    p.DialogTransform.ChoiceMaxDrawHeight = 44.0F;
    // Compactly centre upper-screen confirmation modals (e.g. Return to Title
    // save-loss prompt) at the same integer-friendly 2/3x scale as dialogue boxes.
    p.UpperDimModalScale = 2.0F / 3.0F;

    // Extract ALBW's upper-screen Item & Gear Description Card ([34.3..375.6,
    // 1.2..179.9]) cleanly onto the right half of the 16:9 screen beside the
    // left-docked Items/Gear panel, keeping both at 100% brightness over the
    // softly dimmed live 3D world with zero overlap and zero dual-screen shrink.
    p.ModalPanelTransform.Enabled = true;
    p.ModalPanelTransform.ActiveTabMask = (1U << 1U) | (1U << 2U); // Gear + Items
    p.ModalPanelTransform.SrcLeft = 28.0F;
    p.ModalPanelTransform.SrcTop = -2.0F;
    p.ModalPanelTransform.SrcRight = 382.0F;
    p.ModalPanelTransform.SrcBottom = 186.0F;
    p.ModalPanelTransform.MinProbeWidth = 180.0F;
    p.ModalPanelTransform.MinProbeHeight = 70.0F;
    p.ModalPanelTransform.AnchorX = 375.6F;
    p.ModalPanelTransform.AnchorY = 90.55F;
    p.ModalPanelTransform.TargetX = 388.0F;
    p.ModalPanelTransform.TargetY = 120.0F;
    p.ModalPanelTransform.Scale = 0.57F;
    p.ModalPanelTransform.WideSide = 1.0F;
    p.ModalPanelTransform.CutoutX = 0.5238F;
    p.ModalPanelTransform.CutoutY = 0.2950F;
    p.ModalPanelTransform.CutoutWidth = 0.4404F;
    p.ModalPanelTransform.CutoutHeight = 0.3970F;
    p.ModalPanelTransform.CutoutCornerChamfer = 0.088F;
    // Suppress ALBW's 3DS dual-screen wooden footer bar ("Equip your items." /
    // "Equip your gear.", y=208..240) while Gear/Items is open and through its
    // brief slide-out animation on close.
    p.ModalPanelTransform.SuppressLeft = -16.0F;
    p.ModalPanelTransform.SuppressTop = 196.0F;
    p.ModalPanelTransform.SuppressRight = 416.0F;
    p.ModalPanelTransform.SuppressBottom = 292.0F;
    p.ModalPanelTransform.SuppressExitGracePasses = 18U;

    // Upper-screen currency probes (Gm_RupeeT.bflyt):
    //   Probe 0 (bit 0): II_Rupy_00 (stored 32x16, drawn 14x20) distinguishes
    //     the rolling Rupee odometer from Play Coins and Lost Maiamais.
    //   Probe 1 (bit 1): P_FrameKimo* (stored 64x32) detects Monster Part
    //     counters drawn to the left of Rupees in the Potion Shop.
    //   Probe 2 (bit 2): II_GameCoin32_00 / II_Kinsuta32_00 (stored 32x32,
    //     drawn 18x18) detects Play Coins and Lost Maiamai counters cleanly.
    {
        CtrTitleProfile::UpperDrawProbe rupeeProbe{};
        rupeeProbe.SrcLeft = 280.0F; rupeeProbe.SrcTop = -64.0F;
        rupeeProbe.SrcRight = 360.0F; rupeeProbe.SrcBottom = 44.0F;
        rupeeProbe.MinDrawWidth = 6.0F; rupeeProbe.MaxDrawWidth = 28.0F;
        rupeeProbe.MinDrawHeight = 8.0F; rupeeProbe.MaxDrawHeight = 36.0F;
        rupeeProbe.RequiredTextureWidth = 32U; rupeeProbe.RequiredTextureHeight = 16U;
        p.AddUpperDrawProbe(rupeeProbe);

        CtrTitleProfile::UpperDrawProbe monsterProbe{};
        monsterProbe.SrcLeft = 110.0F; monsterProbe.SrcTop = -64.0F;
        monsterProbe.SrcRight = 312.0F; monsterProbe.SrcBottom = 40.0F;
        monsterProbe.MinDrawWidth = 54.0F; monsterProbe.MaxDrawWidth = 72.0F;
        monsterProbe.MinDrawHeight = 24.0F; monsterProbe.MaxDrawHeight = 40.0F;
        monsterProbe.RequiredTextureWidth = 64U; monsterProbe.RequiredTextureHeight = 32U;
        p.AddUpperDrawProbe(monsterProbe);

        CtrTitleProfile::UpperDrawProbe secondaryCurrencyProbe{};
        secondaryCurrencyProbe.SrcLeft = 315.0F; secondaryCurrencyProbe.SrcTop = -64.0F;
        secondaryCurrencyProbe.SrcRight = 365.0F; secondaryCurrencyProbe.SrcBottom = 40.0F;
        secondaryCurrencyProbe.MinDrawWidth = 14.0F; secondaryCurrencyProbe.MaxDrawWidth = 22.0F;
        secondaryCurrencyProbe.MinDrawHeight = 14.0F; secondaryCurrencyProbe.MaxDrawHeight = 22.0F;
        secondaryCurrencyProbe.RequiredTextureWidth = 32U; secondaryCurrencyProbe.RequiredTextureHeight = 32U;
        p.AddUpperDrawProbe(secondaryCurrencyProbe);

        // Probe 3 (bit 3 = 8): red downward pointer arrow above the native 3DS
        // lower-left Energy Gauge during its unlock tutorial so the gauge stays
        // directly beneath the arrow instead of relocating or hiding.
        CtrTitleProfile::UpperDrawProbe energyTutorialArrowProbe{};
        energyTutorialArrowProbe.SrcLeft = 8.0F; energyTutorialArrowProbe.SrcTop = 110.0F;
        energyTutorialArrowProbe.SrcRight = 40.0F; energyTutorialArrowProbe.SrcBottom = 152.0F;
        energyTutorialArrowProbe.MinDrawWidth = 8.0F; energyTutorialArrowProbe.MaxDrawWidth = 34.0F;
        energyTutorialArrowProbe.MinDrawHeight = 8.0F; energyTutorialArrowProbe.MaxDrawHeight = 38.0F;
        energyTutorialArrowProbe.TexturedOnly = true;
        energyTutorialArrowProbe.DepthlessOnly = true;
        p.AddUpperDrawProbe(energyTutorialArrowProbe);

        // Probe 4 (bit 4 = 16): Row-1 hearts in 2-row mode (11..20 hearts).
        // Requires CtrTitleProfile::kMaxUpperDrawProbes >= 5U in starboard-ctr.
        p.AddUpperDrawProbe(MakeAlbwTwoRowHeartsProbe());

        // Probe 5 (bit 5 = 32): standalone top-right P_FrameKimo* (stored 64x32,
        // drawn [337..401, -1..31]) during overworld/dungeon Monster Part pickups.
        CtrTitleProfile::UpperDrawProbe standaloneMonsterProbe{};
        standaloneMonsterProbe.SrcLeft = 310.0F; standaloneMonsterProbe.SrcTop = -64.0F;
        standaloneMonsterProbe.SrcRight = 404.0F; standaloneMonsterProbe.SrcBottom = 40.0F;
        standaloneMonsterProbe.MinDrawWidth = 54.0F; standaloneMonsterProbe.MaxDrawWidth = 72.0F;
        standaloneMonsterProbe.MinDrawHeight = 24.0F; standaloneMonsterProbe.MaxDrawHeight = 40.0F;
        standaloneMonsterProbe.RequiredTextureWidth = 64U; standaloneMonsterProbe.RequiredTextureHeight = 32U;
        p.AddUpperDrawProbe(standaloneMonsterProbe);
    }

    // Upper-screen HUD relocation into the true 16:9 top-left 3.75% safe area
    // (flush to y = 9.0, matching Link's Awakening on Nintendo Switch).
    // OffscreenSlideMargin keeps relocated widgets anchored throughout slide-in
    // and slide-out transitions so nothing ever snaps back to 4:3 coordinates.
    // 1. Energy/stamina gauge full frame, drop shadow, highlights, and empty-energy
    //    red caution pulse (P_Caution_00: 32x128 at [4..36, 129..257], plus upgraded
    //    L_HangonGaugeL_00 up to 48x128 at [-4..44, 123..251]) -> top-left (16, 9).
    // Keep OffscreenSlideMargin = 0 and SuppressBelowTop just below resting top so
    // dialogue/cutscene downward slide-out/in animations drop cleanly instead of
    // jumping downward or scattering across the top-left viewport.
    // Do not require lower-screen HUD presence on Stamina & Hearts (rules 0, 1,
    // 3, 4, 11, 12): ALBW draws upper Stamina/Hearts 1 frame before the lower
    // screen restores Rupees/items on stage fade-in (e.g. IndoorW2_A0 ->
    // FieldLight_A26), whereas every non-gameplay top-screen layout overlapping
    // these bounds (File Select, Game Over, Ending, Power-Up, Warp, Shadow Link)
    // draws a wide overlay (>=200x48) first and is guarded by SuppressDuringWideOverlay.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = -8.0F; r.SrcTop = 115.0F; r.SrcRight = 48.0F; r.SrcBottom = 266.0F;
        r.MaxDrawWidth = 56.0F; r.MaxDrawHeight = 148.0F; r.MinDrawHeight = 67.0F;
        r.AnchorX = 7.4F; r.AnchorY = 152.9F; r.TargetX = 16.0F; r.TargetY = 9.0F;
        r.Scale = 0.65F; r.WideSide = -1.0F;
        r.SuppressBelowTop = 155.5F;
        r.ExcludeUpperProbeMask = 8U;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        r.DialogReaction = HudDialogReaction::HideOnAnyDialog;
        p.AddUpperHudRegion(r);
    }
    // 2. Energy/stamina gauge drained purple liquid quads (standard + upgraded gauge).
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 9.0F; r.SrcTop = 149.0F; r.SrcRight = 31.0F; r.SrcBottom = 226.0F;
        r.MaxDrawWidth = 22.0F; r.MaxDrawHeight = 76.0F; r.MinDrawWidth = 14.0F;
        r.AnchorX = 7.4F; r.AnchorY = 152.9F; r.TargetX = 16.0F; r.TargetY = 9.0F;
        r.Scale = 0.65F; r.WideSide = -1.0F;
        r.ExcludeUpperProbeMask = 8U;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        r.DialogReaction = HudDialogReaction::HideOnAnyDialog;
        p.AddUpperHudRegion(r);
    }
    // 3. Suppress the buried bottom-left upper-screen dungeon key icons
    //    (L_Key_00..04: P_Key_00 32x32 + P_OutEffects_00 25.6x25.6, 32x32 tex)
    //    now rendered cleanly underneath Rupees at top-right by the native
    //    Switch HUD overlay. Placed BEFORE the heart rules and widened upward
    //    (SrcTop=168) + leftward (SrcLeft=0) so keys shifted up by +14 px in
    //    2-row heart mode (y=[174.9..206.8]) and pre-stamina Sanctuary keys
    //    (left=2.4) are never caught by the 2-row heart region.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 0.0F; r.SrcTop = 168.0F; r.SrcRight = 145.0F; r.SrcBottom = 226.0F;
        r.MinDrawWidth = 24.0F; r.MaxDrawWidth = 38.0F;
        r.MinDrawHeight = 24.0F; r.MaxDrawHeight = 38.0F;
        r.RequiredTextureWidth = 32U; r.RequiredTextureHeight = 32U;
        r.Action = UpperHudAction::Suppress;
        r.RequireLowerHudPresent = true;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 4. Heart containers 2-row mode (11..20 hearts, gated by Probe 4 bit 16):
    //    Gm_MainGameSceneT_Position.bflan shifts N_Position_00 up by +14 px so
    //    Row 1 (L_Heart_00..09) sits at y=[204.8..220.8], Row 2 (L_Heart_10..19)
    //    sits at y=[218.8..234.8], combined PICA heart batches span both rows
    //    (drawH=30), and the active heart's 32x32 glowing halo (P_HeartFrameL_00)
    //    spans [196.9..228.8] on Row 1 or [210.8..242.8] on Row 2. One unified
    //    affine rule anchored on Row 1's top-left (38.3, 204.8) -> (37, 9) keeps
    //    Row 1 flush at y=9, Row 2 seamlessly underneath at y=19.4, multi-row
    //    batches unsplit, and active halos/glints/sparkles pixel-aligned on both
    //    rows across every HUD scale.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 2.0F; r.SrcTop = 188.0F; r.SrcRight = 198.0F; r.SrcBottom = 244.0F;
        r.MaxDrawWidth = 196.0F; r.MaxDrawHeight = 44.0F;
        r.AnchorX = 38.3F; r.AnchorY = 204.8F; r.TargetX = 37.0F; r.TargetY = 9.0F;
        r.Scale = 0.74F; r.WideSide = -1.0F;
        r.SuppressBelowTop = 222.5F;
        r.RequireUpperProbeMask = 16U;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        r.DialogReaction = HudDialogReaction::HideOnAnyDialog;
        p.AddUpperHudRegion(r);
    }
    // 5. Heart containers 1-row mode (3..10 hearts, Probe 4 absent: Row 1,
    //    specular glint, sparkles, and active/low-health halo) -> (37, 9).
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 2.0F; r.SrcTop = 204.0F; r.SrcRight = 198.0F; r.SrcBottom = 244.0F;
        r.MaxDrawWidth = 196.0F; r.MaxDrawHeight = 38.0F;
        r.AnchorX = 38.3F; r.AnchorY = 218.8F; r.TargetX = 37.0F; r.TargetY = 9.0F;
        r.Scale = 0.74F; r.WideSide = -1.0F;
        // P_HeartS_00 (opaque dark heart base, 16x16) sits +1.0 px lower than
        // P_Heart_00 (unscaled top = 220.0, small pulse top ~= 220.8-221.2);
        // 222.5 keeps the dark backing intact across the full pulse cycle while
        // still dropping downward slide-out frames cleanly.
        r.SuppressBelowTop = 222.5F;
        r.ExcludeUpperProbeMask = 16U;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        r.DialogReaction = HudDialogReaction::HideOnAnyDialog;
        p.AddUpperHudRegion(r);
    }
    // 6. Bottom-right context [A] action prompt ("A Open", "A Touch", "A Pick up"):
    //    extended SrcBottom + OffscreenSlideMargin + LowerHudGraceFrames keep it
    //    anchored smoothly in the bottom-right corner through dialogue exit.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 324.0F; r.SrcTop = 180.0F; r.SrcRight = 398.0F; r.SrcBottom = 305.0F;
        r.MaxDrawWidth = 74.0F; r.MaxDrawHeight = 64.0F;
        r.AnchorX = 387.0F; r.AnchorY = 233.0F; r.TargetX = 388.0F; r.TargetY = 231.0F;
        r.Scale = 2.0F / 3.0F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.LowerHudGraceFrames = 4U;
        r.SuppressDuringWideOverlay = true;
        r.RequireLowerHudPresent = true;
        r.DialogReaction = HudDialogReaction::HideOnBottomDialog;
        p.AddUpperHudRegion(r);
    }
    // 7. Relocate Potion Shop Monster Part counters (left of Rupees, x<=310)
    //    cleanly underneath Rupees at (384, 63) before the Rupee suppressor so
    //    their rightmost digits (x=270..308) are never swallowed.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 110.0F; r.SrcTop = -64.0F; r.SrcRight = 310.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 200.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 307.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 63.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequireUpperProbeMask = 2U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 8. Suppress duplicate upper-screen rolling Rupees ONLY when the lifted
    //    lower Rupee counter is actually present on screen (so post-Cucco Rush
    //    and minigame payouts fall through cleanly to rule 9).
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 270.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 136.0F; r.MaxDrawHeight = 104.0F;
        r.Action = UpperHudAction::Suppress;
        r.RequiresLowerHudComposed = true;
        r.RequireLowerHudPresent = true;
        r.LowerHudGraceFrames = 2U;
        r.RequireUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 9. Relocate upper-screen Rupees to top-right (384, 9) when the lower HUD
    //    is absent (e.g. post-Cucco Rush or minigame payout banners).
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 270.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 136.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 400.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 9.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequireUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 10. Relocate secondary currencies (Play Coins / Lost Maiamais) cleanly
    //    aligned underneath the lower-HUD Rupee counter when it is on screen.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 270.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 136.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 400.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 63.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequiresLowerHudComposed = true;
        r.RequireLowerHudPresent = true;
        r.LowerHudGraceFrames = 2U;
        r.RequireUpperProbeMask = 4U;
        r.ExcludeUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 11. Relocate secondary currencies (Play Coins / Lost Maiamais) to
    //     top-right (384, 9) when lower HUD is hidden.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 270.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 136.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 400.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 9.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequireUpperProbeMask = 4U;
        r.ExcludeUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 12 & 13. Suppress hearts / stamina once they slide far below the edge.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 2.0F; r.SrcTop = 200.0F; r.SrcRight = 205.0F; r.SrcBottom = 340.0F;
        r.MaxDrawWidth = 200.0F; r.MaxDrawHeight = 52.0F;
        r.Action = UpperHudAction::Suppress;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        p.AddUpperHudRegion(r);
    }
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 2.0F; r.SrcTop = 144.0F; r.SrcRight = 40.0F; r.SrcBottom = 360.0F;
        r.MaxDrawWidth = 42.0F; r.MaxDrawHeight = 104.0F; r.MinDrawHeight = 14.0F;
        r.Action = UpperHudAction::Suppress;
        r.ExcludeUpperProbeMask = 8U;
        r.RequireLowerHudPresent = false;
        r.SuppressDuringWideOverlay = true;
        p.AddUpperHudRegion(r);
    }
    // 14. Relocate top-left dungeon floor banner (Gm_FloorNumberT: B1/1F/2F).
    //     Gm_FloorNumberT_In.bflan scales N_InOut_00 from 0.8 -> 1.0 and widens
    //     W_FloorNum_00..03 from 73 -> 96 (leaving resting bounds [7..103, -2..62],
    //     up to 96x64), so bounds must cover the full animated 9-slice window + text.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 0.0F; r.SrcTop = -6.0F; r.SrcRight = 112.0F; r.SrcBottom = 68.0F;
        r.MinDrawWidth = 2.0F; r.MaxDrawWidth = 104.0F;
        r.MinDrawHeight = 2.0F; r.MaxDrawHeight = 70.0F;
        r.AnchorX = 55.0F; r.AnchorY = 30.0F;
        r.TargetX = 200.0F; r.TargetY = 22.0F;
        r.Scale = 0.72F; r.WideSide = 0.0F;
        r.OffscreenSlideMargin = 48.0F;
        r.LowerHudGraceFrames = 6U;
        r.TexturedOnly = true;
        r.DepthlessOnly = true;
        r.RequireLowerHudPresent = true;
        r.SuppressDuringWideOverlay = true;
        r.DialogReaction = HudDialogReaction::HideOnTopDialog;
        p.AddUpperHudRegion(r);
    }
    // 15. Relocate standalone top-right Monster Part pickups (P_FrameKimo*
    //     64x32 + icon + count digits in x=[310..404]) cleanly underneath
    //     Rupees at (384, 63) when the lower HUD is on screen so pickups
    //     never overlap Y/X or trip YieldToUpperUi.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 310.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 96.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 400.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 63.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequiresLowerHudComposed = true;
        r.RequireLowerHudPresent = true;
        r.LowerHudGraceFrames = 2U;
        r.RequireUpperProbeMask = 32U;
        r.ExcludeUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }
    // 16. Relocate standalone top-right Monster Part pickups to top-right
    //     (384, 9) when the lower HUD is hidden.
    {
        CtrTitleProfile::UpperHudRegion r{};
        r.SrcLeft = 310.0F; r.SrcTop = -64.0F; r.SrcRight = 404.0F; r.SrcBottom = 38.0F;
        r.MaxDrawWidth = 96.0F; r.MaxDrawHeight = 104.0F;
        r.AnchorX = 400.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 9.0F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.OffscreenSlideMargin = 64.0F;
        r.RequireUpperProbeMask = 32U;
        r.ExcludeUpperProbeMask = 1U;
        r.SuppressDuringWideOverlay = false;
        p.AddUpperHudRegion(r);
    }

    // Native single-screen HUD extraction (Link's Awakening Switch style):
    // compact [Y] [X] assignable item circles snugly side-by-side at top-right
    // (matching the Switch button diamond and native Items menu, with [Y] flush
    // top-right before [X] is unlocked), and compact Rupees tucked underneath
    // at (384, 40.5) - or flush top-right (384, 9.0) before items are unlocked.
    p.LowerHudMinLowerDraws = 4U;
    p.LowerHudRequiresUpper3dScene = true;
    // Match kAlbwMinimapHudMissingFrames tolerance so a single skipped lower
    // pass during overworld quadrant seam crossings never drops Y/X/Rupees.
    p.LowerHudMissingGraceFrames = 2U;
    // Region 0: Rupees (N_Rupee_00: [250..326, 0..35.5]) placed FIRST so its 1px
    // drop shadow can never be matched by the adjacent X-item slot region below it.
    // Stays cleanly at top-right (flush to y=9 when X/Y hide during top dialogues
    // or dungeon title banners) instead of nudging down onto the bottom-right [A] prompt.
    {
        CtrTitleProfile::LowerHudRegion r{};
        r.SrcLeft = 250.0F; r.SrcTop = 0.0F; r.SrcRight = 326.0F; r.SrcBottom = 35.5F;
        r.MaxDrawWidth = 76.0F; r.MaxDrawHeight = 36.0F;
        r.AnchorX = 320.0F; r.AnchorY = 2.0F; r.TargetX = 384.0F; r.TargetY = 40.5F;
        r.Scale = 0.65F; r.WideSide = 1.0F;
        r.YieldToUpperUi = false;
        r.DialogReaction = HudDialogReaction::None;
        r.DialogNudgeY = 0.0F;
        r.AlignWhenGroupAbsent = 1U;
        r.AbsentTargetY = 9.0F;
        r.OffscreenSlideMargin = 32.0F;
        p.AddLowerHudRegion(r);
    }
    // Region 1: X item slot (P_Xbtn_00: [252..326, 36..107], 64x64) -> flush top-right (384, 9).
    // CountsForHudPresence=false + RequireHudPresence=true prevents wide story
    // subtitle tails (x >= 252) from mimicking an item slot or breaking SubtitleStrip.
    {
        CtrTitleProfile::LowerHudRegion r{};
        r.SrcLeft = 252.0F; r.SrcTop = 36.0F; r.SrcRight = 326.0F; r.SrcBottom = 107.0F;
        r.MaxDrawWidth = 74.0F; r.MaxDrawHeight = 72.0F;
        r.AnchorX = 317.5F; r.AnchorY = 42.0F; r.TargetX = 384.0F; r.TargetY = 9.0F;
        r.Scale = 0.48F; r.WideSide = 1.0F;
        r.YieldToUpperUi = true;
        r.YieldGroup = 1U;
        r.YieldDebouncePasses = 1U;
        r.DialogReaction = HudDialogReaction::HideOnTopDialog;
        r.CountsForHudPresence = false;
        r.RequireHudPresence = true;
        r.OffscreenSlideMargin = 32.0F;
        p.AddLowerHudRegion(r);
    }
    // Region 2: Y item slot (P_Ybtn_00: [252..326, 104..173], 64x64) -> snugly left of X
    // at (356, 9) once X is unlocked, or flush top-right (384, 9) while X is absent.
    {
        CtrTitleProfile::LowerHudRegion r{};
        r.SrcLeft = 252.0F; r.SrcTop = 104.0F; r.SrcRight = 326.0F; r.SrcBottom = 173.0F;
        r.MaxDrawWidth = 74.0F; r.MaxDrawHeight = 72.0F;
        r.AnchorX = 317.5F; r.AnchorY = 107.0F; r.TargetX = 356.0F; r.TargetY = 9.0F;
        r.Scale = 0.48F; r.WideSide = 1.0F;
        r.YieldToUpperUi = true;
        r.YieldGroup = 1U;
        r.YieldDebouncePasses = 1U;
        r.DialogReaction = HudDialogReaction::HideOnTopDialog;
        r.AlignXWhenRegionMask = static_cast<uint8_t>(1U << 1U);
        r.AbsentTargetX = 384.0F;
        r.CountsForHudPresence = false;
        r.RequireHudPresence = true;
        r.OffscreenSlideMargin = 32.0F;
        p.AddLowerHudRegion(r);
    }

    // Compact scaling strictly for Gm_PinMenuWindow (draws [56..60] at the very
    // end of the lower map pass, anchored uniquely on W_BalloonBase_00's 12-vtx
    // 9-slice 64x32 quad). Gated by SuppressLowerPopupTransform when PinMenuActive
    // is false so map tiles, pins, Link's marker, and Red Xs NEVER move or shrink.
    p.PopupTransform.Enabled = true;
    p.PopupTransform.ProbeTextureWidth = 64U;
    p.PopupTransform.ProbeTextureHeight = 32U;
    p.PopupTransform.ProbeMinVertexCount = 12U;
    // Wide bounds cover open/close scale bounce animations cleanly while
    // remaining strictly gated by PinMenuActive + 64x32 + >=12 vertices.
    p.PopupTransform.ProbeMinWidth = 36.0F;
    p.PopupTransform.ProbeMaxWidth = 260.0F;
    p.PopupTransform.ProbeMinHeight = 14.0F;
    p.PopupTransform.ProbeMaxHeight = 120.0F;
    p.PopupTransform.ProbeMinLeft = 0.0F;
    p.PopupTransform.ProbeMaxRight = 320.0F;
    p.PopupTransform.ProbeMinTop = 0.0F;
    p.PopupTransform.ProbeMaxBottom = 225.0F;
    p.PopupTransform.ChildPadLeft = 24.0F;
    p.PopupTransform.ChildPadRight = 18.0F;
    p.PopupTransform.ChildPadTop = 16.0F;
    p.PopupTransform.ChildPadBottom = 16.0F;
    p.PopupTransform.Scale = 0.56F;
    p.PopupTransform.AnchorY = 0.0F;
    p.PopupTransform.AnchorProbeIndex = 4; // enlarged selected pin probe below
    p.PopupTransform.ClampLeft = 10.0F;
    p.PopupTransform.ClampTop = 6.0F;
    p.PopupTransform.ClampRight = 248.0F;
    p.PopupTransform.ClampBottom = 200.0F;
    // Full Map sets HideHud=true (pausing lower-HUD compose so gameplay HUD
    // never ghosts behind the side wings), while SuppressLowerPopupTransform
    // strictly gates PopupTransform to active PinMenuWindow frames only.
    p.PopupTransform.ActiveOnlyDuringCompose = false;

    // What the lower screen's map shows, for the native menu and minimap (in
    // the order of kAlbwProbeMapPicture / Pin / Objective / LowerShade): the
    // map picture
    // (256 px zoomed out, 512 px zoomed in), each pin (a 16 x 32 sprite of a
    // 32 x 16 texture), and the cross on the place to go next (a 16 x 16
    // texture that swells from 12.8 px to 16 px; the menu tells it from the
    // 16 px icons of that texture size).
    {
        CtrTitleProfile::LowerDrawProbe picture{};
        picture.MinWidth = 250.0F; picture.MaxWidth = 520.0F;
        picture.MinHeight = 250.0F; picture.MaxHeight = 520.0F;
        p.AddLowerDrawProbe(picture);
        CtrTitleProfile::LowerDrawProbe pin{};
        pin.TextureWidth = 32U; pin.TextureHeight = 16U;
        pin.MinWidth = 15.0F; pin.MaxWidth = 17.0F;
        pin.MinHeight = 31.0F; pin.MaxHeight = 33.0F;
        p.AddLowerDrawProbe(pin);
        CtrTitleProfile::LowerDrawProbe objective{};
        objective.TextureWidth = 16U; objective.TextureHeight = 16U;
        objective.MinWidth = 11.5F; objective.MaxWidth = 22.0F;
        objective.MinHeight = 11.5F; objective.MaxHeight = 22.0F;
        p.AddLowerDrawProbe(objective);
        // kAlbwProbeLowerShade: the shade over the whole lower screen during
        // a talk, event, or white/black screen fade (matches both 8x8 textured
        // and untextured 320x240 fullscreen lower fade quads).
        CtrTitleProfile::LowerDrawProbe shade{};
        shade.TextureWidth = 0U; shade.TextureHeight = 0U;
        shade.MinWidth = 319.0F; shade.MaxWidth = 321.0F;
        shade.MinHeight = 239.0F; shade.MaxHeight = 241.0F;
        p.AddLowerDrawProbe(shade);
        // Probe 4: enlarged selected pin (64x32 texture, ~35.2x70.4 px) drawn right
        // before Gm_PinMenuWindow so PopupTransform locks its pointer tail onto the pin.
        // Wide size bounds keep the anchor locked throughout open/close scale bounce.
        CtrTitleProfile::LowerDrawProbe selectedPin{};
        selectedPin.TextureWidth = 64U; selectedPin.TextureHeight = 32U;
        selectedPin.MinWidth = 16.0F; selectedPin.MaxWidth = 56.0F;
        selectedPin.MinHeight = 32.0F; selectedPin.MaxHeight = 100.0F;
        p.AddLowerDrawProbe(selectedPin);
    }

    // Title screen prompt ("Press A" / "Appuyez sur A" / Japanese prompt,
    // lower screen y=114..131): lifted under the logo. Horizontal bounds cover
    // wider French and Japanese prompts cleanly while MaxTexturedDraws=16 and
    // RequireUpperOverlay ensure File Select never matches.
    {
        CtrTitleProfile::LowerScreenAutoModeRule prompt{};
        prompt.Action = LowerScreenAutoAction::SubtitleStrip;
        prompt.MinTexturedDraws = 2U;
        prompt.MaxTexturedDraws = 16U;
        prompt.RequireNoLowerHudMatch = true;
        prompt.RequireUpperOverlay = true;
        prompt.ProbeLeft = 30.0F; prompt.ProbeTop = 104.0F;
        prompt.ProbeRight = 290.0F; prompt.ProbeBottom = 140.0F;
        prompt.MaxProbeDrawWidth = 240.0F; prompt.MaxProbeDrawHeight = 30.0F;
        prompt.SubtitleSpec.SrcLeft = 30.0F;
        prompt.SubtitleSpec.SrcTop = 104.0F;
        prompt.SubtitleSpec.SrcRight = 290.0F;
        prompt.SubtitleSpec.SrcBottom = 140.0F;
        prompt.SubtitleSpec.MaxDrawWidth = 240.0F;
        prompt.SubtitleSpec.MaxDrawHeight = 30.0F;
        prompt.SubtitleSpec.TargetCenterX = 200.0F;
        prompt.SubtitleSpec.TargetBottomY = 215.6F;
        prompt.SubtitleSpec.Scale = 0.85F;
        prompt.SubtitleSpec.DrawBackdropBar = false;
        prompt.EnterStreak = 3U;
        prompt.ExitStreak = 12U;
        p.AddLowerAutoModeRule(prompt);
    }

    // Prologue / story cinema subtitles: keeps the upper painted murals 100%
    // unobstructed with no flashing backdrop box, lifts dialogue-sized caption
    // glyphs (0.62x) across the full lower width (x=2..318), and requires no
    // wide upper overlay (blocking title/File Select transition false-positives).
    // Sibling rules cover both regional .bffnt font-sheet sizes:
    //   - 512x1024 on EUR / USA / TWN
    //   - 1024x1024 on JPN / KOR
    {
        auto makeCinemaSubtitleRule = [](uint16_t texW, uint16_t texH) noexcept {
            CtrTitleProfile::LowerScreenAutoModeRule sub{};
            sub.Action = LowerScreenAutoAction::SubtitleStrip;
            sub.MinTexturedDraws = 2U;
            sub.MaxTexturedDraws = 16U;
            sub.RequireNoLowerHudMatch = true;
            sub.RequireNoUpperOverlay = true;
            sub.ProbeLeft = 2.0F; sub.ProbeTop = 48.0F;
            sub.ProbeRight = 318.0F; sub.ProbeBottom = 192.0F;
            sub.MaxProbeDrawWidth = 316.0F; sub.MaxProbeDrawHeight = 144.0F;
            sub.RequiredTextureWidth = texW;
            sub.RequiredTextureHeight = texH;
            sub.SubtitleSpec.SrcLeft = 2.0F;
            sub.SubtitleSpec.SrcTop = 48.0F;
            sub.SubtitleSpec.SrcRight = 318.0F;
            sub.SubtitleSpec.SrcBottom = 188.0F;
            sub.SubtitleSpec.MaxDrawWidth = 316.0F;
            // One glyph batch can run over two or three lines of the caption.
            sub.SubtitleSpec.MaxDrawHeight = 144.0F;
            sub.SubtitleSpec.OutlinePixels = 1.5F;
            sub.SubtitleSpec.TargetCenterX = 200.0F;
            sub.SubtitleSpec.TargetBottomY = 235.5F;
            sub.SubtitleSpec.Scale = 0.62F;
            sub.SubtitleSpec.AlignBottomToContent = true;
            sub.SubtitleSpec.RequiredTextureWidth = texW;
            sub.SubtitleSpec.RequiredTextureHeight = texH;
            sub.SubtitleSpec.DrawBackdropBar = false;
            sub.SubtitleSpec.BackdropAlpha = 0.0F;
            sub.SubtitleSpec.BackdropHeightFrac = 0.0F;
            sub.SubtitleSpec.Backdrop2dOnly = false;
            sub.SubtitleSpec.BackdropSkipWhenUpperOverlay = true;
            sub.EnterStreak = 18U;
            sub.ExitStreak = 24U;
            // Between two captions of the story the lower screen can fit the
            // modal rule below for a few frames: it stays out.
            sub.HoldsOffAutoModal = true;
            return sub;
        };
        p.AddLowerAutoModeRule(makeCinemaSubtitleRule(512U, 1024U));
        p.AddLowerAutoModeRule(makeCinemaSubtitleRule(1024U, 1024U));
    }

    // Automatic interactive modal for non-gameplay full lower-screen UIs where
    // the X/Y/Rupee gameplay column is absent (Irene's Warp Map, post-Save/Quit
    // File Select, Save/Game Over prompts): opens centered with B passthrough and
    // auto-closes cleanly on exit.
    {
        CtrTitleProfile::LowerScreenAutoModeRule modal{};
        modal.Action = LowerScreenAutoAction::AutoModal;
        modal.MinTexturedDraws = 10U;
        modal.RequireNoLowerHudMatch = true;
        // Same top-aligned File Select / non-gameplay layout so post-Quit File
        // Select keeps the bottom Save File Preview Bar unobstructed; generous
        // ExitStreak=24 glides through 15-frame File Select sub-menu fades on B
        // while fast-exiting in 1 frame the moment gameplay HUD returns.
        modal.ModalLayout = {UiOverlayAnchor::Center, 0.61F, 0.025F, 0.020F, 0.0F, true, 0.05F, 0.0F};
        modal.EnterStreak = 12U;
        modal.ExitStreak = 24U;
        p.AddLowerAutoModeRule(modal);
    }
    return p;
}

inline constexpr std::array<StarboardCtr::BootPrewarmTextureSeed, 160> kAlbwBootPrewarmTextures{{
    // Blocking Title & File Select UI / logo / emblem / crest / orb seeds first
    // so Frame-0 Title and File Select render at full HD with zero native flash.
    {0xde6f4b403c865006ULL, true, 128U, 256U, 0U, true, true},
    {0x825674110d1e60bdULL, true, 256U, 128U, 0U, true, true},
    {0xc8445cc4203cd909ULL, true, 128U, 128U, 11U, true, true},
    {0xa7e580459f29ceb5ULL, true, 256U, 256U, 13U, true, true},
    {0xd8373a57facba0eaULL, true, 512U, 1024U, 11U, true, true},
    {0x6e6bee6b031136f8ULL, true, 512U, 1024U, 11U, true, true},
    {0x02c2342de2ea037dULL, true, 32U, 16U, 4U, true, true},
    {0x8ef4c0b2e5500442ULL, true, 64U, 64U, 4U, true, true},
    {0xca1f394e227d0582ULL, true, 64U, 64U, 13U, true, true},
    {0x20513fcb868c1b03ULL, true, 64U, 64U, 13U, true, true},
    {0xb87f588169cb280dULL, true, 64U, 64U, 13U, true, true},
    {0x7b44915207b50193ULL, true, 32U, 32U, 13U, true, true},
    {0x0eb4684aeb193aebULL, true, 32U, 32U, 13U, true, true},
    {0x6930b187cc9fabc0ULL, true, 256U, 128U, 12U, true, true},
    {0x45ed2528c137c000ULL, true, 16U, 16U, 4U, true, true},
    {0x5e7271ce2d3a4d50ULL, true, 64U, 64U, 13U, true, true},
    {0xda945b191a748f9aULL, true, 64U, 64U, 13U, true, true},
    {0x813f1f9a755cce62ULL, true, 64U, 64U, 13U, true, true},
    {0x406e2186c0676ad5ULL, true, 32U, 32U, 9U, true, true},
    {0x1b9dd59d55a22beaULL, true, 16U, 16U, 9U, true, true},
    {0xdc4e75f4a0bc7f2bULL, true, 32U, 32U, 9U, true, true},
    {0x154d973a412fec77ULL, true, 32U, 32U, 9U, true, true},
    {0x2a841253ab3111edULL, true, 32U, 16U, 9U, true, true},
    {0x55d948afeef2a7cbULL, true, 32U, 16U, 9U, true, true},
    {0x792229b01217b9f1ULL, true, 32U, 16U, 9U, true, true},
    // Title/File Select UI crest & orb seeds.
    {0x2a36c7a25b119109ULL, true, 64U, 64U, 13U, true, true},
    {0x9ae958ab1514bf12ULL, true, 64U, 64U, 13U, true, true},
    {0xf30cf89997f8c106ULL, true, 64U, 64U, 13U, true, true},
    // Non-blocking high-priority opening scene (Link's House IndoorW2_A0) seeds
    // placed first in the background queue so bed, rug, floor, wall, props, Link,
    // and Gulley textures are decoded during Title/File Select before opening fade-in.
    // Room & furniture (World/Course/idr_Common.bch & Archive/IndoorLight1.szs idr_Link):
    {0x72eede4d06865499ULL, true, 128U, 128U, 13U, false, false},
    {0xa3ff9d02a01b06d4ULL, true, 128U, 128U, 12U, false, false},
    {0x9625d1d6fe4d311aULL, true, 128U, 128U, 13U, false, false},
    {0x7d69042ffd7b478bULL, true, 32U, 64U, 13U, false, false},
    {0xd8615a816d457ff6ULL, true, 16U, 32U, 12U, false, false},
    {0x4b75835b4859854eULL, true, 64U, 32U, 13U, false, false},
    {0xf26a785718db0dd3ULL, true, 64U, 32U, 12U, false, false},
    {0xb978ded3934d7f4eULL, true, 128U, 128U, 13U, false, false},
    {0xb05beba0f8e54c0fULL, true, 128U, 64U, 12U, false, false},
    {0x054d95b8dfc56144ULL, true, 128U, 128U, 12U, false, false},
    {0xc96f6b7590da026fULL, true, 128U, 128U, 13U, false, false},
    {0xeb4aa569bc73cabaULL, true, 64U, 128U, 13U, false, false},
    {0x4bf9bf5dff2d4d00ULL, true, 64U, 128U, 12U, false, false},
    {0xb2115e53096f258cULL, true, 128U, 256U, 13U, false, false},
    {0x289b18c4b2a8b47cULL, true, 32U, 64U, 13U, false, false},
    {0x173006bf343d82d1ULL, true, 64U, 64U, 12U, false, false},
    {0x618792ff2831305cULL, true, 32U, 64U, 12U, false, false},
    {0xf468eb2466f18007ULL, true, 512U, 512U, 12U, false, false},
    {0xa3491832292cbfa3ULL, true, 64U, 32U, 13U, false, false},
    {0x43e758861d120ba9ULL, true, 64U, 32U, 13U, false, false},
    // Opening Link (Archive/ActorCommon.szs Link_model):
    {0x7fa65cc68ad0e538ULL, true, 128U, 256U, 13U, false, false},
    {0x22b6c4a55dccfd3eULL, true, 64U, 32U, 13U, false, false},
    {0x6a29415317ba455bULL, true, 64U, 32U, 13U, false, false},
    {0x5b5e79ca8770c114ULL, true, 32U, 16U, 13U, false, false},
    {0x8f9af71edb2ccac6ULL, true, 32U, 32U, 13U, false, false},
    // Opening Gulley (Archive/IndoorLight1.szs BlacksmithBoy):
    {0xee6cf4fd04f9f66cULL, true, 256U, 256U, 13U, false, false},
    {0xa5a732196b181e06ULL, true, 32U, 32U, 13U, false, false},
    {0x62a0835c6b52bf1cULL, true, 32U, 32U, 13U, false, false},
    // Non-blocking core gameplay HUD / menu UI seeds (UiTexture=true so large
    // UI sheets keep 4096px streaming limits and skip 3D mipmaps without adding
    // blocking boot latency; EUR & USA font sheets are blocking above):
    {0xd9a6a64144c355adULL, true, 256U, 512U, 13U, true, false},
    {0x92a2b9713bb69bc7ULL, true, 128U, 64U, 4U, true, false},
    {0x5c5c79aa0e866660ULL, true, 256U, 32U, 9U, true, false},
    {0x56aaaf491bfd916dULL, true, 256U, 256U, 13U, true, false},
    {0xb2d87104bf77888aULL, true, 128U, 256U, 13U, true, false},
    {0xebab952bc4939763ULL, true, 128U, 64U, 9U, true, false},
    {0x754f1190ee074774ULL, true, 128U, 64U, 4U, true, false},
    {0x1a15c07d32855994ULL, true, 32U, 32U, 9U, true, false},
    {0x60f8a3b6430d28eaULL, true, 64U, 64U, 4U, true, false},
    {0x6674b68e16bef693ULL, true, 128U, 32U, 13U, true, false},
    {0x6e36272222b7f4d0ULL, true, 128U, 128U, 12U, true, false},
    {0x9b9898d112be3a17ULL, true, 256U, 256U, 12U, true, false},
    {0x2149b1035251fb8cULL, true, 32U, 32U, 13U, true, false},
    // Hyrule overworld full map & corner minimap (Lyt_FieldLight.bch, keeps
    // mipmaps for clean corner-minimap minification):
    {0x6cfa2af33cdbf1f0ULL, true, 512U, 512U, 12U, false, false},
    {0xba942cc5e62e280aULL, true, 256U, 256U, 12U, false, false},
    // Blacksmith's House (IndoorW2_A18 / IndoorLight19.szs) & idr_Common.bch:
    {0x8ca0c9416adc7e10ULL, true, 512U, 512U, 12U, false, false},
    {0x8c48a201607688b7ULL, true, 512U, 512U, 12U, false, false},
    {0xa1efc0285346795bULL, true, 256U, 256U, 12U, false, false},
    {0x70bdddf0f49a8274ULL, true, 128U, 128U, 12U, false, false},
    {0xb9cf01f8266df97eULL, true, 128U, 128U, 12U, false, false},
    {0x4b20ff684f668a79ULL, true, 256U, 256U, 13U, false, false},
    {0xef6172d42557643cULL, true, 256U, 256U, 13U, false, false},
    {0x716de12d4779d9bbULL, true, 128U, 256U, 13U, false, false},
    // Shared common overworld, mail, tunnel, wall-merge fissure, and multi-area
    // architecture textures (fld_o_Common.bch & ActorCommon.szs):
    {0xfc8361639237addcULL, true, 64U, 64U, 13U, false, false},
    {0xacb0bf3524bba82cULL, true, 128U, 256U, 13U, false, false},
    {0xca0d499e3ba8124eULL, true, 128U, 256U, 13U, false, false},
    {0x8ab01ddfd79f6fd4ULL, true, 128U, 128U, 13U, false, false},
    {0x57507b7233a49eddULL, true, 256U, 256U, 12U, false, false},
    {0x8fc9d9b9b801c28dULL, true, 256U, 256U, 12U, false, false},
    {0xe88eecfb06122219ULL, true, 256U, 256U, 7U, false, false},
    {0x77adade58e0eee61ULL, true, 128U, 256U, 13U, false, false},
    {0x7569e5fec964b154ULL, true, 64U, 64U, 13U, false, false},
    {0x769c36560e904d44ULL, true, 128U, 128U, 13U, false, false},
    // Hyrule Castle exterior (FieldLight_A17 / Archive/FieldLight18.szs):
    {0xfcd7c15c9ae49efeULL, true, 256U, 512U, 13U, false, false},
    {0x622224237a8b3360ULL, true, 64U, 128U, 13U, false, false},
    {0xa2ace60d17b8172cULL, true, 64U, 64U, 13U, false, false},
    {0xb9883bcf38f17d89ULL, true, 64U, 128U, 13U, false, false},
    {0xe345089cab5531b0ULL, true, 128U, 64U, 13U, false, false},
    {0x1910877d00fb48c4ULL, true, 64U, 64U, 13U, false, false},
    {0xbf5ed2ad0e8c911bULL, true, 128U, 128U, 13U, false, false},
    {0x7d51b714a0f48823ULL, true, 64U, 64U, 13U, false, false},
    {0x471c380eefae165aULL, true, 128U, 128U, 13U, false, false},
    {0x28ec9887345a63adULL, true, 128U, 128U, 13U, false, false},
    {0x580680144e95fc45ULL, true, 128U, 128U, 13U, false, false},
    {0x439635b3cd5bb63eULL, true, 128U, 128U, 13U, false, false},
    {0xe8a0477066528539ULL, true, 64U, 64U, 13U, false, false},
    // Kakariko Village (FieldLight_A15 / FieldLight16.szs), North Kakariko
    // (FieldLight_A8 / FieldLight9.szs), and Link's House exterior (FieldLight27.szs):
    {0xad2c6e05b60ad178ULL, true, 64U, 128U, 13U, false, false},
    {0x16bf4bfbae788bbeULL, true, 128U, 256U, 13U, false, false},
    {0x852eec7473495d0aULL, true, 128U, 128U, 13U, false, false},
    {0xfaa80dce0c15c84bULL, true, 64U, 128U, 13U, false, false},
    {0x1d83af3b5484d3e0ULL, true, 32U, 128U, 13U, false, false},
    {0xa612125c382726d1ULL, true, 64U, 64U, 13U, false, false},
    {0x715449f4fe528be9ULL, true, 64U, 64U, 13U, false, false},
    {0x7f9b1909aa9c6c09ULL, true, 64U, 64U, 13U, false, false},
    {0xbd11b34de5bb13cfULL, true, 64U, 64U, 13U, false, false},
    {0x31652314287a2404ULL, true, 64U, 32U, 13U, false, false},
    {0x23d38d2628ca76f2ULL, true, 64U, 16U, 13U, false, false},
    {0xd5b22756bb356f60ULL, true, 32U, 64U, 13U, false, false},
    // Non-blocking background 3D world/terrain boot prewarm seeds.
    {0xa75df851c8f9f5beULL, true, 128U, 256U, 3U, false, false},
    {0x5c8a0682e199a6baULL, true, 64U, 64U, 13U, false, false},
    {0x03ffc198cade288aULL, true, 64U, 64U, 13U, false, false},
    {0x6ee183a08e9d76aeULL, true, 64U, 128U, 13U, false, false},
    {0xab60168e7e17e6aaULL, true, 32U, 32U, 13U, false, false},
    {0xb7f640f9c5f5c83aULL, true, 32U, 32U, 13U, false, false},
    {0x21f81d781e139465ULL, true, 64U, 512U, 13U, false, false},
    {0xff0050018a0a3aeeULL, true, 128U, 64U, 13U, false, false},
    {0x8e7e66c903c76ed3ULL, true, 128U, 128U, 13U, false, false},
    {0x11334f4a7515e384ULL, true, 32U, 32U, 13U, false, false},
    {0xa101121f1ac617aaULL, true, 64U, 128U, 13U, false, false},
    {0xd8b18506b9476728ULL, true, 32U, 128U, 13U, false, false},
    {0xe49760cbd9b7b302ULL, true, 64U, 128U, 13U, false, false},
    {0xa6a8cb4a694f9109ULL, true, 32U, 32U, 13U, false, false},
    {0x88c8a4f015c7e697ULL, true, 32U, 32U, 13U, false, false},
    {0x553d3f96ffabfc57ULL, true, 64U, 128U, 13U, false, false},
    {0xd77f64c72a650bf6ULL, true, 32U, 64U, 12U, false, false},
    {0xd13ec9b5b2267853ULL, true, 128U, 128U, 13U, false, false},
    {0x0dad27fd5eb60b42ULL, true, 128U, 512U, 13U, false, false},
    {0xce66d2971b50ee6aULL, true, 128U, 256U, 13U, false, false},
    {0xedea76f196798b90ULL, true, 64U, 64U, 13U, false, false},
    {0xd8109d8d7c5eb3fdULL, true, 32U, 32U, 13U, false, false},
    {0x56a3b65fb9df9f2eULL, true, 64U, 64U, 13U, false, false},
    {0xf6516f3dca3c43ecULL, true, 64U, 64U, 13U, false, false},
    {0xf970fb770a607a63ULL, true, 64U, 64U, 13U, false, false},
    {0x67bb8f0094afc827ULL, true, 128U, 128U, 13U, false, false},
    {0xc97f1bab1237dce7ULL, true, 64U, 64U, 13U, false, false},
    {0x361388f57d3828efULL, true, 32U, 32U, 13U, false, false},
    {0x4405e3be18b50935ULL, true, 256U, 256U, 13U, false, false},
    {0xa7f195a38a4cdefaULL, true, 32U, 32U, 7U, false, false},
    {0xd372eba17e956c7cULL, true, 64U, 256U, 13U, false, false},
    {0x5d6ec6d7f83dd9f6ULL, true, 128U, 512U, 13U, false, false},
    {0xa64e99bd2e80b872ULL, true, 64U, 256U, 13U, false, false},
    {0xcab9a783e8ff000dULL, true, 64U, 256U, 13U, false, false},
    {0xea7a6a91d99e5bdcULL, true, 128U, 128U, 13U, false, false},
    {0x15edee7943c0bc40ULL, true, 64U, 64U, 13U, false, false},
    {0x2e281d6ac09832a2ULL, true, 128U, 128U, 13U, false, false},
    {0xba495cfae846cee2ULL, true, 128U, 32U, 13U, false, false},
    {0x47d3f3f2d6f1eb5dULL, true, 64U, 64U, 13U, false, false},
    {0x068471cfa027336eULL, true, 64U, 64U, 13U, false, false},
    // House of Gales common dungeon architecture (World/Course/dgn_WindCommon.bch:
    // wind_wall0, wind_wall_noise, wind_edge0, wind_deco0, wind_floor0, wind_floor1)
    // so entry into DungeonW10_A0 renders HD walls on frame 0 without a ~133 ms
    // native-to-HD brightness snap after the black curtain lifts.
    {0x77568525575074f4ULL, true, 64U, 64U, 13U, false, false},
    {0xc5dc89fc26a2e432ULL, true, 64U, 64U, 13U, false, false},
    {0x5b7411c74a82a994ULL, true, 64U, 64U, 13U, false, false},
    {0xc90387c819239905ULL, true, 64U, 64U, 13U, false, false},
    {0x8fe13f0e8d544056ULL, true, 64U, 64U, 13U, false, false},
    {0xd30bb52de640e034ULL, true, 64U, 64U, 13U, false, false},
}};

static_assert([]() constexpr {
    if (kAlbwBootPrewarmTextures.size() > 160U) {
        return false;
    }
    const auto isPow2 = [](uint16_t v) constexpr {
        return v != 0U && (v & static_cast<uint16_t>(v - 1U)) == 0U && v <= 1024U;
    };
    size_t blockingUiCount = 0U;
    for (size_t i = 0U; i < kAlbwBootPrewarmTextures.size(); ++i) {
        const auto& e = kAlbwBootPrewarmTextures[i];
        if (e.Hash == 0ULL || !isPow2(e.Width) || !isPow2(e.Height) || e.NativeFormat > 13U) {
            return false;
        }
        if (i < 28U) {
            if (!e.UiTexture || !e.Blocking) {
                return false;
            }
            ++blockingUiCount;
        } else if (e.Blocking) {
            return false;
        }
        for (size_t j = i + 1U; j < kAlbwBootPrewarmTextures.size(); ++j) {
            if (kAlbwBootPrewarmTextures[j].Hash == e.Hash &&
                kAlbwBootPrewarmTextures[j].UseNewHash == e.UseNewHash) {
                return false;
            }
        }
    }
    return blockingUiCount == 28U && blockingUiCount <= 64U;
}(), "kAlbwBootPrewarmTextures must put 28 unique blocking UI seeds (including EUR & USA font sheets) first followed by 132 unique non-blocking opening-room, UI/map, Blacksmith, Castle, Kakariko, and world seeds");

inline constexpr std::string_view kAlbwDefaultPostTune =
    "look=neutral vib=0.10 cas=0.09 casfar=0.0 bloom=0.10 bloomth=0.80 gi=0.16\n";
inline constexpr std::string_view kAlbwDefaultFxaa = "2\n";
inline constexpr std::string_view kAlbwDefaultDeko3dAniso = "8\n";
inline constexpr std::string_view kAlbwDefaultDynamicResolution = "2.5\n";
inline constexpr std::string_view kAlbwDefaultPostAo = "0\n";
inline constexpr std::string_view kAlbwDefaultPostBloom = "1\n";
inline constexpr std::string_view kAlbwDefaultPostGrade = "1\n";
inline constexpr std::string_view kAlbwDefaultDeko3dEarlySubmit = "40\n";
inline constexpr std::string_view kAlbwWave11MigrationMarker = ".albw_v3_wave11_tune";
inline constexpr std::string_view kAlbwPostTuneMigrationMarker = ".albw_v4_wave13d_tune";
inline constexpr std::string_view kAlbwWave14EarlySubmitMigrationMarker = ".albw_v5_wave14_early_submit";
inline constexpr std::string_view kAlbwWave28lPostTuneMigrationMarker = ".albw_v6_wave28l_cas";
inline constexpr std::string_view kAlbwWave28qEarlySubmitMigrationMarker = ".albw_v7_wave28q_early_submit";
inline constexpr std::string_view kAlbwWave65UiMigrationMarker = ".albw_v8_wave65_ui";

// One-time safe SD config migration:
// - Wave 11 (.albw_v3_wave11_tune): updates untouched default post_ao (1 -> 0)
//   to unlock Maxwell Z24S8 CBC depth compression + HW ZCULL while preserving
//   any post-Wave-11 user AO choice.
// - Wave 13D (.albw_v4_wave13d_tune): updates untouched v1/v2/v3 post_tune to
//   Wave 13D clarity/bloom calibration (cas=0.16 casfar=0.0 bloom=0.10
//   bloomth=0.80 gi=0.16), untouched stock fxaa (1 -> 2 SMAA 1x when MSAA is
//   off), and untouched deko3d_aniso (4 -> 8), strictly preserving custom user
//   edits.
// - Wave 14 (.albw_v5_wave14_early_submit): aligns untouched deko3d_early_submit
//   (0/1/empty -> 64) with shared engine defaults now that Wave 13B-3 caps
//   steady-state frames at 1 early kickoff and Wave 14A adds the 3-chunk GPFIFO
//   safety valve, while strictly preserving custom overrides and post-marker edits.
// Missing files (including dynamic_resolution=2.5, deko3d_aniso=8,
// deko3d_early_submit=64, post_bloom=1, fxaa=2) are seeded cleanly by
// SeedMissingConfigFiles.
// Returns true when at least one config file was rewritten.
inline bool MigrateAlbwPostTuneConfig(const std::filesystem::path& configDir) noexcept {
    try {
        std::error_code ec;
        if (configDir.empty() || !std::filesystem::is_directory(configDir, ec) || ec) {
            return false;
        }
        const auto wave11MarkerPath = configDir / kAlbwWave11MigrationMarker;
        const auto wave13dMarkerPath = configDir / kAlbwPostTuneMigrationMarker;
        const auto wave14MarkerPath = configDir / kAlbwWave14EarlySubmitMigrationMarker;
        const auto wave28lMarkerPath = configDir / kAlbwWave28lPostTuneMigrationMarker;
        const auto wave28qMarkerPath = configDir / kAlbwWave28qEarlySubmitMigrationMarker;
        const auto wave65UiMarkerPath = configDir / kAlbwWave65UiMigrationMarker;
        const bool needWave11 = !std::filesystem::exists(wave11MarkerPath, ec);
        if (ec) {
            return false;
        }
        const bool needWave13d = !std::filesystem::exists(wave13dMarkerPath, ec);
        if (ec) {
            return false;
        }
        const bool needWave14 = !std::filesystem::exists(wave14MarkerPath, ec);
        if (ec) {
            return false;
        }
        const bool needWave28l = !std::filesystem::exists(wave28lMarkerPath, ec);
        if (ec) {
            return false;
        }
        const bool needWave28q = !std::filesystem::exists(wave28qMarkerPath, ec);
        if (ec) {
            return false;
        }
        const bool needWave65Ui = !std::filesystem::exists(wave65UiMarkerPath, ec);
        if (ec) {
            return false;
        }
        if (!needWave11 && !needWave13d && !needWave14 && !needWave28l && !needWave28q && !needWave65Ui) {
            return false;
        }
        const auto writeMarker = [](const std::filesystem::path& path) {
            std::ofstream marker(path, std::ios::binary | std::ios::trunc);
            if (marker) {
                marker << "1\n";
                marker.flush();
            }
        };
        const auto readTrimmedFile = [](const std::filesystem::path& path,
                                        std::string& outTrimmed) -> int {
            // Returns: 0 = missing, 1 = read ok, -1 = error / non-regular / oversized.
            std::error_code fileEc;
            const bool exists = std::filesystem::exists(path, fileEc);
            if (fileEc) {
                return -1;
            }
            if (!exists) {
                return 0;
            }
            if (!std::filesystem::is_regular_file(path, fileEc) || fileEc) {
                return -1;
            }
            const auto fileSize = std::filesystem::file_size(path, fileEc);
            if (fileEc || fileSize > 512U) {
                return -1;
            }
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                return -1;
            }
            std::string contents((std::istreambuf_iterator<char>(in)),
                                 std::istreambuf_iterator<char>());
            if (in.bad()) {
                return -1;
            }
            size_t start = 0U;
            while (start < contents.size() &&
                   (contents[start] == ' ' || contents[start] == '\t' ||
                    contents[start] == '\r' || contents[start] == '\n')) {
                ++start;
            }
            size_t end = contents.size();
            while (end > start &&
                   (contents[end - 1U] == ' ' || contents[end - 1U] == '\t' ||
                    contents[end - 1U] == '\r' || contents[end - 1U] == '\n')) {
                --end;
            }
            outTrimmed.assign(contents.data() + start, end - start);
            return 1;
        };
        const auto writeText = [](const std::filesystem::path& path,
                                  std::string_view text) -> bool {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            if (!out) {
                return false;
            }
            out.write(text.data(), static_cast<std::streamsize>(text.size()));
            out.flush();
            return out.good();
        };

        bool anyRewritten = false;
        std::string trimmed;

        if (needWave11) {
            const auto postAoPath = configDir / "post_ao";
            if (readTrimmedFile(postAoPath, trimmed) == 1 && (trimmed.empty() || trimmed == "1")) {
                if (!writeText(postAoPath, kAlbwDefaultPostAo)) {
                    return false;
                }
                anyRewritten = true;
            }
            writeMarker(wave11MarkerPath);
        }

        if (needWave13d) {
            const auto postTunePath = configDir / "post_tune";
            if (readTrimmedFile(postTunePath, trimmed) == 1) {
                constexpr std::string_view kLegacyV1PreEdgeAa =
                    "look=neutral vib=0.12 cas=0.6 bloom=0.14 bloomth=0.65 gi=0.2 ao=0.5 aor=2.0";
                constexpr std::string_view kLegacyV1WithEdgeAa =
                    "look=neutral vib=0.12 cas=0.6 edgeaa=0.85 bloom=0.14 bloomth=0.65 gi=0.2 ao=0.5 aor=2.0";
                constexpr std::string_view kLegacyV2Cas022 =
                    "look=neutral vib=0.12 cas=0.22 edgeaa=0.85 bloom=0.14 bloomth=0.65 gi=0.2 ao=0.5 aor=2.0";
                constexpr std::string_view kLegacyV3Wave11 =
                    "look=neutral vib=0.12 cas=0.10 casfar=0.0 edgeaa=0.85 bloom=0.14 bloomth=0.65 gi=0.2 ao=0.5 aor=2.0";
                if (trimmed == kLegacyV1PreEdgeAa || trimmed == kLegacyV1WithEdgeAa ||
                    trimmed == kLegacyV2Cas022 || trimmed == kLegacyV3Wave11) {
                    if (!writeText(postTunePath, kAlbwDefaultPostTune)) {
                        return false;
                    }
                    anyRewritten = true;
                }
            }

            // Upgrade untouched stock FXAA ("1" / empty) to SMAA 1x ("2") only
            // when hardware MSAA is not explicitly configured.
            std::string msaaTrimmed;
            const int msaaStatus = readTrimmedFile(configDir / "deko3d_msaa", msaaTrimmed);
            const bool msaaActive =
                (msaaStatus == 1 && !msaaTrimmed.empty() && msaaTrimmed != "0" &&
                 msaaTrimmed != "off" && msaaTrimmed != "false");
            if (!msaaActive) {
                const auto fxaaPath = configDir / "fxaa";
                if (readTrimmedFile(fxaaPath, trimmed) == 1 &&
                    (trimmed.empty() || trimmed == "1")) {
                    if (!writeText(fxaaPath, kAlbwDefaultFxaa)) {
                        return false;
                    }
                    anyRewritten = true;
                }
            }

            const auto anisoPath = configDir / "deko3d_aniso";
            if (readTrimmedFile(anisoPath, trimmed) == 1 &&
                (trimmed.empty() || trimmed == "4")) {
                if (!writeText(anisoPath, kAlbwDefaultDeko3dAniso)) {
                    return false;
                }
                anyRewritten = true;
            }

            writeMarker(wave13dMarkerPath);
        }

        if (needWave14) {
            const auto earlySubmitPath = configDir / "deko3d_early_submit";
            if (readTrimmedFile(earlySubmitPath, trimmed) == 1 &&
                (trimmed.empty() || trimmed == "0" || trimmed == "1")) {
                if (!writeText(earlySubmitPath, kAlbwDefaultDeko3dEarlySubmit)) {
                    return false;
                }
                anyRewritten = true;
            }
            writeMarker(wave14MarkerPath);
        }

        if (needWave28l) {
            // Upgrade untouched Wave 13D post_tune (cas=0.16) to cas=0.09 while
            // keeping casfar=0.0 so Z24S8 CBC compression + FastGi1Vib remain active.
            const auto postTunePath = configDir / "post_tune";
            if (readTrimmedFile(postTunePath, trimmed) == 1) {
                constexpr std::string_view kLegacyV4Wave13d =
                    "look=neutral vib=0.10 cas=0.16 casfar=0.0 bloom=0.10 bloomth=0.80 gi=0.16";
                if (trimmed == kLegacyV4Wave13d) {
                    if (!writeText(postTunePath, kAlbwDefaultPostTune)) {
                        return false;
                    }
                    anyRewritten = true;
                }
            }
            writeMarker(wave28lMarkerPath);
        }

        if (needWave28q) {
            // Upgrade untouched Wave 14 deko3d_early_submit (64) to 40 draws
            // for prompt GM20B kickoff without mid-frame idle holes
            // while strictly preserving any custom user override (e.g. 0, 32).
            const auto earlySubmitPath = configDir / "deko3d_early_submit";
            if (readTrimmedFile(earlySubmitPath, trimmed) == 1 &&
                (trimmed.empty() || trimmed == "64" || trimmed == "24")) {
                if (!writeText(earlySubmitPath, kAlbwDefaultDeko3dEarlySubmit)) {
                    return false;
                }
                anyRewritten = true;
            }
            writeMarker(wave28qMarkerPath);
        }

        if (needWave65Ui) {
            // One-time safe Wave 65 UI migration: ALBW prefers proportional
            // Switch OS / config/menu_font.ttf UI typography (PreferGameBodyFont =
            // false). A stale config/menu_system_font containing "0" disables both
            // Switch OS shared fonts and config/menu_font.ttf, forcing bitmap8x8 on
            // the Loading Screen and non-system fallback in Settings. Remove stale
            // "0" once while strictly preserving explicit "1", custom
            // config/menu_font.ttf, and any post-marker user edit.
            const auto menuFontCfgPath = configDir / "menu_system_font";
            if (readTrimmedFile(menuFontCfgPath, trimmed) == 1 && trimmed == "0") {
                std::filesystem::remove(menuFontCfgPath, ec);
                if (ec) {
                    return false;
                }
                anyRewritten = true;
            }
            writeMarker(wave65UiMarkerPath);
        }

        return anyRewritten;
    } catch (...) {
        return false;
    }
}

inline void RegisterTitleHooks() noexcept {
    StarboardCtr::TitleHooks h{};
    h.Identity.Slug = "albw";
    h.Identity.DisplayName = "A Link Between Worlds";
    h.Identity.AppId = "albw_native_game";
    h.Identity.ConfigFilename = "albw_native_game.json";
    h.Identity.ControlsConfigFilename = "albw_controls.json";
    h.Identity.UiProfile = "albw";
    h.Identity.SwitchRootDir = "sdmc:/switch/albw";
    h.Identity.NroFilename = "albw.nro";
    h.Identity.MinCompatibleShaderRecipeVersion = 2U;
    h.Identity.PluginFilename = "albw_title_aot.so";
    h.Identity.WindowsPluginFilename = "albw_title_aot.dll";
    h.Identity.ProcessManifestFilename = "albw_native_process_manifest.json";
    h.Identity.DefaultUpdaterManifestUrl =
        "https://github.com/starboard-nx/albw-switch/releases/latest/download/albw-switch-release.json";
    h.Identity.PcSetupToolName = "albw-switch-setup";
    h.Identity.GameFontArchive = "EU/RegionBoot.szs";
    h.Identity.GameFontArchiveFallbacks = {
        "US/RegionBoot.szs", "JP/RegionBoot.szs", "KR/RegionBoot.szs", {}, {}, {}};
    h.Identity.TitleFontName = "@largest-font";
    h.Identity.TextFontName = "@largest-font";
    h.Identity.SmallFontName = "";
    // Hyrule canopy emerald, deep forest slate, and antique Triforce gold theme.
    // Deep backdrop scrim (alpha 212) keeps paused gameplay calm behind Settings.
    h.MenuTheme.Dim = StarboardCtr::PackRgba32(4, 10, 7, 212);
    h.MenuTheme.Shadow = StarboardCtr::PackRgba32(2, 8, 5, 170);
    h.MenuTheme.Rim = StarboardCtr::PackRgba32(218, 182, 84, 245);
    h.MenuTheme.Panel = StarboardCtr::PackRgba32(22, 52, 34, 252);
    h.MenuTheme.PanelLight = StarboardCtr::PackRgba32(27, 62, 41, 255);
    h.MenuTheme.Button = StarboardCtr::PackRgba32(30, 68, 44, 255);
    h.MenuTheme.ButtonSelected = StarboardCtr::PackRgba32(38, 86, 56, 255);
    h.MenuTheme.SelectRim = StarboardCtr::PackRgba32(236, 198, 82, 255);
    h.MenuTheme.TitleText = StarboardCtr::PackRgba32(248, 224, 128, 255);
    h.MenuTheme.Text = StarboardCtr::PackRgba32(236, 240, 224, 255);
    h.MenuTheme.SelectedText = StarboardCtr::PackRgba32(255, 252, 238, 255);
    h.MenuTheme.NoteText = StarboardCtr::PackRgba32(188, 206, 178, 255);
    h.MenuTheme.AccentOn = StarboardCtr::PackRgba32(54, 192, 96, 255);
    h.MenuTheme.AccentOff = StarboardCtr::PackRgba32(54, 82, 64, 255);
    h.MenuTheme.AccentOther = StarboardCtr::PackRgba32(228, 184, 70, 255);
    h.MenuTheme.TabInactive = StarboardCtr::PackRgba32(16, 40, 26, 235);
    h.MenuTheme.TabInactiveText = StarboardCtr::PackRgba32(174, 196, 168, 235);
    h.MenuTheme.Divider = StarboardCtr::PackRgba32(218, 182, 84, 62);
    h.MenuTheme.Sidebar = StarboardCtr::PackRgba32(15, 39, 25, 254);
    h.MenuTheme.SidebarActive = StarboardCtr::PackRgba32(31, 74, 48, 255);
    h.MenuTheme.SidebarText = StarboardCtr::PackRgba32(174, 196, 168, 235);
    h.MenuTheme.SidebarActiveText = StarboardCtr::PackRgba32(248, 228, 146, 255);
    h.MenuTheme.FooterBg = StarboardCtr::PackRgba32(16, 40, 26, 255);
    h.MenuTheme.ControlSurface = StarboardCtr::PackRgba32(15, 38, 24, 255);
    h.MenuTheme.ControlSurfaceSelected = StarboardCtr::PackRgba32(22, 54, 35, 255);
    h.MenuTheme.ControlText = StarboardCtr::PackRgba32(244, 236, 204, 255);
    h.MenuTheme.BadgeBg = StarboardCtr::PackRgba32(240, 234, 210, 255);
    h.MenuTheme.BadgeBorder = StarboardCtr::PackRgba32(18, 42, 26, 255);
    h.MenuTheme.ThumbFill = StarboardCtr::PackRgba32(252, 248, 234, 255);
    h.MenuTheme.UseMarioFontIcons = false;
    h.MenuTheme.UseGameTitleFont = false;
    h.MenuTheme.PreferGameBodyFont = false;
    h.MenuTheme.BoldGameBodyFont = false;
    h.MenuTheme.TitleDropShadow = true;
    h.SelectProfile = &SelectProfile;
    h.EnableRightEyeSkip = true;
    h.EnableWidescreenFrustum = false;
    h.Native60Hz = true;
    h.UseNw4cViewMatrixUniforms = false;
    h.ShowMiiSettings = false;
    h.ShowDistanceFogSetting = false;
    h.ShowMotionSettings = false;
    h.DefaultDepthPrepassOff = true;
    h.DefaultPostAoOff = true;
    h.DefaultTriggersAsShoulders = true;
    h.GpuScaleForceWorldTextures = true;
    h.GpuScaleForceLargeUnreplaced2d = true;
    h.ButtonMapActionLabels = {
        "A", "B", "X", "Y",
        "L (Boots)", "R (Shield)", "ZL (Map Out)", "ZR (Map In)",
        "Start", "Select",
        "D-Pad Up", "D-Pad Down", "D-Pad Left", "D-Pad Right",
    };
    h.Settings = MakeAlbwSettingsProvider();
    h.Cheats = MakeAlbwCheatsProviderOutOfLine();
    h.NativeOverlay = MakeAlbwNativeOverlayProviderOutOfLine();
    h.CutsceneSkip = MakeAlbwCutsceneSkipProviderOutOfLine();
    h.DspHaptics = kAlbwDspHaptics;
    h.TextureHashAliases = AlbwTextureHashAliasesOutOfLine();
    h.BootPrewarmTextures = kAlbwBootPrewarmTextures;
    h.TextureColorTransform = MakeAlbwTextureColorTransformHooksOutOfLine();
    h.PatchDecompressedData = &AlbwPatchMessageTextOutOfLine;
    h.SuppressInputFrameDelay = &AlbwSuppressInputFrameDelayOutOfLine;
    // RAM-tiered sequential boot RomFS preload of the boot-critical unmodified
    // vanilla-weight prefix (12/16/20/24 MiB by available Switch RAM so Switch
    // mount stays fast; 100% cross-tier savestate compatible and lower priority
    // than user mods), paired with non-blocking background warming of the
    // remaining hot Hyrule/Lorule/Dungeon/Jack.bcsar archives into the shared
    // CtrRomFsBlockCache during Title/File Select, while keeping legacy
    // multi-region savestate rescue intact for Builds 5/6/7.
    h.BuildVirtualRomFsFiles = &BuildAlbwBootVirtualRomFs;
    h.PlanBootRomFsWarmRanges = &PlanAlbwBootRomFsWarm;
    h.BuildLegacyVirtualRomFsFiles = &BuildAlbwLegacyOverworldLodVirtualRomFsFiles;
    // Standard CTR Memory Mode 2 (96 MiB) + two targeted heap sizing patches:
    //  1. ResMgr::initialize (0x00103E9C, identical across EU/NA/JP): expand
    //     Res:Root from 0x01A60000 -> 0x03260000 (+24 MiB), growing ping-pong
    //     Res:Stage0 / Res:Stage1 from 4.915 MiB -> 16.915 MiB each so full-
    //     detail 1-hop + 2-hop overworld neighbour archives fit comfortably.
    //  2. ActorMgr::initialize (EU 0x004C58C8 / NA 0x004C58F0 / JP 0x004C70CC /
    //     KR 0x004C5C7C / TW 0x004C5AA4):
    //     double ActorUnitHeap's per-actor block size from 32 KiB (0x8000) ->
    //     64 KiB (0x10000) so dense full-detail 1-hop terrain models (such as
    //     Kakariko Village's ~400-submesh BCH) never exhaust a 32 KiB
    //     ActorAdditionalHeap during nw::gfx::Model construction.
    static constexpr std::array<StarboardCtr::TitleAotImm32Patch, 6> kAlbwAotImm32Patches{{
        {0x00103E9CU, 0x01A60000U, 0x03260000U, 4U},
        {0x004C58C8U, 0x00008000U, 0x00010000U, 2U},
        {0x004C58F0U, 0x00008000U, 0x00010000U, 2U},
        {0x004C70CCU, 0x00008000U, 0x00010000U, 2U},
        {0x004C5C7CU, 0x00008000U, 0x00010000U, 2U},
        {0x004C5AA4U, 0x00008000U, 0x00010000U, 2U},
    }};
    static constexpr std::array<StarboardCtr::TitleDefaultConfigFile, 8> kAlbwDefaultConfigFiles{{
        {"deko3d_aniso", kAlbwDefaultDeko3dAniso},
        {"deko3d_early_submit", kAlbwDefaultDeko3dEarlySubmit},
        {"dynamic_resolution", kAlbwDefaultDynamicResolution},
        {"fxaa", kAlbwDefaultFxaa},
        {"post_ao", kAlbwDefaultPostAo},
        {"post_bloom", kAlbwDefaultPostBloom},
        {"post_grade", kAlbwDefaultPostGrade},
        {"post_tune", kAlbwDefaultPostTune},
    }};
    h.MinAppMemoryBytes = 96U << 20U;
    h.AotImm32Patches = kAlbwAotImm32Patches;
    h.DefaultConfigFiles = kAlbwDefaultConfigFiles;
#if defined(__SWITCH__)
    (void)MigrateAlbwPostTuneConfig(std::filesystem::path(h.Identity.SwitchConfigDirNoSlash()));
#endif
    StarboardCtr::SetTitleHooks(h);
    // Seed captured ALBW PICA fragment states into shadercache/ BEFORE
    // RunSwitchShaderPrecompileIfNeeded() scans the directory so recipe=10
    // precompiles dialogue text combiner shaders ahead of time.
    AlbwSeedExtraFragmentStatesOnSwitch();
}

} // namespace StarboardTitle
