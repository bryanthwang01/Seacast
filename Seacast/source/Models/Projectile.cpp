#include "Projectile.h"

using namespace cugl;

Projectile::Projectile() : _node(nullptr), _body(nullptr) {}

bool Projectile::init(const std::shared_ptr<scene2::SceneNode>& node,
                      const std::shared_ptr<physics2::PolygonObstacle>& body) {
    _node = node;
    _body = body;

    if (_body != nullptr) {
        _body->setLinearDamping(0.0f);
        _body->setAngularDamping(0.0f);
    }

    return _node != nullptr && _body != nullptr;
}

std::shared_ptr<scene2::SceneNode> Projectile::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> Projectile::getBody() const {
    return _body;
}

Vec2 Projectile::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

void Projectile::setPosition(const Vec2& pos) {
    if (_body != nullptr) {
        _body->setPosition(pos);
    }
    if (_node != nullptr) {
        _node->setPosition(pos);
    }
}

Vec2 Projectile::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

void Projectile::setVelocity(const Vec2& vel) {
    if (_body != nullptr) {
        _body->setLinearVelocity(vel);
    }
}

void Projectile::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
    }
}
