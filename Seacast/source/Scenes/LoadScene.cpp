
#include <cugl/cugl.h>
#include <cugl/core/math/polygon/CUPathFactory.h>  // Bug that this is not in <cugl/cugl.h>
#include <iostream>
#include <sstream>

#include "LoadScene.h"

using namespace cugl;
using namespace std;

#pragma mark -
#pragma mark Level Layout

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720


#pragma mark -
#pragma mark Constructors

bool LoadScene::init(const std::shared_ptr<cugl::AssetManager>& assets, const std::string directory){
    if (assets == nullptr){
        return false;
    }else if (!Scene2::initWithHint(Size(0,SCENE_HEIGHT)))
    {
        return false;
    }else if (!_loading.init(assets, directory)){
        return false;
    }
    
    _loaded = false;
    
    Size dimen = getSize();
    
    std::shared_ptr<scene2::SceneNode> scene = assets->get<scene2::SceneNode>("new load");
    scene->setContentSize(dimen);
    scene->doLayout();
    addChild(scene);
    
    _bar = std::dynamic_pointer_cast<scene2::ProgressBar>(assets->get<scene2::SceneNode>("new load.bar.bar"));
    _bar->setVisible(true);
    
    _percent = std::dynamic_pointer_cast<scene2::Label>(assets->get<scene2::SceneNode>("new load.bar.percent"));
    
    _loading.start();
    
    return true;
}

#pragma mark -
#pragma mark Gameplay Handling

/**
 * @param dt    The amount of time (in seconds) since the last frame
 */
void LoadScene::update(float dt) {
    _loading.update(dt);
    _bar->setProgress(_loading.getProgress());
    _percent->setText(to_string(int(_loading.getProgress()*100)) + "%");
    _loaded = _loading.getProgress() >= 1;
    CULog("loading %f", _loading.getProgress());
}

/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void LoadScene::dispose() {
    _loading.dispose();
    _bar = nullptr;
    Scene2::dispose();
}
