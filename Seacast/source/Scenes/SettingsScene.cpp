
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>

#include "SettingsScene.h"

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
bool SettingsScene::init(const std::shared_ptr<cugl::AssetManager>& assets, const std::shared_ptr<cugl::JsonValue> &settings) {

    if (assets == nullptr){
        return false;
    }else if (!Scene2::initWithHint(Size(0,SCENE_HEIGHT)))
    {
        return false;
    }
    
    Size dimen = getSize();
    
    std::shared_ptr<scene2::SceneNode> scene = assets->get<scene2::SceneNode>("settings");
    scene->setContentSize(dimen);
    scene->doLayout();
    addChild(scene);
    
    
    _settings = settings;
    _musicVolume = _settings->getFloat("music volume");
    _sfxVolume = _settings->getFloat("sfx volume");
    
    _lastMusicVolume = _musicVolume;
    _lastSFXVolume =  _sfxVolume;
    
    _musicIsMuted = _musicVolume == 0;
    _sfxIsMuted = _sfxVolume == 0;
    
    _musicSlider = std::dynamic_pointer_cast<scene2::Slider>(assets->get<scene2::SceneNode>("settings.back.menu.music bar.bar"));
    _musicSlider->setValue(_musicVolume);
    _musicSlider->addListener([this](const std::string& name, float value) {
        if (value != _musicVolume) {
            _musicVolume = value;
            _musicIsMuted = _musicVolume == 0;
            _settings->get("music volume")->set(_musicVolume);
            std::string path = cugl::Application::get()->getSaveDirectory() + "settings.json";
            cugl::JsonWriter::alloc(path)->writeJson(_settings);
//            CULog("%s", _settings->toString(true).c_str());
        }
    });
    
    _sfxSlider = std::dynamic_pointer_cast<scene2::Slider>(assets->get<scene2::SceneNode>("settings.back.menu.sfx bar.bar"));
    _sfxSlider->setValue(_sfxVolume);
    _sfxSlider->addListener([this](const std::string& name, float value) {
        if (value != _sfxVolume) {
            _sfxVolume = value;
            CULog("sfx volume %f", _sfxVolume);
            _settings->get("sfx volume")->set(_sfxVolume);
            std::string path = cugl::Application::get()->getSaveDirectory() + "settings.json";
            cugl::JsonWriter::alloc(path)->writeJson(_settings);
//            CULog("%s", _settings->toString(true).c_str());
        }
    });
    
    _musicButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("settings.back.menu.music bar.mute"));
    _musicButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _lastMusicVolume = _musicVolume;
            _musicSlider->setValue(0);
        }else if (_musicIsMuted){
            _musicSlider->setValue(_lastMusicVolume);
        }
    });
    
    _sfxButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("settings.back.menu.sfx bar.mute"));
    _sfxButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _lastSFXVolume = _sfxVolume;
            _sfxSlider->setValue(0);
        }else if (_sfxIsMuted){
            _sfxSlider->setValue(_lastSFXVolume);
        }
    });
    
    _closeButton = std::dynamic_pointer_cast<scene2::Button>(assets->get<scene2::SceneNode>("settings.close"));
    _closeButton->addListener([this](const std::string &name, bool down)
    {
        if (down) {
            _isOpen = false;
        }
    });
    
    _isOpen = false;
    
    setActive(false);

    return true;
}
/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void SettingsScene::dispose() {
    _settings = nullptr;
    _musicSlider = nullptr;
    _sfxSlider = nullptr;
    _musicButton = nullptr;
    _sfxButton = nullptr;
    _closeButton = nullptr;
}


#pragma mark -
#pragma mark Gameplay Handling
/**
 * Updates the settings
 *
 * @param dt    The amount of time (in seconds) since the last frame
 */
void SettingsScene::update(float dt) {
    _musicIsMuted = _musicVolume == 0;
    _sfxIsMuted = _sfxVolume == 0;
    _musicButton->setDown(_musicIsMuted);
    _sfxButton->setDown(_sfxIsMuted);
    
    if(isActive() && !_musicSlider->isActive()){
        _musicSlider->activate();
        _sfxSlider->activate();
        _musicButton->activate();
        _sfxButton->activate();
        _closeButton->activate();
    }else if (!isActive() && _musicSlider->isActive()){
        _musicSlider->deactivate();
        _sfxSlider->deactivate();
        _musicButton->deactivate();
        _sfxButton->deactivate();
        _closeButton->deactivate();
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
void SettingsScene::render() {

    Scene2::render();
}
