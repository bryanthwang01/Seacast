#include "Projectile.h"

using namespace cugl;

Projectile::Projectile() : physics2::PolygonObstacle(), _node(nullptr), PHYSICS_SCALE(0), _type(Type::CANNONBALL), _isDestroyed(false), _lifetime(0.0f), _lifeState(LifeState::ALIVE), _deathTimer(1.0f), _deathDuration(1.0f), _explode(false) {}

bool Projectile::init(Type type, Size screenSize, float physics_scale, std::shared_ptr<graphics::Texture> texture, std::shared_ptr<graphics::Texture> shadow, std::shared_ptr<graphics::Texture> death) {
    PHYSICS_SCALE = physics_scale;
    _type = type;
    
    _death = death;
    
    float w = 0;
    float h = 0;
    switch (_type) {
        case CANNONBALL:
            w = ProjectileData::CANNONBALL_WIDTH;
            h = ProjectileData::CANNONBALL_HEIGHT;
            w *= ScaleData::SHIPS_SCALE;
            h *= ScaleData::SHIPS_SCALE;
            _numFrames = ProjectileData::CANNONBALL_FRAMES;
            _numAngles = ProjectileData::CANNONBALL_ANGLES;
            _animationSpeed = ProjectileData::CANNONBALL_ANIMATION_SPEED;
            break;
        case SWIMMING_WIZARD:
            w = ProjectileData::WIZARD_WIDTH;
            h = ProjectileData::WIZARD_HEIGHT;
            w *= ScaleData::ENVIRONMENT_SCALE;
            h *= ScaleData::ENVIRONMENT_SCALE;
            _numFrames = ProjectileData::WIZARD_FRAMES;
            _numAngles = ProjectileData::WIZARD_ANGLES;
            _animationSpeed = ProjectileData::WIZARD_ANIMATION_SPEED;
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
    
    _projectileNode = scene2::SpriteNode::allocWithSheet(texture, _numAngles, _numFrames);
    _projectileNode->setAnchor(Vec2::ANCHOR_BOTTOM_CENTER);
   
    _currFrame = 0;
    
    float scale = (w+0.5) * PHYSICS_SCALE / (texture->getWidth()/_numFrames);
    _projectileNode->setScale(scale);
    
    _node = scene2::SceneNode::allocWithBounds(w*PHYSICS_SCALE, 2*(h*PHYSICS_SCALE+_projectileNode->getHeight()/_numAngles));
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    _node->addChild(_shadowNode);
    _node->addChild(_projectileNode);
    _shadowNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
    
    switch (_type) {
        case CANNONBALL:
            _projectileNode->setPosition(_node->getWidth()/2, 3*_node->getHeight()/5);
            _currDirection = 0;
            break;
        case SWIMMING_WIZARD:
            _projectileNode->setPosition(_node->getWidth()/2, _node->getHeight()/2);
            _shadowNode->setAngle(0);
            //_projectileNode->setAngle(M_PI_2);
            _currDirection = 0;
            break;
            
        default:
            break;
    }
    

    if (physics2::PolygonObstacle::init(shadowPoly)) {
        setBodyType(b2_dynamicBody);
        if (type == SWIMMING_WIZARD) {
            setDensity(ProjectileData::WIZARD_DENSITY);
            setLinearDamping(ProjectileData::WIZARD_LINEAR_DAMPING);
            setAngularDamping(ProjectileData::WIZARD_ANGULAR_DAMPING);
            setFixedRotation(ProjectileData::WIZARD_FIXED_ROTATION);
        } else {
            setDensity(ProjectileData::CANNONBALL_DENSITY);
            setLinearDamping(ProjectileData::CANNONBALL_LINEAR_DAMPING);
            setAngularDamping(ProjectileData::CANNONBALL_ANGULAR_DAMPING);
        }
        setRestitution(ProjectileData::RESTITUTION);
        setFriction(ProjectileData::FRICTION);

        b2Filter filter;
        filter.categoryBits = ProjectileData::CATEGORY_BITS;
        filter.maskBits = ProjectileData::MASK_BITS;
        filter.groupIndex = ProjectileData::GROUP_INDEX;
        setFilterData(filter);
    }

    return _node != nullptr;
}

std::shared_ptr<scene2::SceneNode> Projectile::getNode() const {
    return _node;
}

Projectile::Type Projectile::getType() const {
    return _type;
}

void Projectile::spawn(const Vec2& pos, const Vec2& velocity, int lifetime, float angle) {
    setPosition(pos);
    setLinearVelocity(velocity);
    setAngle(angle);
    _lifetime = lifetime;
    _isDestroyed = false;
}

void Projectile::applyForce(Vec2 direction, float amplitude) {
    if (_body == nullptr) return;
    direction.normalize().scale(amplitude);
    b2Vec2 forceVec = b2Vec2(direction.x, direction.y);
    getBody()->ApplyForceToCenter(forceVec, true);
}

void Projectile::updateNodeAndLogic(float dt) {
    if (_body != nullptr && _node != nullptr) {
        
        //Death
        if (_lifeState == LifeState::DYING) {
            _deathTimer -= dt;
            if (_deathTimer < 0.0f) {
                _deathTimer = 0.0f;
            }
     
            float t = (_deathDuration > 0.0f) ? (_deathTimer / _deathDuration) : 0.0f;
            t = std::max(0.0f, std::min(1.0f, t));
            Color4f dyingColor(1.0f, 1.0f, 1.0f, t);
            _shadowNode->setColor(dyingColor);
            _projectileNode->setColor(dyingColor);
            
            if (_explode){
                _deathFrame = std::min(_deathFrame + DeathData::EXPLOSION_ANIMATION_SPEED, float(DeathData::EXPLOSION_FRAMES-1));
                _deathNode->setFrame(_deathFrame);
                
                if (_deathFrame == DeathData::EXPLOSION_FRAMES-1) {
                    _lifeState = LifeState::DEAD;
                }
            }else{
                if (_deathTimer <= 0.0f) {
                    _lifeState = LifeState::DEAD;
                }
            }
        }
       
        //Pick angle
        float range = 2*M_PI/_numAngles;
        float a = getAngle();
        while (a < 0) a += 2.0f * M_PI;
        while (a > 2*M_PI) a -= 2.0f * M_PI;
        float prevDirection = _currDirection;
        
        if (_type == CANNONBALL){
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
            _currFrame += _numFrames * abs(_currDirection - prevDirection); //Update row
            _currFrame += _animationSpeed;
            if (_currFrame > (_numFrames * (_currDirection+1)) - 1){
                _currFrame = _currDirection * _numFrames;
                
            }
        } else if(_type == SWIMMING_WIZARD){
            _currFrame += _animationSpeed;
            if (_currFrame > 47){
                _currFrame = 0;
            }
        }
        
        if (_lifeState == LifeState::ALIVE){
            if (_lifetime > 0 && _lifetime != -1) _lifetime-= dt;
            if (_lifetime <= 0 && _lifetime != -1){ _isDestroyed = true; _lifeState = LifeState::DYING;};
        }
        
        _projectileNode->setFrame(_currFrame);
        
        _node->setPosition(getPosition() * PHYSICS_SCALE);
        
        _node->setPriority(_node->getPositionY());
        _shadowNode->setPriority(_node->getPositionY());
        _projectileNode->setPriority(_node->getPositionY());
        
    }
}

bool Projectile::beginDying() {
    if (_lifeState != LifeState::ALIVE) {
        return false;
    }
    _explode = true;
    _isDestroyed = true;
    _body->SetAwake(false);
    _lifeState = LifeState::DYING;
    _deathTimer = _deathDuration;
    _projectileNode->setVisible(false);
    _deathNode = scene2::SpriteNode::allocWithSheet(_death, DeathData::EXPLOSION_ROWS, DeathData::EXPLOSION_COLS);
    float scale =  _projectileNode->getWidth() / (_death->getWidth() / DeathData::EXPLOSION_ROWS);
    _deathNode->setScale(scale);
    _deathNode->setAnchor(_projectileNode->getAnchor());
    _deathNode->setPosition(_projectileNode->getPosition());
    _deathFrame      = 0;
    _deathNode->setFrame(_deathFrame);
    _node->addChild(_deathNode);
    
    
    if (getBody() == nullptr) return false;
       getBody()->SetLinearVelocity(b2Vec2(0, 0));

    b2Filter filter = getFilterData();
    filter.maskBits = 0;
    setFilterData(filter);
    
   
        
    return true;
}
