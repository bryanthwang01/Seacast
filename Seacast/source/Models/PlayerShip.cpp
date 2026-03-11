#include "PlayerShip.h"

using namespace cugl;

PlayerShip::PlayerShip() : _node(nullptr), _body(nullptr) {}

bool PlayerShip::init(const std::shared_ptr<scene2::SceneNode>& node,
                      const std::shared_ptr<physics2::PolygonObstacle>& body) {
    _node = node;
    _body = body;

    if (_body != nullptr) {
        _body->setLinearDamping(1.0f);
        _body->setAngularDamping(1.0f);
        _body->setName("player ship");
    }

    return _node != nullptr && _body != nullptr;
}

std::shared_ptr<scene2::SceneNode> PlayerShip::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> PlayerShip::getBody() const {
    return _body;
}

void PlayerShip::spawn(Vec2& pos, float angle) {
    if (_body == nullptr) return;
    _body->setPosition(pos);
    _body->setAngle(angle);
}

void PlayerShip::applyForwardForce(float force) {
    if (_body == nullptr) return;
    float currAngle = getAngle();
    b2Vec2 forceVec = b2Vec2(force * cos(currAngle), force * sin(currAngle));
    b2Vec2 posVec = b2Vec2(getPosition().x, getPosition().y);
    _body->getBody()->ApplyForce(forceVec, posVec, true);
}

void PlayerShip::applyRotationalForce(Vec2 direction) {
    if (_body == nullptr || direction.isZero()) return;

    float currAngle = getAngle();
    float targetAngle = std::atan2(direction.y, direction.x);
    float angleDiff = targetAngle - currAngle;

    // Normalize the angle to be between -pi and pi
    while (angleDiff < -M_PI) angleDiff += 2.0f * M_PI;
    while (angleDiff > M_PI) angleDiff -= 2.0f * M_PI;

    float stiffness = 5.0f;
    float torque = angleDiff * stiffness;
    _body->getBody()->ApplyTorque(torque, true);
}

Vec2 PlayerShip::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

Vec2 PlayerShip::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

float PlayerShip::getAngle() const {
    if (_body != nullptr) {
        return _body->getAngle();
    }
    return 0.0f;
}

void PlayerShip::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
        _node->setAngle(_body->getAngle());
    }
}
