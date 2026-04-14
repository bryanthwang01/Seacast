#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager> &assets,
                     const std::shared_ptr<cugl::JsonValue> &level,
                     const std::shared_ptr<cugl::JsonValue> &wave)
{
    if (assets == nullptr)
    {
        return false;
    }
    else if (!Scene2::init())
    {
        return false;
    }

    _assets = assets;

    _isOpen = false;
    _isPaused = false;
    _pauseRequested = false;

    // Initialize scene nodes
    _world = scene2::SceneNode::allocWithBounds(getSize()); // Make these the same size as screen
    _hud = scene2::SceneNode::allocWithBounds(getSize());
    _ui = scene2::SceneNode::allocWithBounds(getSize());
    addChild(_world);
    addChild(_hud);
    addChild(_ui);

    // Initialize gameplay controller - IMPORTANT TO DO THIS BEFORE BUTTON INIT (deck drawn below buttons)
    _gameplayController = GameplayController();
    _gameplayController.loadAssets(assets);
    _gameplayController.loadLevel(level);
    _gameplayController.loadWave(wave);
    _gameplayController.init(getSize(), _world, _hud);
    _gameplayController.startGameplay();

    buildGeometry();

    Size dimen = getSize();

    std::shared_ptr<cugl::graphics::Texture> pauseTex =
        _assets->get<cugl::graphics::Texture>("pause icon");
    if (pauseTex != nullptr)
    {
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
        _pauseButton->addListener([this](const std::string &name, bool down)
                                  {
            CULog("pause button pressed: down=%d", down);
            if (!down && !_isPaused) {
                _pauseRequested = true;
            } });

        _ui->addChild(_pauseButton);
    }

    std::shared_ptr<scene2::SceneNode> gameoverScene = _assets->get<scene2::SceneNode>("game over");
    if (gameoverScene != nullptr)
    {
        gameoverScene->setContentSize(dimen);
        gameoverScene->doLayout();
        addChild(gameoverScene);

        _winMessage = std::dynamic_pointer_cast<scene2::Label>(
            gameoverScene->getChildByName("win"));
        if (_winMessage != nullptr)
            _winMessage->setVisible(false);

        _loseMessage = std::dynamic_pointer_cast<scene2::Label>(
            gameoverScene->getChildByName("lose"));
        if (_loseMessage != nullptr)
            _loseMessage->setVisible(false);
    }

    return true;
}

void GameScene::dispose()
{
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

void GameScene::pauseGame()
{
    _isPaused = true;
    _pauseRequested = false;
    _deckIsOpen = false;
    _gameplayController.setDeck(false);

    if (_pauseButton != nullptr)
    {
        _pauseButton->deactivate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(false);
    }
    if (_deckButton != nullptr)
    {
        _deckButton->deactivate();
        _deckButton->setDown(false);
    }
    if (_oceanButton != nullptr)
    {
        _oceanButton->deactivate();
        _oceanButton->setDown(false);
    }
}

void GameScene::resume()
{
    _isPaused = false;

    if (_pauseButton != nullptr)
    {
        _pauseButton->activate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(true);
    }
    if (!_deckIsOpen)
    {
        if (_deckButton != nullptr)
            _deckButton->activate();
    }
    else
    {
        if (_oceanButton != nullptr)
            _oceanButton->activate();
    }
}

#pragma mark -
#pragma mark Gameplay Handling

void GameScene::preUpdate(float dt)
{
    if (!_pauseButton->isActive())
    {
        _pauseButton->activate();
    }
    if (_pauseButton->isDown())
    {
        _pauseButton->setDown(false);
    }

    _gameplayController.update(dt);

    if (_gameplayController.getGameState() == 1)
    {
        if (!_loseMessage->isVisible())
        {
            _loseMessage->setVisible(true);
        }
    }
    else if (_gameplayController.getGameState() == 2)
    {
        if (!_winMessage->isVisible())
        {
            _winMessage->setVisible(true);
        }
    }
}

void GameScene::fixedUpdate(Uint64 step) {}

void GameScene::postUpdate(float remain)
{
    if (_isPaused)
        return;

    _gameplayController.postUpdate(remain);

    Vec2 playerPos = _gameplayController.getPlayerPos() * GameplayController::PHYSICS_SCALE;
    Vec2 center(getSize().width / 2.0f, getSize().height / 2.0f);
    Vec2 offset = center - playerPos;
    _world->setPosition(offset);
}

void GameScene::render()
{
    // Draw all scene children
    Scene2::render();
    // Joystick still uses SpriteBatch until moved into the graph
    if (_batch != nullptr)
    {
        if (_batch->isDrawing())
        {
            _batch->end();
        }
        _batch->setPerspective(getCamera()->getCombined());
        _batch->begin();
        _gameplayController.drawInteractiveOverlays(_batch);

        _batch->end();
    }
}

void GameScene::buildGeometry() {}