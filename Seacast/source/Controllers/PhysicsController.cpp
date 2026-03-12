#include "PhysicsController.h"
using namespace cugl;

bool PhysicsController::init(const Size& display) {
	_world = std::make_shared<physics2::ObstacleWorld>();
	_world->init(Rect(Vec2(0, 0), Vec2(display.width/PHYSICS_SCALE, display.height/PHYSICS_SCALE)), Vec2(0, 0));

	_world->activateCollisionCallbacks(true);
	_world->activateFilterCallbacks(true);
	_world->onBeginContact = [this](b2Contact* contact) { this->handleCollision(contact); };
	//_world->shouldCollide = [this]

	return true;
}

Rect PhysicsController::getWorldSize() const {
	return _world->getBounds();
}

void PhysicsController::addObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	_world->addObstacle(obs);
}

void PhysicsController::handleCollision(b2Contact* contact) {
	b2Body* body1 = contact->GetFixtureA()->GetBody();
	b2Body* body2 = contact->GetFixtureB()->GetBody();

	// TODO: figure out how to connect bodies to our classes!
}

void PhysicsController::update(float dt) {
	_world->update(dt);
}
