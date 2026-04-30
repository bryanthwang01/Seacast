#include <cugl/cugl.h>
class GameplayController;
enum class TutorialState
{
    OpenDeck,
    DragWind,
    CloseDeck,
    MoveShip,
    EncounterEnemy,
    DragForce,
    CastForce,
    DragIce,
    CastIce,
    WizardRescue,
    Complete
};

class TutorialController
{
public:
    TutorialController(GameplayController* game);
    void tutorialStep();
    
private:
    GameplayController* _game;
    TutorialState _state;
};
