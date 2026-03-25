#include "Projectile.h"

using namespace cugl;

Projectile::Projectile() : _node(nullptr), _body(nullptr), _texture(nullptr) {}

bool Projectile::init(Size screenSize, Vec2 pos, float PHYSICS_SCALE, std::shared_ptr<cugl::graphics::Texture> texture) {
    if (texture == nullptr) {
        return false;
    }

    _texture = texture;

    float w = screenSize.height * 0.05f / (2 * PHYSICS_SCALE);
    Rect r = Rect(0, 0, w, w);

    auto body = cugl::physics2::PolygonObstacle::alloc(r);
    if (body == nullptr) {
        return false;
    }

    body->setAngle(0.0f);
    body->setBodyType(b2_dynamicBody);
    body->setDensity(1.0f);
    body->setPosition(pos);

    Poly2 visualPoly(r);
    visualPoly *= PHYSICS_SCALE;
    auto node = cugl::scene2::PolygonNode::allocWithPoly(visualPoly);
    if (node == nullptr) {
        return false;
    }

    node->setColor(Color4::WHITE);

    _node = node;
    _body = body;

    if (_body != nullptr) {
        _body->setLinearDamping(0.0f);
        _body->setAngularDamping(0.0f);
        _body->setRestitution(0.0f);
        _body->setFriction(0.1f);
        _body->setName("projectile");

        if (_body->getBody() != nullptr) {
            _body->getBody()->SetFixedRotation(true);
            _body->getBody()->SetBullet(true);
        }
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
    return 0.0f;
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
        _node->setAngle(_body->getAngle());
    }
}

void Projectile::draw(const std::shared_ptr<graphics::SpriteBatch> &batch, Size screenSize) {
    if (_texture == nullptr) {
        return;
    }

    float w = screenSize.height * 0.08f / 2.0f;

    Affine2 trans = Affine2();
    trans.scale(w / _texture->getSize().width);
    trans.rotate(getAngle());
    trans.translate((getPosition() * 50) + Vec2(5, -5));

    Vec2 origin = Vec2(w / 2, w / 2);
    batch->draw(_texture, Color4::WHITE, origin, trans);
}
