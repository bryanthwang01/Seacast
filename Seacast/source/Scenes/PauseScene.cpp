
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>

#include "PauseScene.h"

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
bool PauseScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {

    if (assets == nullptr){
        return false;
    }else if (!Scene2::initWithHint(Size(0,SCENE_HEIGHT)))
    {
        return false;
    }

    return true;
}
/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void PauseScene::dispose() {
    // NOTHING TO DO THIS TIME
}


#pragma mark -
#pragma mark Gameplay Handling
 /*
 * @param dt    The amount of time (in seconds) since the last frame
 */
void PauseScene::update(float dt) {
    // We always need to call this to update the state of input variables
    // This SYNCHRONIZES the call back functions with the animation frame.

    // ADD CODE HERE
}

/**
 * Draws all this scene to its associated SpriteBatch.
 *
 * The default implementation of this method simply draws the scene graph
 * to the sprite batch. By overriding it, you can do custom drawing
 * in its place. The expectation is that you will use the associated
 * SpriteBatch for drawing, but this is not required.
 */
void PauseScene::render() {

    if (getSpriteBatch() == nullptr) {
        std::cout << "BATCH IS NULL\n";
    }
    else {
        std::cout << "BATCH OK\n";
    }

    Scene2::render();
}
