#include "GameplayController.h"

void GameplayController::init(cugl::Size size) {
    // Create all controllers
    _inputController = std::make_shared<InputController>();
    _inputController->init();
    _audioController = std::make_shared<AudioController>();
    //_audioController->init();
    _aiController = std::make_shared<AIController>();
    //_aiController->init();
    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(size);
    _deckController = std::make_shared<DeckController>();
    //_deckController->init();
     
     
     
    // Create all models
    // TODO: These should come from files

    // Create 3 wizards
    int TEMPORARY_STARTING_WIZARD_NUM = 3;
    for (int i = 0; i < TEMPORARY_STARTING_WIZARD_NUM; i++) {
        _wizards.emplace_back(std::make_shared<Wizard>());
    }

    createPlayerShip();
}

void GameplayController::createPlayerShip() {
    _playerShip = std::make_shared<PlayerShip>();


    std::shared_ptr<cugl::physics2::PolygonObstacle> body = std::make_shared< cugl::physics2::PolygonObstacle>();
    std::shared_ptr<cugl::scene2::SceneNode> node = std::make_shared< cugl::scene2::SceneNode>();
    _playerShip->init(node, body);

    _physicsController->addObstacle(_playerShip->getBody());
}

void GameplayController::update(float dt) {
    // Update the input
    _inputController->update();

    // TODO: implement win/lose state detection

    /* Update the PlayerShip */
    // Apply a force directly proportional to number of wizards on speed spell
    int num = _deckController->getSpellNums()[0];
    _playerShip->applyForwardForce(num);
    // Apply a rotational force based on joystick direction
    cugl::Vec2 dir = _inputController->getLeftStick().getNormalization();
    _playerShip->applyRotationalForce(dir);

    /* Update the projectiles */
    // TODO: update lifetime
    
    /* Update the enemies */
    // TODO: use aiController to determine its actions
    // TODO: implement projectile spawning

    // TODO: implement new enemy spawning

    // Physics world now automatically handles all object updates and collisions,
    // given forces applied above
    _physicsController->update(dt);
    
}

