#include "Obstacle.h"

using namespace cugl;

Obstacle::Obstacle() : _node(nullptr), _body(nullptr) {}

bool Obstacle::init(Size screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture) {
    _texture = texture;
    
    // Define a simple rectangle for the rectangle for now
    float w = screenSize.height * 0.25f / (2*PHYSICS_SCALE);
    float h = w/2;
    Rect r = Rect(0,0,w,h);

    // Initialize physics body
    auto body = cugl::physics2::PolygonObstacle::alloc(r);
    body->setBodyType(b2_staticBody);
    body->setDensity(10.0f);
    body->setPosition(pos);

    // Initialize node
    Poly2 _visualPoly(r);
    _visualPoly *= PHYSICS_SCALE; // Scale up for the screen
    auto node = cugl::scene2::PolygonNode::allocWithPoly(_visualPoly);
    node->setColor(Color4::BLACK);
    
    _node = node;
    _body = body;
    
    if (_body != nullptr) {
        _body->setLinearDamping(1.0f);
        _body->setAngularDamping(2.0f);
        _body->setRestitution(0);
        _body->setFriction(0.1f);
        _body->setName("obstacle");
    }

    return _node != nullptr && _body != nullptr;
}

std::shared_ptr<scene2::SceneNode> Obstacle::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> Obstacle::getBody() const {
    return _body;
}

Vec2 Obstacle::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

void Obstacle::setPosition(const Vec2& pos) {
    if (_body != nullptr) {
        _body->setPosition(pos);
    }
    if (_node != nullptr) {
        _node->setPosition(pos);
    }
}

Vec2 Obstacle::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

void Obstacle::setVelocity(const Vec2& vel) {
    if (_body != nullptr) {
        _body->setLinearVelocity(vel);
    }
}

void Obstacle::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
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
