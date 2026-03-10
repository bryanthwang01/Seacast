

#include "Enemy.h"

using namespace cugl;

bool Enemy::init(const std::shared_ptr<cugl::scene2::SceneNode>& node,
    const std::shared_ptr<cugl::physics2::PolygonObstacle>& body) {
    _node = node;
    _body = body;

    // TODO: add enemy specific physics parameters (such as damping, density, etc.)

    return _body != nullptr && _node != nullptr;
}

void Enemy::applyForceLin(Vec2 force) {}

void Enemy::applyForceRot(float force) {}

void Enemy::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
        _node->setAngle(_body->getAngle());
    }
}