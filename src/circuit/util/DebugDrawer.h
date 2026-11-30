/*
 * DebugDrawer.h
 *
 *  Created on: Aug 21, 2015
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_DEBUGDRAWER_H_
#define SRC_CIRCUIT_UTIL_DEBUGDRAWER_H_

#include "System/Threading/SpringThreading.h"

#include <SDL.h>
#include <map>
#include <set>

class SSkirmishAICallback;
namespace springai {
	class Debug;
}

namespace circuit {

class CCircuitAI;

// Debug-only visualization helper: engine overlay textures and local SDL
// windows expose internal maps, but do not change AI decisions. Window IDs
// identify resources owned by this helper until deleted or released.
class CDebugDrawer final {
public:
	CDebugDrawer(CCircuitAI* circuit, const struct SSkirmishAICallback* sAICallback);
	~CDebugDrawer();

	int AddOverlayTexture(const float* texData, int w, int h);
// ---- Missing springai::Debug functions ---- BEGIN
	void UpdateOverlayTexture(int overlayTextureId, const float* texData, int x, int y, int w, int h);
	void DelOverlayTexture(int overlayTextureId);
	void SetOverlayTexturePos(int overlayTextureId, float x, float y);
	void SetOverlayTextureSize(int overlayTextureId, float w, float h);
	void SetOverlayTextureLabel(int overlayTextureId, const char* texLabel);
// ---- Missing springai::Debug functions ---- END

	int Init();
	void Release();
	Uint32 AddSDLWindow(int width, int height, const char* label);
	void DelSDLWindow(Uint32 windowId);
	// DrawMap reads one normalized float per pixel and applies colorMod;
	// DrawTex reads three normalized floats (RGB) per pixel. The caller supplies
	// enough values for the dimensions used when creating the window.
	void DrawMap(Uint32 windowId, const float* texData, SDL_Color colorMod = {255, 0, 0, 0});
	void DrawTex(Uint32 windowId, const float* texData);

	bool HasWindow(Uint32 windowId);
	void NeedRefresh(Uint32 windowId);
	void Refresh();
	static int WindowEventFilter(void* userdata, SDL_Event* event);

private:
	CCircuitAI* circuit;
	const struct SSkirmishAICallback* sAICallback;
	springai::Debug* debug;

	bool isInitialized;
	struct SWindow {
		SDL_Window* window;
		SDL_GLContext glcontext;
		SDL_Renderer* renderer;
		SDL_Texture* texture;
	};
	std::map<Uint32, SWindow*> windows;
	static std::map<Uint32, SWindow> allWindows;
	static spring::mutex wndMutex;
	static unsigned int ddCounter;
	static std::set<Uint32> needRefresh;
};

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_DEBUGDRAWER_H_
