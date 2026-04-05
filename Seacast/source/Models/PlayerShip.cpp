#include "PlayerShip.h"

using namespace cugl;

PlayerShip::PlayerShip() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(1), 
                            _hitCooldown(0), _hitCooldownMax(1), _wasHit(false) {}

bool PlayerShip::init(Size screenSize, float physics_scale, std::shared_ptr<cugl::graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _hitCooldownMax = 30;
    _hitCooldown = 0;
    _wasHit = false;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    
    // Define a simple rectangle for the ship for now
    float w = 4;
    float h = w/2;
    Rect r = Rect(-w/2,-h/2,w,h);
    // TODO: make the ship into a "shadow" instead

    float scale = w * PHYSICS_SCALE / texture->getWidth();
    _node->setScale(scale);


    // Initialize physics body
    if (physics2::PolygonObstacle::init(r)) {
        // TODO: update ship physics to match new visual system
        setBodyType(b2_dynamicBody);
        setDensity(0.6f);
        setLinearDamping(1.0f);
        setAngularDamping(1.0f); // TODO: use setfixedrotation method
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

void PlayerShip::spawn(const Vec2& pos, const Vec2& velocity,  float angle) {
    if (_body == nullptr) return;
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
}

void PlayerShip::applyForwardForce(float force) {
    if (_body == nullptr) return;
    float currAngle = getAngle();
    b2Vec2 forceVec = b2Vec2(force * cos(currAngle), force * sin(currAngle));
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

bool PlayerShip::hit() {
    //if (_wasHit && _hitCooldown <= 0){
    //    CULog("PLAYER HIT!");
    //    _wasHit = true;
    //    _hitCooldown = _hitCooldownMax;
    //}else if(!wasHit){
    //    _wasHit = false;
    //}
    if (!_wasHit && !onHitCooldown()) {
        // If ship can be hit, it becomes hit
        _wasHit = true;
        _hitCooldown = _hitCooldownMax;
        return true;
    }
    else return false;
}

void PlayerShip::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
        _node->setPriority(_node->getPositionY());

        // TODO: update the node to match the ship's velocity

        // Hit flag immediately set to false (is only ever true for a portion of the update loop)
        _wasHit = false;
        if (onHitCooldown()) _hitCooldown--;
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
