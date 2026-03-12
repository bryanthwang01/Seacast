// DeckController.cpp
// Seacast

#include <cugl/cugl.h>
#include "DeckController.h"

using namespace cugl;
using namespace std;

#pragma mark Constructors
/**
 * Creates a new deck controller.
 *
 * This constructor DOES NOT attach any listeners, as we are not
 * ready to do so until the scene is created. You should call
 * the {@link #init} method to initialize the scene.
 */
DeckController::DeckController(Size screenSize) :
_input(nullptr),
_open(false),
_screenSize(screenSize),
_wizardRadius((screenSize.height * 0.15)/2),
_numSpeed(0),
_numWind(0),
_numIce(0),
_numTime(0){
}

/**
* Initializes the controller for the deck.
 *
 * This method initializes the starting wizards on the deck and their posiitons.
 *
 * @param assets       The asset manager for the deck.
 * @param input       The input controller.
 * @param num       The number of wizards to start with.
 */
void DeckController::init(InputController* input, int num){
    _input = input;
    float x = _screenSize.width/2;
    float y = _screenSize.height/2;
    float dist = 2.25;
    float a = 2 * M_PI/(num-1);
    shared_ptr<Wizard> wiz = make_shared<Wizard>(Wizard(Vec2(x,y), Vec2(0,0), _wizardRadius));
    wiz->init();
    _wizards.push_back(wiz);
    for (int w = 1; w < num; w++){
        float angle = w * a;
        shared_ptr<Wizard> wiz = make_shared<Wizard>(Wizard(Vec2(x + dist*_wizardRadius * cos(angle), y + dist*_wizardRadius * sin(angle)), Vec2(0,0), _wizardRadius));
        wiz->init();
        _wizards.push_back(wiz);
    }
}
        
/**
 * Disposes this deck controller
 */
void DeckController::dispose(){
    _wizards.clear();
}

#pragma mark Gameplay Handling

/**
* The method called to indicate the start of a deterministic loop.
*
* @param dt    The amount of time (in seconds) since the last frame
*/
void DeckController::preUpdate(float dt){
    if (_input == nullptr) return;
    if (_input->didPress()) {
        Vec2 p = _input->getPosition();
        p.y = _screenSize.height - p.y;
//        CULog("DeckController: PRESS at (%f,%f)", p.x, p.y);
    }

    if (_grabbedIndex == -1 && _input->didPress()) {
        Vec2 p = _input->getPosition();
        p.y = _screenSize.height - p.y;
//        float bestDist2 = _wizardRadius * _wizardRadius * 2.25f;
        int bestIdx = -1;
        for (int i = 0; i < (int)_wizards.size(); i++) {
            if (_grabbedIndex == -1){
                if (p.x >= _wizards[i]->getPosition().x - _wizardRadius && p.x <= _wizards[i]->getPosition().x + _wizardRadius && p.y >= _wizards[i]->getPosition().y - _wizardRadius && p.y <= _wizards[i]->getPosition().y + _wizardRadius && _grabbedIndex2 != i){
                    _grabbedIndex = i;
                }
//                Vec2 diff = _wizards[i]->getPosition() - p;
//                float d2 = diff.lengthSquared();
//                if (d2 < bestDist2) {
//                    bestDist2 = d2;
//                    bestIdx = i;
//                }
            }
        
        }
//        _grabbedIndex = bestIdx;
    }

    // Drag: move grabbed wizard to current pointer position
    if (_grabbedIndex != -1 && _input->isDown()) {
        Vec2 p = _input->getPosition();
        p.y = _screenSize.height - p.y;
        Vec2 prev = _input->getPrevious();
        prev.y = _screenSize.height - prev.y;
        Vec2 diff;
        if (!_input->didPress()){
            diff = p - prev;
        } else {
            diff = Vec2();
        }
//        CULog("diff: %f, %f", diff.x, diff.y);
        Vec2 wizPos =_wizards[_grabbedIndex]->getPosition();
        _wizards[_grabbedIndex]->setPosition(wizPos + diff);
    }

    // Release: drop wizard, clear grab index
    if (_grabbedIndex != -1 && _input->didRelease()) {
        _grabbedIndex = -1;
    }
#ifdef CU_TOUCH_SCREEN
    if (_grabbedIndex2 == -1 && _input->didPress2()) {
        Vec2 p = _input->getPosition2();
        p.y = _screenSize.height - p.y;
//        float bestDist2 = _wizardRadius * _wizardRadius * 2.25f;
        int bestIdx = -1;
        for (int i = 0; i < (int)_wizards.size(); i++) {
            if (_grabbedIndex2 == -1){
                if (p.x >= _wizards[i]->getPosition().x - _wizardRadius && p.x <= _wizards[i]->getPosition().x + _wizardRadius && p.y >= _wizards[i]->getPosition().y - _wizardRadius && p.y <= _wizards[i]->getPosition().y + _wizardRadius && _grabbedIndex != i){
                    _grabbedIndex2 = i;
                }
//                Vec2 diff = _wizards[i]->getPosition() - p;
//                float d2 = diff.lengthSquared();
//                if (d2 < bestDist2) {
//                    bestDist2 = d2;
//                    bestIdx = i;
//                }
            }
        
        }
//        _grabbedIndex = bestIdx;
    }

    // Drag: move grabbed wizard by diff
    if (_grabbedIndex2 != -1 && _input->isDown2()) {
        Vec2 p = _input->getPosition2();
        p.y = _screenSize.height - p.y;
        Vec2 prev = _input->getPrevious2();
        prev.y = _screenSize.height - prev.y;
        Vec2 diff;
        if (!_input->didPress2()){
            diff = p - prev;
        } else {
            diff = Vec2();
        }
//        CULog("diff: %f, %f", diff.x, diff.y);
        Vec2 wizPos =_wizards[_grabbedIndex2]->getPosition();
        _wizards[_grabbedIndex2]->setPosition(wizPos + diff);
    }

    // Release: drop wizard, clear grab index
    if (_grabbedIndex2 != -1 && _input->didRelease2()) {
        _grabbedIndex2 = -1;
    }
#endif
}
  
/**
* The method called to provide a deterministic application loop.
*
* @param step    The fixed timestep in microseconds
*/
void DeckController::fixedUpdate(Uint64 step){
    
}

/**
* The method called to indicate the end of a deterministic loop.
*
* @param remain    The amount of time (in seconds) last fixedUpdate
*/
void DeckController::postUpdate(float remain){
    
}
    
/**
* Adds one wizard to the deck, at the nearest point to the center where there is no other wizard.
*/
void DeckController::addWizard(){
    
}
    
/**
* Removes wizards from the deck at random.
*
* @param num    The number of wizards to remove.
*/
void DeckController::removeWizard(int num){
    
}

#pragma mark Attributes

vector<int> DeckController::getSpellNums(){
    vector<int> nums = {0,0,0,0};
    for (shared_ptr<Wizard> w : _wizards){
        if (w->getPosition().x > 0 && w->getPosition().x < _bounds.width){
            if (w->getPosition().y > _screenSize.height - _bounds.height && w->getPosition().y < _screenSize.height){ //speed (top left)
                nums[0]++;
            }else if (0 > _screenSize.height - _bounds.height && w->getPosition().y < _bounds.height){ // wind (top right)
                nums[1]++;
            }
        }else if (w->getPosition().x > _screenSize.width - _bounds.width && w->getPosition().x < _screenSize.width){
            if (w->getPosition().y > _screenSize.height - _bounds.height && w->getPosition().y < _screenSize.height){ //ice (bottom right)
                nums[2]++;
            }else if (0 > _screenSize.height - _bounds.height && w->getPosition().y < _bounds.height){ // time (bottom left)
                nums[3]++;
            }
        }
    }
    return nums;
}
    
    
#pragma mark Visual
void DeckController::draw(const shared_ptr<graphics::SpriteBatch>& batch){

    //Background
    batch->setColor(Color4(157, 111, 88,255));
    batch->fill(Rect(0,0,_screenSize.width,_screenSize.height));
    
    //Temp to show boundaries
    batch->setColor(Color4(0,0,0,50));
    //top left
    batch->fill(Rect(0,_screenSize.height - _bounds.height,_bounds.width,_bounds.height));
    //top right
    batch->fill(Rect(_screenSize.width - _bounds.width,_screenSize.height - _bounds.height,_bounds.width,_bounds.height));
    //bottom right
    batch->fill(Rect(_screenSize.width - _bounds.width,0,_bounds.width,_bounds.height));
    //bottom left
    batch->fill(Rect(0,0,_bounds.width,_bounds.height));
    
    //Wizards
    batch->setColor(Color4::WHITE);
    for (shared_ptr<Wizard> w : _wizards){
        w->draw(batch);
    }
}

