#include "Obstacle.h"

using namespace cugl;

Obstacle::Obstacle() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::ROCK), _isDestroyed(false), _lifetime(0), _alpha(1.0f) {}

bool Obstacle::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    
    float w = 0.0f;
    float h = 0.0f;
    int rows = 0;
    int cols = 0;
    int curFrame = 0;
    switch (_type) {
        case ROCK:
            w = ObstacleData::ROCK_WIDTH;
            h = ObstacleData::ROCK_HEIGHT;
            rows = 1;
            cols = 1;
            curFrame = 0;
            break;
        case ICEBERG:
            w = ObstacleData::ICEBERG_WIDTH;
            h = ObstacleData::ICEBERG_HEIGHT;
            rows = ObstacleData::ICEBERG_SHEET_ROWS;
            cols = ObstacleData::ICEBERG_SHEET_COLS;
            curFrame = 5;
            break;
            
        default:
            break;
    }
    
    // Define a simple circle for the ship shadow
    PolyFactory factory;
    Poly2 shadowPoly = factory.makeEllipse(0,0,w,h);
    
    _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
    _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
    _shadowNode->setScale(w*PHYSICS_SCALE/shadow->getWidth(), h*PHYSICS_SCALE/shadow->getHeight());
    
    _obstacleNode = scene2::SpriteNode::allocWithSheet(texture, rows, cols);
    _obstacleNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    
    float scale = w * PHYSICS_SCALE / (texture->getWidth()/cols);
    _obstacleNode->setScale(scale);
    _obstacleNode->setFrame(curFrame);
    
    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, h*PHYSICS_SCALE+_obstacleNode->getHeight());
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_obstacleNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
    _obstacleNode->setPosition(_node->getWidth()/2, 2*_node->getHeight()/5);


    bool ok = physics2::PolygonObstacle::init(shadowPoly);
    if (!ok) {
        //CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    // Initialize physics parameters
    switch (_type) {
    case Type::ROCK: {
        // Rocks should never move
        // As is, rocks will not collide with dynamic bodies (wind)
        setBodyType(b2_staticBody);
        //setDensity(ObstacleData::ROCK_DENSITY);
        //setLinearDamping(ObstacleData::ROCK_LINEAR_DAMPING);
        setFixedRotation(ObstacleData::ROCK_FIXED_ROTATION);
        //setRestitution(ObstacleData::ROCK_RESTITUTION);
        //setFriction(ObstacleData::ROCK_FRICTION);

        // Set unique bit value for obstacle (see physics controller for key)
        b2Filter filter;
        filter.categoryBits = ObstacleData::ROCK_CATEGORY_BITS;
        setFilterData(filter);
        break;
    }
    case Type::ICEBERG: {
        setBodyType(b2_dynamicBody);
        setDensity(ObstacleData::ICEBERG_DENSITY);
        setLinearDamping(ObstacleData::ICEBERG_LINEAR_DAMPING);
        setFixedRotation(ObstacleData::ICEBERG_FIXED_ROTATION);
        setRestitution(ObstacleData::ICEBERG_RESTITUTION);
        setFriction(ObstacleData::ICEBERG_FRICTION);

        b2Filter filterIce;
        filterIce.categoryBits = ObstacleData::ICEBERG_CATEGORY_BITS;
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
        if (_alpha < ObstacleData::ICEBERG_MIN_ALPHA){
            _alpha = ObstacleData::ICEBERG_MIN_ALPHA;
        }
        _shadowNode->setColor(Color4f(1, 1, 1, _alpha));
        _obstacleNode->setColor(Color4f(1, 1, 1, _alpha));
    }
    if (_lifetime == 0) _isDestroyed = true;
}
