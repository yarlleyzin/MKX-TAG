// Interface com MK10.exe (Steam, build 5780873). Todos os enderecos sao RVA.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>

struct Vec3 { float x, y, z; };
struct FStr { char* data; int num, max; };              // num inclui o '\0'
struct TArr { FStr* data; int num, max; };
struct TraitDef { FStr package, name; unsigned activate, number; };
static_assert(sizeof(FStr) == 0x10 && sizeof(TraitDef) == 0x28, "layout do PDB");

struct FName { int index, number; };
struct CharItem {                                        // MK10CharacterContentInfo
    FName name; int page; unsigned bit, flags, pad; FName parent; char rest[8]; TArr traits;
    const TArr& at_traits() const { return traits; }
};
static_assert(sizeof(CharItem) == 0x38, "layout do PDB");

struct Obj {                                             // qualquer objeto nativo, por offset
    template <class T> T& at(size_t off) { return *reinterpret_cast<T*>(reinterpret_cast<char*>(this) + off); }
};

namespace off {
constexpr size_t ObjId = 0x08;
constexpr size_t GfgCamera = 0xE8, GfgPlayers = 0x1968, GfgState = 0x1988, GfgMode = 0x198C;
constexpr size_t GfgFlags = 0x08, GfgAllowTie = 0x120, GfgTimer = 0x1964, GfgBuckets = 0x19A8;
constexpr size_t BuSlot = 0x18, BuInUse = 0x1C;                     // CharacterBucket
constexpr size_t SmPlayerWins = 0x250, SmEnemyWins = 0x254;           // SubMissionInfo: partidas exigidas de cada lado
constexpr size_t VpOccluded = 0x38, VpSwapChain = 0x40;              // FD3D11Viewport
constexpr size_t PiGamepad = 0x50, GpLinked = 0x10, GpFlags = 0x18, GpButtons = 0x1C, GpSwitchMap = 0x78;
constexpr size_t GiOnline = 0xA8, GiRunFlags = 0xC8, OnlineActive = 0x38;
constexpr size_t PiNumber = 0x08, PiCharName = 0x128, PiTrait0 = 0x138, PiNumTraits = 0x200;
constexpr size_t ChOwner = 0xA20, ChState = 0xA2C, ChLife = 0xA38, ChIsBackup = 0x1034;
constexpr size_t ChPrevLife = 0xA34, ChMaxLife = 0xA3C, ChRestoreLife = 0xA40, ChRoundsLost = 0xA4C, ChShouldRestore = 0xFA4;
constexpr size_t ChTimeLayers = 0x18D8, GfgTicks = 0xD0;               // {ligada, tick final, fator} por camada; relogio que as encerra
constexpr size_t DrLevel = 0xD0, DrLevelOverride = 0xD4;             // AIDrone: nivel e nivel temporario (FLT_MAX = nenhum)
constexpr size_t PiComboHits = 0x2B4, PiComboDamage = 0x2B8;          // combo sofrido pela equipe
constexpr size_t MiPlayers = 0x38, MiEnemies = 0x48, MiSecretFight = 0x3C0;
constexpr size_t MiPlayerIndex = 0x78, MiEnemyIndex = 0x7C, ChAir = 0x790, ChFlags = 0xA28, ChReacting = 0xF0C;  // lidos por CanCharacterTagSwap
constexpr size_t ChCommands = 0x9458, AcNum = 0x258;                 // AttackCommands: ponteiros e quantidade
constexpr size_t ItObject = 0x10, ItSerial = 0x18, UfHealthScreen = 0x110;   // MKItem; UIFightHUD
constexpr size_t UsMovie = 0xD0, UsUiMovie = 0xD8, FmBuffered = 0x88;        // UIScreen; FGFxMovie
constexpr size_t MsStaticCount = 0x5C, MsStatics = 0x138;            // MKScript: variaveis fixas do script
constexpr size_t CmType = 0x08, CmFlags = 0x20, CmFunction = 0x50;   // GenericCommand
}
constexpr int      kModeVersus = 1, kStatePlay = 8, kStateSelect = 7, kFaceOpponentNow = 5;
constexpr int      kPriDefault = 0x16, kPidTest3 = 9, kBigStack = 3;   // MKPROC_PRIORITY, PID_*, MKProcStackSize
constexpr int      kLayerHitPause = 0; constexpr float kPaused = 1e-4f;   // kTDL_HitPause e o fator que HitPause usa
constexpr int      kUntilNextMove = 0xB;                              // LifespanControl: StartMove limpa os objetos do golpe anterior com este valor
constexpr uint32_t kRvaSwitchLogs = 0x33A6210, kSwitchLogSize = 0x1070, kSwitchLogs = 12;   // SWITCH_LOG por numero de GAMEPAD
constexpr unsigned kLayerGameMode = 1;                              // EMoveSetDisabledType: camada usada pelo Tag nativo
constexpr unsigned kStTransition = 0x420A;
constexpr unsigned kFightOn = 1u << 2, kTimerOff = 1u << 8;        // bits de GfgFlags lidos por CheckForWinner
constexpr unsigned kMatchPoint = 0x40000000;                        // ChFlags: perder este round perde a partida
constexpr size_t   kFrameP1 = 0x68, kFrameP2 = 0x60;                // lutadores guardados na pilha de RunSubMission
constexpr unsigned kRunFlagsBlocked = 1u | 1u << 9 | 1u << 10;   // demo e benchmark
constexpr unsigned kHashPlayerEntry = 0x99558402;                // saida: PlayerEntry -> BackupPlayerLoop
constexpr unsigned kHashReEnter     = 0x609B93FA;                // entrada: TransGenericReEnterFromSide

constexpr unsigned kMaxCommands = 75, kCmdAutoCheck = 0x20000, kCmdGround = 0;   // SPMOVE_GROUND: especial de chao, sem ser EX
constexpr int      kAttackSpecial = 6;                              // tipo de ataque usado por CheckSpecialCommand
constexpr unsigned kStAirborne = 0x4605, kStReacting = 0x400, kFlAirborne = 8;   // AmIAirborne

constexpr unsigned kSlotPlayer3 = 4, kSlotBackup = 6, kBucketSize = 0x30;   // SlotID
constexpr unsigned kLastPhysicalPad = 7, kPadIsDrone = 8, kPadPhysicalMap = 0x1000;   // GAMEPAD
constexpr unsigned kPadUp = 1, kPadDown = 2, kPadLeft = 4, kPadRight = 8, kPadAccept = 0x20, kPadCancel = 0x80;   // SWITCH_BITS
constexpr uint32_t kRvaCharBlocks = 0x3319FF0;                      // game_mem_block_counts.fixed_characterobj_count

constexpr uint32_t kRvaGFG = 0x30DBA00, kRvaGGameInfo = 0x3316848, kRvaGOnline = 0x30DB9F0, kRvaGMalloc = 0x3791158;
constexpr uint32_t kRvaCharList = 0x33196A8, kRvaNames = 0x3800518;       // TArray<MK10CharacterContentInfo>, FName::Names
constexpr uint32_t kTimeDateStamp = 0x5FA20E8D;
constexpr char     kExeSha256[] = "769de6179d1d564e1980cdca0de47c3472d335bbcca106937ec0a51d83601cd8";

extern uintptr_t gBase;
namespace nat {
#define NATIVE(id, rva, ret, args, pdb) \
    typedef ret (*id##_t) args; constexpr uint32_t id##_rva = rva; \
    inline id##_t id() { return reinterpret_cast<id##_t>(gBase + rva); }
#include "native.def"
}
inline Obj* Global(uint32_t rva) { return *reinterpret_cast<Obj**>(gBase + rva); }
