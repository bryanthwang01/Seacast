#include <cugl/cugl.h>
#include <cugl/audio/CUAudioEngine.h>
#include <cugl/audio/CUAudioQueue.h>
#include "GameScene.h"


using namespace cugl;
using namespace std;
using namespace audio;

// Lock the screen size to fixed height regardless of aspect ratio
#define SCENE_HEIGHT 720

#pragma mark -
#pragma mark Constructors

bool GameScene::init(const std::shared_ptr<cugl::AssetManager> &assets,
                     const std::shared_ptr<cugl::JsonValue> &level,
                     const std::shared_ptr<cugl::JsonValue> &wave)
{
    if (assets == nullptr)
    {
        return false;
    }
    else if (!Scene2::init())
    {
        return false;
    }

    _assets = assets;

    _isOpen = false;
    _isPaused = false;
    _pauseRequested = false;
    _restartRequested = false;
    _winInit = false;

    // Initialize scene nodes
    _world = scene2::SceneNode::allocWithBounds(getSize()); // Make these the same size as screen
    _hud = scene2::SceneNode::allocWithBounds(getSize());
    _ui = scene2::SceneNode::allocWithBounds(getSize());
    addChild(_world);
    addChild(_hud);
    addChild(_ui);

    // Initialize gameplay controller - IMPORTANT TO DO THIS BEFORE BUTTON INIT (deck drawn below buttons)
    //_gameplayController = GameplayController();
    _gameplayController.loadAssets(assets);
    _gameplayController.loadLevel(level);
    _gameplayController.loadWaveData(wave);
    _gameplayController.init(getSize(), _world, _hud);
    _gameplayController.startGameplay();

    Size dimen = getSize();
    
    std::shared_ptr<scene2::SceneNode> uiScene = _assets->get<scene2::SceneNode>("game ui");
    if (uiScene != nullptr)
    {
        uiScene->setContentSize(dimen);
        uiScene->doLayout();
        addChild(uiScene);
        
        _totalWizards = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.left.wizards"));
        _totalWizards->setVisible(true);
        
        _wave = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.middle.wave"));
        _wave->setVisible(true);
        
        
        _enemiesRemaining = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.middle.enemies"));
        _enemiesRemaining->setVisible(true);
        
        _pauseButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("game ui.right.pause"));
        _pauseButton->setVisible(true);
        
        // Listener only sets the flag — SCApp reads it and calls pauseGame()
        _pauseButton->addListener([this](const std::string &name, bool down)
                                  {
            //CULog("pause button pressed: down=%d", down);
            if (!down && !_isPaused) {
                _pauseRequested = true;
            } });
        
        _force = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.bottom.force"));
        _iceberg = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.bottom.iceberg"));
        PolyFactory factory;
        _forceCooldown = std::dynamic_pointer_cast<scene2::PolygonNode>(_assets->get<scene2::SceneNode>("game ui.bottom.force.countdown"));
        _icebergCooldown = std::dynamic_pointer_cast<scene2::PolygonNode>(_assets->get<scene2::SceneNode>("game ui.bottom.iceberg.countdown"));
        _cooldownRadius = _forceCooldown->getSize().width/2;
        Poly2 circle = factory.makeCircle(Vec2(), _cooldownRadius);
        _forceCooldown->setPolygon(circle);
        _icebergCooldown->setPolygon(circle);
    }
    
    //Win screen
    _winMessage = _assets->get<scene2::SceneNode>("win");
    _winMessage->setContentSize(dimen);
    _winMessage->doLayout();
    addChild(_winMessage);
    _winMessage->setVisible(false);
    
    float scale = (9.5*dimen.height/10)/_winMessage->getChildByName("background")->getContentSize().height;
    Vec2 pos = _winMessage->getChildByName("background")->getPosition();
    _winMessage->getChildByName("background")->setScale(scale);
    _winMessage->getChildByName("background")->setPosition(pos);
    
    _winSettings = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("win.settings"));
    _winSettings->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _settingsOn = true;
        }
    });
    
    _winRestart = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("win.menu.buttons.retry"));
    _winRestart->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _restartRequested = true;
        }
    });
    
    _winExit = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("win.menu.buttons.exit"));
    _winExit->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _isOpen = false;
        }
    });
    
    //Lose screen
    _loseMessage = _assets->get<scene2::SceneNode>("lose");
    _loseMessage->setContentSize(dimen);
    _loseMessage->doLayout();
    addChild(_loseMessage);
    _loseMessage->setVisible(false);
    
    scale = (4*dimen.height/5)/_loseMessage->getChildByName("background")->getContentSize().height;
    pos = _loseMessage->getChildByName("background")->getPosition();
    _loseMessage->getChildByName("background")->setScale(scale);
    _loseMessage->getChildByName("background")->setPosition(pos);
    
    _loseSettings = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("lose.settings"));
    _loseSettings->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _settingsOn = true;
        }
    });
    
    _loseRestart = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("lose.menu.buttons.retry"));
    _loseRestart->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _restartRequested = true;
        }
    });
    
    _loseExit = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("lose.menu.buttons.exit"));
    _loseExit->addListener([this](const std::string &name, bool down)
                               {
        if (down) {
            _isOpen = false;
            CULog("exit button");
        }
    });
    
    
    
    std::shared_ptr<cugl::graphics::Font> font = assets->get<cugl::graphics::Font>("trade windsRegular100");
    _tutorialLabel = std::make_shared<cugl::scene2::Label>();
    _tutorialLabel->initWithText("THIS SHOULD BE THE BEGINNING OF SEACAST TUTORIAL", font);

    _tutorialLabel->setHorizontalAlignment(cugl::graphics::HorizontalAlign::CENTER);
    
    _tutorialLabel->setAnchor(Vec2(0.5f, 0.5f));
    _tutorialLabel->setPosition(Vec2(getSize().width * 0.5f,
                                     getSize().height * 0.3f));

    _tutorialLabel->setForeground(Color4::BLACK);
    _tutorialLabel->setVisible(false);

    _ui->addChild(_tutorialLabel);
    
    _winSound = assets->get<Sound>("victory");
    _loseSound = assets->get<Sound>("defeat");
    _played = false;
    _done = false;

    return true;
}

void GameScene::dispose()
{
    _world = nullptr;
    _hud = nullptr;
    _ui = nullptr;
    _assets = nullptr;
    _pauseButton = nullptr;
    _loseSettings = nullptr;
    _loseRestart = nullptr;
    _loseExit = nullptr;
    _winSettings = nullptr;
    _winRestart = nullptr;
    _winExit = nullptr;
    _winMessage = nullptr;
    _loseMessage = nullptr;
    _force = nullptr;
    _iceberg = nullptr;
    _forceCooldown = nullptr;
    _icebergCooldown = nullptr;
    _totalWizards = nullptr;
    _wave = nullptr;
    _enemiesRemaining = nullptr;
    _winSound = nullptr;
    _loseSound = nullptr;
    Scene2::dispose();
    _gameplayController.dispose();
}

#pragma mark -
#pragma mark Pause Handling

void GameScene::pauseGame()
{
    _isPaused = true;
    _pauseRequested = false;

    if (_pauseButton != nullptr)
    {
        _pauseButton->deactivate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(false);
    }
}

void GameScene::resume()
{
    _isPaused = false;

    if (_pauseButton != nullptr)
    {
        _pauseButton->activate();
        _pauseButton->setDown(false);
        _pauseButton->setVisible(true);
    }
}

#pragma mark -
#pragma mark Gameplay Handling

void GameScene::update(float dt, float musicVolume, float sfxVolume)
{

    // Clamp to guarantee safe audio engine values
    musicVolume = std::max(0.0f, std::min(1.0f, musicVolume));
    sfxVolume = std::max(0.0f, std::min(1.0f, sfxVolume));

    //Gameplay
    if (_gameplayController.getGameState() == 0 && !isPaused()){
        _gameplayController.update(dt);
    }
    
    _gameplayController.setMusicVolume(musicVolume);
    _gameplayController.setSFXVolume(sfxVolume);
    
    
    if (!_played && _gameplayController.getGameState() != 0){
        _curVol = musicVolume;
        _curVol = max(_curVol - dt, 0.0f);
        AudioEngine::get()->getMusicQueue()->setVolume(_curVol); //Update volume
        if (_gameplayController.getGameState() == 1){
            AudioEngine::get()->play("defeat", _loseSound, false, sfxVolume, true);
        }else if (_gameplayController.getGameState() == 2){
            AudioEngine::get()->play("victory", _winSound, false, sfxVolume, true);
        }
        _played = true;
    }else if (_played && !_done){
        _curVol = max(_curVol - dt, 0.0f);
        
        if (!AudioEngine::get()->isActive("defeat") && !AudioEngine::get()->isActive("victory")){
            _curVol += dt;
            _done = true;
        }
        
        _curVol = std::max(0.0f, std::min(1.0f, _curVol));
        AudioEngine::get()->getMusicQueue()->setVolume(_curVol); //Update volume
    }else{
        if (std::abs(_curVol - musicVolume) < 0.01f) {
            _curVol = musicVolume;
        }
        else if (_curVol < musicVolume) {
            _curVol = std::min(_curVol + dt, musicVolume);
        }
        else {
            _curVol = std::max(_curVol - dt, musicVolume);
        }
        _curVol = std::max(0.0f, std::min(1.0f, _curVol));
        AudioEngine::get()->getMusicQueue()->setVolume(_curVol); //Update volume
    }
    
    //UI
    if (_pauseButton->isDown())
    {
        _pauseButton->setDown(false);
    }
    if (_loseSettings->isDown())
    {
        _loseSettings->setDown(false);
    }
    if (_loseRestart->isDown())
    {
        _loseRestart->setDown(false);
    }
    if (_loseExit->isDown())
    {
        _loseExit->setDown(false);
    }
    if (_winSettings->isDown())
    {
        _winSettings->setDown(false);
    }
    if (_winRestart->isDown())
    {
        _winRestart->setDown(false);
    }
    if (_winExit->isDown())
    {
        _winExit->setDown(false);
    }


    if (_gameplayController.getGameState() == 0)
    {
        // Pause goes away when game ends
        if (!_pauseButton->isActive())
        {
            _pauseButton->activate();
        }
        if (!_pauseButton->isVisible())
        {
            _pauseButton->setVisible(true);
        }
        if (_pauseButton->isDown())
        {
            _pauseButton->setDown(false);
        }
    }else{
        if (_pauseButton->isActive())
        {
            _pauseButton->deactivate();
        }
        if (_pauseButton->isVisible())
        {
            _pauseButton->setVisible(false);
        }
        if (_pauseButton->isDown())
        {
            _pauseButton->setDown(false);
        }
    }

    //Game over states
    //Lose
    if (_gameplayController.getGameState() == 1 && !_settingsOn)
    {
        if (!_loseMessage->isVisible())
        {
            _loseMessage->setVisible(true);
        }
        //buttons
        if (!_loseSettings->isActive())
        {
            _loseSettings->activate();
        }
        if (!_loseRestart->isActive())
        {
            _loseRestart->activate();
        }
        if (!_loseExit->isActive())
        {
            _loseExit->activate();
        }
        
    }else {
        if (_loseMessage->isVisible())
        {
            _loseMessage->setVisible(false);
        }
        //buttons
        if (_loseSettings->isActive())
        {
            _loseSettings->deactivate();
        }
        if (_loseRestart->isActive())
        {
            _loseRestart->deactivate();
        }
        if (_loseExit->isActive())
        {
            _loseExit->deactivate();
        }
    }
    
    
    //Win
    if (_gameplayController.getGameState() == 2 && !_winInit){
        initWinScreen();
    }
    
    if (_gameplayController.getGameState() == 2 && !_settingsOn)
    {
        if (!_winMessage->isVisible())
        {
            _winMessage->setVisible(true);
        }
        //buttons
        if (!_winSettings->isActive())
        {
            _winSettings->activate();
        }
        if (!_winRestart->isActive())
        {
            _winRestart->activate();
        }
        if (!_winExit->isActive())
        {
            _winExit->activate();
        }
        
    }else {
        if (_winMessage->isVisible())
        {
            _winMessage->setVisible(false);
        }
        //buttons
        if (_winSettings->isActive())
        {
            _winSettings->deactivate();
        }
        if (_winRestart->isActive())
        {
            _winRestart->deactivate();
        }
        if (_winExit->isActive())
        {
            _winExit->deactivate();
        }
    }
    
    //UI
    if (_gameplayController.deckIsOpen()){
        //top screen ui
        if (_totalWizards->isVisible()){
            _totalWizards->setVisible(false);
        }
        
        if (_wave->isVisible()){
            _wave->setVisible(false);
        }
        if (_enemiesRemaining->isVisible()){
            _enemiesRemaining->setVisible(false);
        }
        //cooldowns
        if (_force->isVisible()){
            _force->setVisible(false);
        }
        if (_iceberg->isVisible()){
            _iceberg->setVisible(false);
        }
    }else{
        //Num wizards
        if (!_totalWizards->isVisible()){
            _totalWizards->setVisible(true);
        }
        std::dynamic_pointer_cast<scene2::Label>(_totalWizards->getChildByName("items")->getChildByName("number"))->setText("x" + to_string(_gameplayController.getWizardNum()));
        
        //Current wave
        if (!_wave->isVisible()){
            _wave->setVisible(true);
        }
        std::dynamic_pointer_cast<scene2::Label>(_wave->getChildByName("items")->getChildByName("number"))->setText(to_string(_gameplayController.getWave()+1));
        
        //Num enemies
        if (!_enemiesRemaining->isVisible()){
            _enemiesRemaining->setVisible(true);
        }
        std::dynamic_pointer_cast<scene2::Label>(_enemiesRemaining->getChildByName("items")->getChildByName("number"))->setText("x" + to_string(_gameplayController.getEnemiesRemaining()));
        
        //cooldowns
        if (!_force->isVisible()){
            _force->setVisible(true);
        }
        if (!_iceberg->isVisible()){
            _iceberg->setVisible(true);
        }
        updateCooldowns();
    }
    
}

void GameScene::render()
{
    // Draw all scene children
    Scene2::render();
    // Joystick still uses SpriteBatch until moved into the graph
    if (_batch != nullptr)
    {
        if (_batch->isDrawing())
        {
            _batch->end();
        }
        _batch->setPerspective(getCamera()->getCombined());
        _batch->begin();
        _gameplayController.drawInteractiveOverlays(_batch);

        _batch->end();
    }
}

void GameScene::updateWizardUI(){
    int numWizards = _gameplayController.getWizardNum();
    if (numWizards <= 10){ // max 10 wizards
        for (int i = 0; i < numWizards; i++){
            (std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.left.wizards." + to_string(i))))->setVisible(true);
        }
        for (int i = numWizards; i < 10; i++){
            (std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.left.wizards." + to_string(i))))->setVisible(false);
        }
    }
    
}

void GameScene::updateCooldowns(){
    //force
    float pct = _gameplayController.getForceCooldown();   // 1 -> full, 0 -> empty
    PolyFactory factory;
    
    if (pct == 1){
        Poly2 circle = factory.makeCircle(Vec2(), _cooldownRadius);
        _forceCooldown->setPolygon(circle);
        _forceCooldown->setAnchor(Vec2::ANCHOR_CENTER);
        _forceCooldown->setPosition(Vec2(_cooldownRadius, _cooldownRadius));
    }else if (pct == 0){
        _forceCooldown->setPolygon(Poly2());
    }else{
        float start = M_PI_2;
        float end = M_PI_2 + 2 * M_PI * pct;

        // Build the vertex list: center + arc points
        std::vector<cugl::Vec2> verts;
        Vec2 center = Vec2(_cooldownRadius, _cooldownRadius);
        verts.push_back(center); // center (origin)

        float step = (end - start) / _numVertices;
        for (int i = 0; i <= _numVertices; i++) {
            float angle = start + i * step;
            verts.push_back(cugl::Vec2(center.x + _cooldownRadius * cosf(angle), center.y + _cooldownRadius * sinf(angle)));
        }

        // Triangulate as a fan from the center
        std::vector<Uint32> indices;
        for (int i = 0; i < _numVertices; i++) {
            indices.push_back(0);       // center
            indices.push_back(i + 1);   // arc point i
            indices.push_back(i + 2);   // arc point i+1
        }
        
        Poly2 pie = Poly2(verts, indices);
        Rect bounds = pie.getBounds();
        Vec2 anchor((center.x - bounds.origin.x) / bounds.size.width, (center.y - bounds.origin.y) / bounds.size.height);
    
        _forceCooldown->setPolygon(pie);
        _forceCooldown->setAnchor(anchor);
        _forceCooldown->setPosition(center);
    }
    
    //iceberg
    pct = _gameplayController.getIcebergCooldown();   // 1 -> full, 0 -> empty
    if (pct == 1){
        Poly2 circle = factory.makeCircle(Vec2(), _cooldownRadius);
        _icebergCooldown->setPolygon(circle);
        _icebergCooldown->setAnchor(Vec2::ANCHOR_CENTER);
        _icebergCooldown->setPosition(Vec2(_cooldownRadius, _cooldownRadius));
    }else if (pct == 0){
        _icebergCooldown->setPolygon(Poly2());
    }else{
        float start = M_PI_2;
        float end = M_PI_2 + 2 * M_PI * pct;

        // Build the vertex list: center + arc points
        std::vector<cugl::Vec2> verts;
        Vec2 center = Vec2(_cooldownRadius, _cooldownRadius);
        verts.push_back(center); // center (origin)

        float step = (end - start) / _numVertices;
        for (int i = 0; i <= _numVertices; i++) {
            float angle = start + i * step;
            verts.push_back(cugl::Vec2(center.x + _cooldownRadius * cosf(angle), center.y + _cooldownRadius * sinf(angle)));
        }

        // Triangulate as a fan from the center
        std::vector<Uint32> indices;
        for (int i = 0; i < _numVertices; i++) {
            indices.push_back(0);       // center
            indices.push_back(i + 1);   // arc point i
            indices.push_back(i + 2);   // arc point i+1
        }
        
        Poly2 pie = Poly2(verts, indices);
        Rect bounds = pie.getBounds();
        Vec2 anchor((center.x - bounds.origin.x) / bounds.size.width, (center.y - bounds.origin.y) / bounds.size.height);
    
        _icebergCooldown->setPolygon(pie);
        _icebergCooldown->setAnchor(anchor);
        _icebergCooldown->setPosition(center);
    }
}

void GameScene::setTutorialText(std::string text)
{
    if (_tutorialLabel == nullptr)
        return;

    _tutorialLabel->setVisible(true);
    _tutorialLabel->setScale(1.0f);
    _tutorialLabel->setText(text);


    // Force the label to update its internal bounding box.
    _tutorialLabel->doLayout();
    _tutorialLabel->setPosition(Vec2(getSize().width * 0.5f, getSize().height * 0.3f));

    // Calculate the maximum allowed width (leaving a 5% buffer on each side)
    float maxWidth = getSize().width * 0.9f;
    // If the text is still wider than the screen, shrink it down
    if (_tutorialLabel->getWidth() > maxWidth) {
        float scaleDown = maxWidth / _tutorialLabel->getWidth();
        _tutorialLabel->setScale(scaleDown);
    }
}

void GameScene::initWinScreen(){
    
    //Time
    int time = (int)(get<0>(_gameplayController.getStats()));
    string timeString = "";
    if (time > 86399){ // must be less than a day
        timeString  = "Long! >_<";
    }else if (time < 60){
        timeString += to_string(time) + " secs!";
    }
    else{
        int hours = 0;
        int minutes = 0;
        int seconds = time;
        
        while (seconds >= 3600){
            hours++;
            seconds -= 3600;
        }
        timeString += hours < 10 ? "0" : "";
        timeString += to_string(hours) + ":";
        
        while (seconds >= 60){
            minutes++;
            seconds -= 60;
        }
        timeString += minutes < 10 ? "0" : "";
        timeString += to_string(minutes) + ":";
        timeString += seconds < 10 ? "0" : "";
        timeString += to_string(seconds);
    }
    (std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("win.menu.time.value")))->setText(timeString);
    (std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("win.menu.enemies.value")))->setText(to_string(get<1>(_gameplayController.getStats())));
    (std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("win.menu.force.value")))->setText(to_string(get<2>(_gameplayController.getStats())));
    (std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("win.menu.iceberg.value")))->setText(to_string(get<3>(_gameplayController.getStats())));
    
    _winInit = true;
}

void GameScene::reset(){
    _isPaused = false;
    _pauseRequested = false;
    _restartRequested = false;
    _winInit = false;
    _played = false;
    _done = false;

    _curVol = 1.0f;
    
    _gameplayController.reset();
    _gameplayController.startGameplay();
}
