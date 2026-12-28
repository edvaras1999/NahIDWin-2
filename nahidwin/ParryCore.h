// ParryCore.h - Nucleo unificado e script-free de Parry / Bloqueio (Skyrim LE 1.9.32.0).
// Inspirado na arquitetura do Parry-for-all (janela Normal vs Perfect, bloqueio unico no HitHook),
// desenhado por ator para suportar NPCs na Fase 2 sem reescrever a logica.
#pragma once

#include <windows.h>
#include <map>

namespace ParryCore
{
	enum ParryTier : int
	{
		kNone = 0,
		kNormal = 1,
		kPerfect = 2
	};

	struct Config
	{
		int		enabled;			// 1 = sistema de parry ativo
		int		npcEnabled;			// 0 = Fase 1 (apenas jogador); 1 = pronto para NPCs na Fase 2
		int		normalWindowMs;		// janela total de parry normal (ms desde o inicio do bloqueio)
		int		perfectWindowMs;	// sub-janela inicial de parry perfeito (ms)
		int		cooldownMs;			// intervalo minimo entre duas janelas de parry (ms)
		int		requireHeld;		// 1 = so conta enquanto o botao de bloqueio estiver pressionado
		int		checkUnblockable;	// 1 = respeita a variavel de grafo "isUnblockableHit" do atacante
	};

	struct ActorState
	{
		DWORD		blockDownTick;
		DWORD		blockUpTick;
		DWORD		lastParryTick;
		DWORD		lastTriggerTick;
		LONG		blockHeld;
		ParryTier	lastTier;
		UInt32		lastAttackerId;
		DWORD		lastHitLatchTick;
		ParryTier	lastHitLatchTier;
		// GuardTaps anti-spam (inspirado no Freeflow Combat)
		int			wastedTaps;
		DWORD		tapCooldownUntil;
		LONG		guardMet;
		int			tapPenalty; // 0=ok, 1=sem Perfect, 2=sem Parry
		bool		succeededInBlock; // AdaptivePoise TimedBlockTracker: isenta cooldown ao soltar apos sucesso

		ActorState() :
			blockDownTick(0), blockUpTick(0), lastParryTick(0), lastTriggerTick(0),
			blockHeld(0), lastTier(kNone), lastAttackerId(0), lastHitLatchTick(0), lastHitLatchTier(kNone),
			wastedTaps(0), tapCooldownUntil(0), guardMet(0), tapPenalty(0), succeededInBlock(false) {}
	};

	inline std::map<UInt32, ActorState> & States()
	{
		static std::map<UInt32, ActorState> s_states;
		return s_states;
	}

	inline volatile LONG & Spin()
	{
		static volatile LONG s_spin = 0;
		return s_spin;
	}

	inline void Lock()   { while(InterlockedCompareExchange(&Spin(), 1, 0) != 0) Sleep(0); }
	inline void Unlock() { InterlockedExchange(&Spin(), 0); }

	inline void ClearAll()
	{
		Lock();
		States().clear();
		Unlock();
	}

	inline void OnBlockPressed(UInt32 actorId, DWORD now, const Config & cfg)
	{
		Lock();
		ActorState & st = States()[actorId];
		if(st.blockHeld && st.blockDownTick != 0 && (DWORD)(now - st.blockDownTick) < 150)
		{
			Unlock();
			return;
		}
		st.blockHeld = 1;
		st.blockUpTick = 0;
		st.guardMet = 0;
		st.succeededInBlock = false;
		// v0.54.1: GuardTaps penalty desativado (estava a bloquear Perfect Parries reais de 109-281 ms dentro da janela de 400 ms)
		st.wastedTaps = 0;
		st.tapCooldownUntil = 0;
		st.tapPenalty = 0;
		// Respeita cooldown: so abre uma nova janela de parry se passou tempo suficiente desde o ultimo parry/janela
		if(cfg.cooldownMs <= 0 || st.lastTriggerTick == 0 || (DWORD)(now - st.lastTriggerTick) >= (DWORD)cfg.cooldownMs)
		{
			st.blockDownTick = now;
			st.lastTriggerTick = now;
		}
		else
		{
			st.blockDownTick = 0;
		}
		Unlock();
	}

	inline void OnBlockReleased(UInt32 actorId, DWORD now)
	{
		Lock();
		ActorState & st = States()[actorId];
		// AdaptivePoise TimedBlockTracker: soltar guarda apos >=1 parry bem-sucedido salta o cooldown (combos estilo Sekiro).
		if(st.succeededInBlock)
		{
			st.lastTriggerTick = 0;
			st.succeededInBlock = false;
		}
		st.blockUpTick = now;
		st.blockHeld = 0;
		Unlock();
	}

	// AdaptivePoise TimedBlockTracker: quebra de guarda fecha o bloqueio e FORCA cooldown mesmo sem blockStop do grafo.
	inline void OnGuardBreak(UInt32 actorId, DWORD now)
	{
		Lock();
		ActorState & st = States()[actorId];
		st.blockHeld = 0;
		st.blockDownTick = 0;
		st.blockUpTick = now;
		st.succeededInBlock = false;
		st.lastTriggerTick = now;
		Unlock();
	}

	inline void NoteGuardMet(UInt32 actorId, bool wasParry, DWORD now = 0)
	{
		Lock();
		ActorState & st = States()[actorId];
		st.guardMet = 1;
		if(wasParry)
		{
			st.wastedTaps = 0;
			st.tapCooldownUntil = 0;
			st.tapPenalty = 0;
			st.succeededInBlock = true;
			// AdaptivePoise combo refresh: renova a janela de timed block em caso de multi-hit.
			if(now != 0)
			{
				st.blockDownTick = now;
				st.lastTriggerTick = now;
			}
		}
		Unlock();
	}

	// Avalia o tipo de parry (kNone / kNormal / kPerfect) para o ator defensor.
	// Na Fase 1, apenas 0x14 (jogador) retorna diferente de kNone quando cfg.npcEnabled == 0.
	inline ParryTier Evaluate(UInt32 defenderId, DWORD now, const Config & cfg)
	{
		if(!cfg.enabled) return kNone;
		if(defenderId != 0x14 && !cfg.npcEnabled) return kNone;
		if(cfg.normalWindowMs <= 0) return kNone;

		Lock();
		std::map<UInt32, ActorState>::iterator it = States().find(defenderId);
		if(it == States().end())
		{
			Unlock();
			return kNone;
		}
		const ActorState st = it->second;
		Unlock();

		// v0.54.3: pequena tolerancia de 120 ms apos soltar o botao (evita perder parries quando o jogo ainda esta em block)
		if(cfg.requireHeld && !st.blockHeld && (!st.blockUpTick || (DWORD)(now - st.blockUpTick) > 120)) return kNone;
		if(!st.blockDownTick) return kNone;
		const DWORD elapsed = (DWORD)(now - st.blockDownTick);
		if(elapsed > (DWORD)cfg.normalWindowMs) return kNone;

		if(cfg.perfectWindowMs > 0 && elapsed <= (DWORD)cfg.perfectWindowMs)
			return kPerfect;
		return kNormal;
	}

	// Grava o veredicto do HitHook para que AdjustHealthDamage e OnHit usem a MESMA decisao.
	inline void LatchHitResult(UInt32 defenderId, UInt32 attackerId, ParryTier tier, DWORD now)
	{
		Lock();
		ActorState & st = States()[defenderId];
		st.lastAttackerId = attackerId;
		st.lastHitLatchTick = now;
		st.lastHitLatchTier = tier;
		if(tier != kNone)
		{
			st.lastTier = tier;
			st.lastParryTick = now;
		}
		Unlock();
	}

	// Consulta o ultimo resultado gravado pelo HitHook dentro de uma janela curta (ex.: 250 ms).
	inline bool PeekHitLatch(UInt32 defenderId, UInt32 attackerId, DWORD now, DWORD maxAgeMs, ParryTier * outTier)
	{
		Lock();
		std::map<UInt32, ActorState>::iterator it = States().find(defenderId);
		if(it == States().end())
		{
			Unlock();
			return false;
		}
		const ActorState st = it->second;
		Unlock();

		if(st.lastHitLatchTick == 0 || (DWORD)(now - st.lastHitLatchTick) > maxAgeMs) return false;
		if(attackerId != 0 && st.lastAttackerId != 0 && st.lastAttackerId != attackerId) return false;
		if(outTier) *outTier = st.lastHitLatchTier;
		return true;
	}

	inline const char * TierName(ParryTier t)
	{
		switch(t)
		{
			case kPerfect: return "PERFECT";
			case kNormal:  return "NORMAL";
			default:       return "NONE";
		}
	}

	// IDs locais REAIS de SNDR extraidos do NahIDWin.esp.
	inline UInt32 ResolveLocalSoundId(int leftType, int rightWeaponType, bool isParry, bool isPerfect, int style = 1)
	{
		(void)isParry;
		if(style == 0)
		{
			// Inpa Sekiro SNDR records from NahIDWin.esp
			if(isPerfect)
			{
				if(leftType == 10) return 0x7F0008;						// NahIDWin_Inpa_shd_parry_success_sfx
				if(rightWeaponType == 0) return 0x7F000D;					// NahIDWin_Inpa_fist_parry_success_sfx
				if(rightWeaponType == 2) return 0x7F000C;					// NahIDWin_Inpa_dag_parry_sfx
				if(rightWeaponType == 4 || rightWeaponType == 6) return 0x7F000B;	// NahIDWin_Inpa_blunt_parry_success_sfx
				return 0x7F0001;											// NahIDWin_Inpa_parry_success_sfx
			}
			if(leftType == 10) return 0x7F0009;							// NahIDWin_Inpa_shd_parry_sfx
			if(rightWeaponType == 0) return 0x7F000E;						// NahIDWin_Inpa_fist_parry_sfx
			if(rightWeaponType == 2) return 0x7F000C;						// NahIDWin_Inpa_dag_parry_sfx
			if(rightWeaponType == 4 || rightWeaponType == 6) return 0x7F000A;	// NahIDWin_Inpa_blunt_parry_sfx
			return 0x7F0002;												// NahIDWin_Inpa_parry_sfx
		}
		// ParryALL SNDR records from NahIDWin.esp
		if(isPerfect)
		{
			if(leftType == 10) return 0xE7415D;						// NahIDWin_shd_parry_success_sfx
			if(rightWeaponType == 0) return 0xFE5A85;					// NahIDWin_fist_parry_success_sfx
			if(rightWeaponType == 2) return 0xFBD282;					// NahIDWin_dag_parry_sfx
			if(rightWeaponType == 4 || rightWeaponType == 6) return 0xF43A78;	// NahIDWin_blunt_parry_success_sfx
			return 0x0012D0;											// NahIDWin_parry_success_sfx
		}
		if(leftType == 10) return 0xE7415E;							// NahIDWin_shd_parry_sfx
		if(rightWeaponType == 0) return 0xFE5A87;						// NahIDWin_fist_parry_sfx
		if(rightWeaponType == 2) return 0xFBD282;						// NahIDWin_dag_parry_sfx
		if(rightWeaponType == 4 || rightWeaponType == 6) return 0xF43A76;	// NahIDWin_blunt_parry_sfx
		return 0x001D9D;												// NahIDWin_parry_sfx
	}
}
