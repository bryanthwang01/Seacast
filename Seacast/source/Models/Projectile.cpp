#include "Projectile.h"

using namespace cugl;

Projectile::Projectile() : _node(nullptr), _body(nullptr) {}

bool Projectile::init(Size screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture) {
    _texture = texture;
    
    // Define a simple rectangle for the ship for now
    float w = screenSize.height * 0.05f / (2*PHYSICS_SCALE);
    Rect r = Rect(0,0,w,w);

    // Initialize physics body
    auto body = cugl::physics2::PolygonObstacle::alloc(r);
    body->setAngle(M_PI_2);
    body->setBodyType(b2_dynamicBody);
    body->setDensity(1.0f);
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
        _body->setName("projectile");
    }

    return _node != nullptr && _body != nullptr;
}

std::shared_ptr<scene2::SceneNode> Projectile::getNode() const {
    return _node;
}

std::shared_ptr<physics2::PolygonObstacle> Projectile::getBody() const {
    return _body;
}

Vec2 Projectile::getPosition() const {
    if (_body != nullptr) {
        return _body->getPosition();
    }
    return Vec2::ZERO;
}

void Projectile::setPosition(const Vec2& pos) {
    if (_body != nullptr) {
        _body->setPosition(pos);
    }
    if (_node != nullptr) {
        _node->setPosition(pos);
    }
}

float Projectile::getAngle() const {
    if (_body != nullptr) {
        return _body->getAngle();
    }
    return 0;
}

void Projectile::setAngle(const float& ang)
{
    if (_body != nullptr) {
        _body->setAngle(ang);
    }
    if (_node != nullptr) {
        _node->setAngle(ang);
    }
}

Vec2 Projectile::getVelocity() const {
    if (_body != nullptr) {
        return _body->getLinearVelocity();
    }
    return Vec2::ZERO;
}

void Projectile::setVelocity(const Vec2& vel) {
    if (_body != nullptr) {
        _body->setLinearVelocity(vel);
    }
}

void Projectile::update(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(_body->getPosition());
    }
}

void Projectile::draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize) {
    float w = screenSize.height * 0.05f/2;
    Rect r = Rect(0,0,w,w);
    
    Affine2 trans = Affine2();
    trans.scale(w/_texture->getSize().width);
    trans.translate((getPosition() * 50) + Vec2(5,-5));

    Vec2 origin = Vec2(w/2,w/2);
    batch->draw(_texture,Color4(0, 0, 0,100), origin, trans);
    
    trans.translate(Vec2(-5,5));
    batch->setColor(Color4::WHITE);
    batch->draw(_texture, origin, trans);
}
