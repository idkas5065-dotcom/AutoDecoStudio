#pragma once
#include <Geode/Geode.hpp>

struct GenParams {
	size_t themeIdx = 0;
	float density = 0.5f;
	float scaleVar = 0.5f;
	bool recolor = true;
	bool selectionOnly = false;
	bool glow = true;
	uint32_t seed = 1234;
};

struct GenResult {
	int created = 0;
	int rejected = 0;
};

GenResult runAutoDeco(LevelEditorLayer* lel, GenParams const& params);
void undoAutoDeco(LevelEditorLayer* lel);
void clearAutoDecoUndo();
bool canUndoAutoDeco();
