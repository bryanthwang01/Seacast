#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager> &assets)
{
    if (assets == nullptr)
    {
        return false;
    }
    _assets = assets;
    if (!Scene2::init())
    {
        return false;
    }

    _deckIsOpen = false;

    // Initialize scene nodes
    _world = scene2::SceneNode::alloc();
    _hud = scene2::SceneNode::alloc();
    addChild(_world);
    addChild(_hud);

    // Initialize gameplay controller
    _gameplayController = GameplayController();
    _gameplayController.loadAssets(assets);
    _gameplayController.setWorldNode(_world);
    _gameplayController.setHUDNode(_hud);
    _gameplayController.init(getSize());

    // Build any scene-owned geometry if needed
    buildGeometry();

    Size dimen = getSize();
    std::shared_ptr<scene2::SceneNode> oceanScene = _assets->get<scene2::SceneNode>("ocean");
    oceanScene->setContentSize(dimen);
    oceanScene->doLayout(); // Repositions the HUD

    // Set up buttons
    _deckButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("ocean.deck button"));
    _deckButton->addListener([=, this](const std::string &name, bool down)
                             {
           if (down) {
               _deckIsOpen = true;
               _gameplayController.setDeck(true);
           } });
    addChild(oceanScene);

    std::shared_ptr<scene2::SceneNode> deckScene = _assets->get<scene2::SceneNode>("deck");
    deckScene->setContentSize(dimen);
    deckScene->doLayout(); // Repositions the HUD

    _oceanButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("deck.ocean button"));
    _oceanButton->addListener([=, this](const std::string &name, bool down)
                              {
               if (down) {
                   _deckIsOpen = false;
                   _gameplayController.setDeck(false);
               } });

    addChild(deckScene);
    
    std::shared_ptr<scene2::SceneNode> pauseScene = _assets->get<scene2::SceneNode>("pause");
    pauseScene->setContentSize(dimen);
    pauseScene->doLayout(); // Repositions the HUD

    _pauseButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("pause.pause button"));
    _pauseButton->addListener([=, this](const std::string &name, bool down)
                              {
               if (down) {
                   _deckIsOpen = false;
                   _gameplayController.reset();
               } });

    addChild(pauseScene);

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
        _pauseButton->activate();
        _oceanButton->activate();
        _deckButton->deactivate();
        _deckButton->setDown(false);
    }
    else
    {
        _pauseButton->activate();
        _deckButton->activate();
        _oceanButton->deactivate();
        _oceanButton->setDown(false);
    }
    _deckButton->setVisible(!_deckIsOpen);
    _oceanButton->setVisible(_deckIsOpen);
    _pauseButton->setDown(false);

    // Forward high-level update to the gameplay controller
    _gameplayController.update(dt);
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

//void GameScene::render()
//{
//    //  TODO: DO NOT DO THIS IN YOUR FINAL GAME
//    _batch->setPerspective(getCamera()->getCombined());
//    _batch->begin();
//
//    _gameplayController.draw(_batch);
//
//    _batch->end();
//    Scene2::render();
//}

void GameScene::render() {
    // Draw all scene children 
    Scene2::render();
    // Deck wizards + joystick still use SpriteBatch until moved into the graph
    if (_batch != nullptr) {
        if (_batch->isDrawing()) {
            _batch->end();
        }
        _batch->setPerspective(getCamera()->getCombined());
        _batch->begin();
        _gameplayController.drawInteractiveOverlays(_batch);
        // Draw ocean and pause buttons on top of the deck controller.
        if (_deckIsOpen && _oceanButton)
        {
            _oceanButton->render(_batch);
        }
        if (_pauseButton)
        {
            _pauseButton->render(_batch);
        }
        _batch->end();
    }
}

void GameScene::buildGeometry()
{
    // Scene-specific geometry can be built here later if needed.
    // Gameplay objects should be managed by GameplayController.
}
