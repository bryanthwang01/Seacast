
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>
#include <cugl/audio/CUAudioEngine.h>
#include <cugl/audio/CUAudioQueue.h>

#include "MenuScene.h"

using namespace cugl;
using namespace std;
using namespace audio;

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
    _musicStarted = false;
    
    Size dimen = getSize();
    
    
    _rootNode = assets->get<scene2::SceneNode>("title screen");
    _rootNode->setContentSize(dimen);
    _rootNode->doLayout();
    addChild(_rootNode);
    
    _ship = assets->get<scene2::SceneNode>("title screen.ship");
    _ship->setScale(dimen.height/900);

    float h = dimen.height*0.025;
    _yMax = _ship->getPositionY() + h;
    _yMin = _ship->getPositionY() - h;
    _yStep = 0.2;
    
    std::shared_ptr<scene2::SceneNode> wave1 = assets->get<scene2::SceneNode>("title screen.wave1");
    std::shared_ptr<scene2::SceneNode> wave2 = assets->get<scene2::SceneNode>("title screen.wave2");

    float width = 3*dimen.width/2;
    float scale = width / wave1->getWidth();
    float y = dimen.height*0.3;
    float vGap = scale*wave1->getHeight()/4;
    
    wave1->setScale(scale);
    wave1->setPosition(dimen.width/2, y);
    OceanCard card1;
    card1.node = wave1;
    // Tuple values are amplitude, frequency, current phase
    card1.sineParams = std::make_tuple(7, 3, y); // Hard-coded values (for now)
    card1.yValue = y;
    _waveCards.push_back(card1);

    wave2->setScale(scale);
    wave2->setPosition(dimen.width/2, y - vGap);
    OceanCard card2;
    card2.node = wave2;
    // Tuple values are amplitude, frequency, current phase
    card2.sineParams = std::make_tuple(10, 3, y - vGap); // Hard-coded values (for now)
    card2.yValue = y - vGap;
    _waveCards.push_back(card2);
    
    
    _startButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("title screen.startmenu.menu.start"));
    _startButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            //_isOpen = false;
            // Initiate transition instead of immediately closing
            _transitionState = 0.0f;
        }
    });
    
    _tutorialButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("title screen.startmenu.menu.tutorial"));
    _tutorialButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            //CULog("Click button");
            //_isOpen = false;
            _transitionState = 0.0f;
            _tutorialOn = true;
        }
    });
    
    _settingsButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("title screen.settings"));
    _settingsButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _settingsOn = true;
        }
    });
    
    _menuMusic = assets->get<Sound>("menu");

    _transitionState = -1;
    _transitionRate = 1;

    return true;
}
/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void MenuScene::dispose() {
    _startButton = nullptr;
    _settingsButton = nullptr;
    _tutorialButton = nullptr;
    _menuMusic = nullptr;
    _rootNode = nullptr; // Clear root node
    
    for (auto &card : _waveCards)
    {
        card.node = nullptr;
    }
    _waveCards.clear();
    _ship = nullptr;
    
    //AudioEngine::get()->getMusicQueue()->clear(1.0f);
    Scene2::dispose();
}


#pragma mark -
#pragma mark Gameplay Handling
/**
 * Updates the menu
 *
 * @param dt    The amount of time (in seconds) since the last frame
 */
void MenuScene::update(float dt, float musicVolume) {
    if (AudioEngine::get()->getMusicQueue()->getPending() == 0 && !_musicStarted){
        AudioEngine::get()->getMusicQueue()->play(_menuMusic, true, 1.0f, 1.0f);
        _musicStarted = true;
    }

    AudioEngine::get()->getMusicQueue()->setVolume(musicVolume); //Update volume

    // If transition is happening, do transition
    if (_transitionState >= 0.0f) {
        // Deactivate all buttons on the first frame of the transition
        if (_startButton->isActive()) {
            _startButton->deactivate();
            _settingsButton->deactivate();
            _tutorialButton->deactivate();
        }

        _transitionState += dt;

        // Calculate interpolation and move the entire root node up
        float t = _transitionState / _transitionRate;
        if (t > 1.0f) t = 1.0f;

        _rootNode->setPositionY(t * SCENE_HEIGHT);

        // Transition is complete
        if (_transitionState >= _transitionRate) {
            _isOpen = false;
        }
    }
    else {
        // If no transition happening, then handle other button pressing
        if (_settingsOn) {
            _startButton->deactivate();
            _tutorialButton->deactivate();
            _settingsButton->deactivate();
            _settingsButton->setVisible(false);
            _settingsButton->setDown(false);
        }
        else {
            if (!_startButton->isActive()) _startButton->activate();
            _settingsButton->setVisible(true);
            if (!_settingsButton->isActive()) _settingsButton->activate();
            if (!_tutorialButton->isActive()) _tutorialButton->activate();
        }
    }
    for (auto &card : _waveCards)
    {
        tuple<float, float, float> &values = card.sineParams;
        float &phase = get<2>(values);
        phase += dt * get<1>(values);
        while (phase > 2 * M_PI)
            phase -= 2 * M_PI; // Ensure phase within range
        float amp = get<0>(card.sineParams);
        card.node->setPositionY(card.yValue + amp * sin(phase));
    }
    float y = _ship->getPositionY();
    y += _yStep;
    if ((y >= _yMax) || (y <= _yMin)){
        _yStep = -_yStep;
    }
    _ship->setPositionY(y);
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

    Scene2::render();
}
