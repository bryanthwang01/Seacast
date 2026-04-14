

#include "Field.h"

#include <algorithm>

using namespace cugl;

Field::Field() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::WIND), _isDestroyed(false),
                    _magnitude(0), max_magnitude(0), _lifetime(0), max_lifetime(0) {}

bool Field::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow,
                 int sheetRows, int sheetCols, int frameIndex, float angle) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    if (texture == nullptr) {
        CULog("Field::init failed: texture is null");
        return false;
    }

    float w = 0;
    float h = 0;
    switch (_type) {
        case WIND:
            h = 3.0f;
            w = h/2.0f;
            _numFrames = 1;
            _numAngles = 1;
            break;
        case WAVE:
            w = 2.0f;
            h = w/2.0f;
            _numFrames = 1;
            _numAngles = 1;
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
    
    _fieldNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
    _fieldNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
    _animationSpeed = 0.1f;
    _currFrame = 0;
    
    float scale = h * PHYSICS_SCALE / texture->getHeight();
    _fieldNode->setScale(scale);
    
    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, 2*(h*PHYSICS_SCALE+_fieldNode->getHeight()/_numAngles));
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_fieldNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
    
    switch (_type) {
        case WIND:
            _fieldNode->setPosition(_node->getWidth()/2, 3*_node->getHeight()/5);
            break;
        case WAVE:
            _fieldNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            break;
            
        default:
            break;
    }
    
    
    bool ok = physics2::PolygonObstacle::init(shadowPoly);
    if (!ok) {
        CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }
    
    // Set up physics parameters
    switch (_type) {
    case Type::WIND: {
        setBodyType(b2_kinematicBody);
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
        // Iceberg: keep as FIELD category so PhysicsController casts to Field*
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

    _isDestroyed = false;
    return true;
}

std::shared_ptr<cugl::scene2::SceneNode> Field::getNode() const {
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

void Field::updateNodeAndLogic(float dt) {
    if (_body != nullptr && _node != nullptr) {
       // _node->setPosition(getPosition() * PHYSICS_SCALE);
        //_node->setAngle(getAngle());
        
        //Pick angle
        float range = 2*M_PI/_numAngles;
        float a = getAngle();
        while (a < 0) a += 2.0f * M_PI;
        while (a > 2*M_PI) a -= 2.0f * M_PI;
        float prevDirection = _currDirection;
        
        if (_type == WIND){
            if ((a < range/2 || a >= 2*M_PI - range/2) && _currDirection != 0){ //east
                _currDirection = 0;
                _shadowNode->setAngle(0);
            }else if (a >= range/2 && a < range/2 + range && _currDirection != 1){ //north east
                _currDirection = 1;
                _shadowNode->setAngle(M_PI/6);
            }else if (a >= range/2 + range && a < range/2 + 2*range && _currDirection != 2){ // north
                _currDirection = 2;
                _shadowNode->setAngle(M_PI_2);
            }else if (a >= range/2 + 2*range && a < range/2 + 3*range && _currDirection != 3){ // north west
                _currDirection = 3;
                _shadowNode->setAngle(5*M_PI/6);
            }else if (a >= range/2 + 3*range && a < range/2 + 4*range && _currDirection != 4){ // west
                _currDirection = 4;
                _shadowNode->setAngle(0);
            }else if (a >= range/2 + 4*range && a < range/2 + 5*range && _currDirection != 5){ // south west
                _currDirection = 5;
                _shadowNode->setAngle(7*M_PI/6);
            }else if (a >= range/2 + 5*range && a < range/2 + 6*range && _currDirection != 6){ // south
                _currDirection = 6;
                _shadowNode->setAngle(3*M_PI_2);
            }else if (a >= range/2 + 6*range && a < range/2 + 7*range && _currDirection != 7){ // south east
                _currDirection = 7;
                _shadowNode->setAngle(11*M_PI/6);
            }
        } else if(_type == WAVE){
            if (_currDirection != 0){ //east
                
            }else if (_currDirection != 1){ //west
               
            }
        }
        
        _currFrame += _numFrames * (_currDirection - prevDirection); //Update row
        _currFrame += _animationSpeed;
        if (_currFrame > (_numFrames * (_currDirection+1)) - 1){
            _currFrame = _currDirection;
           
        }
        
        _currFrame = 0; //TEMPORARY
        _fieldNode->setFrame(_currFrame);
        
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        
        _node->setPriority(_node->getPositionY());
        _shadowNode->setPriority(_node->getPositionY());
        _fieldNode->setPriority(_node->getPositionY());
        
    }
    if (_lifetime == 0 || max_lifetime == 0) _isDestroyed = true;
    else if (_lifetime > 0) {
        // This should only be the case if max_lifetime != 0
        _lifetime--;
        _magnitude -= max_magnitude / max_lifetime;
    }
}
