
#include "Wizard.h"

using namespace cugl;
using namespace std;

bool Wizard::init(std::shared_ptr<cugl::graphics::Texture> texture, Vec2 pos, float radius, float currFrame) {
    
    _pos = pos;
    _numFrames = WizardData::FRAMES;
    _animationSpeed = WizardData::ANIMATION_SPEED;
    _currFrame = currFrame;
    
    float xOffset = 0.2;
    float yOffset = 0.15;
    
    float scale = radius / ((texture->getSize().width/WizardData::SHEET_COLS)/2);
    
    _node = scene2::SceneNode::allocWithBounds(radius*(1+xOffset), radius*(1+yOffset));
    _node->setAnchor(Vec2::ANCHOR_CENTER);
    
    
    
    std::shared_ptr<scene2::SpriteNode> shadow = scene2::SpriteNode::allocWithSheet(texture, WizardData::SHEET_ROWS, WizardData::SHEET_ROWS);
    shadow->setAnchor(Vec2::ANCHOR_CENTER);
    shadow->setFrame(0);
    shadow->setColor(Color4(0,0,0,100));
    shadow->setScale(scale);
    shadow->setPosition(-xOffset*radius, -yOffset*radius);
    
    std::shared_ptr<scene2::SpriteNode> wizard = scene2::SpriteNode::allocWithSheet(texture, WizardData::SHEET_ROWS, WizardData::SHEET_ROWS);
    wizard->setAnchor(Vec2::ANCHOR_CENTER);
    wizard->setFrame(_currFrame);
    wizard->setScale(scale);
    wizard->setPosition(0, 0);
    
    _node->addChild(shadow);
    _node->addChildWithName(wizard, "wizard");
    
    
    _node->setPosition(_pos);
    
    
    
    //_node->setAnchor(Vec2::ANCHOR_CENTER);
    
    //float scale = radius / ((texture->getSize().width/WizardData::SHEET_COLS)/2);
    //_node->setScale(scale);
    //_node->addChild(shadow);
    

    

    PolyFactory factory;
    Poly2 circlePoly = factory.makeCircle(_pos, _radius);
    _body = circlePoly;
   

    return true;
}

void Wizard::setPosition(const Vec2& position) {
    _pos = position;
    _node->setPosition(_pos);
}

void Wizard::update(float dt) {
    _currFrame += _animationSpeed;
    if (_currFrame > _numFrames - 1){
        _currFrame = 0;
    }
    std::dynamic_pointer_cast<scene2::SpriteNode>(_node->getChildByName("wizard"))->setFrame(_currFrame);
}

void Wizard::dispose(){
    _node = nullptr;
}
