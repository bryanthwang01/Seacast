#ifndef __MENU_SCENE_H__
#define __MENU_SCENE_H__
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
class MenuScene : public cugl::scene2::Scene2 {
protected:
    bool _isOpen;
    bool _settingsOn;
    bool _tutorialOn;
    bool _musicStarted;
    std::shared_ptr<cugl::audio::Sound> _menuMusic;
    shared_ptr<scene2::Button> _startButton;
    shared_ptr<scene2::Button> _settingsButton;
    shared_ptr<scene2::Button> _tutorialButton;

    // The root node for the entire menu UI, used for transitions
    std::shared_ptr<cugl::scene2::SceneNode> _rootNode;
    
    struct OceanCard {
        // Node
        std::shared_ptr < cugl::scene2::SceneNode> node;
        // Used for sinusoidal motion effects - amplitude, frequency, current phase value
        std::tuple<float, float, float> sineParams;
        // Used for positioning to ignore sinusoidal effects
        float yValue = 0;
    };
    vector<OceanCard> _waveCards;
    
    shared_ptr<scene2::SceneNode> _ship;
    float _yMax;
    float _yMin;
    float _yStep;

    float _transitionState; // -1 for no transition, 0 for fully in menu scene (but transitioning)
    float _transitionRate; // Number of seconds a transition should last
    
    
public:
#pragma mark -
#pragma mark Constructors
    /**
     * Creates a new game mode with the default values.
     *
     * This constructor does not allocate any objects or start the game.
     * This allows us to use the object without a heap pointer.
     */
    MenuScene() : cugl::scene2::Scene2() {}

    /**
     * Disposes of all (non-static) resources allocated to this mode.
     *
     * This method is different from dispose() in that it ALSO shuts off any
     * static resources, like the input controller.
     */
    ~MenuScene() { dispose(); }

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
    bool init(const std::shared_ptr<cugl::AssetManager>& assets);


#pragma mark -
#pragma mark Gameplay Handling
    /**
     * Updates the menu
     *
     * @param dt    The amount of time (in seconds) since the last frame
     */
    void update(float dt, float musicVolume);

    void render() override;
    
    //Opens the menu scene. Must be called whenever the scene is reopened!
    void open() {
        if (!_isOpen) {
            _isOpen = true;
            _tutorialOn = false;
            _transitionState = -1.0f;
            if (_rootNode) {
                _rootNode->setPositionY(0); // Reset position in case we re-open
            }
            _startButton->activate();
            _startButton->setDown(false);
            if (_tutorialButton) _tutorialButton->setDown(false);
            if (_settingsButton) _settingsButton->setDown(false);
        }
    };
    
    bool isOpen(){return _isOpen;};
    bool isTutorial(){return _tutorialOn;};
    
    bool settingsOpen(){return _settingsOn;};
    void setSettingsOpen(bool open){_settingsOn = open;};
    
    bool isTransitioning() { return _transitionState >= 0.0f; }
};

#endif /* __MENU_SCENE_H__ */
