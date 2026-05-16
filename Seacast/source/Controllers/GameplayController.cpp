#include "GameplayController.h"
#include <cmath>
#include <cstdlib>
#include <cugl/audio/CUAudioEngine.h>
#include <cugl/audio/CUAudioQueue.h>

namespace
{

    using namespace cugl;
using namespace audio;

    /**
     * Physics world is Rect(Vec2::ZERO, worldSize) — same as PhysicsController::init.
     * addObstacle asserts inBounds(body center); inset keeps centers inside by a margin.
     */
    static Vec2 clampSpawnToWorld(const Vec2 &p, const Size &worldSize, float inset)
    {
        if (worldSize.width <= 0 || worldSize.height <= 0)
        {
            return Vec2::ZERO;
        }
        float minX = inset;
        float maxX = worldSize.width - inset;
        float minY = inset;
        float maxY = worldSize.height - inset;
        if (minX > maxX || minY > maxY)
        {
            return Vec2(worldSize.width * 0.5f, worldSize.height * 0.5f);
        }
        return Vec2(std::fmin(std::fmax(p.x, minX), maxX), std::fmin(std::fmax(p.y, minY), maxY));
    }

    // Must match Field.cpp WAVE w and h (ellipse semi-axes in physics units).
    static constexpr float kIncomingWaveFieldExtent = 4.0f;
    static constexpr float kIncomingWaveEdgeInset = kIncomingWaveFieldExtent + 2.0f;

    /** Straight-line wave speed */
    static constexpr float kIncomingWaveSpeed = 6.5f;
    static constexpr float kIncomingWaveMagnitude = 12.0f;
    static constexpr float kIncomingWaveTestInterval = 9.0f;

    /** chance to spawn a swimming-wizard pickup when the player ship is hit */
    static constexpr int kSwimWizardSpawnOnHitPercent = 50;

    /** Wind spell cooldown duration in seconds */
    static constexpr float kWindCooldownDuration = 3.0f;

} // namespace

#pragma mark Constructors
GameplayController::GameplayController() {}

void GameplayController::loadAssets(const std::shared_ptr<cugl::AssetManager> &assets)
{
    _assets = assets;
    _oceanTexture = assets->get<cugl::graphics::Texture>("horizon");
    _oceanCardTexture = assets->get<cugl::graphics::Texture>("ocean card");
    _shadowTexture = assets->get<cugl::graphics::Texture>("shadow");
    _shipTexture = assets->get<cugl::graphics::Texture>("ship");
    _playerShipTexture = assets->get<cugl::graphics::Texture>("player ship");
    _basicEnemyTexture = assets->get<cugl::graphics::Texture>("enemy ship");
    _rowboatEnemyTexture = assets->get<cugl::graphics::Texture>("bomb ship");
    _eagleTexture = assets->get<cugl::graphics::Texture>("eagle");
    _forceFieldTexture = assets->get<cugl::graphics::Texture>("force field");
    _incomingWaveTexture = assets->get<cugl::graphics::Texture>("huge wave");
    _iceFieldTexture = assets->get<cugl::graphics::Texture>("iceberg");
    _iceDeathTexture = assets->get<cugl::graphics::Texture>("iceberg death");
    _deckWizardTexture = assets->get<cugl::graphics::Texture>("deck wizard");
    _deckTexture = assets->get<cugl::graphics::Texture>("deck");
    _deckTopTexture = assets->get<cugl::graphics::Texture>("deck top");
    _swimmingWizardTexture = assets->get<cugl::graphics::Texture>("swimming wizard");
    _obstacleTexture = assets->get<cugl::graphics::Texture>("obstacle");
    _cannonballTexture = assets->get<cugl::graphics::Texture>("cannonball");
    _indicatorTexture = assets->get<cugl::graphics::Texture>("enemy indicator");
    _bellTexture = assets->get<cugl::graphics::Texture>("bell");
    _explosionTexture = assets->get<cugl::graphics::Texture>("explosion");
    _playerDeath = assets->get<cugl::graphics::Texture>("player death");


    _joystickInside = assets->get<cugl::graphics::Texture>("joystick_inside");
    _joystickOutside = assets->get<cugl::graphics::Texture>("joystick_outside");
    
    _buffer.push_back(assets->get<Sound>("game track 1"));
    _buffer.push_back(assets->get<Sound>("game track 2"));
    
    _splooshSFX = assets->get<Sound>("sploosh");
    _yaySFX = assets->get<Sound>("yay");
    _cawSFX = assets->get<Sound>("caw");
}

void GameplayController::loadLevel(const std::shared_ptr<cugl::JsonValue> &level)
{
    _obstaclePositions.clear();
    _enemySpawnPositions.clear();
    _borderPositions.clear();

    auto layer = level->get("layers")->get(0);

    int mapHeight = layer->getInt("height");
    int mapWidth = layer->getInt("width");
    std::vector<int> map = layer->get("data")->asIntArray();

    // level->get("tilesets")->get("tiles")->get("0")->getString("type");

    // Used to turn grid coords into physics coords
    // Each tile should be 5x5 meters
    float scaleFactor = 5.0f;

    _worldSize = Size(scaleFactor * mapWidth, scaleFactor * mapHeight);

    // 0: Rock
    // 1: Player_Spawn
    // 2: Enemy_Spawn
    // 3: World_Border
    // 4: Blank

    // float physicsWidth = _screenSize.width / PHYSICS_SCALE;
    // float physicsHeight = _screenSize.height / PHYSICS_SCALE;
    // float scaleX = physicsWidth / (float)mapWidth;
    // float scaleY = physicsHeight / (float)mapHeight;

    //_worldSize = Size(physicsWidth, physicsHeight);

    for (int i = 0; i < mapHeight; i++)
    {
        for (int j = 0; j < mapWidth; j++)
        {

            // Each object will spawn in a multiple of 5 from (0, 0)
            cugl::Vec2 position = cugl::Vec2(j, mapHeight - 1 - i);
            position.scale(scaleFactor);
            switch (map[i * mapWidth + j] - 1)
            {
            case 0: // 0: Rock
                _obstaclePositions.emplace_back(position);
                break;
            case 1: // 1: Player_Spawn
                _playerSpawnPosition = position; // Should only be one of these
                break;
            case 2: // 2: Enemy_Spawn
                _enemySpawnPositions.emplace_back(position);
                break;
            case 3: // 3: World_Border
                // These are ignored for now
                _borderPositions.emplace_back(position);
                break;
            default:
                break;
            }
        }
    }
}

void GameplayController::loadWaveData(const std::shared_ptr<cugl::JsonValue> &wave, int waveIdx)
{
    _enemyQueue.clear();
    if (wave == nullptr || !wave->has("waves")) {
        //CULog("GameplayController::loadWaveData: invalid wave or missing 'waves' key");
        return;
    }
    _waveData = wave;
    const std::shared_ptr<cugl::JsonValue> wavesArray = wave->get("waves");
 
    if (waveIdx >= wavesArray->size() || waveIdx < 0) {
        //CULog("GameplayController::loadWaveData: waveIdx %d out of bounds", waveIdx);
        return;
    }
 
    _wave = waveIdx;
 
    const std::shared_ptr<cugl::JsonValue> currWaveData = wavesArray->get(waveIdx);
 
    for (int j = 0; j < currWaveData->size(); j++) {
        std::shared_ptr<cugl::JsonValue> spawnParams = currWaveData->get(j);
        std::string typeStr = spawnParams->getString("type");
 
        Enemy::Type type;
        std::shared_ptr<cugl::graphics::Texture> tex;
 
        if (typeStr == "Basic" || typeStr == "basic") {
            type = Enemy::BASIC;
            tex = _basicEnemyTexture;
        } else if (typeStr == "RowBoat" || typeStr == "rowboat") {
            type = Enemy::ROWBOAT;
            tex = _rowboatEnemyTexture;
        } else if (typeStr == "Eagle" || typeStr == "eagle") {
            type = Enemy::EAGLE;
            tex = _eagleTexture ? _eagleTexture : _basicEnemyTexture;
        } else if (typeStr == "Shark" || typeStr == "shark") {
            type = Enemy::SHARK;
            tex = _basicEnemyTexture;
        } else {
            // Unknown type: default to BASIC as a safe fallback
            //CULog("GameplayController::loadWaveData: unknown enemy type '%s', defaulting to BASIC", typeStr.c_str());
            type = Enemy::BASIC;
            tex = _basicEnemyTexture;
        }
 
        std::shared_ptr<Enemy> enemy = std::make_shared<Enemy>();
        enemy->init(type, _screenSize, PHYSICS_SCALE, tex, _shadowTexture, _explosionTexture);
 
        if (type == Enemy::ROWBOAT) {
            enemy->setMoveSpeed(EnemyData::MOVE_SPEED_ROWBOAT);
        } else if (type == Enemy::EAGLE) {
            enemy->setMoveSpeed(EnemyData::MOVE_SPEED_EAGLE);
        } else if (type == Enemy::SHARK) {
            enemy->setMoveSpeed(EnemyData::MOVE_SPEED_SHARK);
        } else {
            enemy->setMoveSpeed(EnemyData::MOVE_SPEED_BASIC);
            enemy->setShootCooldown(EnemyData::SHOOT_COOLDOWN_BASIC);
        }
 
        _enemyQueue.push_back(enemy);
    }
}

void GameplayController::init(cugl::Size screenSize, const std::shared_ptr<cugl::scene2::SceneNode> &worldNode,
                              const std::shared_ptr<cugl::scene2::SceneNode> &HUDNode)
{
    _screenSize = screenSize;
    _safeArea = Size(500, 500);
    _joystickOuterSize = _screenSize.height * 0.3f;
    _joystickInnerSize = _joystickOuterSize / 3.0f;
    setWorldNode(worldNode);
    setHUDNode(HUDNode);
    reset();
}

void GameplayController::reset()
{
    
    AudioEngine::get()->getMusicQueue()->clear(1.0f);
    _deckIsOpen = false;
    transitionState = 0;
    transitionRate = 2;
    _wave = 0;
    _spawnTimer = 5;
    _incomingWaveTimer = 0.0f;
    _incomingWaveNextFromLeft = true;
    _icebergMaxCooldown = ObstacleData::ICEBERG_MAX_COOLDOWN;
    _icebergCooldown = _icebergMaxCooldown;
    _windMaxCooldown = FieldData::WIND_MAX_COOLDOWN;
    _windCooldown = _windMaxCooldown; // Wind spell starts ready
    _forceCast = false;
    _iceCast = false;
    _wizardRescued = false;
    _bellCooldown = 0.0f;
    _elapsedTime = 0.0f;
    _enemiesKilled = 0;
    _forcesPushed = 0;
    _iceBergsSpawned = 0;

    // Clear all storage
    _hud->removeAllChildren();
    _obstacles.clear();
    _enemies.clear();
    _projectiles.clear();
    _fields.clear();
    _pendingIcebergs.clear();
    _oceanCards.clear();
    _indicators.clear();

    // Clear all controllers
    if (_inputController)
        _inputController->dispose();
    if (_deckController)
    {
        _deckController->dispose();
        if (_deckController->getNode())
        {
            _deckController->getNode()->removeFromParent();
        }
    }
    if (_physicsController)
        _physicsController->dispose();

    // Clear layered world content so reset can rebuild (pause / restart)
    if (_backgroundLayer)
        _backgroundLayer->removeAllChildren();
    if (_inWaterLayer)
        _inWaterLayer->removeAllChildren();
    if (_aboveWaterLayer)
        _aboveWaterLayer->removeAllChildren();
    if (_topLayer)
        _topLayer->removeAllChildren();

    // Create new controllers

    _physicsController = std::make_shared<PhysicsController>();
    _physicsController->init(_worldSize, _assets);

    _aiController = std::make_shared<AIController>();

    _inputController = std::make_shared<InputController>();
    _inputController->init(_screenSize, _joystickOuterSize / 2);

    _deckController = std::make_shared<DeckController>();
    _deckController->init(_screenSize, _inputController, 6, _assets);
    _deckController->preUpdate(0);
    _hud->addChild(_deckController->getNode());
    if (_deckController->getNode()) { // This starts off as closed
        _deckController->getNode()->setVisible(false);
        _deckController->getNode()->setColor(Color4(255, 255, 255, 0));
    }
    
    // This will eventually be removed
    if (_backgroundLayer && _oceanTexture)
    {
        auto oceanNode = scene2::SpriteNode::allocWithSheet(_oceanTexture, 1, 1);
        oceanNode->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
        float sx = _worldSize.width * PHYSICS_SCALE / (float)_oceanTexture->getWidth();
        float sy = _worldSize.height * PHYSICS_SCALE / (float)_oceanTexture->getHeight();
        oceanNode->setScale(sx, sy);
        oceanNode->setPosition(Vec2::ZERO);
        _backgroundLayer->addChild(oceanNode);
    }

    initializeOceanCards();
}

void GameplayController::initializeOceanCards()
{
    Vec2 playerPos = _playerSpawnPosition * PHYSICS_SCALE;                                            // Player ship position in pzels from bottom left corner
    Vec2 screenBottomLeft(playerPos.x - _screenSize.width / 2, playerPos.y - _screenSize.height / 2); // Corner of screen is ship position minus half of screen dim
    float horizonPercent = 0.0;                                                                       // Horizon should take up top x% of screen for the horizon
    float cardPercent = 0.15;                                                                          // New card row each x% of the screen height
    float cardHeightPercent = 0.35;                                                                   // Height of each card (ensures texture overlap)

    // Scale factor to ensure cards are correct size
    float scale = _screenSize.height * cardHeightPercent / _oceanCardTexture->getHeight();
    float cardWidth = _oceanCardTexture->getWidth() * scale;
    float cardHeight = _oceanCardTexture->getHeight() * scale;

    //// Target values for grid size
    //float targetWidth = _screenSize.width + 2 * cardWidth; // Fill the screen, with some buffer space
    //float targetHeight = _screenSize.height + cardHeight;

    //// This represents the top of the game screen curently un-represented by an ocean card
    //float currHeight = -(cardHeight / 2); // Start half a card below bottom of screen
    //// This represents the furthest right point of the row curently un-represented by an ocean card
    //float currWidth = 0;
    //while (currHeight < targetHeight)
    //{
    //    // Each row should now be offset by a random value
    //    // Generate a random float between 0 and cardWidth to shift the entire row left.
    //    float rowOffset = static_cast<float>(std::rand() % static_cast<int>(cardWidth));
    //    currWidth = -rowOffset;

    //    while (currWidth < targetWidth)
    //    {

    //        // Initialize and add this tile
    //        auto oceanCard = scene2::PolygonNode::allocWithTexture(_oceanCardTexture);
    //        oceanCard->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
    //        oceanCard->setScale(scale);
    //        oceanCard->setPosition(screenBottomLeft.x + currWidth, screenBottomLeft.y + currHeight);
    //        _inWaterLayer->addChild(oceanCard);
    //        OceanCard card;
    //        card.node = oceanCard;
    //        // Tuple values are amplitude, frequency, current phase
    //        card.sineParams = std::make_tuple(10, 2, currHeight); // Hard-coded values (for now)
    //        card.yValue = screenBottomLeft.y + currHeight;

    //        // Lower tiles rendered first
    //        // Also note the flat added rate to ensure player ship visibility
    //        card.node->setPriority(card.yValue + _screenSize.height * 0.2);

    //        _oceanCards.push_back(card);

    //        currWidth += cardWidth;
    //    }
    //    currHeight += _screenSize.height * cardPercent;
    //}
    //_oceanGridHeight = currHeight + cardHeight / 2; // Incorporate initial offset
    //_oceanGridWidth = currWidth;

    // Discrete number of cells calculated now
    int numCols = std::ceil(_screenSize.width / cardWidth) + 2;
    float rowSpacing = _screenSize.height * cardPercent;
    int numRows = std::ceil(_screenSize.height / rowSpacing) + 2;

    _oceanGridWidth = numCols * cardWidth;
    _oceanGridHeight = numRows * rowSpacing;

    for (int r = 0; r < numRows; ++r)
    {
        // This represents the top of the game screen curently un-represented by an ocean card
        float currHeight = -(cardHeight / 2.0f) + (r * rowSpacing);

        // Generate a random float between 0 and cardWidth to shift the entire row left
        float rowOffset = static_cast<float>(std::rand() % static_cast<int>(cardWidth));

        for (int c = 0; c < numCols; ++c)
        {
            // This represents the furthest right point of the row curently un-represented by an ocean card
            float currWidth = -cardWidth - rowOffset + (c * cardWidth);

            auto oceanCard = scene2::PolygonNode::allocWithTexture(_oceanCardTexture);
            oceanCard->setAnchor(Vec2::ANCHOR_BOTTOM_LEFT);
            oceanCard->setScale(scale);
            oceanCard->setPosition(screenBottomLeft.x + currWidth, screenBottomLeft.y + currHeight);
            _inWaterLayer->addChild(oceanCard);

            OceanCard card;
            card.node = oceanCard;
            card.sineParams = std::make_tuple(10.0f, 2.0f, currHeight); // Amp, Freq, Base Y
            card.yValue = screenBottomLeft.y + currHeight;

            card.node->setPriority(card.yValue + _screenSize.height * 0.2f);
            _oceanCards.push_back(card);
        }
    }
}

void GameplayController::startGameplay()
{
    // Initialize player ship
    cugl::Rect bounds = _physicsController->getWorldSize();

    _playerShip = std::make_shared<PlayerShip>();
    _playerShip->init(_screenSize, PHYSICS_SCALE, _playerShipTexture, _shadowTexture, _playerDeath);

    _physicsController->addObstacle(_playerShip);
    _playerShip->spawn(_playerSpawnPosition, Vec2::ZERO);

    if (_inWaterLayer && _playerShip->getNode())
    {
        auto node = _playerShip->getNode();
        node->setPriority(node->getPositionY());
        _inWaterLayer->addChild(node);
    }

    // DEBUG: spawn a test eagle near the player
    //if (_eagleTexture) {
    //    std::shared_ptr<Enemy> testEagle = std::make_shared<Enemy>();
    //    testEagle->init(Enemy::EAGLE, _screenSize, PHYSICS_SCALE, _eagleTexture, _shadowTexture, _explosionTexture);
    //    testEagle->setMoveSpeed(EnemyData::MOVE_SPEED_EAGLE);
    //    Vec2 eagleSpawnPos = _playerSpawnPosition + Vec2(5.0f, 0.0f);
    //    testEagle->spawn(eagleSpawnPos, Vec2::ZERO);
    //    _physicsController->addObstacle(testEagle);
    //    _enemies.push_back(testEagle);
    //    if (_aboveWaterLayer && testEagle->getNode()) {
    //        auto node = testEagle->getNode();
    //        node->setPriority(node->getPositionY());
    //        _aboveWaterLayer->addChild(node);
    //    }
    //}

    // Initialize all obstacles
    for (int i = 0; i < _obstaclePositions.size(); i++)
    {
        std::printf("Obstacle");
        std::shared_ptr<Obstacle> obstacle = std::make_shared<Obstacle>();
        obstacle->init(Obstacle::ROCK, _screenSize, PHYSICS_SCALE, _obstacleTexture, _shadowTexture, _iceDeathTexture);
        obstacle->spawn(_obstaclePositions[i]);
        _obstacles.emplace_back(obstacle);
        _physicsController->addObstacle(obstacle);
        if (_inWaterLayer && obstacle->getNode())
        {
            auto node = obstacle->getNode();
            node->setPriority(node->getPositionY());
            _inWaterLayer->addChild(node);
        }
    }

    // Initialize spawn points
    _spawnPoints.clear();
    for (int i = 0; i < _enemySpawnPositions.size(); i++) {
        EnemySpawnPoint pt;
        pt.pos = _enemySpawnPositions[i];
        pt.cooldown = 0.0f;
        pt.active = false;
        _spawnPoints.push_back(pt);
    }
}

void GameplayController::update(float dt)
{
    // Don't just return if player has no wizards - this needs to initiate game over!
    if (_inputController == nullptr || _deckController == nullptr || _physicsController == nullptr || _aiController == nullptr)
        return;

    if (getGameState() != 0) return; // No updates if game is won/lost
    
    if (!_playerShip->isDying() && _deckController->getWizardsNum() == 0){
        _playerShip->beginDying();
    }
        
    //Update sound
    if (AudioEngine::get()->getMusicQueue()->getPending() < 2){
        queueMusic();
    }
    
    if (_playerShip->isAlive()){
        _elapsedTime += dt;
        
        // Open or close deck
        if (_inputController->didDoubleTap())
        {
            if (inSafeArea(_inputController->getDoubleTapPos()) && !_deckIsOpen)
            { // ocean scene
                _deckIsOpen = true;
                _deckController->setOpen(true);
            }
            else if (_deckIsOpen)
            { // deck scene
                _deckIsOpen = false;
                _deckController->setOpen(false);
            }
        }
        // Get player spell info
        std::vector<int> spells = _deckController->getSpellNums();
        //float num = static_cast<float>(spells[0]) * 8.0f;
        // First wizard adds 8 power, then 4, then 2, then remaining are 1
        float num = diminishingPowerCalculator(spells[0], 10.0f, 0.7f, 0.125f);
        int numWind = spells[1];
        int numIce = spells[2];
        int numTime = spells[3];
        
        updateMaxCooldowns();
        
        if (numWind > 0){
            _windCooldown -= dt;
        }else{
            _windCooldown = _windMaxCooldown;
        }
        _windCooldown = _windCooldown < 0 ? 0 : _windCooldown;
        
        if (numIce > 0){
            _icebergCooldown -= dt;
        }else{
            _icebergCooldown = _icebergMaxCooldown;
        }
        _icebergCooldown = _icebergCooldown < 0 ? 0 : _icebergCooldown;
        
        
        float timeScale = 1.0f;
        if (numTime > 0)
            timeScale = 1.0f / (1.0f + 0.5f * static_cast<float>(numTime));
        float simDt = dt * timeScale;
        
        // Detect incoming threats (only if in the deck)
        if (_deckIsOpen) {
            updateThreatDetection(simDt);
        }
        
        // Spawn new enemies (if possible)
        if (!_enemyQueue.empty()) {
            cugl::Vec2 playerPos = _playerShip->getPosition();
            float safeSpawnDistance = 15.0f; // Physics units outside camera view
            
            for (auto& sp : _spawnPoints) {
                // For each spawn point: if inactive but player is far away, reset and activate
                // If active but player too close, deactivate
                // Else, if cooldown at zero spawn an enemy here
                // Else, decrement cooldown
                
                float distSq = (sp.pos - playerPos).lengthSquared();
                bool tooClose = (distSq < safeSpawnDistance * safeSpawnDistance);
                
                if (!sp.active) {
                    if (!tooClose) {
                        sp.active = true;
                        sp.cooldown = _spawnTimer;
                    }
                }
                else if (tooClose) {
                    sp.active = false;
                    sp.cooldown = _spawnTimer;
                }
                else {
                    // By this point, we are looking at spawn points which are sufficiently far from the player
                    sp.cooldown = std::max(0.0f, sp.cooldown - simDt); // Decrement to 0
                    
                    if (sp.cooldown <= 0 && !_enemyQueue.empty()) {
                        // Pop the next enemy from the back of the queue
                        std::shared_ptr<Enemy> nextEnemy = _enemyQueue.back();
                        _enemyQueue.pop_back();
                        
                        // Spawn this enemy, add it to game storage
                        nextEnemy->spawn(sp.pos, cugl::Vec2::ZERO);
                        _physicsController->addObstacle(nextEnemy);
                        _enemies.push_back(nextEnemy);
                        if (_inWaterLayer && nextEnemy->getNode()) {
                            auto node = nextEnemy->getNode();
                            node->setPriority(node->getPositionY());
                            _inWaterLayer->addChild(node);
                        }
                        else {
                            if (_inWaterLayer && nextEnemy->getNode()) {
                                auto node = nextEnemy->getNode();
                                node->setPriority(node->getPositionY());
                                _inWaterLayer->addChild(node);
                            }
                        }
                        
                        // Reset spawn point cooldown
                        sp.cooldown = _spawnTimer;
                    }
                }
            }
        }
        
        // Apply force on player ship
        _playerShip->applyForwardForce(num);
        
        // Delete dead projectiles
        for (auto it = _projectiles.begin(); it != _projectiles.end();)
        {
            auto &proj = *it;
            if (proj->isDead())
            {
                _physicsController->removeObstacle(proj);
                if (proj->getNode())
                {
                    proj->getNode()->removeFromParent();
                }
                it = _projectiles.erase(it);
            }
            else
            {
                ++it;
            }
        }
        
        // Delete dead enemies, update alive ones
        for (auto it = _enemies.begin(); it != _enemies.end();)
        {
            auto &enemy = *it;
            if (enemy->isDead())
            {
                Enemy::Type et = enemy->getType();
                if (et == Enemy::BASIC || et == Enemy::SHARK)
                {
                    spawnSwimmingWizard(enemy->getPosition(), Vec2::ZERO);
                    AudioEngine::get()->play("sploosh", _splooshSFX, false, _sfxVolume, true);
                }
                _aiController->removeEnemy(enemy.get());
                _physicsController->removeObstacle(enemy);
                if (enemy->getNode())
                {
                    enemy->getNode()->removeFromParent();
                }
                it = _enemies.erase(it);
            }
            else
            {
                if (enemy->isAlive())
                {
                    if (enemy->getType() == Enemy::EAGLE)
                    {
                        bool grabbed = _aiController->updateEagle(enemy, _playerShip, simDt);
                        if (grabbed)
                        {
                            AudioEngine::get()->play("caw", _cawSFX, false, _sfxVolume, true);
                            _deckController->removeWizard(1, false, _sfxVolume);
                            CULog("Eagle stole a wizard!");
                        }
                    }
                    else
                    {
                        _aiController->updateEnemy(enemy, _playerShip, _obstacles, _enemies, simDt);
                        if (_aiController->shouldShoot(enemy, _playerShip))
                        {
                            spawnEnemyProjectile(enemy, _playerShip);
                        }
                    }
                }
                ++it;
            }
        }
        
        // If no more enemies are alive AND no more are waiting to spawn, next wave
        if (_enemyQueue.empty() && _enemies.empty())
        {
            _wave++; // Increment your actual tracker
            
            if (_wave >= _waveData->get("waves")->size()) {
                // VICTORY STATE HERE
                CULog("All waves complete. Victory!");
                // e.g., setGameState(VICTORY);
            }
            else {
                // Load the next wave
                loadWaveData(_waveData, _wave);
            }
        }
        
        // Delete dead fields, update alive ones
        for (auto it = _fields.begin(); it != _fields.end();)
        {
            auto &field = *it;
            if (field->isDestroyed())
            {
                _physicsController->removeObstacle(field);
                if (field->getNode())
                {
                    field->getNode()->removeFromParent();
                }
                it = _fields.erase(it);
            }
            else
            {
                field->exertForces();
                ++it;
            }
        }
        
        // Delete dead obstacles
        for (auto it = _obstacles.begin(); it != _obstacles.end();)
        {
            auto &obs = *it;
            if (obs->isDead())
            {
                _physicsController->removeObstacle(obs);
                if (obs->getNode())
                {
                    obs->getNode()->removeFromParent();
                }
                it = _obstacles.erase(it);
            }
            else
            {
                ++it;
            }
        }
        
        // Update ocean card movement logic
        for (auto &card : _oceanCards)
        {
            tuple<float, float, float> &values = card.sineParams;
            float &phase = get<2>(values);
            phase += simDt * get<1>(values);
            while (phase > 2 * M_PI)
                phase -= 2 * M_PI; // Ensure phase within range
        }
        
        // Spawn pending icebergs whose timers have elapsed
        for (auto it = _pendingIcebergs.begin(); it != _pendingIcebergs.end();)
        {
            it->timer -= simDt;
            if (it->timer <= 0.0f)
            {
                spawnIceberg(it->position);
                it = _pendingIcebergs.erase(it);
            }
            else
            {
                ++it;
            }
        }
        
        //incoming waves
        if (!_deckIsOpen && _playerShip && _wave > 2) // Only have waves after wave 3
        {
            _incomingWaveTimer += simDt;
            if (_incomingWaveTimer >= kIncomingWaveTestInterval)
            {
                _incomingWaveTimer = 0.0f;
                spawnIncomingWaterWave(_incomingWaveNextFromLeft);
                _incomingWaveNextFromLeft = !_incomingWaveNextFromLeft;
            }
        }
        
        // Update physics controller viewable boundary
        cugl::Vec2 cameraTargetPixel = (_screenSize / 2.0f - _world->getPosition()) / _world->getScaleX();
        float visibleWidth = (_screenSize.width / _world->getScaleX()) / PHYSICS_SCALE;
        float visibleHeight = (_screenSize.height / _world->getScaleX()) / PHYSICS_SCALE;
        float buffer = 5.0f;
        cugl::Rect visiblePhysicsBounds(
                                        (cameraTargetPixel.x / PHYSICS_SCALE) - (visibleWidth / 2.0f) - buffer,
                                        (cameraTargetPixel.y / PHYSICS_SCALE) - (visibleHeight / 2.0f) - buffer,
                                        visibleWidth + (buffer * 2.0f),
                                        visibleHeight + (buffer * 2.0f)
                                        );
        _physicsController->setVisibleBounds(visiblePhysicsBounds);
        
        // Update physics world, get collision reports
        _physicsController->updateSFXVolume(_sfxVolume);
        vector<std::shared_ptr<cugl::physics2::PolygonObstacle>> toAdd = _physicsController->update(simDt);
        
        
        if (_playerShip->wasHit())
        {
            //CULog("hit");
            Vec2 src;
            bool spawnSwimming = false; // Whether or not the removed wizard becomes a swimming wizard
            
            if (_playerShip->consumePendingHitSource(src))
            {
                Vec2 p = _playerShip->getPosition();
                Vec2 away = p - src;
                if (away.lengthSquared() < 1e-4f)
                {
                    away.set(1.0f, 0.0f);
                }
                else
                {
                    away.normalize();
                }
                if ((std::rand() % 100) < kSwimWizardSpawnOnHitPercent)
                {
                    //CULog("spawn wiz!");
                    spawnSwimmingWizard(p + away * 5.0f, away * 10.0f);
                    AudioEngine::get()->play("sploosh", _splooshSFX, false, _sfxVolume, true);
                    spawnSwimming = true;
                }
            }
            
            _deckController->removeWizard(1, spawnSwimming, _sfxVolume);
            _playerShip->resetHit();
        }
        
        // Do collision resolutions (add things)
        for (auto it = toAdd.begin(); it != toAdd.end();)
        {
            switch ((*it)->getFilterData().categoryBits)
            {
                case PhysicsController::CollisionCategory::ENEMY:
                    //_enemies.push_back(std::dynamic_pointer_cast<Enemy>(*it));
                    break;
                case PhysicsController::CollisionCategory::FIELD:
                    break;
                case PhysicsController::CollisionCategory::OBSTACLE:
                    break;
                case PhysicsController::CollisionCategory::PROJECTILE:
                    break;
                default:
                    break;
            }
            it++;
        }
        
        // Test for game over states
        
        // Get player input
        _inputController->update();
        
        // Get button presses (if needed)
        
        // Update transition state value (move it toward 0 or 1 based on whether deck should be open or not)
        if (_deckIsOpen)
        {
            if (transitionState < 1.0f)
            {
                transitionState += transitionRate * dt;
                if (transitionState > 1.0f)
                    transitionState = 1.0f;
            }
        }
        else
        {
            if (transitionState > 0.0f)
            {
                transitionState -= transitionRate * dt;
                if (transitionState < 0.0f)
                    transitionState = 0.0f;
            }
        }
        
        float maxZoom = 4.0f;                                           // Max zoom intensity in transition
        float currentScale = 1.0f + (maxZoom - 1.0f) * transitionState; // Current zoom
        updateCamera(currentScale); // Update the camera (follow player ship, stay within world bounds)
        
        // Manage deck visibility
        if (_deckController->getNode())
        {
            _deckController->getNode()->setVisible(transitionState > 0.0f && _deckIsOpen);
            // Fade in the deck as we zoom
            _deckController->getNode()->setColor(Color4(255, 255, 255, (Uint8)(255 * transitionState)));
        }
        
        // If fully on deck state, then only update deck stuff
        if (transitionState >= 1.0f)
        {
            _deckController->preUpdate(dt);
            //return;
        }
        
        // If we are anywhere between 0.0 and 1.0, a transition is happening: block all ocean interactions
        if (transitionState > 0.0f && transitionState < 1.0f)
        {
            //return;
            postUpdate(dt); // Only visual updates
            return;
        }
        
        // All ocean player inputs here
        // Apply a rotational force based on joystick direction
        Vec2 dir = _inputController->getLeftStick().getNormalization();
        _playerShip->applyRotationalForce(dir, num *1.2f);
        
        /* Wind spell: swipe on ocean spawns a moving wind field
         *
         * Important: joystick drags also end with a release, which can look like
         * a swipe. Ignore swipes that start inside the left-joystick region.
         */
        if (numWind > 0 && _windCooldown <= 0.0f && _inputController->didSwipe())
        {
            Vec2 swipe = _inputController->getSwipeDelta();
            Vec2 tap = _inputController->getTapPos();
            if (tap.x <= _screenSize.width * 0.3f && tap.y >= _screenSize.height * 0.5f)
            {
                //CULog("Wind swipe ignored (joystick drag): tap=(%f,%f) swipe=(%f,%f)",tap.x, tap.y, swipe.x, swipe.y);
            }
            else
            {
                //CULog("Wind swipe detected: numWind=%d swipe=(%f,%f) swipeLen2=%f",numWind, swipe.x, swipe.y, swipe.lengthSquared());
                if (swipe.lengthSquared() > 1.0f)
                {
                    swipe.normalize();
                    // Convert screen Y-down swipe to physics Y-up direction
                    swipe.y = -swipe.y;
                    
                    auto field = std::make_shared<Field>();
                    int windFrame = numWind - 1;
                    if (windFrame < 0)
                    {
                        windFrame = 0;
                    }
                    if (windFrame > 3)
                    {
                        windFrame = 3;
                    }
                    bool windOk = false;
                    if (_forceFieldTexture != nullptr)
                    {
                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _forceFieldTexture, _shadowTexture, 1, 1, windFrame);
                    }
                    else
                    {
                        windOk = field->init(Field::Type::WIND, _screenSize, PHYSICS_SCALE, _shipTexture, _shadowTexture);
                    }
                    if (windOk)
                    {
                        Vec2 origin = _playerShip->getPosition();
                        //float speed = 5.0f + 4.0f * static_cast<float>(numWind - 1);
                        float speed = diminishingPowerCalculator(numWind, 5.0f, 0.8f, 0.4f);
                        float lifetime = numWind*3.0f;
                        //float magnitude = 10.0f * static_cast<float>(numWind);
                        float magnitude = diminishingPowerCalculator(numWind, 10.0f, 0.8f, 0.4f);
                        
                        Vec2 pos = origin + swipe;
                        Vec2 vel = swipe * speed;
                        float angle = atan2(vel.y, vel.x);
                        field->spawn(pos, vel, magnitude, lifetime, angle);
                        
                        _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
                        _fields.push_back(field);
                        
                        if (_topLayer && field->getNode())
                        {
                            _topLayer->addChild(field->getNode());
                        }
                        
                        // Reset wind cooldown after successful spawn
                        _windCooldown = _windMaxCooldown;
                        _forceCast = true;
                        _forcesPushed++;
                    }
                }
            }
        }
        
        // Player tap
        
        if (_inputController->didTap())
        {
            Vec2 tap = _inputController->getTapPos();
            // cannot place too close to the ship (middle box of screen)
            
            const bool rescued = tryRescueSwimmingWizardWithTap(tap);
            if (!rescued && numIce > 0 && !inSafeArea(tap))
            {
                //bool ignoreTap = (tap.x <= _screenSize.width * 0.3f && tap.y >= _screenSize.height * 0.5f); // ignore if in the joystick area
                bool ignoreTap = false;
                if (!ignoreTap && _icebergCooldown <= 0.0f)
                {
                    _icebergCooldown = _icebergMaxCooldown;
                    Vec2 tapW = tap;
                    tapW.y = _screenSize.height - tapW.y;
                    
                    //Vec2 screenCenter(_screenSize.width / 2.0f, _screenSize.height / 2.0f);
                    //Vec2 offsetFromCenter = tapW - screenCenter;
                    //Vec2 tapWorld = _playerShip->getPosition() + (offsetFromCenter / PHYSICS_SCALE / currentScale);
                    float currentScale = _world->getScaleX();
                    Vec2 worldPos = _world->getPosition();
                    Vec2 tapWorld = (tapW - worldPos) / (PHYSICS_SCALE * currentScale);
                    
                    float delayBetween = 0.15f;
                    PendingIceberg p;
                    p.position = tapWorld;
                    p.timer = static_cast<float>(0) * delayBetween;
                    _pendingIcebergs.push_back(p);
                    _iceCast = true;
                }
            }
        }
        
        _enemiesKilled = _physicsController->getEnemiesKilled();
        
        postUpdate(dt);
    }else{
        if (_playerShip)
            _playerShip->updateNodeAndLogic(dt);
    }
}

void GameplayController::drawJoystick(const std::shared_ptr<graphics::SpriteBatch> &batch)
{
    if (_inputController->getLeftStickFinger() == -1)
    {
        return;
    }
    
    cugl::Vec2 base = _inputController->getLeftStickBase();
    cugl::Vec2 curr = _inputController->getLeftStickPos();

    base.y = _screenSize.height - base.y;
    curr.y = _screenSize.height - curr.y;

    cugl::Vec2 offset = curr - base;

    if (offset.length() > _joystickInnerSize)
    {
        offset.normalize();
        offset *= _joystickInnerSize;
    }

    cugl::Vec2 knob = base + offset;

    batch->setColor(cugl::Color4::WHITE);

    if (_joystickOutside)
    {
        batch->draw(_joystickOutside,
                    cugl::Rect(base.x - _joystickOuterSize / 2.0f,
                                base.y - _joystickOuterSize / 2.0f,
                                _joystickOuterSize,
                                _joystickOuterSize));
    }

    if (_joystickInside)
    {
        batch->draw(_joystickInside,
                    cugl::Rect(knob.x - _joystickInnerSize / 2.0f,
                                knob.y - _joystickInnerSize / 2.0f,
                                _joystickInnerSize,
                                _joystickInnerSize));
    }
}

void GameplayController::drawInteractiveOverlays(const shared_ptr<graphics::SpriteBatch> &batch)
{
    if (batch == nullptr)
    {
        return;
    }
    if (_deckIsOpen && _deckController)
    {
        //_deckController->draw(batch);
    }
    else
    {
        drawJoystick(batch);
    }
}

void GameplayController::setWorldNode(const std::shared_ptr<cugl::scene2::SceneNode> &node)
{
    _world = node;
    _backgroundLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_backgroundLayer);
    _inWaterLayer = cugl::scene2::OrderedNode::allocWithOrder(cugl::scene2::OrderedNode::Order::DESCEND); // Higher priorities rendered first
    _world->addChild(_inWaterLayer);
    _aboveWaterLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_aboveWaterLayer);
    _topLayer = cugl::scene2::SceneNode::alloc();
    _world->addChild(_topLayer);
}

void GameplayController::setHUDNode(const std::shared_ptr<cugl::scene2::SceneNode> &node)
{
    _hud = node;
}

void GameplayController::updateCamera(float currentScale) {
    // Apply zoom for transition
    _world->setScale(currentScale);

    // Calculate the offset to keep the ship centered
    Vec2 shipPos = getPlayerPos() * PHYSICS_SCALE;
    Vec2 screenCenter = _screenSize / 2.0f;
    Vec2 worldPos = screenCenter - (shipPos * currentScale);

    // Calculate the pixel dimensions of the world at the current zoom level
    float scaledWorldWidth = _worldSize.width * PHYSICS_SCALE * currentScale;
    float scaledWorldHeight = _worldSize.height * PHYSICS_SCALE * currentScale;

    // Define the minimum and maximum allowed coordinates for the _world node
    float minX = _screenSize.width - scaledWorldWidth;
    float maxX = 0.0f;
    float minY = _screenSize.height - scaledWorldHeight;
    float maxY = 0.0f;

    // 4. Clamp the camera within world bounds
    if (minX > maxX) {
        worldPos.x = minX / 2.0f;
    }
    else {
        worldPos.x = std::fmax(minX, std::fmin(worldPos.x, maxX));
    }
    if (minY > maxY) {
        worldPos.y = minY / 2.0f;
    }
    else {
        worldPos.y = std::fmax(minY, std::fmin(worldPos.y, maxY));
    }

    _world->setPosition(worldPos);
}
void GameplayController::postUpdate(float dt)
{
    if (_playerShip)
        _playerShip->updateNodeAndLogic(dt);

    for (auto it = _enemies.begin(); it != _enemies.end(); ++it)
    {
        if (*it)
            (*it)->updateNodeAndLogic(dt);
    }

    for (auto it = _projectiles.begin(); it != _projectiles.end(); ++it)
    {
        if (*it)
            (*it)->updateNodeAndLogic(dt);
    }

    for (auto it = _obstacles.begin(); it != _obstacles.end(); ++it)
    {
        if (*it)
            (*it)->updateNodeAndLogic(dt);
    }

    for (auto it = _fields.begin(); it != _fields.end(); ++it)
    {
        if (*it)
            (*it)->updateNodeAndLogic(dt);
    }

    // Update all ocean cards
    if (_oceanCards.empty()) return;
    Vec2 playerPos = getPlayerPos() * PHYSICS_SCALE;
    float cardWidth = _oceanCardTexture->getWidth() * _oceanCards[0].node->getScaleX();
    float cardHeight = _oceanCardTexture->getHeight() * _oceanCards[0].node->getScaleY();

    // Get current camera scale and position
    float currentScale = _world->getScaleX();
    Vec2 worldOffset = _world->getPosition();
    Vec2 screenCenter = _screenSize / 2.0f;

    // Calculate the world coordinates (in pixels) that the center of the screen is looking at
    Vec2 cameraTargetPos = (screenCenter - worldOffset) / currentScale;

    // Calculate the grid size, independent of zoom
    float wrapThresholdX = _oceanGridWidth / 2.0f;
    float wrapThresholdY = _oceanGridHeight / 2.0f;

    for (auto &card : _oceanCards)
    {

        // Update sinusoidal effect
        float amp = get<0>(card.sineParams);
        float phase = get<2>(card.sineParams);
        card.node->setPositionY(card.yValue + amp * sin(phase));

        //// Wrap around any tiles which have gone out of sight
        //bool tooLow = (cameraTargetPos.y - card.yValue - cardHeight) > wrapThresholdY;

        //if (tooLow)
        //{
        //    card.yValue += _oceanGridHeight;
        //    card.node->setPriority(card.yValue + _screenSize.height * 0.2);
        //}
        //
        //else
        //{
        //    bool tooHigh = (card.yValue - cameraTargetPos.y) > wrapThresholdY;
        //    if (tooHigh)
        //    {
        //        card.yValue -= _oceanGridHeight;
        //        card.node->setPriority(card.yValue + _screenSize.height * 0.2);
        //    }
        //}
        //
        //bool tooLeft = (cameraTargetPos.x - card.node->getPositionX() - cardWidth) > wrapThresholdX;
        //if (tooLeft)
        //{
        //    card.node->setPositionX(card.node->getPositionX() + _oceanGridWidth);
        //}
        //else
        //{

        //    bool tooRight = (card.node->getPositionX() - cameraTargetPos.x) > wrapThresholdX;

        //    if (tooRight)
        //    {
        //        card.node->setPositionX(card.node->getPositionX() - _oceanGridWidth);
        //    }
        //}
        // Shift our measurement to the card's visual center to prevent popping
        float cardCenterX = card.node->getPositionX() + (cardWidth / 2.0f);
        float cardCenterY = card.yValue + (cardHeight / 2.0f);

        // Evaluate distance from the camera target to the card's center
        float dy = cameraTargetPos.y - cardCenterY;
        float dx = cameraTargetPos.x - cardCenterX;

        // Wrap Y symmetrically
        if (dy > wrapThresholdY)
        {
            card.yValue += _oceanGridHeight;
            card.node->setPriority(card.yValue + _screenSize.height * 0.2f);
        }
        else if (dy < -wrapThresholdY)
        {
            card.yValue -= _oceanGridHeight;
            card.node->setPriority(card.yValue + _screenSize.height * 0.2f);
        }

        // Wrap X symmetrically
        if (dx > wrapThresholdX)
        {
            card.node->setPositionX(card.node->getPositionX() + _oceanGridWidth);
        }
        else if (dx < -wrapThresholdX)
        {
            card.node->setPositionX(card.node->getPositionX() - _oceanGridWidth);
        }
    }

    // Update the enemy indicator visualizations
    updateEnemyIndicators();
}

void GameplayController::updateEnemyIndicators() {
//    if (!_indicatorTexture || _deckIsOpen)
//    {
//        // Hide all indicators if the deck is open or missing texture
//        for (auto& ind : _indicators) {
//            if (ind.node) ind.node->setVisible(false);
//        }
//        return;
//    }
    if (!_indicatorTexture)
    {
        for (auto& ind : _indicators) {
            if (ind.node) ind.node->setVisible(false);
        }
        return;
    }

    // Always hide all first, then selectively show below if deck is not open
    for (auto& ind : _indicators) {
        if (ind.node) ind.node->setVisible(false);
    }

    if (_deckIsOpen) return;  // <-- exit after hiding, not before

    float currentScale = _world->getScaleX();
    cugl::Vec2 worldPos = _world->getPosition();
    cugl::Vec2 centerPoint(_screenSize.width / 2.0f, _screenSize.height / 2.0f);

    // Buffer between indicators and screen edge
    float buffer = _screenSize.height * 0.05f;
    float xMin = buffer;
    float xMax = _screenSize.width - buffer;
    float yMin = buffer;
    float yMax = _screenSize.height - buffer;

    // If the enemy is dead, remove this indicator
    for (auto it = _indicators.begin(); it != _indicators.end(); ) {
        if (it->enemy.expired()) {
            if (it->node) it->node->removeFromParent();
            it = _indicators.erase(it);
        }
        else {
            ++it;
        }
    }

    for (const auto& enemy : _enemies) {

        // Find if this enemy already has an indicator
        auto it = std::find_if(_indicators.begin(), _indicators.end(),
            [&enemy](const EnemyIndicator& ind) { return ind.enemy.lock() == enemy; });

        // Convert enemy physics coordinates to screen coordinates
        cugl::Vec2 enemyScreen = (enemy->getPosition() * PHYSICS_SCALE * currentScale) + worldPos;

        // Check if enemy is currently visible on screen
        bool isOffScreen = (enemyScreen.x < 0 || enemyScreen.x > _screenSize.width ||
            enemyScreen.y < 0 || enemyScreen.y > _screenSize.height);

        if (!isOffScreen) {
            // Enemy is visible, hide indicator if it exists
            if (it != _indicators.end() && it->node) {
                it->node->setVisible(false);
            }
            continue;
        }

        // Get enemy position relative to screen
        cugl::Vec2 V = enemyScreen - centerPoint;
        if (V.lengthSquared() < 1e-4f) continue; // Safety against zero-vector division

        // Calculate intersection with the 4 bounding box edges
        float t = std::numeric_limits<float>::max();

        if (V.x > 0) t = std::min(t, (xMax - centerPoint.x) / V.x);
        else if (V.x < 0) t = std::min(t, (xMin - centerPoint.x) / V.x);

        if (V.y > 0) t = std::min(t, (yMax - centerPoint.y) / V.y);
        else if (V.y < 0) t = std::min(t, (yMin - centerPoint.y) / V.y);

        // The point on the buffered edge of the screen
        cugl::Vec2 intersection = centerPoint + V * t;

        // Get or Create the Node
        std::shared_ptr<cugl::scene2::PolygonNode> indNode;
        if (it == _indicators.end()) {
            indNode = cugl::scene2::PolygonNode::allocWithTexture(_indicatorTexture);
            indNode->setAnchor(cugl::Vec2::ANCHOR_CENTER);

            // Add to the HUD so the camera zoom/pan doesn't affect its screen position
            _hud->addChild(indNode);

            EnemyIndicator newInd;
            newInd.node = indNode;
            newInd.enemy = enemy;
            _indicators.push_back(newInd);
        }
        else {
            indNode = it->node;
            indNode->setVisible(true);
        }

        indNode->setPosition(intersection);
        indNode->setAngle(std::atan2(V.y, V.x) - M_PI_2);

        // Scale based on world distance to player ship. Closer = Larger.
        float basePixelSize = _screenSize.height * 0.1f;
        float baseScale = basePixelSize / _indicatorTexture->getHeight();
        float distWorld = (enemy->getPosition() - _playerShip->getPosition()).length();
        float dynamicScale = std::max(0.6f, std::min(1.4f, 20.0f / distWorld));
        indNode->setScale(baseScale * dynamicScale);
    }
}

void GameplayController::updateThreatDetection(float dt)
{
    // Tick down the bell cooldown regardless of state
    if (_bellCooldown > 0.0f) {
        _bellCooldown = std::max(0.0f, _bellCooldown - dt);
    }

    // Only scan for threats if the deck is open, player exists, and bell is ready
    if (!_deckIsOpen || _bellCooldown > 0.0f || !_playerShip) {
        return;
    }

    cugl::Vec2 shipP = _playerShip->getPosition();
    cugl::Vec2 shipV = _playerShip->getLinearVelocity();

    // Configurable thresholds
    float timeThresh = 3.0f; // Warn if impact will happen within 3 seconds
    float distThresh = 5.0f; // Warn if the closest they will get is within 5 physics units

    // Lambda for collision detection
    auto checkThreat = [&](cugl::Vec2 threatP, cugl::Vec2 threatV) {
        cugl::Vec2 pRel = threatP - shipP;
        cugl::Vec2 vRel = threatV - shipV;

        float dot = pRel.dot(vRel);
        if (dot >= 0) return false; // Moving apart or parallel

        float vRelSq = vRel.lengthSquared();
        if (vRelSq < 0.0001f) return false; // Prevent division by zero

        float tca = -dot / vRelSq;
        if (tca < 0 || tca > timeThresh) return false;
        cugl::Vec2 minApproach = pRel + (vRel * tca);
        return minApproach.length() < distThresh;
        };

    bool ringBell = false;

    // Check all things that might hit the player ship
    for (const auto& proj : _projectiles) {
        if (proj->getType() == Projectile::CANNONBALL) {
            if (checkThreat(proj->getPosition(), proj->getLinearVelocity())) {
                ringBell = true; break;
            }
        }
    }
    if (!ringBell) {
        for (const auto& enemy : _enemies) {
            if (checkThreat(enemy->getPosition(), enemy->getLinearVelocity())) {
                ringBell = true; break;
            }
        }
    }
    if (!ringBell) {
        for (const auto& obs : _obstacles) {
            if (checkThreat(obs->getPosition(), cugl::Vec2::ZERO)) {
                ringBell = true; break;
            }
        }
    }

    // If bell is rung, then reset counter the Bell
    if (ringBell) {

        // TODO: add bell sound here

        _bellCooldown = 3.0f;
        _deckController->ringBell(_sfxVolume);
    }
}

cugl::Vec2 GameplayController::getPlayerPos()
{
    if (_playerShip)
    {
        return _playerShip->getPosition();
    }
    return cugl::Vec2::ZERO;
}

void GameplayController::spawnSwimmingWizard(const Vec2 &worldPos, const Vec2 &velWorld)
{
    if (_physicsController == nullptr || _swimmingWizardTexture == nullptr)
    {
        return;
    }
    //CULog("try spawn swimming wizard");
    auto wiz = std::make_shared<Projectile>();
    if (!wiz->init(Projectile::SWIMMING_WIZARD, _screenSize, PHYSICS_SCALE, _swimmingWizardTexture, _shadowTexture, _explosionTexture))
    {
        return;
    }
    //CULog("spawn swimming wizard");
    float ang = M_PI_2;
    if (velWorld.lengthSquared() > 1e-6f)
    {
        ang = std::atan2(velWorld.y, velWorld.x);
    }
    // Must match _worldSize used in PhysicsController::init (not only getWorldSize()).
    Vec2 pos = clampSpawnToWorld(worldPos, _worldSize, 0.6f);
    // wiz->spawn(pos, velWorld, -1, ang);
    wiz->spawn(pos, velWorld, -1, M_PI_2);
    _physicsController->addObstacle(wiz);
    _projectiles.push_back(wiz);
    if (_aboveWaterLayer && wiz->getNode())
    {
        auto node = wiz->getNode();
        float sx = node->getScaleX();
        float sy = node->getScaleY();
        node->setScale(sx * 1.45f, sy * 1.45f);
        _aboveWaterLayer->addChild(node);
    }
}

bool GameplayController::tryRescueSwimmingWizardWithTap(const Vec2 &tapScreen)
{
    if (_playerShip == nullptr || _deckController == nullptr)
    {
        return false;
    }
    Vec2 tap = tapScreen;
    //if (tap.x <= _screenSize.width * 0.3f && tap.y >= _screenSize.height * 0.5f)
    //{
    //    return false;
    //}
    tap.y = _screenSize.height - tap.y;
    
    //Vec2 screenCenter(_screenSize.width / 2.0f, _screenSize.height / 2.0f);
    //Vec2 tapWorld = _playerShip->getPosition() + ((tap - screenCenter) / PHYSICS_SCALE);
    float currentScale = _world->getScaleX();
    Vec2 worldPos = _world->getPosition();
    Vec2 tapWorld = (tap - worldPos) / (PHYSICS_SCALE * currentScale);

    constexpr float kPick = 2.8f;
    constexpr float kNear = 14.0f;
    Vec2 ppos = _playerShip->getPosition();
    for (auto &pr : _projectiles)
    {
        if (pr == nullptr || pr->isDead() || pr->getType() != Projectile::SWIMMING_WIZARD)
        {
            continue;
        }
        Vec2 w = pr->getPosition();
        if ((w - ppos).length() > kNear || (w - tapWorld).length() > kPick)
        {
            continue;
        }
        pr->setDestroyed(true);
        _deckController->addWizard();
        _wizardRescued = true;
        AudioEngine::get()->play("yay", _yaySFX, false, _sfxVolume, true);

        return true;
    }
    return false;
}

void GameplayController::spawnIncomingWaterWave(bool fromLeft)
{
    if (_physicsController == nullptr || _playerShip == nullptr)
        return;

    auto field = std::make_shared<Field>();
    bool ok = false;
    if (_incomingWaveTexture != nullptr)
    {
        ok = field->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _incomingWaveTexture, _shadowTexture, 1, 1, 0);
    }
    else if (_forceFieldTexture != nullptr)
    {
        ok = field->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _forceFieldTexture, _shadowTexture, 1, 1, 0);
    }
    else if (_shipTexture != nullptr)
    {
        ok = field->init(Field::Type::WAVE, _screenSize, PHYSICS_SCALE, _shipTexture, _shadowTexture, 1, 1, 0);
    }
    if (!ok)
        return;

    
    const float py = nearestOceanCard(_playerShip->getPosition().y)+0.5;
    cugl::Vec2 pos;
    cugl::Vec2 vel;
    float angle = 0.0f;
    if (fromLeft)
    {
        pos = cugl::Vec2(kIncomingWaveEdgeInset, py);
        vel = cugl::Vec2(kIncomingWaveSpeed, 0.0f);
        angle = 0.0f;
    }
    else
    {
        pos = cugl::Vec2(_worldSize.width - kIncomingWaveEdgeInset, py);
        vel = cugl::Vec2(-kIncomingWaveSpeed, 0.0f);
        angle = static_cast<float>(M_PI);
    }
    pos = clampSpawnToWorld(pos, _worldSize, kIncomingWaveEdgeInset);

    field->spawn(pos, vel, kIncomingWaveMagnitude, -1.0f, angle);
    field->setWaveSpriteFlipForRightToLeftTravel(!fromLeft);

    _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(field));
    _fields.push_back(field);
    if (_inWaterLayer && field->getNode()) {
        auto node = field->getNode();
        node->setPriority(pos.y * PHYSICS_SCALE); // Or tie it to nearestOceanCard(pos.y)
        _inWaterLayer->addChild(node);
    }
}

    // TODO: actual object creation happens in physics controller, here we should just add it to the game logic
void GameplayController::spawnEnemyProjectile(const std::shared_ptr<Enemy> &enemy,
                                                  const std::shared_ptr<PlayerShip> &player)
{
    if (enemy == nullptr || player == nullptr)
        return;

    if (_physicsController == nullptr || _cannonballTexture == nullptr)
        return;

    // Box2D units
    cugl::Vec2 enemyPos = enemy->getPosition();
    cugl::Vec2 playerPos = player->getPosition();

    float enemyAngle = enemy->getAngle();
    cugl::Vec2 forward = cugl::Vec2(std::cos(enemyAngle), std::sin(enemyAngle));

    float muzzleOffset = 3.5f;
    cugl::Vec2 spawnPos = enemyPos + forward * muzzleOffset;
    float projectileSpeed = 4.0f;

    cugl::Vec2 aimDir = playerPos - spawnPos;
    if (aimDir.lengthSquared() <= 0.0001f)
        return;
    aimDir.normalize();
    float angle = std::atan2(aimDir.y, aimDir.x);

    spawnPos = clampSpawnToWorld(spawnPos, _worldSize, 0.5f);

    std::shared_ptr<Projectile> projectile = std::make_shared<Projectile>();
    projectile->init(Projectile::CANNONBALL, _screenSize, PHYSICS_SCALE, _cannonballTexture, _shadowTexture, _explosionTexture);
    projectile->spawn(spawnPos, aimDir * projectileSpeed, 3.0f, angle);

    _physicsController->addObstacle(projectile);
    _projectiles.push_back(projectile);
    if (_aboveWaterLayer && projectile->getNode())
    {
        _aboveWaterLayer->addChild(projectile->getNode());
    }
}

void GameplayController::spawnIceberg(const Vec2 &position)
{
    auto iceberg = std::make_shared<Obstacle>();
    bool iceOk = false;
    if (_iceFieldTexture != nullptr)
    {
        // 2x2 sheet: frame 0 = top-left (cyan / ice variant).
        iceOk = iceberg->init(Obstacle::Type::ICEBERG, _screenSize, PHYSICS_SCALE, _iceFieldTexture, _shadowTexture, _iceDeathTexture);
    }
    if (iceOk)
    {
        //CULog("spawn iceberg");
        float lifetime = diminishingPowerCalculator(_deckController->getSpellNums()[2], 600.0f, 0.75f, 0.125f);
        Vec2 pos = clampSpawnToWorld(position, _worldSize, 1.0f);
        iceberg->spawn(pos, lifetime);

        _physicsController->addObstacle(std::static_pointer_cast<physics2::PolygonObstacle>(iceberg));
        _obstacles.push_back(iceberg);

        if (_inWaterLayer && iceberg->getNode())
        {
            auto node = iceberg->getNode();
            node->setPriority(pos.y * PHYSICS_SCALE);
            _inWaterLayer->addChild(node);
        }
        _iceBergsSpawned++;
    }
}



bool GameplayController::inSafeArea(Vec2 tap)
{
    if (!_playerShip || !_world) return false;

    // Convert screen tap (Y-down) to Y-up
    Vec2 tapW = tap;
    tapW.y = _screenSize.height - tapW.y;

    // Get current scale and camera offset
    float currentScale = _world->getScaleX();
    Vec2 worldPos = _world->getPosition();

    // Convert tap position to physics coordinates
    Vec2 tapWorld = (tapW - worldPos) / (PHYSICS_SCALE * currentScale);

    // Calculate safe area radius in physics coordinates based on the pixel safe area
    float safeAreaRadiusPhysics = (_safeArea.width / 2.0f) / (PHYSICS_SCALE * currentScale);

    // Check if the tap is within the ship's physical radius
    float distanceSq = tapWorld.distanceSquared(_playerShip->getPosition());
    return distanceSq <= (safeAreaRadiusPhysics * safeAreaRadiusPhysics);
}

float GameplayController::nearestOceanCard(float posY)
{
//    float diff = INFINITY;
//    float newDiff = INFINITY;
//    float y = INFINITY;
//    for (auto card : _oceanCards){
//        CULog("card pos %f", card.node->getPositionY());
//        newDiff = nodePosY - card.node->getPositionY();
//        if (abs(newDiff) < abs(diff)){
//            diff = newDiff;        }
//    }
//    return (posY + diff)/PHYSICS_SCALE + 10;
    float cardHeight = (_oceanCards[0].node->getHeight()/PHYSICS_SCALE);
    //return (((posY + cardHeight / 2) / cardHeight) * cardHeight) + 1;
    return (std::floor((posY + cardHeight / 2.0f) / cardHeight) * cardHeight) + 1.0f;
}

int GameplayController::getGameState() const {
    if (_deckController->getWizardsNum() == 0 && _playerShip->isDead()) {
        return 1; // Lose condition: Player is out of wizards and ship is done breaking
    }

    // Win condition: All waves are exhausted
    if (_waveData != nullptr && _waveData->has("waves")) {
        int totalWaves = _waveData->get("waves")->size();
        if (_wave >= totalWaves) {
            return 2;
        }
    }

    return 0; // Game in progress
}

float GameplayController::diminishingPowerCalculator(int numWizards, float basePower, float decayRate, float minFloorMultiplier) const {
    if (numWizards <= 0) return 0.0f;
    float totalPower = 0.0f;
    float currentAddition = basePower;
    float absoluteMinimum = basePower * minFloorMultiplier;
    for (int i = 0; i < numWizards; ++i)
    {
        totalPower += currentAddition;
        currentAddition = std::fmax(currentAddition * decayRate, absoluteMinimum);
    }
    return totalPower;
}

void GameplayController::updateMaxCooldowns(){
    _windMaxCooldown = FieldData::WIND_MAX_COOLDOWN / (1.0f + FieldData::WIND_COOLDOWN_DECAY * _deckController->getSpellNums()[1]);
    _icebergMaxCooldown = ObstacleData::ICEBERG_MAX_COOLDOWN / (1.0f + ObstacleData::ICEBERG_COOLDOWN_DECAY * _deckController->getSpellNums()[2]);
}

void GameplayController::dispose(){
    if (_inputController) {
        _inputController->dispose();
        _inputController = nullptr;
    }
    if (_deckController) {
        _deckController->dispose();
        _deckController = nullptr;
    }
    _aiController = nullptr;
    if (_physicsController) {
        _physicsController->dispose();
        _physicsController = nullptr;
    }
    
    _enemies.clear();
    _fields.clear();
    _obstacles.clear();
    _projectiles.clear();
    
    _assets = nullptr;
    _world = nullptr;
    _hud = nullptr;
    
    _backgroundLayer = nullptr;
    _inWaterLayer = nullptr;
    _aboveWaterLayer = nullptr;
    _topLayer = nullptr;
    _waveData = nullptr;
    
    
    _shipTexture = nullptr;
    _playerShipTexture = nullptr;
    _basicEnemyTexture = nullptr;
    _rowboatEnemyTexture = nullptr;
    _eagleTexture = nullptr;
    _forceFieldTexture = nullptr;
    _incomingWaveTexture = nullptr;
    _iceFieldTexture = nullptr;
    _iceDeathTexture = nullptr;
    _oceanTexture = nullptr;
    _oceanCardTexture = nullptr;
    _shadowTexture = nullptr;
    _deckWizardTexture = nullptr;
    _deckTexture = nullptr;
    _deckTopTexture = nullptr;
    _swimmingWizardTexture = nullptr;
    _obstacleTexture = nullptr;
    _cannonballTexture = nullptr;
    _indicatorTexture = nullptr;
    _bellTexture = nullptr;
    _explosionTexture = nullptr;
    _joystickInside = nullptr;
    _joystickOutside = nullptr;
    _playerDeath = nullptr;
    
    _splooshSFX = nullptr;
    _yaySFX = nullptr;
    _cawSFX = nullptr;
    
    _buffer.clear();
    if (AudioEngine::get()) {
        AudioEngine::get()->getMusicQueue()->clear(1.0f);
    }
}

void GameplayController::queueMusic(){
    AudioEngine::get()->getMusicQueue()->enqueue(_buffer[0], false, 1, 1.0f);
    AudioEngine::get()->getMusicQueue()->enqueue(_buffer[1], false, 1, 1.0f);
}
