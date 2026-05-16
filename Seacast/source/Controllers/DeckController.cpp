// DeckController.cpp
// Seacast

#include <cugl/cugl.h>
#include "DeckController.h"

using namespace cugl;
using namespace std;
using namespace audio;

#pragma mark Constructors
/**
 * Creates a new deck controller.
 *
 * This constructor DOES NOT attach any listeners, as we are not
 * ready to do so until the scene is created. You should call
 * the {@link #init} method to initialize the scene.
 */
DeckController::DeckController() :
_node(nullptr),
_input(nullptr),
_open(false),
_screenSize(Size::ZERO),
_wizardRadius(0),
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
 * @param screenSize   The size of the device screen
 * @param input       The input controller.
 * @param num       The number of wizards to start with.
 * @param wizardTexture       The spritesheet for the wizards.
 * @param deckTexture       The texture for the deck.
 * @param deckTopTexture       The spritesheet for the deck stars.
 */

void DeckController::init(Size screenSize, std::shared_ptr<InputController> input, int num, const std::shared_ptr<cugl::AssetManager> &assets) {
    
    _screenSize = screenSize;
    _wizardRadius = (screenSize.height * 0.15) / 2;
    _input = input;

    _wizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");

    _node = scene2::SceneNode::allocWithBounds(screenSize);
    auto bg = scene2::PolygonNode::allocWithTexture(assets->get<cugl::graphics::Texture>("deck"));
    bg->setContentSize(screenSize);
    _node->addChild(bg);
    _origPosition = _node->getPosition();
    
    
    setBounds(Size(screenSize.width / 2.8, screenSize.height / 2.45f));

    // Initialize the bell
    _bellRadius = _wizardRadius * 1.5f;
    _bellNode = scene2::SpriteNode::allocWithSheet(assets->get<cugl::graphics::Texture>("bell"), 9, 9, 77);
    //_bellPos = Vec2(screenSize.width / 2.0f, screenSize.height);
    
    
    float bellFrameWidth = _bellNode->getWidth(); // Get width of one of the cells
    _bellNode->setScale((_bellRadius * 2.0f) / bellFrameWidth);
    _bellNode->setAnchor(Vec2::ANCHOR_TOP_CENTER);
    _bellNode->setPosition(Vec2(screenSize.width / 2.0f, screenSize.height + 10));
    _bellNode->setAnchor(Vec2::ANCHOR_CENTER);
    _bellPos = _bellNode->getPosition();
    _bellNode->setFrame(0);
    _isBellRinging = false;
    _bellFrame = 0.0f;
    _node->addChild(_bellNode);
    
    _bellSFX = assets->get<cugl::audio::Sound>("bell");
    _screamSFX= assets->get<cugl::audio::Sound>("scream");


    for (int i = 0; i < num; i++) {
        addWizard();
    }
    
    _numFrames = 1;
    _animationSpeed = 0.1f;
    _currFrame = 0;
    
    _isShaking = false;
    _shakeDuration = 0.5f;
    _currShake = 0.0f;
    _shakeIntensity = 20.0f;
}
        
/**
 * Disposes this deck controller
 */
void DeckController::dispose(){
    _node = nullptr;
    _input = nullptr;
    _wizardTexture = nullptr;
    _bellNode = nullptr;
    _bellSFX = nullptr;
    _screamSFX = nullptr;
    for (auto &w : _wizards)
    {
        w->dispose();
    }
    for (auto &w : _dyingWizards)
    {
        w.wiz->dispose();
    }
    _wizards.clear();
    _dyingWizards.clear();
}

void DeckController::setBounds(Size bound) {
    _bounds = bound;
    if (_node == nullptr) return;

    // Create a generic rectangle polygon using the bounds dimensions
    Poly2 boundsPoly(Rect(0, 0, _bounds.width, _bounds.height));
    Color4 boundsColor(0, 0, 0, 50); // Semi-transparent black

    // Bottom Left (Time)
    auto blNode = scene2::PolygonNode::allocWithPoly(boundsPoly);
    blNode->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
    blNode->setColor(boundsColor);
    blNode->setPosition(0, 0);
    //_node->addChild(blNode);

    // Bottom Right (Ice)
    auto brNode = scene2::PolygonNode::allocWithPoly(boundsPoly);
    brNode->setAnchor(Vec2::ANCHOR_BOTTOM_RIGHT);
    brNode->setColor(boundsColor);
    brNode->setPosition(_screenSize.width, 0);
    //_node->addChild(brNode);

    // Top Left (Speed)
    auto tlNode = scene2::PolygonNode::allocWithPoly(boundsPoly);
    tlNode->setAnchor(Vec2::ANCHOR_TOP_LEFT);
    tlNode->setColor(boundsColor);
    tlNode->setPosition(0, _screenSize.height);
    //_node->addChild(tlNode);

    // Top Right (Wind)
    auto trNode = scene2::PolygonNode::allocWithPoly(boundsPoly);
    trNode->setAnchor(Vec2::ANCHOR_TOP_RIGHT);
    trNode->setColor(boundsColor);
    trNode->setPosition(_screenSize.width, _screenSize.height);
    //_node->addChild(trNode);
}

#pragma mark Gameplay Handling

/**
* The method called to indicate the start of a deterministic loop.
*
* @param dt    The amount of time (in seconds) since the last frame
*/
void DeckController::preUpdate(float dt){
    if (_input == nullptr) return;
    
    if (_isShaking){
        _node->setColor(Color4(200,55,55));
        _currShake += dt;
        if (_currShake >= _shakeDuration){
            _currShake = 0.0f;
            _isShaking = false;
            _node->setPosition(_origPosition);
            _node->setColor(Color4::WHITE);
        }else{
            float remaining = 1.0f - (_currShake / _shakeDuration);
            float currentIntensity = _shakeIntensity * remaining;
            float dx = ((std::rand() % 200) - 100) / 100.0f * currentIntensity;
            float dy = ((std::rand() % 200) - 100) / 100.0f * currentIntensity;
            _node->setPosition(_origPosition + Vec2(dx, dy));
        }
    }
    
    // Update dying wizards
    for (auto it = _dyingWizards.begin(); it != _dyingWizards.end(); ) {
        auto node = it->wiz->getNode();
        bool isAnimationFinished = false;

        if (it->flinging) {
            // Fling Animation: Move via velocity and apply mock gravity
            Vec2 pos = it->wiz->getPosition();
            pos += it->vel;
            it->vel.y -= 0.8f; // Gravity
            it->wiz->setPosition(pos);

            // Spin that wizard
            if (node) {
                node->setAngle(node->getAngle() + 0.2f);
            }

            // Finished if off the screen
            if (pos.y < -_wizardRadius * 2 || pos.y > _screenSize.height + _wizardRadius * 2 ||
                pos.x < -_wizardRadius * 2 || pos.x > _screenSize.width + _wizardRadius * 2) {
                isAnimationFinished = true;
            }
        }
        else {
            // Fade Animation: Reduce alpha
            it->alpha -= dt * 2.0f; // Fades out completely in 0.5 seconds
            if (node) {
                Color4 c = node->getColor();
                c.a = (int)(std::max(0.0f, it->alpha) * 255);
                node->setColor(c);
            }

            // Finished if fully transparent
            if (it->alpha <= 0.0f) {
                isAnimationFinished = true;
            }
        }

        // Clean up memory and scene graph when done
        if (isAnimationFinished) {
            if (node) {
                node->removeFromParent();
            }
            it = _dyingWizards.erase(it);
        }
        else {
            ++it;
        }
    }

    // Bell animation update
    if (_isBellRinging) {
        _bellFrame += _animationSpeed * 5.0f; // Bell ring faster
        if (_bellFrame >= 77.0f) {
            _bellFrame = 0.0f;
            _isBellRinging = false;
        }
        _bellNode->setFrame(std::floor(_bellFrame));
    }

    int numFingers = 1;
#ifdef CU_TOUCH_SCREEN
    //numFingers = 2;
    numFingers = 4;
#endif
    for (int i = 1; i <= numFingers; i++){

        //Animations
        _currFrame += _animationSpeed;
        if (_currFrame > _numFrames - 1){
            _currFrame = 0;
        }        
        
        if (_input->didPress(i)) {
            Vec2 localPos = _node->screenToNodeCoords(_input->getPosition(i));
            for (int j = 0; j < (int)_wizards.size(); j++) {
                bool alreadyGrabbed = false;
                for (const auto& pair : _grabbedWizards) {
                    if (pair.second == j) alreadyGrabbed = true;
                }
                if (alreadyGrabbed) continue;
                if (localPos.distanceSquared(_wizards[j]->getPosition()) <= (_wizardRadius * _wizardRadius)) {
                    _grabbedWizards[i] = j; // Bind Touch ID to Wizard Index
                    break;
                }
            }
        }

        if (_input->isDown(i) && _grabbedWizards.count(i)) {
            int wizIdx = _grabbedWizards[i];
            // Fallback safeguard. If the index is somehow invalid, drop the grab and skip.
            if (wizIdx >= _wizards.size()) {
                _grabbedWizards.erase(i);
                continue;
            }
            Vec2 currLocal = _node->screenToNodeCoords(_input->getPosition(i));
            Vec2 prevLocal = _node->screenToNodeCoords(_input->getPrevious(i));
            //Vec2 diff = currLocal - prevLocal;
            Vec2 diff = _input->didPress(i) ? Vec2::ZERO : (currLocal - prevLocal);

            _wizards[wizIdx]->setPosition(_wizards[wizIdx]->getPosition() + diff);
        }

        if (_input->didRelease(i)) {
            _grabbedWizards.erase(i);
        }
    }

    // Handle deck bounds and overlapping wizards
    int solverIterations = 3;
    float boundsW = _node->getSize().width;
    float boundsH = _node->getSize().height;
    float minTargetDist = _wizardRadius * 2.0f;
    float minTargetDistSq = minTargetDist * minTargetDist;
    float bellMinDist = _wizardRadius + _bellRadius;
    float bellMinDistSq = bellMinDist * bellMinDist;

    for (int iter = 0; iter < solverIterations; iter++) {

        // First, make sure all wizards are within the screen
        for (auto& w : _wizards) {
            Vec2 pos = w->getPosition();
            pos.x = std::clamp(pos.x, _wizardRadius, boundsW - _wizardRadius);
            pos.y = std::clamp(pos.y, _wizardRadius, boundsH - _wizardRadius);

            // Next, make sure no wizards are inside the bell
            Vec2 diffToBell = pos - _bellPos;
            float distToBellSq = diffToBell.lengthSquared();

            if (distToBellSq < bellMinDistSq) {
                float dist = std::sqrt(distToBellSq);
                // Push outward from the bell center. If perfect overlap, default push down.
                Vec2 normal = (dist > 0.0001f) ? (diffToBell / dist) : Vec2(0, -1);
                float depth = bellMinDist - dist;

                // Pushes the wizard out. The bell has infinite mass and doesn't move.
                pos += normal * depth;
            }

            w->setPosition(pos);
            w->update(dt);
        }
                
        // Next, make sure no wizards are overlapping
        for (size_t i = 0; i < _wizards.size(); i++) {
            for (size_t j = i + 1; j < _wizards.size(); j++) {

                Vec2 p1 = _wizards[i]->getPosition();
                Vec2 p2 = _wizards[j]->getPosition();

                Vec2 diff = p1 - p2;
                float distSq = diff.lengthSquared();

                if (distSq < minTargetDistSq) {
                    float dist = std::sqrt(distSq);
                    // Prevent division by zero if they perfectly overlap
                    Vec2 normal = (dist > 0.0001f) ? (diff / dist) : Vec2(1, 0);

                    float penetration = minTargetDist - dist;

                    // Determine which wizards are currently held by the player
                    bool iGrabbed = false;
                    bool jGrabbed = false;
                    for (const auto& pair : _grabbedWizards) {
                        if (pair.second == i) iGrabbed = true;
                        if (pair.second == j) jGrabbed = true;
                    }

                    // Resolution logic: Grabbed objects have "infinite mass" and cannot be pushed
                    if (iGrabbed && !jGrabbed) {
                        _wizards[j]->setPosition(p2 - normal * penetration);
                    }
                    else if (!iGrabbed && jGrabbed) {
                        _wizards[i]->setPosition(p1 + normal * penetration);
                    }
                    else if (!iGrabbed && !jGrabbed) {
                        // Neither grabbed: split the displacement equally
                        _wizards[i]->setPosition(p1 + normal * (penetration * 0.5f));
                        _wizards[j]->setPosition(p2 - normal * (penetration * 0.5f));
                    }
                    // If BOTH are grabbed, do nothing. Let the player squish them until released.
                }
            }
        }
    }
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

    Vec2 center = Vec2(_node->getSize().width / 2, _node->getSize().height / 2);
    Vec2 pos = center;
    float buffer = _wizardRadius * 1.5f; // Safe distance between wizards

    // Minimum spawn distance from bell
    float safeBellDistSq = (_bellRadius + buffer) * (_bellRadius + buffer);

    // Spiral search to find an empty spot
    bool spotFound = false;
    float angle = 0.0f;
    float dist = 0.0f;
    while (!spotFound) {
        spotFound = true;
        pos = center + Vec2(cos(angle), sin(angle)) * dist;

        // Check against bell
        if (pos.distanceSquared(_bellPos) < safeBellDistSq) {
            spotFound = false;
        }

        for (const auto& w : _wizards) {
            if (w->getPosition().distanceSquared(pos) < (buffer * buffer)) {
                spotFound = false;
                break;
            }
        }
        if (!spotFound) {
            angle += M_PI / 4.0f;  // Rotate 45 degrees
            dist += buffer * 0.2f; // Expand outward
        }
    }

    shared_ptr<Wizard> newWizard = make_shared<Wizard>();
    float randomFrame = rand() % (WizardData::FRAMES-1);
    newWizard->init(_wizardTexture, pos, _wizardRadius, randomFrame);
    _wizards.push_back(newWizard);
    if (newWizard->getNode()) {
        _node->addChild(newWizard->getNode());
    }
}
    
/**
* Removes wizards from the deck at random.
*
* @param num    The number of wizards to remove.
*/
void DeckController::removeWizard(int num, bool flingOff, float volume){
    if(_open){
        shake();
    }
    if (flingOff && _open){
        AudioEngine::get()->play("scream", _screamSFX, false, volume, true);
    }

    
    for(int i = 0; i < num; i++)
    {
        if (_wizards.empty()) return; // Don't remove more wizards than there are

        // Clean up tracking map: erase any touch that is holding the wizard we are deleting
        for (auto it = _grabbedWizards.begin(); it != _grabbedWizards.end(); ) {
            if (it->second == (int)_wizards.size() - 1) {
                it = _grabbedWizards.erase(it); // Erase and move on
                break;
            }
            else {
                ++it;
            }
        }

        // Get wizard from the back of the list
        auto w = _wizards.back();
        _wizards.pop_back();

        if (!_open) {
            // Deck is closed: instant removal, no animation
            if (w->getNode()) {
                w->getNode()->removeFromParent();
            }
        }
        else {
            // Deck is open: move to animation list
            DyingWizard dw;
            dw.wiz = w;
            dw.flinging = flingOff;
            dw.alpha = 1.0f;

            if (flingOff) {
                // Give it a random velocity direction
                float vx = (rand() % 100 - 50) / 10.0f; // -5.0 to 5.0
                float vy = 15.0f + (rand() % 50) / 10.0f; // 15.0 to 20.0
                dw.vel = Vec2(vx, vy);
            }

            _dyingWizards.push_back(dw);
        }
    }
}

#pragma mark Attributes

vector<int> DeckController::getSpellNums(){
    vector<int> nums = {0,0,0,0};
    for (auto& w : _wizards){

        Vec2 pos = w->getPosition();
        bool isLeft = pos.x < _bounds.width;
        bool isRight = pos.x > _screenSize.width - _bounds.width;
        bool isTop = pos.y > _screenSize.height - _bounds.height;
        bool isBottom = pos.y < _bounds.height;

        if (isLeft && isTop) nums[0]++;             // Speed
        else if (isRight && isTop) nums[1]++;       // Wind
        else if (isRight && isBottom) nums[2]++;    // Ice
        else if (isLeft && isBottom) nums[3]++;     // Time

    }
    return nums;
}

void DeckController::ringBell(float volume) {
    if (!_isBellRinging) {
        _isBellRinging = true;
        AudioEngine::get()->play("bell", _bellSFX, false, volume, true);
        _bellFrame = 0.0f;
        _bellNode->setFrame(0);
    }
}

void DeckController::shake(){
    if (!_isShaking){
        _isShaking = true;
    }
}
