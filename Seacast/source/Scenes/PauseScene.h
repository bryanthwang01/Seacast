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

    bool _isOpen;
    bool _settingsOn;
    bool _resumeRequested;

public:
#pragma mark -
#pragma mark Constructors

    PauseScene() : cugl::scene2::Scene2(),
        _isOpen(false), _settingsOn(false), _resumeRequested(false) {}

    ~PauseScene() { dispose(); }

    void dispose() override;

    bool init(const std::shared_ptr<cugl::AssetManager>& assets);

#pragma mark -
#pragma mark Scene Control

    /** Open the pause overlay and activate the resume button */
    void open();

    /** Close the pause overlay and deactivate the resume button */
    void close();

    /** Returns true while the pause overlay is showing */
    bool isOpen() const { return _isOpen; }

    /** Returns true if the settings sub-panel is open */
    bool settingsOpen() const { return _settingsOn; }
    void setSettingsOpen(bool open) { _settingsOn = open; }

#pragma mark -
#pragma mark Gameplay Handling

    void update(float dt) override;
    void render() override;
};

#endif /* __PAUSE_SCENE_H__ */