LOCAL_PATH  := $(call my-dir)
CURR_DEPTH  := ..
CUGL_OFFSET := ../../../../../../cugl

########################
#
# Main Application Entry
#
########################
CUGL_PATH := $(LOCAL_PATH)/$(CURR_DEPTH)/$(CUGL_OFFSET)
SDL3_PATH := $(CUGL_PATH)/sdlapp
PROJ_PATH := $(LOCAL_PATH)/${CURR_DEPTH}/../../../../..

include $(CLEAR_VARS)

LOCAL_MODULE := main
LOCAL_C_INCLUDES := $(CUGL_PATH)/include
LOCAL_C_INCLUDES += $(SDL3_PATH)/include
LOCAL_C_INCLUDES += $(CUGL_PATH)/external/libdatachannel/include
LOCAL_C_INCLUDES += $(CUGL_PATH)/external/box2d/include
LOCAL_C_INCLUDES += $(CUGL_PATH)/external/poly2tri
LOCAL_C_INCLUDES += $(PROJ_PATH)/source/Models
LOCAL_C_INCLUDES += $(PROJ_PATH)/source/Controllers
LOCAL_C_INCLUDES += $(PROJ_PATH)/source
LOCAL_C_INCLUDES += $(PROJ_PATH)/source/Scenes


# Add your application source files here.
LOCAL_PATH = $(PROJ_PATH)
LOCAL_SRC_FILES := $(subst $(LOCAL_PATH)/,, \
	$(LOCAL_PATH)/source/SCApp.cpp \
	$(LOCAL_PATH)/source/Scenes/SettingsScene.cpp \
	$(LOCAL_PATH)/source/Scenes/MenuScene.cpp \
	$(LOCAL_PATH)/source/Scenes/LoadingScene.cpp \
	$(LOCAL_PATH)/source/Scenes/GameScene.cpp \
	$(LOCAL_PATH)/source/Scenes/PauseScene.cpp \
	$(LOCAL_PATH)/source/Models/Obstacle.cpp \
	$(LOCAL_PATH)/source/Models/Projectile.cpp \
	$(LOCAL_PATH)/source/Models/Wizard.cpp \
	$(LOCAL_PATH)/source/Models/Field.cpp \
	$(LOCAL_PATH)/source/Models/Enemy.cpp \
	$(LOCAL_PATH)/source/Models/PlayerShip.cpp \
	$(LOCAL_PATH)/source/Controllers/AudioController.cpp \
	$(LOCAL_PATH)/source/Controllers/InputController.cpp \
	$(LOCAL_PATH)/source/Controllers/PhysicsController.cpp \
	$(LOCAL_PATH)/source/Controllers/AIController.cpp \
	$(LOCAL_PATH)/source/Controllers/DeckController.cpp \
	$(LOCAL_PATH)/source/Controllers/GameplayController.cpp)

# Link in CUGL and SDL3
LOCAL_STATIC_LIBRARIES := CUGL

LOCAL_LDLIBS := -lEGL -lGLESv1_CM -lGLESv2 -lGLESv3 -lOpenSLES -llog -landroid
include $(BUILD_SHARED_LIBRARY)
