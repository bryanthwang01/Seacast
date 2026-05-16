#include <cugl/cugl.h>
#include "TutorialController.h"

TutorialController::TutorialController(GameplayController* game): _game(game), _state(TutorialState::OpenDeck) {}

void TutorialController::tutorialStep()
{
    switch(_state)
    {
        case TutorialState::OpenDeck:
        {
            CULog("Double tap on the ship to open the deck");
            if (_game->deckIsOpen())
            {
                _state = TutorialState::DragWind;
            }
            break;
        }
        
        case TutorialState::DragWind:
        {
            CULog("Drag the wizard to 'Wind' slot");
            if (_game->getSpellNum()[0] != 0) // get speed num
            {
                _state = TutorialState::CloseDeck;
            }
            break;
        }
            
        case TutorialState::CloseDeck:
        {
            CULog("Double tap the screen to close the deck");
            if (!_game->deckIsOpen())
            {
                _state = TutorialState::MoveShip;
            }
            break;
        }
            
        case TutorialState::MoveShip:
        {
            CULog("Use the left-bottom joystick to move");
            if (_game->isShipDisplaced()) // test the user path
            {
                _state = TutorialState::EncounterEnemy;
            }
            break;
        }
            
        case TutorialState::EncounterEnemy:
        {
            CULog("Now you encountered an enemy!");
            if (_game->getEnemiesRemaining() > 0)
            {
                _state = TutorialState::DragForce;
            }
            break;
        }
            
        case TutorialState::DragForce:
        {
            CULog("Drag the wizard to 'Force' slot");
            if (_game->getSpellNum()[1] != 0) // get force num
            {
                _state = TutorialState::CastForce;
            }
            break;
        }
            
        case TutorialState::CastForce:
        {
            CULog("Swipe from the ship to enemy to cast the force spell");
            if (_game->forceIsCast()) // cast force
            {
                _state = TutorialState::DragIce;
            }
            break;
        }
        
        case TutorialState::DragIce:
        {
            CULog("You can also try other spells, what about ice?");
            if (_game->getSpellNum()[2] != 0) // get ice num
            {
                _state = TutorialState::CastIce;
            }
            break;
        }
            
        case TutorialState::CastIce:
        {
            CULog("Tap on the screen to spawn an iceberg there");
            if (_game->iceIsCast()) // cast ice
            {
                _state = TutorialState::WizardRescue;
            }
            break;
        }
            
        case TutorialState::WizardRescue:
        {
            CULog("Tap on the floating wizard to rescue them");
            if (_game->wizardIsRescued()) // test if the user rescued a wizard
            {
                _state = TutorialState::Complete;
            }
            break;
        }
            
        case TutorialState::Complete:
        {
            CULog("Now you completed the tutorial!");
            break;
        }
    }
}

std::string TutorialController::getCurrentText()
{
    switch (_state)
    {
        case TutorialState::OpenDeck:
            return string("Double tap on the ship\nto open the deck");
        
        case TutorialState::DragWind:
            return string("Drag the wizard to 'Wind' slot");
            
        case TutorialState::CloseDeck:
            return string("Double tap the screen to close the deck");
            
        case TutorialState::MoveShip:
            return string("Use the left-bottom joystick to move");
            
        case TutorialState::EncounterEnemy:
            return string("Now you encountered an enemy!");
            
        case TutorialState::DragForce:
            return string("Drag the wizard to 'Force' slot");
            
        case TutorialState::CastForce:
            return string("Swipe from the ship to enemy\nto cast the force spell");
        
        case TutorialState::DragIce:
            return string("You can also try other spells,\nwhat about ice?");
            
        case TutorialState::CastIce:
            return string("Tap on the screen to\nspawn an iceberg there");
            
        case TutorialState::WizardRescue:
            return string("Tap on the floating wizard\nto rescue them");
            
        case TutorialState::Complete:
            return string("Now you completed the tutorial!");
        
        default:
            return string("");
    }
}
