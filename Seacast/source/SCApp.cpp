#include "SCApp.h"
#include <stdio.h>
#include <cugl/audio/CUAudioEngine.h>
#include <cugl/audio/CUAudioQueue.h>

using namespace cugl;
using namespace cugl::graphics;
using namespace cugl::scene2;
using namespace audio;

#define GAME_WIDTH  1280
#define GAME_HEIGHT 720

CU_ROOTCLASS(SeacastApp)

SeacastApp::SeacastApp() : Application(), _loaded(false){
    setName("Seacast2");
    setOrganization("Cloud9");
    setAppId("edu.cornell.gdiac.cloud9.seacast.A87957CMJY");

    setHighDPI(true);
    setResizable(false);
    setVSync(true);

    setDisplaySize(GAME_WIDTH, GAME_HEIGHT);
    setFPS(120.0f);

    setClearColor(Color4(192, 192, 192));
}

void SeacastApp::onStartup() {
    
    _assets = AssetManager::alloc();
    _batch  = SpriteBatch::alloc();
    auto cam = OrthographicCamera::alloc(getDisplaySize());

#ifdef CU_MOBILE
    Input::activate<Touchscreen>();
#else
    Input::activate<Mouse>();
#endif

    _assets->attach<Font>(FontLoader::alloc()->getHook());
    _assets->attach<Texture>(TextureLoader::alloc()->getHook());
    _assets->attach<JsonValue>(JsonLoader::alloc()->getHook());
    _assets->attach<WidgetValue>(WidgetLoader::alloc()->getHook());
    _assets->attach<scene2::SceneNode>(Scene2Loader::alloc()->getHook());
    _assets->attach<Sound>(SoundLoader::alloc()->getHook());
    _assets->loadDirectory("json/loading.json");

    _level = JsonReader::alloc("json/Ocean Map 3.json")->readJson();
    _wave  = JsonReader::alloc("json/level.json")->readJson();
    
    std::string path = cugl::Application::get()->getSaveDirectory() + "settings.json";
    
    //Initialize the settings json on first open
    _savedSettings  = cugl::filetool::file_exists(path) ? JsonReader::alloc(path)->readJson() : JsonReader::alloc("json/default_settings.json")->readJson();;

    _scene  = State::LOADING;
    _loaded = false;
    _menusInitd = false;
    _loading.setSpriteBatch(_batch);
    _loading.init(_assets, "json/assets.json");
    
    AudioEngine::start();
//    AudioEngine::get()->getMusicQueue()->setListener([this](const std::string id, bool succes) {
//            });
//            AudioEngine::get()->setListener([this](const std::string key, bool succes) {
//            });
    
    Application::onStartup();
}

void SeacastApp::onShutdown() {
    _loading.dispose();
    _game.dispose();
    _menu.dispose();
    _settings.dispose();
    _pause.dispose();
    _assets = nullptr;
    _batch  = nullptr;
    
    _level = nullptr;
    _wave = nullptr;
    
    _savedSettings = nullptr;

    // Shutdown input
#ifdef CU_TOUCH_SCREEN
    Input::deactivate<Touchscreen>();
#else
    Input::deactivate<Mouse>();
#endif
    
    AudioEngine::stop();
    Application::onShutdown();
}

void SeacastApp::onSuspend() {
    AudioEngine::get()->pause();
    _game.pauseGame();
}
void SeacastApp::onResume()  {
    AudioEngine::get()->resume();
}

void SeacastApp::update(float dt) {
    if (!_loading.isComplete()) {
        _loading.update(dt);

    } else if (!_loaded) {
        if (!_menusInitd){
            _settings.init(_assets, _savedSettings);
            _settings.setSpriteBatch(_batch);
            
            _pause.init(_assets);
            _pause.setSpriteBatch(_batch);
            
            _menu.init(_assets);
            _menu.setSpriteBatch(_batch);
            _menu.setActive(true);
            _menusInitd = true;
        }
        _loading.update(dt);
        _loaded = _loading.isFaded();
        if (_loaded){
            _loading.dispose();
            _menu.open();
            _scene = MENU;
        }
    } else {
        switch (_scene) {
            case MENU:
                if (_menu.isOpen()) {
                    _menu.update(dt, _settings.getMusicVolume());

                    // Initialize the game scene in the background as soon as the transition out of menu starts
                    if (_menu.isTransitioning() && !_game.isActive()) {
                        _game.init(_assets, _level, _wave);
                        _game.setSpriteBatch(_batch);
                        _game.setActive(true);
                        
                        // Update the game ONE TIME to fully initialize
                        _game.update(dt, _settings.getMusicVolume(), _settings.getSFXVolume());
                    }
                    
                    if (_menu.settingsOpen()) {
                        if (!_settings.isActive()) {
                            _settings.setActive(true);
                            _settings.open();
                        }
                        
                        _settings.update(dt);
                        
                        if (!_settings.isOpen()) {
                            _settings.setActive(false);
                            _settings.update(dt);
                            _menu.setSettingsOpen(false);
                        }
                    }
                } else {
                    _menu.setActive(false);
                    _tutorialActive = _menu.isTutorial();
                    _menu.dispose();

                    if (!_game.isActive()) {
                        _game.init(_assets, _level, _wave);
                        _game.setSpriteBatch(_batch);
                        _game.setActive(true);
                        _game.update(dt, _settings.getMusicVolume(), _settings.getSFXVolume());
                    }
                    
                    _game.open();
                    _scene = GAME;
                    if (_tutorialActive)
                        _tutorial = new TutorialController(_game.getGameplay());
                }
                break;
                
            case GAME:
                
                if (_game.isOpen()) {
                    _game.update(dt, _settings.getMusicVolume(), _settings.getSFXVolume());
                    if (_tutorialActive && !_game.isPaused())
                    {
                        _tutorial->tutorialStep();
                        _game.setTutorialText(_tutorial->getCurrentText());
                    }
                    
                    if (_game.isPauseRequested()) {
                        _game.pauseGame();
                        _pause.open();
                        return;
                    }
                    if (_game.isPaused()){
                        _pause.update(dt);
                        
                        // Resume
                        if (!_pause.isOpen()) {
                            _game.resume();
                            _pause.close();
                        }
                        
                        if (_pause.settingsOpen()) {
                            if (!_settings.isActive()) {
                                _settings.open();
                                _settings.setActive(true);
                            }
                            
                            _settings.update(dt);
                            
                            if (!_settings.isOpen()) {
                                _settings.setActive(false);
                                _settings.update(dt);
                                _pause.setSettingsOpen(false);
                            }
                        }
                        
                        // Restart
                        if (_pause.isRestartRequested()) {
                            _pause.clearRestartRequest();
                            _pause.close();
                            _game.setActive(false);
                            _game.dispose();
                            
                            _game.init(_assets, _level, _wave);
                            _game.setSpriteBatch(_batch);
                            _game.setActive(true);
                            _game.open();
                            //_game.reset();
                        }
                        
                        // Exit to menu
                        if (_pause.isExitRequested()) {
                            _pause.clearExitRequest();
                            _pause.close();
                            _game.setActive(false);
                            _game.dispose();
                            
                            _tutorialActive = false;
                            _scene = MENU;
                            _menu.init(_assets);
                            _menu.setSpriteBatch(_batch);
                            _menu.setActive(true);
                            _menu.open();
                        }
                    }else if (_game.isOver()){
                        if (_game.isRestartRequested()){ //restart
                            _game.setActive(false);
                            _game.dispose();
                            
                            _game.init(_assets, _level, _wave);
                            _game.setSpriteBatch(_batch);
                            _game.setActive(true);
                            _game.open();
                            
                        }else if (_game.isSettingsOpen()){ //settings
                            if (!_settings.isActive()) {
                                _settings.open();
                                _settings.setActive(true);
                            }
                            
                            _settings.update(dt);
                            
                            if (!_settings.isOpen()) {
                                _settings.setActive(false);
                                _settings.update(dt);
                                _game.closeSettings();
                            }
                        }
                    }
                        
                }else { //back to menu
                    _game.setActive(false);
                    _game.dispose();
                    CULog("exit");
                    _tutorialActive = false;
                    _scene = MENU;
                    _menu.init(_assets);
                    _menu.setSpriteBatch(_batch);
                    _menu.setActive(true);
                    _menu.open();
                }
                break;

            default:
                break;
        }
    }
}

void SeacastApp::draw() {
    switch (_scene) {
        case LOADING:
            if (_loading.isComplete() && !_loaded){ //Allow fade out
                _menu.render();
            }
            _loading.render();
            break;

        case MENU:
            // If the game has been initialized during the transition, draw it behind the menu
            if (_game.isActive()) {
                _game.render();
            }

            // Draw the menu on top of the game scene
            _menu.render();

            if (_menu.settingsOpen()) {
                _settings.render();
            }
            break;

        case GAME:
            _game.render();
            if (_game.isPaused()) {
                if (_pause.settingsOpen()) {
                    _settings.render();
                } else {
                    _pause.render();
                }
            }else if (_game.isOver()){
                if(_game.isSettingsOpen()){
                    _settings.render();
                }
            }
            break;

        default:
            break;
    }
}
