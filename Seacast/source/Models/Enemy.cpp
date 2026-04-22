#include "Enemy.h"
#include <cmath>

using namespace cugl;

Enemy::Enemy()
:   physics2::PolygonObstacle(),
    PHYSICS_SCALE(1.0f),
    _node(nullptr),
    _texture(nullptr),
    _moveSpeed(EnemyData::MOVE_SPEED_BASIC),
    _shootCooldown(EnemyData::SHOOT_COOLDOWN_BASIC),
    _shootTimer(0.0f),
    _type(BASIC),
    _isDestroyed(false),
    _isCharging(false),
    _chargeDirection(Vec2::ZERO) {
}

bool Enemy::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    _texture = texture;


    // BASIC keeps original size, ROWBOAT is smaller
    float w = 0;
    
    switch (_type) {
        case BASIC:
            w = EnemyData::BASIC_WIDTH;
            _numFrames = EnemyData::FRAMES;
            _numAngles = EnemyData::ANGLES;
            break;
        case ROWBOAT:
            w = EnemyData::ROWBOAT_WIDTH;
            _numFrames = EnemyData::FRAMES;
            _numAngles = EnemyData::ANGLES;
            break;
        case SHARK:
//           w = 5.0f;
//          _numFrames = 1;
//          _numAngles = 6;
            break;
        case EAGLE:
//          w = 5.0f;
//          _numFrames = 1;
//          _numAngles = 6;
            break;
            
        default:
            break;
    }
    
    
    float h = w * EnemyData::HEIGHT_RATIO;
    
    // Define a simple circle for the ship shadow
    PolyFactory factory;
    Poly2 shadowPoly = factory.makeEllipse(0,0,2*w/3,h);
    
    _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
    _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
    _shadowNode->setScale(((3*w*PHYSICS_SCALE)/4)/shadow->getWidth(), (h*PHYSICS_SCALE/shadow->getHeight()));
    
    _enemyNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
    _enemyNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    _animationSpeed = EnemyData::ANIMATION_SPEED;
    _currDirection = 0; // TEMPORARY - how to initialize?
    _currFrame = 0;
    _enemyNode->setFrame(_currFrame);
    //TEMPORARY
    if (_type == ROWBOAT){
        _enemyNode->setColor(Color4::YELLOW);
    }
    
    float scale = w * PHYSICS_SCALE / texture->getWidth()/_numFrames;
    _enemyNode->setScale(scale);
    
    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, h*PHYSICS_SCALE+_enemyNode->getHeight()/_numAngles);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_enemyNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);

    // Initialize physics parameters
    if (physics2::PolygonObstacle::init(shadowPoly)) {
        setBodyType(b2_dynamicBody);
        setDensity(EnemyData::DENSITY);
        setLinearDamping(EnemyData::LINEAR_DAMPING);
        setAngularDamping(EnemyData::ANGULAR_DAMPING);
        setRestitution(EnemyData::RESTITUTION);
        setFriction(EnemyData::FRICTION);

        // Set unique bit value for enemy (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = EnemyData::CATEGORY_BITS;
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
//        _node->setAngle(getAngle());
        //_node->setPriority(_node->getPositionY());
        
        
        //Pick angle
        float range = 2*M_PI/_numAngles;
        float a = getAngle();
        while (a < 0) a += 2.0f * M_PI;
        while (a > 2*M_PI) a -= 2.0f * M_PI;
        float prevDirection = _currDirection;
        //bool west = _prevWest;
        
        //TODO: Adjust offsets
        if (_type == BASIC){
            if ((a < range/2 || a >= 2*M_PI - range/2) && _currDirection != 0){ //east
                _currDirection = 0;
                _shadowNode->setAngle(0);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 && a < range/2 + range && _currDirection != 1){ //north east
                _currDirection = 1;
                _shadowNode->setAngle(M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + range && a < range/2 + 2*range && _currDirection != 2){ // north west
                _currDirection = 2;
                _shadowNode->setAngle(5*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 2*range && a < range/2 + 3*range && _currDirection != 3){ // west
                _currDirection = 3;
                _shadowNode->setAngle(0);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 3*range && a < range/2 + 4*range && _currDirection != 4){ // south west
                _currDirection = 4;
                _shadowNode->setAngle(7*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 4*range && a < range/2 + 5*range && _currDirection != 5){ // south east
                _currDirection = 5;
                _shadowNode->setAngle(11*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }
        } else if(_type == ROWBOAT){
            if ((a < range/2 || a >= 2*M_PI - range/2) && _currDirection != 0){ //east
                _currDirection = 0;
                _shadowNode->setAngle(0);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 && a < range/2 + range && _currDirection != 1){ //north east
                _currDirection = 1;
                _shadowNode->setAngle(M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + range && a < range/2 + 2*range && _currDirection != 2){ // north west
                _currDirection = 2;
                _shadowNode->setAngle(5*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 2*range && a < range/2 + 3*range && _currDirection != 3){ // west
                _currDirection = 3;
                _shadowNode->setAngle(0);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 3*range && a < range/2 + 4*range && _currDirection != 4){ // south west
                _currDirection = 4;
                _shadowNode->setAngle(7*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 4*range && a < range/2 + 5*range && _currDirection != 5){ // south east
                _currDirection = 5;
                _shadowNode->setAngle(11*M_PI/6);
                _enemyNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }
        }
        
//        if (_prevWest != west){
//            _node->setScale(-_node->getScaleX(), _node->getScaleY());
//        }
        
//        _prevWest = west;
        
        _currFrame += _numFrames * (_currDirection - prevDirection); //Update row
        _currFrame += _animationSpeed;
        if (_currFrame > (_numFrames * (_currDirection+1)) - 1){
            _currFrame = _currDirection;
        }
        
        //CULog("frame: %f angle: %f", _currFrame, a);
        
        _enemyNode->setFrame(_currFrame);
        
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        
        _node->setPriority(_node->getPositionY());
        _shadowNode->setPriority(_node->getPositionY());
        _enemyNode->setPriority(_node->getPositionY());
    }
}
