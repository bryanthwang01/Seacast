#include "PlayerShip.h"

using namespace cugl;

bool PlayerShip::init() {

    Poly2 rect = Poly2(Rect(0,0,80,40));

    auto poly = scene2::PolygonNode::allocWithPoly(rect);
    poly->setColor(Color4::BLUE);
    poly->setPosition(500,300);

    _node = poly;
    _velocity = Vec2::ZERO;

    return true;
}

void PlayerShip::setDirection(const Vec2& dir) {
    _velocity = dir * 200;
}

void PlayerShip::update(float dt) {
    if (_node) {
        Vec2 newPos = _node->getPosition() + _velocity * dt;
        _node->setPosition(newPos);
    }
}