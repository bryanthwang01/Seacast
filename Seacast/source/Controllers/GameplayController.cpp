#include "GameplayController.h"
#pragma mark Constructors
GameplayController::GameplayController(){};

void GameplayController::init(Size screenSize) {
    _deckIsOpen = false;
    _screenSize = screenSize;
    
    // TODO: These should read from files
//    _enemys.emplace_back(std::make_shared<Enemy>(Enemy()));
//    _obstacles.emplace_back(std::make_shared<Obstacle>());
    
    // Create the models and controllers
    _playerShip = std::make_shared<PlayerShip>();
    
    _inputController = InputController();
    _inputController.init();
    _audioController = std::make_shared<AudioController>();
    _aiController = std::make_shared<AIController>();
    _physicsController = std::make_shared<PhysicsController>();
    _deckController = std::make_shared<DeckController>(DeckController(_screenSize));
    _deckController->init(_inputController, 5); //TODO: Change to numWizardsStart
    _deckController->setBounds(Size(_screenSize.width/3, _screenSize.height/3));//TODO: Change to json
    
}

void GameplayController::update(float dt) {
    /* Update the PlayerShip */
    // get the velocity and position
    cugl::Vec2 playerVelocity = _playerShip->getVelocity();
    cugl::Vec2 playerPosition = _playerShip->getPosition();
    // update the position
    _playerShip->setPosition(playerPosition + playerVelocity * dt);
    // update the input
    _inputController.update();
    cugl::Vec2 dir = _inputController.getLeftStick().getNormalization();
    // get the speed
    float speed = _deckController->getSpellNums()[0] * 10; // TODO: replace 10 with speedPerWizard
    // set the velocity and angle
    _playerShip->setVelocity(speed * dir);
    _playerShip->setAngle(atan2(dir.y, dir.x) * 180 / M_PI);
    
    /* Update the projectiles */
    for (auto it = _projectiles.begin(); it != _projectiles.end(); ++it)
    {
        // each projectile updates its position
        cugl::Vec2 projectileVelocity = (*it)->getVelocity();
        cugl::Vec2 projectilePosition = (*it)->getPosition();
        (*it)->setPosition(projectilePosition + projectileVelocity * dt);
        // TODO: update the lifetime of projectiles
        // handle possible collision
        // TODO: use _physicsController
    }
    
    /* Update the enemies */
//    for (auto it = _enemys.begin(); it != _enemys.end(); ++it)
//    {
//        // each enemy updates its position
//        cugl::Vec2 enemyVelocity = (*it)->getVelocity();
//        cugl::Vec2 enemyPosition = (*it)->getPosition();
//        (*it)->setPosition(enemyPosition + enemyVelocity * dt);
//        // handle possible collision
//        // TODO: use _physicsController
//        // fire cannonballs
////        if (/*TODO: use _aiController*/)
////        {
////            /* TODO: read mass, radius, velocity of the projectiles from files */
////            std::shared_ptr<Projectile> projectile = std::make_shared<Projectile>(enemyPosition, launchVelocity + enemyVelocity, radius, mass);
////            _projectiles.emplace_back(projectile);
////        }
//    }
    
}

void GameplayController::draw(const shared_ptr<graphics::SpriteBatch>& batch){

    if(_deckIsOpen){
        _deckController->draw(batch);
    }else{
        //Background
            batch->setColor(Color4(1, 174, 223,255));
            batch->fill(Rect(0,0,_screenSize.width,_screenSize.height));
        //TODO: Draw playerShip
        
        //TODO: Draw enemies
        
        //TODO: Draw obstacles
        
        //TODO: Draw projectiles
        
        //TODO: Draw fields
        
        //TODO: Draw Obstacles
    }
}

