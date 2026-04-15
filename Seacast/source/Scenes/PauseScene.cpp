#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>
#include <iostream>
#include <sstream>

#include "PauseScene.h"

using namespace cugl;
using namespace std;

#define SCENE_HEIGHT 720
#define SCENE_WIDTH  1280

bool PauseScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {
    if (assets == nullptr) return false;
    if (!Scene2::initWithHint(Size(0, SCENE_HEIGHT))) return false;

    _assets = assets;
    _isOpen = false;
    _settingsOn = false;
    _resumeRequested = false;

    PolyFactory factory;
    Poly2 rect = factory.makeRect(0, 0, SCENE_WIDTH, SCENE_HEIGHT);
    auto dim = scene2::PolygonNode::allocWithPoly(rect);
    dim->setColor(Color4(0, 0, 0, 170));
    addChild(dim);

    auto resumeTex = assets->get<graphics::Texture>("resume icon");
    auto menuTex = assets->get<graphics::Texture>("menu icon");

    // 左上角 resume
    if (resumeTex != nullptr) {
        auto resumeImg = scene2::PolygonNode::allocWithTexture(resumeTex);
        resumeImg->setContentSize(Size(100, 100));
        resumeImg->setAnchor(Vec2::ANCHOR_CENTER);

        _resumeButton = scene2::Button::alloc(resumeImg);
        _resumeButton->setAnchor(Vec2::ANCHOR_TOP_LEFT);
        _resumeButton->setPosition(Vec2(20, SCENE_HEIGHT - 20));
        _resumeButton->deactivate();
        _resumeButton->addListener([this](const std::string& name, bool down) {
            if (!down) _resumeRequested = true;
        });
        addChild(_resumeButton);
    }

    // 左下角 menu
    if (menuTex != nullptr) {
        auto menuImg = scene2::PolygonNode::allocWithTexture(menuTex);
        menuImg->setContentSize(Size(100, 100));
        menuImg->setAnchor(Vec2::ANCHOR_CENTER);

        _menuButton = scene2::Button::alloc(menuImg);
        _menuButton->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
        _menuButton->setPosition(Vec2(20, 20));
        _menuButton->deactivate();
        addChild(_menuButton);
    }

    // 右上角 resume
    if (resumeTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(resumeTex);
        img->setContentSize(Size(100, 100));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        auto btn = scene2::Button::alloc(img);
        btn->setAnchor(Vec2::ANCHOR_TOP_RIGHT);
        btn->setPosition(Vec2(SCENE_WIDTH - 20, SCENE_HEIGHT - 20));
        btn->deactivate();
        addChild(btn);
    }

    // 右下角 resume
    if (resumeTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(resumeTex);
        img->setContentSize(Size(100, 100));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        auto btn = scene2::Button::alloc(img);
        btn->setAnchor(Vec2::ANCHOR_BOTTOM_RIGHT);
        btn->setPosition(Vec2(SCENE_WIDTH - 20, 20));
        btn->deactivate();
        addChild(btn);
    }

    return true;
}

void PauseScene::dispose() {
    if (_resumeButton != nullptr) {
        _resumeButton->deactivate();
        _resumeButton = nullptr;
    }
    if (_menuButton != nullptr) {
        _menuButton->deactivate();
        _menuButton = nullptr;
    }
    _assets = nullptr;
    Scene2::dispose();
}

void PauseScene::open() {
    _isOpen = true;
    _resumeRequested = false;
    if (_resumeButton != nullptr) {
        _resumeButton->activate();
        _resumeButton->setDown(false);
    }
    if (_menuButton != nullptr) {
        _menuButton->activate();
        _menuButton->setDown(false);
    }
}

void PauseScene::close() {
    _isOpen = false;
    if (_resumeButton != nullptr) {
        _resumeButton->deactivate();
        _resumeButton->setDown(false);
    }
    if (_menuButton != nullptr) {
        _menuButton->deactivate();
        _menuButton->setDown(false);
    }
}

void PauseScene::update(float dt) {
    if (!_isOpen) return;
    if (_resumeRequested) {
        _resumeRequested = false;
        close();
    }
}

void PauseScene::render() {
    if (!_isOpen) return;
    Scene2::render();
}