#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include "Popup.hpp"

using namespace geode::prelude;

class $modify(AutoDecoEditorUI, EditorUI) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorUI::init(lel)) return false;
		clearAutoDecoUndo();

		auto spr = ButtonSprite::create("AutoDeco");
		spr->setScale(.55f);
		auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoEditorUI::onAutoDeco));
		btn->setID("autodeco-button"_spr);

		auto menu = CCMenu::create();
		menu->setID("autodeco-menu"_spr);
		auto win = CCDirector::get()->getWinSize();
		menu->setPosition({62.f, win.height - 18.f}); // cambia esto si quieres moverlo
		menu->addChild(btn);
		this->addChild(menu, 100);
		return true;
	}

	void onAutoDeco(CCObject*) {
		if (auto p = AutoDecoPopup::create(m_editorLayer)) p->show();
	}
};
