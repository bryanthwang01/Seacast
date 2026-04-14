#include "SCApp.h"

using namespace cugl;
using namespace cugl::graphics;
using namespace cugl::scene2;

#define GAME_WIDTH  1280
#define GAME_HEIGHT 720

CU_ROOTCLASS(SeacastApp)

SeacastApp::SeacastApp() : Application(),
_loaded(false) {
    setName("Seacast");
    setOrganization("GDIAC");
    setAppId("edu.cornell.gdiac.code2");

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
    _assets->loadDirectory("json/loading.json");

    _level = JsonReader::alloc("json/Ocean Map 1.json")->readJson();
    _wave  = JsonReader::alloc("json/level.json")->readJson();

    _scene  = State::LOADING;
    _loaded = false;
    _loading.init(_assets, "json/assets.json");
    _loading.setSpriteBatch(_batch);
    _loading.start();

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

    Input::deactivate<Mouse>();

    Application::onShutdown();
}

void SeacastApp::onSuspend() {}
void SeacastApp::onResume()  {}

void SeacastApp::update(float dt) {
    if (!_loaded && _loading.isActive()) {
        CULog("loading");
        _loading.update(dt);

    } else if (!_loaded) {
        _loading.dispose();
        _loaded = true;

        _settings.init(_assets);
        _settings.setSpriteBatch(_batch);

        _pause.init(_assets);
        _pause.setSpriteBatch(_batch);

        _menu.init(_assets);
        _menu.setSpriteBatch(_batch);
        _menu.setActive(true);
        _menu.open();
        _scene = MENU;

    } else {
        switch (_scene) {

            case MENU:
                CULog("menu");
                if (_menu.isOpen()) {
                    _menu.update(dt);

                    if (_menu.settingsOpen()) {
                        if (!_settings.isActive()) {
                            _settings.setActive(true);
                        }
                        CULog("menu settings");
                        _settings.update(dt);

                        if (!_settings.isOpen()) {
                            _settings.setActive(false);
                            _menu.setSettingsOpen(false);
                        }
                    }
                } else {
                    _menu.setActive(false);
                    _menu.dispose();

                    _game.init(_assets, _level, _wave);
                    _game.setSpriteBatch(_batch);
                    _game.setActive(true);
                    _game.open();
                    _scene = GAME;
                    // Start deterministic loop immediately
                    setDeterministic(true);
                }
                break;

            case GAME:
                // When paused, update() handles pause/settings logic
                // (deterministic loop is off when paused)
                if (_game.isOpen() && _game.isPaused()) {
                    CULog("game paused");

                    if (_pause.settingsOpen()) {
                        if (!_settings.isActive()) {
                            _settings.setActive(true);
                        }
                        CULog("game settings");
                        _settings.update(dt);

                        if (!_settings.isOpen()) {
                            _settings.setActive(false);
                            _pause.setSettingsOpen(false);
                        }
                    } else {
                        _pause.update(dt);

                        if (!_pause.isOpen()) {
                            // Resume: re-enable game, restart deterministic loop
                            _game.resume();
                            setDeterministic(true);
                        }
                    }
                } else if (!_game.isOpen()) {
                    // Game exited — back to menu
                    _game.setActive(false);
                    _game.dispose();
                    setDeterministic(false);

                    _scene = MENU;
                    _menu.init(_assets);
                    _menu.setSpriteBatch(_batch);
                    _menu.setActive(true);
                }
                break;

            default:
                break;
        }
    }
}

/**
 * preUpdate runs inside the deterministic loop, AFTER input is polled.
 * Button callbacks fire before this, so _pauseRequested is already set here.
 */
void SeacastApp::preUpdate(float dt) {
    if (_scene != GAME || !_game.isOpen()) {
        setDeterministic(false);
        return;
    }

    // Pause button was pressed this frame — handle it before game logic
    if (_game.isPauseRequested()) {
        CULog("game paused");
        _game.pauseGame();
        _pause.open();
        setDeterministic(false);  // stop deterministic loop while paused
        return;
    }

    if (_game.isPaused()) {
        setDeterministic(false);
        return;
    }

    _game.preUpdate(dt);
}

void SeacastApp::fixedUpdate(Uint64 step) {
    if (_scene == GAME && !_game.isPaused()) {
        _game.fixedUpdate(step);
    } else {
        setDeterministic(false);
    }
}

void SeacastApp::postUpdate(float dt) {
    if (_scene == GAME && !_game.isPaused()) {
        float time = getFixedRemainder() / 1000000.0f;
        _game.postUpdate(time);
    } else {
        setDeterministic(false);
    }
}

void SeacastApp::draw() {
    switch (_scene) {
        case LOADING:
            _loading.render();
            break;

        case MENU:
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
            }
            break;

        default:
            break;
    }
}
