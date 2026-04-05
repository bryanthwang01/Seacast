#include "Obstacle.h"

using namespace cugl;

Obstacle::Obstacle() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::ROCK), _isDestroyed(false), _lifetime(0) {}

bool Obstacle::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = Type::ROCK;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);

    // Define a simple rectangle for now
    float w = 2;
    float h = 2;
    Rect r = Rect(-w/2, -h/2, w, h);

    // Scale node to match physics units
    float scale = w *  PHYSICS_SCALE / texture->getWidth();
    _node->setScale(scale);

    bool ok = physics2::PolygonObstacle::init(r);
    if (!ok) {
        CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    // Initialize physics parameters
    switch (_type) {
    case Type::ROCK: {
        // Rocks should never move
        // As is, orkcs will not collide with dynamic bodies (wind)
        setBodyType(b2_staticBody);
        //setDensity(10.0f);
        //setLinearDamping(1.0f);
        setFixedRotation(true);
        //setRestitution(0);
        //setFriction(0.1f);

        // Set unique bit value for obstacle (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0010;
        setFilterData(filter);
        break;
    }
    case Type::ICEBERG: {
        setBodyType(b2_staticBody);
        setDensity(10.0f);
        setLinearDamping(0.0f);
        setFixedRotation(true);
        setRestitution(0);
        setFriction(0.1f);

        b2Filter filterIce;
        filterIce.categoryBits = 0x0004;
        filterIce.maskBits = 0xFFFF;
        filterIce.groupIndex = 0;
        setFilterData(filterIce);
        break;
    }
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SceneNode> Obstacle::getNode() const {
    return _node;
}

Obstacle::Type Obstacle::getType() const {
    return _type;
}

void Obstacle::spawn(const Vec2& pos, int lifetime, float angle) {
    setPosition(pos);
    setLinearVelocity(Vec2::ZERO);
    setAngle(angle);
    _lifetime = lifetime;
    _isDestroyed = false;
}

void Obstacle::applyForce(Vec2 direction, float amplitude) {
    // If this is a rock, apply no force
    if (_type == Type::ROCK) return;

    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void Obstacle::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
        _node->setPriority(_node->getPositionY());
    }
}

void Obstacle::draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize) {
    float w = screenSize.height * 0.25f/2;
    float h = w/2;
    Rect r = Rect(0,0,w,h);
    
    Affine2 trans = Affine2();
    trans.scale(w/_texture->getSize().width);
    trans.translate((getPosition() * 50) + Vec2(5,-5));

    Vec2 origin = Vec2(w/2,h/2);
    batch->draw(_texture,Color4(0, 0, 0,100), origin, trans);
    
    trans.translate(Vec2(-5,5));
    batch->setColor(Color4::WHITE);
    batch->draw(_texture, origin, trans);
}
