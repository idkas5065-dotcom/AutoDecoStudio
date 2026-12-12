#include "Popup.hpp"
#include "Themes.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <random>

AutoDecoPopup* AutoDecoPopup::create(LevelEditorLayer* lel) {
	auto ret = new AutoDecoPopup();
	if (ret && ret->initAnchored(460.f, 300.f, lel, "GJ_square02.png")) {
		ret->autorelease();
		return ret;
	}
	CC_SAFE_DELETE(ret);
	return nullptr;
}

bool AutoDecoPopup::setup(LevelEditorLayer* lel) {
	m_lel = lel;
	this->setTitle("AutoDeco Studio");
	m_p.seed = (uint32_t)std::random_device{}();

	auto menu = CCMenu::create();
	menu->setPosition({0, 0});
	m_mainLayer->addChild(menu, 5);

	buildThemeList();

	const float cx = 347.f;

	// preview + nombre del tema
	m_preview = CCNode::create();
	m_preview->setPosition({252, 186});
	m_mainLayer->addChild(m_preview);

	m_themeName = CCLabelBMFont::create("", "goldFont.fnt");
	m_themeName->setPosition({cx, 174});
	m_mainLayer->addChild(m_themeName);

	// sliders
	m_densityLbl = CCLabelBMFont::create("", "bigFont.fnt");
	m_densityLbl->setScale(.38f);
	m_densityLbl->setPosition({cx, 160});
	m_mainLayer->addChild(m_densityLbl);
	auto s1 = Slider::create(this, menu_selector(AutoDecoPopup::onDensity), .6f);
	s1->setPosition({cx, 148});
	s1->setValue(m_p.density);
	m_mainLayer->addChild(s1);

	m_scaleLbl = CCLabelBMFont::create("", "bigFont.fnt");
	m_scaleLbl->setScale(.38f);
	m_scaleLbl->setPosition({cx, 134});
	m_mainLayer->addChild(m_scaleLbl);
	auto s2 = Slider::create(this, menu_selector(AutoDecoPopup::onScale), .6f);
	s2->setPosition({cx, 122});
	s2->setValue(m_p.scaleVar);
	m_mainLayer->addChild(s2);

	// toggles
	struct T { const char* n; int tag; bool on; float x; };
	T toggles[3] = {
		{"Recolor", 1, m_p.recolor, 256.f},
		{"Solo sel.", 2, m_p.selectionOnly, 328.f},
		{"Glow", 3, m_p.glow, 405.f},
	};
	for (auto& t : toggles) {
		auto tg = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(AutoDecoPopup::onToggle), .5f);
		tg->setTag(t.tag);
		tg->toggle(t.on);
		tg->setPosition({t.x, 100});
		menu->addChild(tg);
		auto l = CCLabelBMFont::create(t.n, "bigFont.fnt");
		l->setScale(.3f);
		l->setAnchorPoint({0, .5f});
		l->setPosition({t.x + 13, 100});
		m_mainLayer->addChild(l);
	}

	// seed
	m_seedLbl = CCLabelBMFont::create("", "chatFont.fnt");
	m_seedLbl->setScale(.6f);
	m_seedLbl->setPosition({cx, 82});
	m_mainLayer->addChild(m_seedLbl);

	// botones
	auto mkBtn = [&](const char* txt, float scale, CCPoint pos, SEL_MenuHandler cb) {
		auto spr = ButtonSprite::create(txt);
		spr->setScale(scale);
		auto b = CCMenuItemSpriteExtra::create(spr, this, cb);
		b->setPosition(pos);
		menu->addChild(b);
	};
	mkBtn("Tema azar", .5f, {292, 62}, menu_selector(AutoDecoPopup::onRandomTheme));
	mkBtn("Nueva seed", .5f, {402, 62}, menu_selector(AutoDecoPopup::onNewSeed));
	mkBtn("Generar", .75f, {300, 28}, menu_selector(AutoDecoPopup::onGenerate));
	mkBtn("Deshacer", .6f, {402, 28}, menu_selector(AutoDecoPopup::onUndo));

	selectTheme(0);
	return true;
}

void AutoDecoPopup::buildThemeList() {
	auto const& themes = allThemes();
	const float W = 220.f, H = 225.f;

	auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
	bg->setColor({0, 0, 0});
	bg->setOpacity(100);
	bg->setContentSize({W + 8, H + 8});
	bg->setAnchorPoint({0, 0});
	bg->setPosition({10, 12});
	m_mainLayer->addChild(bg);

	auto scroll = ScrollLayer::create({W, H});
	scroll->setPosition({14, 16});
	m_mainLayer->addChild(scroll, 2);

	size_t rows = (themes.size() + 1) / 2;
	float contentH = std::max(H, rows * 50.f + 4.f);
	scroll->m_contentLayer->setContentSize({W, contentH});

	auto menu = CCMenu::create();
	menu->setPosition({0, 0});
	menu->setContentSize({W, contentH});
	scroll->m_contentLayer->addChild(menu);

	m_selBox = CCLayerColor::create(ccc4(255, 255, 255, 255), 108, 50);
	menu->addChild(m_selBox, -1);

	for (size_t i = 0; i < themes.size(); i++) {
		auto const& t = themes[i];
		auto node = CCNode::create();
		node->setContentSize({104, 46});

		auto base = CCLayerColor::create(ccc4(hexColor(t.bg).r, hexColor(t.bg).g, hexColor(t.bg).b, 255), 104, 46);
		node->addChild(base);
		auto gr = CCLayerColor::create(ccc4(hexColor(t.ground).r, hexColor(t.ground).g, hexColor(t.ground).b, 255), 104, 8);
		node->addChild(gr);

		uint32_t cols[4] = {t.c1, t.c2, t.c3, t.c4};
		for (int k = 0; k < 4; k++) {
			auto c = hexColor(cols[k]);
			auto sw = CCLayerColor::create(ccc4(c.r, c.g, c.b, 255), 14, 10);
			sw->setPosition({8.f + k * 23.f, 10});
			node->addChild(sw);
		}
		auto lbl = CCLabelBMFont::create(t.name, "bigFont.fnt");
		lbl->limitLabelWidth(96.f, .4f, .1f);
		lbl->setPosition({52, 33});
		node->addChild(lbl);

		auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(AutoDecoPopup::onTheme));
		btn->setTag((int)i);
		float x = 56.f + (i % 2) * 108.f;
		float y = contentH - 4.f - 25.f - (i / 2) * 50.f;
		btn->setPosition({x, y});
		menu->addChild(btn);
		m_cells.push_back(btn);
	}
	scroll->m_contentLayer->setPositionY(H - contentH);
}

void AutoDecoPopup::selectTheme(size_t idx) {
	m_p.themeIdx = idx;
	if (idx < m_cells.size() && m_selBox) {
		auto p = m_cells[idx]->getPosition();
		m_selBox->setPosition({p.x - 54.f, p.y - 25.f});
	}
	refreshPreview();
	m_densityLbl->setString(fmt::format("Densidad: {}%", (int)(m_p.density * 100)).c_str());
	m_scaleLbl->setString(fmt::format("Variacion: {}%", (int)(m_p.scaleVar * 100)).c_str());
	m_seedLbl->setString(fmt::format("Seed: {}", m_p.seed).c_str());
}

void AutoDecoPopup::refreshPreview() {
	auto const& t = allThemes()[m_p.themeIdx];
	m_preview->removeAllChildren();

	auto mk = [&](uint32_t hex, float w, float h, float x, float y) {
		auto c = hexColor(hex);
		auto l = CCLayerColor::create(ccc4(c.r, c.g, c.b, 255), w, h);
		l->setPosition({x, y});
		m_preview->addChild(l);
	};
	mk(t.bg, 190, 64, 0, 0);
	uint32_t cols[4] = {t.c1, t.c2, t.c3, t.c4};
	float hs[4] = {22, 36, 28, 40};
	for (int i = 0; i < 4; i++) mk(cols[i], 26, hs[i], 14.f + i * 44.f, 12);
	mk(t.ground, 190, 12, 0, 0);

	m_themeName->setString(fmt::format("{}", t.name).c_str());
	m_themeName->limitLabelWidth(190.f, .55f, .2f);
}

void AutoDecoPopup::onTheme(CCObject* s) { selectTheme(static_cast<CCNode*>(s)->getTag()); }

void AutoDecoPopup::onDensity(CCObject* s) {
	m_p.density = static_cast<SliderThumb*>(s)->getValue();
	m_densityLbl->setString(fmt::format("Densidad: {}%", (int)(m_p.density * 100)).c_str());
}

void AutoDecoPopup::onScale(CCObject* s) {
	m_p.scaleVar = static_cast<SliderThumb*>(s)->getValue();
	m_scaleLbl->setString(fmt::format("Variacion: {}%", (int)(m_p.scaleVar * 100)).c_str());
}

void AutoDecoPopup::onToggle(CCObject* s) {
	auto t = static_cast<CCMenuItemToggler*>(s);
	bool on = !t->isToggled();
	switch (t->getTag()) {
		case 1: m_p.recolor = on; break;
		case 2: m_p.selectionOnly = on; break;
		case 3: m_p.glow = on; break;
	}
}

void AutoDecoPopup::onRandomTheme(CCObject*) {
	selectTheme(std::random_device{}() % allThemes().size());
}

void AutoDecoPopup::onNewSeed(CCObject*) {
	m_p.seed = (uint32_t)std::random_device{}();
	m_seedLbl->setString(fmt::format("Seed: {}", m_p.seed).c_str());
}

void AutoDecoPopup::onGenerate(CCObject*) {
	auto r = runAutoDeco(m_lel, m_p);
	if (r.created > 0) {
		Notification::create(fmt::format("AutoDeco: {} objetos creados", r.created), NotificationIcon::Success)->show();
	} else {
		FLAlertLayer::create("AutoDeco",
			"No se creo ninguna decoracion.\n"
			"Agrega IDs de deco en los <cy>ajustes del mod</c> (IDs personalizados) "
			"y asegurate de tener bloques solidos en el nivel.", "OK")->show();
	}
}

void AutoDecoPopup::onUndo(CCObject*) {
	if (!canUndoAutoDeco()) {
		Notification::create("Nada que deshacer", NotificationIcon::Warning)->show();
		return;
	}
	undoAutoDeco(m_lel);
	Notification::create("Ultima generacion deshecha", NotificationIcon::Success)->show();
}
