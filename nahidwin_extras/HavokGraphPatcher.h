#pragma once
// HavokGraphPatcher.h - Patcher nativo de grafos Havok 2010.2 em RAM (Skyrim LE 1.9.32.0, x86).
//
// ZERO vtable hooks em hkbClipGenerator (0x01144C70 nunca e tocado!).
// Todos os offsets e vtables abaixo foram verificados diretamente no TESV.exe 1.9.32.0:
//   Vtables (RTTI):
//     BShkbAnimationGraph             = 0x011250F0  (holder = +0x11C, hkbCharacter = +0x68)
//     hkbClipGenerator                = 0x01144C5C  (animationName = +0x28, playbackSpeed = +0x3C)
//     hkbStateMachine                 = 0x011449AC  (states = +0x5C, wildcardTransitions = +0x68)
//     hkbBehaviorGraph                = 0x0112592C  (rootGenerator = +0x4C, data = +0x50, rootGeneratorClone = +0x54)
//     hkbBehaviorReferenceGenerator   = 0x01140234  (behaviorName = +0x28, behavior = +0x2C)
//     hkbBlenderGenerator             = 0x011402BC  (children = +0x40 -> hkbBlenderGeneratorChild::generator = +0x20)
//     hkbManualSelectorGenerator      = 0x01140364  (generators = +0x28)
//     hkbModifierGenerator            = 0x011403DC  (generator = +0x2C)
//   Sub-estruturas:
//     hkbCharacter::behaviorGraph     = +0x30
//     hkbBehaviorGraphData::stringData= +0x20
//     hkbBehaviorGraphStringData::eventNames = +0x08 (hkArray<hkStringPtr>)
//     hkbStateMachine::StateInfo: transitions = +0x30, generator = +0x34, name = +0x38, stateId = +0x3C
//     hkbStateMachine::TransitionInfoArray: transitions = +0x08 (hkArray<TransitionInfo>, stride = 0x3C)
//     hkbStateMachine::TransitionInfo:
//       triggerInterval.enterEventId  = +0x00
//       triggerInterval.exitEventId   = +0x04
//       initiateInterval.enterEventId = +0x10
//       initiateInterval.exitEventId  = +0x14
//       eventId                       = +0x28
//       toStateId                     = +0x2C
//       fromNestedStateId             = +0x30
//       toNestedStateId               = +0x34
//       priority                      = +0x38
//       flags                         = +0x3A
//         FLAG_USE_TRIGGER_INTERVAL          = 0x0001
//         FLAG_USE_INITIATE_INTERVAL         = 0x0002
//         FLAG_FROM_NESTED_STATE_ID_IS_VALID = 0x1000
//   Player -> BSAnimationGraphManager:
//     player + 0x88 = processManager (verificado via PlayerCharacter+0x20 slot[2] @ 0x006A7E10)
//     procMgr + 0x04 = middleProcess (verificado em 0x00721F30)
//     midProc + 0xFC = BSAnimationGraphManager* (verificado em 0x00721F30)

#include "skse/GameReferences.h"
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace HavokPatcher
{
	typedef void (*LogFn)(const char * fmt, ...);

	// Vtables verificadas
	enum
	{
		kVtbl_BShkbAnimationGraph           = 0x011250F0,
		kVtbl_hkbClipGenerator              = 0x01144C5C,
		kVtbl_hkbStateMachine               = 0x011449AC,
		kVtbl_hkbBehaviorGraph              = 0x0112592C,
		kVtbl_hkbBehaviorReferenceGenerator = 0x01140234,
		kVtbl_hkbBlenderGenerator           = 0x011402BC,
		kVtbl_hkbManualSelectorGenerator    = 0x01140364,
		kVtbl_hkbModifierGenerator          = 0x011403DC,
	};

	// Offsets verificados
	enum
	{
		kOff_Graph_HkbChar         = 0x68,
		kOff_Graph_Holder          = 0x11C,
		kOff_Char_BehaviorGraph    = 0x30,
		kOff_BG_RootGen            = 0x4C,
		kOff_BG_Data               = 0x50,
		kOff_BG_RootGenClone       = 0x54,
		kOff_BGData_StringData     = 0x20,
		kOff_StringData_EventNames = 0x08,

		kOff_Clip_AnimName         = 0x28,
		kOff_Clip_PlaybackSpeed    = 0x3C,

		kOff_SM_States             = 0x5C,
		kOff_SM_WildcardTrans      = 0x68,
		kOff_StateInfo_Trans       = 0x30,
		kOff_StateInfo_Gen         = 0x34,
		kOff_StateInfo_Name        = 0x38,
		kOff_StateInfo_StateId     = 0x3C,

		kOff_TransArr_Items        = 0x08,
		kSize_TransInfo            = 0x3C,
		kOff_TI_TrigEnter          = 0x00,
		kOff_TI_TrigExit           = 0x04,
		kOff_TI_InitEnter          = 0x10,
		kOff_TI_InitExit           = 0x14,
		kOff_TI_EventId            = 0x28,
		kOff_TI_ToStateId          = 0x2C,
		kOff_TI_FromNested         = 0x30,
		kOff_TI_ToNested           = 0x34,
		kOff_TI_Priority           = 0x38,
		kOff_TI_Flags              = 0x3A,

		kFlag_UseTriggerInterval   = 0x0001,
		kFlag_UseInitiateInterval  = 0x0002,
		kFlag_FromNestedIsValid    = 0x1000,

		kOff_BehRef_Name           = 0x28,
		kOff_BehRef_Behavior       = 0x2C,
		kOff_Blender_Children      = 0x40,
		kOff_BlenderChild_Gen      = 0x20,
		kOff_ManualSel_Generators  = 0x28,
		kOff_ModGen_Generator      = 0x2C,
	};

	struct HkArrayHeader
	{
		void *   data;
		int32_t  size;
		uint32_t capacityAndFlags;
	};

	struct CachedClip
	{
		uint8_t * ptr;
		float     origSpeed;
	};

	struct State
	{
		void *     lastGraph;
		void *     lastBehavior;
		float      lastAppliedWsm;
		int        patchedTransitions;
		int        cachedClipCount;
		int        visitedNodes;
		int        faults;
		CachedClip clips[512];
		void *     visited[4096];
	};

	inline State g_state = {};

	inline bool IsPlausiblePtr(const void * p)
	{
		const uintptr_t v = (uintptr_t)p;
		return v >= 0x00010000 && v < 0xFFFE0000 && (v & 3) == 0;
	}

	inline const char * UnmaskHkStringPtr(uintptr_t raw)
	{
		const uintptr_t p = raw & ~(uintptr_t)1;
		if(p < 0x00010000 || p >= 0xFFFE0000) return NULL;
		return (const char *)p;
	}

	inline bool IsTargetMcoClip(const char * clipPath)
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

	inline bool AlreadyVisited(void * node)
	{
		for(int i = 0; i < g_state.visitedNodes; i++)
			if(g_state.visited[i] == node) return true;
		if(g_state.visitedNodes >= (int)(sizeof(g_state.visited) / sizeof(g_state.visited[0])))
			return true;
		g_state.visited[g_state.visitedNodes++] = node;
		return false;
	}

	inline void CacheClip(uint8_t * clip, const char * animName, LogFn logFn, bool diag)
	{
		for(int i = 0; i < g_state.cachedClipCount; i++)
			if(g_state.clips[i].ptr == clip) return;
		if(g_state.cachedClipCount >= (int)(sizeof(g_state.clips) / sizeof(g_state.clips[0]))) return;
		float spd = *(const float *)(clip + kOff_Clip_PlaybackSpeed);
		if(!(spd > 0.01f && spd < 20.0f)) spd = 1.0f;
		g_state.clips[g_state.cachedClipCount].ptr = clip;
		g_state.clips[g_state.cachedClipCount].origSpeed = spd;
		g_state.cachedClipCount++;
		if(diag && logFn && g_state.cachedClipCount <= 8)
		{
			logFn("HAVOK-CLIP: cached[%d] ptr=%p origSpeed=%.3f name='%.64s'",
				g_state.cachedClipCount - 1, (void *)clip, spd, animName ? animName : "");
		}
	}

	inline const char * LookupEventName(const HkArrayHeader * evArr, int32_t eventId)
	{
		if(!evArr || !evArr->data || eventId < 0 || eventId >= evArr->size) return NULL;
		const uintptr_t * ptrs = (const uintptr_t *)evArr->data;
		return UnmaskHkStringPtr(ptrs[eventId]);
	}

	inline int32_t FindEventId(const HkArrayHeader * evArr, const char * target)
	{
		if(!evArr || !evArr->data || evArr->size <= 0 || evArr->size > 16384) return -1;
		const uintptr_t * ptrs = (const uintptr_t *)evArr->data;
		for(int32_t i = 0; i < evArr->size; i++)
		{
			const char * s = UnmaskHkStringPtr(ptrs[i]);
			if(s && _stricmp(s, target) == 0) return i;
		}
		return -1;
	}

	inline void PatchTransitionArray(
		uint8_t * transArrObj,
		const HkArrayHeader * evArr,
		int32_t blockStartId,
		const char * stateName,
		bool doBlockCancel,
		LogFn logFn,
		bool diag)
	{
		if(!doBlockCancel || blockStartId < 0 || !IsPlausiblePtr(transArrObj)) return;
		const HkArrayHeader * arr = (const HkArrayHeader *)(transArrObj + kOff_TransArr_Items);
		if(!IsPlausiblePtr(arr->data) || arr->size <= 0 || arr->size > 512) return;

		uint8_t * base = (uint8_t *)arr->data;
		for(int32_t i = 0; i < arr->size; i++)
		{
			uint8_t * ti = base + i * kSize_TransInfo;
			const int32_t evId = *(const int32_t *)(ti + kOff_TI_EventId);
			if(evId != blockStartId) continue;

			const int32_t trigEnter  = *(const int32_t *)(ti + kOff_TI_TrigEnter);
			const int32_t trigExit   = *(const int32_t *)(ti + kOff_TI_TrigExit);
			const int32_t toStateId  = *(const int32_t *)(ti + kOff_TI_ToStateId);
			const int32_t fromNested = *(const int32_t *)(ti + kOff_TI_FromNested);
			const uint16_t flags     = *(const uint16_t *)(ti + kOff_TI_Flags);

			// Apenas transicoes com FLAG_USE_TRIGGER_INTERVAL e enterEventId valido
			if((flags & kFlag_UseTriggerInterval) && trigEnter >= 0)
			{
				const char * enterName = LookupEventName(evArr, trigEnter);
				const char * exitName  = LookupEventName(evArr, trigExit);
				// Replica Cancel Attack for MCO (#4802.txt) dinamicamente:
				// Remove o gate de triggerInterval para permitir blockStart em qualquer frame do ataque (MCO e vanilla).
				const uint16_t newFlags = (uint16_t)(flags & ~kFlag_UseTriggerInterval);
				*(int32_t *)(ti + kOff_TI_TrigEnter) = -1;
				*(int32_t *)(ti + kOff_TI_TrigExit)  = -1;
				*(uint16_t *)(ti + kOff_TI_Flags)    = newFlags;
				g_state.patchedTransitions++;

				if(logFn && (diag || g_state.patchedTransitions <= 8))
				{
					logFn("HAVOK-BLOCKCANCEL: patched ti=%p state='%.40s' ev=%d(blockStart) to=%d fromNested=%d oldTrig=[%d:'%s'..%d:'%s'] flags=0x%04X->0x%04X",
						(void *)ti, stateName ? stateName : "", evId, toStateId, fromNested,
						trigEnter, enterName ? enterName : "?", trigExit, exitName ? exitName : "?",
						(unsigned)flags, (unsigned)newFlags);
				}
			}
		}
	}

	inline void WalkNode(
		uint8_t * node,
		const HkArrayHeader * evArr,
		int32_t blockStartId,
		bool doBlockCancel,
		bool doSpeedFix,
		int depth,
		LogFn logFn,
		bool diag);

	inline void WalkBehaviorGraph(
		uint8_t * bg,
		bool doBlockCancel,
		bool doSpeedFix,
		int depth,
		LogFn logFn,
		bool diag)
	{
		if(!IsPlausiblePtr(bg) || depth > 48 || AlreadyVisited(bg)) return;
		if(*(const uintptr_t *)bg != kVtbl_hkbBehaviorGraph) return;

		const HkArrayHeader * evArr = NULL;
		int32_t blockStartId = -1;
		uint8_t * bgData = *(uint8_t **)(bg + kOff_BG_Data);
		if(IsPlausiblePtr(bgData))
		{
			uint8_t * strData = *(uint8_t **)(bgData + kOff_BGData_StringData);
			if(IsPlausiblePtr(strData))
			{
				evArr = (const HkArrayHeader *)(strData + kOff_StringData_EventNames);
				blockStartId = FindEventId(evArr, "blockStart");
			}
		}

		uint8_t * root      = *(uint8_t **)(bg + kOff_BG_RootGen);
		uint8_t * rootClone = *(uint8_t **)(bg + kOff_BG_RootGenClone);
		if(root)      WalkNode(root,      evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
		if(rootClone && rootClone != root)
			          WalkNode(rootClone, evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
	}

	inline void WalkNode(
		uint8_t * node,
		const HkArrayHeader * evArr,
		int32_t blockStartId,
		bool doBlockCancel,
		bool doSpeedFix,
		int depth,
		LogFn logFn,
		bool diag)
	{
		if(!IsPlausiblePtr(node) || depth > 48 || AlreadyVisited(node)) return;
		const uintptr_t vtbl = *(const uintptr_t *)node;

		if(vtbl == kVtbl_hkbClipGenerator)
		{
			if(doSpeedFix)
			{
				const uintptr_t raw = *(const uintptr_t *)(node + kOff_Clip_AnimName);
				const char * name = UnmaskHkStringPtr(raw);
				if(name && IsTargetMcoClip(name))
					CacheClip(node, name, logFn, diag);
			}
		}
		else if(vtbl == kVtbl_hkbBehaviorReferenceGenerator)
		{
			uint8_t * subBg = *(uint8_t **)(node + kOff_BehRef_Behavior);
			if(IsPlausiblePtr(subBg))
				WalkBehaviorGraph(subBg, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
		}
		else if(vtbl == kVtbl_hkbStateMachine)
		{
			uint8_t * wildcard = *(uint8_t **)(node + kOff_SM_WildcardTrans);
			if(wildcard)
				PatchTransitionArray(wildcard, evArr, blockStartId, "<wildcard>", doBlockCancel, logFn, diag);

			const HkArrayHeader * states = (const HkArrayHeader *)(node + kOff_SM_States);
			if(IsPlausiblePtr(states->data) && states->size > 0 && states->size <= 512)
			{
				uint8_t ** statePtrs = (uint8_t **)states->data;
				for(int32_t i = 0; i < states->size; i++)
				{
					uint8_t * si = statePtrs[i];
					if(!IsPlausiblePtr(si)) continue;
					const char * stName = UnmaskHkStringPtr(*(const uintptr_t *)(si + kOff_StateInfo_Name));
					uint8_t * tr = *(uint8_t **)(si + kOff_StateInfo_Trans);
					if(tr)
						PatchTransitionArray(tr, evArr, blockStartId, stName, doBlockCancel, logFn, diag);
					uint8_t * gen = *(uint8_t **)(si + kOff_StateInfo_Gen);
					if(gen)
						WalkNode(gen, evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
				}
			}
		}
		else if(vtbl == kVtbl_hkbBlenderGenerator)
		{
			const HkArrayHeader * children = (const HkArrayHeader *)(node + kOff_Blender_Children);
			if(IsPlausiblePtr(children->data) && children->size > 0 && children->size <= 128)
			{
				uint8_t ** childPtrs = (uint8_t **)children->data;
				for(int32_t i = 0; i < children->size; i++)
				{
					uint8_t * ch = childPtrs[i];
					if(!IsPlausiblePtr(ch)) continue;
					uint8_t * gen = *(uint8_t **)(ch + kOff_BlenderChild_Gen);
					if(gen)
						WalkNode(gen, evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
				}
			}
		}
		else if(vtbl == kVtbl_hkbManualSelectorGenerator)
		{
			const HkArrayHeader * gens = (const HkArrayHeader *)(node + kOff_ManualSel_Generators);
			if(IsPlausiblePtr(gens->data) && gens->size > 0 && gens->size <= 256)
			{
				uint8_t ** genPtrs = (uint8_t **)gens->data;
				for(int32_t i = 0; i < gens->size; i++)
				{
					uint8_t * gen = genPtrs[i];
					if(gen)
						WalkNode(gen, evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
				}
			}
		}
		else if(vtbl == kVtbl_hkbModifierGenerator)
		{
			uint8_t * gen = *(uint8_t **)(node + kOff_ModGen_Generator);
			if(gen)
				WalkNode(gen, evArr, blockStartId, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
		}
		else if(vtbl == kVtbl_hkbBehaviorGraph)
		{
			WalkBehaviorGraph(node, doBlockCancel, doSpeedFix, depth + 1, logFn, diag);
		}
	}

	inline uint8_t * FindPlayerGraph(PlayerCharacter * player)
	{
		if(!player) return NULL;
		// Verificado em TESV.exe 1.9.32.0:
		//   player + 0x88 -> processManager
		//   procMgr + 0x04 -> middleProcess
		//   midProc + 0xFC -> BSAnimationGraphManager*
		uint8_t * procMgr = *(uint8_t **)((uint8_t *)player + 0x88);
		if(!IsPlausiblePtr(procMgr)) return NULL;
		uint8_t * midProc = *(uint8_t **)(procMgr + 0x04);
		if(!IsPlausiblePtr(midProc)) return NULL;
		uint8_t * mgr = *(uint8_t **)(midProc + 0xFC);
		if(!IsPlausiblePtr(mgr)) return NULL;

		// Procura um BShkbAnimationGraph* pertencente ao player nos campos de BSAnimationGraphManager (+0x18..+0x50)
		// (cobre BSTSmallArray inline/heap sem depender de tamanho exacto).
		// Prefere sempre o grafo com maior arvore (3a pessoa costuma ser o indice 0).
		for(int off = 0x18; off <= 0x50; off += 4)
		{
			uint8_t * cand = *(uint8_t **)(mgr + off);
			if(!IsPlausiblePtr(cand)) continue;
			if(*(const uintptr_t *)cand == kVtbl_BShkbAnimationGraph)
			{
				Actor * holder = *(Actor **)(cand + kOff_Graph_Holder);
				if(holder == (Actor *)player) return cand;
			}
			// Caso seja um ponteiro para array de BShkbAnimationGraph*
			uint8_t * first = *(uint8_t **)cand;
			if(IsPlausiblePtr(first) && *(const uintptr_t *)first == kVtbl_BShkbAnimationGraph)
			{
				Actor * holder = *(Actor **)(first + kOff_Graph_Holder);
				if(holder == (Actor *)player) return first;
			}
		}
		return NULL;
	}

	inline void Reset()
	{
		g_state.lastGraph = NULL;
		g_state.lastBehavior = NULL;
		g_state.lastAppliedWsm = 1.0f;
		g_state.patchedTransitions = 0;
		g_state.cachedClipCount = 0;
		g_state.visitedNodes = 0;
	}

	inline void ApplySpeedMultiplier(float wsm, LogFn logFn, bool diag)
	{
		if(g_state.cachedClipCount <= 0) return;
		if(fabsf(wsm - g_state.lastAppliedWsm) < 0.005f) return;
		__try
		{
			int updated = 0;
			for(int i = 0; i < g_state.cachedClipCount; i++)
			{
				uint8_t * clip = g_state.clips[i].ptr;
				if(!IsPlausiblePtr(clip)) continue;
				if(*(const uintptr_t *)clip != kVtbl_hkbClipGenerator) continue;
				*(float *)(clip + kOff_Clip_PlaybackSpeed) = g_state.clips[i].origSpeed * wsm;
				updated++;
			}
			g_state.lastAppliedWsm = wsm;
			if(diag && logFn)
				logFn("HAVOK-SPEED: applied wsm=%.3f to %d/%d cached MCO/BFCO clips (zero vtable hook)",
					wsm, updated, g_state.cachedClipCount);
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
			g_state.faults++;
		}
	}

	inline void EnsurePatched(
		PlayerCharacter * player,
		bool doBlockCancel,
		bool doSpeedFix,
		float currentWsm,
		LogFn logFn,
		bool diag)
	{
		if(!player || (!doBlockCancel && !doSpeedFix)) return;
		__try
		{
			uint8_t * graph = FindPlayerGraph(player);
			if(!graph) return;
			uint8_t * hkbChar = graph + kOff_Graph_HkbChar;
			uint8_t * bg = *(uint8_t **)(hkbChar + kOff_Char_BehaviorGraph);
			if(!IsPlausiblePtr(bg) || *(const uintptr_t *)bg != kVtbl_hkbBehaviorGraph) return;

			if(graph == g_state.lastGraph && bg == g_state.lastBehavior)
			{
				if(doSpeedFix) ApplySpeedMultiplier(currentWsm, logFn, diag);
				return;
			}

			Reset();
			g_state.lastGraph = graph;
			g_state.lastBehavior = bg;
			WalkBehaviorGraph(bg, doBlockCancel, doSpeedFix, 0, logFn, diag);

			if(logFn)
			{
				logFn("HAVOK-PATCHER: graph=%p bg=%p visited=%d patchedBlockCancel=%d cachedMcoClips=%d faults=%d",
					(void *)graph, (void *)bg, g_state.visitedNodes,
					g_state.patchedTransitions, g_state.cachedClipCount, g_state.faults);
			}
			if(doSpeedFix && g_state.cachedClipCount > 0)
			{
				g_state.lastAppliedWsm = -1.0f; // forca aplicacao inicial
				ApplySpeedMultiplier(currentWsm, logFn, diag);
			}
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
			g_state.faults++;
			if(logFn) logFn("HAVOK-PATCHER: exception during graph walk (faults=%d)", g_state.faults);
		}
	}
}
