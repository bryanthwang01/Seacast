#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

#define SCENE_HEIGHT 720

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager>& assets,
                     const std::shared_ptr<cugl::JsonValue>& level,
                     const std::shared_ptr<cugl::JsonValue>& wave) {
    if (assets == nullptr) {
        return false;
    } else if (!Scene2::init()) {
        return false;
    }

    _assets = assets;

    _deckIsOpen = false;
    _isOpen = false;
    _isPaused = false;
    _pauseRequested = false;

    _world = scene2::SceneNode::alloc();
    _world->setContentSize(getSize());

    _hud = scene2::SceneNode::alloc();
    _hud->setContentSize(getSize());

    addChild(_world);
    addChild(_hud);

    _gameplayController = GameplayController();
    _gameplayController.loadAssets(assets);
    _gameplayController.loadLevel(level);
    _gameplayController.loadWave(wave);
    _gameplayController.init(getSize(), _world, _hud);
    _gameplayController.startGameplay();

    buildGeometry();

    Size dimen = getSize();

    std::shared_ptr<scene2::SceneNode> oceanScene = _assets->get<scene2::SceneNode>("ocean");
    if (oceanScene != nullptr) {
        oceanScene->setContentSize(dimen);
        oceanScene->doLayout();
        addChild(oceanScene);
    }

    std::shared_ptr<scene2::SceneNode> deckScene = _assets->get<scene2::SceneNode>("deck");
    if (deckScene != nullptr) {
        deckScene->setContentSize(dimen);
        deckScene->doLayout();
        addChild(deckScene);
    }

    _deckButton = std::dynamic_pointer_cast<scene2::Button>(
        _assets->get<scene2::SceneNode>("ocean.deck button")
    );
    if (_deckButton != nullptr) {
        _deckButton->addListener([this](const std::string& name, bool down) {
            if (!down && !_isPaused) {
                _deckIsOpen = true;
                _gameplayController.setDeck(true);
            }
        });
    }

    _oceanButton = std::dynamic_pointer_cast<scene2::Button>(
        _assets->get<scene2::SceneNode>("deck.ocean button")
    );
    if (_oceanButton != nullptr) {
        _oceanButton->addListener([this](const std::string& name, bool down) {
            if (!down && !_isPaused) {
                _deckIsOpen = false;
                _gameplayController.setDeck(false);
            }
        });
    }

    std::shared_ptr<cugl::graphics::Texture> pauseTex =
        _assets->get<cugl::graphics::Texture>("pause icon");
    if (pauseTex != nullptr) {
        auto pauseImage = scene2::PolygonNode::allocWithTexture(pauseTex);
        pauseImage->setContentSize(Size(80, 80));
        pauseImage->setAnchor(Vec2::ANCHOR_CENTER);

        _pauseButton = scene2::Button::alloc(pauseImage);
        _pauseButton->setName("hud pause button");
        _pauseButton->setAnchor(Vec2::ANCHOR_TOP_LEFT);
        _pauseButton->setPosition(Vec2(20, _hud->getContentSize().height - 20));
        _pauseButton->activate();
        _pauseButton->setVisible(true);

        // Listener only sets the flag — SCApp reads it and calls pauseGame()
        _pauseButton->addListener([this](const std::string& name, bool down) {
            CULog("pause button pressed: down=%d", down);
            if (!down && !_isPaused) {
                _pauseRequested = true;
            }
        });

        _hud->addChild(_pauseButton);
    }

    std::shared_ptr<scene2::SceneNode> gameoverScene = _assets->get<scene2::SceneNode>("game over");
    if (gameoverScene != nullptr) {
        gameoverScene->setContentSize(dimen);
        gameoverScene->doLayout();
        addChild(gameoverScene);

        _winMessage = std::dynamic_pointer_cast<scene2::Label>(
            gameoverScene->getChildByName("win")
        );
        if (_winMessage != nullptr) _winMessage->setVisible(false);

        _loseMessage = std::dynamic_pointer_cast<scene2::Label>(
            gameoverScene->getChildByName("lose")
        );
        if (_loseMessage != nullptr) _loseMessage->setVisible(false);
    }

    return true;
}

void GameScene::dispose() {
    _world = nullptr;
    _hud = nullptr;
    _assets = nullptr;
    _deckButton = nullptr;
    _oceanButton = nullptr;
    _pauseButton = nullptr;
    _winMessage = nullptr;
    _loseMessage = nullptr;
    Scene2::dispose();
}

#pragma mark -
#pragma mark Pause Handling

void GameScene::pauseGame() {
    _isPaused = true;
    _pauseRequested = false;
    _deckIsOpen = false;
    _gameplayController.setDeck(false);

    if (_pauseButton != nullptr) {
        _pauseButton->deactivate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(false);
    }
    if (_deckButton != nullptr) {
        _deckButton->deactivate();
        _deckButton->setDown(false);
    }
    if (_oceanButton != nullptr) {
        _oceanButton->deactivate();
        _oceanButton->setDown(false);
    }
}

void GameScene::resume() {
    _isPaused = false;

    if (_pauseButton != nullptr) {
        _pauseButton->activate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(true);
    }
    if (!_deckIsOpen) {
        if (_deckButton != nullptr) _deckButton->activate();
    } else {
        if (_oceanButton != nullptr) _oceanButton->activate();
    }
}

#pragma mark -
#pragma mark Gameplay Handling

void GameScene::preUpdate(float dt) {
    // SCApp is responsible for calling pauseGame() before this runs.
    // So if we get here, we are NOT paused.
    if (_isPaused) return;

    if (_deckIsOpen) {
        if (_pauseButton)  _pauseButton->activate();
        if (_oceanButton)  _oceanButton->activate();
        if (_deckButton) {
            _deckButton->deactivate();
            _deckButton->setDown(false);
        }
    } else {
        if (_pauseButton)  _pauseButton->activate();
        if (_deckButton)   _deckButton->activate();
        if (_oceanButton) {
            _oceanButton->deactivate();
            _oceanButton->setDown(false);
        }
    }

    if (_deckButton)  _deckButton->setVisible(!_deckIsOpen);
    if (_oceanButton) _oceanButton->setVisible(_deckIsOpen);
    if (_pauseButton) _pauseButton->setDown(false);

    _gameplayController.update(dt);

    if (_gameplayController.getGameState() == 1) {
        CULog("lose");
        if (_loseMessage != nullptr && !_loseMessage->isVisible()) {
            _loseMessage->setVisible(true);
        }
    } else if (_gameplayController.getGameState() == 2) {
        CULog("win");
        if (_winMessage != nullptr && !_winMessage->isVisible()) {
            _winMessage->setVisible(true);
        }
    }
}

void GameScene::fixedUpdate(Uint64 step) {}

void GameScene::postUpdate(float remain) {
    if (_isPaused) return;

    _gameplayController.postUpdate(remain);

    Vec2 playerPos = _gameplayController.getPlayerPos() * GameplayController::PHYSICS_SCALE;
    Vec2 center(getSize().width / 2.0f, getSize().height / 2.0f);
    Vec2 offset = center - playerPos;
    _world->setPosition(offset);
}

void GameScene::render() {
    Scene2::render();

    if (_batch != nullptr) {
        if (_batch->isDrawing()) {
            _batch->end();
        }
        _batch->setPerspective(getCamera()->getCombined());
        _batch->begin();

        if (!_isPaused) {
            _gameplayController.drawInteractiveOverlays(_batch);
        }

        if (_deckIsOpen && _oceanButton) {
            _oceanButton->render(_batch);
        }

        _batch->end();
    }
}

void GameScene::buildGeometry() {}