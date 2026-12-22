#include "MenuTheme.hpp"
#include "MenuPalette.hpp"
#include <Geode/modify/CCLayer.hpp>
#include <Geode/modify/CCMenu.hpp>
#include <Geode/modify/CustomListView.hpp>
#include <Geode/modify/FLAlertLayer.hpp>
#include <Geode/modify/GJCommentListLayer.hpp>
#include <Geode/modify/GJListLayer.hpp>

using namespace geode::prelude;

namespace {
    using menuTheme::Skin;
    constexpr ccColor3B panel{49, 40, 58};
    constexpr ccColor3B inset{26, 25, 35};
    constexpr ccColor3B search{83, 65, 109};
    constexpr ccColor3B gold{255, 214, 70};
    bool useTheme = false;
    bool wasEnabled = false;

    // Stop at the closest popup. A mod popup over a supported menu is
    // still its own UI, as are the editor, vaults and gameplay.
    bool supported(CCNode* node) {
        for (; node; node = node->getParent()) {
            if (typeinfo_cast<FLAlertLayer*>(node)) {
                return typeid(*node) == typeid(FLAlertLayer) ||
                    typeinfo_cast<MoreOptionsLayer*>(node) || typeinfo_cast<VideoOptionsLayer*>(node) ||
                    typeinfo_cast<MoreVideoOptionsLayer*>(node) || typeinfo_cast<MoreSearchLayer*>(node) ||
                    typeinfo_cast<ProfilePage*>(node) || typeinfo_cast<InfoLayer*>(node) ||
                    typeinfo_cast<LevelLeaderboard*>(node) || typeinfo_cast<NotificationsPage*>(node) ||
                    typeinfo_cast<ChallengesPage*>(node) || typeinfo_cast<DailyLevelPage*>(node) ||
                    typeinfo_cast<MessagesProfilePage*>(node) || typeinfo_cast<MessageThreadsPage*>(node) ||
                    typeinfo_cast<FRequestProfilePage*>(node) || typeinfo_cast<FriendsProfilePage*>(node) ||
                    typeinfo_cast<GJMessagePopup*>(node) || typeinfo_cast<GJWriteMessagePopup*>(node) ||
                    typeinfo_cast<FriendRequestPopup*>(node) || typeinfo_cast<ShareCommentLayer*>(node) ||
                    typeinfo_cast<SongInfoLayer*>(node) || typeinfo_cast<SongOptionsLayer*>(node);
            }
            if (typeinfo_cast<GJDropDownLayer*>(node))
                return typeinfo_cast<OptionsLayer*>(node) || typeinfo_cast<AccountLayer*>(node) ||
                    typeinfo_cast<SupportLayer*>(node) || typeinfo_cast<StatsLayer*>(node) ||
                    typeinfo_cast<AchievementsLayer*>(node) || typeinfo_cast<SongsLayer*>(node);
            if (typeinfo_cast<CCScene*>(node->getParent()))
                return typeinfo_cast<MenuLayer*>(node) || typeinfo_cast<CreatorLayer*>(node) ||
                    typeinfo_cast<GJGarageLayer*>(node) || typeinfo_cast<LevelSelectLayer*>(node) ||
                    typeinfo_cast<LevelSearchLayer*>(node) || typeinfo_cast<LevelBrowserLayer*>(node) ||
                    typeinfo_cast<LevelInfoLayer*>(node) || typeinfo_cast<EditLevelLayer*>(node) ||
                    typeinfo_cast<LevelListLayer*>(node) || typeinfo_cast<LeaderboardsLayer*>(node);
        }
        return false;
    }

    void paint(CCNode* node, Skin skin) {
        if (!node || (!typeinfo_cast<CCSprite*>(node) && !typeinfo_cast<CCSpriteBatchNode*>(node))) return;
        auto original = static_cast<CCGLProgram*>(node->getUserObject("original-program"_spr));
        if (!useTheme) {
            if (original) {
                node->setShaderProgram(original);
                node->setUserObject("original-program"_spr, nullptr);
            }
            return;
        }
        if (original || !node->getShaderProgram()) return;
        if (auto program = menuTheme::palette(skin)) {
            node->setUserObject("original-program"_spr, node->getShaderProgram());
            node->setShaderProgram(program);
        }
    }

    // Sprite sheets can contain the icon, caption and base in one image.
    // For composite buttons only change the base, never the text or icon.
    void styleButton(CCNode* image, Skin skin) {
        if (!image || typeinfo_cast<CCLabelBMFont*>(image)) return;
        if (auto button = typeinfo_cast<ButtonSprite*>(image); button && button->m_BGSprite)
            image = button->m_BGSprite;
        if (auto nine = typeinfo_cast<CCScale9Sprite*>(image))
            paint(nine->getChildByType<CCSpriteBatchNode>(0), skin);
        else
            paint(image, skin);
    }

    void styleItem(CCMenu* menu, CCNode* child) {
        auto const& id = menu->getID();
        if (id == "socials-menu" || id == "category-menu" || id == "navdot-menu" ||
            id == "player-menu" || id == "stats-menu" || child->getID().find('/') != std::string::npos) return;
        bool tab = typeinfo_cast<LeaderboardsLayer*>(menu->getParent()) &&
            (id == "top-100-menu" || id == "friends-menu" || id == "global-menu" || id == "creators-menu");
        bool frame = (id == "main-menu" && typeinfo_cast<MenuLayer*>(menu->getParent())) ||
            id == "new-level-menu" || id == "profile-menu";
        auto skin = tab ? Skin::Tab : frame ? Skin::Frame : Skin::Button;
        auto style = [skin](CCMenuItemSpriteExtra* item) {
            if (!item) return;
            styleButton(item->getNormalImage(), skin);
            styleButton(item->getSelectedImage(), skin);
        };
        if (auto toggle = typeinfo_cast<CCMenuItemToggler*>(child)) {
            if (tab) {
                style(toggle->m_onButton);
                style(toggle->m_offButton);
            }
        } else style(typeinfo_cast<CCMenuItemSpriteExtra*>(child));
    }

    struct OriginalColor : CCObject {
        ccColor3B color;
        GLubyte opacity;
    };

    template<class T>
    void tint(T* node, ccColor3B color, bool opaque = false) {
        if (!node) return;
        auto original = static_cast<OriginalColor*>(node->getUserObject("original-color"_spr));
        if (useTheme) {
            if (!original) {
                original = new OriginalColor();
                original->color = node->getColor();
                original->opacity = node->getOpacity();
                node->setUserObject("original-color"_spr, original);
                original->release();
            }
            node->setColor(color);
            if (opaque) node->setOpacity(255);
        } else if (original) {
            node->setColor(original->color);
            node->setOpacity(original->opacity);
            node->setUserObject("original-color"_spr, nullptr);
        }
    }

    // Some surfaces are tinted white textures, others have the brown or
    // blue baked in. Handle both without replacing frames or cap insets.
    void surface(CCNode* node) {
        if (!node) return;
        auto normalize = [](auto sprite) {
            auto c = sprite->getColor();
            if (!useTheme || c.r != c.b || c.g != c.b) tint(sprite, panel);
        };
        if (auto nine = typeinfo_cast<CCScale9Sprite*>(node)) normalize(nine);
        else if (auto sprite = typeinfo_cast<CCSprite*>(node)) normalize(sprite);
        styleButton(node, Skin::Surface);
    }

    void trim(CCNode* root) {
        for (auto child : CCArrayExt<CCNode*>(root->getChildren())) {
            auto const& id = child->getID();
            if (id.ends_with("-corner") || id.ends_with("-art") || id == "top-bar-sprite")
                paint(child, Skin::Frame);
            if (auto song = typeinfo_cast<CustomSongWidget*>(child)) surface(song->m_bgSpr);
            if (auto quest = typeinfo_cast<ChallengeNode*>(child)) surface(quest->getChildByID("background"));
        }
    }

    void styleDialog(FLAlertLayer* dialog) {
        auto root = dialog->m_mainLayer;
        if (!root) return;
        auto bg = root->getChildByType<CCScale9Sprite>(0);
        if (bg && bg->getContentWidth() > 150.f && bg->getContentHeight() > 80.f) surface(bg);
        trim(root);
        surface(root->getChildByID("icon-background-border"));
        for (auto id : {"music-offset-background", "custom-song-id-input-bg", "icon-background", "desc-background"})
            tint(typeinfo_cast<CCScale9Sprite*>(root->getChildByID(id)), inset, true);
    }

    void styleFrame(CCLayerColor* list) {
        if (list->getOpacity()) tint(list, ccColor3B{25, 17, 37});
        for (auto child : CCArrayExt<CCNode*>(list->getChildren())) {
            if (typeinfo_cast<CCLabelBMFont*>(child)) continue;
            if (typeinfo_cast<GJCommentListLayer*>(list)) surface(child);
            else styleButton(child, Skin::Frame);
        }
        tint(typeinfo_cast<CCLabelBMFont*>(list->getChildByID("title")), gold);
    }

    void styleCell(TableViewCell* cell) {
        auto bg = cell->m_backgroundLayer;
        if (!bg) return;
        auto row = static_cast<CCInteger*>(bg->getUserObject("row-index"_spr));
        if (!row) return;
        tint(bg, row->getValue() % 2 ? panel : ccColor3B{39, 34, 50});
        auto root = cell->m_mainLayer;
        if (!root) return;
        if (typeinfo_cast<CommentCell*>(cell)) {
            surface(root->getChildByID("background"));
            tint(typeinfo_cast<CCLabelBMFont*>(root->getChildByID("date-label")), {205,196,222}, true);
        }
        if (typeinfo_cast<GJNotificationCell*>(cell)) {
            for (auto child : root->getChildrenExt()) {
                auto label = typeinfo_cast<CCLabelBMFont*>(child);
                if (!label) continue;
                auto c = label->getColor();
                if (!useTheme || (c.r < 100 && c.g < 100 && c.b < 100))
                    tint(label, {205,196,222}, true);
            }
        }
    }

    void styleLayer(CCLayer* layer) {
        if (auto menu = typeinfo_cast<CCMenu*>(layer)) {
            if (!supported(menu)) return;
            if (auto song = typeinfo_cast<CustomSongWidget*>(menu->getParent())) surface(song->m_bgSpr);
            if (auto quest = typeinfo_cast<ChallengeNode*>(menu->getParent())) surface(quest->getChildByID("background"));
            for (auto child : CCArrayExt<CCNode*>(menu->getChildren())) styleItem(menu, child);
            return;
        }
        if (auto cell = typeinfo_cast<TableViewCell*>(layer)) {
            if (supported(cell)) styleCell(cell);
            return;
        }
        if (auto dialog = typeinfo_cast<FLAlertLayer*>(layer)) {
            if (supported(dialog)) styleDialog(dialog);
            return;
        }
        if (typeinfo_cast<GJListLayer*>(layer) || typeinfo_cast<GJCommentListLayer*>(layer)) {
            if (supported(layer)) styleFrame(typeinfo_cast<CCLayerColor*>(layer));
            return;
        }
        if (!typeinfo_cast<CCScene*>(layer->getParent()) || !supported(layer)) return;
        if (typeinfo_cast<MenuLayer*>(layer)) paint(layer->getChildByID("main-title"), Skin::Title);
        trim(layer);
        menuTheme::apply(layer);
    }

    void refresh(CCNode* node) {
        if (!node || typeinfo_cast<GJBaseGameLayer*>(node)) return;
        if (auto layer = typeinfo_cast<CCLayer*>(node)) styleLayer(layer);
        if (node->getChildrenCount())
            for (auto child : CCArrayExt<CCNode*>(node->getChildren())) refresh(child);
    }
}

$on_mod(Loaded) {
    useTheme = Mod::get()->getSettingValue<bool>("geode-menu-colors");
    listenForSettingChanges<bool>("geode-menu-colors", [](bool value) {
        wasEnabled = wasEnabled || useTheme;
        useTheme = value;
        Loader::get()->queueInMainThread([] { refresh(CCDirector::get()->getRunningScene()); });
    });
}

// Enter runs after layouts and other mods have populated their buttons.
// No sprite replacement or repositioning, including the settings gear.
class $modify(GeodifyMenuEntry, CCLayer) {
    void onEnter() {
        CCLayer::onEnter();
        if (typeinfo_cast<GJBaseGameLayer*>(this)) return;
        if (useTheme || wasEnabled) styleLayer(this);
    }
};

// Mods and network-backed lists can insert controls after the menu entered.
class $modify(GeodifyLateButtons, CCMenu) {
    void addChild(CCNode* child, int z, int tag) {
        CCMenu::addChild(child, z, tag);
        if (useTheme && isRunning() && supported(this)) styleItem(this, child);
    }
};

void menuTheme::apply(CCNode* screen) {
    auto background = [screen](char const* id, ccColor3B color) {
        tint(typeinfo_cast<CCScale9Sprite*>(screen->getChildByID(id)), color, true);
    };
    background("level-search-bg", search);
    for (auto id : {"level-search-bar-bg", "level-name-background", "description-background"})
        background(id, inset);
    for (auto id : {"quick-search-bg", "difficulty-filters-bg", "length-filters-bg",
                    "select-background", "title-background"})
        background(id, panel);
}

// Some popups override onEnter and bypass the base layer hook.
class $modify(GeodifyDialogs, FLAlertLayer) {
    void show() {
        if ((useTheme || wasEnabled) && supported(this)) styleDialog(this);
        FLAlertLayer::show();
    }
};

class $modify(GeodifyRows, CustomListView) {
    void loadCell(TableViewCell* cell, int index) {
        CustomListView::loadCell(cell, index);
        if (cell && cell->m_backgroundLayer &&
            (typeinfo_cast<LevelCell*>(cell) || typeinfo_cast<LevelListCell*>(cell) ||
             typeinfo_cast<GJScoreCell*>(cell) || typeinfo_cast<GJLevelScoreCell*>(cell) ||
             typeinfo_cast<GJNotificationCell*>(cell) || typeinfo_cast<GJMessageCell*>(cell) ||
             typeinfo_cast<GJRequestCell*>(cell) || typeinfo_cast<GJThreadCell*>(cell) ||
             typeinfo_cast<StatsCell*>(cell) || typeinfo_cast<AchievementCell*>(cell) ||
             typeinfo_cast<MapPackCell*>(cell) || typeinfo_cast<CommentCell*>(cell))) {
            cell->m_backgroundLayer->setUserObject("row-index"_spr, CCInteger::create(index));
            if ((useTheme || wasEnabled) && supported(this)) styleCell(cell);
        }
    }
};
