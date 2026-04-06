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

void Projectile::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
    }
    if (_lifetime > 0) _lifetime--;
    if (_lifetime == 0) _isDestroyed = true;
}

void Projectile::draw(const std::shared_ptr<graphics::SpriteBatch>& batch, Size screenSize) {

    //float w = screenSize.height * 0.2f / 2;
    //float h = w / 2;
    //Rect r = Rect(0, 0, w, h);

    //Affine2 trans = Affine2();
    //trans.scale(w / _texture->getSize().width);
    //trans.rotate(getAngle());
    //trans.translate((getPosition() * PHYSICS_SCALE) + Vec2(5, -5));

    //Vec2 origin = Vec2(w / 2, h / 2);
    //batch->draw(_texture, Color4(0, 0, 0, 100), origin, trans);

    //trans.translate(Vec2(-5, 5));
    //batch->setColor(Color4::WHITE);
    //batch->draw(_texture, origin, trans);
}
