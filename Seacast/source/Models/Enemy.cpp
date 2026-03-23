#include "Enemy.h"
#include <cmath>

using namespace cugl;

Enemy::Enemy()
: _node(nullptr),
  _body(nullptr),
  _texture(nullptr),
  _moveSpeed(3.0f),
  _shootCooldown(1.5f),
  _shootTimer(0.0f) {
}

bool Enemy::init(const std::shared_ptr<scene2::SceneNode>& node,
                 const std::shared_ptr<physics2::PolygonObstacle>& body,
                 const std::shared_ptr<graphics::Texture>& texture) {
    if (node == nullptr || body == nullptr || texture == nullptr) {
        return false;
    }

    _node = node;
    _body = body;
    _texture = texture;

    _node->setPosition(_body->getPosition());
    _node->setAngle(_body->getAngle());

    return true;
}

std::shared_ptr<scene2::SceneNode> Enemy::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> Enemy::getBody() const {
    return _body;
}

Vec2 Enemy::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

void Enemy::setPosition(const Vec2& pos) {
    if (_body != nullptr) {
        _body->setPosition(pos);
    }
    if (_node != nullptr) {
        _node->setPosition(pos);
    }
}

Vec2 Enemy::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

void Enemy::setVelocity(const Vec2& vel) {
    if (_body != nullptr) {
        _body->setLinearVelocity(vel);
    }
}

float Enemy::getAngle() const {
    if (_body != nullptr) {
        return _body->getAngle();
    }
    return 0.0f;
}

void Enemy::setAngle(float angle) {
    if (_body != nullptr) {
        _body->setAngle(angle);
    }
    if (_node != nullptr) {
        _node->setAngle(angle);
    }
}

float Enemy::getMoveSpeed() const {
    return _moveSpeed;
}

void Enemy::setMoveSpeed(float speed) {
    _moveSpeed = speed;
}

float Enemy::getShootCooldown() const {
    return _shootCooldown;
}

void Enemy::setShootCooldown(float cooldown) {
    _shootCooldown = cooldown;
}

float Enemy::getShootTimer() const {
    return _shootTimer;
}

void Enemy::setShootTimer(float timer) {
    _shootTimer = timer;
}

bool Enemy::canShoot() const {
    return _shootTimer <= 0.0f;
}

void Enemy::resetShootTimer() {
    _shootTimer = _shootCooldown;
}

void Enemy::moveTowards(const Vec2& target, float speed) {
    Vec2 dir = target - getPosition();

    if (dir.lengthSquared() <= 0.0001f) {
        stop();
        return;
    }

    dir.normalize();
    setVelocity(dir * speed);
}

void Enemy::moveInDirection(const Vec2& dir, float speed) {
    Vec2 move = dir;

    if (move.lengthSquared() <= 0.0001f) {
        stop();
        return;
    }

    move.normalize();
    setVelocity(move * speed);
}

void Enemy::stop() {
    setVelocity(Vec2::ZERO);
}

void Enemy::faceTowards(const Vec2& target) {
    Vec2 dir = target - getPosition();

    if (dir.lengthSquared() <= 0.0001f) {
        return;
    }

    float angle = std::atan2(dir.y, dir.x);
    setAngle(angle);
}

void Enemy::update(float dt) {
    if (_shootTimer > 0.0f) {
        _shootTimer -= dt;
    }

    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
        _node->setAngle(_body->getAngle());
    }
}

void Enemy::draw(const std::shared_ptr<graphics::SpriteBatch>& batch, Size screenSize) {
    if (_texture == nullptr) {
        return;
    }

    float w = screenSize.height * 0.2f / 2;
    float h = w / 2;

    Affine2 trans = Affine2();
    trans.scale(w / _texture->getSize().width);
    trans.rotate(getAngle());
    trans.translate((getPosition() * 50) + Vec2(5, -5));

    Vec2 origin = Vec2(w / 2, h / 2);
    batch->draw(_texture, Color4(0, 0, 0, 100), origin, trans);

    trans.translate(Vec2(-5, 5));
    batch->setColor(Color4::WHITE);
    batch->draw(_texture, origin, trans);
}