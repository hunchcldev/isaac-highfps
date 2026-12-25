// Isaac high-FPS mod — verified addresses for The Binding of Isaac: Rebirth
// Repentance+ build v1.9.7.17 ("J460"), PE32 x86, image base 0x400000.
//
// Confidence tags:
//   [LIVE]  read out of the running process and confirmed
//   [VER]   static finding that an independent adversarial pass re-read byte-for-byte
//   [SIG]   recovered from a REPENTOGON ZHL signature that matched our binary exactly once
//           AND was cross-checked structurally (a unique match alone is NOT enough:
//           the published Manager::Render pattern matched a resize handler here)
//   [OPEN]  not yet proven — do not patch against this
#pragma once
#include <cstdint>

namespace isaac {

inline constexpr uintptr_t kImageBase = 0x00400000;

// ------------------------------------------------------------ build select
// The game ships as two diverging x86 builds we support with ONE dll: the main-folder
// Steam build (v1.9.7.17, "J460") and the REPENTOGON build in the Repentogon\ subfolder
// (v1.9.7.12, "J273" - the version the REPENTOGON launcher pins; its bsdiff patch turns
// the Steam J460 exe into exactly this file). They are different compilations - every
// image address moved, three Manager members shifted, and the frame limiter + update
// wrapper have a different SHAPE (see RemoveFrameLimiter / InstallWrapperHook). Struct
// member offsets are identical.
//
// Detection is the PE TimeDateStamp read from the host exe's in-memory header. The header
// is NOT encrypted (only .text is, by the Steam DRM stub that runs after us), so this is
// safe to read at init before anything else - unlike a .text byte probe. It is also
// rename-proof, unlike keying on the "Repentogon" folder name. The 1.9.7.12 stamp was
// cross-checked against the launcher's shipped isaac-ng.exe.patch: the bytewise delta it
// applies to the J460 header turns 0x69E6E3A7 into 0x68154D8D, so the exe the launcher
// produces today is the one these addresses were taken from.
//
// Any stamp that is neither of these leaves the 1.9.7.17 set in place, and from then on the
// only protection is that every address is checked to be mapped (Readable in dllmain) and
// every patch site compared byte-for-byte before anything is written. That is what makes an
// unknown build a no-op rather than a crash, which is what the README promises.
enum Build { kBuild_1_9_7_17 = 0, kBuild_1_9_7_12 = 1, kBuild_1_9_7_19 = 2, kBuild_1_9_7_20 = 3,
             kBuild_Signature = 4, kBuild_1_9_7_22 = 5 };
inline Build g_build = kBuild_1_9_7_17;
inline bool  g_isRepentogon = false;
constexpr uint32_t kTimeDateStamp_1_9_7_22 = 0x6B2E00D5;
constexpr uint32_t kTimeDateStamp_1_9_7_20 = 0x6B0775BF;
constexpr uint32_t kTimeDateStamp_1_9_7_19 = 0x6B01D5E1;
constexpr uint32_t kTimeDateStamp_1_9_7_17 = 0x69E6E3A7;
constexpr uint32_t kTimeDateStamp_1_9_7_12 = 0x68154D8D;

// Addresses that MOVE between builds are mutable globals, seeded with the 1.9.7.17 values
// and overwritten by SelectBuild() for 1.9.7.12. Use sites are unchanged - they were
// `isaac::kX` before and still are; they are just no longer compile-time constants.

// ---------------------------------------------------------------- globals
// g_Manager: the global Manager*. [SIG] captured from the g_Manager ZHL pattern,
// [LIVE] dereferenced in the running game and all member offsets below read back sane.
inline uintptr_t kGManagerPtr   = 0x00C7169C;
inline uintptr_t kGameObjPtr    = 0x00C71678;  // g_Game; was hardcoded in dllmain
inline uintptr_t kGameTick      = 0x000264F8;  // Game + this = 30 Hz gameplay clock
inline uintptr_t kGMenuManager  = 0x00C72A20;  // [SIG]+[VER] g_MenuManager; Manager::Update's menu branch reads it
inline uintptr_t kGWindowFlags  = 0x00C798E4;  // [VER] bit 0x200 = vsync enabled

// ------------------------------------------------ scene motion: menus, transitions
// Two more engine values the renderer reads straight out of state that only moves on a
// fixed cadence, both previewed the way the room scroll is (sample at real frames, write
// an interpolated value before each render, restore before the engine runs again).
//
// Manager::_state: 1 = main menu (MenuManager::Update runs once per 60 Hz wrapper call,
// no parity gate), 2 = game (the parity-gated phase machine). [VER] both builds, from the
// state switch in Manager::Update (`mov eax,[this+8]; dec eax; cmp eax,4; ja; jmp [tbl]`).
inline constexpr uintptr_t kMgrState = 0x8;

// RoomTransition lives inline in Game. [VER] both builds: Game::Update calls its Update
// through `lea ecx,[game+1B83Ch]` once per 30 Hz tick and returns early while it is
// active (so the gameplay clock stands still during a slide), and Game::Render draws it
// instead of the room when _mode is 2 or 3. Update ends by recomputing
// _progress = float(_counter) / float(_duration); Render eases that as 3t^2 - 2t^3 and
// offsets both rooms by eased * (ortho + margin) along _direction. Nothing else reads it.
inline constexpr uintptr_t kRoomTransitionInGame = 0x1B83C;
inline constexpr uintptr_t kRtMode     = 0x0;   // int: 0 idle, 2/3 = slide drawn by RoomTransition::Render
inline constexpr uintptr_t kRtCounter  = 0x4;   // int, +1 per tick
inline constexpr uintptr_t kRtDuration = 0x8;   // int
inline constexpr uintptr_t kRtProgress = 0xC;   // float, the value Render consumes

// MenuManager::_ViewPosition, the camera the whole main menu is drawn relative to. [VER]
// both builds: MenuManager::Update eases it toward the selected page's slot every call
// (snaps when within 1 unit), MenuManager::Render adds it to every element it draws.
// _moving is the byte Update tests to decide whether to ease at all.
inline constexpr uintptr_t kMenuViewPosition = 0x44;   // float2
inline constexpr uintptr_t kMenuMoving       = 0xC;    // byte

// ------------------------------------------------------- Manager members
// Offsets from *g_Manager. Note REPENTOGON publishes 0x4A8B8 for _framecount and
// 0x2A1FB for _enableInterpolation on their 1.9.7.12 build — both differ from ours,
// so these were derived against THIS binary, not ported.
inline uintptr_t kMgrFrameCount        = 0x4ABBC;  // [LIVE] +1 per main-loop iteration (varies: 12 = 0x4A8B8)
inline constexpr uintptr_t kMgrFps               = 0x4B12C;  // [LIVE] engine's own 1/dt (unused by code)
inline constexpr uintptr_t kMgrOptionsConfig     = 0x2A33C;  // [VER]
inline constexpr uintptr_t kMgrEnableInterp      = 0x2A3C0;  // [LIVE] optionsConfig + 0x84

// -------------------------------------------------------- Entity members
// [VER] derived from the Lua accessor thunks (Position getter 0x417290,
// Velocity getter 0x4172D0), not guessed. _flags/_velocity independently agree
// with REPENTOGON's published member table.
inline constexpr uintptr_t kEntType        = 0x028;
inline constexpr uintptr_t kEntFlags       = 0x168;  // uint64, lo dword here, hi at 0x16C
inline constexpr uintptr_t kEntPreviewFlag = 0x175;  // byte: "Position currently holds a preview"
inline constexpr uintptr_t kEntPosition    = 0x33C;  // float2
inline constexpr uintptr_t kEntPosBackup   = 0x344;  // float2, written by Interpolate()
inline constexpr uintptr_t kEntVelocity    = 0x360;  // float2
inline constexpr uintptr_t kEntFrictionBase= 0x368;
inline constexpr uintptr_t kEntFriction    = 0x36C;
inline constexpr uintptr_t kEntTimeScale   = 0x39C;  // float, ctor-init 1.0 at 0x6A94F0

inline constexpr uint64_t kFlagNoInterpolate      = 1ull << 1;
inline constexpr uint64_t kFlagInterpolationUpdate= 1ull << 14;

// ------------------------------------------------------- room camera
// The camera is a SEPARATE 0x94-byte object, not inline in the Game object - which is why
// scanning the Game object for it turned up nothing. It is reached Game -> Room -> Camera:
//   Room   = *(Game + 0x18300)   the same pointer the entity list is walked through
//   Camera = *(Room + 0x11F8)    Room::_Camera, from REPENTOGON's Room.zhl
//   pos    =  Camera + 0x60      the render position, a float2
// [LIVE] verified in the running game: Camera+0x60/+0x64 read back the exact player position
// and scrolled with movement; Camera+0x8C is _shouldOverride (matches REPENTOGON's Camera.zhl)
// and Camera+0x90 is the 0.1 ease factor. It is written at 60 Hz (Camera::DoUpdate) and read
// by the render every frame, so uncapped it holds for three frames and then jumps - exactly
// the big-room judder.
inline constexpr uintptr_t kRoomInGame   = 0x18300;  // [LIVE] Game -> current Room*
inline constexpr uintptr_t kCameraInRoom = 0x11F8;   // [SIG] Room::_Camera (Room.zhl)
inline constexpr uintptr_t kCamPosition  = 0x60;     // [LIVE] Camera focus position, float2

// What the renderer ACTUALLY consumes. Camera+0x60 is only the camera's own focus
// state: once per 60 Hz frame Camera::DoUpdate (0x9437E0 -> 0x943830) maps it through
// the same 0.65 world->screen transform the sprites use, clamps it to the room, and
// stores the result here - and every sprite draw adds THIS field, post-snap
// (Room::Render 0x80F200 passes &Room+0x1204 into every Entity::Render).
// [LIVE] proven by cadence: this field steps at exactly 60 Hz while our Camera+0x60
// previews ran at 180 - which is why previewing the camera field never reached the
// screen, and why the extrapolated player sawtoothed against the frozen scroll.
inline constexpr uintptr_t kRoomScrollOfs = 0x1204;  // [VER]+[LIVE] float2, screen units

// ------------------------------------------------- render pixel snapping
// The world->screen mapping every sprite renderer inlines ([VER] three copies in
// Entity_Player::Render 0x78CA00, more in Room::Render 0x80F200):
//   screen = floor(((world - 60|140) * 0.65 + (ortho - 338|182) * 0.5) * s + 0.5) / s
//          + scrollOffset
// with s = *kSnapScaleA * *kSnapScaleB ([LIVE] 1.0 * 2.0 = 2 RT pixels per screen unit)
// and scrollOffset = Room+0x1204/+0x1208, the camera-derived term - added AFTER the
// snap. The position term is therefore quantised to the render-target pixel grid
// independently of the camera, which is what makes a screen-locked sprite oscillate
// one RT pixel against a smoothly scrolling background (the big-room walk shiver).
inline uintptr_t kSnapScaleA = 0x00BF941C;  // [VER]+[LIVE] float 1.0
inline uintptr_t kSnapScaleB = 0x00BF93E8;  // [VER]+[LIVE] float 2.0

// The CRT floor() every snap site calls. Each site is `mulss` by the scale product,
// `addss` a 0.5 constant, `call floor`, `divss` back - i.e. round-to-nearest on the RT
// grid. The sites are found at runtime by exactly that context (a direct E8 call to
// floor with a 0.5 addss and a kSnapScaleA reference in the preceding bytes), never by
// a hardcoded list: the compiler inlined the idiom dozens of times and a list would rot.
inline uintptr_t kCrtFloor = 0x00AF0917;    // [VER] double floor(double), cdecl

// ------------------------------------------------------ stage light rays
// FXLayers::Render - the per-stage overlay that draws Cathedral's light shafts and the
// rays some Basement rooms roll - advances every ray's phase by its speed on every CALL,
// and Room::Render calls it once per rendered frame. The brightness a few lines up is
// (sin(phase) + 1) / 2, so vanilla's 60 Hz glimmer becomes a display-rate one under us
// (issue #9: 2.75x too fast at 165 Hz). This is the address of the three-instruction
// advance inside the per-ray loop; see InstallRayPhaseGate for the shape it must have.
// [VER] both builds: unique match for the shape, no branch lands inside it, flags are
// clobbered by the loop's own `add esi,14h` right after, xmm0 is dead afterwards.
//   17: F3 0F 10 44 06 04  movss xmm0,[esi+eax+4]   ray.speed
//       F3 0F 58 44 06 08  addss xmm0,[esi+eax+8]   + ray.phase
//       F3 0F 11 44 06 08  movss [esi+eax+8],xmm0   ray.phase =
//       83 C6 14           add esi,14h              next ray (20-byte element)
//   12: same at 0x96DA9E with the SIB base/index swapped ([eax+esi]).
inline uintptr_t kRayPhaseAdvance = 0x009955A9;   // [VER] inside FXLayers::Render 0x9948F0

// Entity vtable layout. Slot 4 is the render-preview step; REPENTOGON's own
// source marks it `skip; // Interpolate`.
inline constexpr int kVtUpdate      = 3;   // +0x0C
inline constexpr int kVtInterpolate = 4;   // +0x10
inline constexpr int kVtRender      = 5;   // +0x14

// ------------------------------------------------------------- functions
inline constexpr uintptr_t kIsaacMain        = 0x00931050;  // [SIG]+[VER] confirmed as main()
inline constexpr uintptr_t kManagerRender    = 0x009555C0;  // [SIG] anchor 0x955C8A lands inside
inline uintptr_t           kManagerUpdateWrp = 0x009AB6D0;  // [VER] thin wrapper -> phase machine
inline constexpr uintptr_t kPhaseMachine     = 0x00954CD0;  // [VER] takes a bool; re-entrant!
inline constexpr uintptr_t kInterpStep       = 0x006FD3F0;  // [VER] the odd-frame substep driver
inline constexpr uintptr_t kEntityUpdateBase = 0x006AE820;  // [VER] the ONE gameplay integrator
inline constexpr uintptr_t kEntityInterpBase = 0x006B0EB0;  // [VER] base Interpolate (vt[4])
inline constexpr uintptr_t kRoomGetTimeScale = 0x007EA3E0;  // [SIG]+[VER] shared TimeScale source
inline constexpr uintptr_t kGameIsPaused     = 0x006FD350;  // [SIG]
inline constexpr uintptr_t kGetRenderPosition= 0x0067F310;  // [SIG]

// ------------------------------------------------------------ patch sites
inline uintptr_t kWrapperPushOperand = 0x00C5C510;

inline uintptr_t kLimiterFlagTest = 0x0093134D;
inline uintptr_t kLimiterVsyncJnz = 0x0093135B;

// The 1/60 limiter constant. THREE readers in main(), not two — the third is a
// watchdog comparing (1/60)/dt against 1.1 and force-enabling the limiter after
// 30 consecutive fast frames. Missing it means the cap silently comes back.
inline constexpr uintptr_t kConst1Over60   = 0x00BAA498;  // [VER] double 0.016666666666666666
inline constexpr uintptr_t kLimiterMain[]  = {0x0093136E, 0x00931445};  // [VER]
inline constexpr uintptr_t kLimiterWatchdog= 0x0093129F;                // [VER] the one we'd have missed
inline constexpr uintptr_t kLimiterLoading[]= {0x008FC3B1, 0x008FC450}; // [VER] loading-screen loop

// The integrator's two TimeScale reads. 8-byte instructions, so a 5-byte jmp fits.
// Scale HERE, never the stored +0x39C field: that same field feeds the per-tick timer
// accumulator at 0x6AE867-0x6AE88E, which must keep counting at 30 Hz.
inline constexpr uintptr_t kIntegratorTsRead[] = {0x006AEB95, 0x006AEBF9};  // [VER]

// The hardcoded 0.5 of the render preview. The constant at 0xBAA2D0 is shared by
// 2810 instructions binary-wide — NEVER patch it in place. Patch the abs32 operand
// of each mulss instead (operand sits at instruction+4).
inline uintptr_t kConstHalfShared = 0x00BAA2D0;  // [VER] float 0.5, 2810 users
inline uintptr_t kConst065        = 0x00BAA324;  // [VER] float 0.65, world->screen
inline constexpr uintptr_t kPreviewHalfOperand[] = {      // [VER] instruction+4
    0x006B0F43, 0x006B0F4B,  // base Interpolate (Player, Bomb, Slot, + delegated)
    0x0065C583, 0x0065C5A7,  // Projectile
    0x00967F85, 0x00967FA5,  // Knife
    0x0097E761, 0x0097E781,  // Laser
    0x0067989A, 0x00679BE8,  // Tear
};

// ------------------------------------------------- KAGE graphics / overlay
// Everything here was read out of THIS binary, mostly by following the engine's own
// "Colormod Surface" path in sub_6FBC10 — the same sequence we imitate: create a
// procedural render target, push/bind it, draw, flush, pop, blit it full-screen.
inline uintptr_t kGraphicsManager   = 0x00C798E0;  // [VER] +4 == kGWindowFlags
inline uintptr_t kScreenWidth       = 0x00C79110;  // [VER] uint32, feeds every surface
inline uintptr_t kScreenHeight      = 0x00C79114;  // [VER] uint32
inline uintptr_t kOrthoWidth        = 0x00C78DC4;  // [VER] float, full-screen quad
inline uintptr_t kOrthoHeight       = 0x00C78EDC;  // [VER] float
inline uintptr_t kCurrentShader     = 0x00C379B8;  // [VER] written by kSelectShader (0 on 12 = overlay off)

// Manager fields, relative to kGraphicsManager.
inline constexpr uintptr_t kMgrBlendState     = 0x20;  // [VER] 5 dwords, reset by Clear()
inline constexpr uintptr_t kMgrCurRenderTgt   = 0x68;  // [VER] == 0x00C79948

// [VER] all four confirmed by disassembly, including their stack cleanup:
// Overlay path only. On 1.9.7.12 the KAGE render pipeline was refactored (Clear/Flush
// became vtable calls, CreateRenderTgt's arg order changed), so these are left 0 there
// and the overlay is disabled - core high-FPS + subpixel do not touch them.
inline uintptr_t kPushRenderTarget  = 0x00683680;  // no args, retn
inline uintptr_t kPopRenderTarget   = 0x006836C0;  // no args, retn ("stack is empty!")
inline uintptr_t kSetRenderTarget   = 0x00A18300;  // thiscall(mgr, target, screenSized), retn 8
inline uintptr_t kClearTarget       = 0x00A18230;  // thiscall(mgr), clears to (0,0,0,0)
inline uintptr_t kFlushBatches      = 0x00A19180;  // thiscall(mgr, 1), retn 4
inline uintptr_t kSelectShader      = 0x00A14050;  // stdcall(x) -> KAGE_ColorTextureShader
inline uintptr_t kCreateRenderTgt   = 0x00A11F30;  // stdcall(&out, w, h, name, &color), retn 0x14

// ImageBase vtable slots, byte offsets confirmed at the engine's own call sites.
inline constexpr int kVtImageRender    = 5;   // +0x14  Render(SourceQuad*, DestQuad*, KColor*)
inline constexpr int kVtImageSetFilter = 18;  // +0x48  SetFilterMode(min, mag)
inline constexpr uintptr_t kImgFilterCacheMin = 0x38;  // engine mirrors the filter mode here
inline constexpr uintptr_t kImgFilterCacheMag = 0x3C;

// LuaEngine::PostRender — where mods are given the finished world to draw on, and so the
// one place in the frame where compositing our own layer is guaranteed to be both legal
// and correctly ordered. Exactly one caller (0x006FC0A6, inside the render function), and
// its prologue `55 8B EC 6A FF` is 5 bytes on an instruction boundary.
inline uintptr_t kLuaPostRender     = 0x00863680;  // [VER]

// The rollback loop that undoes previews before the authoritative tick.
// Self-contained; iterates Game+0x125C (array) / +0x1264 (count).
inline constexpr uintptr_t kRollbackLoopBegin = 0x009551D8;  // [VER]
inline constexpr uintptr_t kRollbackLoopEnd   = 0x0095522A;  // [VER]

// Gate we replace. 0x9551CF `F6 87 BC AB 04 00 01` test byte [edi+4ABBC],1
//                  0x9551D6 `75 60`               jnz -> preview branch
// 9-byte window, nothing branches into it. [VER]
inline constexpr uintptr_t kGateParity = 0x009551CF;

// ---------------------------------------------------------- build selection
// Called once at init with the host exe's PE TimeDateStamp, before any address above is
// read. Leaves the 1.9.7.17 defaults in place for that build (and for any unknown stamp,
// where the caller must still validate every patch site by its bytes before writing).
// For 1.9.7.12 it retargets the addresses that moved. The wrapper-hook and limiter SITES
// are not here - those live in their build-specific patch functions in dllmain, because
// the code shape differs, not just the address.
inline bool IsKnownBuild(uint32_t timeDateStamp) {
    return timeDateStamp == kTimeDateStamp_1_9_7_22 || timeDateStamp == kTimeDateStamp_1_9_7_20 ||
           timeDateStamp == kTimeDateStamp_1_9_7_19 || timeDateStamp == kTimeDateStamp_1_9_7_17 ||
           timeDateStamp == kTimeDateStamp_1_9_7_12;
}

inline void SelectBuild(uint32_t timeDateStamp) {
    if (timeDateStamp == kTimeDateStamp_1_9_7_22) {
        g_build = kBuild_1_9_7_22;

        kGManagerPtr   = 0x00CA41DC;
        kGameObjPtr    = 0x00CA3638;
        kGMenuManager  = 0x00CA49E8;
        kGameTick      = 0x0002650C;
        kMgrFrameCount = 0x0004AE94;

        kManagerUpdateWrp   = 0x009CAA00;
        kWrapperPushOperand = 0x00C8E114;
        kLimiterFlagTest    = 0x0094D1BD;
        kLimiterVsyncJnz    = 0x0094D1CB;

        kConstHalfShared = 0x00BD7D30;
        kConst065        = 0x00BD7D84;
        kSnapScaleA      = 0x00C2A418;
        kSnapScaleB      = 0x00C2A420;
        kCrtFloor        = 0x00B19967;
        kRayPhaseAdvance = 0x009B4A36;

        kGraphicsManager = 0x00CA8990;
        kGWindowFlags    = 0x00CA8994;
        kScreenWidth     = 0x00CA8114;
        kScreenHeight    = 0x00CA8118;
        kOrthoWidth      = 0x00CA7EBC;
        kOrthoHeight     = 0x00CA8110;
        kCurrentShader   = 0x00C69028;

        kPushRenderTarget = 0x0068F110;
        kPopRenderTarget  = 0x0068F160;
        kSetRenderTarget  = 0x00A39BA0;
        kClearTarget      = 0x00A39AF0;
        kFlushBatches     = 0x00A3A900;
        kSelectShader     = 0x00A35900;
        kCreateRenderTgt  = 0x00A33520;
        kLuaPostRender    = 0x008738D0;
        return;
    }
    if (timeDateStamp == kTimeDateStamp_1_9_7_20) {
        g_build = kBuild_1_9_7_20;

        kGManagerPtr   = 0x00C9B194;
        kGameObjPtr    = 0x00C9A5F8;
        kGMenuManager  = 0x00C9B9A4;
        kGameTick      = 0x00026508;
        kMgrFrameCount = 0x0004AE8C;

        kManagerUpdateWrp   = 0x009C2E40;
        kWrapperPushOperand = 0x00C84FF4;
        kLimiterFlagTest    = 0x009469CD;
        kLimiterVsyncJnz    = 0x009469DB;

        kConstHalfShared = 0x00BCF4C0;
        kConst065        = 0x00BCF518;
        kSnapScaleA      = 0x00C21418;
        kSnapScaleB      = 0x00C21420;
        kCrtFloor        = 0x00B11877;
        kRayPhaseAdvance = 0x009ACDF6;

        kGraphicsManager = 0x00C9F950;
        kGWindowFlags    = 0x00C9F954;
        kScreenWidth     = 0x00C9F0D4;
        kScreenHeight    = 0x00C9F0D8;
        kOrthoWidth      = 0x00C9EE7C;
        kOrthoHeight     = 0x00C9F0D0;
        kCurrentShader   = 0x00C5FF08;

        kPushRenderTarget = 0x0068A4F0;
        kPopRenderTarget  = 0x0068A540;
        kSetRenderTarget  = 0x00A31F10;
        kClearTarget      = 0x00A31E50;
        kFlushBatches     = 0x00A32C60;
        kSelectShader     = 0x00A2DC60;
        kCreateRenderTgt  = 0x00A2B8B0;
        kLuaPostRender    = 0x0086CFA0;
        return;
    }
    if (timeDateStamp == kTimeDateStamp_1_9_7_19) {
        g_build = kBuild_1_9_7_19;

        kGManagerPtr   = 0x00C9A094;
        kGameObjPtr    = 0x00C994F8;
        kGMenuManager  = 0x00C9A8A4;
        kGameTick      = 0x00026508;
        kMgrFrameCount = 0x0004AE8C;

        kManagerUpdateWrp   = 0x009C27B0;
        kWrapperPushOperand = 0x00C83FF4;
        kLimiterFlagTest    = 0x009464AD;
        kLimiterVsyncJnz    = 0x009464BB;

        kConstHalfShared = 0x00BCE410;
        kConst065        = 0x00BCE468;
        kSnapScaleA      = 0x00C203E8;
        kSnapScaleB      = 0x00C20420;
        kCrtFloor        = 0x00B111A7;
        kRayPhaseAdvance = 0x009AC786;

        kGraphicsManager = 0x00C9E850;
        kGWindowFlags    = 0x00C9E854;
        kScreenWidth     = 0x00C9DFD4;
        kScreenHeight    = 0x00C9DFD8;
        kOrthoWidth      = 0x00C9DD7C;
        kOrthoHeight     = 0x00C9DFD0;
        kCurrentShader   = 0x00C5EF08;

        kPushRenderTarget = 0x0068A760;
        kPopRenderTarget  = 0x0068A7B0;
        kSetRenderTarget  = 0x00A31870;
        kClearTarget      = 0x00A317C0;
        kFlushBatches     = 0x00A325D0;
        kSelectShader     = 0x00A2D5D0;
        kCreateRenderTgt  = 0x00A2B220;
        kLuaPostRender    = 0x0086D040;
        return;
    }
    if (timeDateStamp != kTimeDateStamp_1_9_7_12) return;   // defaults already = 1.9.7.17
    g_build = kBuild_1_9_7_12;
    g_isRepentogon = true;

    kGManagerPtr   = 0x00BE4A1C;
    kGameObjPtr    = 0x00BE49F4;
    kGMenuManager  = 0x00BE5998;   // Manager::Update's menu branch: mov eax,[BE5998h]; cmp [eax+40h],11h
    kGameTick      = 0x00025A70;   // Game::_frameCount (Game.zhl)
    kMgrFrameCount = 0x0004A8B8;   // Manager::_framecount (Manager.zhl); the engine's own
                                   // parity gate reads test byte[mgr+0x4A8B8],1

    kConstHalfShared = 0x00B40178;
    kConst065        = 0x00B401CC;
    kSnapScaleA      = 0x00B88730;
    kSnapScaleB      = 0x00B883E8;
    kCrtFloor        = 0x00A882C2;
    kOrthoWidth      = 0x00BE6F2C;
    kOrthoHeight     = 0x00BE7298;
    kScreenWidth     = 0x00BE729C;
    kScreenHeight    = 0x00BE72A0;

    kGraphicsManager = 0x00BAE190;   // g_KAGE_Graphics_Manager
    kGWindowFlags    = 0x00BAE194;   // +4, as on 1.9.7.17
    kLuaPostRender   = 0x00849DD0;
    kRayPhaseAdvance = 0x0096DA9E;   // inside FXLayers::Render 0x96CE20

    // Overlay pipeline: not ported (see the block that defines these). Zeroed so the
    // overlay refuses to install on this build; dllmain also forces LuaOverlay off.
    kCurrentShader   = 0;
    kClearTarget     = 0;
    kFlushBatches    = 0;
    kSelectShader    = 0;
    kCreateRenderTgt = 0;
    kSetRenderTarget = 0x009E80F0;   // resolved but unused while overlay is off
    kPushRenderTarget= 0x0067EDD0;
    kPopRenderTarget = 0x0067EEB0;
}

}  // namespace isaac
