#include "Projectile.h"

using namespace cugl;

Projectile::Projectile() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::CANNONBALL), _isDestroyed(false), _lifetime(0) {}

bool Projectile::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = Type::CANNONBALL;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);

    // Define a simple circle for the cannonball physics
    PolyFactory factory;
    float rad = 0.5; // 1 meter diameter cannonball
    Poly2 circlePoly = factory.makeCircle(0, 0, rad);

    // Scale node to match physics units
    float rad_pix = rad * PHYSICS_SCALE;
    float scale = rad_pix / texture->getSize().width * 2;
    _node->setScale(scale);

    // Initialize physics parameters
    if (physics2::PolygonObstacle::init(circlePoly)) {
        setBodyType(b2_dynamicBody);
        setDensity(1.0f);
        setLinearDamping(0.0f);
        setAngularDamping(2.0f);
        setRestitution(0);
        setFriction(0.1f);

        // Set unique bit value for projectile (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0002;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SpriteNode> Projectile::getNode() const {
    return _node;
}

Projectile::Type Projectile::getType() const {
    return _type;
}

void Projectile::spawn(const Vec2& pos, const Vec2& velocity, int lifetime, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _lifetime = lifetime;
    _isDestroyed = false;
}

void Projectile::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void Projectile::updateNodeAndLogic(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
    }
    if (_lifetime > 0) _lifetime--;
    if (_lifetime == 0) _isDestroyed = true;
}