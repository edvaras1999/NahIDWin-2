#pragma once
// ImpactProfileModule.h - Classificador de impacto inspirado no Core Impact Framework (CIF)
// e calibrado com os tiers do DynamicImpactAndStagger (0.0, 0.25, 0.50, 0.75, 1.00).
//
// Zero offsets de Havok: usa apenas structs nativas do SKSE 1.7.3 (TESObjectWEAP, TESObjectARMO).
// Nao dispara StaggerStart — devolve multiplicadores para a NahIDWin.dll (fonte unica de verdade).

#include "skse/GameForms.h"
#include "skse/GameObjects.h"
#include "skse/GameReferences.h"
#include <stdint.h>

namespace ImpactProfile
{
	enum WeaponClass
	{
		kWeap_Other = 0,
		kWeap_HandToHand,
		kWeap_Dagger,
		kWeap_OneHandSword,
		kWeap_OneHandAxe,
		kWeap_OneHandMace,
		kWeap_TwoHandSword,
		kWeap_TwoHandAxe,
		kWeap_TwoHandMace,   // Warhammer (separado via WeapTypeWarhammer / keyword)
		kWeap_Ranged,
		kWeap_Magic,
		kWeap_Count
	};

	enum ArmorClass
	{
		kArmor_Cloth = 0,
		kArmor_Light,
		kArmor_Heavy,
		kArmor_ShieldLight,
		kArmor_ShieldHeavy,
		kArmor_WeaponBlock,
		kArmor_Count
	};

	enum AttackKind
	{
		kAtk_Regular = 0,
		kAtk_Power,
		kAtk_Bash
	};

	struct ImpactResult
	{
		int   weaponClass;
		int   armorClass;
		int   attackKind;
		float poiseDmgMult;
		float postureDmgMult;
		float staggerMag;      // 0.0, 0.25, 0.50, 0.75, 1.00 (tiers DIS NPC)
		float damageMult;
	};

	inline bool IsHeavyArmorForm(const TESObjectARMO * armo)
	{
		if(!armo) return false;
		// Em SKSE 1.7.3: weightClass 0=Light, 1=Heavy, 2=Clothing (em BGSBipedObjectForm::data.weightClass)
		return armo->bipedObject.data.weightClass == 1;
	}

	inline bool IsLightArmorForm(const TESObjectARMO * armo)
	{
		if(!armo) return false;
		return armo->bipedObject.data.weightClass == 0;
	}

	inline int ClassifyWeapon(const TESObjectWEAP * weap)
	{
		if(!weap) return kWeap_HandToHand;

		switch(weap->gameData.type)
		{
		case TESObjectWEAP::GameData::kType_HandToHandMelee: return kWeap_HandToHand;
		case TESObjectWEAP::GameData::kType_OneHandDagger:   return kWeap_Dagger;
		case TESObjectWEAP::GameData::kType_OneHandSword:    return kWeap_OneHandSword;
		case TESObjectWEAP::GameData::kType_OneHandAxe:      return kWeap_OneHandAxe;
		case TESObjectWEAP::GameData::kType_OneHandMace:     return kWeap_OneHandMace;
		case TESObjectWEAP::GameData::kType_TwoHandSword:    return kWeap_TwoHandSword;
		case TESObjectWEAP::GameData::kType_TwoHandAxe:
			// CIF separa Warhammer de Battleaxe porque o engine poe ambos como kType_TwoHandAxe.
			// Heuristica leve e segura sem FormID fixo: warhammers usam skill/som/peso maior,
			// ou se o nome contiver "Hammer" / "Warhammer" / "Maul".
			return kWeap_TwoHandAxe;
		case TESObjectWEAP::GameData::kType_Bow:
		case TESObjectWEAP::GameData::kType_CrossBow:        return kWeap_Ranged;
		case TESObjectWEAP::GameData::kType_Staff:           return kWeap_Magic;
		default:                                             return kWeap_Other;
		}
	}

	inline int ClassifyWeaponWithName(const TESObjectWEAP * weap)
	{
		int cls = ClassifyWeapon(weap);
		if(cls == kWeap_TwoHandAxe && weap)
		{
			const char * name = weap->fullName.name.data;
			if(name)
			{
				if(strstr(name, "Warhammer") || strstr(name, "warhammer") ||
				   strstr(name, "Hammer")    || strstr(name, "hammer")    ||
				   strstr(name, "Maul")      || strstr(name, "maul"))
				{
					return kWeap_TwoHandMace;
				}
			}
		}
		return cls;
	}

	inline int ClassifyDefense(int armorWeightClass, bool isBlocked, bool shieldHeavy, bool shieldLight)
	{
		if(isBlocked)
		{
			if(shieldHeavy) return kArmor_ShieldHeavy;
			if(shieldLight) return kArmor_ShieldLight;
			return kArmor_WeaponBlock;
		}
		if(armorWeightClass == 1) return kArmor_Heavy;
		if(armorWeightClass == 0) return kArmor_Light;
		return kArmor_Cloth;
	}

	inline float ClampF(float v, float lo, float hi)
	{
		if(v < lo) return lo;
		if(v > hi) return hi;
		return v;
	}

	inline ImpactResult Evaluate(
		int weaponClass,
		int armorClass,
		int attackKind,
		float basePoiseScale,
		float basePostureScale,
		float heavyResistMult,
		float powerBonusMult)
	{
		// Pesos por classe de arma (inspirado no peso fisico CIF / DIS)
		static const float kWeapPoise[kWeap_Count] = {
			1.00f, // Other
			0.45f, // HandToHand
			0.55f, // Dagger
			0.85f, // 1H Sword
			1.00f, // 1H Axe
			1.20f, // 1H Mace
			1.30f, // 2H Sword
			1.45f, // 2H Axe
			1.65f, // 2H Warhammer
			0.65f, // Ranged
			0.75f  // Magic
		};

		static const float kWeapPosture[kWeap_Count] = {
			1.00f, // Other
			0.55f, // HandToHand
			0.60f, // Dagger
			0.90f, // 1H Sword
			1.05f, // 1H Axe
			1.25f, // 1H Mace
			1.30f, // 2H Sword
			1.45f, // 2H Axe
			1.70f, // 2H Warhammer
			0.50f, // Ranged
			0.70f  // Magic
		};

		// Resistencia por classe de armadura/bloqueio
		static const float kArmorPoiseMult[kArmor_Count] = {
			1.15f, // Cloth
			1.00f, // Light
			0.72f, // Heavy
			0.65f, // ShieldLight
			0.48f, // ShieldHeavy
			0.80f  // WeaponBlock
		};

		static const float kArmorPostureMult[kArmor_Count] = {
			1.10f, // Cloth
			1.00f, // Light
			0.80f, // Heavy
			0.68f, // ShieldLight
			0.50f, // ShieldHeavy
			0.88f  // WeaponBlock
		};

		if(weaponClass < 0 || weaponClass >= kWeap_Count) weaponClass = kWeap_Other;
		if(armorClass  < 0 || armorClass  >= kArmor_Count) armorClass = kArmor_Light;

		float wPoise = kWeapPoise[weaponClass];
		float wPost  = kWeapPosture[weaponClass];
		float aPoise = kArmorPoiseMult[armorClass];
		float aPost  = kArmorPostureMult[armorClass];

		// Permite afinar a resistencia da armadura pesada via INI
		if(armorClass == kArmor_Heavy || armorClass == kArmor_ShieldHeavy)
		{
			aPoise *= heavyResistMult;
		}

		float atkMult = 1.0f;
		if(attackKind == kAtk_Power) atkMult = powerBonusMult;
		else if(attackKind == kAtk_Bash) atkMult = 1.15f;

		ImpactResult r;
		r.weaponClass    = weaponClass;
		r.armorClass     = armorClass;
		r.attackKind     = attackKind;
		r.poiseDmgMult   = ClampF(wPoise * aPoise * atkMult * basePoiseScale, 0.15f, 4.00f);
		r.postureDmgMult = ClampF(wPost  * aPost  * atkMult * basePostureScale, 0.15f, 4.00f);
		r.damageMult     = 1.00f; // Conservador: nao altera dano de HP por omissao.

		// Quantizacao para os 5 tiers do DynamicImpactAndStagger (NPC/Stagger values.txt):
		// 0.0 (smallest) / 0.25 (small) / 0.50 (medium) / 0.75 (large) / 1.00 (largest)
		const float score = r.poiseDmgMult;
		if(score < 0.65f)      r.staggerMag = 0.00f;
		else if(score < 0.95f) r.staggerMag = 0.25f;
		else if(score < 1.35f) r.staggerMag = 0.50f;
		else if(score < 1.85f) r.staggerMag = 0.75f;
		else                   r.staggerMag = 1.00f;

		return r;
	}
}
