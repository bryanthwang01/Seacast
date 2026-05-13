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
    
    Size dimen = getSize();

    std::shared_ptr<scene2::SceneNode> pauseScene = _assets->get<scene2::SceneNode>("pause");
    if (pauseScene != nullptr)
    {
        pauseScene->setContentSize(dimen);
        pauseScene->doLayout();
        addChild(pauseScene);
        
        (std::dynamic_pointer_cast<scene2::PolygonNode>(_assets->get<scene2::SceneNode>("pause.dim")))->setContentSize(dimen);
              
        
        _resumeButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.buttons.resume"));
        if (_resumeButton != nullptr){
            _resumeButton->setVisible(true);
            
            _resumeButton->addListener([this](const std::string &name, bool down){
                if (!down) _resumeRequested = true;
            });
        }
        _restartButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.buttons.restart"));
        if (_restartButton != nullptr){
            _restartButton->setVisible(true);
            
            _restartButton->addListener([this](const std::string &name, bool down){
                if (!down) _restartRequested = true;
            });
        }
        _menuButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.buttons.settings"));
        if (_menuButton != nullptr){
            _menuButton->setVisible(true);
            
            _menuButton->addListener([this](const std::string &name, bool down){
                if (!down) _settingsOn = true;
            });
        }
        _exitButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.buttons.exit"));
        if (_exitButton != nullptr){
            _exitButton->setVisible(true);
            
            _exitButton->addListener([this](const std::string &name, bool down){
                if (!down) _exitRequested = true;
            });
        }
        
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
    if (settingsOpen()){
        _resumeButton->deactivate();
        _menuButton->deactivate();
        _restartButton->deactivate();
        _exitButton->deactivate();
    }else{
        _resumeButton->activate();
        _menuButton->activate();
        _restartButton->activate();
        _exitButton->activate();
    }
}

void PauseScene::render() {
    if (!_isOpen) return;
    Scene2::render();
}
