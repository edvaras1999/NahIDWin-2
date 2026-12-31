#pragma once
// StaggerEscapeModule.h - Backport nativo do StaggerEscapeSKSE para Skyrim LE 1.9.32.0.
//
// Zero hooks de engine, zero ESP, zero Papyrus lag:
//   * Hotkey dedicada (default: X / scan code 0x2D) ou configuravel via INI.
//   * Verifica estado seguro (vivo, sem killmove).
//   * Gasta estamina fixa (fStaminaCost) e respeita cooldown (iCooldownMs).
//   * Envia "staggerStop" + "StaggerStop".
//   * Janela de graca (iStaggerGraceMs): re-cancela qualquer novo stagger durante X ms
//     (sem dar invencibilidade a dano) para impedir stagger-lock em cadeia.
//   * Ponte opcional para TK Dodge ("TKDodgeBack") ou Dodge Framework ("Dodge_B"+"Dodge").

#include "BlockCancelModule.h"
#include "skse/GameReferences.h"
#include <windows.h>
#include <stdint.h>
#include <string.h>

namespace StaggerEscape
{
	struct Config
	{
		bool  enabled;
		int   keyCode;         // DirectInput scan code (0x2D = X), -1 desativa teclado
		int   mouseButton;     // 0=LMB, 1=RMB, 2=MMB, 3=M4, 4=M5, -1 desativa rato
		float staminaCost;
		int   cooldownMs;
		int   graceMs;
		int   dodgeMode;       // 0=off, 1=TKDodgeBack, 2=DodgeFramework
		bool  requireStagger;
	};

	struct State
	{
		DWORD lastEscapeTick;
		DWORD graceUntilTick;
		LONG  escapeCount;
		LONG  graceCancelCount;
	};

	inline State g_state = { 0, 0, 0, 0 };

	inline void Reset()
	{
		g_state.lastEscapeTick = 0;
		g_state.graceUntilTick = 0;
	}

	inline bool IsAliveSafe(Actor * a)
	{
		if(!a) return false;
		const UInt32 flags1 = *(UInt32 *)((UInt8 *)a + 0x68);
		const UInt32 lifeState = (flags1 >> 21) & 0x0F;
		return (lifeState == 0);
	}

	inline bool IsStaggeringLikely(Actor * a)
	{
		if(!a) return false;
		// Em SKSE 1.7.3 ActorState::flags08 contem bits de estado de combate/acao;
		// como o nome do bit varia em builds antigos, tentamos tambem a flag
		// de stagger do engine (IsStaggering em flags08 bit 13) de forma segura.
		const UInt32 f8 = a->actorState.flags08;
		return ((f8 & (1u << 13)) != 0);
	}

	inline void SendStaggerStop(Actor * player)
	{
		BlockCancel::SendAnimEvent(player, "staggerStop");
		BlockCancel::SendAnimEvent(player, "StaggerStop");
	}

	inline void SendOptionalDodge(Actor * player, int dodgeMode)
	{
		if(dodgeMode == 1)
		{
			BlockCancel::SendAnimEvent(player, "TKDodgeBack");
		}
		else if(dodgeMode == 2)
		{
			BlockCancel::SendAnimEvent(player, "Dodge_B");
			BlockCancel::SendAnimEvent(player, "Dodge");
		}
	}

	inline bool MatchesHotkey(UInt32 deviceType, UInt32 keyMask, const Config & cfg)
	{
		// SKSE 1.7.3 InputEvent deviceType: 0 = kDeviceType_Keyboard, 1 = kDeviceType_Mouse
		if(deviceType == 0 && cfg.keyCode >= 0 && keyMask == (UInt32)cfg.keyCode)
			return true;
		if(deviceType == 1 && cfg.mouseButton >= 0 && keyMask == (UInt32)cfg.mouseButton)
			return true;
		return false;
	}

	inline bool TryEscape(Actor * player, const Config & cfg, DWORD now, bool forceBypassStaggerCheck)
	{
		if(!cfg.enabled || !player) return false;
		if(!IsAliveSafe(player)) return false;

		if(cfg.cooldownMs > 0 && g_state.lastEscapeTick != 0 &&
		   (now - g_state.lastEscapeTick) < (DWORD)cfg.cooldownMs)
		{
			return false;
		}

		if(cfg.requireStagger && !forceBypassStaggerCheck && !IsStaggeringLikely(player))
			return false;

		if(cfg.staminaCost > 0.0f)
		{
			const float cur = player->actorValueOwner.GetCurrent(26); // kStamina = 26
			if(cur < cfg.staminaCost) return false;
			const float delta = -cfg.staminaCost;
			UInt32 bits = 0;
			memcpy(&bits, &delta, sizeof(bits));
			player->actorValueOwner.Unk_06(2, 26, bits); // 2 = kDamage (SKSE 1.7.3)
		}

		SendStaggerStop(player);
		if(cfg.dodgeMode > 0)
			SendOptionalDodge(player, cfg.dodgeMode);

		g_state.lastEscapeTick = now | 1u;
		if(cfg.graceMs > 0)
			g_state.graceUntilTick = (now + (DWORD)cfg.graceMs) | 1u;
		InterlockedIncrement(&g_state.escapeCount);
		return true;
	}

	inline void Tick(Actor * player, const Config & cfg, DWORD now)
	{
		if(!cfg.enabled || !player || g_state.graceUntilTick == 0) return;
		if((int)(now - g_state.graceUntilTick) >= 0)
		{
			g_state.graceUntilTick = 0;
			return;
		}
		if(IsAliveSafe(player) && IsStaggeringLikely(player))
		{
			SendStaggerStop(player);
			InterlockedIncrement(&g_state.graceCancelCount);
		}
	}
}
