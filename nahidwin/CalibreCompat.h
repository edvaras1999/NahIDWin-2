#pragma once

#include <windows.h>
#include <cmath>
#include <cstdint>

// Pure-math combat helpers adapted from Calibre - A Combat Overhaul (SE/AE)
// for Skyrim LE 1.9.32.0 (SKSE 1.7.3, Win32 x86). Zero SE/AE offsets or deps.
namespace CalibreCompat
{
	// -------------------------------------------------------------------------
	// 1. Melee Attack Tickets (GroupCombatMath.h)
	// -------------------------------------------------------------------------
	struct TicketSlot
	{
		std::uint32_t attackerId;
		int           cost;
		DWORD         expiresAt;
	};

	struct TicketPool
	{
		int        capacity;
		TicketSlot slots[16];
	};

	inline TicketPool & MeleePool()
	{
		static TicketPool p = { 100, {} };
		return p;
	}

	inline bool IsInRearBlindWedge(float fwdX, float fwdY, float toAtkX, float toAtkY)
	{
		const float fl = sqrtf(fwdX * fwdX + fwdY * fwdY);
		const float dl = sqrtf(toAtkX * toAtkX + toAtkY * toAtkY);
		if(fl <= 1e-4f || dl <= 1e-4f) return false;
		const float dot = (fwdX * toAtkX + fwdY * toAtkY) / (fl * dl);
		return dot < -0.8660254f; // > 150 deg off target forward (60 deg rear wedge)
	}

	inline bool TryAcquireMeleeTicket(std::uint32_t attackerId, bool isRearFlanker, DWORD now, int leaseMs = 1800, int frontCost = 60, int backCost = 40)
	{
		if(!attackerId) return false;
		TicketPool & p = MeleePool();
		int used = 0;
		int freeIdx = -1;
		for(int i = 0; i < 16; ++i)
		{
			if(p.slots[i].attackerId != 0 && (LONG)(now - p.slots[i].expiresAt) >= 0)
			{
				p.slots[i].attackerId = 0;
				p.slots[i].cost = 0;
				p.slots[i].expiresAt = 0;
			}
			if(p.slots[i].attackerId == attackerId)
			{
				p.slots[i].expiresAt = now + (DWORD)(leaseMs > 100 ? leaseMs : 100);
				return true;
			}
			if(p.slots[i].attackerId != 0) used += p.slots[i].cost;
			else if(freeIdx < 0) freeIdx = i;
		}
		const int cost = isRearFlanker ? backCost : frontCost;
		if(freeIdx < 0 || used + cost > p.capacity) return false;
		p.slots[freeIdx].attackerId = attackerId;
		p.slots[freeIdx].cost = cost;
		p.slots[freeIdx].expiresAt = now + (DWORD)(leaseMs > 100 ? leaseMs : 100);
		return true;
	}

	inline void ReleaseMeleeTicket(std::uint32_t attackerId)
	{
		if(!attackerId) return;
		TicketPool & p = MeleePool();
		for(int i = 0; i < 16; ++i)
		{
			if(p.slots[i].attackerId == attackerId)
			{
				p.slots[i].attackerId = 0;
				p.slots[i].cost = 0;
				p.slots[i].expiresAt = 0;
			}
		}
	}

	// -------------------------------------------------------------------------
	// 2. Ranged Volley / Gag Order (GroupVolleyGagMath.h)
	// -------------------------------------------------------------------------
	struct VolleyState
	{
		std::uint32_t activeShooter;
		DWORD         expiresAt;
	};

	inline VolleyState & RangedVolley()
	{
		static VolleyState v = { 0, 0 };
		return v;
	}

	inline bool TryAcquireRangedVolley(std::uint32_t shooterId, DWORD now, int windowMs = 1200)
	{
		if(!shooterId) return false;
		VolleyState & v = RangedVolley();
		if(v.activeShooter != 0 && (LONG)(now - v.expiresAt) >= 0)
			v.activeShooter = 0;
		if(v.activeShooter == 0 || v.activeShooter == shooterId)
		{
			v.activeShooter = shooterId;
			v.expiresAt = now + (DWORD)(windowMs > 200 ? windowMs : 200);
			return true;
		}
		return false;
	}

	// -------------------------------------------------------------------------
	// 3. Magic & Elemental Soft-Cap (MagicMath.h)
	// -------------------------------------------------------------------------
	inline float ComputeHyperbolicAbsorbFraction(float rawAbsorbPct, float softKneePct = 40.0f, float maxPct = 75.0f)
	{
		if(rawAbsorbPct <= 0.0f || maxPct <= 0.0f) return 0.0f;
		const float maxC = (maxPct > 99.0f) ? 99.0f : maxPct;
		const float knee = (softKneePct < 0.0f) ? 0.0f : ((softKneePct > maxC) ? maxC : softKneePct);
		if(rawAbsorbPct <= knee) return rawAbsorbPct * 0.01f;
		const float h = (maxC - knee) * 0.01f;
		if(h <= 1e-6f) return knee * 0.01f;
		const float excess = (rawAbsorbPct - knee) * 0.01f;
		return (knee * 0.01f) + (h * excess) / (h + excess);
	}

	inline float ComputeElementalSoftCapMult(float vanillaMult, float softKnee = 0.65f, float hardCap = 0.85f)
	{
		if(vanillaMult >= 1.0f) return vanillaMult;
		const float clamped = (vanillaMult < 0.0f) ? 0.0f : vanillaMult;
		const float mit = 1.0f - clamped;
		const float cap = (hardCap < 0.05f) ? 0.05f : ((hardCap > 0.99f) ? 0.99f : hardCap);
		const float knee = (softKnee < 0.0f) ? 0.0f : ((softKnee > cap) ? cap : softKnee);
		if(mit <= knee) return clamped;
		const float headroom = cap - knee;
		if(headroom <= 1e-6f) return 1.0f - knee;
		const float excess = mit - knee;
		const float effMit = knee + (headroom * excess) / (headroom + excess);
		const float out = 1.0f - effMit;
		const float minMult = 1.0f - cap;
		return (out < minMult) ? minMult : ((out > 1.0f) ? 1.0f : out);
	}

	// -------------------------------------------------------------------------
	// 4. Punish Windows (CalibrePunishWindows)
	// -------------------------------------------------------------------------
	struct PunishSlot
	{
		std::uint32_t victimId;
		DWORD         until;
	};

	inline PunishSlot * PunishSlots()
	{
		static PunishSlot s[16] = {};
		return s;
	}

	inline void MarkPunishWindow(std::uint32_t victimId, DWORD now, int windowMs = 2500)
	{
		if(!victimId) return;
		PunishSlot * s = PunishSlots();
		int pick = 0;
		for(int i = 0; i < 16; ++i)
		{
			if(s[i].victimId == victimId) { pick = i; break; }
			if(s[i].victimId == 0 || (LONG)(now - s[i].until) >= 0) { pick = i; break; }
			if((LONG)(s[i].until - s[pick].until) < 0) pick = i;
		}
		s[pick].victimId = victimId;
		s[pick].until = now + (DWORD)(windowMs > 200 ? windowMs : 200);
	}

	inline bool IsInPunishWindow(std::uint32_t victimId, DWORD now)
	{
		if(!victimId) return false;
		PunishSlot * s = PunishSlots();
		for(int i = 0; i < 16; ++i)
		{
			if(s[i].victimId == victimId)
				return (LONG)(now - s[i].until) < 0;
		}
		return false;
	}

	inline float GetPunishBonusMult(std::uint32_t victimId, DWORD now, float bonusMult = 1.25f)
	{
		return IsInPunishWindow(victimId, now) ? bonusMult : 1.0f;
	}

	inline void ResetAll()
	{
		TicketPool & p = MeleePool();
		for(int i = 0; i < 16; ++i) { p.slots[i].attackerId = 0; p.slots[i].cost = 0; p.slots[i].expiresAt = 0; }
		VolleyState & v = RangedVolley();
		v.activeShooter = 0; v.expiresAt = 0;
		PunishSlot * s = PunishSlots();
		for(int i = 0; i < 16; ++i) { s[i].victimId = 0; s[i].until = 0; }
	}
}
