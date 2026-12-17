// KhaosHost.h - Integracao completa com KHA-OS API v2 (Skyrim LE, Win32, D3D9 puro).
// Renderiza o painel de configuracao do NahIDWin sem depender de d3dx9/ImGui.
// Navegacao: W/S (cima/baixo), A/D (ajustar / abas), Q/R (trocar abas),
// E/Espaco/Enter (confirmar/acao), TAB/ESC (fechar), PgUp/PgDn/Roda (scroll).
#pragma once

#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include "KhaosAPI.h"

#pragma comment(lib, "gdi32.lib")

namespace KhaosHost
{
	typedef void (*VoidFn)();
	typedef void (*IntFn)(int);
	typedef void (*LogFn)(const char *);

	struct Callbacks
	{
		VoidFn	onConfigChanged;
		VoidFn	onRecoverGame;
		IntFn	onApplyProfile;
		VoidFn	onResetDefaults;
		LogFn	onLog;
	};

	inline Callbacks & Cbs()
	{
		static Callbacks s = { nullptr, nullptr, nullptr, nullptr, nullptr };
		return s;
	}

	inline volatile LONG & HostedFlag() { static volatile LONG s = 0; return s; }
	inline volatile LONG & OpenFlag()   { static volatile LONG s = 0; return s; }
	inline char * IniPathBuf()          { static char s[MAX_PATH] = { 0 }; return s; }

	inline void SetIniPath(const char * path)
	{
		if(path && path[0])
		{
			strncpy_s(IniPathBuf(), MAX_PATH, path, _TRUNCATE);
		}
	}

	inline void SetCallbacks(VoidFn onCfg, VoidFn onRecover, IntFn onProfile, VoidFn onReset, LogFn onLog = nullptr)
	{
		Callbacks & c = Cbs();
		c.onConfigChanged = onCfg;
		c.onRecoverGame   = onRecover;
		c.onApplyProfile  = onProfile;
		c.onResetDefaults = onReset;
		c.onLog           = onLog;
	}
	inline void Log(const char * msg) { if(Cbs().onLog && msg) Cbs().onLog(msg); }

	inline bool Query(KHAOS_PluginInfo * out)
	{
		if(!out) return false;
		out->apiVersion     = KHAOS_API_VERSION;
		out->structSize     = sizeof(KHAOS_PluginInfo);
		out->flags          = 0;
		out->pluginId       = "nahidwin";
		out->displayName    = "NahIDWin";
		out->category       = "Combat";
		out->dllName        = "NahIDWin.dll";
		out->originalHotkey = "";
		out->description    = "Poise, Posture, Stamina, Parry e Deflect nativos";
		return true;
	}

	inline void SetHosted(bool hosted)
	{
		InterlockedExchange(&HostedFlag(), hosted ? 1 : 0);
	}

	// ------------------------------------------------------------------ INI helpers
	inline int ReadIniI(const char * sec, const char * key, int def)
	{
		const char * p = IniPathBuf();
		if(!p[0]) return def;
		return (int)GetPrivateProfileIntA(sec, key, def, p);
	}

	inline float ReadIniF(const char * sec, const char * key, float def)
	{
		const char * p = IniPathBuf();
		if(!p[0]) return def;
		char buf[64] = { 0 };
		char dbuf[64] = { 0 };
		sprintf_s(dbuf, "%.4f", def);
		GetPrivateProfileStringA(sec, key, dbuf, buf, sizeof(buf), p);
		return (float)atof(buf);
	}

	inline void WriteIniI(const char * sec, const char * key, int val)
	{
		const char * p = IniPathBuf();
		if(!p[0]) return;
		char buf[32] = { 0 };
		sprintf_s(buf, "%d", val);
		WritePrivateProfileStringA(sec, key, buf, p);
	}

	inline void WriteIniF(const char * sec, const char * key, float val)
	{
		const char * p = IniPathBuf();
		if(!p[0]) return;
		char buf[32] = { 0 };
		sprintf_s(buf, "%.2f", val);
		WritePrivateProfileStringA(sec, key, buf, p);
	}

	// ------------------------------------------------------------------ Menu model
	enum ItemKind : int
	{
		kToggle = 0,
		kFloat  = 1,
		kInt    = 2,
		kChoice = 3,
		kAction = 4
	};

	enum ActionId : int
	{
		kActNone    = 0,
		kActRecover = 1,
		kActReset   = 2,
		kActProfile = 3,
		kActAdvTab  = 4
	};

	struct MenuItem
	{
		int          tab;       // 0 Geral, 1 Parry/Block, 2 Poise/Postura, 3 Avancado
		ItemKind     kind;
		const char * label;
		const char * sec;
		const char * key;
		float        minV;
		float        maxV;
		float        step;
		float        defV;
		const char * fmt;
		const char * const * choices;
		int          choiceCount;
		ActionId     action;
	};

	struct MenuState
	{
		int  tab;
		int  selected;
		int  scroll;
		int  showAdvanced;
		char status[96];
		DWORD statusUntil;

		// D3D9 font atlas (16x8 ASCII 32..127)
		IDirect3DDevice9 *  fontDevice;
		IDirect3DTexture9 * fontTex;
		int                 cellW;
		int                 cellH;
		float               glyphW[128];

		MenuState() : tab(0), selected(0), scroll(0), showAdvanced(0),
			statusUntil(0), fontDevice(nullptr), fontTex(nullptr), cellW(16), cellH(20)
		{
			status[0] = 0;
			for(int i = 0; i < 128; i++) glyphW[i] = 8.0f;
		}
	};

	inline MenuState & St()
	{
		static MenuState s;
		return s;
	}

	inline void SetStatus(const char * msg)
	{
		MenuState & st = St();
		strncpy_s(st.status, sizeof(st.status), msg ? msg : "", _TRUNCATE);
		st.statusUntil = GetTickCount() + 2500;
	}

	inline const char * const * ChoicesProfile()
	{
		static const char * c[] = { "Easy", "Normal", "Hard" };
		return c;
	}

	inline const char * const * ChoicesExecStyle()
	{
		static const char * c[] = { "Vanilla/VioLens", "Vanilla + Script", "Kokusen" };
		return c;
	}

	inline const char * const * ChoicesStaggerMode()
	{
		static const char * c[] = { "Script (Papyrus)", "Nativo (DLL)" };
		return c;
	}

	inline const std::vector<MenuItem> & Items()
	{
		static std::vector<MenuItem> list;
		if(!list.empty()) return list;

		// Aba 0: Geral
		list.push_back({ 0, kToggle, "Mod ativo",                 "Interruptores", "Mod",              0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 0, kChoice, "Perfil de dificuldade",     "Difficulty",    "Profile",          0, 2, 1, 1, nullptr, ChoicesProfile(), 3, kActProfile });
		list.push_back({ 0, kToggle, "Gerir dano (estilo Inpa)",  "Difficulty",    "ManageDamage",     0, 1, 1, 0, nullptr, nullptr, 0, kActNone });
		list.push_back({ 0, kFloat,  "Dano causado pelo jogador", "Difficulty",    "PlayerDamageMult", 0.25f, 3.0f, 0.05f, 1.0f, "x%.2f", nullptr, 0, kActNone });
		list.push_back({ 0, kFloat,  "Dano recebido do NPC",      "Difficulty",    "NpcDamageMult",    0.25f, 3.0f, 0.05f, 1.0f, "x%.2f", nullptr, 0, kActNone });
		list.push_back({ 0, kChoice, "Execucoes (modalidade)",    "Execution",     "Style",            0, 2, 1, 0, nullptr, ChoicesExecStyle(), 3, kActNone });
		list.push_back({ 0, kToggle, "Executar com tecla E",      "Interruptores", "ExecuteKey",       0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 0, kAction, "Recuperar / restaurar jogo","",              "",                 0, 0, 0, 0, nullptr, nullptr, 0, kActRecover });
		list.push_back({ 0, kAction, "Mostrar avancado (aba)",    "",              "",                 0, 0, 0, 0, nullptr, nullptr, 0, kActAdvTab });

		// Aba 1: Parry & Bloqueio
		list.push_back({ 1, kToggle, "Parry ativo",               "Interruptores", "Parry",                         0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kInt,    "Janela de parry (ms)",      "Parry",         "WindowMs",                      1000, 2000, 50, 1000, "%d ms", nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Stagger niv.1 no atacante", "Parry",         "AttackerStagger",               0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Deflect continuo (magia)",  "Interruptores", "Deflect",                       0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Relancar magia no deflect", "Magic",         "DeflectRecast",                 0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kFloat,  "Estamina recup. no parry",  "Parry",         "DefenderStaminaRecoverFraction",0.0f, 1.0f, 0.05f, 0.30f, "%.0f%%", nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Bloqueio custa estamina",   "Interruptores", "Stamina",                       0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Sons nativos",              "Parry",         "NativeSound",                   0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 1, kToggle, "Faiscas (apenas no parry)", "Parry",         "Effects",                       0, 1, 1, 1, nullptr, nullptr, 0, kActNone });

		// Aba 2: Poise & Postura
		list.push_back({ 2, kToggle, "Poise no jogador",          "Interruptores", "Player",                 0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 2, kToggle, "Poise nos NPCs",            "Interruptores", "NPCs",                   0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 2, kToggle, "Postura ativa",             "Interruptores", "Posture",                0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 2, kFloat,  "Dificuldade de postura",    "Posture",       "Difficulty",             0.25f, 3.0f, 0.05f, 1.0f, "x%.2f", nullptr, 0, kActNone });
		list.push_back({ 2, kFloat,  "Dano de guard break",       "GuardBreak",    "DamageMult",             1.0f, 3.0f, 0.05f, 1.1f, "x%.2f", nullptr, 0, kActNone });
		list.push_back({ 2, kFloat,  "Bleedout / exaustao (s)",   "Posture",       "BleedOutSeconds",        1.0f, 10.0f, 0.5f, 4.0f, "%.1f s", nullptr, 0, kActNone });

		// Aba 3: Avancado
		list.push_back({ 3, kChoice, "Modo de stagger",           "Stagger",       "StaggerMode",            0, 1, 1, 0, nullptr, ChoicesStaggerMode(), 2, kActNone });
		list.push_back({ 3, kToggle, "Maxsu/DBH blockHit eventos","Parry",         "BlockReactEvents",       0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 3, kToggle, "Zerar dano antes do motor", "Parry",         "NoDamage",               0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 3, kToggle, "Deflect exige parry antes", "Magic",         "DeflectRequireParry",    0, 1, 1, 0, nullptr, nullptr, 0, kActNone });
		list.push_back({ 3, kToggle, "Diagnostico no log",        "Diagnostics",   "Enabled",                0, 1, 1, 1, nullptr, nullptr, 0, kActNone });
		list.push_back({ 3, kAction, "Repor padroes do INI",      "",              "",                       0, 0, 0, 0, nullptr, nullptr, 0, kActReset });

		return list;
	}

	inline int TabCount()
	{
		return St().showAdvanced ? 4 : 3;
	}

	inline const char * TabName(int t)
	{
		switch(t)
		{
			case 0: return "Geral";
			case 1: return "Parry & Block";
			case 2: return "Poise & Postura";
			default: return "Avancado";
		}
	}

	inline std::vector<int> TabItems(int tab)
	{
		std::vector<int> out;
		const std::vector<MenuItem> & all = Items();
		for(size_t i = 0; i < all.size(); i++)
			if(all[i].tab == tab) out.push_back((int)i);
		return out;
	}

	inline void ToggleMenu()
	{
		for(;;)
		{
			const LONG cur = OpenFlag();
			if(InterlockedCompareExchange(&OpenFlag(), cur ? 0 : 1, cur) == cur) break;
		}
		if(OpenFlag() != 0)
		{
			MenuState & st = St();
			if(st.tab >= TabCount()) st.tab = 0;
			st.selected = 0;
			st.scroll = 0;
		}
	}

	inline bool IsMenuOpen()
	{
		return OpenFlag() != 0;
	}

	inline void NotifyChanged()
	{
		if(Cbs().onConfigChanged) Cbs().onConfigChanged();
	}

	inline void AdjustItem(const MenuItem & it, int dir)
	{
		if(it.kind == kAction)
		{
			if(dir == 0)
			{
				if(it.action == kActRecover)
				{
					if(Cbs().onRecoverGame) Cbs().onRecoverGame();
					SetStatus("Jogo recuperado / estados limpos.");
				}
				else if(it.action == kActReset)
				{
					if(Cbs().onResetDefaults) Cbs().onResetDefaults();
					SetStatus("Padroes repostos.");
				}
				else if(it.action == kActAdvTab)
				{
					St().showAdvanced = !St().showAdvanced;
					if(!St().showAdvanced && St().tab >= 3) St().tab = 0;
					SetStatus(St().showAdvanced ? "Aba Avancado ativada." : "Aba Avancado ocultada.");
				}
			}
			return;
		}

		if(it.kind == kToggle)
		{
			int v = ReadIniI(it.sec, it.key, (int)it.defV) ? 1 : 0;
			v = v ? 0 : 1;
			WriteIniI(it.sec, it.key, v);
			NotifyChanged();
			return;
		}

		if(it.kind == kChoice)
		{
			int v = ReadIniI(it.sec, it.key, (int)it.defV);
			const int step = (dir < 0) ? -1 : 1;
			v += step;
			if(v < (int)it.minV) v = (int)it.maxV;
			if(v > (int)it.maxV) v = (int)it.minV;
			WriteIniI(it.sec, it.key, v);
			if(it.action == kActProfile && Cbs().onApplyProfile)
			{
				Cbs().onApplyProfile(v);
				char msg[64];
				sprintf_s(msg, "Perfil aplicado: %s", it.choices[v]);
				SetStatus(msg);
			}
			NotifyChanged();
			return;
		}

		if(it.kind == kInt)
		{
			int v = ReadIniI(it.sec, it.key, (int)it.defV);
			const int step = (int)it.step * (dir < 0 ? -1 : 1);
			v += step;
			if(v < (int)it.minV) v = (int)it.minV;
			if(v > (int)it.maxV) v = (int)it.maxV;
			WriteIniI(it.sec, it.key, v);
			NotifyChanged();
			return;
		}

		if(it.kind == kFloat)
		{
			float v = ReadIniF(it.sec, it.key, it.defV);
			v += it.step * (dir < 0 ? -1.0f : 1.0f);
			if(v < it.minV) v = it.minV;
			if(v > it.maxV) v = it.maxV;
			WriteIniF(it.sec, it.key, v);
			NotifyChanged();
		}
	}

	inline void FormatValue(const MenuItem & it, char * out, size_t outSz)
	{
		if(it.kind == kAction)
		{
			if(it.action == kActAdvTab)
				sprintf_s(out, outSz, "[%s]", St().showAdvanced ? "SIM" : "NAO");
			else
				sprintf_s(out, outSz, "[EXECUTAR]");
			return;
		}
		if(it.kind == kToggle)
		{
			sprintf_s(out, outSz, "%s", ReadIniI(it.sec, it.key, (int)it.defV) ? "LIGADO" : "DESLIGADO");
			return;
		}
		if(it.kind == kChoice)
		{
			int v = ReadIniI(it.sec, it.key, (int)it.defV);
			if(v < 0) v = 0;
			if(v >= it.choiceCount) v = it.choiceCount - 1;
			sprintf_s(out, outSz, "< %s >", it.choices[v]);
			return;
		}
		if(it.kind == kInt)
		{
			int v = ReadIniI(it.sec, it.key, (int)it.defV);
			sprintf_s(out, outSz, it.fmt ? it.fmt : "%d", v);
			return;
		}
		if(it.kind == kFloat)
		{
			float v = ReadIniF(it.sec, it.key, it.defV);
			if(it.fmt && strstr(it.fmt, "%%"))
				sprintf_s(out, outSz, it.fmt, v * 100.0f);
			else
				sprintf_s(out, outSz, it.fmt ? it.fmt : "%.2f", v);
			return;
		}
		out[0] = 0;
	}

	// ------------------------------------------------------------------ D3D9 helpers
	struct UIVert
	{
		float x, y, z, rhw;
		DWORD color;
	};
	struct TextVert
	{
		float x, y, z, rhw;
		DWORD color;
		float u, v;
	};

	static const DWORD kUIFVF   = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
	static const DWORD kTextFVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

	inline void DrawRect(IDirect3DDevice9 * dev, float x, float y, float w, float h, DWORD color)
	{
		UIVert v[4] = {
			{ x,     y,     0.0f, 1.0f, color },
			{ x + w, y,     0.0f, 1.0f, color },
			{ x,     y + h, 0.0f, 1.0f, color },
			{ x + w, y + h, 0.0f, 1.0f, color }
		};
		dev->SetTexture(0, nullptr);
		dev->SetFVF(kUIFVF);
		dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(UIVert));
	}

	inline bool EnsureFont(IDirect3DDevice9 * dev)
	{
		MenuState & st = St();
		if(st.fontTex && st.fontDevice == dev) return true;
		if(st.fontTex) { st.fontTex->Release(); st.fontTex = nullptr; }
		st.fontDevice = dev;

		const int texW = 256, texH = 128; // 16 cols x 6 rows (ASCII 32..127)
		st.cellW = 16;
		st.cellH = 20;

		HDC hdc = CreateCompatibleDC(nullptr);
		if(!hdc) return false;

		BITMAPINFO bmi;
		ZeroMemory(&bmi, sizeof(bmi));
		bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
		bmi.bmiHeader.biWidth       = texW;
		bmi.bmiHeader.biHeight      = -texH;
		bmi.bmiHeader.biPlanes      = 1;
		bmi.bmiHeader.biBitCount    = 32;
		bmi.bmiHeader.biCompression = BI_RGB;

		void * bits = nullptr;
		HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
		if(!bmp || !bits) { DeleteDC(hdc); return false; }

		HGDIOBJ oldBmp = SelectObject(hdc, bmp);
		HFONT font = CreateFontA(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
			DEFAULT_PITCH | FF_SWISS, "Segoe UI");
		if(!font) font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		HGDIOBJ oldFont = SelectObject(hdc, font);

		memset(bits, 0, texW * texH * 4);
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, RGB(255, 255, 255));

		for(int ch = 32; ch < 128; ch++)
		{
			const int idx = ch - 32;
			const int col = idx % 16;
			const int row = idx / 16;
			char c = (char)ch;
			SIZE sz = { 8, 16 };
			GetTextExtentPoint32A(hdc, &c, 1, &sz);
			st.glyphW[ch] = (float)(sz.cx > 0 ? sz.cx : 7);
			TextOutA(hdc, col * st.cellW + 1, row * st.cellH + 1, &c, 1);
		}

		SelectObject(hdc, oldFont);
		if(font) DeleteObject(font);
		SelectObject(hdc, oldBmp);

		IDirect3DTexture9 * tex = nullptr;
		HRESULT hr = dev->CreateTexture(texW, texH, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr);
		if(FAILED(hr) || !tex)
		{
			hr = dev->CreateTexture(texW, texH, 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &tex, nullptr);
		}
		if(FAILED(hr) || !tex)
		{
			char ebuf[96]; sprintf_s(ebuf, "KHA-OS: EnsureFont CreateTexture failed hr=0x%08X", (unsigned)hr); Log(ebuf);
			DeleteObject(bmp);
			DeleteDC(hdc);
			return false;
		}

		D3DLOCKED_RECT lr;
		if(SUCCEEDED(tex->LockRect(0, &lr, nullptr, 0)))
		{
			const DWORD * src = (const DWORD *)bits;
			for(int y = 0; y < texH; y++)
			{
				DWORD * dst = (DWORD *)((BYTE *)lr.pBits + y * lr.Pitch);
				for(int x = 0; x < texW; x++)
				{
					const DWORD px = src[y * texW + x];
					const BYTE alpha = (BYTE)(px & 0xFF);
					dst[x] = ((DWORD)alpha << 24) | 0x00FFFFFFu;
				}
			}
			tex->UnlockRect(0);
		}

		DeleteObject(bmp);
		DeleteDC(hdc);
		st.fontTex = tex;
		return true;
	}

	inline void DrawTextD3D(IDirect3DDevice9 * dev, float x, float y, DWORD color, const char * text)
	{
		if(!text || !text[0] || !EnsureFont(dev)) return;
		MenuState & st = St();
		dev->SetTexture(0, st.fontTex);
		dev->SetFVF(kTextFVF);

		float cx = x;
		const float tw = 256.0f, th = 128.0f;
		for(const char * p = text; *p; ++p)
		{
			unsigned char ch = (unsigned char)*p;
			if(ch < 32 || ch >= 128) ch = '?';
			const int idx = ch - 32;
			const int col = idx % 16;
			const int row = idx / 16;
			const float u0 = (float)(col * st.cellW) / tw;
			const float v0 = (float)(row * st.cellH) / th;
			const float u1 = (float)((col + 1) * st.cellW) / tw;
			const float v1 = (float)((row + 1) * st.cellH) / th;
			const float w = (float)st.cellW;
			const float h = (float)st.cellH;
			TextVert q[4] = {
				{ cx,     y,     0.0f, 1.0f, color, u0, v0 },
				{ cx + w, y,     0.0f, 1.0f, color, u1, v0 },
				{ cx,     y + h, 0.0f, 1.0f, color, u0, v1 },
				{ cx + w, y + h, 0.0f, 1.0f, color, u1, v1 }
			};
			dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(TextVert));
			cx += st.glyphW[ch];
		}
	}

	inline void RenderFrame(void * devicePtr, void * /*hwnd*/, int width, int height)
	{
		if(!IsMenuOpen() || !devicePtr) return;
		IDirect3DDevice9 * dev = (IDirect3DDevice9 *)devicePtr;

		IDirect3DStateBlock9 * sb = nullptr;
		HRESULT hrSb = dev->CreateStateBlock(D3DSBT_ALL, &sb);
		if(FAILED(hrSb) || !sb)
		{
			static volatile LONG s_sbErr = 0;
			if(InterlockedCompareExchange(&s_sbErr, 1, 0) == 0)
			{ char ebuf[96]; sprintf_s(ebuf, "KHA-OS: CreateStateBlock failed hr=0x%08X", (unsigned)hrSb); Log(ebuf); }
			return;
		}
		sb->Capture();

		if(width > 0 && height > 0)
		{
			D3DVIEWPORT9 vp = { 0, 0, (DWORD)width, (DWORD)height, 0.0f, 1.0f };
			dev->SetViewport(&vp);
		}
		dev->SetVertexDeclaration(nullptr);
		dev->SetVertexShader(nullptr);
		dev->SetPixelShader(nullptr);
		dev->SetRenderState(D3DRS_ZENABLE, FALSE);
		dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
		dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
		dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
		dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
		dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);
		dev->SetRenderState(D3DRS_LIGHTING, FALSE);
		dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
		dev->SetTexture(1, nullptr);
		dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
		dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
		dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
		dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
		dev->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);

		const HRESULT hrBegin = dev->BeginScene();
		const bool began = SUCCEEDED(hrBegin);
		static volatile LONG s_beginLogged = 0;
		if(InterlockedCompareExchange(&s_beginLogged, 1, 0) == 0)
		{ char bbuf[96]; sprintf_s(bbuf, "KHA-OS: BeginScene hr=0x%08X (began=%d)", (unsigned)hrBegin, (int)began); Log(bbuf); }

		MenuState & st = St();
		const float pw = 620.0f;
		const float ph = 430.0f;
		const float px = (width  > 0) ? ((float)width  - pw) * 0.5f : 100.0f;
		const float py = (height > 0) ? ((float)height - ph) * 0.5f : 80.0f;

		// Fundo e borda
		DrawRect(dev, px - 2, py - 2, pw + 4, ph + 4, 0xCC4DA3FFu);
		DrawRect(dev, px, py, pw, ph, 0xEB10141Bu);
		DrawRect(dev, px, py, pw, 42.0f, 0xFF17202Eu);
		DrawTextD3D(dev, px + 18.0f, py + 11.0f, 0xFFEAF2FFu, "NahIDWin  |  KHA OS");

		// Abas
		const int tc = TabCount();
		const float tabW = (pw - 24.0f) / (float)tc;
		for(int t = 0; t < tc; t++)
		{
			const float tx = px + 12.0f + tabW * t;
			const float ty = py + 50.0f;
			const DWORD bg = (t == st.tab) ? 0xFF2B5B91u : 0xFF1B2330u;
			DrawRect(dev, tx, ty, tabW - 4.0f, 30.0f, bg);
			DrawTextD3D(dev, tx + 10.0f, ty + 5.0f, (t == st.tab) ? 0xFFFFFFFFu : 0xFF9EB0C7u, TabName(t));
		}

		// Lista de opcoes (com scroll)
		const std::vector<int> idxs = TabItems(st.tab);
		const int visible = 9;
		const int maxScroll = ((int)idxs.size() > visible) ? ((int)idxs.size() - visible) : 0;
		if(st.selected >= (int)idxs.size()) st.selected = (int)idxs.size() - 1;
		if(st.selected < 0) st.selected = 0;
		if(st.selected < st.scroll) st.scroll = st.selected;
		if(st.selected >= st.scroll + visible) st.scroll = st.selected - visible + 1;
		if(st.scroll > maxScroll) st.scroll = maxScroll;
		if(st.scroll < 0) st.scroll = 0;

		const std::vector<MenuItem> & all = Items();
		float ry = py + 94.0f;
		for(int i = 0; i < visible && (st.scroll + i) < (int)idxs.size(); i++)
		{
			const int pos = st.scroll + i;
			const MenuItem & it = all[idxs[pos]];
			const bool sel = (pos == st.selected);
			DrawRect(dev, px + 16.0f, ry, pw - 32.0f, 30.0f, sel ? 0xFF263B57u : 0xAA171E29u);
			DrawTextD3D(dev, px + 26.0f, ry + 5.0f, sel ? 0xFFFFFFFFu : 0xFFD4E0EEu, it.label);
			char vbuf[64] = { 0 };
			FormatValue(it, vbuf, sizeof(vbuf));
			DrawTextD3D(dev, px + pw - 210.0f, ry + 5.0f, sel ? 0xFF8CD0FFu : 0xFFAABBD0u, vbuf);
			ry += 33.0f;
		}

		// Status / ajuda no rodape
		DrawRect(dev, px, py + ph - 38.0f, pw, 38.0f, 0xFF151C27u);
		if(st.status[0] && GetTickCount() < st.statusUntil)
		{
			DrawTextD3D(dev, px + 18.0f, py + ph - 29.0f, 0xFF7CE8A6u, st.status);
		}
		else
		{
			DrawTextD3D(dev, px + 18.0f, py + ph - 29.0f, 0xFF9EB0C7u,
				"W/S: mover  A/D: ajustar  Q/R: aba  E/Espaco: acao  PgUp/Dn: scroll  TAB/ESC: sair");
		}

		if(began) dev->EndScene();
		sb->Apply();
		sb->Release();
	}

	inline bool ProcessWndProc(void * /*hwnd*/, unsigned int msg, uintptr_t wParam, intptr_t /*lParam*/)
	{
		if(!IsMenuOpen()) return false;
		MenuState & st = St();
		const std::vector<int> idxs = TabItems(st.tab);
		const int count = (int)idxs.size();

		if(msg == WM_MOUSEWHEEL)
		{
			const short delta = HIWORD(wParam);
			if(delta > 0 && st.selected > 0) st.selected--;
			else if(delta < 0 && st.selected < count - 1) st.selected++;
			return true;
		}

		if(msg == WM_KEYUP || msg == WM_SYSKEYUP || msg == WM_SYSKEYDOWN)
		{
			switch((UINT)wParam)
			{
				case VK_ESCAPE: case VK_TAB: case 'W': case 'S': case 'A': case 'D':
				case 'Q': case 'R': case 'E': case VK_SPACE: case VK_RETURN:
				case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT: case VK_PRIOR: case VK_NEXT:
					return true;
			}
			return false;
		}
		if(msg != WM_KEYDOWN) return false;

		switch((UINT)wParam)
		{
			case VK_ESCAPE:
			case VK_TAB:
				InterlockedExchange(&OpenFlag(), 0);
				return true;

			case 'W':
			case VK_UP:
				if(count > 0) st.selected = (st.selected > 0) ? (st.selected - 1) : (count - 1);
				return true;

			case 'S':
			case VK_DOWN:
				if(count > 0) st.selected = (st.selected + 1) % count;
				return true;

			case 'Q':
				st.tab = (st.tab > 0) ? (st.tab - 1) : (TabCount() - 1);
				st.selected = 0; st.scroll = 0;
				return true;

			case 'R':
				st.tab = (st.tab + 1) % TabCount();
				st.selected = 0; st.scroll = 0;
				return true;

			case VK_PRIOR: // Page Up
				st.selected -= 5;
				if(st.selected < 0) st.selected = 0;
				return true;

			case VK_NEXT: // Page Down
				st.selected += 5;
				if(st.selected >= count) st.selected = (count > 0) ? (count - 1) : 0;
				return true;

			case 'A':
			case VK_LEFT:
				if(count > 0) AdjustItem(Items()[idxs[st.selected]], -1);
				return true;

			case 'D':
			case VK_RIGHT:
				if(count > 0) AdjustItem(Items()[idxs[st.selected]], 1);
				return true;

			case 'E':
			case VK_SPACE:
			case VK_RETURN:
				if(count > 0) AdjustItem(Items()[idxs[st.selected]], 0);
				return true;
		}
		return false;
	}
}
