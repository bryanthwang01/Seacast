

#include "Field.h"

#include <algorithm>

using namespace cugl;

Field::Field() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::WIND), _isDestroyed(false),
                    _magnitude(0), max_magnitude(0), _lifetime(0), max_lifetime(0) {}

bool Field::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture,
                 int sheetRows, int sheetCols, int frameIndex, float angle) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    _texture = texture;
    if (texture == nullptr) {
        CULog("Field::init failed: texture is null");
        return false;
    }
    _within.clear();

    // Set up animation frames
    int rows = std::max(1, sheetRows);
    int cols = std::max(1, sheetCols);
    _node = scene2::SpriteNode::allocWithSheet(texture, rows, cols);
    if (_node == nullptr) {
        CULog("Field::init failed: node alloc failed");
        return false;
    }
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    int maxFrame = rows * cols - 1;
    if (frameIndex < 0) {
        frameIndex = 0;
    }
    if (frameIndex > maxFrame) {
        frameIndex = maxFrame;
    }
    _node->setFrame(frameIndex);

    // Define a simple rectangle for the field physics
    PolyFactory factory;
    
    // Set up physics body
    float w;
    float h;
    switch (_type) {
        case Type::WIND: {
            w = h = 3;
            break;
        }
        case Type::WAVE: {
            w = h = 2;
            break;
        }
        default:
            break;
    }

    Poly2 rectPoly = factory.makeRect(-w/2.0f, -h/2.0f, w, h);

    // Scale node to match physics units (one cell of the sprite sheet)
    float w_pix = w * PHYSICS_SCALE;
    float texW = static_cast<float>(texture->getSize().width);
    if (texW <= 0.0f) {
        CULog("Field::init failed: texture width invalid (%f)", texW);
        return false;
    }
    float cellW = texW / static_cast<float>(cols);
    float scale = (w_pix) / cellW;
    _node->setScale(scale);
    _node->setAngle(angle);

    bool ok = physics2::PolygonObstacle::init(rectPoly);
    if (!ok) {
        CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    // Set up physics parameters
    switch (_type) {
    case Type::WIND: {
        setBodyType(b2_kinematicBody);
        setSensor(true);
        setDensity(1.0f);
        setLinearDamping(0.0f);
        setAngle(angle);
        setFixedRotation(true);
        setRestitution(0);
        setFriction(0.0f);

        b2Filter filterWind;
        filterWind.categoryBits = 0x0004;
        filterWind.maskBits = 0xFFFF;
        filterWind.groupIndex = 0;
        setFilterData(filterWind);
        break;
    }

    case Type::WAVE: {
        setBodyType(b2_dynamicBody);
        setSensor(true);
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

    _isDestroyed = false;
    return true;
}

std::shared_ptr<cugl::scene2::SpriteNode> Field::getNode() const {
    return _node;
}


Field::Type Field::getType() const {
    return _type;
}

cugl::Vec2 Field::getForce() const {
    Vec2 vel = getLinearVelocity();
    if (vel == Vec2::ZERO) return Vec2::ZERO;
    Vec2 velDir = vel.normalize();
    return Vec2(_magnitude * velDir.x, _magnitude * velDir.y);
}

void Field::exertForces() {
    // Make sure that the within vector only involves non-destroyed entities
    if (isDestroyed()) {
        _within.clear();
        return;
    }

    Vec2 force = getForce();

    //for (auto it = _within.begin(); it != _within.end(); ) {
    //    // .lock() creates a temporary shared_ptr if the object still exists
    //    if (std::shared_ptr<cugl::physics2::Obstacle> obj = it->lock()) {
    //        obj->getBody()->ApplyForceToCenter(b2Vec2(force.x, force.y), true);
    //        ++it;
    //    }
    //    else {
    //        // The object was destroyed externally. Erase the expired weak_ptr.
    //        it = _within.erase(it);
    //    }
    //}

    for (cugl::physics2::Obstacle* obs : _within) {
        if (obs->getBody() != nullptr) {
            obs->getBody()->ApplyForceToCenter(b2Vec2(force.x, force.y), true);
        }
    }
}

void Field::addToWithin(cugl::physics2::Obstacle* obs) {
    // Prevent duplicates just in case Box2D fires multiple contacts for multi-fixture bodies
    if (std::find(_within.begin(), _within.end(), obs) == _within.end()) {
        _within.push_back(obs);
    }
}

void Field::removeFromWithin(cugl::physics2::Obstacle* obs) {
    //_within.erase(std::remove_if(_within.begin(), _within.end(),
    //    [obs](const std::weak_ptr<cugl::physics2::Obstacle>& weakObj) {
    //        if (auto shared = weakObj.lock()) {
    //            return shared.get() == obs; // Delete this object if it matches
    //        }
    //        return true; // Also prune dead pointers while we're here
    //    }), _within.end());
    _within.erase(std::remove(_within.begin(), _within.end(), obs), _within.end());
}

void Field::spawn(const Vec2& pos, const Vec2& velocity, float magnitude, float lifetime, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    max_lifetime = _lifetime = lifetime;
    max_magnitude = _magnitude = magnitude;
    _isDestroyed = false;
}

void Field::updateNodeAndLogic(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
    }
    if (_lifetime == 0 || max_lifetime == 0) _isDestroyed = true;
    else if (_lifetime > 0) {
        // This should only be the case if max_lifetime != 0
        //_lifetime--;
        //_magnitude -= max_magnitude / max_lifetime;

        _lifetime = std::max(0.0f, _lifetime - dt); // Lifetime goes to 0 - MIGHT HAVE FLOATING PT ERROR
        // Calculate relative magnitude (times 1.0 at start, 0.0 at end)
        float progress = std::max(0.0f, _lifetime / max_lifetime);
        _magnitude = max_magnitude * progress;

        // Fade visibility (Alpha)
        if (_node) {
            Color4 tint = _node->getColor();
            tint.a = static_cast<unsigned char>(255 * progress);
            _node->setColor(tint);
        }
    }
}
