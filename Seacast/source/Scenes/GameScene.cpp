#include <cugl/cugl.h>
#include "GameScene.h"

using namespace cugl;
using namespace std;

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

    buildGeometry();

    Size dimen = getSize();
    
    std::shared_ptr<scene2::SceneNode> uiScene = _assets->get<scene2::SceneNode>("game ui");
    if (uiScene != nullptr)
    {
        uiScene->setContentSize(dimen);
        uiScene->doLayout();
        addChild(uiScene);
        
        _wave = std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("game ui.middle.wave"));
        if (_wave != nullptr){
            _wave->setVisible(true);
        }
        
        
        _enemiesRemaining = std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("game ui.middle.enemies"));
        if (_enemiesRemaining != nullptr){
            _enemiesRemaining->setVisible(true);
        }
        
        
        _pauseButton = std::dynamic_pointer_cast<scene2::Button>(_assets->get<scene2::SceneNode>("game ui.right.pause"));
        if (_pauseButton != nullptr){
            _pauseButton->setVisible(true);
        }
        // Listener only sets the flag — SCApp reads it and calls pauseGame()
        _pauseButton->addListener([this](const std::string &name, bool down)
                                  {
            //CULog("pause button pressed: down=%d", down);
            if (!down && !_isPaused) {
                _pauseRequested = true;
            } });
        
        _totalWizards = std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("game ui.left.number"));
        if (_totalWizards != nullptr){
            _totalWizards->setVisible(true);
            //CULog("Wizard UI good");
        }else{
            //CULog("Wizard UI BAD");
        }
        _wizardIcon = std::dynamic_pointer_cast<scene2::SceneNode>(_assets->get<scene2::SceneNode>("game ui.left.wizards"));
        if (_wizardIcon != nullptr){
            _wizardIcon->setVisible(true);
            //CULog("Wizard UI good");
        }else{
            //CULog("Wizard UI BAD");
        }
        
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
    
    std::shared_ptr<scene2::SceneNode> win = _assets->get<scene2::SceneNode>("win");
    if (win != nullptr)
    {
        win->setContentSize(dimen);
        win->doLayout();
        addChild(win);
        
        _winMessage = std::dynamic_pointer_cast<scene2::Label>(_assets->get<scene2::SceneNode>("win.win"));
        if (_winMessage != nullptr)
            _winMessage->setVisible(false);
    }
    
    _loseMessage = _assets->get<scene2::SceneNode>("lose");
    _loseMessage->setContentSize(dimen);
    _loseMessage->doLayout();
    addChild(_loseMessage);
    _loseMessage->setVisible(false);
    
    Vec2 pos = _loseMessage->getChildByName("background")->getPosition();
    _loseMessage->getChildByName("background")->setContentSize(dimen.width/2, 4*dimen.height/5);
    _loseMessage->getChildByName("background")->setPosition(pos);
    pos = _loseMessage->getChildByName("menu")->getPosition();
    _loseMessage->getChildByName("menu")->setContentSize(dimen.width/2, 4*dimen.height/5);
    _loseMessage->getChildByName("menu")->setPosition(pos);
    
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
        }
    });
    
    
    
    std::shared_ptr<cugl::graphics::Font> font = assets->get<cugl::graphics::Font>("trade windsRegular100");
    _tutorialLabel = std::make_shared<cugl::scene2::Label>();
    _tutorialLabel->initWithText("THIS SHOULD BE THE BEGINNING OF SEACAST TUTORIAL", font);

    _tutorialLabel->setHorizontalAlignment(cugl::graphics::HorizontalAlign::CENTER);
    
    _tutorialLabel->setAnchor(Vec2(0.5f, 0.5f));
    _tutorialLabel->setPosition(Vec2(getSize().width * 0.5f,
                                     getSize().height * 0.2f));

    _tutorialLabel->setForeground(Color4::BLACK);
    _tutorialLabel->setVisible(false);

    _ui->addChild(_tutorialLabel);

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
    Scene2::dispose();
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

void GameScene::preUpdate(float dt, float musicVolume, float sfxVolume)
{
    _gameplayController.update(dt);
    _gameplayController.setMusicVolume(musicVolume);
    _gameplayController.setSFXVolume(sfxVolume);
    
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
    
    if (_gameplayController.getGameState() == 2)
    {
        if (!_winMessage->isVisible())
        {
            _winMessage->setVisible(true);
        }
    }
    
    //UI
    if (_gameplayController.deckIsOpen()){
        if (_wave->isVisible()){
            _wave->setVisible(false);
        }
        if (_enemiesRemaining->isVisible()){
            _enemiesRemaining->setVisible(false);
        }
        if (_force->isVisible()){
            _force->setVisible(false);
        }
        if (_iceberg->isVisible()){
            _iceberg->setVisible(false);
        }
        _totalWizards->setVisible(false);
        _wizardIcon->setVisible(false);
    }else{
        //top screen ui
        if (!_wave->isVisible()){
            _wave->setVisible(true);
        }
        _wave->setText("Wave " + to_string(_gameplayController.getWave()+1));
        if (!_enemiesRemaining->isVisible()){
            _enemiesRemaining->setVisible(true);
        }
        _enemiesRemaining->setText("Enemies: " + to_string(_gameplayController.getEnemiesRemaining()));
        _totalWizards->setVisible(true);
        _wizardIcon->setVisible(true);
        _totalWizards->setText("x" + to_string(_gameplayController.getWizardNum()));
        
        //bottom screen ui
        if (!_force->isVisible()){
            _force->setVisible(true);
        }
        if (!_iceberg->isVisible()){
            _iceberg->setVisible(true);
        }
        updateCooldowns();
    }
    
}

void GameScene::fixedUpdate(Uint64 step) {}

void GameScene::postUpdate(float remain)
{
    if (_isPaused)
        return;

    _gameplayController.postUpdate(remain);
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

void GameScene::buildGeometry() {}

void GameScene::setTutorialText(std::string text)
{
    if (_tutorialLabel == nullptr)
        return;

    _tutorialLabel->setVisible(true);
    _tutorialLabel->setText(text);

}
