#include "Generator.hpp"
#include "Themes.hpp"
#include <random>
#include <sstream>
#include <unordered_set>

using namespace geode::prelude;

namespace {
	constexpr float G = 30.f;       // tamano de celda del editor
	constexpr int CH_BASE = 991;    // canales 991-994 = paleta, 995 = glow aditivo

	std::vector<Ref<GameObject>> s_last;
	std::unordered_set<int> s_bad;  // IDs que no son decoracion (cache)

	struct Pools { std::vector<int> top, bg; };

	// Pools por estilo. Si algun ID no es decoracion en tu version, el filtro
	// de seguridad lo descarta solo. Puedes agregar mas en los ajustes del mod.
	Pools poolsFor(Style s) {
		Pools p;
		switch (s) {
			case Style::Organic:    p.top = {18, 19, 20};     p.bg = {211, 212, 213}; break;
			case Style::Neon:       p.top = {19, 20};         p.bg = {212, 213, 214}; break;
			case Style::Cosmic:     p.top = {20, 19};         p.bg = {211, 214, 215}; break;
			case Style::Industrial: p.top = {18, 20};         p.bg = {212, 213, 216}; break;
			case Style::Minimal:    p.top = {19};             p.bg = {211, 212};      break;
			case Style::Fire:       p.top = {18, 19, 20, 18}; p.bg = {213, 214};      break;
			case Style::Ice:        p.top = {20, 19};         p.bg = {211, 215};      break;
			case Style::Candy:      p.top = {19, 18};         p.bg = {212, 214, 215}; break;
			case Style::Mystic:     p.top = {18, 20};         p.bg = {211, 213, 216}; break;
			case Style::Retro:      p.top = {19, 18};         p.bg = {212, 216};      break;
		}
		return p;
	}

	std::vector<int> customIds() {
		std::vector<int> out;
		auto s = Mod::get()->getSettingValue<std::string>("custom-ids");
		std::stringstream ss(s);
		std::string tok;
		while (std::getline(ss, tok, ',')) {
			tok = utils::string::trim(tok);
			if (auto r = numFromString<int>(tok); r.isOk() && r.unwrap() > 0) out.push_back(r.unwrap());
		}
		return out;
	}

	void setChannel(LevelEditorLayer* lel, int id, ccColor3B c, bool blend = false) {
		GJEffectManager* mgrs[2] = {
			lel->m_effectManager,
			lel->m_levelSettings ? lel->m_levelSettings->m_effectManager : nullptr
		};
		for (auto m : mgrs) {
			if (!m) continue;
			auto a = m->getColorAction(id);
			if (!a) continue;
			a->m_color = c;
			a->m_fromColor = c;
			a->m_toColor = c;
			a->m_blending = blend;
		}
	}

	int64_t key(int cx, int cy) { return ((int64_t)cx << 32) ^ (int64_t)(uint32_t)cy; }
}

GenResult runAutoDeco(LevelEditorLayer* lel, GenParams const& P) {
	GenResult res;
	if (!lel || !lel->m_objects) return res;

	auto const& themes = allThemes();
	auto const& th = themes[P.themeIdx % themes.size()];
	std::mt19937 rng(P.seed);
	auto rf = [&]() { return std::uniform_real_distribution<float>(0.f, 1.f)(rng); };
	auto rr = [&](float a, float b) { return a + (b - a) * rf(); };

	int maxObj = (int)Mod::get()->getSettingValue<int64_t>("max-objects");

	// ---- colores ----
	ccColor3B pal[4] = { hexColor(th.c1), hexColor(th.c2), hexColor(th.c3), hexColor(th.c4) };
	for (int i = 0; i < 4; i++) setChannel(lel, CH_BASE + i, pal[i]);
	setChannel(lel, CH_BASE + 4, pal[0], true); // glow aditivo
	if (P.recolor) {
		setChannel(lel, 1000, hexColor(th.bg));
		setChannel(lel, 1001, hexColor(th.ground));
		setChannel(lel, 1009, hexColor(th.ground));
		setChannel(lel, 1002, pal[0]);
	}

	// ---- pools ----
	auto pools = poolsFor(th.style);
	for (int id : customIds()) { pools.top.push_back(id); pools.bg.push_back(id); }

	// ---- analisis del nivel ----
	std::unordered_set<int64_t> solid;
	for (auto o : CCArrayExt<GameObject*>(lel->m_objects)) {
		if (o->m_objectType != GameObjectType::Solid) continue;
		auto p = o->getPosition();
		solid.insert(key((int)floorf(p.x / G), (int)floorf(p.y / G)));
	}

	CCArray* src = nullptr;
	if (P.selectionOnly && lel->m_editorUI) src = lel->m_editorUI->getSelectedObjects();
	if (!src || src->count() == 0) src = lel->m_objects;

	float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
	for (auto o : CCArrayExt<GameObject*>(src)) {
		auto p = o->getPosition();
		minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
		minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
	}

	s_last.clear();

	auto place = [&](std::vector<int> const& pool, CCPoint pos, float rot, float sc, int ci) {
		if (res.created >= maxObj || pool.empty()) return;
		for (int tries = 0; tries < 4; ++tries) {
			int id = pool[rng() % pool.size()];
			if (s_bad.count(id)) continue;
			auto obj = lel->createObject(id, pos, false);
			if (!obj) { s_bad.insert(id); continue; }
			if (obj->m_objectType != GameObjectType::Decoration) { // filtro de seguridad
				lel->removeObject(obj, true);
				s_bad.insert(id);
				res.rejected++;
				continue;
			}
			obj->setRotation(rot);
			obj->setScale(sc);
			if (obj->m_baseColor) obj->m_baseColor->m_colorID = CH_BASE + ci;
			obj->m_zLayer = ZLayer::B2; // detras de los bloques
			s_last.push_back(obj);
			res.created++;
			return;
		}
	};

	float d = P.density;
	auto sc = [&]() { return 0.7f + rf() * (0.2f + 1.0f * P.scaleVar); };
	auto colorIdx = [&](int cx) {
		if (P.glow && rf() < 0.22f) return 4;               // capa glow
		return (((cx / 10) + (int)(rf() * 1.6f)) & 3);      // gradiente por X
	};

	// ---- decoracion de bordes ----
	for (auto o : CCArrayExt<GameObject*>(src)) {
		if (o->m_objectType != GameObjectType::Solid) continue;
		auto p = o->getPosition();
		int cx = (int)floorf(p.x / G), cy = (int)floorf(p.y / G);
		bool up = !solid.count(key(cx, cy + 1));
		bool dn = !solid.count(key(cx, cy - 1));
		bool lf = !solid.count(key(cx - 1, cy));
		bool rt = !solid.count(key(cx + 1, cy));

		if (up && rf() < d * 0.85f) place(pools.top, {p.x + rr(-8, 8), p.y + 15.f + rr(0, 4)}, rr(-12, 12), sc(), colorIdx(cx));
		if (dn && rf() < d * 0.55f) place(pools.top, {p.x + rr(-8, 8), p.y - 15.f - rr(0, 4)}, 180.f + rr(-12, 12), sc(), colorIdx(cx));
		if (lf && rf() < d * 0.35f) place(pools.top, {p.x - 15.f, p.y + rr(-8, 8)}, -90.f + rr(-12, 12), sc(), colorIdx(cx));
		if (rt && rf() < d * 0.35f) place(pools.top, {p.x + 15.f, p.y + rr(-8, 8)}, 90.f + rr(-12, 12), sc(), colorIdx(cx));
	}

	// ---- atmosfera de fondo ----
	if (maxX > minX) {
		float chance = d * 0.09f;
		for (float x = minX; x <= maxX; x += G * 2) {
			for (float y = minY - 60.f; y <= maxY + 120.f; y += G * 2) {
				if (rf() > chance) continue;
				int cx = (int)floorf(x / G), cy = (int)floorf(y / G);
				if (solid.count(key(cx, cy))) continue;
				place(pools.bg, {x + rr(-10, 10), y + rr(-10, 10)}, rr(0, 360), 0.6f + rf() * (0.6f + P.scaleVar * 1.2f), colorIdx(cx));
			}
		}
	}

	return res;
}

void undoAutoDeco(LevelEditorLayer* lel) {
	if (!lel || !lel->m_objects) { s_last.clear(); return; }
	for (auto& o : s_last) {
		if (o && lel->m_objects->containsObject(o)) lel->removeObject(o, true);
	}
	s_last.clear();
}

void clearAutoDecoUndo() { s_last.clear(); }
bool canUndoAutoDeco() { return !s_last.empty(); }
