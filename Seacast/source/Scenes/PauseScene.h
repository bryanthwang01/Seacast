#ifndef __PAUSE_SCENE_H__
#define __PAUSE_SCENE_H__
#include <cugl/cugl.h>
#include <vector>

using namespace cugl;
using namespace std;

class PauseScene : public cugl::scene2::Scene2 {
protected:
    std::shared_ptr<cugl::AssetManager> _assets;
    std::shared_ptr<scene2::Button> _resumeButton;
    std::shared_ptr<cugl::scene2::Button> _menuButton;
    std::shared_ptr<cugl::scene2::Button> _restartButton;
    std::shared_ptr<cugl::scene2::Button> _exitButton;

    bool _isOpen;
    bool _settingsOn;
    bool _resumeRequested;
    bool _restartRequested;
    bool _exitRequested;

public:
    PauseScene() : cugl::scene2::Scene2(),
        _isOpen(false), _settingsOn(false),
        _resumeRequested(false), _restartRequested(false), _exitRequested(false) {}

    ~PauseScene() { dispose(); }

    void dispose() override;
    bool init(const std::shared_ptr<cugl::AssetManager>& assets);

    void open();
    void close();

    bool isOpen() const { return _isOpen; }
    bool settingsOpen() const { return _settingsOn; }
    void setSettingsOpen(bool open) { _settingsOn = open; }

    bool isResumeRequested() const { return _resumeRequested; }
    void clearResumeRequest() { _resumeRequested = false; }

    bool isRestartRequested() const { return _restartRequested; }
    void clearRestartRequest() { _restartRequested = false; }

    bool isExitRequested() const { return _exitRequested; }
    void clearExitRequest() { _exitRequested = false; }

    void update(float dt) override;
    void render() override;
};

#endif /* __PAUSE_SCENE_H__ */