//
//  DeckScene.cpp
//  Seacast
//
//  This is the primary class file for running the game.  You should study this
//  file for ideas on how to structure your primary game scene. This class
//  illustrates how to use the geometry tools in CUGL, and how to combine
//  them with the physics engine.
//
//  Note that this time we do not have any additional model classes.
//
//  Author: Cloud 9
//  Version: 2/26/26
//
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>

#include "DeckScene.h"

using namespace cugl;
using namespace cugl::scene2;
using namespace std;

#pragma mark -
#pragma mark Level Layout

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720

/** How many wizards start on the deck*/
#define NUM_WIZARDS 5

/** How big the deck wizards should be */
#define WIZARD_RADIUS SCENE_HEIGHT * 0.1

/** The extrustion width. */
#define LINE_WIDTH 50

/** The width of a handle. */
#define HANDLE_WIDTH 3

/** The ratio between the physics world and the screen. */
#define PHYSICS_SCALE 50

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
bool DeckScene::init(const std::shared_ptr<cugl::AssetManager>& assets) {
    // Initialize the scene to a locked width
    if (assets == nullptr) {
        return false;
    } else if (!Scene2::initWithHint(Size(0,SCENE_HEIGHT))) {
        return false;
    }
    
    _assets = assets;
    
    Size dimen = getSize();
    std::shared_ptr<scene2::SceneNode> scene = _assets->get<scene2::SceneNode>("deck");
    scene->setContentSize(dimen);
    scene->doLayout(); // Repositions the HUD
    
    //Set up button
    _oceanButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("deck.ocean"));
    
    _oceanButton->addListener([=,this](const std::string& name, bool down) {
           if (down) {
               _active = false;
           }
       });
    
    addChild(scene);

    
    // Start up the input handler
    _input.init();
    
    _world = std::make_shared<cugl::physics2::ObstacleWorld>();
    Rect r = Rect(0, 0, getSize().width, getSize().height);
    _world->init(r/PHYSICS_SCALE);
    
    buildGeometry();
    
    setActive(false);
    
    return true;
}

/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void DeckScene::dispose() {
    removeAllChildren();
    _oceanButton = nullptr;
}


#pragma mark -
#pragma mark Gameplay Handling
/**
 * The method called to indicate the start of a deterministic loop.
 *
 * This method is used instead of {@link #update} if {@link #setDeterministic}
 * is set to true. It marks the beginning of the core application loop,
 * which is concluded with a call to {@link #postUpdate}.
 *
 * This method should be used to process any events that happen early in
 * the application loop, such as user input or events created by the
 * {@link schedule} method. In particular, no new user input will be
 * recorded between the time this method is called and {@link #postUpdate}
 * is invoked.
 *
 * Note that the time passed as a parameter is the time measured from the
 * start of the previous frame to the start of the current frame. It is
 * measured before any input or callbacks are processed. It agrees with
 * the value sent to {@link #postUpdate} this animation frame.
 *
 * @param dt    The amount of time (in seconds) since the last frame
 */
void DeckScene::preUpdate(float dt) {
    // We always need to call this to update the state of input variables
    // This SYNCHRONIZES the call back functions with the animation frame.
    _input.update();
}

/**
 * The method called to provide a deterministic application loop.
 *
 * This method provides an application loop that runs at a guaranteed fixed
 * timestep. This method is (logically) invoked every {@link getFixedStep}
 * microseconds. By that we mean if the method {@link draw} is called at
 * time T, then this method is guaranteed to have been called exactly
 * floor(T/s) times this session, where s is the fixed time step.
 *
 * This method is always invoked in-between a call to {@link #preUpdate}
 * and {@link #postUpdate}. However, to guarantee determinism, it is
 * possible that this method is called multiple times between those two
 * calls. Depending on the value of {@link #getFixedStep}, it can also
 * (periodically) be called zero times, particularly if {@link #getFPS}
 * is much faster.
 *
 * As such, this method should only be used for portions of the application
 * that must be deterministic, such as the physics simulation. It should
 * not be used to process user input (as no user input is recorded between
 * {@link #preUpdate} and {@link #postUpdate}) or to animate models.
 *
 * The time passed to this method is NOT the same as the one passed to
 * {@link #preUpdate}. It will always be exactly the same value.
 *
 * @param step    The fixed timestep in microseconds
 */
void DeckScene::fixedUpdate(Uint64 step) {
}

/**
 * The method called to indicate the end of a deterministic loop.
 *
 * This method is used instead of {@link #update} if {@link #setDeterministic}
 * is set to true. It marks the end of the core application loop, which was
 * begun with a call to {@link #preUpdate}.
 *
 * This method is the final portion of the update loop called before any
 * drawing occurs. As such, it should be used to implement any final
 * animation in response to the simulation provided by {@link #fixedUpdate}.
 * In particular, it should be used to interpolate any visual differences
 * between the the simulation timestep and the FPS.
 *
 * This method should not be used to process user input, as no new input
 * will have been recorded since {@link #preUpdate} was called.
 *
 * Note that the time passed as a parameter is the time measured from the
 * last call to {@link #fixedUpdate}. That is because this method is used
 * to interpolate object position for animation.
 *
 * @param remain    The amount of time (in seconds) last fixedUpdate
 */
void DeckScene::postUpdate(float remain) {
}

/**
 * Draws all this scene to its associated SpriteBatch.
 *
 * The default implementation of this method simply draws the scene graph
 * to the sprite batch. By overriding it, you can do custom drawing
 * in its place. The expectation is that you will use the associated
 * SpriteBatch for drawing, but this is not required.
 */
void DeckScene::render() {
   
    // DO NOT DO THIS IN YOUR FINAL GAME
    _batch->setPerspective(getCamera()->getCombined());
    _batch->begin();
    
    cugl::Color4 c = Color4();
    _batch->setColor(c.set(196,150,90,255));
    _batch->fill(cugl::Rect(0,0,getSize().width,getSize().height));
    _batch->setColor(c.WHITE);
    for (cugl::Poly2 wizard : _poly_wizards){
        _batch->fill(wizard, getSize()/2);
    }

    _batch->end();
    
    cugl::scene2::Scene2::render();
}

/**
 * Sets whether the scene is currently active
 *
 * This method should be used to toggle all the UI elements.  Buttons
 * should be activated when it is made active and deactivated when
 * it is not.
 *
 * @param value whether the scene is currently active
 */
void DeckScene::setActive(bool value) {
    if (isActive() != value) {
        Scene2::setActive(value);
        _active = value;
        if (value) {
            _oceanButton->activate();
        } else {
            _oceanButton->deactivate();
            // If any were pressed, reset them
            _oceanButton->setDown(false);
        }
    }

}

/**
 * Rebuilds the geometry.
 *
 * This method should recreate all the polygons for the spline, the handles
 * and the falling star. It should also recreate all physics objects.
 *
 * However, to cut down on performance overhead, this method should NOT add
 * those physics objects to the world inside this method (as this method is
 * called repeatedly while the user moves a handle). Instead, those objects
 * should not be activated until the state is "stable".
 */
void DeckScene::buildGeometry() {
//    //Wizards
    cugl::PolyFactory pf = PolyFactory();
    for (int w = 0; w < NUM_WIZARDS; w++){
        Vec2 pos = {getSize()/(2*PHYSICS_SCALE),getSize()/(2*PHYSICS_SCALE)};
        pos.x += (w * WIZARD_RADIUS * 2) - (std::floor(NUM_WIZARDS/2) * WIZARD_RADIUS * 2);
        _poly_wizards.push_back(pf.makeCircle(pos, WIZARD_RADIUS));
    }
}
