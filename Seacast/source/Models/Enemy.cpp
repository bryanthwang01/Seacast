

#include "Enemy.h"

using namespace cugl;

bool Enemy::init() {

    std::shared_ptr<cugl::physics2::WheelObstacle> wheel = cugl::physics2::WheelObstacle::alloc(_pos, _radius);

    cugl::PolyFactory factory;
    cugl::Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    auto circleNode = scene2::PolygonNode::allocWithPoly(circlePoly);
    circleNode->setColor(Color4::BLACK);
    circleNode->setPosition(_pos);

    _node = circleNode;

    return true;
}

void Enemy::setVelocity(const Vec2& velocity) {
    _velocity = velocity;
}

void Enemy::update(float dt) {
    if (_node) {
        Vec2 newPos = _node->getPosition() + _velocity * dt;
        _node->setPosition(newPos);
    }
}
