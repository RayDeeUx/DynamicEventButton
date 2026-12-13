#include <Geode/modify/DailyLevelPage.hpp>
#include <Geode/modify/DailyLevelNode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/ui/LazySprite.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/ui/Label.hpp>

using namespace geode::prelude;

struct EventButtonData {
	int eventID;
	std::string eventName;
	std::string formattedURL;
};

// "test" or "icons"
constexpr std::string_view whichFolder = "icons";
// always make sure this says icons before publishing to index

static const std::unordered_map<TextureQuality, float> textureQualityToScaleForGangsterRapOnly {
	{kTextureQualityLow, .4f * .4f * 1.65f},
	{kTextureQualityMedium, .8f * .8f * .85f},
	{kTextureQualityHigh, 1.f * 1.f * 1.f},
};

// https://raw.githubusercontent.com/RayDeeUx/DynamicEventButtonData/main/{}/{}.png
// https://codeberg.org/RayDeeUx/DynamicEventButtonData/raw/branch/main/{}/{}.png

#define GITHUB(eventID) fmt::format("https://raw.githubusercontent.com/RayDeeUx/DynamicEventButtonData/main/{}/{}.png", whichFolder, eventID)
#define CODEBERG(eventID) fmt::format("https://codeberg.org/RayDeeUx/DynamicEventButtonData/raw/branch/main/{}/{}.png", whichFolder, eventID)

#define GET_BASIC_INFO(eventID, eventName)\
	const std::string& formattedURL = Mod::get()->getSettingValue<bool>("useGitHub") ? GITHUB(eventID) : CODEBERG(eventID);\
	EventButtonData currentEventData = { eventID, eventName, formattedURL };\

#define LOAD_LAZY_SPRITE(mcl, eventID, eventName)\
	GET_BASIC_INFO(eventID, eventName)\
	MyCreatorLayer::Fields* fields = mcl->m_fields.self();\
	fields->m_eventIcon = Ref(LazySprite::create({40.f, 40.f}, false));\
	fields->m_eventIcon->setLoadCallback([mcl, currentEventData](const Result<>& result) {\
		mcl->onEventLevelIconDownloadFinished(result, currentEventData);\
	});\
	fields->m_eventIcon->loadFromUrl(formattedURL)

#define FIND_CREATORLAYER_IF_NULL_RETURN\
	CreatorLayer* cl = CCScene::get()->getChildByType<CreatorLayer>(0);\
	if (!cl) return

#define FIND_EVENT_BUTTON_FROM(parent)\
	CCNode* eventButton = parent->querySelector("creator-buttons-menu > event-button");\
	if (!eventButton) return

#define FIND_CHILD_SPRITE_FROM(parent)\
	CCSprite* childSprite = parent->getChildByType<CCSprite>(0);\
	if (!childSprite) return

#define RESTORE_NODE_TRAITS(childSprite)\
	childSprite->setTag(-1);\
	childSprite->setOpacity(255);\
	childSprite->setCascadeColorEnabled(true);\
	childSprite->setCascadeOpacityEnabled(true);\
	for (CCNode* node : CCArrayExt<CCNode*>(childSprite->getChildren())) {\
		if (string::startsWith(node->getID(), "dynamic-event-"_spr)) node->removeMeAndCleanup();\
		else node->setSkewX(0.f);\
	}

#define SECURE_CONTAIN_PROTECT\
	FIND_CREATORLAYER_IF_NULL_RETURN;\
	FIND_EVENT_BUTTON_FROM(cl);\
	FIND_CHILD_SPRITE_FROM(eventButton);\
	RESTORE_NODE_TRAITS(childSprite)

bool globalLock = false;

class $modify(MyCreatorLayer, CreatorLayer) {
	struct Fields {
		geode::Ref<LazySprite> m_eventIcon;
		geode::Ref<LazySprite> m_eventIconShadow;
	};
	void fuckyourobtop(float) {
		if (globalLock) {
			log::info("[scheduled] probably busy doing the web request");
			return;
		}

		FIND_EVENT_BUTTON_FROM(this);
		FIND_CHILD_SPRITE_FROM(eventButton);

		if (childSprite->getTag() == 7252025 && childSprite->getUserFlag("already_replaced"_spr) && childSprite->getChildByID("dynamic-event-button"_spr)) {
			log::info("[scheduled] already replaced and there is a child node from this mod to prove it");
			return;
		}

		GameLevelManager* glm = GameLevelManager::get();
		glm->getGJDailyLevelState(GJTimedLevelType::Event);

		log::info("[scheduled] glm->m_activeEventID: {}", glm->m_activeEventID);

		GJGameLevel* eventLevel = glm->getSavedDailyLevel(glm->m_activeEventID);
		if (!eventLevel) return log::info("[scheduled] no event level found");

		log::info("[scheduled] eventLevel->m_levelName: {}", eventLevel->m_levelName);
		log::info("[scheduled] eventLevel->m_creatorName: {}", eventLevel->m_creatorName);
		log::info("[scheduled] eventLevel->m_normalPercent.value(): {}", eventLevel->m_normalPercent.value());
		if (eventLevel->m_normalPercent.value() > 99) {
			childSprite->setOpacity(255);
			this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
			return;
		}

		const bool alwaysSkeletal = Mod::get()->getSettingValue<bool>("alwaysSkeletal");
		const int currentEventID = alwaysSkeletal ? 15 : glm->m_activeEventID - 200000;
		const std::string& currentEventLevelName = alwaysSkeletal ? "Skeletal Shenanigans" : eventLevel->m_levelName;

		log::info("[scheduled] m_activeEventID (CURRENT EVENT ID): {}", currentEventID);
		log::info("[scheduled] currentEventLevelName: {}", currentEventLevelName);

		globalLock = true;
		log::info("[scheduled] setting globalLock to {}", globalLock);

		LOAD_LAZY_SPRITE(this, currentEventID, currentEventLevelName);
	}
	bool init() {
		if (!CreatorLayer::init()) return false;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return true;

		this->schedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
		this->addOnEnterCallback([cl = geode::Ref(this)]() {
			globalLock = false;
			log::info("[addOnExitCallback] setting globalLock to {}", globalLock);
			cl->schedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
			log::info("[addOnExitCallback] scheduling the func");
		});
		this->addOnExitCallback([cl = geode::Ref(this)]() {
			globalLock = false;
			log::info("[addOnExitCallback] setting globalLock to {}", globalLock);
			cl->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
			log::info("[addOnExitCallback] unscheduling the func");
		});
		this->addCleanupCallback([]() {
			globalLock = false;
			log::info("[addCleanupCallback] setting globalLock to {}", globalLock);
		});

		return true;
	}
	void onEventLevelIconDownloadFinished(const Result<>& result, EventButtonData eventButtonData) {
		Fields* fields = this->m_fields.self();
		const int currentEventID = eventButtonData.eventID;
		const std::string& currentEventName = eventButtonData.eventName;
		if (!fields || !fields->m_eventIcon) {
			this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
			globalLock = false;
			return log::error("[onEventLevelIconDownloadFinished] no fields or event icon found");
		}

		log::info("eventButtonData.formattedURL: {}", eventButtonData.formattedURL);

		if (result.isErr()) {
			log::info("could not load level icon for event level ID {} ({})", currentEventID, currentEventName);
			if (fields->m_eventIcon->getUserFlag("attempted-again"_spr)) {
				this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
				globalLock = false;
				return log::info("[onEventLevelIconDownloadFinished] giving up now, there's no point in trying a third time");
			}
			fields->m_eventIcon->setUserFlag("attempted-again"_spr, true);
			const int eventID = currentEventID;
			eventButtonData.formattedURL = Mod::get()->getSettingValue<bool>("useGitHub") ? CODEBERG(eventID) : GITHUB(eventID);
			log::info("trying again with {}", eventButtonData.formattedURL);
			fields->m_eventIcon->loadFromUrl(eventButtonData.formattedURL);
			return;
		}

		log::info("making event icon now. successful URL: {}", eventButtonData.formattedURL);

		FIND_EVENT_BUTTON_FROM(this) log::info("[onEventLevelIconDownloadFinished] could not find eventButton");
		FIND_CHILD_SPRITE_FROM(eventButton) log::info("[onEventLevelIconDownloadFinished] could not find childSprite");

		if (childSprite->getTag() == 7252025 && childSprite->getUserFlag("already_replaced"_spr) && childSprite->getChildByID("dynamic-event-button"_spr)) {
			globalLock = false;
			return log::info("childSprite already replaced");
		}
		for (CCNode* node : CCArrayExt<CCNode*>(childSprite->getChildren())) {
			if (string::startsWith(node->getID(), "dynamic-event-"_spr)) continue;
			node->setSkewX(90.f); // quasi-invisibility; aint nobody got time to change this node trait and i sure as hell won't store node traits in a new data structure
		}

		CategoryButtonSprite* replacementSprite = CategoryButtonSprite::create(fields->m_eventIcon);
		fields->m_eventIcon->setPosition({52.5f, 60.f});
		fields->m_eventIcon->setZOrder(1);
		if (currentEventID == 14) {
			// boomkitty + arclia special treatment
			fields->m_eventIcon->setScale(fields->m_eventIcon->getScale() * textureQualityToScaleForGangsterRapOnly.at(CCDirector::get()->getLoadedTextureQuality()));
			fields->m_eventIcon->setPositionX(50.f);
		} else {
			const CCSize originalSize = replacementSprite->getContentSize();
			const CCSize replacementSize = fields->m_eventIcon->getContentSize();
			const float xRatio = (originalSize.width - 25.f) / replacementSize.width;
			const float yRatio = (originalSize.height - 35.f) / replacementSize.height;
			fields->m_eventIcon->setScale(std::min(xRatio, yRatio));
		}

		fields->m_eventIconShadow = Ref(LazySprite::create({40.f, 40.f}, false));
		fields->m_eventIconShadow->setLoadCallback([this, eventButtonData, replacementSprite](const Result<>& shadowResult) {
			this->onEventLevelIconShadowDownloadFinished(shadowResult, eventButtonData, replacementSprite);
		});
		fields->m_eventIconShadow->loadFromUrl(eventButtonData.formattedURL);

		const bool wordWrapping = Mod::get()->getSettingValue<bool>("wordWrapping") && currentEventName.length() < 16;

		geode::Label* levelNameLabelShadow = geode::Label::create(currentEventName, "bigFont.fnt");
		levelNameLabelShadow->setExtraKerning(std::clamp<int>(static_cast<int>(Mod::get()->getSettingValue<int64_t>("kerning")), -5, 5));
		levelNameLabelShadow->setPosition({52.f + .85f, 22.5f - .85f});
		wordWrapping ? levelNameLabelShadow->setMaxWidth(80.f) : levelNameLabelShadow->setLimitLabelWidth(80.f, .5f, .0001f);
		levelNameLabelShadow->setColor({0, 0, 0});
		levelNameLabelShadow->setOpacity(128);
		replacementSprite->addChild(levelNameLabelShadow);

		geode::Label* levelNameLabel = geode::Label::create(currentEventName, "bigFont.fnt");
		levelNameLabel->setExtraKerning(levelNameLabelShadow->getExtraKerning());
		wordWrapping ? levelNameLabel->setMaxWidth(80.f) : levelNameLabel->setLimitLabelWidth(80.f, .5f, .0001f);
		levelNameLabel->setPosition({52.f, 22.5f});
		replacementSprite->addChild(levelNameLabel);

		// log::info("m_currentEventID: {}", GameLevelManager::get()->m_currentEventID);
		// log::info("m_activeEventID: {}", GameLevelManager::get()->m_activeEventID);
		// log::info("m_lastSeenEventID: {}", GameLevelManager::get()->m_lastSeenEventID);
		if (GameLevelManager::get()->m_activeEventID < GameLevelManager::get()->m_lastSeenEventID) {
			CCSprite* exMarkReplacement = CCSprite::createWithSpriteFrameName("exMark_001.png");
			exMarkReplacement->setID("stupid-ex-mark"_spr);
			exMarkReplacement->setPosition({20.f, 78.351f});
			#ifdef GEODE_IS_MOBILE
			exMarkReplacement->setPositionY(83.351f);
			#endif
			exMarkReplacement->setScale(.8f);
			replacementSprite->addChild(exMarkReplacement);
			exMarkReplacement->runAction(geode::cocos::CallFuncExt::create([foo = geode::Ref(exMarkReplacement)]() {
				foo->setZOrder(foo->getZOrder() + 2);
			}));
		}

		childSprite->addChildAtPosition(replacementSprite, Anchor::Center);
		levelNameLabel->setID("dynamic-event-label"_spr);
		replacementSprite->setID("dynamic-event-button"_spr);
		fields->m_eventIcon->setID("dynamic-event-icon"_spr);
		levelNameLabelShadow->setID("dynamic-event-label-shadow"_spr);

		childSprite->setUserFlag("already_replaced"_spr, true);
		childSprite->setCascadeOpacityEnabled(false);
		childSprite->setCascadeColorEnabled(false);
		childSprite->setTag(7252025);
		childSprite->setOpacity(0);

		if (Mod::get()->getSettingValue<bool>("noNameLabel")) {
			levelNameLabel->setVisible(false);
			levelNameLabelShadow->setVisible(false);
		}

		if (!wordWrapping) return;

		levelNameLabel->setAlignment(geode::Label::Alignment::Center);
		levelNameLabel->setScale(levelNameLabel->getScale() * 1.1f);
		levelNameLabel->setPositionY(levelNameLabel->getPositionY() + 2.f);
		levelNameLabel->setBreakWords(true);

		levelNameLabelShadow->setAlignment(geode::Label::Alignment::Center);
		levelNameLabelShadow->setScale(levelNameLabelShadow->getScale() * 1.1f);
		levelNameLabelShadow->setPositionY(levelNameLabelShadow->getPositionY() + 2.f);
		levelNameLabel->setBreakWords(true);
	}
	void onEventLevelIconShadowDownloadFinished(const Result<>& shadowResult, EventButtonData eventButtonData, CCSprite* replacementSprite) {
		const Fields* fields = this->m_fields.self();

		if (!fields || !fields->m_eventIconShadow || !fields->m_eventIcon) {
			this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
			globalLock = false;
			log::info("[onEventLevelIconShadowDownloadFinished] no m_eventIconShadow or m_eventIcon or fields");
			return;
		}

		log::info("eventButtonData.formattedURL: {}", eventButtonData.formattedURL);

		if (shadowResult.isErr()) {
			log::info("could not load level icon shadow for event level ID {} ({})", eventButtonData.eventID, eventButtonData.eventName);
			if (fields->m_eventIconShadow->getUserFlag("attempted-again"_spr)) {
				this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
				globalLock = false;
				log::info("[onEventLevelIconShadowDownloadFinished] giving up now, there's no point in trying a third time");
				return;
			}
			fields->m_eventIconShadow->setUserFlag("attempted-again"_spr, true);
			const int eventID = eventButtonData.eventID;
			eventButtonData.formattedURL = Mod::get()->getSettingValue<bool>("useGitHub") ? CODEBERG(eventID) : GITHUB(eventID);
			log::info("trying again with {}", eventButtonData.formattedURL);
			fields->m_eventIconShadow->loadFromUrl(eventButtonData.formattedURL);
			return;
		}

		log::info("making event icon shadow now. successful URL: {}", eventButtonData.formattedURL);

		replacementSprite->addChild(fields->m_eventIconShadow);

		fields->m_eventIconShadow->setOpacity(96);
		fields->m_eventIconShadow->setColor({0, 0, 0});
		fields->m_eventIconShadow->setScale(fields->m_eventIcon->getScale());
		fields->m_eventIconShadow->setZOrder(fields->m_eventIcon->getZOrder() - 1);
		fields->m_eventIconShadow->setPosition(fields->m_eventIcon->getPosition());
		fields->m_eventIconShadow->setPositionX(fields->m_eventIconShadow->getPositionX() + 2.f);
		fields->m_eventIconShadow->setPositionY(fields->m_eventIconShadow->getPositionY() - 1.5f);
		fields->m_eventIconShadow->setID("dynamic-event-icon-shadow"_spr);

		if (Mod::get()->getSettingValue<bool>("noNameLabel")) {
			fields->m_eventIcon->setPositionY(fields->m_eventIcon->getPositionY() - 7.5f);
			fields->m_eventIconShadow->setPositionY(fields->m_eventIconShadow->getPositionY() - 7.5f);
		}

		// this->unschedule(schedule_selector(MyCreatorLayer::fuckyourobtop));
		globalLock = false;
		log::info("[scheduled] setting globalLock to {}", globalLock);
	}
};

class $modify(MyDailyLevelNode, DailyLevelNode) {
	void onClaimReward(CCObject* sender) {
		if (!Mod::get()->getSettingValue<bool>("enabled")) return DailyLevelNode::onClaimReward(sender);
		if (!m_level) return DailyLevelNode::onClaimReward(sender);

		const int glmEventID = GameLevelManager::get()->m_eventID - 200000;
		const int eventID = m_level->m_dailyID.value() - 200000;

		log::info("[claim] eventID: {}", eventID);
		log::info("[claim] glmEventID: {}", glmEventID);

		DailyLevelNode::onClaimReward(sender);

		SECURE_CONTAIN_PROTECT;
	}
	bool init(GJGameLevel* level, DailyLevelPage* dlp, bool p2) {
		if (!DailyLevelNode::init(level, dlp, p2)) return false;
		if (!Mod::get()->getSettingValue<bool>("enabled")) return true;
		if (!level || !dlp) return true;

		const bool alwaysSkeletal = Mod::get()->getSettingValue<bool>("alwaysSkeletal");
		const int glmEventID = alwaysSkeletal ? 15 : GameLevelManager::get()->m_eventID - 200000;
		const int eventID = alwaysSkeletal ? 15 : level->m_dailyID.value() - 200000;
		const std::string& currentEventLevelName = alwaysSkeletal ? "Skeletal Shenanigans" : level->m_levelName;
		log::info("[init] eventID: {}", eventID);
		log::info("[init] glmEventID: {}", glmEventID);
		if (eventID > glmEventID && glmEventID > 0) return true;

		FIND_CREATORLAYER_IF_NULL_RETURN true;
		FIND_EVENT_BUTTON_FROM(cl) true;
		FIND_CHILD_SPRITE_FROM(eventButton) true;
		RESTORE_NODE_TRAITS(childSprite);

		MyCreatorLayer* mcl = static_cast<MyCreatorLayer*>(cl);
		LOAD_LAZY_SPRITE(mcl, eventID, currentEventLevelName);

		return true;
	}
};

class $modify(MyDailyLevelPage, DailyLevelPage) {
	void skipDailyLevel(DailyLevelNode* dnn, GJGameLevel* level) {
		if (!level) return DailyLevelPage::skipDailyLevel(dnn, level);
		if (!Mod::get()->getSettingValue<bool>("enabled")) return DailyLevelPage::skipDailyLevel(dnn, level);

		const int glmEventID = GameLevelManager::get()->m_eventID - 200000;
		const int eventID = level->m_dailyID.value() - 200000;

		log::info("[skip] eventID: {}", eventID);
		log::info("[skip] glmEventID: {}", glmEventID);

		DailyLevelPage::skipDailyLevel(dnn, level);

		SECURE_CONTAIN_PROTECT;
	}
};

$on_mod(Loaded) {
	// nudge the game to wake up so that this mod can get the current event level's ID from the save file
	// if this line gets removed, so help me god, i will find your addresses (IPv4, IPv6, email, and IRL)
	GameLevelManager::get()->getGJDailyLevelState(GJTimedLevelType::Event);
	Mod::get()->setLoggingEnabled(Mod::get()->getSettingValue<bool>("logging"));
	listenForSettingChanges<bool>("logging", [](const bool newLogging) {
		Mod::get()->setLoggingEnabled(newLogging);
	});
}
