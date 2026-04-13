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
    if (assets == nullptr){
        return false;
    }else if (!Scene2::init())
    {
        return false;
    }
    
    _assets = assets;

    _deckIsOpen = false;
    _isOpen = false;
    _isPaused = false;

    // Initialize scene nodes
    _world = scene2::SceneNode::allocWithBounds(getSize()); // Make these the same size as screen
    _hud = scene2::SceneNode::allocWithBounds(getSize());
    addChild(_world);
    addChild(_hud);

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
    std::shared_ptr<scene2::SceneNode> oceanScene = _assets->get<scene2::SceneNode>("ocean");
    oceanScene->setContentSize(getSize());
    oceanScene->doLayout();
    _hud->addChildWithName(oceanScene, "ocean");

    std::shared_ptr<scene2::SceneNode> deckScene = _assets->get<scene2::SceneNode>("deck");
    deckScene->setContentSize(getSize());
    deckScene->doLayout();
    _hud->addChildWithName(deckScene, "deck");

    std::shared_ptr<scene2::SceneNode> pauseScene = _assets->get<scene2::SceneNode>("pause");
    pauseScene->setContentSize(getSize());
    pauseScene->doLayout();
    _hud->addChild(pauseScene);

    std::shared_ptr<scene2::SceneNode> gameoverScene = _assets->get<scene2::SceneNode>("game over");
    gameoverScene->setContentSize(getSize());
    gameoverScene->doLayout();
    _hud->addChild(gameoverScene);

    // Initialize game buttons
    _deckButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("ocean.deck button"));
    _deckButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _deckIsOpen = true;
            //_gameplayController.setDeck(true);
        }
    });

    _oceanButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("deck.ocean button"));
    _oceanButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _deckIsOpen = false;
            //_gameplayController.setDeck(false);
        }
    });

    _pauseButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.pause button"));
    _pauseButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _deckIsOpen = false;
            _gameplayController.reset();
            _gameplayController.startGameplay();
            _winMessage->setVisible(false);
            _loseMessage->setVisible(false);
        }
    });
    
    _winMessage = std::dynamic_pointer_cast<scene2::Label>(gameoverScene->getChildByName("win"));
    _winMessage->setVisible(false);
    
    _loseMessage = std::dynamic_pointer_cast<scene2::Label>(gameoverScene->getChildByName("lose"));
    _loseMessage->setVisible(false);

    // Initial state setup
    _oceanButton->deactivate(); // Start with deck closed
    deckScene->setVisible(false);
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
    if (_deckIsOpen)
    {
        if (!_oceanButton->isActive()) {
            _oceanButton->activate();
            _deckButton->deactivate();
            _deckButton->setDown(false);
        }
        //_pauseButton->activate();
        //_oceanButton->activate();
        //_deckButton->deactivate();
        //_deckButton->setDown(false);
    }
    else
    {
        if (!_deckButton->isActive()) {
            _deckButton->activate();
            _oceanButton->deactivate();
            _oceanButton->setDown(false);
        }
        //_pauseButton->activate();
        //_deckButton->activate();
        //_oceanButton->deactivate();
        //_oceanButton->setDown(false);
    }

    //_deckButton->setVisible(!_deckIsOpen);
    //_oceanButton->setVisible(_deckIsOpen);
    if (_hud->getChildByName("ocean")) _hud->getChildByName("ocean")->setVisible(!_deckIsOpen);
    if (_hud->getChildByName("deck")) _hud->getChildByName("deck")->setVisible(_deckIsOpen);
    _pauseButton->setDown(false);

    _gameplayController.setDeck(_deckIsOpen);
    _gameplayController.update(dt);
    
    if (_gameplayController.getGameState() == 1){
        if (!_loseMessage->isVisible()){
            _loseMessage->setVisible(true);
        }
    }else if(_gameplayController.getGameState() == 2){
        if (!_winMessage->isVisible()){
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

    // Link camera to playerPos
    //Vec2 playerPos = _gameplayController.getPlayerPos() * GameplayController::PHYSICS_SCALE;
    //Vec2 center(getSize().width / 2.0f, getSize().height / 2.0f);
    //Vec2 offset = center - playerPos;
    //_world->setPosition(offset);
}

void GameScene::render() {
    // Draw all scene children 
    Scene2::render();
    // Deck wizards + joystick still use SpriteBatch until moved into the graph
    //if (_batch != nullptr) {
    //    if (_batch->isDrawing()) {
    //        _batch->end();
    //    }
    //    _batch->setPerspective(getCamera()->getCombined());
    //    _batch->begin();
    //    _gameplayController.drawInteractiveOverlays(_batch);
    //    // Draw ocean and pause buttons on top of the deck controller.
    //    if (_deckIsOpen && _oceanButton)
    //    {
    //        _oceanButton->render(_batch);
    //    }
    //    if (_pauseButton)
    //    {
    //        _pauseButton->render(_batch);
    //    }
    //    
    //    
    //    _batch->end();
    //}
}

void GameScene::buildGeometry()
{
    // Scene-specific geometry can be built here later if needed.
    // Gameplay objects should be managed by GameplayController.
}
