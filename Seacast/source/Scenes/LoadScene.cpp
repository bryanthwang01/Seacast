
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
    _faded = false;
    _alpha = 1;
    
    Size dimen = getSize();
    _screen_width = dimen.width;
    
    std::shared_ptr<scene2::SceneNode> scene = assets->get<scene2::SceneNode>("new load");
    scene->setContentSize(dimen);
    scene->doLayout();
    addChild(scene);
    
    _bar = std::dynamic_pointer_cast<scene2::ProgressBar>(assets->get<scene2::SceneNode>("new load.bar.bar"));
    _bar->setVisible(true);
    
    _percent = std::dynamic_pointer_cast<scene2::Label>(assets->get<scene2::SceneNode>("new load.bar.percent"));
    _percent->setVisible(false);
    
    std::shared_ptr<graphics::Texture> wave = assets->get<cugl::graphics::Texture>("loading wave");
    int numWaves = 5;
    float height = (2*dimen.height/3)/(numWaves/2);
    float scale = height / wave->getHeight();
    float hGap = dimen.width*0.2;
    float vGap = scale*wave->getHeight()/2.5;
    
    for (int i = numWaves-1; i >= 0; i--){
        std::shared_ptr<scene2::SpriteNode> node = scene2::SpriteNode::allocWithSheet(wave, 1, 1);
        node->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
        float x = hGap * i;
        x = i % 2 == 1 ? x : -x;
        node->setScale(scale);
        node->setPosition(x, (vGap * i)-vGap);
        addChild(node);
        OceanCard card;
        card.node = node;
        // Tuple values are amplitude, frequency, current phase
        card.sineParams = std::make_tuple(5, 2, vGap*i); // Hard-coded values (for now)
        card.yValue = (vGap * i)-vGap;
        _waveCards.push_back(card);
        if (i == 3){
            _ship = scene2::SpriteNode::allocWithSheet(assets->get<cugl::graphics::Texture>("loading ship"), 1, 1);
            _ship->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
            _ship->setPosition(0, (vGap * i)-vGap);
            _angle_max = M_PI/20;
            _angle_step = _angle_max/40;
            addChild(_ship);
        }
    }
    wave = nullptr;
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
    float progress = _loading.getProgress();
    float end = _screen_width - _ship->getWidth();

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
    
    //progress position
    if (!_loaded){
        float pos = _ship->getPositionX() + end/100;
        if (pos > end * progress){
            pos = end * progress;
        }
        _ship->setPositionX(pos);
    }
    
    //rock the boat
    float ang = _ship->getAngle();
    ang += _angle_step;
    if ((ang > _angle_max && _angle_max > 0) || (ang < _angle_max && _angle_max < 0)){
        ang = _angle_max;
        _angle_step = -_angle_step;
        _angle_max = -_angle_max;
    }
    _ship->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    _ship->setAngle(ang);
    _ship->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
    
    _loaded = (progress >= 1 && _ship->getPositionX() >= end) || _loaded;
    if (_loaded){
        _alpha -= dt;
        _alpha = _alpha < 0 ? 0 : _alpha;
        setColor(Color4f(1, 1, 1,_alpha));
        _faded = _alpha == 0;
    }
    
}

/**
 * Disposes of all (non-static) resources allocated to this mode.
 */
void LoadScene::dispose() {
    _loading.dispose();
    _bar = nullptr;
    _percent = nullptr;
    for (auto &card : _waveCards)
    {
        card.node = nullptr;
    }
    _waveCards.clear();
    _ship = nullptr;
    Scene2::dispose();
}
