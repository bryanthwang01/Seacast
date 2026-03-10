#include "PlayerShip.h"

using namespace cugl;

bool PlayerShip::init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
    const std::shared_ptr<cugl::physics2::PolygonObstacle>& body) {
    _node = node;
    _body = body;

    // TODO: add player ship specific physics parameters (such as damping, density, etc.)

    // TEMPORARY
    Poly2 rect = Poly2(Rect(0, 0, 80, 40));
    auto poly = scene2::PolygonNode::allocWithPoly(rect);
    poly->setColor(Color4::BLUE);
    poly->setPosition(500,300);
    _node = poly;
    _body->setLinearVelocity(Vec2::ZERO);

    return _body != nullptr && _node != nullptr;
}

void PlayerShip::applyForceLin(Vec2 force) {}

void PlayerShip::applyForceRot(float force) {}

void PlayerShip::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
        _node->setAngle(_body->getAngle());
    }
}
