

#include "Obstacle.h"

using namespace cugl;

bool Obstacle::init() {

    std::shared_ptr<cugl::physics2::WheelObstacle> wheel = cugl::physics2::WheelObstacle::alloc(_pos, _radius);

    cugl::PolyFactory factory;
    cugl::Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    auto circleNode = scene2::PolygonNode::allocWithPoly(circlePoly);
    circleNode->setColor(Color4::BLACK);
    circleNode->setPosition(_pos);

    _node = circleNode;

    return true;
}

void Obstacle::setVelocity(const Vec2& velocity) {
    _velocity = velocity;
}

void Obstacle::update(float dt) {
    if (_node) {
        Vec2 newPos = _node->getPosition() + _velocity * dt;
        _node->setPosition(newPos);
    }
}
