#include "Obstacle.h"

using namespace cugl;

Obstacle::Obstacle() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::ROCK), _isDestroyed(false), _lifetime(0), _alpha(1.0f) {}

bool Obstacle::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    
    float w = 0.0f;
    switch (_type) {
        case ROCK:
            w = 4.0f;
            break;
        case ICEBERG:
            w = 3.0f;
            break;
            
        default:
            break;
    }
    float h = 2.0f*w/3.0f;
    
    // Define a simple circle for the ship shadow
    PolyFactory factory;
    Poly2 shadowPoly = factory.makeEllipse(0,0,w,h);
    
    _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
    _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
    _shadowNode->setScale(w*PHYSICS_SCALE/shadow->getWidth(), h*PHYSICS_SCALE/shadow->getHeight());
    
    _obstacleNode = scene2::SpriteNode::allocWithSheet(texture, 1, 1);
    _obstacleNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    
    float scale = w * PHYSICS_SCALE / texture->getWidth();
    _obstacleNode->setScale(scale);
    
    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, h*PHYSICS_SCALE+_obstacleNode->getHeight());
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_obstacleNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
    _obstacleNode->setPosition(_node->getWidth()/2, 2*_node->getHeight()/5);


    bool ok = physics2::PolygonObstacle::init(shadowPoly);
    if (!ok) {
        CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    // Initialize physics parameters
    switch (_type) {
    case Type::ROCK: {
        // Rocks should never move
        // As is, rocks will not collide with dynamic bodies (wind)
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
        setBodyType(b2_dynamicBody);
        setDensity(10.0f);
        setLinearDamping(0.0f);
        setFixedRotation(true);
        setRestitution(0);
        setFriction(0.1f);

        b2Filter filterIce;
        filterIce.categoryBits = 0x0010;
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
    _maxLifetime = lifetime;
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

void Obstacle::updateNodeAndLogic(float dt) {
    if (_body != nullptr && _node != nullptr) {
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        _node->setPriority(_node->getPositionY());
        _shadowNode->setPriority(_node->getPositionY());
        _obstacleNode->setPriority(_node->getPositionY());
    }
    if (_lifetime > 0) _lifetime--;
    if (_type == ICEBERG && _lifetime < _maxLifetime/2){
        _alpha -= dt;
        if (_alpha < 0.1){
            _alpha = 0.1;
        }
        _shadowNode->setColor(Color4f(1, 1, 1, _alpha));
        _obstacleNode->setColor(Color4f(1, 1, 1, _alpha));
    }
    if (_lifetime == 0) _isDestroyed = true;
}
