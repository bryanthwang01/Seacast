

#include "Field.h"

#include <algorithm>
#include <cmath>

using namespace cugl;

Field::Field() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::WIND), _isDestroyed(false),
                 _magnitude(0), max_magnitude(0), _lifetime(0), max_lifetime(0) {}

bool Field::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow,
                 int sheetRows, int sheetCols, int frameIndex, float angle)
{
    PHYSICS_SCALE = physics_scale;
    _type = type;
    if (texture == nullptr)
    {
        //CULog("Field::init failed: texture is null");
        return false;
    }
    _within.clear();
    
    
    _currFrame = 0;
    _currDirection = 0;
    
    PolyFactory factory;
    Poly2 shadowPoly;
    float scale;
    float w = 0;
    float h = 0;
    switch (_type)
    {
        case WIND:
            _animationSpeed = FieldData::WIND_ANIMATION_SPEED;
            h = FieldData::WIND_HEIGHT;
            w = FieldData::WIND_WIDTH;
            w *= ScaleData::ENVIRONMENT_SCALE;
            h *= ScaleData::ENVIRONMENT_SCALE;
            
            _numFrames = FieldData::WIND_FRAMES;
            _numAngles = FieldData::WIND_ANGLES;
            
            shadowPoly = factory.makeEllipse(0, 0, w, h);
            
            _shadowNode = scene2::SpriteNode::allocWithSheet(shadow, 1, 1);
            _shadowNode->setAnchor(Vec2::ANCHOR_CENTER);
            _shadowNode->setScale(w * PHYSICS_SCALE / shadow->getWidth(), h * PHYSICS_SCALE / shadow->getHeight());
            
            _fieldNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
            _fieldNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
            scale = h * PHYSICS_SCALE / (texture->getHeight()/_numAngles);
            _fieldNode->setScale(scale);
            
            _node = scene2::SceneNode::allocWithBounds(w * PHYSICS_SCALE/_numFrames, 2 * (h * PHYSICS_SCALE + _fieldNode->getHeight() / _numAngles));
            _node->setAnchor(Vec2::ANCHOR_CENTER);
            
            _node->addChild(_shadowNode);
            _node->addChild(_fieldNode);
            
            _shadowNode->setPosition(_node->getWidth() / 2, _node->getHeight() / 2);
            
            _fieldNode->setPosition(_node->getWidth() / 2, 3 * _node->getHeight() / 5);
            break;
        case WAVE:
            _animationSpeed = FieldData::WAVE_ANIMATION_SPEED;
            _numFrames = FieldData::WAVE_FRAMES;
            _numAngles = FieldData::WAVE_ANGLES;
            h = (screenSize.height * FieldData::WAVE_SCREEN_HEIGHT_RATIO)/PHYSICS_SCALE; // size of ocean cards
            w = (h * (texture->getWidth()/_numFrames)/(texture->getHeight()/_numAngles))/FieldData::WAVE_SHAPE_COMPRESS; // shape to texture
            w *= ScaleData::ENVIRONMENT_SCALE;
            h *= ScaleData::ENVIRONMENT_SCALE;
            //CULog("wave: w %f h %f", w, h);
            
            shadowPoly = factory.makeRect(-w/2, -h/2, w/2, h/2);
            _fieldNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
            _fieldNode->setAnchor(Vec2::ANCHOR_CENTER);
            scale = w * PHYSICS_SCALE / (texture->getWidth()/_numAngles);
            _fieldNode->setScale(scale);
            //_fieldNode->setColor(Color4(0, 134, 191));
            _currFrame = 0;
            _fieldNode->setFrame(_currFrame);
            break;
        default:
            break;
    }
    

    bool ok = physics2::PolygonObstacle::init(shadowPoly);
    if (!ok)
    {
        //CULog("Field::init failed: PolygonObstacle init false (w=%f h=%f)", w, h);
        return false;
    }

    // Set up physics parameters
    switch (_type)
    {
    case Type::WIND:
    {
        setBodyType(b2_kinematicBody);
        setSensor(true);
        setDensity(FieldData::WIND_DENSITY);
        setLinearDamping(FieldData::WIND_LINEAR_DAMPING);
        setAngle(angle);
        setFixedRotation(FieldData::WIND_FIXED_ROTATION);
        setRestitution(FieldData::WIND_RESTITUTION);
        setFriction(FieldData::WIND_FRICTION);

        b2Filter filterWind;
        filterWind.categoryBits = FieldData::CATEGORY_BITS;
        filterWind.maskBits = FieldData::MASK_BITS;
        filterWind.groupIndex = FieldData::GROUP_INDEX;
        setFilterData(filterWind);
        break;
    }

    case Type::WAVE:
    {
        setBodyType(b2_dynamicBody);
        setSensor(true);
        setDensity(FieldData::WIND_DENSITY);
        setLinearDamping(FieldData::WIND_LINEAR_DAMPING);
        setFixedRotation(true);
        setRestitution(FieldData::WIND_RESTITUTION);
        setFriction(FieldData::WIND_FRICTION);

        b2Filter filterIce;
        filterIce.categoryBits = FieldData::CATEGORY_BITS;
        filterIce.maskBits = FieldData::MASK_BITS;
        filterIce.groupIndex = FieldData::GROUP_INDEX;
        setFilterData(filterIce);
        break;
    }
    }

    _isDestroyed = false;
    return true;
}

std::shared_ptr<cugl::scene2::SceneNode> Field::getNode() const
{
    return _type == WIND ? _node : _fieldNode;
}

Field::Type Field::getType() const
{
    return _type;
}

cugl::Vec2 Field::getForce() const
{
    Vec2 vel = getLinearVelocity();
    if (vel == Vec2::ZERO)
        return Vec2::ZERO;
    Vec2 velDir = vel.normalize();
    return Vec2(_magnitude * velDir.x, _magnitude * velDir.y);
}

void Field::exertForces()
{
    // Make sure that the within vector only involves non-destroyed entities
    if (isDestroyed())
    {
        _within.clear();
        return;
    }

    Vec2 windVel = getForce(); // This is actually the wind velocity vector (magnitude around 5.0)

    for (cugl::physics2::Obstacle *obs : _within)
    {
        if (obs->getBody() != nullptr)
        {
            b2Vec2 currVel = obs->getBody()->GetLinearVelocity();
            b2Vec2 diff = b2Vec2(windVel.x, windVel.y) - currVel;
            
            // Apply a force proportional to the difference in velocity and the object's mass.
            // This acts like aerodynamic drag, accelerating the object to the wind's speed.
            float dragCoefficient;// Adjust this to make wind stronger or weaker
            if (_type == WIND){
                dragCoefficient = 10.0f;
            }else{
                dragCoefficient = 2.5f;
            }
            b2Vec2 force = dragCoefficient * obs->getBody()->GetMass() * diff;
            
            obs->getBody()->ApplyForceToCenter(force, true);
        }
    }
}

void Field::addToWithin(cugl::physics2::Obstacle *obs)
{
    // Prevent duplicates just in case Box2D fires multiple contacts for multi-fixture bodies
    if (std::find(_within.begin(), _within.end(), obs) == _within.end())
    {
        _within.push_back(obs);
    }
}

void Field::removeFromWithin(cugl::physics2::Obstacle *obs)
{
    //_within.erase(std::remove_if(_within.begin(), _within.end(),
    //    [obs](const std::weak_ptr<cugl::physics2::Obstacle>& weakObj) {
    //        if (auto shared = weakObj.lock()) {
    //            return shared.get() == obs; // Delete this object if it matches
    //        }
    //        return true; // Also prune dead pointers while we're here
    //    }), _within.end());
    _within.erase(std::remove(_within.begin(), _within.end(), obs), _within.end());
}

void Field::spawn(const Vec2 &pos, const Vec2 &velocity, float magnitude, float lifetime, float angle)
{
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    max_lifetime = _lifetime = lifetime;
    max_magnitude = _magnitude = magnitude;
    _isDestroyed = false;
}

void Field::setWaveSpriteFlipForRightToLeftTravel(bool travelingLeftward)
{
    if (_type != WAVE || _fieldNode == nullptr)
    {
        return;
    }
    const float sy = _fieldNode->getScaleY();
    const float sx = std::fabs(_fieldNode->getScaleX());
    _fieldNode->setScale(travelingLeftward ? -sx : sx, sy);
}

void Field::updateNodeAndLogic(float dt)
{
    if (_body != nullptr && (_node != nullptr || (_type == WAVE && _fieldNode !=nullptr)))
    {

        // Pick angle
        float range = 2 * M_PI / _numAngles;
        float a = getAngle();
        while (a < 0)
            a += 2.0f * M_PI;
        while (a > 2 * M_PI)
            a -= 2.0f * M_PI;
        float prevDirection = _currDirection;

        if (_type == WIND)
        {
            if ((a < range / 2 || a >= 2 * M_PI - range / 2) && _currDirection != 0)
            { // east
                _currDirection = 0;
                _shadowNode->setAngle(0);
            }
            else if (a >= range / 2 && a < range / 2 + range && _currDirection != 1)
            { // north east
                _currDirection = 1;
                _shadowNode->setAngle(M_PI / 6);
            }
            else if (a >= range / 2 + range && a < range / 2 + 2 * range && _currDirection != 2)
            { // north
                _currDirection = 2;
                _shadowNode->setAngle(M_PI_2);
            }
            else if (a >= range / 2 + 2 * range && a < range / 2 + 3 * range && _currDirection != 3)
            { // north west
                _currDirection = 3;
                _shadowNode->setAngle(5 * M_PI / 6);
            }
            else if (a >= range / 2 + 3 * range && a < range / 2 + 4 * range && _currDirection != 4)
            { // west
                _currDirection = 4;
                _shadowNode->setAngle(0);
            }
            else if (a >= range / 2 + 4 * range && a < range / 2 + 5 * range && _currDirection != 5)
            { // south west
                _currDirection = 5;
                _shadowNode->setAngle(7 * M_PI / 6);
            }
            else if (a >= range / 2 + 5 * range && a < range / 2 + 6 * range && _currDirection != 6)
            { // south
                _currDirection = 6;
                _shadowNode->setAngle(3 * M_PI_2);
            }
            else if (a >= range / 2 + 6 * range && a < range / 2 + 7 * range && _currDirection != 7)
            { // south east
                _currDirection = 7;
                _shadowNode->setAngle(11 * M_PI / 6);
            }
        }
        else if (_type == WAVE)
        {
            if (_currDirection != 0)
            { // east
            }
            else if (_currDirection != 1)
            { // west
            }
        }

        if (_type == WIND){
            _currFrame += _numFrames * (_currDirection - prevDirection); // Update row
            _currFrame += _animationSpeed;
            if (_currFrame > (_numFrames * (_currDirection + 1)) - 1)
            {
                _currFrame = _currDirection;
            }
        }else if(_type == WAVE){
            _currFrame += _animationSpeed;
            if (_currFrame > (3))
            {
                _currFrame = 0;
            }
        }

        _fieldNode->setFrame(_currFrame);
        
        switch (_type) {
            case WIND:
                _node->setPosition(getPosition() * PHYSICS_SCALE);

                _node->setPriority(_node->getPositionY());
                _shadowNode->setPriority(_node->getPositionY());
                _fieldNode->setPriority(_node->getPositionY());
                break;
            case WAVE:
                _fieldNode->setPosition(getPosition() * PHYSICS_SCALE);
                _fieldNode->setPriority(_fieldNode->getPositionY());
            default:
                break;
        }
        
    }
    if (_lifetime == 0 || max_lifetime == 0)
        _isDestroyed = true;
    else if (_lifetime > 0)
    {
        // This should only be the case if max_lifetime != 0
        //_lifetime--;
        //_magnitude -= max_magnitude / max_lifetime;

        _lifetime = std::max(0.0f, _lifetime - dt); // Lifetime goes to 0 - MIGHT HAVE FLOATING PT ERROR
        // Calculate relative magnitude (times 1.0 at start, 0.0 at end)
        float progress = std::max(0.0f, _lifetime / max_lifetime);
        _magnitude = max_magnitude * progress;

        // Fade visibility (Alpha)
        
        if (_type == WIND && _node)
        {
            Color4 tint = _node->getColor();
            tint.a = static_cast<unsigned char>(255 * progress);
            _node->setColor(tint);
        }else if (_type == WAVE && _fieldNode){
            Color4 tint = _fieldNode->getColor();
            tint.a = static_cast<unsigned char>(255 * progress);
            _fieldNode->setColor(tint);
        }
    }
}
