#pragma once

// For Honor in Skyrim (FHIS) Mode for NahIDWin (Skyrim LE 1.9.32.0, SKSE 1.7.3, Win32 x86).
// Zero external ESP / Zero Payload Interpreter / Zero Animation Injector required.
// Supports BOTH FHIS 2.0.8 annotations ($*) AND FHIS 1.x LE port annotations (PIE.$*).
// All records live in NahIDWin.esp (0xA00..0xA92 = FHIS 2.0.8 shifted +0x200, 0xAA0..0xAA5 = LE OAR bridge).

#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>

namespace FhisMode
{
	// -------------------------------------------------------------------------
	// 1. Local FormIDs inside NahIDWin.esp
	// -------------------------------------------------------------------------
	namespace Forms
	{
		// Shifted +0x200 from For Honor in Skyrim.esp 2.0.8
		static constexpr std::uint32_t kSpell_DamageImmunity    = 0x000A02;
		static constexpr std::uint32_t kSpell_ParryAttackDamage = 0x000A05;
		static constexpr std::uint32_t kSpell_ForwardDust       = 0x000A25;
		static constexpr std::uint32_t kSpell_StaggerKnockDown  = 0x000A27;
		static constexpr std::uint32_t kSpell_FXWeapon          = 0x000A28;
		static constexpr std::uint32_t kSpell_FXBody            = 0x000A29;
		static constexpr std::uint32_t kSpell_FXShield          = 0x000A2B;
		static constexpr std::uint32_t kSpell_StaggerParry      = 0x000A2F;
		static constexpr std::uint32_t kSpell_GroundDust        = 0x000A68;
		static constexpr std::uint32_t kSpell_GroundDust2       = 0x000A6A;
		static constexpr std::uint32_t kSpell_StaggerShieldFlip = 0x000A6E;
		static constexpr std::uint32_t kSpell_StaggerHitUp      = 0x000A6F;
		static constexpr std::uint32_t kSpell_StaggerHitDown    = 0x000A70;
		static constexpr std::uint32_t kSpell_StaggerHitLeft    = 0x000A71;
		static constexpr std::uint32_t kSpell_StaggerHitRight   = 0x000A72;
		static constexpr std::uint32_t kSpell_StaggerHitStabIn  = 0x000A73;
		static constexpr std::uint32_t kSpell_StaggerHitStabOut = 0x000A74;
		static constexpr std::uint32_t kSpell_StaggerHitPush    = 0x000A75;
		static constexpr std::uint32_t kSpell_StaggerHitPushX2  = 0x000A76;
		static constexpr std::uint32_t kSpell_StaggerHitPushX3  = 0x000A77;
		static constexpr std::uint32_t kSpell_StaggerFootStamp  = 0x000A78;
		static constexpr std::uint32_t kSpell_StaggerBodyStamp  = 0x000A79;

		static constexpr std::uint32_t kPerk_StaggerResistance  = 0x000A19;
		static constexpr std::uint32_t kSound_PowerAttack       = 0x000A0C;
		static constexpr std::uint32_t kSound_ParryBlock        = 0x000A80;
		static constexpr std::uint32_t kGlobal_LeftRight        = 0x000A90;
		static constexpr std::uint32_t kGlobal_DodgeStamina     = 0x000A91;
		static constexpr std::uint32_t kGlobal_NpcMovesets      = 0x000A92;

		// LE OAR bridge records (remapped in FHIS animations MAIN config.json)
		static constexpr std::uint32_t kEffect_FollowUp         = 0x000AA0;
		static constexpr std::uint32_t kSpell_FollowUp          = 0x000AA1;
		static constexpr std::uint32_t kEffect_Layer2           = 0x000AA2;
		static constexpr std::uint32_t kSpell_Layer2            = 0x000AA3;
		static constexpr std::uint32_t kGlobal_FollowUp         = 0x000AA4;
		static constexpr std::uint32_t kGlobal_ParryHit         = 0x000AA5;

		// Flooring / ragdoll trigger effect (local shifted)
		static constexpr std::uint32_t kEffect_Floored          = 0x000A06;
		static constexpr std::uint32_t kEffect_FootStamp        = 0x000A62;

		// Per-actor graph variable names (used when behavior registers them)
		static constexpr const char * kVar_ParryHit = "iFH_ParryHit";
		static constexpr const char * kVar_FollowUp = "bFH_FollowUp";
		static constexpr const char * kVar_HitCombo = "bFH_HitCombo";
		static constexpr const char * kVar_Layer2   = "bFH_Layer2";
		static constexpr const char * kVar_Blocking = "isBlocking";
	}

	// -------------------------------------------------------------------------
	// 2. Settings ([FHIS] section in NahIDWin.ini)
	// -------------------------------------------------------------------------
	struct Config
	{
		bool  enabled          = false;
		bool  leftRight        = true;
		float dodgeStaminaCost = 10.0f;
		bool  npcMovesets      = true;
		bool  powerAttackSound = true;
		bool  hitStop          = true;
		float hitStopFactor    = 0.05f;
		float hitStopSeconds   = 0.12f;
		bool  glowEffects      = true;
		bool  dustEffects      = true;
		bool  followUpLock     = true;
		bool  strikeSound      = true;
	};

	// -------------------------------------------------------------------------
	// 3. Host callbacks (bound to NahIDWin.cpp verified LE 1.9.32 helpers)
	// -------------------------------------------------------------------------
	struct Host
	{
		void (*log)(const char * fmt, ...) = nullptr;
		void (*setTimeMult)(float mult) = nullptr;
		float (*getTimeMult)() = nullptr;
		void (*setGlobal)(std::uint32_t localId, float value) = nullptr;
		void (*playSoundAt)(std::uint32_t actorId, std::uint32_t localSoundId) = nullptr;
		void (*notifyGraph)(std::uint32_t actorId, const char * eventName) = nullptr;
		void (*setGraphBool)(std::uint32_t actorId, const char * varName, bool value) = nullptr;
		void (*setGraphInt)(std::uint32_t actorId, const char * varName, int value) = nullptr;
		void (*addSpell)(std::uint32_t actorId, std::uint32_t localSpellId) = nullptr;
		void (*removeSpell)(std::uint32_t actorId, std::uint32_t localSpellId) = nullptr;
		void (*castSpell)(std::uint32_t casterId, std::uint32_t targetId, std::uint32_t localSpellId) = nullptr;
		void (*modStamina)(std::uint32_t actorId, float delta) = nullptr; // +restore, -damage
		void (*setGhost)(std::uint32_t actorId, bool ghost) = nullptr;
		bool (*isHumanoid)(std::uint32_t actorId) = nullptr;
		bool (*isAlive)(std::uint32_t actorId) = nullptr;
		bool (*isBleedingOut)(std::uint32_t actorId) = nullptr;
		bool (*isPlayerPowerAttacking)() = nullptr;
		bool (*turnPlayerToward)(std::uint32_t targetId, float dt, float rate) = nullptr;
		std::uint32_t (*getPlayerCombatTarget)() = nullptr;
	};

	// -------------------------------------------------------------------------
	// 4. Swing ID -> Directional Stagger Spell table (exact FHIS 2.0.8 mapping)
	// -------------------------------------------------------------------------
	enum SwingId : std::uint16_t
	{
		kSwing_None       = 0x000,
		kSwing_Parry      = 0x808,
		kSwing_KnockDown  = 0x81A,
		kSwing_ShieldFlip = 0x830,
		kSwing_HitUp      = 0x834,
		kSwing_HitDown    = 0x836,
		kSwing_HitLeft    = 0x838,
		kSwing_HitRight   = 0x83A,
		kSwing_HitStabIn  = 0x83C,
		kSwing_HitStabOut = 0x83E,
		kSwing_HitPush    = 0x840,
		kSwing_HitPushX2  = 0x842,
		kSwing_HitPushX3  = 0x84F,
		kSwing_FootStamp  = 0x850,
		kSwing_BodyStamp  = 0x851,
	};

	struct SwingResponse
	{
		std::uint16_t swing;
		std::uint32_t spellLocalId;
		bool          throughBlock;
		bool          floorsHumanoid;
		float         followUpSeconds;
	};

	static constexpr SwingResponse kSwingTable[] = {
		{ kSwing_HitPushX3,  Forms::kSpell_StaggerHitPushX3,  true,  true,  0.80f },
		{ kSwing_FootStamp,  Forms::kSpell_StaggerFootStamp,  false, true,  1.00f },
		{ kSwing_HitStabOut, Forms::kSpell_StaggerHitStabOut, false, false, 0.00f },
		{ kSwing_ShieldFlip, Forms::kSpell_StaggerShieldFlip, false, false, 0.00f },
		{ kSwing_KnockDown,  Forms::kSpell_StaggerKnockDown,  false, true,  0.80f },
		{ kSwing_HitDown,    Forms::kSpell_StaggerHitDown,    false, false, 0.00f },
		{ kSwing_HitStabIn,  Forms::kSpell_StaggerHitStabIn,  false, false, 0.00f },
		{ kSwing_HitLeft,    Forms::kSpell_StaggerHitLeft,    false, false, 0.00f },
		{ kSwing_BodyStamp,  Forms::kSpell_StaggerBodyStamp,  false, false, 0.00f },
		{ kSwing_HitPush,    Forms::kSpell_StaggerHitPush,    false, false, 0.00f },
		{ kSwing_Parry,      Forms::kSpell_StaggerParry,      true,  true,  0.80f },
		{ kSwing_HitPushX2,  Forms::kSpell_StaggerHitPushX2,  true,  true,  0.80f },
		{ kSwing_HitUp,      Forms::kSpell_StaggerHitUp,      false, false, 0.00f },
		{ kSwing_HitRight,   Forms::kSpell_StaggerHitRight,   false, false, 0.00f },
	};

	inline const SwingResponse * FindResponse(std::uint16_t swing)
	{
		for (size_t i = 0; i < sizeof(kSwingTable) / sizeof(kSwingTable[0]); ++i)
			if (kSwingTable[i].swing == swing) return &kSwingTable[i];
		return nullptr;
	}

	// -------------------------------------------------------------------------
	// 5. Runtime State (protected by lightweight SRWLock / main-thread fast path)
	// -------------------------------------------------------------------------
	enum class ParryWindow : std::uint8_t { Closed = 0, Parry = 1, Counter = 2 };

	struct ParryState
	{
		std::uint32_t actorId         = 0;
		ParryWindow   window          = ParryWindow::Closed;
		bool          guarded         = false;
		bool          immunitySpell   = false;
		bool          damageSpell     = false;
		float         clock           = -1.0f;
		bool          counter         = false;
		bool          ripostePending  = false;
		bool          protectionEnded = false;
		int           staminaTicks    = 0;
		float         staminaTimer    = 0.0f;
		int           parryHitVal     = 0;
	};

	struct ArmedSwing
	{
		std::uint32_t actorId = 0;
		std::uint16_t swing   = kSwing_None;
		float         left    = 0.0f;
		bool          used    = false;
		std::uint32_t target  = 0;
	};

	struct FollowUpState
	{
		std::uint32_t actorId = 0;
		float         left    = 0.0f;
		bool          written = false;
	};

	struct HitComboState
	{
		std::uint32_t actorId = 0;
		float         armed   = 0.0f;
		float         open    = 0.0f;
		bool          written = false;
	};

	struct TimedState
	{
		enum Kind : std::uint8_t { Ability = 0, Ghost = 1 };
		std::uint32_t actorId = 0;
		Kind          kind    = Ability;
		std::uint32_t spellId = 0;
		float         left    = 0.0f;
	};

	struct StrikeMark
	{
		std::uint32_t actorId  = 0;
		bool          isShield = false;
		float         left     = 0.0f;
		bool          striking = false;
	};

	struct Engine
	{
		Config cfg;
		Host   host;

		std::vector<ParryState>    parries;
		std::vector<ArmedSwing>    armed;
		std::vector<FollowUpState> followUps;
		std::vector<HitComboState> hitCombos;
		std::vector<TimedState>    timed;
		std::vector<StrikeMark>    strikes;
		std::vector<std::uint32_t> layered;

		// Real-time wall-clock HitStop (player only)
		bool  hitStopActive  = false;
		float hitStopPrior   = 1.0f;
		float hitStopApplied = 1.0f;
		DWORD hitStopBeganMs = 0;
		float hitStopSeconds = 0.0f;

		// Dodge i-frame / HitStop watch (player)
		float         dodgeActive = 0.0f;
		std::uint32_t dodgeTarget = 0;

		// FollowUpLock (player 3rd person)
		std::uint32_t lockTargetId = 0;
		float         lockWindow   = 0.0f;
		float         lockElapsed  = -1.0f;

		void ApplyGlobals()
		{
			if (!host.setGlobal) return;
			host.setGlobal(Forms::kGlobal_LeftRight,    cfg.leftRight ? 1.0f : 0.0f);
			host.setGlobal(Forms::kGlobal_DodgeStamina, cfg.dodgeStaminaCost);
			host.setGlobal(Forms::kGlobal_NpcMovesets,  cfg.npcMovesets ? 1.0f : 0.0f);
		}

		// ---- HitStop (wall-clock ms) ----
		void StartHitStop()
		{
			if (!cfg.hitStop || cfg.hitStopSeconds <= 0.0f || !host.setTimeMult) return;
			const float cur = host.getTimeMult ? host.getTimeMult() : 1.0f;
			const bool taken = hitStopActive && fabsf(cur - hitStopApplied) >= 0.001f;
			if (!hitStopActive || taken)
			{
				if (cur <= cfg.hitStopFactor) return;
				hitStopPrior = cur;
				hitStopActive = true;
				hitStopApplied = cfg.hitStopFactor;
				host.setTimeMult(hitStopApplied);
			}
			hitStopBeganMs = GetTickCount();
			hitStopSeconds = cfg.hitStopSeconds;
		}

		void StopHitStop()
		{
			if (!hitStopActive) return;
			hitStopActive = false;
			const float cur = host.getTimeMult ? host.getTimeMult() : hitStopApplied;
			if (fabsf(cur - hitStopApplied) < 0.001f && host.setTimeMult)
				host.setTimeMult(hitStopPrior);
		}

		// ---- Parry helpers ----
		ParryState * FindParry(std::uint32_t actorId)
		{
			for (auto & s : parries) if (s.actorId == actorId) return &s;
			return nullptr;
		}
		ParryState & FindOrAddParry(std::uint32_t actorId)
		{
			if (auto * s = FindParry(actorId)) return *s;
			ParryState ns; ns.actorId = actorId;
			parries.push_back(ns);
			return parries.back();
		}
		void SetParryHitVar(std::uint32_t actorId, int val)
		{
			if (host.setGraphInt) host.setGraphInt(actorId, Forms::kVar_ParryHit, val);
			if (actorId == 0x14 && host.setGlobal) host.setGlobal(Forms::kGlobal_ParryHit, (float)val);
		}
		void EndGuard(ParryState & s)
		{
			s.guarded = false;
			if (s.immunitySpell) { s.immunitySpell = false; if (host.removeSpell) host.removeSpell(s.actorId, Forms::kSpell_DamageImmunity); }
		}
		void EndDamage(ParryState & s)
		{
			if (s.damageSpell) { s.damageSpell = false; if (host.removeSpell) host.removeSpell(s.actorId, Forms::kSpell_ParryAttackDamage); }
		}
		void RestoreParry(ParryState & s)
		{
			if (s.window != ParryWindow::Closed && host.setGraphBool) host.setGraphBool(s.actorId, Forms::kVar_Blocking, false);
			s.window = ParryWindow::Closed;
			EndGuard(s);
			EndDamage(s);
			if (s.clock >= 0.0f) SetParryHitVar(s.actorId, 0);
			s.parryHitVal = 0;
			s.clock = -1.0f;
			s.ripostePending = false;
			s.staminaTicks = 0;
		}
		bool IsGuarded(std::uint32_t actorId) const
		{
			for (const auto & s : parries) if (s.actorId == actorId) return s.guarded;
			return false;
		}
		int GetParryHit(std::uint32_t actorId) const
		{
			for (const auto & s : parries) if (s.actorId == actorId) return s.parryHitVal;
			return 0;
		}

		void OnParryWindowOpen(std::uint32_t actorId, ParryWindow kind)
		{
			if (!cfg.enabled || !actorId) return;
			if (host.isAlive && !host.isAlive(actorId)) return;
			auto & s = FindOrAddParry(actorId);
			s.window = kind;
			s.guarded = true;
			if (host.setGraphBool) host.setGraphBool(actorId, Forms::kVar_Blocking, true);
			if (!s.immunitySpell && host.addSpell)
			{
				host.addSpell(actorId, Forms::kSpell_DamageImmunity);
				s.immunitySpell = true;
			}
			if (host.log) host.log("FHIS-PARRY: %08X window open (%s)", actorId, kind == ParryWindow::Counter ? "counter" : "parry");
		}

		void OnParryWindowClose(std::uint32_t actorId)
		{
			auto * s = FindParry(actorId);
			if (!s || s->window == ParryWindow::Closed) return;
			s->window = ParryWindow::Closed;
			if (host.setGraphBool) host.setGraphBool(actorId, Forms::kVar_Blocking, false);
			EndGuard(*s);
		}

		bool OnParryWindowHit(std::uint32_t victimId, std::uint32_t aggressorId)
		{
			auto * s = FindParry(victimId);
			if (!s || s->window == ParryWindow::Closed) return false;
			s->counter = (s->window == ParryWindow::Counter);
			s->clock = 0.0f;
			s->protectionEnded = false;
			s->ripostePending = !s->counter;
			s->staminaTicks = 3;
			s->staminaTimer = 0.5f;
			s->parryHitVal = s->counter ? 2 : 1;
			SetParryHitVar(victimId, s->parryHitVal);
			if (host.playSoundAt) host.playSoundAt(victimId, Forms::kSound_ParryBlock);
			if (aggressorId && host.notifyGraph) host.notifyGraph(aggressorId, "recoilStart");
			if (victimId == 0x14) StartHitStop();
			if (!s->damageSpell && host.addSpell)
			{
				host.addSpell(victimId, Forms::kSpell_ParryAttackDamage);
				s->damageSpell = true;
			}
			if (aggressorId && host.isHumanoid && host.isHumanoid(aggressorId))
				OpenFollowUp(victimId, aggressorId, s->counter ? 1.6f : 1.5f);
			if (host.log) host.log("FHIS-PARRY: %08X parried %08X (%s)", victimId, aggressorId, s->counter ? "counter" : "riposte");
			return true;
		}

		// ---- FollowUp & HitCombo ----
		void SetFollowUpVar(std::uint32_t actorId, bool val)
		{
			if (host.setGraphBool) host.setGraphBool(actorId, Forms::kVar_FollowUp, val);
			if (val) { if (host.addSpell) host.addSpell(actorId, Forms::kSpell_FollowUp); }
			else     { if (host.removeSpell) host.removeSpell(actorId, Forms::kSpell_FollowUp); }
			if (actorId == 0x14 && host.setGlobal) host.setGlobal(Forms::kGlobal_FollowUp, val ? 1.0f : 0.0f);
		}

		void OpenFollowUp(std::uint32_t actorId, std::uint32_t targetId, float seconds)
		{
			if (!actorId || seconds <= 0.0f) return;
			if (actorId == 0x14 && cfg.followUpLock && targetId)
			{
				if (lockTargetId != targetId) lockElapsed = -1.0f;
				lockTargetId = targetId;
				lockWindow = (std::max)(lockWindow, seconds);
			}
			for (auto & f : followUps)
			{
				if (f.actorId == actorId)
				{
					f.left = (std::max)(f.left, seconds);
					if (!f.written) { SetFollowUpVar(actorId, true); f.written = true; }
					return;
				}
			}
			FollowUpState nf = { actorId, seconds, true };
			SetFollowUpVar(actorId, true);
			followUps.push_back(nf);
		}

		void ArmHitCombo(std::uint32_t actorId)
		{
			if (!actorId) return;
			for (auto & h : hitCombos)
				if (h.actorId == actorId) { h.armed = 0.5f; return; }
			HitComboState nh = { actorId, 0.5f, 0.0f, false };
			hitCombos.push_back(nh);
		}

		// ---- Layer2 ----
		void StartLayer(std::uint32_t actorId)
		{
			for (auto id : layered) if (id == actorId) return;
			layered.push_back(actorId);
			if (host.setGraphBool) host.setGraphBool(actorId, Forms::kVar_Layer2, true);
			if (host.addSpell) host.addSpell(actorId, Forms::kSpell_Layer2);
		}
		void EndLayer(std::uint32_t actorId)
		{
			auto it = std::find(layered.begin(), layered.end(), actorId);
			if (it == layered.end()) return;
			layered.erase(it);
			if (host.setGraphBool) host.setGraphBool(actorId, Forms::kVar_Layer2, false);
			if (host.removeSpell) host.removeSpell(actorId, Forms::kSpell_Layer2);
		}

		// ---- Timed abilities / ghost ----
		void StartTimed(std::uint32_t actorId, TimedState::Kind kind, std::uint32_t spellId, float seconds)
		{
			for (auto & t : timed)
			{
				if (t.actorId == actorId && t.kind == kind && t.spellId == spellId)
				{
					t.left = (std::max)(t.left, seconds);
					return;
				}
			}
			if (kind == TimedState::Ability && host.addSpell) host.addSpell(actorId, spellId);
			else if (kind == TimedState::Ghost && host.setGhost) host.setGhost(actorId, true);
			TimedState nt = { actorId, kind, spellId, seconds };
			timed.push_back(nt);
		}

		// ---- Swing arming & hit resolution ----
		void ArmSwing(std::uint32_t actorId, std::uint16_t swing)
		{
			if (!cfg.enabled || !actorId || swing == kSwing_None) return;
			for (auto & a : armed)
				if (a.actorId == actorId) { a = { actorId, swing, 0.50f, false, 0 }; return; }
			ArmedSwing na = { actorId, swing, 0.50f, false, 0 };
			armed.push_back(na);
		}

		bool ReplacesWeaponStagger(std::uint32_t attackerId, std::uint32_t targetId) const
		{
			if (!cfg.enabled || !attackerId || !targetId || attackerId == targetId) return false;
			if (IsGuarded(targetId)) return true;
			for (const auto & a : armed)
			{
				if (a.actorId == attackerId && a.left > 0.0f)
				{
					if (a.used) return a.target == targetId;
					if (host.isAlive && !host.isAlive(targetId)) return false;
					if (host.isBleedingOut && host.isBleedingOut(targetId)) return false;
					return true;
				}
			}
			return false;
		}

		// Returns true if FHIS handled (and replaced) the hit's parry/stagger.
		bool OnHit(std::uint32_t attackerId, std::uint32_t targetId, bool blocked, bool isProjectile)
		{
			if (!cfg.enabled || !targetId) return false;
			if (isProjectile) return false;

			// 1. Defender parry window cancels damage and stagger
			if (OnParryWindowHit(targetId, attackerId))
				return true;
			if (IsGuarded(targetId))
				return true;

			if (!attackerId || attackerId == targetId) return false;
			if (host.isAlive && !host.isAlive(targetId)) return false;
			if (host.isBleedingOut && host.isBleedingOut(targetId)) return false;

			// 2. Hit-confirm combo ($OnHit_T)
			if (!blocked)
			{
				for (auto & h : hitCombos)
				{
					if (h.actorId == attackerId && h.armed > 0.0f)
					{
						h.armed = 0.0f;
						h.open = 0.3f;
						if (!h.written && host.setGraphBool)
						{
							host.setGraphBool(attackerId, Forms::kVar_HitCombo, true);
							h.written = true;
						}
						break;
					}
				}
			}

			// 3. Armed directional swing stagger
			for (auto & a : armed)
			{
				if (a.actorId != attackerId || a.left <= 0.0f || a.used) continue;
				std::uint16_t effective = a.swing;
				if (effective == kSwing_Parry && GetParryHit(attackerId) == 0)
					effective = kSwing_HitPush;
				const SwingResponse * resp = FindResponse(effective);
				if (!resp) break;
				a.used = true;
				a.target = targetId;
				if (blocked && !resp->throughBlock)
					return true; // suppressed cleanly
				if (host.castSpell)
					host.castSpell(attackerId, targetId, resp->spellLocalId);
				if (resp->floorsHumanoid && host.isHumanoid && host.isHumanoid(targetId))
					OpenFollowUp(attackerId, targetId, resp->followUpSeconds);
				if (host.log) host.log("FHIS-HIT: %08X -> %08X swing=0x%03X spell=0x%03X blocked=%d",
					attackerId, targetId, effective, resp->spellLocalId, blocked ? 1 : 0);
				return true;
			}
			return false;
		}

		// ---- Dodge ----
		void OnDodge(std::uint32_t actorId)
		{
			if (!cfg.enabled || !actorId) return;
			if (cfg.dodgeStaminaCost > 0.0f && host.modStamina)
				host.modStamina(actorId, -cfg.dodgeStaminaCost);
			StartTimed(actorId, TimedState::Ghost, 0, 0.50f);
			if (actorId == 0x14)
			{
				dodgeActive = 0.50f;
				dodgeTarget = host.getPlayerCombatTarget ? host.getPlayerCombatTarget() : 0;
			}
		}

		// ---- StrikeSound marks ----
		void ArmStrike(std::uint32_t actorId, bool isShield)
		{
			if (!cfg.strikeSound || !actorId) return;
			for (auto & m : strikes)
				if (m.actorId == actorId) { m = { actorId, isShield, isShield ? 0.60f : 0.45f, false }; return; }
			StrikeMark nm = { actorId, isShield, isShield ? 0.60f : 0.45f, false };
			strikes.push_back(nm);
		}
		bool PopStrikeKind(std::uint32_t actorId, bool * outIsShield)
		{
			for (const auto & m : strikes)
				if (m.actorId == actorId) { if (outIsShield) *outIsShield = m.isShield; return true; }
			return false;
		}

		// ---- Unified annotation dispatcher (FHIS 2.0.8 $* AND FHIS 1.x LE PIE.$*) ----
		static const char * StripPrefix(const char * name)
		{
			if (!name) return nullptr;
			if (_strnicmp(name, "PIE.$", 5) == 0) return name + 5;
			if (name[0] == '$') return name + 1;
			return nullptr;
		}

		void OnAnimEvent(std::uint32_t actorId, const char * rawName)
		{
			if (!cfg.enabled || !actorId || !rawName || !rawName[0]) return;

			// Native clip events
			if (_stricmp(rawName, "ParryStart") == 0)        { OnParryWindowOpen(actorId, ParryWindow::Parry); return; }
			if (_stricmp(rawName, "ParryStart2") == 0)       { OnParryWindowOpen(actorId, ParryWindow::Counter); return; }
			if (_stricmp(rawName, "ParryStop") == 0)         { OnParryWindowClose(actorId); return; }
			if (_stricmp(rawName, "FH_Dodge") == 0)          { OnDodge(actorId); return; }
			if (_stricmp(rawName, "Shield_Hit") == 0)        { ArmStrike(actorId, true); return; }
			if (_stricmp(rawName, "Fist_Hit") == 0)          { ArmStrike(actorId, false); return; }
			if (_stricmp(rawName, "attackStop") == 0)
			{
				OnParryWindowClose(actorId);
				EndLayer(actorId);
				if (actorId == 0x14) lockElapsed = -1.0f;
				return;
			}
			if (_stricmp(rawName, "preHitFrame") == 0)
			{
				if (actorId == 0x14 && cfg.followUpLock && lockTargetId && lockWindow > 0.0f && lockElapsed < 0.0f)
					if (!host.isPlayerPowerAttacking || host.isPlayerPowerAttacking())
						lockElapsed = 0.0f;
				return;
			}
			if (_stricmp(rawName, "HitFrame") == 0)
			{
				if (actorId == 0x14) lockElapsed = -1.0f;
				if (dodgeActive > 0.0f && dodgeTarget && actorId == dodgeTarget) StartHitStop();
				return;
			}

			// Check attack start reset for $Layer_2
			if (_strnicmp(rawName, "PIE.@SGVI|MCO_Next", 18) == 0 || _strnicmp(rawName, "@SGVI|MCO_Next", 14) == 0)
				EndLayer(actorId);

			// $ and PIE.$ macros
			const char * m = StripPrefix(rawName);
			if (!m) return;

			// Trim trailing spaces
			char buf[64];
			size_t len = strlen(m);
			if (len >= sizeof(buf)) len = sizeof(buf) - 1;
			memcpy(buf, m, len);
			buf[len] = '\0';
			while (len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';

			// Directional swing macros (with or without _Trigger suffix)
			if (_stricmp(buf, "HitDown") == 0 || _stricmp(buf, "HitDown_Trigger") == 0)             ArmSwing(actorId, kSwing_HitDown);
			else if (_stricmp(buf, "HitUP") == 0 || _stricmp(buf, "HitUP_Trigger") == 0)          ArmSwing(actorId, kSwing_HitUp);
			else if (_stricmp(buf, "HitLeft") == 0 || _stricmp(buf, "HitLeft_Trigger") == 0)      ArmSwing(actorId, kSwing_HitLeft);
			else if (_stricmp(buf, "HitRight") == 0 || _stricmp(buf, "HitRight_Trigger") == 0)    ArmSwing(actorId, kSwing_HitRight);
			else if (_stricmp(buf, "HitStabIn") == 0)                                             ArmSwing(actorId, kSwing_HitStabIn);
			else if (_stricmp(buf, "HitStabOut") == 0 || _stricmp(buf, "HitStabOut_Trigger") == 0)ArmSwing(actorId, kSwing_HitStabOut);
			else if (_stricmp(buf, "HitPush") == 0 || _stricmp(buf, "HitPush_Trigger") == 0 || _stricmp(buf, "ShieldPush") == 0)   ArmSwing(actorId, kSwing_HitPush);
			else if (_stricmp(buf, "HitPushX2") == 0 || _stricmp(buf, "HitPushX2_Trigger") == 0 || _stricmp(buf, "ShieldPushX2") == 0) ArmSwing(actorId, kSwing_HitPushX2);
			else if (_stricmp(buf, "HitPushX3") == 0 || _stricmp(buf, "HitPushX3_Trigger") == 0)  ArmSwing(actorId, kSwing_HitPushX3);
			else if (_stricmp(buf, "KnockDown") == 0 || _stricmp(buf, "KnockDown_Trigger") == 0)  ArmSwing(actorId, kSwing_KnockDown);
			else if (_stricmp(buf, "FootStamp") == 0 || _stricmp(buf, "FootStamp_Trigger") == 0)  ArmSwing(actorId, kSwing_FootStamp);
			else if (_stricmp(buf, "BodyStamp") == 0 || _stricmp(buf, "BodyStamp_Trigger") == 0)  ArmSwing(actorId, kSwing_BodyStamp);
			else if (_stricmp(buf, "Shield Flip") == 0 || _stricmp(buf, "Shield Flip_Trigger") == 0) ArmSwing(actorId, kSwing_ShieldFlip);
			else if (_stricmp(buf, "Parry_Stagger") == 0 || _stricmp(buf, "Parry_Stagger_Trigger") == 0) ArmSwing(actorId, kSwing_Parry);
			// LE 1.x parry / dodge / layer / combo macros
			else if (_stricmp(buf, "Parry_start") == 0)   OnParryWindowOpen(actorId, ParryWindow::Parry);
			else if (_stricmp(buf, "Parry_stop") == 0)    OnParryWindowClose(actorId);
			else if (_stricmp(buf, "FH_Dodge") == 0)      OnDodge(actorId);
			else if (_stricmp(buf, "Layer_2") == 0)       StartLayer(actorId);
			else if (_stricmp(buf, "OnHit_T") == 0)       ArmHitCombo(actorId);
			else if (_stricmp(buf, "SlowTimeF_on") == 0)  { if (actorId == 0x14) StartHitStop(); }
			else if (_stricmp(buf, "SlowTimeF_off") == 0) { if (actorId == 0x14) StopHitStop(); }
			// Strike sound macros (LE 1.x PIE.$Shield_Hit / PIE.$Fist_Hit)
			else if (_stricmp(buf, "Shield_Hit") == 0)    ArmStrike(actorId, true);
			else if (_stricmp(buf, "Fist_Hit") == 0)      ArmStrike(actorId, false);
			// Visual glow / dust macros
			else if (_stricmp(buf, "FHFX") == 0 && cfg.glowEffects && host.castSpell)       host.castSpell(actorId, actorId, Forms::kSpell_FXWeapon);
			else if ((_stricmp(buf, "FHFX_Body") == 0 || _stricmp(buf, "FHFX_Foot_R") == 0 || _stricmp(buf, "FHFX_Foot_L") == 0 || _stricmp(buf, "FHFX_LHand") == 0) && cfg.glowEffects && host.castSpell)
				host.castSpell(actorId, actorId, Forms::kSpell_FXBody);
			else if (_stricmp(buf, "FHFX_Shield") == 0 && cfg.glowEffects)   StartTimed(actorId, TimedState::Ability, Forms::kSpell_FXShield, 0.80f);
			else if (_stricmp(buf, "FMelee_Dust") == 0 && cfg.dustEffects && host.castSpell) host.castSpell(actorId, actorId, Forms::kSpell_ForwardDust);
			else if (_stricmp(buf, "FMelee_GDust") == 0 && cfg.dustEffects)  StartTimed(actorId, TimedState::Ability, Forms::kSpell_GroundDust, 3.00f);
			else if (_stricmp(buf, "FMelee_GDust2") == 0 && cfg.dustEffects) StartTimed(actorId, TimedState::Ability, Forms::kSpell_GroundDust2, 3.00f);
		}

		// ---- Per-frame update (dt in game seconds) ----
		void Update(float dt)
		{
			// HitStop uses real wall-clock ms so slow-mo never stretches itself
			if (hitStopActive)
			{
				const DWORD elapsedMs = GetTickCount() - hitStopBeganMs;
				if (elapsedMs >= (DWORD)(hitStopSeconds * 1000.0f))
					StopHitStop();
			}
			if (!cfg.enabled) return;

			// Parry timelines
			for (size_t i = 0; i < parries.size(); )
			{
				auto & s = parries[i];
				if (host.isAlive && !host.isAlive(s.actorId))
				{
					RestoreParry(s);
					parries.erase(parries.begin() + i);
					continue;
				}
				if (s.clock >= 0.0f)
				{
					s.clock += dt;
					if (s.staminaTicks > 0)
					{
						s.staminaTimer -= dt;
						if (s.staminaTimer <= 0.0f)
						{
							if (host.modStamina) host.modStamina(s.actorId, 20.0f);
							--s.staminaTicks;
							s.staminaTimer += 0.5f;
						}
					}
					if (s.ripostePending && s.clock >= 0.1f)
					{
						s.ripostePending = false;
						if (host.notifyGraph) host.notifyGraph(s.actorId, "attackPowerStartInPlace");
					}
					const float prot = s.counter ? 1.5f : 1.4f;
					if (!s.protectionEnded && s.clock >= prot)
					{
						s.protectionEnded = true;
						EndDamage(s);
						if (s.window == ParryWindow::Closed) EndGuard(s);
					}
					if (s.clock >= prot + 0.1f)
					{
						SetParryHitVar(s.actorId, 0);
						s.parryHitVal = 0;
						s.clock = -1.0f;
					}
				}
				if (s.window == ParryWindow::Closed && s.clock < 0.0f && !s.guarded && !s.immunitySpell && !s.damageSpell)
					parries.erase(parries.begin() + i);
				else
					++i;
			}

			// Armed swings
			for (size_t i = 0; i < armed.size(); )
			{
				armed[i].left -= dt;
				if (armed[i].left <= 0.0f) armed.erase(armed.begin() + i);
				else ++i;
			}

			// Follow-up windows
			for (size_t i = 0; i < followUps.size(); )
			{
				followUps[i].left -= dt;
				if (followUps[i].left <= 0.0f)
				{
					if (followUps[i].written) SetFollowUpVar(followUps[i].actorId, false);
					followUps.erase(followUps.begin() + i);
				}
				else ++i;
			}

			// HitCombo windows
			for (size_t i = 0; i < hitCombos.size(); )
			{
				auto & h = hitCombos[i];
				if (h.armed > 0.0f) h.armed -= dt;
				if (h.open > 0.0f)
				{
					h.open -= dt;
					if (h.open <= 0.0f && h.written)
					{
						h.written = false;
						if (host.setGraphBool) host.setGraphBool(h.actorId, Forms::kVar_HitCombo, false);
					}
				}
				if (h.armed <= 0.0f && h.open <= 0.0f) hitCombos.erase(hitCombos.begin() + i);
				else ++i;
			}

			// Timed abilities / ghost
			for (size_t i = 0; i < timed.size(); )
			{
				timed[i].left -= dt;
				if (timed[i].left <= 0.0f)
				{
					if (timed[i].kind == TimedState::Ability && host.removeSpell) host.removeSpell(timed[i].actorId, timed[i].spellId);
					else if (timed[i].kind == TimedState::Ghost && host.setGhost) host.setGhost(timed[i].actorId, false);
					timed.erase(timed.begin() + i);
				}
				else ++i;
			}

			// StrikeSound marks
			for (size_t i = 0; i < strikes.size(); )
			{
				strikes[i].left -= dt;
				if (strikes[i].left <= 0.0f) strikes.erase(strikes.begin() + i);
				else ++i;
			}

			// Dodge timer
			if (dodgeActive > 0.0f)
			{
				dodgeActive -= dt;
				if (dodgeActive <= 0.0f) dodgeTarget = 0;
			}

			// FollowUpLock (player 3rd person body turn)
			if (lockTargetId)
			{
				lockWindow -= dt;
				if (lockElapsed >= 0.0f)
				{
					lockElapsed += dt;
					if (lockElapsed > 2.0f || !host.turnPlayerToward || !host.turnPlayerToward(lockTargetId, dt, 12.0f))
						lockElapsed = -1.0f;
				}
				if (lockElapsed < 0.0f && lockWindow <= 0.0f)
					lockTargetId = 0;
			}
		}

		void Reset()
		{
			StopHitStop();
			for (auto & s : parries) RestoreParry(s);
			parries.clear();
			armed.clear();
			for (auto & f : followUps) if (f.written) SetFollowUpVar(f.actorId, false);
			followUps.clear();
			for (auto & h : hitCombos) if (h.written && host.setGraphBool) host.setGraphBool(h.actorId, Forms::kVar_HitCombo, false);
			hitCombos.clear();
			for (auto & t : timed)
			{
				if (t.kind == TimedState::Ability && host.removeSpell) host.removeSpell(t.actorId, t.spellId);
				else if (t.kind == TimedState::Ghost && host.setGhost) host.setGhost(t.actorId, false);
			}
			timed.clear();
			for (auto id : layered)
			{
				if (host.setGraphBool) host.setGraphBool(id, Forms::kVar_Layer2, false);
				if (host.removeSpell) host.removeSpell(id, Forms::kSpell_Layer2);
			}
			layered.clear();
			strikes.clear();
			dodgeActive = 0.0f; dodgeTarget = 0;
			lockTargetId = 0; lockWindow = 0.0f; lockElapsed = -1.0f;
		}
	};
}
