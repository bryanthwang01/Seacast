

#include "Field.h"

using namespace cugl;

Field::Field() : physics2::PolygonObstacle(), _node(nullptr) {}

bool Field::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    _texture = texture;
    if (texture == nullptr) {
        CULog("Field::init failed: texture is null");
        return false;
    }

    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    if (_node == nullptr) {
        CULog("Field::init failed: node alloc failed");
        return false;
    }
    _node->setAnchor(Vec2::ANCHOR_CENTER);

    // Define a simple rectangle for the field physics
    PolyFactory factory;
    float w = screenSize.width * 0.05f / (2 * PHYSICS_SCALE);
    float h = screenSize.height * 0.05f / (2 * PHYSICS_SCALE);
    Poly2 rectPoly = factory.makeRect(-w/2.0f, -h/2.0f, w/2.0f, h/2.0f);

    // Scale node to match physics units
    float w_pix = w * PHYSICS_SCALE;
    float texW = static_cast<float>(texture->getSize().width);
    if (texW <= 0.0f) {
        CULog("Field::init failed: texture width invalid (%f)", texW);
        return false;
    }
    float scale = (w_pix * 2.0f) / texW;
    _node->setScale(scale);

    bool ok = physics2::PolygonObstacle::init(rectPoly);
    if (!ok) {
        CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    switch (_type) {
    default:
        // Currently only WIND behavior exists; WAVE maps to WIND.
        _type = Type::WIND;
        setBodyType(b2_dynamicBody);
        setDensity(10.0f);
        setLinearDamping(0.0f);
        setFixedRotation(true);
        setRestitution(0);
        setFriction(0.0f);

        // Set unique bit value for field (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0004;
        setFilterData(filter);
        break;
    }

    _isDestroyed = false;
    return true;
}

std::shared_ptr<cugl::scene2::SpriteNode> Field::getNode() const {
    return _node;
}

Field::Type Field::getType() const {
    return _type;
}

void Field::spawn(const Vec2& pos, const Vec2& velocity, float magnitude, float lifetime, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    max_lifetime = _lifetime = lifetime;
    max_magnitude = _magnitude = magnitude;
    _isDestroyed = false;
}

void Field::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
    }
    if (_lifetime > 0) {
        // This should only be the case if max_lifetime != 0
        _lifetime--;
        _magnitude -= max_magnitude / max_lifetime;
    }
    if (_lifetime == 0) _isDestroyed = true;
}

void Field::draw(const std::shared_ptr<graphics::SpriteBatch>& batch, Size screenSize) {

}
