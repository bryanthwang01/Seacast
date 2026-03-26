#include "Obstacle.h"

using namespace cugl;

Obstacle::Obstacle() : physics2::PolygonObstacle(), _node(nullptr) {}

bool Obstacle::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture) {
    PHYSICS_SCALE = physics_scale;
    _type = Type::ROCK;
    _texture = texture;
    _node = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _node->setAnchor(Vec2::ANCHOR_CENTER);

    // Define a simple rectangle for now
    float w = screenSize.height * 0.25f / (2 * PHYSICS_SCALE);
    float h = w / 2;
    Rect r = Rect(0, 0, w, h);

    // Scale node to match physics units
    float scale = w * 2 * PHYSICS_SCALE / texture->getWidth();
    _node->setScale(scale);

    // Initialize physics parameters
    if (physics2::PolygonObstacle::init(r)) {
        setBodyType(b2_dynamicBody);
        setDensity(10.0f);
        setLinearDamping(1.0f);
        setFixedRotation(true);
        setRestitution(0);
        setFriction(0.1f);

        // Set unique bit value for obstacle (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = 0x0010;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SceneNode> Obstacle::getNode() const {
    return _node;
}

Obstacle::Type Obstacle::getType() const {
    return _type;
}

void Obstacle::spawn(const Vec2& pos, const Vec2& velocity, int lifetime = -1, float angle = M_PI_2) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _lifetime = lifetime;
    _isDestroyed = false;
}

void Obstacle::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void Obstacle::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setAngle(getAngle());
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
