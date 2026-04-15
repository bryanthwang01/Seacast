#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>
#include <iostream>
#include <sstream>

#include "PauseScene.h"

using namespace cugl;
using namespace std;

#define SCENE_HEIGHT 720
#define SCENE_WIDTH  1280
#define BTN_SIZE     120
#define BTN_GAP      20

bool PauseScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {
    if (assets == nullptr) return false;
    if (!Scene2::initWithHint(Size(0, SCENE_HEIGHT))) return false;

    _assets = assets;
    _isOpen = false;
    _settingsOn = false;
    _resumeRequested = false;
    _restartRequested = false;
    _exitRequested = false;

    PolyFactory factory;
    Poly2 rect = factory.makeRect(0, 0, SCENE_WIDTH, SCENE_HEIGHT);
    auto dim = scene2::PolygonNode::allocWithPoly(rect);
    dim->setColor(Color4(0, 0, 0, 170));
    addChild(dim);

    auto resumeTex = assets->get<graphics::Texture>("resume icon");
    auto menuTex   = assets->get<graphics::Texture>("menu icon");

    float centerX = SCENE_WIDTH  / 2.0f;
    float centerY = SCENE_HEIGHT / 2.0f;
    float half    = (BTN_SIZE + BTN_GAP) / 2.0f;

    Vec2 topLeftPos     (centerX - half, centerY + half);
    Vec2 topRightPos    (centerX + half, centerY + half);
    Vec2 bottomLeftPos  (centerX - half, centerY - half);
    Vec2 bottomRightPos (centerX + half, centerY - half);

    // 左上 resume
    if (resumeTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(resumeTex);
        img->setContentSize(Size(BTN_SIZE, BTN_SIZE));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        _resumeButton = scene2::Button::alloc(img);
        _resumeButton->setAnchor(Vec2::ANCHOR_CENTER);
        _resumeButton->setPosition(topLeftPos);
        _resumeButton->deactivate();
        _resumeButton->addListener([this](const std::string& name, bool down) {
            if (!down) _resumeRequested = true;
        });
        addChild(_resumeButton);
    }

    // 右上 restart
    if (resumeTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(resumeTex);
        img->setContentSize(Size(BTN_SIZE, BTN_SIZE));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        _restartButton = scene2::Button::alloc(img);
        _restartButton->setAnchor(Vec2::ANCHOR_CENTER);
        _restartButton->setPosition(topRightPos);
        _restartButton->deactivate();
        _restartButton->addListener([this](const std::string& name, bool down) {
            if (!down) _restartRequested = true;
        });
        addChild(_restartButton);
    }

    // 左下 menu
    if (menuTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(menuTex);
        img->setContentSize(Size(BTN_SIZE, BTN_SIZE));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        _menuButton = scene2::Button::alloc(img);
        _menuButton->setAnchor(Vec2::ANCHOR_CENTER);
        _menuButton->setPosition(bottomLeftPos);
        _menuButton->deactivate();
        addChild(_menuButton);
    }

    // 右下 exit
    if (menuTex != nullptr) {
        auto img = scene2::PolygonNode::allocWithTexture(menuTex);
        img->setContentSize(Size(BTN_SIZE, BTN_SIZE));
        img->setAnchor(Vec2::ANCHOR_CENTER);

        _exitButton = scene2::Button::alloc(img);
        _exitButton->setAnchor(Vec2::ANCHOR_CENTER);
        _exitButton->setPosition(bottomRightPos);
        _exitButton->deactivate();
        _exitButton->addListener([this](const std::string& name, bool down) {
            if (!down) _exitRequested = true;
        });
        addChild(_exitButton);
    }

    return true;
}

void PauseScene::dispose() {
    if (_resumeButton  != nullptr) { _resumeButton->deactivate();  _resumeButton  = nullptr; }
    if (_menuButton    != nullptr) { _menuButton->deactivate();    _menuButton    = nullptr; }
    if (_restartButton != nullptr) { _restartButton->deactivate(); _restartButton = nullptr; }
    if (_exitButton    != nullptr) { _exitButton->deactivate();    _exitButton    = nullptr; }
    _assets = nullptr;
    Scene2::dispose();
}

void PauseScene::open() {
    _isOpen = true;
    _resumeRequested  = false;
    _restartRequested = false;
    _exitRequested    = false;
    if (_resumeButton  != nullptr) { _resumeButton->activate();  _resumeButton->setDown(false);  }
    if (_menuButton    != nullptr) { _menuButton->activate();    _menuButton->setDown(false);    }
    if (_restartButton != nullptr) { _restartButton->activate(); _restartButton->setDown(false); }
    if (_exitButton    != nullptr) { _exitButton->activate();    _exitButton->setDown(false);    }
}

void PauseScene::close() {
    _isOpen = false;
    if (_resumeButton  != nullptr) { _resumeButton->deactivate();  _resumeButton->setDown(false);  }
    if (_menuButton    != nullptr) { _menuButton->deactivate();    _menuButton->setDown(false);    }
    if (_restartButton != nullptr) { _restartButton->deactivate(); _restartButton->setDown(false); }
    if (_exitButton    != nullptr) { _exitButton->deactivate();    _exitButton->setDown(false);    }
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