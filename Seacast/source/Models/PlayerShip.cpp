#include "PlayerShip.h"

using namespace cugl;

PlayerShip::PlayerShip() : _node(nullptr), _body(nullptr) {}

bool PlayerShip::init(const std::shared_ptr<scene2::SceneNode>& node,
                      const std::shared_ptr<physics2::PolygonObstacle>& body) {
    _node = node;
    _body = body;

    if (_body != nullptr) {
        _body->setLinearDamping(0.0f);
        _body->setAngularDamping(0.0f);
    }

    return _node != nullptr && _body != nullptr;
}

std::shared_ptr<scene2::SceneNode> PlayerShip::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> PlayerShip::getBody() const {
    return _body;
}

Vec2 PlayerShip::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

void PlayerShip::setPosition(const Vec2& pos) {
    if (_body != nullptr) {
        _body->setPosition(pos);
    }
    if (_node != nullptr) {
        _node->setPosition(pos);
    }
}

Vec2 PlayerShip::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

void PlayerShip::setVelocity(const Vec2& vel) {
    if (_body != nullptr) {
        _body->setLinearVelocity(vel);
    }
}

float PlayerShip::getAngle() const {
    if (_body != nullptr) {
        return _body->getAngle();
    }
    return 0.0f;
}

void PlayerShip::setAngle(float angle) {
    if (_body != nullptr) {
        _body->setAngle(angle);
    }
    if (_node != nullptr) {
        _node->setAngle(angle);
    }
}

void PlayerShip::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
        _node->setAngle(_body->getAngle());
    }
}
