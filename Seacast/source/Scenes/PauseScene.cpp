#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>
#include <iostream>
#include <sstream>

#include "PauseScene.h"

using namespace cugl;
using namespace std;

#define SCENE_HEIGHT 720
#define SCENE_WIDTH  1280

#pragma mark -
#pragma mark Constructors

bool PauseScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {
    if (assets == nullptr) {
        return false;
    } else if (!Scene2::initWithHint(Size(0, SCENE_HEIGHT))) {
        return false;
    }

    _assets = assets;
    _isOpen = false;
    _settingsOn = false;
    _resumeRequested = false;

    // Force correct size so child layout calculations are accurate
    Size dimen = Size(SCENE_WIDTH, SCENE_HEIGHT);

    // Load pause overlay from assets JSON
    std::shared_ptr<scene2::SceneNode> pauseScene =
        _assets->get<scene2::SceneNode>("pause");
    if (pauseScene != nullptr) {
        pauseScene->setContentSize(dimen);
        pauseScene->doLayout();
        addChild(pauseScene);
    }

    // Wire up the resume button
    _resumeButton = std::dynamic_pointer_cast<scene2::Button>(
        _assets->get<scene2::SceneNode>("pause.resume button")
    );
    if (_resumeButton != nullptr) {
        _resumeButton->deactivate();
        _resumeButton->addListener([this](const std::string& name, bool down) {
            CULog("PauseScene resume button: down=%d", down);
            if (!down) {
                _resumeRequested = true;
            }
        });
    }

    return true;
}

void PauseScene::dispose() {
    if (_resumeButton != nullptr) {
        _resumeButton->deactivate();
        _resumeButton = nullptr;
    }
    _assets = nullptr;
    Scene2::dispose();
}

#pragma mark -
#pragma mark Scene Control

void PauseScene::open() {
    _isOpen = true;
    _resumeRequested = false;

    if (_resumeButton != nullptr) {
        _resumeButton->activate();
        _resumeButton->setDown(false);
    }
}

void PauseScene::close() {
    _isOpen = false;

    if (_resumeButton != nullptr) {
        _resumeButton->deactivate();
        _resumeButton->setDown(false);
    }
}

#pragma mark -
#pragma mark Gameplay Handling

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
