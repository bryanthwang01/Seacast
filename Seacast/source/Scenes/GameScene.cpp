#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager> &assets, const std::shared_ptr<cugl::JsonValue> &level, const std::shared_ptr<cugl::JsonValue> &wave)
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

    // Build any scene-owned geometry if needed
    buildGeometry();

    // Initialize UI elements
    std::shared_ptr<scene2::SceneNode> pauseScene = _assets->get<scene2::SceneNode>("pause");
    pauseScene->setContentSize(getSize());
    pauseScene->doLayout();
    _ui->addChild(pauseScene);

    std::shared_ptr<scene2::SceneNode> gameoverScene = _assets->get<scene2::SceneNode>("game over");
    gameoverScene->setContentSize(getSize());
    gameoverScene->doLayout();
    _ui->addChild(gameoverScene);

    // Initialize ui buttons

    _pauseButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.pause button"));
    _pauseButton->addListener([this](const std::string &name, bool down)
                              {
        if (down) {
            _gameplayController.reset();
            _gameplayController.startGameplay();
            _winMessage->setVisible(false);
            _loseMessage->setVisible(false);
        } });

    _winMessage = std::dynamic_pointer_cast<scene2::Label>(gameoverScene->getChildByName("win"));
    _winMessage->setVisible(false);

    _loseMessage = std::dynamic_pointer_cast<scene2::Label>(gameoverScene->getChildByName("lose"));
    _loseMessage->setVisible(false);

    // Initial state setup
    _pauseButton->activate();

    return true;
}

void GameScene::dispose()
{
    Scene2::dispose();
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

void GameScene::fixedUpdate(Uint64 step)
{
    // Reserved for deterministic physics updates later if needed
    // float dt = step / 1000000.0f;
}

void GameScene::postUpdate(float remain)
{
    // Reserved for interpolation / visual sync later if needed
    _gameplayController.postUpdate(remain);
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

void GameScene::buildGeometry()
{
    // Scene-specific geometry can be built here later if needed.
    // Gameplay objects should be managed by GameplayController.
}
