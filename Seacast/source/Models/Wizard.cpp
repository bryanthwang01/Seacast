
#include "Wizard.h"

using namespace cugl;
using namespace std;

bool Wizard::init(std::shared_ptr<cugl::graphics::Texture> texture, Vec2 pos, float radius, float currFrame) {
    
    _pos = pos;
    _numFrames = WizardData::FRAMES;
    _node = scene2::SpriteNode::allocWithSheet(texture, WizardData::SHEET_COLS, WizardData::SHEET_ROWS);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _animationSpeed = WizardData::ANIMATION_SPEED;
    _currFrame = currFrame;
    _node->setFrame(_currFrame);
    _node->setPosition(_pos);
    float radius_pix = radius;
    float scale = radius_pix / (texture->getSize().width/2) * 2;
    _node->setScale(scale);

    PolyFactory factory;
    Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    _body = circlePoly;
   

    return true;
}

void Wizard::setPosition(const Vec2& position) {
    // Move both the logical position and the geometry so drawing follows the wizard
    //Vec2 delta = position - _pos;
    _pos = position;

    //Affine2 trans;
    //trans.translate(delta);
    //_body *= trans;
    _node->setPosition(_pos);
}

void Wizard::update(float dt) {
    _currFrame += _animationSpeed;
    if (_currFrame > _numFrames - 1){
        _currFrame = 0;
    }
    _node->setFrame(_currFrame);
//    if (_node) {
//        Vec2 newPos = _node->getPosition() + _velocity * dt;
//        _node->setPosition(newPos);
//    }
}

//void Wizard::draw(const shared_ptr<graphics::SpriteBatch>& batch){
//    Affine2 trans = Affine2();
//    trans.scale(_radius*2/_texture->getSize().width);
//    trans.translate(_pos);
//    Vec2 origin = Vec2(_radius,_radius);
//    
//    batch->setColor(Color4::WHITE);
//    batch->draw(_texture, origin, trans);
//}
