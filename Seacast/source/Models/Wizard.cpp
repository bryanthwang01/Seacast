
#include "Wizard.h"

using namespace cugl;
using namespace std;

bool Wizard::init(std::shared_ptr<cugl::graphics::Texture> texture, Vec2 pos, float radius, float currFrame) {
    
    _pos = pos;
    _numFrames = WizardData::FRAMES;
    _node = scene2::SpriteNode::allocWithSheet(texture, WizardData::SHEET_ROWS, WizardData::SHEET_ROWS);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _animationSpeed = WizardData::ANIMATION_SPEED;
    _currFrame = currFrame;
    _node->setFrame(_currFrame);
    _node->setPosition(_pos);
    float scale = radius / ((texture->getSize().width/WizardData::SHEET_COLS)/2);
    _node->setScale(scale);

    PolyFactory factory;
    Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    _body = circlePoly;
   

    return true;
}

void Wizard::setPosition(const Vec2& position) {
    _pos = position;
    _node->setPosition(_pos);
}

void Wizard::update(float dt) {
    _currFrame += _animationSpeed;
    if (_currFrame > _numFrames - 1){
        _currFrame = 0;
    }
    _node->setFrame(_currFrame);
}

void Wizard::dispose(){
    _node = nullptr;
}
