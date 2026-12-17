// KhaosHost.h - Integracao inicial com o KHA-OS API v2 (Skyrim LE, Win32).
// Fase 1: expoe os simbolos exigidos pelo KHAOS.dll e mantem o estado de host/menu.
// Fase 2: o painel D3D9 completo de configuracao (lendo/gravando NahIDWin.ini) sera desenhado aqui.
#pragma once

#include "KhaosAPI.h"

namespace KhaosHost
{
	inline volatile LONG & HostedFlag() { static volatile LONG s = 0; return s; }
	inline volatile LONG & OpenFlag()   { static volatile LONG s = 0; return s; }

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
		out->description    = "Poise, Posture, Stamina e Parry nativos (KHA-OS ready)";
		return true;
	}

	inline void SetHosted(bool hosted)
	{
		InterlockedExchange(&HostedFlag(), hosted ? 1 : 0);
	}

	inline void ToggleMenu()
	{
		for(;;)
		{
			const LONG cur = OpenFlag();
			if(InterlockedCompareExchange(&OpenFlag(), cur ? 0 : 1, cur) == cur) break;
		}
	}

	inline bool IsMenuOpen()
	{
		return OpenFlag() != 0;
	}

	inline void RenderFrame(void * /*device*/, void * /*hwnd*/, int /*width*/, int /*height*/)
	{
		// Fase 2: renderizacao do painel D3D9 proprio do NahIDWin (estilo RunicKhaosMenu.inl)
	}

	inline bool ProcessWndProc(void * /*hwnd*/, unsigned int /*msg*/, uintptr_t /*wParam*/, intptr_t /*lParam*/)
	{
		// Fase 2: captura de rato/teclado quando o painel D3D9 estiver aberto
		return false;
	}
}
