#include "Enemy.h"
#include <cmath>

using namespace cugl;

Enemy::Enemy()
:   physics2::PolygonObstacle(),
    PHYSICS_SCALE(1.0f),
    _node(nullptr),
    _texture(nullptr),
    _moveSpeed(3.0f),
    _shootCooldown(3.0f),
    _shootTimer(0.0f),
    _type(BASIC),
    _isDestroyed(false),
    _isCharging(false),
    _chargeDirection(Vec2::ZERO) {
}

bool Enemy::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);

    // BASIC keeps original size, ROWBOAT is smaller
    float w = 4.0f;
    if (_type == ROWBOAT) {
        w = 2.5f;
    }

    float h = w / 2.0f;
    cugl::Rect r = cugl::Rect(-w/2, -h/2, w, h);

    // Scale node to match physics units
    float scale = w * PHYSICS_SCALE / texture->getWidth();
    _node->setScale(scale);

    // Initialize physics parameters
    if (physics2::PolygonObstacle::init(r)) {
        setBodyType(b2_dynamicBody);
        setDensity(1.0f);
        setLinearDamping(0.0f);
        setAngularDamping(2.0f);
        setRestitution(0);
        setFriction(0.1f);

        // Set unique bit value for enemy (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0008;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SceneNode> Enemy::getNode() const {
    return _node;
}

Enemy::Type Enemy::getType() const {
    return _type;
}

void Enemy::spawn(const Vec2& pos, const Vec2& velocity, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _isDestroyed = false;
    _shootTimer = 0.0f;
    _isCharging = false;
    _chargeDirection = Vec2::ZERO;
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

void Enemy::setPhysicsVelocity(const Vec2& vel) {
    if (getBody() == nullptr) return;

    b2Vec2 currVel = getBody()->GetLinearVelocity();
    Vec2 targetVel = vel;
    if (targetVel.lengthSquared() > _moveSpeed * _moveSpeed) {
        targetVel.normalize();
        targetVel *= _moveSpeed;
    }
    b2Vec2 velocityChange = b2Vec2(targetVel.x, targetVel.y) - currVel;
    b2Vec2 impulse = getBody()->GetMass() * velocityChange;
    getBody()->ApplyLinearImpulse(impulse, getBody()->GetWorldCenter(), true);
}

void Enemy::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    if (direction.lengthSquared() <= 0.0001f) return;

    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void Enemy::moveTowards(const Vec2& target, float speed) {
    Vec2 dir = target - getPosition();

    if (dir.lengthSquared() <= 0.0001f) {
        stop();
        return;
    }

    dir.normalize();
    setPhysicsVelocity(dir * speed);
}

void Enemy::moveInDirection(const Vec2& dir, float speed) {
    Vec2 move = dir;

    if (move.lengthSquared() <= 0.0001f) {
        stop();
        return;
    }

    move.normalize();
    setPhysicsVelocity(move * speed);
}

void Enemy::stop() {
    setPhysicsVelocity(Vec2::ZERO);
}

void Enemy::faceTowards(const Vec2& target) {
    Vec2 dir = target - getPosition();

    if (dir.lengthSquared() <= 0.0001f) {
        return;
    }

    float angle = std::atan2(dir.y, dir.x);
    setAngle(angle);
}

void Enemy::updateNodeAndLogic(float dt) {
    if (_shootTimer > 0.0f) {
        _shootTimer -= dt;
        if (_shootTimer < 0.0f) {
            _shootTimer = 0.0f;
        }
    }

    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
        _node->setPriority(_node->getPositionY());
    }
}
