#include "PlayerShip.h"

using namespace cugl;

PlayerShip::PlayerShip() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(1), 
                            _hitCooldown(0), _hitCooldownMax(1), _wasHit(false), _hasPendingHitSource(false), _pendingHitSource(0, 0) {}

bool PlayerShip::init(Size screenSize, float physics_scale, std::shared_ptr<cugl::graphics::Texture> texture, std::shared_ptr<cugl::graphics::Texture> shadow, std::shared_ptr<graphics::Texture> death) {
    PHYSICS_SCALE = physics_scale;
    _hitCooldownMax = PlayerShipData::HIT_COOLDOWN_MAX;
    _hitCooldown = 0;
    _wasHit = false;
    _texture = texture;
    
    _death = death;
    _lifeState = ALIVE;
    
    // TODO: make the ship into a "shadow" instead
    // Define a simple circle for the ship shadow
    float w = PlayerShipData::SHIP_WIDTH;
    float h = PlayerShipData::SHIP_HEIGHT;
    w *= ScaleData::SHIPS_SCALE;
    h *= ScaleData::SHIPS_SCALE;
    PolyFactory factory;
    Poly2 shadowPoly = factory.makeEllipse(0,0,3*w/4,h);
    
    _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
    _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
    _shadowNode->setScale(((3*w*PHYSICS_SCALE)/4)/shadow->getWidth(), (h*PHYSICS_SCALE/shadow->getHeight()));
    //Change whenever sprite changes!
    _numFrames = 7;
    _numAngles = 5;
    
    _shipNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
    _shipNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    _animationSpeed = PlayerShipData::ANIMATION_SPEED;
    _currFrame = 0;
    _shipNode->setFrame(_currFrame);
    _prevWest = true;
    
    
    float scale = w * PHYSICS_SCALE / (texture->getWidth()/_numFrames);
    _shipNode->setScale(scale);

    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, h*PHYSICS_SCALE+_shipNode->getHeight()/_numAngles);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_shipNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
    
    // Initialize physics body
    if (physics2::PolygonObstacle::init(shadowPoly)) {
        // TODO: update ship physics to match new visual system
        setBodyType(b2_dynamicBody);
        //setDensity(w/15.0f);
        setDensity(PlayerShipData::DENSITY);
        setLinearDamping(PlayerShipData::LINEAR_DAMPING);
        setAngularDamping(PlayerShipData::ANGULAR_DAMPING); // TODO: use setfixedrotation method
        setRestitution(PlayerShipData::RESTITUTION);
        setFriction(PlayerShipData::FRICTION);

        // Set unique bit value for player ship (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = PlayerShipData::CATEGORY_BITS;
        filter.maskBits = PlayerShipData::MASK_BITS;
        filter.groupIndex = PlayerShipData::GROUP_INDEX;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SceneNode> PlayerShip::getNode() const {
    return _node;
}

void PlayerShip::spawn(const Vec2& pos, const Vec2& velocity,  float angle) {
    if (_body == nullptr) return;
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
}

void PlayerShip::applyForwardForce(float force) {
    if (_body == nullptr) return;
    float currAngle = getAngle();
    force *= ScaleData::SHIPS_SCALE;
    b2Vec2 forceVec = b2Vec2(4*force/5 * cos(currAngle), 4*force/5 * sin(currAngle));
    getBody()->ApplyForceToCenter(forceVec, true);
}

void PlayerShip::applyRotationalForce(Vec2 direction, float force) {
    if (_body == nullptr || direction.isZero() || force == 0) return;

    float Kp = force/3;    // proportional gain (position)
    float Kd = 0.5f;    // derivative gain (velocity)
    float maxTorque = 5.0f; // clamp to avoid jitter/explosions
    float currAngle = getAngle();           // radians
    float targetAngle = atan2(direction.y, direction.x);
    float angleDiff = targetAngle - currAngle;

    // Normalize the angle to be between -pi and pi
    while (angleDiff < -M_PI) angleDiff += 2.0f * M_PI;
    while (angleDiff > M_PI) angleDiff -= 2.0f * M_PI;

    float angVel = getBody()->GetAngularVelocity(); // rad/s

    // PD torque: oppose angular velocity and push toward target angle
    float torque = Kp * angleDiff + Kd * angVel;

    // Clamp
    if (torque >  maxTorque) torque =  maxTorque;
    if (torque < -maxTorque) torque = -maxTorque;

    getBody()->ApplyTorque(torque, true);
}

void PlayerShip::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void PlayerShip::setPendingHitSource(const Vec2 &worldPoint) {
    _pendingHitSource = worldPoint;
    _hasPendingHitSource = true;
}

bool PlayerShip::consumePendingHitSource(Vec2 &outWorldPoint) {
    if (!_hasPendingHitSource) {
        return false;
    }
    outWorldPoint = _pendingHitSource;
    _hasPendingHitSource = false;
    return true;
}

bool PlayerShip::hit() {
    //CULog("cooldown value: %x", _hitCooldown);
    if (!_wasHit && !onHitCooldown()) {
        _wasHit = true;
        //CULog("washit set to true");
        _hitCooldown = _hitCooldownMax;
        return true;
    }
    //_hasPendingHitSource = false;
    return false;
}

void PlayerShip::updateNodeAndLogic(float dt) {
    
    if (_body != nullptr && _node != nullptr) {
        if (_lifeState == ALIVE){
            //Show hit
            if (onHitCooldown()){
                _shipNode->setColor(Color4::RED);
            }else{
                _shipNode->setColor(Color4::WHITE);
            }
            
            
            //Pick angle
            float range = 2*M_PI/8;
            float a = getAngle();
            while (a < 0) a += 2.0f * M_PI;
            while (a > 2*M_PI) a -= 2.0f * M_PI;
            
            float prevDirection = _currDirection;
            bool west = _prevWest;
            
            if ((a < range/2 || a >= 2*M_PI - range/2) && _currDirection != 0){ //east
                _currDirection = 0;
                west = false;
                _shadowNode->setAngle(0);
                _shipNode->setPosition(_node->getWidth()/2,_node->getHeight()/2);
            }else if (a >= range/2 && a < range/2 + range && _currDirection != 1){ //north east
                _currDirection = 1;
                west = false;
                _shadowNode->setAngle(M_PI/6);
                _shipNode->setPosition(_node->getWidth()/2, _node->getHeight()/2+1);
            }else if (a >= range/2 + range && a < range/2 + 2*range && _currDirection != 2){ // north
                _currDirection = 2;
                _shadowNode->setAngle(M_PI_2);
                _shipNode->setPosition(_node->getWidth()/2 - 12, _node->getHeight()/2 -_node->getHeight()/8);
            }else if (a >= range/2 + 2*range && a < range/2 + 3*range && _currDirection != 1){ // north west
                _currDirection = 1;
                west = true;
                _shadowNode->setAngle(5*M_PI/6);
                _shipNode->setPosition(_node->getWidth()/2, _node->getHeight()/2+1);
            }else if (a >= range/2 + 3*range && a < range/2 + 4*range && _currDirection != 0){ // west
                _currDirection = 0;
                west = true;
                _shadowNode->setAngle(M_PI);
                _shipNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            }else if (a >= range/2 + 4*range && a < range/2 + 5*range && _currDirection != 5){ // south west
                _currDirection = 3;
                west = true;
                _shadowNode->setAngle(7*M_PI/6 - 0.05);
                _shipNode->setPosition(_node->getWidth()/2 - 10, _node->getHeight()/2);
            }else if (a >= range/2 + 5*range && a < range/2 + 6*range){ // south
                _currDirection = 4;
                _shadowNode->setAngle(3*M_PI_2);
                _shipNode->setPosition(_node->getWidth()/2 - 12,_node->getHeight()/2 -_node->getHeight()/8);
            }else if (a >= range/2 + 6*range && a < range/2 + 7*range && _currDirection != 3){ // south east
                _currDirection = 3;
                west = false;
                _shadowNode->setAngle(11*M_PI/6 + 0.05);
                _shipNode->setPosition(_node->getWidth()/2 + 10, _node->getHeight()/2);
            }
            
            
            if (_prevWest != west){
                _shipNode->setScale(-_shipNode->getScaleX(), _shipNode->getScaleY());
                _prevWest = west;
            }
            if ((_currDirection == 2 || _currDirection == 4) && _shipNode->getScaleX() < 0){
                _shipNode->setScale(-_shipNode->getScaleX(), _shipNode->getScaleY());
                _prevWest = !_prevWest;
            }
            // _shadowNode->setAngle(getAngle());
            
            
            
            //Closed sails frame 0
            b2Vec2 vel = _body->GetLinearVelocity();
            if (hypot(vel.x, vel.y) < 1){
                _currFrame = _currFrame = _currDirection * _numFrames;;
            }else{
                _currFrame += _numFrames * (_currDirection - prevDirection); //Update row
                _currFrame += _animationSpeed;
                if (_currFrame > (_numFrames * (_currDirection+1)) - 1){
                    _currFrame = _currDirection * _numFrames + 1;
                }
            }
            
            //        CULog("frame: %f angle: %f", _currFrame, a*180/M_PI);
            
            _shipNode->setFrame(_currFrame);
            
            _node->setPosition(getPosition() * PHYSICS_SCALE);
            
            _node->setPriority(_node->getPositionY());
            _shadowNode->setPriority(_node->getPositionY());
            _shipNode->setPriority(_node->getPositionY());
            
            //CULog("y: %f, ny: %f", getPosition().y * PHYSICS_SCALE, _node->getPositionY());
            
            // TODO: update the node to match the ship's velocity
            
            // Hit flag immediately set to false (is only ever true for a portion of the update loop)
            //_wasHit = false;
            if (onHitCooldown()) _hitCooldown--;
        }else if (_lifeState == DYING){
            _deathFrame = std::min(_deathFrame + 0.2f, 15.0f);
            _deathNode->setFrame(_deathFrame);
            
            if (_deathFrame == 15.0f) {
                _lifeState = LifeState::DEAD;
            }
        }
    }
    
}


bool PlayerShip::beginDying() {
    if (_lifeState != LifeState::ALIVE) {
        return false;
    }
    _body->SetAwake(false);
    _lifeState = LifeState::DYING;
    _shadowNode->setVisible(false);
    _shipNode->setVisible(false);
    _deathNode = scene2::SpriteNode::allocWithSheet(_death, 4, 4);
    float scale =  _shipNode->getWidth() / (_death->getWidth() / 2);
    _deathNode->setScale(scale);
    _deathNode->setAnchor(_shipNode->getAnchor());
    _deathNode->setPosition(_shipNode->getPosition());
    _deathFrame      = 0;
    _deathNode->setFrame(_deathFrame);
    _node->addChild(_deathNode);
    
    
    if (getBody() == nullptr) return false;
       getBody()->SetLinearVelocity(b2Vec2(0, 0));

    b2Filter filter = getFilterData();
    filter.maskBits = 0;
    setFilterData(filter);
    
   
        
    return true;
}
