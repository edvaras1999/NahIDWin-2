#pragma once
// BlockCancelModule.h - Backport enxuto de Cancel Attack AIO + rastreio Block Cancel Fix.
//
// Regra de ouro do utilizador:
//   * O cancelamento com defesa fica ligado EXCLUSIVAMENTE ao evento de Block (M2 / RMB).
//   * NUNCA intercepta Ready Weapon (R), pois R e usado para ataque forte separado.
//
// Mecanismo (compativel com MCO LE):
//   1. Ao premir Block enquanto player esta a atacar -> envia "attackStop" e arma pendingBlock.
//   2. Nos ticks seguintes, espera ate IsAttacking == false (MCO recovery frames).
//   3. Quando IsAttacking == false -> envia rising-edge de block ("blockStart").
//   4. Ao soltar Block -> limpa estado e envia "blockStop" se estiver a bloquear.
//   5. Rastreio BlockCancelFix: isBlockCanceling fica true entre "blockStartOut" (durante ataque)
//      e "attackStop", pronto para o MotionUpdateHook (quando os offsets LE forem confirmados).

#include "skse/GameReferences.h"
#include "skse/GameObjects.h"
#include "skse/GameTypes.h"
#include <windows.h>
#include <stdint.h>
#include <string.h>

namespace BlockCancel
{
	struct Config
	{
		bool  enabled;
		bool  restrictWindow;
		int   cancelWindow1HMs;
		int   cancelWindow2HMs;
		float staminaCost1H;
		float staminaCost2H;
		int   maxWaitMs;
	};

	struct State
	{
		bool  pendingBlock;
		int   deferPhase;        // 0 = aguardar IsAttacking==false, 1 = enviar blockStart
		bool  blockKeyHeld;
		bool  isBlockCanceling;  // flag estilo BlockCancelFix para zerar root motion
		DWORD attackStartTick;
		DWORD pendingStartTick;
		bool  wasAttacking;
		LONG  cancelCount;
	};

	inline State g_state = { false, 0, false, false, 0, 0, false, 0 };

	inline void Reset()
	{
		g_state.pendingBlock     = false;
		g_state.deferPhase       = 0;
		g_state.blockKeyHeld     = false;
		g_state.isBlockCanceling = false;
		g_state.attackStartTick  = 0;
		g_state.pendingStartTick = 0;
		g_state.wasAttacking     = false;
	}

	inline bool IsAttackingState(Actor * a)
	{
		if(!a) return false;
		// actorState.flags08 bits 28..31: attackState != 0 (padrao ja usado na NahIDWin.cpp)
		const int as = (int)((a->actorState.flags08 >> 28) & 0xF);
		return as != 0;
	}

	inline bool IsTwoHandedEquipped(Actor * a)
	{
		if(!a) return false;
		TESForm * rh = a->processManager ? a->processManager->equippedObject[ActorProcessManager::kEquippedHand_Right] : NULL;
		if(!rh || rh->formType != kFormType_Weapon) return false;
		const UInt8 wt = ((TESObjectWEAP *)rh)->gameData.type;
		return (wt == TESObjectWEAP::GameData::kType_TwoHandSword ||
		        wt == TESObjectWEAP::GameData::kType_TwoHandAxe);
	}

	inline bool HasMeleeWeapon(Actor * a)
	{
		if(!a) return false;
		TESForm * rh = a->processManager ? a->processManager->equippedObject[ActorProcessManager::kEquippedHand_Right] : NULL;
		if(!rh || rh->formType != kFormType_Weapon) return false;
		const UInt8 wt = ((TESObjectWEAP *)rh)->gameData.type;
		return (wt == TESObjectWEAP::GameData::kType_OneHandSword ||
		        wt == TESObjectWEAP::GameData::kType_OneHandDagger ||
		        wt == TESObjectWEAP::GameData::kType_OneHandAxe ||
		        wt == TESObjectWEAP::GameData::kType_OneHandMace ||
		        wt == TESObjectWEAP::GameData::kType_TwoHandSword ||
		        wt == TESObjectWEAP::GameData::kType_TwoHandAxe);
	}

	// Chama NotifyAnimationGraph no sub-objeto IAnimationGraphManagerHolder (+0x20) via vtable slot 1.
	typedef bool (__thiscall * NotifyGraphFn)(void *, const BSFixedString *);
	inline bool SendAnimEvent(Actor * a, const char * evName)
	{
		if(!a || !evName || !evName[0]) return false;
		__try
		{
			void * holder = (UInt8 *)a + 0x20;
			void ** vtbl = *(void ***)holder;
			if(!vtbl || !vtbl[1]) return false;
			BSFixedString fs(evName);
			NotifyGraphFn fn = (NotifyGraphFn)vtbl[1];
			return fn(holder, &fs);
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
			return false;
		}
	}

	inline void OnAnimTag(const char * tag, Actor * player)
	{
		if(!tag || !player) return;
		if(_stricmp(tag, "blockStartOut") == 0)
		{
			if(IsAttackingState(player))
				g_state.isBlockCanceling = true;
		}
		else if(_stricmp(tag, "attackStop") == 0)
		{
			g_state.isBlockCanceling = false;
		}
	}

	inline bool IsInCancelWindow(Actor * player, const Config & cfg, DWORD now)
	{
		if(!cfg.restrictWindow) return true;
		const int win = IsTwoHandedEquipped(player) ? cfg.cancelWindow2HMs : cfg.cancelWindow1HMs;
		if(win <= 0) return true;
		if(g_state.attackStartTick == 0) return false;
		return (now - g_state.attackStartTick) <= (DWORD)win;
	}

	inline bool TryConsumeStamina(Actor * player, const Config & cfg)
	{
		const float cost = IsTwoHandedEquipped(player) ? cfg.staminaCost2H : cfg.staminaCost1H;
		if(cost <= 0.0f) return true;
		const float cur = player->actorValueOwner.GetCurrent(26); // kStamina = 26
		if(cur < cost) return false;
		const float delta = -cost;
		UInt32 bits = 0;
		memcpy(&bits, &delta, sizeof(bits));
		player->actorValueOwner.Unk_06(2, 26, bits); // 2 = kDamage (SKSE 1.7.3)
		return true;
	}

	inline bool OnBlockButtonDown(Actor * player, const Config & cfg, DWORD now)
	{
		g_state.blockKeyHeld = true;
		if(!cfg.enabled || !player) return false;
		if(!IsAttackingState(player)) return false;
		if(!HasMeleeWeapon(player)) return false;
		if(!IsInCancelWindow(player, cfg, now)) return false;
		if(!TryConsumeStamina(player, cfg)) return false;

		SendAnimEvent(player, "attackStop");
		g_state.pendingBlock     = true;
		g_state.deferPhase       = 0;
		g_state.pendingStartTick = now;
		g_state.isBlockCanceling = true;
		InterlockedIncrement(&g_state.cancelCount);
		return true;
	}

	inline void OnBlockButtonUp(Actor * player)
	{
		const bool hadPending = g_state.pendingBlock;
		g_state.blockKeyHeld     = false;
		g_state.pendingBlock     = false;
		g_state.deferPhase       = 0;
		g_state.isBlockCanceling = false;
		if(hadPending && player)
		{
			SendAnimEvent(player, "blockStop");
		}
	}

	inline void Tick(Actor * player, const Config & cfg, DWORD now)
	{
		if(!player) return;

		const bool attacking = IsAttackingState(player);
		if(attacking && !g_state.wasAttacking)
			g_state.attackStartTick = now;
		g_state.wasAttacking = attacking;

		if(!cfg.enabled || !g_state.pendingBlock) return;

		// Timeout de seguranca para nunca prender o estado caso o grafo ignore attackStop
		if(cfg.maxWaitMs > 0 && (now - g_state.pendingStartTick) > (DWORD)cfg.maxWaitMs)
		{
			g_state.pendingBlock     = false;
			g_state.deferPhase       = 0;
			g_state.isBlockCanceling = false;
			return;
		}

		// Se o utilizador ja soltou o botao antes de sair do ataque, nao dispara blockStart atrasado
		if(!g_state.blockKeyHeld)
		{
			g_state.pendingBlock     = false;
			g_state.deferPhase       = 0;
			g_state.isBlockCanceling = false;
			return;
		}

		if(attacking)
		{
			g_state.deferPhase = 0;
			return;
		}

		if(g_state.deferPhase == 0)
		{
			// Espera 1 tick limpo apos IsAttacking == false (evita rejeicao no grafo MCO)
			g_state.deferPhase = 1;
		}
		else
		{
			SendAnimEvent(player, "blockStart");
			g_state.pendingBlock     = false;
			g_state.deferPhase       = 0;
			g_state.isBlockCanceling = false;
		}
	}
}
