//
//  GLInputController.cpp
//  Geometry Lab
//
//  This class buffers in input from the devices and converts it into its
//  semantic meaning. If your game had an option that allows the player to
//  remap the control keys, you would store this information in this class.
//  That way, the main game scene does not have to keep track of the current
//  key mapping.
//
//  Author: Walker M. White
//  Version: 1/29/24
//
#include <cugl/cugl.h>
#include "InputController.h"

using namespace cugl;

#pragma mark Input Control
/**
 * Creates a new input controller.
 *
 * This constructor DOES NOT attach any listeners, as we are not
 * ready to do so until the scene is created. You should call
 * the {@link #init} method to initialize the scene.
 */
InputController::InputController() :
_active(false),
_currDown(false),
_prevDown(false),
_currDown2(false),
_prevDown2(false),
_mouseDown(false),
_mouseKey(0),
_touchDown1(false),
_touchDown2(false),
_touchKey(0),
_touchID1(-1),
_touchID2(-1),
_leftStickFinger(-1),
_rightStickFinger(-1)
{
}


/**
 * Initializes the control to support mouse or touch.
 *
 * This method attaches all of the listeners. It tests which
 * platform we are on (mobile or desktop) to pick the right
 * listeners.
 *
 * This method will fail (return false) if the listeners cannot
 * be registered or if there is a second attempt to initialize
 * this controller
 *
 * @return true if the initialization was successful
 */
bool InputController::init(Size screenSize, float joystickRadius, float dragThresh) {
    _screenSize = screenSize;
    _joystickRadius = joystickRadius;
    _dragThresholdDistance = dragThresh;
    _maxDragDist1 = 0.0f;
    _maxDragDist2 = 0.0f;
    _lastTap = std::make_tuple(Vec2(), Timestamp());
    
#ifdef CU_TOUCH_SCREEN
    Touchscreen* touch = Input::get<Touchscreen>();
    _touchKey = touch->acquireKey();
    touch->addBeginListener(_touchKey, [this](const TouchEvent& event,  bool focus) {
        this->touchDownCB(event,focus);
    });
    touch->addEndListener(_touchKey, [this](const TouchEvent& event,  bool focus) {
        this->touchUpCB(event, focus);
    });
    touch->addMotionListener(_touchKey, [this](const TouchEvent& event, const Vec2 previous, bool focus) {
        this->touchMotionCB(event, previous, focus);
    });
#else
    Mouse* mouse = Input::get<Mouse>();
    if (mouse) {
        mouse->setPointerAwareness(Mouse::PointerAwareness::DRAG);
        _mouseKey = mouse->acquireKey();
        mouse->addPressListener(_mouseKey,[this](const cugl::MouseEvent& event, Uint8 clicks, bool focus) {
            this->buttonDownCB(event,clicks,focus);
        });
        mouse->addReleaseListener(_mouseKey,[this](const cugl::MouseEvent& event, Uint8 clicks, bool focus) {
            this->buttonUpCB(event,clicks,focus);
        });
        mouse->addDragListener(_mouseKey,[this](const cugl::MouseEvent& event, const Vec2 previous, bool focus) {
            this->motionCB(event,previous,focus);
        });
        _active = true;
    }
#endif
    return _active;
}

/**
 * Disposes this input controller, deactivating all listeners.
 *
 * As the listeners are deactived, the user will not be able to
 * monitor input until the controller is reinitialized with the
 * {@link #init} method.
 */
void InputController::dispose() {
    if (_active) {
#ifdef CU_TOUCH_SCREEN
        Touchscreen* touch = Input::get<Touchscreen>();
        touch->removeBeginListener(_touchKey);
        touch->removeEndListener(_touchKey);
        touch->removeMotionListener(_touchKey);
#else
        Mouse* mouse = Input::get<Mouse>();
        mouse->removePressListener(_mouseKey);
        mouse->removeReleaseListener(_mouseKey);
        mouse->removeDragListener(_mouseKey);
        mouse->setPointerAwareness(Mouse::PointerAwareness::BUTTON);
#endif
        _active = false;
    }
}

/**
 * Updates the input controller for the latest frame.
 *
 * It might seem weird to have this method given that everything
 * is processed with call back functions.  But we need some way
 * to synchronize the input with the animation frame.  Otherwise,
 * how can we know what was the touch location *last frame*?
 * Maybe there has been no callback function executed since the
 * last frame. This method guarantees that everything is properly
 * synchronized.
 */
void InputController::update() {
    _prevDown = _currDown;
    
#ifdef CU_TOUCH_SCREEN
    _currDown = _touchDown1;
    _prevPos = _currPos;
    _currPos = _touchPos1;
    
    _prevDown2 = _currDown2;
    _currDown2 = _touchDown2;
    _prevPos2 = _currPos2;
    _currPos2 = _touchPos2;
#else
    _currDown = _mouseDown;
    _prevPos = _currPos;
    _currPos = _mousePos;
#endif
//    // Debug logging to verify input behavior
//    if (didPress(1)) {
//        CULog("InputController: PRESS at (%f, %f)", _currPos.x, _currPos.y);
//    }
//    if (isDown(1)) {
//        CULog("InputController: DOWN at (%f, %f)", _currPos.x, _currPos.y);
//    }
//    if (didRelease(1)) {
//        CULog("InputController: RELEASE at (%f, %f)", _currPos.x, _currPos.y);
//    }
//#ifdef CU_TOUCH_SCREEN
//    // Debug logging to verify input behavior
//    if (didPress(2)) {
//        CULog("InputController2: PRESS at (%f, %f)", _currPos2.x, _currPos2.y);
//    }
//    if (isDown(2)) {
//        CULog("InputController2: DOWN at (%f, %f)", _currPos2.x, _currPos2.y);
//    }
//    if (didRelease(2)) {
//        CULog("InputController2: RELEASE at (%f, %f)", _currPos2.x, _currPos2.y);
//    }
//#endif

    // Reset gesture flags each frame
    _doubleTap = false;
    _tapThisFrame = false;
    _swipeThisFrame = false;
    _swipeDelta = Vec2::ZERO;

    _leftStick = Vec2::ZERO;
    _rightStick = Vec2::ZERO;

    // Helper to determine if a start position is in the left joystick zone
    auto isJoystickZone = [this](const Vec2& pos) {
        return (pos.y >= 2 * _screenSize.height / 3 && pos.x <= _screenSize.width / 3 && pos.x >= _joystickRadius);
    };

    // Process both fingers independently
    for (int i = 1; i <= 2; ++i) {
        bool press = didPress(i);
        bool down = isDown(i);
        bool release = didRelease(i);
        Vec2 curr = getPosition(i);

        Vec2& startPos = (i == 1) ? _startPos1 : _startPos2;
        float& maxDrag = (i == 1) ? _maxDragDist1 : _maxDragDist2;

        if (press) {
            startPos = curr;
            maxDrag = 0.0f;
            if (isJoystickZone(startPos)) {
#ifdef CU_TOUCH_SCREEN
                _leftStickFinger = (i == 1) ? _touchID1 : _touchID2;
#else
                _leftStickFinger = 0;
#endif
                _leftStickBase = startPos;
                _leftStickPos = curr;
            }
        }
        else if (down) {
            float currentDist = (curr - startPos).length();
            if (currentDist > maxDrag) {
                maxDrag = currentDist;
            }

            if (isJoystickZone(startPos)) {
                _leftStickPos = curr;
                Vec2 dir = curr - startPos;
                dir.y = -dir.y;
                
                if (dir.lengthSquared() > 0) {
                    dir.normalize();
                }
                _leftStick = dir;
            }
        }
        else if (release) {
            if (isJoystickZone(startPos)) {
                _leftStickFinger = -1;
            } else {
                // Not in joystick area -> Action (tap or swipe)
                _tapPos = startPos;
                
                if (maxDrag < _dragThresholdDistance) {
                    // Tap / Double Tap
                    Vec2 lastPos = get<0>(_lastTap);
                    Timestamp lastTime = get<1>(_lastTap);
                    _doubleTap = (abs(lastPos.x - _tapPos.x) <= DOUBLETAPDIST && abs(lastPos.y - _tapPos.y) <= DOUBLETAPDIST) && (Timestamp::ellapsedMillis(lastTime, _currTime) <= DOUBLETAPTIME);
                    _tapThisFrame = !_doubleTap;
                    
                    if (_doubleTap) {
                        _doubleTapPos = (lastPos + _tapPos) / 2;
                        _lastTap = std::make_tuple(Vec2(-1000,-1000), Timestamp());
                    } else {
                        _lastTap = std::make_tuple(_tapPos, _currTime);
                    }
                } else {
                    // Swipe
                    _swipeThisFrame = true;
                    _swipeDelta = curr - startPos;
                }
            }
        }
    }
    
    // Double tap debug logging to verify input behavior
//    if (didTap()) {
//        CULog("InputController: Tap at (%f, %f)", _tapPos.x, _tapPos.y);
//    }
//    if (didDoubleTap()) {
//        CULog("InputController: Double Tap at (%f, %f)", _doubleTapPos.x, _doubleTapPos.y);
//    }
}

#pragma mark -
#pragma mark Mouse Callbacks
/**
 * Call back to execute when a mouse button is first pressed.
 *
 * This function will record a press only if the left button is pressed.
 *
 * @param event     The event with the mouse information
 * @param clicks    The number of clicks (for double clicking)
 * @param focus     Whether this device has focus (UNUSED)
 */
void InputController::buttonDownCB(const cugl::MouseEvent& event, Uint8 clicks, bool focus) {
    // Only recognize the left mouse button
    if (!_mouseDown && event.buttons.hasLeft()) {
        _mouseDown = true;
        _mousePos = event.position;
    }
}

/**
 * Call back to execute when a mouse button is first released.
 *
 * This function will record a release for the left mouse button.
 *
 * @param event     The event with the mouse information
 * @param clicks    The number of clicks (for double clicking)
 * @param focus     Whether this device has focus (UNUSED)
 */
void InputController::buttonUpCB(const cugl::MouseEvent& event, Uint8 clicks, bool focus) {
    // Only recognize the left mouse button
    if (_mouseDown && event.buttons.hasLeft()) {
        _mouseDown = false;
        _currTime = event.timestamp;
    }
}

/**
 * Call back to execute when the mouse moves.
 *
 * This input controller sets the pointer awareness only to monitor a mouse
 * when it is dragged (moved with button down), not when it is moved. This
 * cuts down on spurious inputs. In addition, this method only pays attention
 * to drags initiated with the left mouse button.
 *
 * @param event     The event with the mouse information
 * @param previous  The previously reported mouse location
 * @param focus     Whether this device has focus (UNUSED)
 */
void InputController::motionCB(const cugl::MouseEvent& event, const Vec2 previous, bool focus) {
    if (_mouseDown) {
        _mousePos = event.position;
    }
}
    
#pragma mark Touch Callbacks
void InputController::touchDownCB(const TouchEvent& event, bool focus) {
    if (!_touchDown1 && _touchID1 == -1) {
            _touchID1 = event.touch;
            _touchDown1 = true;
            _touchPos1 = event.position;

    }
    else if (!_touchDown2 && _touchID2 == -1){
            _touchID2 = event.touch;
            _touchDown2 = true;
            _touchPos2 = event.position;
    }
}
void InputController::touchUpCB(const TouchEvent& event, bool focus) {
    if (_touchDown1 && event.touch == _touchID1) {
        _touchID1 = -1;
        _touchDown1 = false;
    }else if (_touchDown2 && event.touch == _touchID2){
        _touchID2 = -1;
        _touchDown2 = false;
    }
    _currTime = event.timestamp;
}
void InputController::touchMotionCB(const TouchEvent& event, const Vec2 previous, bool focus) {
    if (_touchDown1 && event.touch == _touchID1) {
        _touchPos1 = event.position;
    }
    else if (_touchDown2 && event.touch == _touchID2){
        _touchPos2 = event.position;
    }
}
