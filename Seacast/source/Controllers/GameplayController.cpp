#include "GameplayController.h"
#pragma mark Constructors
GameplayController::GameplayController() {};

// Convert between pixels and Box2D units
#define PHYSICS_SCALE 50

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager>& assets) {
    _shipTexture = assets->get<cugl::graphics::Texture>(" ");
    _oceanTexture = assets->get<cugl::graphics::Texture>(" ");
}

void GameplayController::init(Size screenSize)
{
    _deckIsOpen = false;
    _screenSize = screenSize;
    
    // Create the models and controllers
    _playerShip = std::make_shared<PlayerShip>();
    
    _inputController = InputController();
    _inputController.init();
    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(screenSize);
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(&_inputController, 6);                                          // TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width / 3, _screenSize.height / 2.5)); // TODO: Change to json
    _playerShip = std::make_shared<PlayerShip>();
    Rect bounds = _physicsController->getWorldSize();
    Vec2 pos = Vec2(bounds.getMidX(), bounds.getMidY());
    _playerShip->init(_screenSize, pos, PHYSICS_SCALE);
    _physicsController->addObstacle(_playerShip->getBody());
}

void GameplayController::update(float dt)
{
    // Update the input FIRST so didPress/didRelease/isDown reflect this frame
    _inputController.update();

    // When deck is open, update deck logic (wizard dragging, etc.) using fresh input
    if (_deckIsOpen && _deckController)
    {
        _deckController->preUpdate(dt);
    }


    /* Update the PlayerShip */
    // Apply a force directly proportional to number of wizards on speed spell
    //TODO: change scale
    float num = _deckController->getSpellNums()[0] * 20;
    
    _playerShip->applyForwardForce(num);

    // Apply a rotational force based on joystick direction
    Vec2 dir = _inputController.getLeftStick().getNormalization();
    _playerShip->applyRotationalForce(dir, num);
    
    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(dt);
}

void GameplayController::draw(const shared_ptr<graphics::SpriteBatch> &batch)
{

    if (_deckIsOpen)
    {
        _deckController->draw(batch);
    }
    else
    {
        // Background
        batch->setColor(Color4(1, 174, 223, 255));
        batch->fill(Rect(0, 0, _physicsController->getWorldSize().size.width * PHYSICS_SCALE,  _physicsController->getWorldSize().size.height * PHYSICS_SCALE));

        // Draw player ship as a simple rectangle for now
        if (_playerShip)
        {
            _playerShip->draw(batch, _screenSize);
        }

        // TODO: Draw enemies
        // TODO: Draw obstacles
        // TODO: Draw projectiles
        // TODO: Draw fields
    }
}

void GameplayController::postUpdate(float dt) {
    _playerShip->update(dt);
    
}

Vec2 GameplayController::getPlayerPos() {
    return _playerShip->getPosition();
}
       
