#include "Enemy.h"
#include <algorithm>
#include <cmath>
 
using namespace cugl;
 
Enemy::Enemy()
:   physics2::PolygonObstacle(),
    PHYSICS_SCALE(1.0f),
    _node(nullptr),
    _texture(nullptr),
    _animationSpeed(0.0f),
    _currFrame(0.0f),
    _numFrames(1.0f),
    _numAngles(1.0f),
    _currDirection(0),
    _prevWest(false),
    _moveSpeed(EnemyData::MOVE_SPEED_BASIC),
    _shootCooldown(EnemyData::SHOOT_COOLDOWN_BASIC),
    _shootTimer(0.0f),
    _type(BASIC),
    _isDestroyed(false),
    _lifeState(LifeState::ALIVE),
    _deathTimer(0.0f),
    _deathDuration(0.15f),
    _isCharging(false),
    _chargeDirection(Vec2::ZERO),
    _pathWaypoints(),
    _pathIndex(0),
    _pathReplanTimer(0.0f),
    _lastPathGoal(Vec2::ZERO),
    _hasPath(false) {
}
 
bool Enemy::init(Type type, Size screenSize, float physics_scale,
                 std::shared_ptr<graphics::Texture> texture,
                 std::shared_ptr<graphics::Texture> shadow, std::shared_ptr<cugl::graphics::Texture> death) {
    PHYSICS_SCALE = physics_scale;
    _type         = type;
    _texture      = texture;
    _death = death;
    
    _angleSwitchCooldown = 1.5f;
    _currSwitchCooldown = 0.0f;
 
    float w = 0;
    switch (_type) {
        case BASIC:
            w = EnemyData::BASIC_WIDTH;
            _numFrames = EnemyData::BASIC_FRAMES;
            _numAngles = EnemyData::ANGLES;
            _animationSpeed = EnemyData::BASIC_ANIMATION_SPEED;
            break;
        case ROWBOAT:
            w = EnemyData::ROWBOAT_WIDTH;
            _numFrames = EnemyData::ROWBOAT_FRAMES;
            _numAngles = EnemyData::ANGLES;
            _animationSpeed = EnemyData::BOMB_ANIMATION_SPEED;
            break;
        case EAGLE:
            w = EnemyData::EAGLE_WIDTH;
            _numFrames = EnemyData::EAGLE_COLS;
            _numAngles = EnemyData::EAGLE_ROWS;
            _animationSpeed = EnemyData::EAGLE_ANIMATION_SPEED;
            break;
        case SHARK:
            w = EnemyData::SHARK_WIDTH;
            _numFrames = EnemyData::SHARK_COLS;
            _numAngles = EnemyData::SHARK_ROWS;
            _animationSpeed = EnemyData::SHARK_ANIMATION_SPEED;
            break;
        default:
            break;
    }
 
    float h = w * EnemyData::HEIGHT_RATIO;
 
    PolyFactory factory;
    Poly2 shadowPoly = factory.makeEllipse(0, 0, 2 * w / 3, h);
 
    _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
    _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
    _shadowNode->setScale(((3 * w * PHYSICS_SCALE) / 4) / shadow->getWidth(),
                          (h * PHYSICS_SCALE) / shadow->getHeight());
 
    _enemyNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
    _currDirection  = 0;
    _currFrame      = 0;
    _enemyNode->setFrame(_currFrame);
    float scale = w * PHYSICS_SCALE / (texture->getWidth() / _numFrames);
    _enemyNode->setScale(scale);
 
    if (_type == EAGLE) {
        // Eagle is a single square image. Center it on the physics body.
        _enemyNode->setAnchor(Vec2::ANCHOR_CENTER);
 
        float nodeSize = w * PHYSICS_SCALE;
        _node = scene2::SceneNode::allocWithBounds(nodeSize, nodeSize);
        _node->setAnchor(Vec2::ANCHOR_CENTER);
        _node->addChild(_shadowNode);
        _node->addChild(_enemyNode);
 
        // Both shadow and sprite sit at the centre of the node
        float cx = nodeSize / 2.0f;
        float cy = nodeSize / 2.0f;
        _shadowNode->setPosition(cx, cy);
        _enemyNode->setPosition(cx, cy);
    } else {
        _enemyNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
 
        float nodeHeight = h * PHYSICS_SCALE + _enemyNode->getHeight() / _numAngles;
        _node = scene2::SceneNode::allocWithBounds(w * PHYSICS_SCALE, nodeHeight);
        _node->setAnchor(Vec2::ANCHOR_CENTER);
        _node->addChild(_shadowNode);
        _node->addChild(_enemyNode);
        _shadowNode->setPosition(_node->getWidth() / 2, _node->getHeight() / 2);
        
    }
    switch (_type) {
        case ROWBOAT:
            kPos[0] = Vec2(2*_node->getWidth()/3, _node->getHeight()/3); //E
            kPos[1] = Vec2(1.75*_node->getWidth()/3, _node->getHeight()/4); //NE
            kPos[2] = Vec2(1.25*_node->getWidth()/3, _node->getHeight()/4); //NW
            kPos[3] = Vec2(_node->getWidth()/3, _node->getHeight()/3); //W
            kPos[4] = Vec2(_node->getWidth()/3, _node->getHeight()/3); //SW
            kPos[5] = Vec2(2*_node->getWidth()/3, _node->getHeight()/3); // SE
            break;
            
        default:
            kPos[0] = Vec2(_node->getWidth()/2, _node->getHeight()/2); //E
            kPos[1] = Vec2(_node->getWidth()/2, _node->getHeight()/2); //NE
            kPos[2] = Vec2(_node->getWidth()/2, _node->getHeight()/2); //NW
            kPos[3] = Vec2(_node->getWidth()/2, _node->getHeight()/2); //W
            kPos[4] = Vec2(_node->getWidth()/2, _node->getHeight()/2); //SW
            kPos[5] = Vec2(_node->getWidth()/2, _node->getHeight()/2);  //SE
            break;
    }
    
    _enemyNode->setPosition(kPos[_currDirection]);

    if (_type == SHARK) {
        _enemyNode->setColor(Color4(120, 200, 255, 255));
    }
 
    if (physics2::PolygonObstacle::init(shadowPoly)) {
        setBodyType(b2_dynamicBody);
        setDensity(EnemyData::DENSITY);
        setLinearDamping(EnemyData::LINEAR_DAMPING);
        setAngularDamping(EnemyData::ANGULAR_DAMPING);
        setRestitution(EnemyData::RESTITUTION);
        setFriction(EnemyData::FRICTION);
 
        b2Filter filter;
        filter.categoryBits = EnemyData::CATEGORY_BITS;
        setFilterData(filter);
    }
    
 
    return _node != nullptr;
}
 
std::shared_ptr<scene2::SceneNode> Enemy::getNode() const { return _node; }
Enemy::Type Enemy::getType() const { return _type; }
 
void Enemy::spawn(const Vec2& pos, const Vec2& velocity, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _isDestroyed     = false;
    _lifeState       = LifeState::ALIVE;
    _deathTimer      = 0.0f;
    _shootTimer      = 0.0f;
    _isCharging      = false;
    _chargeDirection = Vec2::ZERO;
    clearPathWaypoints();
    _pathReplanTimer = 0.0f;
    _lastPathGoal    = Vec2::ZERO;
}
 
void Enemy::setDestroyed(bool v) {
    if (v) {
        beginDying();
    } else {
        _isDestroyed = false;
        _lifeState = LifeState::ALIVE;
        _deathTimer = 0.0f;
        if (_enemyNode) {
            _enemyNode->setColor(Color4::WHITE);
        }
        if (_shadowNode) {
            _shadowNode->setColor(Color4::WHITE);
        }
    }
}
 
bool Enemy::beginDying() {
    if (_lifeState != LifeState::ALIVE) {
        return false;
    }
    _isDestroyed = true;
    _body->SetAwake(false);
    _lifeState = LifeState::DYING;
    _deathTimer = _deathDuration;
    _enemyNode->setVisible(false);
    _deathNode = scene2::SpriteNode::allocWithSheet(_death, DeathData::EXPLOSION_ROWS, DeathData::EXPLOSION_COLS);
    float scale =  _enemyNode->getWidth() / (_death->getWidth() / DeathData::EXPLOSION_ROWS);
    _deathNode->setScale(scale);
    _deathNode->setAnchor(_enemyNode->getAnchor());
    _deathNode->setPosition(_enemyNode->getPosition());
    _deathFrame      = 0;
    _deathNode->setFrame(_deathFrame);
    _node->addChild(_deathNode);
    
    stop();
 
    b2Filter filter = getFilterData();
    filter.maskBits = 0;
    setFilterData(filter);
    return true;
}
 
float Enemy::getMoveSpeed() const        { return _moveSpeed; }
void  Enemy::setMoveSpeed(float speed)   { _moveSpeed = speed; }
 
float Enemy::getShootCooldown() const         { return _shootCooldown; }
void  Enemy::setShootCooldown(float cooldown) { _shootCooldown = cooldown; }
 
float Enemy::getShootTimer() const      { return _shootTimer; }
void  Enemy::setShootTimer(float timer) { _shootTimer = timer; }
 
bool Enemy::canShoot() const  { return _shootTimer <= 0.0f; }
void Enemy::resetShootTimer() { _shootTimer = _shootCooldown; }
 
void Enemy::setPhysicsVelocity(const Vec2& vel) {
    if (getBody() == nullptr) return;
    Vec2 targetVel = vel;
    if (targetVel.lengthSquared() > _moveSpeed * _moveSpeed) {
        targetVel.normalize();
        targetVel *= _moveSpeed;
    }
    if (_isCharging) {
        getBody()->SetLinearVelocity(b2Vec2(targetVel.x, targetVel.y));
    } else {
        b2Vec2 curr   = getBody()->GetLinearVelocity();
        b2Vec2 delta  = b2Vec2(targetVel.x, targetVel.y) - curr;
        
        // Instead of using an instantaneous ApplyLinearImpulse (which strictly overrides
        // any external forces like wind), we apply a proportional steering force.
        // A factor of 20.0f means it corrects the velocity quickly but still allows
        // environmental forces to push the enemy.
        float steeringFactor = 20.0f; 
        b2Vec2 force = steeringFactor * getBody()->GetMass() * delta;
        getBody()->ApplyForceToCenter(force, true);
    }
}
 
void Enemy::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    if (direction.lengthSquared() <= 0.0001f) return;
    direction.normalize().scale(amplitude);
    getBody()->ApplyForceToCenter(b2Vec2(direction.x, direction.y), true);
}
 
void Enemy::moveTowards(const Vec2& target, float speed) {
    Vec2 dir = target - getPosition();
    if (dir.lengthSquared() <= 0.0001f) { stop(); return; }
    dir.normalize();
    setPhysicsVelocity(dir * speed);
}
 
void Enemy::moveInDirection(const Vec2& dir, float speed) {
    Vec2 d = dir;
    if (d.lengthSquared() <= 0.0001f) { stop(); return; }
    d.normalize();
    setPhysicsVelocity(d * speed);
}
 
void Enemy::stop() {
    if (getBody() == nullptr) return;
    getBody()->SetLinearVelocity(b2Vec2(0, 0));
}
 
void Enemy::faceTowards(const Vec2& target) {
    Vec2 dir = target - getPosition();
    if (dir.lengthSquared() <= 0.0001f) return;
    setAngle(std::atan2(dir.y, dir.x));
}
 
void Enemy::updateNodeAndLogic(float dt) {
    if (_body == nullptr || _node == nullptr) return;
    
    if (_shootTimer > 0.0f) {
        _shootTimer -= dt;
        if (_shootTimer < 0.0f) _shootTimer = 0.0f;
    }
 
    if (_currSwitchCooldown > 0.0f){
        _currSwitchCooldown -= dt;
        _currSwitchCooldown = _currSwitchCooldown <= 0 ? 0 : _currSwitchCooldown;
    }
 
    //Death
    if (_lifeState == LifeState::DYING) {
//        _deathTimer -= dt;
//        if (_deathTimer < 0.0f) {
//            _deathTimer = 0.0f;
//        }
// 
//        float t = (_deathDuration > 0.0f) ? (_deathTimer / _deathDuration) : 0.0f;
//        t = std::max(0.0f, std::min(1.0f, t));
//        Color4f dyingColor(1.0f, 1.0f, 1.0f, t);
//        _shadowNode->setColor(dyingColor);
//        _enemyNode->setColor(dyingColor);
        
        _deathFrame = std::min(_deathFrame + DeathData::EXPLOSION_ANIMATION_SPEED, float(DeathData::EXPLOSION_FRAMES-1));
        _deathNode->setFrame(_deathFrame);
 
        if (_deathFrame == DeathData::EXPLOSION_FRAMES-1) {
            _lifeState = LifeState::DEAD;
        }
    }
 
    float range = 2.0f * M_PI / _numAngles;
    float a     = getAngle();
    while (a < 0)           a += 2.0f * M_PI;
    while (a > 2.0f * M_PI) a -= 2.0f * M_PI;
 
    float prevDirection = _currDirection;
 
    // Eagle has only 1 angle so skip direction logic
    if (_lifeState == LifeState::ALIVE &&
        (_type == BASIC || _type == ROWBOAT || _type == SHARK) && _currSwitchCooldown == 0.0f) {
        const float hys = range * 0.15f;
 
        auto angDist = [&](float angle, int dir) -> float {
            float diff = angle - dir * range;
            while (diff >  (float)M_PI) diff -= 2.0f * (float)M_PI;
            while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
            return std::fabs(diff);
        };
 
        int   best     = _currDirection;
        float bestDist = angDist(a, _currDirection);
        for (int d = 0; d < (int)_numAngles; d++) {
            float dist = angDist(a, d);
            if (dist < bestDist) { bestDist = dist; best = d; }
        }
 
        if (best != _currDirection &&
            angDist(a, _currDirection) - angDist(a, best) > hys) {
 
            _currDirection = best;
 
            static const float kShadowAngles[6] = {
                0.0f,
                (float)(M_PI / 6),
                (float)(5 * M_PI / 6),
                0.0f,
                (float)(7 * M_PI / 6),
                (float)(11 * M_PI / 6)
            };
            
            _shadowNode->setAngle(kShadowAngles[_currDirection]);
            
            _enemyNode->setPosition(kPos[_currDirection]);
            _currSwitchCooldown = _angleSwitchCooldown;
        }
    }
 
    if (_lifeState == LifeState::ALIVE) {
        
        switch (_type) {
            case BASIC:
            case ROWBOAT:
                _currFrame += _numFrames * (_currDirection - prevDirection);
                _currFrame += _animationSpeed;
                if (_currFrame > (_numFrames * (_currDirection + 1)) - 1){
                    _currFrame = _currDirection * _numFrames;
                }
                break;
            case EAGLE:
                // Visually rotate the eagle's node to match its physics angle.
                // Subtract M_PI_2 assuming the sprite is drawn facing UP. If drawn facing RIGHT, remove the - M_PI_2.
                _enemyNode->setAngle(getAngle() - (float)M_PI_2);
                _currFrame += _animationSpeed;
                if (_currFrame > EnemyData::EAGLE_FRAMES-1){
                    _currFrame = 0;
                }
                break;
            case SHARK:
                _currFrame += _animationSpeed;
                if (_currFrame > EnemyData::SHARK_FRAMES-1)
                    _currFrame = 0;
                break;
                
            default:
                break;
        }
    
            _enemyNode->setFrame(_currFrame);
    }
 
    _node->setPosition(getPosition() * PHYSICS_SCALE);
    _node->setPriority(_node->getPositionY());
    _shadowNode->setPriority(_node->getPositionY());
    _enemyNode->setPriority(_node->getPositionY());
}
