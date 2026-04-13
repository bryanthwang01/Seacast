
#include "Wizard.h"

using namespace cugl;
using namespace std;

bool Wizard::init(std::shared_ptr<cugl::graphics::Texture> texture, Vec2 pos, float radius) {
    
    _texture = texture;
    _pos = pos;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->setPosition(_pos);
    float radius_pix = radius;
    float scale = radius_pix / texture->getSize().width * 2;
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
