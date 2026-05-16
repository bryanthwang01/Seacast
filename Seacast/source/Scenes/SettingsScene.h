#ifndef __SETTINGS_SCENE_H__
#define __SETTINGS_SCENE_H__
#include <cugl/cugl.h>
#include <vector>

using namespace cugl;
using namespace std;

/**
 * This class is the primary gameplay constroller for the demo.
 *
 * A world has its own objects, assets, and input controller.  Thus this is
 * really a mini-GameEngine in its own right.  As in 3152, we separate it out
 * so that we can have a separate mode for the loading screen.
 */
class SettingsScene : public cugl::scene2::Scene2 {
protected:
    bool _isOpen;
    //Saved settings
    std::shared_ptr<cugl::JsonValue> _settings;
    
    //volume sliders
    std::shared_ptr<cugl::scene2::Slider> _musicSlider;
    std::shared_ptr<cugl::scene2::Slider> _sfxSlider;
    
    //buttons
    std::shared_ptr<cugl::scene2::Button> _musicButton;
    std::shared_ptr<cugl::scene2::Button> _sfxButton;
    std::shared_ptr<cugl::scene2::Button> _closeButton;
    
    //Volume settings
    float _musicVolume;
    float _lastMusicVolume;
    float _lastSFXVolume;
    float _sfxVolume;
    
    bool _musicIsMuted;
    bool _sfxIsMuted;
    
    
public:
#pragma mark -
#pragma mark Constructors
    /**
     * Creates a new game mode with the default values.
     *
     * This constructor does not allocate any objects or start the game.
     * This allows us to use the object without a heap pointer.
     */
    SettingsScene() : cugl::scene2::Scene2(), _musicVolume(1.0f), _sfxVolume(1.0f) {}

    /**
     * Disposes of all (non-static) resources allocated to this mode.
     *
     * This method is different from dispose() in that it ALSO shuts off any
     * static resources, like the input controller.
     */
    ~SettingsScene() { dispose(); }

    /**
     * Disposes of all (non-static) resources allocated to this mode.
     */
    void dispose() override;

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
    bool init(const std::shared_ptr<cugl::AssetManager>& assets, const std::shared_ptr<cugl::JsonValue> &settings);


#pragma mark -
#pragma mark Gameplay Handling
    /**
     * Updates the settings
     *
     * @param dt    The amount of time (in seconds) since the last frame
     */
    void update(float dt) override;

    void render() override;
    
   
    void open(){if (!_isOpen){_isOpen = true;}};
    
    bool isOpen(){return _isOpen;};
    
    float getMusicVolume(){return _musicVolume;};
    float getSFXVolume(){return _sfxVolume;};
    
};

#endif /* __SETTINGS_SCENE_H__ */
