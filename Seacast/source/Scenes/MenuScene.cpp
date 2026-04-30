
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>

#include "MenuScene.h"

using namespace cugl;
using namespace std;

#pragma mark -
#pragma mark Level Layout

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720


#pragma mark -
#pragma mark Constructors
/**
 * Initializes the controller contents, and starts the game
 *
 * The constructor does not allocate any objects or memory.  This allows
 * us to have a non-pointer reference to this controller, reducing our
 * memory allocation.  Instead, allocation happens in this method.
 *
 * @param assets    The (loaded) assets for this game mode
 *
 * @return true if the controller is initialized properly, false otherwise.
 */
bool MenuScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {

    if (assets == nullptr){
        return false;
    }else if (!Scene2::initWithHint(Size(0,SCENE_HEIGHT)))
    {
        return false;
    }
    
    
    
    _isOpen = false;
    _settingsOn = false;
    _tutorialOn = false;
    
    Size dimen = getSize();
    
    std::shared_ptr<scene2::SceneNode> scene = assets->get<scene2::SceneNode>("title screen");
    scene->setContentSize(dimen);
    scene->doLayout();
    addChild(scene);
    
    _startButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("title screen.startmenu.menu.start"));
    _startButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _isOpen = false;
        }
    });
    
//    _settingsButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("title screen.startmenu.menu.settings"));
//    _settingsButton->addListener([this](const std::string &name, bool down)
//    {
//        if (down) {
//            _settingsOn = true;
//        }
//    });
    
    _tutorialButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("titlescreen.startmenu.menu.tutorial"));
    _tutorialButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _tutorialOn = true;
        }
    });



    return true;
}
/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void MenuScene::dispose() {
    _startButton = nullptr;
    _settingsButton = nullptr;
    Scene2::dispose();
}


#pragma mark -
#pragma mark Gameplay Handling
/**
 * Updates the menu
 *
 * @param dt    The amount of time (in seconds) since the last frame
 */
void MenuScene::update(float dt) {
    if (_settingsOn){
        _startButton->deactivate();
        _settingsButton->deactivate();
        _settingsButton->setDown(false);
    }else{
        _startButton->activate();
        //_settingsButton->activate();
    }
}

/**
 * Draws all this scene to its associated SpriteBatch.
 *
 * The default implementation of this method simply draws the scene graph
 * to the sprite batch. By overriding it, you can do custom drawing
 * in its place. The expectation is that you will use the associated
 * SpriteBatch for drawing, but this is not required.
 */
void MenuScene::render() {

//    if (getSpriteBatch() == nullptr) {
//        std::cout << "BATCH IS NULL\n";
//    }
//    else {
//        std::cout << "BATCH OK\n";
//    }

    Scene2::render();
}
