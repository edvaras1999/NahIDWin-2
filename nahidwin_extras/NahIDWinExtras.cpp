// NahIDWinExtras - Modulo opcional de backports para Skyrim LE 1.9.32.0 + SKSE 1.7.3 (x86 / MSVC /Gd).
//
// Modulos integrados e ligados:
//   1. MCOAttackSpeedFix  (hkbClipGenerator::Update via timestep scaling - sem compounding)
//   2. BlockCancel        (CancelAttackAIO + rastreio BlockCancelFix, EXCLUSIVO no Block/M2, nunca R)
//   3. StaggerEscape      (StaggerEscapeSKSE nativo: staggerStop/StaggerStop + grace window + dodge opcional)
//   4. ImpactProfile      (classificador CIF + tiers do DynamicImpactAndStagger, exportado via C API)

#define NAHIDWIN_EXTRAS_VERSION "0.2.3"
// Offsets Havok 32-bit verificados diretamente no TESV.exe 1.9.32.0:
//   hkbClipGenerator::animationName = 0x28 (hkClassMember TYPE_CSTRING)
//   hkbContext::m_character         = 0x00 (hkbClipGenerator::update @ 0x00BF2200)
//   BShkbAnimationGraph::character  = 0x68 (ctor 0x00BB1810 -> 0x00BDA7F0)
//   BShkbAnimationGraph::holder     = 0x11C (callers 0x004E893E / 0x006B1896)
#define NIW_EXT_VERIFIED_HKB_OFFSETS 1
#define NIW_OFF_CLIP_ANIMNAME   0x28
#define NIW_OFF_CTX_CHARACTER   0x00
#define NIW_OFF_GRAPH_FROM_CHAR 0x68
#define NIW_OFF_GRAPH_HOLDER    0x11C

#include "skse/PluginAPI.h"
#include "skse/skse_version.h"
#include "skse/GameReferences.h"
#include "skse/GameObjects.h"
#include "skse/GameInput.h"
#include "skse/GameEvents.h"
#include "skse/GameMenus.h"
#include "skse/GameRTTI.h"
#include "skse/NiTypes.h"

#include "ImpactProfileModule.h"
#include "BlockCancelModule.h"
#include "StaggerEscapeModule.h"

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>

// Definido aqui (como em NahIDWin.cpp) para nao precisar compilar GameReferences.cpp.
const _LookupREFRByHandle LookupREFRByHandle = (_LookupREFRByHandle)0x004A9180;

namespace
{
	PluginHandle g_pluginHandle = kPluginHandle_Invalid;
	FILE * g_log = NULL;
	HANDLE g_tickThread = NULL;
	volatile LONG g_running = 0;
	volatile LONG g_extFaults = 0;
	volatile LONG g_extLogLines = 0;
	volatile float g_cachedPlayerWsm = 1.0f;
	volatile LONG g_clipCalls = 0;
	volatile LONG g_clipMatches = 0;
	volatile LONG g_clipGraphOk = 0;
	volatile LONG g_clipScaled = 0;
	volatile LONG g_clipFaults = 0;
	volatile LONG g_clipSeenLog = 0;
	volatile LONG g_clipMatchLog = 0;
	volatile LONG g_clipFaultLog = 0;

	struct ExtrasConfig
	{
		bool  enabled;
		bool  diag;

		// MCOAttackSpeedFix
		bool  mcoSpeedFix;
		bool  avgDualWield;
		bool  useGraphVar;
		float minMult;
		float maxMult;

		// BlockCancel
		BlockCancel::Config blockCancel;

		// StaggerEscape
		StaggerEscape::Config staggerEscape;

		// ImpactProfile
		bool  impactEnabled;
		float basePoiseScale;
		float basePostureScale;
		float heavyArmorResistMult;
		float powerAttackBonusMult;
	};

	ExtrasConfig g_cfg;

	static PlayerCharacter * GetPlayerSafe()
	{
		__try
		{
			PlayerCharacter * p = *(PlayerCharacter **)0x01310588; // g_thePlayer (verificado em LE 1.9.32.0)
			if(p && p->formType == kFormType_Character) return p;
		}
		__except(EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_extFaults); }
		return NULL;
	}

	static const BSFixedString * GetPausedMenuNames(int * outCount)
	{
		static const char * names[] = {
			"Console", "Journal Menu", "InventoryMenu", "MagicMenu", "ContainerMenu",
			"BarterMenu", "GiftMenu", "MapMenu", "StatsMenu", "TweenMenu",
			"Book Menu", "Dialogue Menu", "Lockpicking Menu", "Sleep/Wait Menu",
			"Loading Menu", "MainMenu", "FavoritesMenu", "Crafting Menu",
			"Training Menu", "RaceSex Menu", "MessageBoxMenu", "Console Native UI Menu"
		};
		enum { kCount = (int)(sizeof(names) / sizeof(names[0])) };
		static BSFixedString cached[kCount];
		static bool init = false;
		if(!init)
		{
			for(int i = 0; i < kCount; i++) cached[i] = names[i];
			init = true;
		}
		if(outCount) *outCount = kCount;
		return cached;
	}

	static bool IsMenuPausedSafe()
	{
		__try
		{
			MenuManager * mm = MenuManager::GetSingleton();
			if(!mm) return false;
			int count = 0;
			const BSFixedString * cached = GetPausedMenuNames(&count);
			for(int i = 0; i < count; i++)
			{
				if(mm->IsMenuOpen((BSFixedString *)&cached[i])) return true;
			}
		}
		__except(EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_extFaults); }
		return false;
	}

	void ExtLog(const char * fmt, ...)
	{
		if(!g_log) return;
		va_list ap;
		va_start(ap, fmt);
		vfprintf(g_log, fmt, ap);
		fputc('\n', g_log);
		const LONG lc = InterlockedIncrement(&g_extLogLines);
		if(lc <= 32 || (lc & 63) == 0) fflush(g_log);
		va_end(ap);
	}

	void OpenExtLog()
	{
		char path[MAX_PATH] = { 0 };
		if(GetEnvironmentVariableA("USERPROFILE", path, MAX_PATH) > 0)
		{
			strncat(path, "\\Documents\\My Games\\Skyrim\\SKSE\\NahIDWinExtras.log", MAX_PATH - strlen(path) - 1);
			g_log = fopen(path, "w");
		}
		if(!g_log) g_log = fopen("NahIDWinExtras.log", "w");
		ExtLog("NahIDWinExtras %s (built %s %s)", NAHIDWIN_EXTRAS_VERSION, __DATE__, __TIME__);
	}

	static float IniFloat(const char * section, const char * key, float def, const char * ini)
	{
		char defBuf[32], buf[64] = { 0 };
		_snprintf(defBuf, sizeof(defBuf), "%.4f", def);
		GetPrivateProfileStringA(section, key, defBuf, buf, sizeof(buf), ini);
		return (float)atof(buf);
	}

	void LoadExtConfig()
	{
		const char * ini = "Data\\SKSE\\Plugins\\NahIDWinExtras.ini";
		g_cfg.enabled              = GetPrivateProfileIntA("General", "Enabled", 1, ini) != 0;
		g_cfg.diag                 = GetPrivateProfileIntA("General", "Diag", 1, ini) != 0;

		// MCOAttackSpeedFix
		g_cfg.mcoSpeedFix          = GetPrivateProfileIntA("MCOAttackSpeedFix", "Enabled", 1, ini) != 0;
		g_cfg.avgDualWield         = GetPrivateProfileIntA("MCOAttackSpeedFix", "AverageDualWield", 1, ini) != 0;
		g_cfg.useGraphVar          = GetPrivateProfileIntA("MCOAttackSpeedFix", "UseGraphVariable", 1, ini) != 0;
		g_cfg.minMult              = IniFloat("MCOAttackSpeedFix", "MinMult", 0.25f, ini);
		g_cfg.maxMult              = IniFloat("MCOAttackSpeedFix", "MaxMult", 3.00f, ini);
		if(g_cfg.minMult < 0.05f) g_cfg.minMult = 0.05f;
		if(g_cfg.maxMult < g_cfg.minMult) g_cfg.maxMult = g_cfg.minMult;

		// BlockCancel (somente M2/Block - nunca Ready Weapon / R)
		g_cfg.blockCancel.enabled          = GetPrivateProfileIntA("BlockCancel", "Enabled", 1, ini) != 0;
		g_cfg.blockCancel.restrictWindow   = GetPrivateProfileIntA("BlockCancel", "RestrictWindow", 0, ini) != 0;
		g_cfg.blockCancel.cancelWindow1HMs = GetPrivateProfileIntA("BlockCancel", "CancelWindow1HMs", 0, ini);
		g_cfg.blockCancel.cancelWindow2HMs = GetPrivateProfileIntA("BlockCancel", "CancelWindow2HMs", 0, ini);
		g_cfg.blockCancel.staminaCost1H    = IniFloat("BlockCancel", "StaminaCost1H", 0.0f, ini);
		g_cfg.blockCancel.staminaCost2H    = IniFloat("BlockCancel", "StaminaCost2H", 0.0f, ini);
		g_cfg.blockCancel.maxWaitMs        = GetPrivateProfileIntA("BlockCancel", "MaxWaitMs", 450, ini);

		// StaggerEscape
		g_cfg.staggerEscape.enabled        = GetPrivateProfileIntA("StaggerEscape", "Enabled", 1, ini) != 0;
		g_cfg.staggerEscape.keyCode        = GetPrivateProfileIntA("StaggerEscape", "KeyCode", 0x2D, ini);
		g_cfg.staggerEscape.mouseButton    = GetPrivateProfileIntA("StaggerEscape", "MouseButton", -1, ini);
		g_cfg.staggerEscape.staminaCost    = IniFloat("StaggerEscape", "StaminaCost", 25.0f, ini);
		g_cfg.staggerEscape.cooldownMs     = GetPrivateProfileIntA("StaggerEscape", "CooldownMs", 700, ini);
		g_cfg.staggerEscape.graceMs        = GetPrivateProfileIntA("StaggerEscape", "GraceMs", 700, ini);
		g_cfg.staggerEscape.dodgeMode      = GetPrivateProfileIntA("StaggerEscape", "DodgeMode", 0, ini);
		g_cfg.staggerEscape.requireStagger = GetPrivateProfileIntA("StaggerEscape", "RequireStagger", 1, ini) != 0;

		// ImpactProfile
		g_cfg.impactEnabled        = GetPrivateProfileIntA("ImpactProfile", "Enabled", 1, ini) != 0;
		g_cfg.basePoiseScale       = IniFloat("ImpactProfile", "BasePoiseScale", 1.00f, ini);
		g_cfg.basePostureScale     = IniFloat("ImpactProfile", "BasePostureScale", 1.00f, ini);
		g_cfg.heavyArmorResistMult = IniFloat("ImpactProfile", "HeavyArmorResistMult", 1.00f, ini);
		g_cfg.powerAttackBonusMult = IniFloat("ImpactProfile", "PowerAttackBonusMult", 1.35f, ini);

		ExtLog("config: enabled=%d diag=%d | mcoSpeedFix=%d [%.2f..%.2f] | blockCancel=%d (win=%d 1H=%d 2H=%d maxWait=%d) | staggerEscape=%d (key=0x%X mouse=%d cost=%.1f cd=%d grace=%d dodge=%d reqStag=%d) | impact=%d (poise=%.2f post=%.2f heavy=%.2f pwr=%.2f)",
			g_cfg.enabled ? 1 : 0, g_cfg.diag ? 1 : 0,
			g_cfg.mcoSpeedFix ? 1 : 0, g_cfg.minMult, g_cfg.maxMult,
			g_cfg.blockCancel.enabled ? 1 : 0, g_cfg.blockCancel.restrictWindow ? 1 : 0,
			g_cfg.blockCancel.cancelWindow1HMs, g_cfg.blockCancel.cancelWindow2HMs, g_cfg.blockCancel.maxWaitMs,
			g_cfg.staggerEscape.enabled ? 1 : 0, (unsigned)g_cfg.staggerEscape.keyCode,
			g_cfg.staggerEscape.mouseButton, g_cfg.staggerEscape.staminaCost,
			g_cfg.staggerEscape.cooldownMs, g_cfg.staggerEscape.graceMs,
			g_cfg.staggerEscape.dodgeMode, g_cfg.staggerEscape.requireStagger ? 1 : 0,
			g_cfg.impactEnabled ? 1 : 0, g_cfg.basePoiseScale, g_cfg.basePostureScale,
			g_cfg.heavyArmorResistMult, g_cfg.powerAttackBonusMult);
	}

	// -----------------------------------------------------------------------
	// InputEvent Sink: liga BlockCancel (somente Block/M2) + StaggerEscape
	// -----------------------------------------------------------------------
	class ExtrasInputSink : public BSTEventSink<InputEvent>
	{
	public:
		virtual EventResult ReceiveEvent(InputEvent ** evn, InputEventDispatcher * dispatcher)
		{
			(void)dispatcher;
			if(!g_cfg.enabled || !evn || !*evn) return kEvent_Continue;
			if(IsMenuPausedSafe()) return kEvent_Continue;

			__try
			{
				PlayerCharacter * player = GetPlayerSafe();
				if(!player) return kEvent_Continue;

				InputStringHolder * strings = InputStringHolder::GetSingleton();
				const DWORD now = GetTickCount();

				for(InputEvent * ev = *evn; ev; ev = ev->next)
				{
					if(ev->eventType != InputEvent::kEventType_Button) continue;
					ButtonEvent * be = (ButtonEvent *)ev;

					float value = 0.0f;
					memcpy(&value, &be->flags, sizeof(value));
					const bool down = (value != 0.0f) && (be->timer == 0.0f);
					const bool up   = (value == 0.0f) && (be->timer != 0.0f);
					if(!down && !up) continue;

					// 1. StaggerEscape hotkey
					if(down && g_cfg.staggerEscape.enabled &&
					   StaggerEscape::MatchesHotkey(ev->deviceType, be->keyMask, g_cfg.staggerEscape))
					{
						if(StaggerEscape::TryEscape((Actor *)player, g_cfg.staggerEscape, now, false))
						{
							if(g_cfg.diag)
								ExtLog("STAGGER-ESCAPE: fired (count=%ld grace=%dms dodge=%d)",
									StaggerEscape::g_state.escapeCount, g_cfg.staggerEscape.graceMs, g_cfg.staggerEscape.dodgeMode);
						}
					}

					// 2. BlockCancel: EXCLUSIVO ao evento de Block / M2 (nunca Ready Weapon / R)
					if(g_cfg.blockCancel.enabled)
					{
						const BSFixedString * control = ev->GetControlID();
						const char * id = control ? control->data : NULL;
						const bool isBlockStart  = control && strings && (*control == strings->blockStart);
						const bool isBlockStop   = control && strings && (*control == strings->blockStop);
						const bool isLeftAttack  = control && strings && (*control == strings->leftAttack);
						const bool isLegacyBlock = id && (strcmp(id, "Left Attack/Block") == 0);

						if(isBlockStart || isLeftAttack || isLegacyBlock)
						{
							if(down)
							{
								if(BlockCancel::OnBlockButtonDown((Actor *)player, g_cfg.blockCancel, now) && g_cfg.diag)
									ExtLog("BLOCK-CANCEL: attackStop sent, waiting IsAttacking==false (count=%ld)",
										BlockCancel::g_state.cancelCount);
							}
							else if(up && (isLeftAttack || isLegacyBlock))
							{
								BlockCancel::OnBlockButtonUp((Actor *)player);
							}
						}
						else if(isBlockStop && (down || up))
						{
							BlockCancel::OnBlockButtonUp((Actor *)player);
						}
					}
				}
			}
			__except(EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_extFaults); }

			return kEvent_Continue;
		}
	};

	ExtrasInputSink g_inputSink;
	bool g_inputRegistered = false;

	// -----------------------------------------------------------------------
	static float ClampWsm(float v);

	// Thread leve de tick (8 ms): bombeia BlockCancel deferido + grace de StaggerEscape
	// -----------------------------------------------------------------------
	DWORD WINAPI ExtrasTickThread(LPVOID)
	{
		while(InterlockedCompareExchange(&g_running, 1, 1) == 1)
		{
			__try
			{
				if(g_cfg.enabled && !IsMenuPausedSafe())
				{
					PlayerCharacter * player = GetPlayerSafe();
					if(player)
					{
						const DWORD now = GetTickCount();
						if(g_cfg.mcoSpeedFix)
						{
							float rWsm = player->actorValueOwner.GetCurrent(85);
							if(!(rWsm > 0.0f)) rWsm = 1.0f;
							float wsm = rWsm;
							if(g_cfg.avgDualWield)
							{
								float lWsm = player->actorValueOwner.GetCurrent(132);
								if(lWsm > 0.0f) wsm = (rWsm + lWsm) * 0.5f;
							}
							g_cachedPlayerWsm = ClampWsm(wsm);
						}
						BlockCancel::Tick((Actor *)player, g_cfg.blockCancel, now);
						StaggerEscape::Tick((Actor *)player, g_cfg.staggerEscape, now);
					}
				}
			}
			__except(EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_extFaults); }

			Sleep(8);
		}
		return 0;
	}

	void StartTickThread()
	{
		if(InterlockedCompareExchange(&g_running, 1, 0) != 0) return;
		g_tickThread = CreateThread(NULL, 0, ExtrasTickThread, NULL, 0, NULL);
		if(!g_tickThread) InterlockedExchange(&g_running, 0);
	}

	void RegisterInputSinkDeferred()
	{
		if(g_inputRegistered) return;
		if(g_inputEventDispatcher && *g_inputEventDispatcher)
		{
			(*g_inputEventDispatcher)->AddEventSink(&g_inputSink);
			g_inputRegistered = true;
			ExtLog("InputSink registered (BlockCancel + StaggerEscape active)");
		}
		else
		{
			ExtLog("InputSink: g_inputEventDispatcher not ready yet (will retry via message)");
		}
	}

	// -----------------------------------------------------------------------
	// Resolvedor RTTI em tempo de execucao (zero enderecos fabricados)
	// -----------------------------------------------------------------------
	struct MsvcCol
	{
		uint32_t signature;
		uint32_t offset;
		uint32_t cdOffset;
		uint32_t pTypeDescriptor;
		uint32_t pClassHierarchy;
	};

	static void ** FindVtableByRtti(const char * rttiName)
	{
		HMODULE exe = GetModuleHandleA(NULL);
		if(!exe || !rttiName) return NULL;
		const uint8_t * base = (const uint8_t *)exe;
		const IMAGE_DOS_HEADER * dos = (const IMAGE_DOS_HEADER *)base;
		if(dos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
		const IMAGE_NT_HEADERS * nt = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
		if(nt->Signature != IMAGE_NT_SIGNATURE) return NULL;

		const uint32_t imgSize = nt->OptionalHeader.SizeOfImage;
		const size_t nameLen = strlen(rttiName) + 1;

		uint32_t tdVa = 0;
		for(uint32_t i = 8; i + nameLen < imgSize; i++)
		{
			if(memcmp(base + i, rttiName, nameLen) == 0)
			{
				tdVa = (uint32_t)(base + i - 8);
				break;
			}
		}
		if(!tdVa) return NULL;

		uint32_t colVa = 0;
		for(uint32_t i = 0; i + sizeof(MsvcCol) < imgSize; i += 4)
		{
			const MsvcCol * col = (const MsvcCol *)(base + i);
			if(col->signature == 0 && col->offset == 0 && col->cdOffset == 0 && col->pTypeDescriptor == tdVa)
			{
				colVa = (uint32_t)(base + i);
				break;
			}
		}
		if(!colVa) return NULL;

		for(uint32_t i = 0; i + 8 < imgSize; i += 4)
		{
			if(*(const uint32_t *)(base + i) == colVa)
				return (void **)(base + i + 4);
		}
		return NULL;
	}

	static bool IsTargetAttackClip(const char * clipPath)
	{
		if(!clipPath || !clipPath[0]) return false;
		const char * p1 = strrchr(clipPath, '\\');
		const char * p2 = strrchr(clipPath, '/');
		const char * file = clipPath;
		if(p1 && p2) file = (p1 > p2) ? (p1 + 1) : (p2 + 1);
		else if(p1) file = p1 + 1;
		else if(p2) file = p2 + 1;
		return (_strnicmp(file, "MCO_", 4) == 0 || _strnicmp(file, "BFCO_", 5) == 0);
	}

	static float ClampWsm(float v)
	{
		if(!(v > 0.0f)) return 1.0f;
		if(v < g_cfg.minMult) return g_cfg.minMult;
		if(v > g_cfg.maxMult) return g_cfg.maxMult;
		return v;
	}

	typedef void (__thiscall * HkbClipUpdateFn)(void * self, const void * ctx, float timestep);
	static HkbClipUpdateFn g_origClipUpdate = NULL;

#if defined(NIW_EXT_VERIFIED_HKB_OFFSETS)
	static void __fastcall HookHkbClipUpdate(void * self, void *, const void * ctx, float timestep)
	{
		float scaledDt = timestep;
		const LONG callNum = InterlockedIncrement(&g_clipCalls);
		uintptr_t dbgRawPtr = 0;
		__try
		{
			if(g_cfg.enabled && g_cfg.mcoSpeedFix && self && ctx)
			{
				if(timestep > 0.0f && timestep < 1.0f)
				{
					dbgRawPtr = *(const uintptr_t *)((const uint8_t *)self + NIW_OFF_CLIP_ANIMNAME);
					const char * raw = (const char *)(dbgRawPtr & ~(uintptr_t)1); // hkStringPtr flag bit
					const bool isTarget = (raw && IsTargetAttackClip(raw));
					if(g_cfg.diag && raw && InterlockedIncrement(&g_clipSeenLog) <= 8)
					{
						ExtLog("MCO-CLIP-SEEN: call=%ld rawPtr=%08X flag=%d dt=%.4f target=%d name='%.80s'",
							callNum, (unsigned)dbgRawPtr, (int)(dbgRawPtr & 1), timestep, isTarget ? 1 : 0, raw);
						if(g_log) fflush(g_log);
					}
					if(isTarget)
					{
						InterlockedIncrement(&g_clipMatches);
						const uint8_t * hkbChar = *(const uint8_t **)((const uint8_t *)ctx + NIW_OFF_CTX_CHARACTER);
						uintptr_t gVtbl = 0;
						Actor * actor = NULL;
						PlayerCharacter * pl = *(PlayerCharacter **)0x01310588;
						bool graphOk = false;
						bool scaled = false;
						if(hkbChar)
						{
							const uint8_t * graph = hkbChar - NIW_OFF_GRAPH_FROM_CHAR;
							gVtbl = *(const uintptr_t *)graph;
							if(gVtbl == 0x011250F0)
							{
								graphOk = true;
								InterlockedIncrement(&g_clipGraphOk);
								actor = *(Actor **)(graph + NIW_OFF_GRAPH_HOLDER);
								if(actor && pl && actor == (Actor *)pl)
								{
									scaledDt = timestep * g_cachedPlayerWsm;
									scaled = true;
									InterlockedIncrement(&g_clipScaled);
								}
							}
						}
						if(g_cfg.diag && InterlockedIncrement(&g_clipMatchLog) <= 8)
						{
							ExtLog("MCO-CLIP-MATCH: hkbChar=%p gVtbl=%08X graphOk=%d actor=%p pl=%p scaled=%d wsm=%.3f dt=%.4f->%.4f name='%.64s'",
								(void *)hkbChar, (unsigned)gVtbl, graphOk ? 1 : 0, (void *)actor, (void *)pl,
								scaled ? 1 : 0, g_cachedPlayerWsm, timestep, scaledDt, raw);
							if(g_log) fflush(g_log);
						}
					}
				}
			}
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
			InterlockedIncrement(&g_extFaults);
			InterlockedIncrement(&g_clipFaults);
			scaledDt = timestep;
			if(g_cfg.diag && InterlockedIncrement(&g_clipFaultLog) <= 5)
			{
				ExtLog("MCO-CLIP-FAULT: call=%ld rawPtr=%08X dt=%.4f faults=%ld",
					callNum, (unsigned)dbgRawPtr, timestep, g_clipFaults);
				if(g_log) fflush(g_log);
			}
		}
		if(g_cfg.diag && (callNum == 200 || callNum == 1000 || (callNum % 5000) == 0))
		{
			ExtLog("MCO-CLIP-STATS: calls=%ld matches=%ld graphOk=%ld scaled=%ld clipFaults=%ld extFaults=%ld wsm=%.3f",
				callNum, g_clipMatches, g_clipGraphOk, g_clipScaled, g_clipFaults, g_extFaults, g_cachedPlayerWsm);
			if(g_log) fflush(g_log);
		}
		g_origClipUpdate(self, ctx, scaledDt);
	}
#endif

	// -----------------------------------------------------------------------
	// MotionUpdateHook (VERIFICADO no TESV.exe 1.9.32.0 real do utilizador)
	// MovementTweenerAgentAnimationDriven (vtable_subC 0x10D428C, slot 3 @ 0x0076F580)
	//   call site: 0x0076F63A  (bytes: E8 71 A5 ED FF)
	//   target:    0x00649BB0  ProcessMotionData (__cdecl, add esp, 0x14)
	//     bool (__cdecl *)(TESObjectREFR*, float, NiPoint3* outTranslation, NiPoint3* outRotation, bool* outResult)
	// Zero-a outTranslation->x/y quando BlockCancel esta activo (estilo Block Cancel Fix).
	// -----------------------------------------------------------------------
	typedef bool (__cdecl * ProcessMotionDataFn)(TESObjectREFR * ref, float deltaTime, NiPoint3 * outTranslation, NiPoint3 * outRotation, bool * outResult);
	static ProcessMotionDataFn g_origProcessMotionData = NULL;
	static bool g_motionHookInstalled = false;

	static bool __cdecl HookProcessMotionData(TESObjectREFR * ref, float deltaTime, NiPoint3 * outTranslation, NiPoint3 * outRotation, bool * outResult)
	{
		bool ok = g_origProcessMotionData(ref, deltaTime, outTranslation, outRotation, outResult);
		__try
		{
			if(ok && g_cfg.enabled && g_cfg.blockCancel.enabled && outTranslation && ref)
			{
				PlayerCharacter * pl = GetPlayerSafe();
				if(pl && ref == (TESObjectREFR *)pl && BlockCancel::g_state.isBlockCanceling)
				{
					outTranslation->x = 0.0f;
					outTranslation->y = 0.0f;
				}
			}
		}
		__except(EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_extFaults); }
		return ok;
	}

	void InstallMotionUpdateHook()
	{
		if(!g_cfg.blockCancel.enabled)
		{
			ExtLog("MotionUpdateHook: BlockCancel disabled in INI - skipped");
			return;
		}
		const uintptr_t callSite = 0x0076F63A;
		const uint8_t expected[5] = { 0xE8, 0x71, 0xA5, 0xED, 0xFF };
		uint8_t * code = (uint8_t *)callSite;
		__try
		{
			if(memcmp(code, expected, 5) != 0)
			{
				ExtLog("MotionUpdateHook: signature mismatch at 0x%08X (%02X %02X %02X %02X %02X) - NOT installed",
					(unsigned)callSite, code[0], code[1], code[2], code[3], code[4]);
				return;
			}
			DWORD oldProt = 0, dummy = 0;
			if(!VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &oldProt))
			{
				ExtLog("MotionUpdateHook: VirtualProtect failed - NOT installed");
				return;
			}
			g_origProcessMotionData = (ProcessMotionDataFn)0x00649BB0;
			int32_t newRel = (int32_t)((uintptr_t)&HookProcessMotionData - (callSite + 5));
			code[0] = 0xE8;
			memcpy(code + 1, &newRel, 4);
			VirtualProtect(code, 5, oldProt, &dummy);
			FlushInstructionCache(GetCurrentProcess(), code, 5);
			g_motionHookInstalled = true;
			ExtLog("MotionUpdateHook: installed at 0x0076F63A -> 0x00649BB0 (BlockCancelFix root-motion lock active)");
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
			ExtLog("MotionUpdateHook: exception during install - skipped");
		}
	}

	void InstallRttiDiscoveryAndMcoFix()
	{
		void ** clipVtbl  = FindVtableByRtti(".?AVhkbClipGenerator@@");
		void ** graphVtbl = FindVtableByRtti(".?AVBShkbAnimationGraph@@");
		void ** moveVtbl  = FindVtableByRtti(".?AVMovementTweenerAgentAnimationDriven@@");
		ExtLog("RTTI scan: hkbClipGenerator=%p (slot5=%p) | BShkbAnimationGraph=%p | MovementTweenerAgentAnimationDriven=%p",
			(void *)clipVtbl, clipVtbl ? clipVtbl[5] : NULL, (void *)graphVtbl, (void *)moveVtbl);

		if(!g_cfg.mcoSpeedFix)
		{
			ExtLog("MCOAttackSpeedFix: disabled in INI");
			return;
		}
#if defined(NIW_EXT_VERIFIED_HKB_OFFSETS)
		if(!clipVtbl || !clipVtbl[5])
		{
			ExtLog("MCOAttackSpeedFix: vtable not found - NOT installed");
			return;
		}
		if((uintptr_t)clipVtbl[5] != 0x00BF2200)
		{
			ExtLog("MCOAttackSpeedFix: slot5 mismatch (got %p, expected 00BF2200) - NOT installed", clipVtbl[5]);
			return;
		}
		DWORD oldProt = 0, dummy = 0;
		void ** slot = &clipVtbl[5];
		if(VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &oldProt))
		{
			g_origClipUpdate = (HkbClipUpdateFn)(*slot);
			*slot = (void *)&HookHkbClipUpdate;
			VirtualProtect(slot, sizeof(void *), oldProt, &dummy);
			ExtLog("MCOAttackSpeedFix: installed on slot 5 (orig=%p, timestep scaling mode)", (void *)g_origClipUpdate);
		}
#else
		ExtLog("MCOAttackSpeedFix: DISCOVERY mode (NIW_EXT_VERIFIED_HKB_OFFSETS not defined; no hook written)");
#endif
	}

	static void OnSkseMessage(SKSEMessagingInterface::Message * msg)
	{
		if(!msg) return;
		if(msg->type == SKSEMessagingInterface::kMessage_InputLoaded ||
		   msg->type == SKSEMessagingInterface::kMessage_DataLoaded)
		{
			RegisterInputSinkDeferred();
		}
		else if(msg->type == SKSEMessagingInterface::kMessage_PostLoadGame ||
		        msg->type == SKSEMessagingInterface::kMessage_NewGame)
		{
			RegisterInputSinkDeferred();
			BlockCancel::Reset();
			StaggerEscape::Reset();
			if(g_cfg.diag) ExtLog("State reset on load/new game");
		}
	}
}

extern "C"
{
	__declspec(dllexport) const char * NIW_Extras_GetVersion()
	{
		return NAHIDWIN_EXTRAS_VERSION;
	}

	__declspec(dllexport) int NIW_Extras_IsBlockCanceling()
	{
		return (g_cfg.enabled && g_cfg.blockCancel.enabled && BlockCancel::g_state.isBlockCanceling) ? 1 : 0;
	}

	__declspec(dllexport) void NIW_Extras_NotifyAnimTag(const char * tag)
	{
		if(!g_cfg.enabled || !tag) return;
		PlayerCharacter * p = GetPlayerSafe();
		if(p) BlockCancel::OnAnimTag(tag, (Actor *)p);
	}

	__declspec(dllexport) void NIW_Extras_ResetState()
	{
		BlockCancel::Reset();
		StaggerEscape::Reset();
	}

	__declspec(dllexport) int NIW_Extras_EvalImpact(
		int weaponClass,
		int armorClass,
		int attackKind,
		float * outPoiseMult,
		float * outPostureMult,
		float * outStaggerMag,
		float * outDamageMult)
	{
		if(!g_cfg.enabled || !g_cfg.impactEnabled) return 0;
		ImpactProfile::ImpactResult r = ImpactProfile::Evaluate(
			weaponClass, armorClass, attackKind,
			g_cfg.basePoiseScale, g_cfg.basePostureScale,
			g_cfg.heavyArmorResistMult, g_cfg.powerAttackBonusMult);
		if(outPoiseMult)   *outPoiseMult   = r.poiseDmgMult;
		if(outPostureMult) *outPostureMult = r.postureDmgMult;
		if(outStaggerMag)  *outStaggerMag  = r.staggerMag;
		if(outDamageMult)  *outDamageMult  = r.damageMult;
		return 1;
	}

	bool SKSEPlugin_Query(const SKSEInterface * skse, PluginInfo * info)
	{
		OpenExtLog();
		if(!info || !skse) return false;
		info->infoVersion = PluginInfo::kInfoVersion;
		info->name        = "NahIDWinExtras";
		info->version     = 2;

		g_pluginHandle = skse->GetPluginHandle();
		if(skse->isEditor) return false;
		if(skse->runtimeVersion != RUNTIME_VERSION_1_9_32_0)
		{
			ExtLog("unsupported runtime version %08X (expected 1.9.32.0)", skse->runtimeVersion);
			return false;
		}
		return true;
	}

	bool SKSEPlugin_Load(const SKSEInterface * skse)
	{
		LoadExtConfig();
		if(!g_cfg.enabled)
		{
			ExtLog("NahIDWinExtras disabled via INI");
			return true;
		}

		// Registar mensagens SKSE para apanhar InputLoaded/DataLoaded/PostLoadGame
		SKSEMessagingInterface * msg = (SKSEMessagingInterface *)skse->QueryInterface(kInterface_Messaging);
		if(msg)
			msg->RegisterListener(g_pluginHandle, "SKSE", OnSkseMessage);

		RegisterInputSinkDeferred();
		StartTickThread();
		InstallMotionUpdateHook();
		InstallRttiDiscoveryAndMcoFix();

		ExtLog("NahIDWinExtras %s loaded cleanly (BlockCancel=M2, MotionHook=%d, StaggerEscape=0x%X, ImpactProfile=CIF/DIS, MCOFix=discovery)",
			NAHIDWIN_EXTRAS_VERSION, g_motionHookInstalled ? 1 : 0, (unsigned)g_cfg.staggerEscape.keyCode);
		return true;
	}
}
