#pragma once
#include <Geode/Geode.hpp>
#include "Generator.hpp"

using namespace geode::prelude;

class AutoDecoPopup : public Popup<LevelEditorLayer*> {
protected:
	LevelEditorLayer* m_lel = nullptr;
	GenParams m_p;
	CCNode* m_preview = nullptr;
	CCLayerColor* m_selBox = nullptr;
	CCLabelBMFont* m_themeName = nullptr;
	CCLabelBMFont* m_densityLbl = nullptr;
	CCLabelBMFont* m_scaleLbl = nullptr;
	CCLabelBMFont* m_seedLbl = nullptr;
	std::vector<CCMenuItemSpriteExtra*> m_cells;

	bool setup(LevelEditorLayer* lel) override;
	void buildThemeList();
	void refreshPreview();
	void selectTheme(size_t idx);

	void onTheme(CCObject*);
	void onDensity(CCObject*);
	void onScale(CCObject*);
	void onToggle(CCObject*);
	void onGenerate(CCObject*);
	void onRandomTheme(CCObject*);
	void onNewSeed(CCObject*);
	void onUndo(CCObject*);

public:
	static AutoDecoPopup* create(LevelEditorLayer* lel);
};
