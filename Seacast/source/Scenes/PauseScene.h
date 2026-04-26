#ifndef __PAUSE_SCENE_H__
#define __PAUSE_SCENE_H__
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
class PauseScene : public cugl::scene2::Scene2 {
protected:
    bool _isOpen;
    bool _settingsOn;
    shared_ptr<scene2::Button> _restartButton;
    shared_ptr<scene2::Button> _exitButton;
    shared_ptr<scene2::Button> _settingsButton;

public:
#pragma mark -
#pragma mark Constructors
    /**
     * Creates a new game mode with the default values.
     *
     * This constructor does not allocate any objects or start the game.
     * This allows us to use the object without a heap pointer.
     */
    PauseScene() : cugl::scene2::Scene2() {}

    /**
     * Disposes of all (non-static) resources allocated to this mode.
     *
     * This method is different from dispose() in that it ALSO shuts off any
     * static resources, like the input controller.
     */
    ~PauseScene() { dispose(); }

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

    void update(float dt) override;

    /**
     * Draws all this scene to its associated SpriteBatch.
     *
     * The default implementation of this method simply draws the scene graph
     * to the sprite batch. By overriding it, you can do custom drawing
     * in its place. The expectation is that you will use the associated
     * SpriteBatch for drawing, but this is not required.
     */
    void render() override;
    
    void open(){if (!_isOpen){_isOpen = true; _restartButton->activate(); _exitButton->activate(); _settingsButton->activate();}};
    
    bool isOpen(){return _isOpen;};
    
    bool settingsOpen(){return _settingsOn;};
    void setSettingsOpen(bool open){_isOpen = open;};
};

#endif /* __PAUSE_SCENE_H__ */
