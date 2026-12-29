#pragma once

#include <windows.h>
#include <cmath>
#include <cstdint>

// Pure-math spacing, attacker hit-pushback, and directional MCO distance helpers
// adapted from CombatSpacing v1.0.4 (SE/AE) for Skyrim LE 1.9.32.0 (SKSE 1.7.3).
// Zero SE/AE offsets, zero CommonLibSSE-NG or SafetyHook dependencies.
namespace CombatSpacingCompat
{
	inline float ClampF(float v, float lo, float hi)
	{
		if(v < lo) return lo;
		if(v > hi) return hi;
		return v;
	}

	// -------------------------------------------------------------------------
	// 1. Directional Input Sampling & Multipliers (MCO LE compatible)
	// -------------------------------------------------------------------------
	enum DirKind
	{
		kDirNeutral  = 0,
		kDirForward  = 1,
		kDirSide     = 2,
		kDirBackward = 3
	};

	struct DirMultipliers
	{
		float forward;
		float neutral;
		float side;
		float backward;
	};

	inline DirKind SamplePlayerDirection()
	{
		const bool w = (GetAsyncKeyState('W') & 0x8000) != 0 || (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
		const bool s = (GetAsyncKeyState('S') & 0x8000) != 0 || (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
		const bool a = (GetAsyncKeyState('A') & 0x8000) != 0 || (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
		const bool d = (GetAsyncKeyState('D') & 0x8000) != 0 || (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
		if(s && !w) return kDirBackward; // backward diagonal counts as backward
		if(w && !s) return kDirForward;
		if((a || d) && !(a && d)) return kDirSide;
		return kDirNeutral;
	}

	inline float ComputeDirectionalMult(DirKind dir, const DirMultipliers & m)
	{
		switch(dir)
		{
			case kDirForward:  return m.forward;
			case kDirSide:     return m.side;
			case kDirBackward: return m.backward;
			default:           return m.neutral;
		}
	}

	// -------------------------------------------------------------------------
	// 2. Proximity Falloff & Body-Size Pushback Math (from MotionMath.h)
	// -------------------------------------------------------------------------
	inline float ComputeProximityPushbackFactor(
		float horizDist,
		float minCloseDist,
		float maxTriggerDist,
		float farEdgeMinRatio,
		float falloffExponent,
		bool  scaleByProximity)
	{
		if(maxTriggerDist <= 0.0f) return 1.0f;
		if(!std::isfinite(horizDist) || horizDist > maxTriggerDist) return 0.0f;
		if(!scaleByProximity) return 1.0f;

		const float minClose = ClampF(std::isfinite(minCloseDist) ? minCloseDist : 100.0f, 0.0f, maxTriggerDist);
		const float farMin   = ClampF(std::isfinite(farEdgeMinRatio) ? farEdgeMinRatio : 0.0f, 0.0f, 1.0f);
		const float expVal   = ClampF(std::isfinite(falloffExponent) ? falloffExponent : 1.50f, 0.25f, 6.0f);

		if(horizDist <= minClose || maxTriggerDist <= minClose + 1e-3f) return 1.0f;
		const float t = ClampF((horizDist - minClose) / (maxTriggerDist - minClose), 0.0f, 1.0f);
		const float curved = powf(1.0f - t, expVal);
		return ClampF(farMin + (1.0f - farMin) * curved, farMin, 1.0f);
	}

	inline float ComputeEffectiveBodySize(std::uint32_t raceSize, float actorScale, float raceHeight, float baseMass)
	{
		float raceTier = 1.00f;
		switch(raceSize)
		{
			case 0u: raceTier = 0.72f; break; // Small
			case 1u: raceTier = 1.00f; break; // Medium
			case 2u: raceTier = 1.55f; break; // Large
			default: raceTier = 2.80f; break; // ExtraLarge
		}
		const float scale  = (std::isfinite(actorScale) && actorScale > 0.05f) ? ClampF(actorScale, 0.35f, 5.0f) : 1.0f;
		const float height = (std::isfinite(raceHeight) && raceHeight > 0.05f) ? ClampF(raceHeight, 0.50f, 3.0f) : 1.0f;
		const float mass   = (std::isfinite(baseMass)   && baseMass   > 0.05f) ? ClampF(baseMass,   0.20f, 25.0f) : 1.0f;
		const float massFactor = ClampF(powf(mass, 1.0f / 3.0f), 0.65f, 2.50f);
		return ClampF(raceTier * scale * height * massFactor, 0.35f, 12.0f);
	}

	inline float ComputeBodySizePushbackFactor(
		float effectiveSize,
		bool  scaleBySize,
		float exponent,
		float maxCutoff,
		float smallMaxMult)
	{
		if(!scaleBySize) return 1.0f;
		const float sz = std::isfinite(effectiveSize) ? (effectiveSize < 0.35f ? 0.35f : effectiveSize) : 1.0f;
		const float cutoff = std::isfinite(maxCutoff) ? maxCutoff : 2.50f;
		if(cutoff > 0.0f && sz >= cutoff) return 0.0f;
		const float expVal = ClampF(std::isfinite(exponent) ? exponent : 2.0f, 0.0f, 5.0f);
		const float maxM   = ClampF(std::isfinite(smallMaxMult) ? smallMaxMult : 1.50f, 1.0f, 2.5f);
		const float f = powf(1.0f / sz, expVal);
		return ClampF(std::isfinite(f) ? f : 1.0f, 0.0f, maxM);
	}

	inline float ComputeHitPushbackTotalDistance(
		float baseDistance,
		float proximityFactor,
		float bodySizeFactor,
		bool  isBlocked,
		float blockedMult,
		bool  isPowerAttack,
		float powerAttackMult)
	{
		if(baseDistance <= 0.0f || proximityFactor <= 0.0f || bodySizeFactor <= 0.0f) return 0.0f;
		float dist = baseDistance * proximityFactor * bodySizeFactor;
		if(isBlocked) dist *= (blockedMult > 0.0f ? blockedMult : 0.0f);
		if(isPowerAttack) dist *= (powerAttackMult > 0.0f ? powerAttackMult : 0.0f);
		if(!std::isfinite(dist) || dist <= 0.0f) return 0.0f;
		return ClampF(dist, 0.0f, 120.0f);
	}

	// -------------------------------------------------------------------------
	// 3. Soft Approach Stop (MotionMath.h)
	// -------------------------------------------------------------------------
	inline float ComputeApproachStopTargetScale(float effectiveSize, std::uint32_t raceSize, bool scaleBySize, bool ignoreExtraLarge)
	{
		if(ignoreExtraLarge && raceSize >= 3u) return 0.0f;
		if(!scaleBySize) return 1.0f;
		const float sz = std::isfinite(effectiveSize) ? (effectiveSize < 0.35f ? 0.35f : effectiveSize) : 1.0f;
		const float maxScale = (raceSize >= 3u) ? 1.60f : 1.35f;
		return ClampF(sqrtf(sz), 0.70f, maxScale);
	}

	inline float ComputeApproachCorrection(float horizDist, float minSpacing, float softZone, float strength)
	{
		if(!std::isfinite(horizDist) || !std::isfinite(minSpacing) || minSpacing <= 0.0f) return 0.0f;
		const float str = ClampF(strength, 0.0f, 1.0f);
		if(str <= 0.0f || horizDist >= minSpacing + softZone) return 0.0f;
		if(horizDist <= minSpacing) return (minSpacing - horizDist) * str * 0.25f;
		if(softZone <= 1e-3f) return 0.0f;
		const float t = ClampF((horizDist - minSpacing) / softZone, 0.0f, 1.0f);
		return (1.0f - t) * str * 2.5f;
	}

	// -------------------------------------------------------------------------
	// 4. Per-Attacker Pushback Queue & Cooldown Table (zero heap allocation)
	// -------------------------------------------------------------------------
	struct CooldownSlot
	{
		std::uint32_t actorId;
		DWORD         lastTick;
	};

	struct PushJob
	{
		std::uint32_t actorId;
		float         dirX;
		float         dirY;
		float         remaining;
		float         totalDurMs;
		DWORD         lastTick;
	};

	struct State
	{
		CooldownSlot cooldowns[24];
		PushJob      jobs[12];
		DirKind      lastPlayerDir;
		float        lastPlayerMult;
	};

	inline State & St()
	{
		static State s = {};
		return s;
	}

	inline void ResetAll()
	{
		State & s = St();
		memset(&s, 0, sizeof(s));
		s.lastPlayerMult = 1.0f;
	}

	inline bool CanTriggerPushback(std::uint32_t actorId, DWORD now, DWORD cooldownMs)
	{
		if(!actorId) return false;
		State & s = St();
		int freeSlot = 0;
		for(int i = 0; i < 24; i++)
		{
			if(s.cooldowns[i].actorId == actorId)
			{
				if((DWORD)(now - s.cooldowns[i].lastTick) < cooldownMs) return false;
				s.cooldowns[i].lastTick = now;
				return true;
			}
			if(s.cooldowns[i].lastTick < s.cooldowns[freeSlot].lastTick) freeSlot = i;
		}
		s.cooldowns[freeSlot].actorId = actorId;
		s.cooldowns[freeSlot].lastTick = now;
		return true;
	}

	inline void QueuePushback(std::uint32_t actorId, float dirX, float dirY, float dist, float durMs, DWORD now)
	{
		if(!actorId || dist < 1.0f || durMs < 16.0f) return;
		const float len = sqrtf(dirX * dirX + dirY * dirY);
		if(len <= 1e-4f) return;
		State & s = St();
		int slot = 0;
		for(int i = 0; i < 12; i++)
		{
			if(s.jobs[i].actorId == actorId || s.jobs[i].actorId == 0) { slot = i; break; }
			if(s.jobs[i].lastTick < s.jobs[slot].lastTick) slot = i;
		}
		s.jobs[slot].actorId    = actorId;
		s.jobs[slot].dirX       = dirX / len;
		s.jobs[slot].dirY       = dirY / len;
		s.jobs[slot].remaining  = dist;
		s.jobs[slot].totalDurMs = durMs;
		s.jobs[slot].lastTick   = now;
	}
}
