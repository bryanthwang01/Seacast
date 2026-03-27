#include "PlayerShip.h"

using namespace cugl;

//PlayerShip::PlayerShip() : _node(nullptr), _body(nullptr) {}
PlayerShip::PlayerShip() : physics2::PolygonObstacle(), _node(nullptr) {}

bool PlayerShip::init(Size screenSize, float physics_scale, std::shared_ptr<cugl::graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _hitCooldownMax = 30;
    _hitCooldown = 0;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    
    // Define a simple rectangle for the ship for now
    float w = screenSize.height * 0.15f / (2*PHYSICS_SCALE);
    float h = w/2;
    Rect r = Rect(0,0,w,h);

    float scale = w * 2 * PHYSICS_SCALE / texture->getWidth();
    _node->setScale(scale);


    // Initialize physics body
    //_body = cugl::physics2::PolygonObstacle::alloc(r);
    //if (_body != nullptr) {
    //    _body->setAngle(M_PI_2);
    //    _body->setBodyType(b2_dynamicBody);
    //    _body->setDensity(10.0f);
    //    _body->setPosition(pos);
    //    _body->setLinearDamping(1.0f);
    //    _body->setAngularDamping(2.0f);
    //    _body->setRestitution(0);
    //    _body->setFriction(0.1f);
    //}
    if (physics2::PolygonObstacle::init(r)) {
        setBodyType(b2_dynamicBody);
        setDensity(10.0f);
        setLinearDamping(1.0f);
        setAngularDamping(2.0f);
        setRestitution(0);
        setFriction(0.1f);

        // Set unique bit value for player ship (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0001;
        filter.maskBits = 0xFFFF;
        filter.groupIndex = 0;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SpriteNode> PlayerShip::getNode() const {
    return _node;
}

//std::shared_ptr<physics2::PolygonObstacle> PlayerShip::getBody() const {
//    return _body;
//}

void PlayerShip::spawn(const Vec2& pos, const Vec2& velocity,  float angle) {
    if (_body == nullptr) return;
    //_body->setPosition(pos);
    //_body->setLinearVelocity(velocity);
    //_body->setAngle(angle);
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
}

void PlayerShip::applyForwardForce(float force) {
    if (_body == nullptr) return;
    float currAngle = getAngle();
    b2Vec2 forceVec = b2Vec2(force * cos(currAngle), force * sin(currAngle));
    //_body->getBody()->ApplyForceToCenter(forceVec, true);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void PlayerShip::applyRotationalForce(Vec2 direction, float force) {
    if (_body == nullptr || direction.isZero() || force == 0) return;

    float Kp = force;    // proportional gain (position)
    float Kd = 0.5f;    // derivative gain (velocity)
    float maxTorque = 5.0f; // clamp to avoid jitter/explosions
    float currAngle = getAngle();           // radians
    float targetAngle = atan2(direction.y, direction.x);
    float angleDiff = targetAngle - currAngle;

    // Normalize the angle to be between -pi and pi
    while (angleDiff < -M_PI) angleDiff += 2.0f * M_PI;
    while (angleDiff > M_PI) angleDiff -= 2.0f * M_PI;

    //float angVel  = _body->getBody()->GetAngularVelocity(); // rad/s
    float angVel = getBody()->GetAngularVelocity(); // rad/s

    // PD torque: oppose angular velocity and push toward target angle
    float torque = Kp * angleDiff + Kd * angVel;

    // Clamp
    if (torque >  maxTorque) torque =  maxTorque;
    if (torque < -maxTorque) torque = -maxTorque;

    //_body->getBody()->ApplyTorque(torque, true);
    getBody()->ApplyTorque(torque, true);
}

void PlayerShip::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

//Vec2 PlayerShip::getPosition() const {
//    if (_body != nullptr) {
//        return _body->getPosition();
//    }
//    return Vec2::ZERO;
//}

//float PlayerShip::getAngle() const {
//    if (_body != nullptr) {
//        return _body->getAngle();
//    }
//    return 0.0f;
//}

void PlayerShip::setHit(bool wasHit) {
    if (wasHit && _hitCooldown <= 0){
        CULog("PLAYER HIT!");
        _wasHit = true;
        _hitCooldown = _hitCooldownMax;
    }else if(!wasHit){
        _wasHit = false;
    }
}

void PlayerShip::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        //_node->setPosition(_body->getPosition());
        //_node->setAngle(_body->getAngle());
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());

        // Only let wasHit be true for one tick
        if (_wasHit){
            CULog("was hit");
            //_wasHit = false;
        }else{
            _hitCooldown--;
        }
//        if (_hitCooldown != _hitCooldownMax) _wasHit = false;
//        if (_hitCooldown > 0) _hitCooldown--;
    }
}

void PlayerShip::draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize){
    
    float w = screenSize.height * 0.2f/2;
    float h = w/2;
    Rect r = Rect(0,0,w,h);
    
    Affine2 trans = Affine2();
    trans.scale(w/_texture->getSize().width);
    trans.rotate(getAngle());
    trans.translate((getPosition() * 50) + Vec2(5,-5));

    Vec2 origin = Vec2(w/2,h/2);
    batch->draw(_texture,Color4(0, 0, 0,100), origin, trans);
    
    trans.translate(Vec2(-5,5));
    batch->setColor(Color4::WHITE);
    batch->draw(_texture, origin, trans);
}
