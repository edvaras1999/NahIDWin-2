#pragma once

// KHA-OS Nordic 6.1 native settings integration (KHAOS_QuerySettingsV1).
// All reads come strictly from an in-memory cache (zero disk I/O in Read()).
// The 7 Kocho passive toggles are intentionally omitted from the UI.

#include "KhaosIntegrator.h"
#include "KhaosHost.h"
#include <math.h>

namespace KhaosSettingsV1
{
	enum Id : unsigned
	{
		// Tab 0: General
		ID_LANG = 0,
		ID_MOD_ENABLED,
		ID_PROFILE,
		ID_MANAGE_PLAYER_DMG,
		ID_PLAYER_DMG_PCT,
		ID_MANAGE_NPC_DMG,
		ID_NPC_DMG_PCT,
		ID_EXEC_STYLE,
		ID_EXECUTE_KEY,
		ID_ACT_RECOVER,

		// Tab 1: Parry / Block
		ID_PARRY_ENABLED,
		ID_PARRY_WINDOW_MS,
		ID_PARRY_PERFECT_MS,
		ID_PARRY_ATTACKER_STAGGER,
		ID_PARRY_BASH_COUNTER,
		ID_PARRY_BASH_WINDOW_MS,
		ID_PARRY_STAMINA_RECOVER,
		ID_PARRY_NATIVE_SOUND,
		ID_PARRY_EFFECTS,
		ID_PARRY_FX_STYLE,

		ID_NPC_PARRY_ENABLED,
		ID_NPC_PARRY_CHANCE,
		ID_NPC_PARRY_PERFECT_MS,
		ID_NPC_PARRY_NORMAL_MS,
		ID_NPC_PARRY_REACTIVE,
		ID_NPC_PARRY_REACTIVE_CHANCE,

		ID_DEFLECT_ENABLED,
		ID_DEFLECT_RECAST,
		ID_DEFLECT_ALL_TYPES,
		ID_DEFLECT_DISPEL,
		ID_DEFLECT_REFLECT_PCT,

		ID_SLOWMO_PARRY_ENABLED,
		ID_SLOWMO_PARRY_MULT,
		ID_SLOWMO_PARRY_MS,

		ID_PDODGE_ENABLED,
		ID_PDODGE_MULT,
		ID_PDODGE_MS,
		ID_PDODGE_WINDOW_MS,
		ID_PDODGE_IFRAMES,
		ID_PDODGE_COOLDOWN_MS,
		ID_ACT_BIND_DODGE,

		// Tab 2: Poise / Posture
		ID_POISE_PLAYER,
		ID_POISE_NPC,
		ID_POSTURE_ENABLED,
		ID_POSTURE_DIFFICULTY,
		ID_GUARDBREAK_DMG_MULT,
		ID_POISE_MAX_SCALE_PLAYER,
		ID_POSTURE_BLEEDOUT_SEC,

		ID_RESIST_MANAGE,
		ID_RESIST_MAX_MAGIC,
		ID_RESIST_MAX_ARMOR,
		ID_RESIST_SHIELD_BASE,
		ID_RESIST_WEAPON_BASE,
		ID_RESIST_BLOCK_MAX,

		// Tab 3: Stamina
		ID_STAMINA_ENABLED,
		ID_STAMINA_OWN_REGEN,
		ID_STAMINA_PLAYER_RATE,
		ID_STAMINA_REGEN_NEUTRAL,
		ID_STAMINA_REGEN_BLOCK,
		ID_STAMINA_POST_ATTACK_MS,

		ID_STAMINA_WEIGHT_COST,
		ID_STAMINA_SWING_BASE,
		ID_STAMINA_SWING_PER_WT,
		ID_STAMINA_POWER_MULT,
		ID_STAMINA_BASH_WT_MULT,

		ID_BOW_ENABLED,
		ID_BOW_DRAW_COST,
		ID_BOW_CHARGE_DELAY_MS,
		ID_BOW_DRAIN_PER_SEC,
		ID_BOW_MAX_DMG_MULT,

		ID_ENGINE_COST_HOOK,
		ID_ENGINE_REGEN_HOOK,
		ID_STAMINA_NPC_SWING,
		ID_STAMINA_ZERO_VANILLA,

		// Tab 4: Advanced
		ID_STAGGER_MODE,
		ID_STAGGER_NOFALL_MAX,
		ID_BLOCK_REACT_EVENTS,
		ID_PARRY_NO_DAMAGE,
		ID_DEFLECT_REQUIRE_PARRY,
		ID_DIAG_ENABLED,
		ID_ACT_RESET,

		// Tab 5: Special
		ID_KOCHO_ENABLED,
		ID_KOCHO_AUTO_OVERDRIVE,
		ID_KOCHO_DMG_BONUS_PCT,

		ID_HUD_ENABLED,
		ID_ACT_EDIT_HUD,
		ID_HUD_PRESET,
		ID_HUD_POS_X,
		ID_HUD_POS_Y,
		ID_HUD_SCALE,
		ID_HUD_BG_TRANSPARENT,
		ID_HUD_SHOW_BORDER,

		ID_PERILOUS_ENABLED,
		ID_PERILOUS_CHANCE,
		ID_PERILOUS_BOSS_CHANCE,
		ID_PERILOUS_DMG_MULT,
		ID_PERILOUS_BOSS_DMG_MULT,
		ID_PERILOUS_POISE_MULT,
		ID_PERILOUS_GUARD_BREAK,
		ID_PERILOUS_POSTURE_MULT,
		ID_PERILOUS_SOUND,
		ID_PERILOUS_SLOWMO,
		ID_PERILOUS_SLOWMO_MULT,
		ID_PERILOUS_SLOWMO_MS,

		ID_TOTAL
	};

	struct Binding
	{
		unsigned id;
		const char * sec;
		const char * key;
		bool isFloat;
		float defV;
		float minV;
		float maxV;
	};

	static const Binding g_bindings[] = {
		// General
		{ ID_LANG,                    "Menu",          "Language",                      false, 0.0f,   0.0f,    2.0f },
		{ ID_MOD_ENABLED,             "Interruptores", "Mod",                           false, 1.0f,   0.0f,    1.0f },
		{ ID_PROFILE,                 "Difficulty",    "Profile",                       false, 1.0f,   0.0f,    2.0f },
		{ ID_MANAGE_PLAYER_DMG,       "Difficulty",    "ManagePlayerDamage",            false, 0.0f,   0.0f,    1.0f },
		{ ID_PLAYER_DMG_PCT,          "Difficulty",    "PlayerDamagePercent",           false, 100.0f, 1.0f,  500.0f },
		{ ID_MANAGE_NPC_DMG,          "Difficulty",    "ManageNpcDamage",               false, 0.0f,   0.0f,    1.0f },
		{ ID_NPC_DMG_PCT,             "Difficulty",    "NpcDamagePercent",              false, 100.0f, 1.0f,  500.0f },
		{ ID_EXEC_STYLE,              "Execution",     "Style",                         false, 0.0f,   0.0f,    2.0f },
		{ ID_EXECUTE_KEY,             "Interruptores", "ExecuteKey",                    false, 1.0f,   0.0f,    1.0f },

		// Parry / Block
		{ ID_PARRY_ENABLED,           "Interruptores", "Parry",                         false, 1.0f,   0.0f,    1.0f },
		{ ID_PARRY_WINDOW_MS,         "Parry",         "WindowMs",                      false, 1200.0f,100.0f,2000.0f },
		{ ID_PARRY_PERFECT_MS,        "Parry",         "PerfectWindowMs",               false, 150.0f, 50.0f, 400.0f },
		{ ID_PARRY_ATTACKER_STAGGER,  "Parry",         "AttackerStagger",               false, 0.0f,   0.0f,    1.0f },
		{ ID_PARRY_BASH_COUNTER,      "Parry",         "BashCounter",                   false, 1.0f,   0.0f,    1.0f },
		{ ID_PARRY_BASH_WINDOW_MS,    "Parry",         "BashCounterWindowMs",           false, 350.0f, 100.0f,800.0f },
		{ ID_PARRY_STAMINA_RECOVER,   "Parry",         "DefenderStaminaRecoverFraction",true,  0.30f,  0.0f,    1.0f },
		{ ID_PARRY_NATIVE_SOUND,      "Parry",         "NativeSound",                   false, 1.0f,   0.0f,    1.0f },
		{ ID_PARRY_EFFECTS,           "Parry",         "Effects",                       false, 1.0f,   0.0f,    1.0f },
		{ ID_PARRY_FX_STYLE,          "Parry",         "FxStyle",                       false, 1.0f,   0.0f,    1.0f },

		{ ID_NPC_PARRY_ENABLED,       "NpcParry",      "Enabled",                       false, 1.0f,   0.0f,    1.0f },
		{ ID_NPC_PARRY_CHANCE,        "NpcParry",      "ChancePercent",                 false, 30.0f,  0.0f,  100.0f },
		{ ID_NPC_PARRY_PERFECT_MS,    "NpcParry",      "PerfectWindowMs",               false, 100.0f, 50.0f, 300.0f },
		{ ID_NPC_PARRY_NORMAL_MS,     "NpcParry",      "NormalWindowMs",                false, 400.0f, 200.0f,800.0f },
		{ ID_NPC_PARRY_REACTIVE,      "NpcParry",      "ReactiveBlock",                 false, 1.0f,   0.0f,    1.0f },
		{ ID_NPC_PARRY_REACTIVE_CHANCE,"NpcParry",     "ReactiveChancePercent",         false, 35.0f,  0.0f,  100.0f },

		{ ID_DEFLECT_ENABLED,         "Interruptores", "Deflect",                       false, 1.0f,   0.0f,    1.0f },
		{ ID_DEFLECT_RECAST,          "Magic",         "DeflectRecast",                 false, 1.0f,   0.0f,    1.0f },
		{ ID_DEFLECT_ALL_TYPES,       "Magic",         "DeflectAllTypes",               false, 1.0f,   0.0f,    1.0f },
		{ ID_DEFLECT_DISPEL,          "Magic",         "DeflectDispelOnRaise",          false, 1.0f,   0.0f,    1.0f },
		{ ID_DEFLECT_REFLECT_PCT,     "Magic",         "DeflectReflectPct",             false, 35.0f,  0.0f,  100.0f },

		{ ID_SLOWMO_PARRY_ENABLED,    "SlowMo",        "ParryEnabled",                  false, 1.0f,   0.0f,    1.0f },
		{ ID_SLOWMO_PARRY_MULT,       "SlowMo",        "ParryMult",                     true,  0.35f,  0.10f,   1.0f },
		{ ID_SLOWMO_PARRY_MS,         "SlowMo",        "ParryMs",                       false, 250.0f, 50.0f,1000.0f },

		{ ID_PDODGE_ENABLED,          "SlowMo",        "PerfectDodgeEnabled",           false, 1.0f,   0.0f,    1.0f },
		{ ID_PDODGE_MULT,             "SlowMo",        "PerfectDodgeMult",              true,  0.30f,  0.10f,   1.0f },
		{ ID_PDODGE_MS,               "SlowMo",        "PerfectDodgeMs",                false, 350.0f, 50.0f,1200.0f },
		{ ID_PDODGE_WINDOW_MS,        "SlowMo",        "PerfectDodgeWindowMs",          false, 250.0f, 50.0f, 600.0f },
		{ ID_PDODGE_IFRAMES,          "SlowMo",        "PerfectDodgeIFrames",           false, 1.0f,   0.0f,    1.0f },
		{ ID_PDODGE_COOLDOWN_MS,      "SlowMo",        "PerfectDodgeCooldownMs",        false, 1200.0f,0.0f, 5000.0f },

		// Poise / Posture
		{ ID_POISE_PLAYER,            "Interruptores", "Player",                        false, 1.0f,   0.0f,    1.0f },
		{ ID_POISE_NPC,               "Interruptores", "NPCs",                          false, 1.0f,   0.0f,    1.0f },
		{ ID_POSTURE_ENABLED,         "Interruptores", "Posture",                       false, 1.0f,   0.0f,    1.0f },
		{ ID_POSTURE_DIFFICULTY,      "Posture",       "Difficulty",                    true,  1.0f,   0.25f,   3.0f },
		{ ID_GUARDBREAK_DMG_MULT,     "GuardBreak",    "DamageMult",                    true,  1.1f,   1.0f,    3.0f },
		{ ID_POISE_MAX_SCALE_PLAYER,  "Poise",         "MaxScalePlayer",                true,  2.5f,   0.5f,    6.0f },
		{ ID_POSTURE_BLEEDOUT_SEC,    "Posture",       "BleedOutSeconds",               true,  4.0f,   1.0f,   10.0f },

		{ ID_RESIST_MANAGE,           "Resist",        "ManageResistances",             false, 0.0f,   0.0f,    1.0f },
		{ ID_RESIST_MAX_MAGIC,        "Resist",        "MaxResistance",                 false, 85.0f,  0.0f,  100.0f },
		{ ID_RESIST_MAX_ARMOR,        "Resist",        "MaxArmorRating",                false, 80.0f,  0.0f,  100.0f },
		{ ID_RESIST_SHIELD_BASE,      "Resist",        "ShieldBlockBase",               false, 20.0f,  0.0f,  100.0f },
		{ ID_RESIST_WEAPON_BASE,      "Resist",        "WeaponBlockBase",               false, 10.0f,  0.0f,  100.0f },
		{ ID_RESIST_BLOCK_MAX,        "Resist",        "BlockMax",                      false, 80.0f,  0.0f,  100.0f },

		// Stamina
		{ ID_STAMINA_ENABLED,         "Interruptores", "Stamina",                       false, 1.0f,   0.0f,    1.0f },
		{ ID_STAMINA_OWN_REGEN,       "Stamina",       "OwnRegen",                      false, 1.0f,   0.0f,    1.0f },
		{ ID_STAMINA_PLAYER_RATE,     "Stamina",       "PlayerStaminaRate",             true,  5.0f,   0.5f,   20.0f },
		{ ID_STAMINA_REGEN_NEUTRAL,   "Stamina",       "RegenNeutralMult",              true,  1.40f,  1.0f,    2.5f },
		{ ID_STAMINA_REGEN_BLOCK,     "Stamina",       "RegenBlockMult",                true,  0.35f,  0.0f,    1.0f },
		{ ID_STAMINA_POST_ATTACK_MS,  "Stamina",       "RegenPostAttackMs",             false, 1000.0f,0.0f, 3000.0f },

		{ ID_STAMINA_WEIGHT_COST,     "Stamina",       "WeightCost",                    false, 1.0f,   0.0f,    1.0f },
		{ ID_STAMINA_SWING_BASE,      "Stamina",       "SwingBase",                     true,  5.0f,   0.0f,   30.0f },
		{ ID_STAMINA_SWING_PER_WT,    "Stamina",       "SwingPerWeight",                true,  0.75f,  0.0f,    3.0f },
		{ ID_STAMINA_POWER_MULT,      "Stamina",       "PowerMult",                     true,  1.40f,  1.0f,    3.0f },
		{ ID_STAMINA_BASH_WT_MULT,    "Stamina",       "BashWeightMult",                true,  1.35f,  0.5f,    3.0f },

		{ ID_BOW_ENABLED,             "Stamina",       "BowEnabled",                    false, 1.0f,   0.0f,    1.0f },
		{ ID_BOW_DRAW_COST,           "Stamina",       "BowDrawCost",                   true,  15.0f,  0.0f,   50.0f },
		{ ID_BOW_CHARGE_DELAY_MS,     "Stamina",       "BowChargeDelayMs",              false, 600.0f, 0.0f, 2000.0f },
		{ ID_BOW_DRAIN_PER_SEC,       "Stamina",       "BowDrainPerSec",                true,  10.0f,  1.0f,   40.0f },
		{ ID_BOW_MAX_DMG_MULT,        "Stamina",       "BowMaxDmgMult",                 true,  1.60f,  1.0f,    3.0f },

		{ ID_ENGINE_COST_HOOK,        "Engine",        "CostHook",                      false, 0.0f,   0.0f,    1.0f },
		{ ID_ENGINE_REGEN_HOOK,       "Engine",        "RegenHook",                     false, 0.0f,   0.0f,    1.0f },
		{ ID_STAMINA_NPC_SWING,       "Stamina",       "NpcSwingCharge",                false, 1.0f,   0.0f,    1.0f },
		{ ID_STAMINA_ZERO_VANILLA,    "Stamina",       "ZeroVanillaCosts",              false, 1.0f,   0.0f,    1.0f },

		// Advanced
		{ ID_STAGGER_MODE,            "Stagger",       "StaggerMode",                   false, 1.0f,   0.0f,    1.0f },
		{ ID_STAGGER_NOFALL_MAX,      "Stagger",       "NoFallMaxLevel",                false, 0.0f,   0.0f,    3.0f },
		{ ID_BLOCK_REACT_EVENTS,      "Parry",         "BlockReactEvents",              false, 1.0f,   0.0f,    1.0f },
		{ ID_PARRY_NO_DAMAGE,         "Parry",         "NoDamage",                      false, 1.0f,   0.0f,    1.0f },
		{ ID_DEFLECT_REQUIRE_PARRY,   "Magic",         "DeflectRequireParry",           false, 0.0f,   0.0f,    1.0f },
		{ ID_DIAG_ENABLED,            "Diagnostics",   "Enabled",                       false, 1.0f,   0.0f,    1.0f },

		// Special
		{ ID_KOCHO_ENABLED,           "Interruptores", "Kocho",                         false, 1.0f,   0.0f,    1.0f },
		{ ID_KOCHO_AUTO_OVERDRIVE,    "Kocho",         "AutoOverdrive",                 false, 0.0f,   0.0f,    1.0f },
		{ ID_KOCHO_DMG_BONUS_PCT,     "Kocho",         "DamageBonusPercent",            true,  35.0f,  0.0f,  100.0f },

		{ ID_HUD_ENABLED,             "Kocho",         "HudEnabled",                    false, 1.0f,   0.0f,    1.0f },
		{ ID_HUD_PRESET,              "Kocho",         "HudPreset",                     false, 0.0f,   0.0f,    0.0f },
		{ ID_HUD_POS_X,               "Kocho",         "HudPosX",                       true,  84.0f,  5.0f,   95.0f },
		{ ID_HUD_POS_Y,               "Kocho",         "HudPosY",                       true,  76.0f,  5.0f,   95.0f },
		{ ID_HUD_SCALE,               "Kocho",         "HudScale",                      true,  100.0f, 60.0f, 180.0f },
		{ ID_HUD_BG_TRANSPARENT,      "Kocho",         "HudBgTransparent",              false, 0.0f,   0.0f,    1.0f },
		{ ID_HUD_SHOW_BORDER,         "Kocho",         "HudShowBorder",                 false, 1.0f,   0.0f,    1.0f },

		{ ID_PERILOUS_ENABLED,        "Interruptores", "Perilous",                      false, 1.0f,   0.0f,    1.0f },
		{ ID_PERILOUS_CHANCE,         "Perilous",      "ChancePercent",                 false, 15.0f,  0.0f,  100.0f },
		{ ID_PERILOUS_BOSS_CHANCE,    "Perilous",      "BossChancePercent",             false, 35.0f,  0.0f,  100.0f },
		{ ID_PERILOUS_DMG_MULT,       "Perilous",      "DamageMult",                    true,  1.5f,   1.0f,    4.0f },
		{ ID_PERILOUS_BOSS_DMG_MULT,  "Perilous",      "BossDamageMult",                true,  2.0f,   1.0f,    5.0f },
		{ ID_PERILOUS_POISE_MULT,     "Perilous",      "PoiseMult",                     true,  1.5f,   1.0f,    4.0f },
		{ ID_PERILOUS_GUARD_BREAK,    "Perilous",      "GuardBreak",                    false, 1.0f,   0.0f,    1.0f },
		{ ID_PERILOUS_POSTURE_MULT,   "Perilous",      "PostureMult",                   true,  1.5f,   1.0f,    4.0f },
		{ ID_PERILOUS_SOUND,          "Perilous",      "SoundEnabled",                  false, 1.0f,   0.0f,    1.0f },
		{ ID_PERILOUS_SLOWMO,         "Perilous",      "SlowMoEnabled",                 false, 1.0f,   0.0f,    1.0f },
		{ ID_PERILOUS_SLOWMO_MULT,    "Perilous",      "SlowMoMult",                    true,  0.35f,  0.15f,   1.0f },
		{ ID_PERILOUS_SLOWMO_MS,      "Perilous",      "SlowMoMs",                      false, 450.0f, 100.0f,1500.0f }
	};

	inline float * Cache()
	{
		static float s_cache[ID_TOTAL] = { 0 };
		return s_cache;
	}

	inline const Binding * FindBinding(unsigned id)
	{
		for(unsigned i = 0; i < KhaosUI::Count(g_bindings); ++i)
		{
			if(g_bindings[i].id == id) return &g_bindings[i];
		}
		return nullptr;
	}

	inline char * DodgeKeyLabelBuf() { static char buf[64] = "Dodge Input    (Auto)"; return buf; }
	inline void RefreshDodgeKeyLabel()
	{
		const int key = KhaosHost::ReadIniI("SlowMo", "DodgeKey", 0);
		const int dev = KhaosHost::ReadIniI("SlowMo", "DodgeDevice", -1);
		if(key <= 0 || dev < 0)
		{
			sprintf_s(DodgeKeyLabelBuf(), 64, "Dodge Input    (Auto)");
		}
		else
		{
			char kn[40] = { 0 };
			KhaosHost::FormatKeyMaskName(key, dev, kn, sizeof(kn));
			sprintf_s(DodgeKeyLabelBuf(), 64, "Dodge Input    (%s)", kn);
		}
	}

	inline void SyncFromIni()
	{
		RefreshDodgeKeyLabel();
		float * cache = Cache();
		for(unsigned i = 0; i < KhaosUI::Count(g_bindings); ++i)
		{
			const Binding & b = g_bindings[i];
			float v = b.isFloat ? KhaosHost::ReadIniF(b.sec, b.key, b.defV)
			                    : (float)KhaosHost::ReadIniI(b.sec, b.key, (int)b.defV);
			if(v < b.minV) v = b.minV;
			if(v > b.maxV) v = b.maxV;
			cache[b.id] = v;
		}
	}

	inline float __cdecl Read(unsigned id)
	{
		if(id >= ID_TOTAL) return 0.0f;
		return Cache()[id];
	}

	inline void __cdecl Write(unsigned id, float value)
	{
		if(id == ID_ACT_RECOVER)
		{
			if(KhaosHost::Cbs().onRecoverGame) KhaosHost::Cbs().onRecoverGame();
			KhaosHost::SetStatus("Jogo recuperado / estados limpos.");
			return;
		}
		if(id == ID_ACT_BIND_DODGE)
		{
			KhaosHost::BindDodgeArmedTick() = GetTickCount();
			InterlockedExchange(&KhaosHost::BindDodgeFlag(), 1);
			if(KhaosHost::BindDodgeStartHook()) KhaosHost::BindDodgeStartHook()();
			else KhaosHost::CapturePopupShow();
			KhaosHost::SetStatus("Prima qualquer tecla/botao agora (ESC cancela, Backspace=Auto).");
			return;
		}
		if(id == ID_ACT_EDIT_HUD)
		{
			KhaosHost::EnterHudEdit();
			return;
		}
		if(id == ID_ACT_RESET)
		{
			if(KhaosHost::Cbs().onResetDefaults) KhaosHost::Cbs().onResetDefaults();
			SyncFromIni();
			KhaosHost::SetStatus("Padroes do INI repostos.");
			return;
		}

		const Binding * b = FindBinding(id);
		if(!b) return;
		if(value < b->minV) value = b->minV;
		if(value > b->maxV) value = b->maxV;

		float * cache = Cache();
		if(b->isFloat)
		{
			if(fabsf(cache[id] - value) < 0.0005f) return;
			cache[id] = value;
			KhaosHost::WriteIniF(b->sec, b->key, value);
		}
		else
		{
			const int iv = (int)(value + (value >= 0.0f ? 0.5f : -0.5f));
			if((int)(cache[id] + 0.5f) == iv) return;
			cache[id] = (float)iv;
			KhaosHost::WriteIniI(b->sec, b->key, iv);
		}

		if(id == ID_HUD_ENABLED)        KhaosHost::Hud().show          = ((int)(cache[id] + 0.5f) != 0) ? 1 : 0;
		else if(id == ID_HUD_POS_X)     KhaosHost::Hud().posX          = cache[id];
		else if(id == ID_HUD_POS_Y)     KhaosHost::Hud().posY          = cache[id];
		else if(id == ID_HUD_SCALE)     KhaosHost::Hud().scale         = cache[id] / 100.0f;
		else if(id == ID_HUD_BG_TRANSPARENT) KhaosHost::Hud().bgTransparent = ((int)(cache[id] + 0.5f) != 0) ? 1 : 0;
		else if(id == ID_HUD_SHOW_BORDER)    KhaosHost::Hud().showBorder    = ((int)(cache[id] + 0.5f) != 0) ? 1 : 0;

		if(id == ID_PROFILE && KhaosHost::Cbs().onApplyProfile)
		{
			KhaosHost::Cbs().onApplyProfile((int)cache[id]);
			SyncFromIni();
		}
		else
		{
			KhaosHost::NotifyChanged();
		}
	}

	// ---- Choice lists
	static const char * const c_lang[]        = { "English", "PT-BR", "Espanol" };
	static const char * const c_profile[]     = { "Easy", "Normal", "Hard" };
	static const char * const c_execStyle[]   = { "Vanilla / VioLens", "Vanilla + Script", "Kokusen" };
	static const char * const c_fxStyle[]     = { "Inpa Sekiro", "ParryALL" };
	static const char * const c_staggerMode[] = { "Script (Papyrus)", "Native (DLL)" };
	static const char * const c_hudPreset[]   = { "RPG Classic" };

	// ---- Tab 0: General
	static const KhaosUI::Setting s_genCore[] = {
		{ ID_LANG,              "Language",             KhaosUI::Choice, 0, 0, c_lang,    KhaosUI::Count(c_lang) },
		{ ID_MOD_ENABLED,       "Mod enabled",          KhaosUI::Check },
		{ ID_PROFILE,           "Difficulty profile",   KhaosUI::Choice, 0, 0, c_profile, KhaosUI::Count(c_profile) },
		{ ID_MANAGE_PLAYER_DMG, "Difficulty: Player",   KhaosUI::Check },
		{ ID_PLAYER_DMG_PCT,    "Player dmg taken (%)", KhaosUI::Slider, 1, 500 },
		{ ID_MANAGE_NPC_DMG,    "Difficulty: NPC",      KhaosUI::Check },
		{ ID_NPC_DMG_PCT,       "NPC dmg taken (%)",    KhaosUI::Slider, 1, 500 }
	};
	static const KhaosUI::Setting s_genExec[] = {
		{ ID_EXEC_STYLE,  "Execution mode",         KhaosUI::Choice, 0, 0, c_execStyle, KhaosUI::Count(c_execStyle) },
		{ ID_EXECUTE_KEY, "Execute with E key",     KhaosUI::Check },
		{ ID_ACT_RECOVER, "Recover / restore game", KhaosUI::Action }
	};
	static const KhaosUI::Group g_general[] = {
		{ "CORE & DIFFICULTY",   s_genCore, KhaosUI::Count(s_genCore), 0 },
		{ "EXECUTION & ACTIONS", s_genExec, KhaosUI::Count(s_genExec), 1 }
	};

	// ---- Tab 1: Parry/Block
	static const KhaosUI::Setting s_parry[] = {
		{ ID_PARRY_ENABLED,          "Parry enabled",           KhaosUI::Check },
		{ ID_PARRY_WINDOW_MS,        "Parry window (ms)",       KhaosUI::Slider, 100, 2000 },
		{ ID_PARRY_PERFECT_MS,       "Perfect window (ms)",     KhaosUI::Slider, 50, 400 },
		{ ID_PARRY_ATTACKER_STAGGER, "Attacker stagger lv.1",   KhaosUI::Check },
		{ ID_PARRY_BASH_COUNTER,     "Bash counter",            KhaosUI::Check },
		{ ID_PARRY_BASH_WINDOW_MS,   "Bash window (ms)",        KhaosUI::Slider, 100, 800 },
		{ ID_PARRY_STAMINA_RECOVER,  "Stamina bonus (perfect)", KhaosUI::Slider, 0, 1 },
		{ ID_PARRY_NATIVE_SOUND,     "Native sounds",           KhaosUI::Check },
		{ ID_PARRY_EFFECTS,          "Sparks (parry only)",     KhaosUI::Check },
		{ ID_PARRY_FX_STYLE,         "FX / Sound style",        KhaosUI::Choice, 0, 0, c_fxStyle, KhaosUI::Count(c_fxStyle) }
	};
	static const KhaosUI::Setting s_npcParry[] = {
		{ ID_NPC_PARRY_ENABLED,         "NPC parry enabled",   KhaosUI::Check },
		{ ID_NPC_PARRY_CHANCE,          "Chance (%)",          KhaosUI::Slider, 0, 100 },
		{ ID_NPC_PARRY_PERFECT_MS,      "Perfect window (ms)", KhaosUI::Slider, 50, 300 },
		{ ID_NPC_PARRY_NORMAL_MS,       "Normal window (ms)",  KhaosUI::Slider, 200, 800 },
		{ ID_NPC_PARRY_REACTIVE,        "Reactive block",      KhaosUI::Check },
		{ ID_NPC_PARRY_REACTIVE_CHANCE, "Reactive chance (%)", KhaosUI::Slider, 0, 100 }
	};
	static const KhaosUI::Setting s_deflect[] = {
		{ ID_DEFLECT_ENABLED,     "Deflect (magic)",          KhaosUI::Check },
		{ ID_DEFLECT_RECAST,      "Recast deflected spell",   KhaosUI::Check },
		{ ID_DEFLECT_ALL_TYPES,   "Shouts/diseases/abil.",    KhaosUI::Check },
		{ ID_DEFLECT_DISPEL,      "Dispel on raise",          KhaosUI::Check },
		{ ID_DEFLECT_REFLECT_PCT, "Poise/posture return (%)", KhaosUI::Slider, 0, 100 }
	};
	static const KhaosUI::Setting s_parrySlowMo[] = {
		{ ID_SLOWMO_PARRY_ENABLED, "Parry slow-mo",   KhaosUI::Check },
		{ ID_SLOWMO_PARRY_MULT,    "Time multiplier", KhaosUI::Slider, 0.10f, 1.0f },
		{ ID_SLOWMO_PARRY_MS,      "Duration (ms)",   KhaosUI::Slider, 50, 1000 }
	};
	static KhaosUI::Setting s_perfectDodge[] = {
		{ ID_PDODGE_ENABLED,     "Perfect dodge",          KhaosUI::Check },
		{ ID_PDODGE_MULT,        "Time multiplier",        KhaosUI::Slider, 0.10f, 1.0f },
		{ ID_PDODGE_MS,          "Slow-mo duration (ms)",  KhaosUI::Slider, 50, 1200 },
		{ ID_PDODGE_WINDOW_MS,   "Dodge window (ms)",      KhaosUI::Slider, 50, 600 },
		{ ID_PDODGE_IFRAMES,     "I-frames (zero dmg)",    KhaosUI::Check },
		{ ID_PDODGE_COOLDOWN_MS, "Cooldown (ms)",          KhaosUI::Slider, 0, 5000 },
		{ ID_ACT_BIND_DODGE,     DodgeKeyLabelBuf(),       KhaosUI::Action }
	};
	static const KhaosUI::Group g_parry[] = {
		{ "PARRY",          s_parry,        KhaosUI::Count(s_parry),        0 },
		{ "NPC PARRY",      s_npcParry,     KhaosUI::Count(s_npcParry),     0 },
		{ "MAGIC DEFLECT",  s_deflect,      KhaosUI::Count(s_deflect),      1 },
		{ "PARRY SLOW-MO",  s_parrySlowMo,  KhaosUI::Count(s_parrySlowMo),  1 },
		{ "PERFECT DODGE",  s_perfectDodge, KhaosUI::Count(s_perfectDodge), 1 }
	};

	// ---- Tab 2: Poise/Posture
	static const KhaosUI::Setting s_poise[] = {
		{ ID_POISE_PLAYER,           "Player poise",           KhaosUI::Check },
		{ ID_POISE_NPC,              "NPC poise",              KhaosUI::Check },
		{ ID_POSTURE_ENABLED,        "Posture enabled",        KhaosUI::Check },
		{ ID_POSTURE_DIFFICULTY,     "Posture difficulty",     KhaosUI::Slider, 0.25f, 3.0f },
		{ ID_GUARDBREAK_DMG_MULT,    "Guard break dmg mult",   KhaosUI::Slider, 1.0f, 3.0f },
		{ ID_POISE_MAX_SCALE_PLAYER, "Player max poise scale", KhaosUI::Slider, 0.5f, 6.0f },
		{ ID_POSTURE_BLEEDOUT_SEC,   "Bleedout time (s)",      KhaosUI::Slider, 1.0f, 10.0f }
	};
	static const KhaosUI::Setting s_resist[] = {
		{ ID_RESIST_MANAGE,      "Manage resistances",      KhaosUI::Check },
		{ ID_RESIST_MAX_MAGIC,   "Max magic/elem resist %", KhaosUI::Slider, 0, 100 },
		{ ID_RESIST_MAX_ARMOR,   "Max armor rating %",      KhaosUI::Slider, 0, 100 },
		{ ID_RESIST_SHIELD_BASE, "Shield block base %",     KhaosUI::Slider, 0, 100 },
		{ ID_RESIST_WEAPON_BASE, "Weapon block base %",     KhaosUI::Slider, 0, 100 },
		{ ID_RESIST_BLOCK_MAX,   "Block cap (max) %",       KhaosUI::Slider, 0, 100 }
	};
	static const KhaosUI::Group g_poise[] = {
		{ "POISE & POSTURE", s_poise,  KhaosUI::Count(s_poise),  0 },
		{ "RESISTANCES",     s_resist, KhaosUI::Count(s_resist), 1 }
	};

	// ---- Tab 3: Stamina
	static const KhaosUI::Setting s_stamRegen[] = {
		{ ID_STAMINA_ENABLED,        "Stamina system",         KhaosUI::Check },
		{ ID_STAMINA_OWN_REGEN,      "Own regen",              KhaosUI::Check },
		{ ID_STAMINA_PLAYER_RATE,    "Player regen rate (/s)", KhaosUI::Slider, 0.5f, 20.0f },
		{ ID_STAMINA_REGEN_NEUTRAL,  "Neutral regen mult",     KhaosUI::Slider, 1.0f, 2.5f },
		{ ID_STAMINA_REGEN_BLOCK,    "Blocking regen mult",    KhaosUI::Slider, 0.0f, 1.0f },
		{ ID_STAMINA_POST_ATTACK_MS, "Post-attack pause (ms)", KhaosUI::Slider, 0, 3000 }
	};
	static const KhaosUI::Setting s_stamWeight[] = {
		{ ID_STAMINA_WEIGHT_COST,  "Weapon weight cost", KhaosUI::Check },
		{ ID_STAMINA_SWING_BASE,   "Base swing cost",    KhaosUI::Slider, 0.0f, 30.0f },
		{ ID_STAMINA_SWING_PER_WT, "Cost per weight",    KhaosUI::Slider, 0.0f, 3.0f },
		{ ID_STAMINA_POWER_MULT,   "Power attack mult",  KhaosUI::Slider, 1.0f, 3.0f },
		{ ID_STAMINA_BASH_WT_MULT, "Bash stamina mult",  KhaosUI::Slider, 0.5f, 3.0f }
	};
	static const KhaosUI::Setting s_stamBow[] = {
		{ ID_BOW_ENABLED,         "Bow charge stamina",     KhaosUI::Check },
		{ ID_BOW_DRAW_COST,       "Bow draw cost",          KhaosUI::Slider, 0.0f, 50.0f },
		{ ID_BOW_CHARGE_DELAY_MS, "Bow charge delay (ms)",  KhaosUI::Slider, 0, 2000 },
		{ ID_BOW_DRAIN_PER_SEC,   "Bow drain / sec",        KhaosUI::Slider, 1.0f, 40.0f },
		{ ID_BOW_MAX_DMG_MULT,    "Bow max dmg mult",       KhaosUI::Slider, 1.0f, 3.0f }
	};
	static const KhaosUI::Setting s_stamEngine[] = {
		{ ID_ENGINE_COST_HOOK,     "Hook: attack cost (rst)", KhaosUI::Check },
		{ ID_ENGINE_REGEN_HOOK,    "Hook: regen (rst)",       KhaosUI::Check },
		{ ID_STAMINA_NPC_SWING,    "Charge NPC swings",       KhaosUI::Check },
		{ ID_STAMINA_ZERO_VANILLA, "Zero vanilla costs",      KhaosUI::Check }
	};
	static const KhaosUI::Group g_stamina[] = {
		{ "SYSTEM & REGEN",     s_stamRegen,  KhaosUI::Count(s_stamRegen),  0 },
		{ "WEAPON WEIGHT COST", s_stamWeight, KhaosUI::Count(s_stamWeight), 0 },
		{ "BOW CHARGE",         s_stamBow,    KhaosUI::Count(s_stamBow),    1 },
		{ "ENGINE & NPC",       s_stamEngine, KhaosUI::Count(s_stamEngine), 1 }
	};

	// ---- Tab 4: Advanced
	static const KhaosUI::Setting s_adv[] = {
		{ ID_STAGGER_MODE,          "Stagger mode",                KhaosUI::Choice, 0, 0, c_staggerMode, KhaosUI::Count(c_staggerMode) },
		{ ID_STAGGER_NOFALL_MAX,    "Stagger cap (giants/draugr)", KhaosUI::Slider, 0, 3 },
		{ ID_BLOCK_REACT_EVENTS,    "Maxsu/DBH events",            KhaosUI::Check },
		{ ID_PARRY_NO_DAMAGE,       "Zero damage pre-engine",      KhaosUI::Check },
		{ ID_DEFLECT_REQUIRE_PARRY, "Deflect needs prior parry",   KhaosUI::Check },
		{ ID_DIAG_ENABLED,          "Diagnostic logging",          KhaosUI::Check }
	};
	static const KhaosUI::Setting s_advReset[] = {
		{ ID_ACT_RESET, "Reset INI defaults", KhaosUI::Action }
	};
	static const KhaosUI::Group g_advanced[] = {
		{ "STAGGER & DIAGNOSTICS", s_adv,      KhaosUI::Count(s_adv),      0 },
		{ "DEFAULTS",              s_advReset, KhaosUI::Count(s_advReset), 1 }
	};

	// ---- Tab 5: Special (Kocho passives intentionally omitted)
	static const KhaosUI::Setting s_kocho[] = {
		{ ID_KOCHO_ENABLED,        "Kocho enabled",          KhaosUI::Check },
		{ ID_KOCHO_AUTO_OVERDRIVE, "Auto-overdrive",         KhaosUI::Check },
		{ ID_KOCHO_DMG_BONUS_PCT,  "Max damage bonus (%)",   KhaosUI::Slider, 0, 100 }
	};
	static const KhaosUI::Setting s_hud[] = {
		{ ID_HUD_ENABLED,  "Unified HUD",           KhaosUI::Check },
		{ ID_ACT_EDIT_HUD, "Edit HUD (drag/pad)",   KhaosUI::Action },
		{ ID_HUD_PRESET,   "HUD preset",            KhaosUI::Choice, 0, 0, c_hudPreset, KhaosUI::Count(c_hudPreset) },
		{ ID_HUD_POS_X,          "HUD X (%)",              KhaosUI::Slider, 5, 95 },
		{ ID_HUD_POS_Y,          "HUD Y (%)",              KhaosUI::Slider, 5, 95 },
		{ ID_HUD_SCALE,          "HUD scale (%)",          KhaosUI::Slider, 60, 180 },
		{ ID_HUD_BG_TRANSPARENT, "Transparent background", KhaosUI::Check },
		{ ID_HUD_SHOW_BORDER,    "Show border",            KhaosUI::Check }
	};
	static const KhaosUI::Setting s_perilous[] = {
		{ ID_PERILOUS_ENABLED,       "Perilous attacks",        KhaosUI::Check },
		{ ID_PERILOUS_CHANCE,        "NPC chance (%)",          KhaosUI::Slider, 0, 100 },
		{ ID_PERILOUS_BOSS_CHANCE,   "Boss chance (%)",         KhaosUI::Slider, 0, 100 },
		{ ID_PERILOUS_DMG_MULT,      "Damage mult",             KhaosUI::Slider, 1.0f, 4.0f },
		{ ID_PERILOUS_BOSS_DMG_MULT, "Boss damage mult",        KhaosUI::Slider, 1.0f, 5.0f },
		{ ID_PERILOUS_POISE_MULT,    "Poise mult",              KhaosUI::Slider, 1.0f, 4.0f },
		{ ID_PERILOUS_GUARD_BREAK,   "Breaks guard",            KhaosUI::Check },
		{ ID_PERILOUS_POSTURE_MULT,  "Posture mult",            KhaosUI::Slider, 1.0f, 4.0f },
		{ ID_PERILOUS_SOUND,         "Sound",                   KhaosUI::Check },
		{ ID_PERILOUS_SLOWMO,        "Slow-mo",                 KhaosUI::Check },
		{ ID_PERILOUS_SLOWMO_MULT,   "Slow-mo speed",           KhaosUI::Slider, 0.15f, 1.0f },
		{ ID_PERILOUS_SLOWMO_MS,     "Slow-mo duration (ms)",   KhaosUI::Slider, 100, 1500 }
	};
	static const KhaosUI::Group g_special[] = {
		{ "KOCHO",            s_kocho,    KhaosUI::Count(s_kocho),    0 },
		{ "UNIFIED HUD",      s_hud,      KhaosUI::Count(s_hud),      0 },
		{ "PERILOUS ATTACKS", s_perilous, KhaosUI::Count(s_perilous), 1 }
	};

	static const KhaosUI::Tab g_tabs[] = {
		{ "General",       g_general,  KhaosUI::Count(g_general) },
		{ "Parry/Block",   g_parry,    KhaosUI::Count(g_parry) },
		{ "Poise/Posture", g_poise,    KhaosUI::Count(g_poise) },
		{ "Stamina",       g_stamina,  KhaosUI::Count(g_stamina) },
		{ "Advanced",      g_advanced, KhaosUI::Count(g_advanced) },
		{ "Special",       g_special,  KhaosUI::Count(g_special) }
	};

	static const KhaosUI::Page g_page = {
		1u,
		sizeof(KhaosUI::Page),
		"POISE, POSTURE, STAMINA, PARRY AND PERILOUS",
		"VERSION 0.53.0",
		g_tabs,
		KhaosUI::Count(g_tabs),
		Read,
		Write
	};
}
