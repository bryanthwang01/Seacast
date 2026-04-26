
#include "Wizard.h"

using namespace cugl;
using namespace std;

bool Wizard::init(std::shared_ptr<cugl::graphics::Texture> texture) {
    
    _texture = texture;

    shared_ptr<cugl::physics2::WheelObstacle> wheel = physics2::WheelObstacle::alloc(_pos, _radius);

    PolyFactory factory;
    Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    _body = circlePoly;
    
//    auto circleNode = scene2::PolygonNode::allocWithPoly(circlePoly);
//    circleNode->setColor(Color4::WHITE);
//    circleNode->setPosition(_pos);

//    _node = circleNode;

    return true;
}

void Wizard::setVelocity(const Vec2& velocity) {
    _velocity = velocity;
}

void Wizard::setPosition(const Vec2& position) {
    // Move both the logical position and the geometry so drawing follows the wizard
    Vec2 delta = position - _pos;
    _pos = position;

    Affine2 trans;
    trans.translate(delta);
    _body *= trans;
}

void Wizard::update(float dt) {
//    if (_node) {
//        Vec2 newPos = _node->getPosition() + _velocity * dt;
//        _node->setPosition(newPos);
//    }
}

void Wizard::draw(const shared_ptr<graphics::SpriteBatch>& batch){
    Affine2 trans = Affine2();
    trans.scale(_radius*2/_texture->getSize().width);
    trans.translate(_pos);
    Vec2 origin = Vec2(_radius,_radius);
    
    batch->setColor(Color4::WHITE);
    batch->draw(_texture, origin, trans);
}
