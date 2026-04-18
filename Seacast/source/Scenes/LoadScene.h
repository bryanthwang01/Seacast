#ifndef __LOAD_SCENE_H__
#define __LOAD_SCENE_H__
#include <cugl/cugl.h>
#include <vector>

using namespace cugl;
using namespace scene2;

/**
 * This class is the primary gameplay constroller for the demo.
 *
 * A world has its own objects, assets, and input controller.  Thus this is
 * really a mini-GameEngine in its own right.  As in 3152, we separate it out
 * so that we can have a separate mode for the loading screen.
 */
class LoadScene : public cugl::scene2::Scene2 {
private:
    cugl::scene2::LoadingScene _loading;
    bool _loaded;
    /** The animated progress bar */
    std::shared_ptr<cugl::scene2::ProgressBar>  _bar;
    std::shared_ptr<cugl::scene2::Label>  _percent;

public:
#pragma mark -
#pragma mark Constructors

    LoadScene() : cugl::scene2::Scene2() {}
    
    bool init(const std::shared_ptr<cugl::AssetManager>& assets, const std::string directory);
    
    /**
     * Disposes of all (non-static) resources allocated to this mode.
     *
     * This method is different from dispose() in that it ALSO shuts off any
     * static resources, like the input controller.
     */
    ~LoadScene() { dispose(); }
    
    /**
     * Disposes of all (non-static) resources allocated to this mode.
     */
    void dispose() override;
    
#pragma mark -
#pragma mark Gameplay Handling
    /**
     * @param dt    The amount of time (in seconds) since the last frame
     */
    void update(float dt) override;
    
    /**
     * If all assets are loaded
     */
    bool isComplete(){return _loaded;};

};

#endif /* __LOADING_SCENE_H__ */
