#include "Enemy.h"
#include <cmath>

using namespace cugl;

Enemy::Enemy()
:   physics2::PolygonObstacle(),
    _node(nullptr),
    _texture(nullptr),
    _moveSpeed(3.0f),
    _shootCooldown(3.0f),
    _shootTimer(0.0f) {
}

bool Enemy::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = Type::BASIC;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);

    // Define a simple rectangle for the enemy
    float w = 4; // 20 x 10 meter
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

void Enemy::spawn(const Vec2& pos, const Vec2& velocity, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _isDestroyed = false;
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
    CULog("amplitude: %f", amplitude);
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    CULog("force: %f, %f", forceVec.x, forceVec.y);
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

void Enemy::update(float dt) {
    if (_shootTimer > 0.0f) {
        _shootTimer -= dt;
    }

    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
        _node->setPriority(_node->getPositionY());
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
