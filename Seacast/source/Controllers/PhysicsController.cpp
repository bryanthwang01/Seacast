#include "PhysicsController.h"
using namespace cugl;

bool PhysicsController::init(const Size& display) {
	_world = std::make_shared<physics2::ObstacleWorld>();
	Rect bounds = Rect(Vec2(0, 0), Vec2(display.width / PHYSICS_SCALE, display.height / PHYSICS_SCALE));
	_world->init(bounds, Vec2(0, 0));
	createWorldBounds(bounds);

	_world->activateCollisionCallbacks(true);
	_world->activateFilterCallbacks(true);
	_world->onBeginContact = [this](b2Contact* contact) { this->handleCollision(contact); };
	_world->shouldCollide = [this](b2Fixture* a, b2Fixture* b) { return this->testForCollision(a, b); };

	return true;
}

void PhysicsController::createWorldBounds(const Rect& bounds) {
	float thickness = 1.0f; // 1 meter thick walls

	auto bottom = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMinY()),
		Size(bounds.size.width, thickness));
	auto top = physics2::BoxObstacle::alloc(Vec2(bounds.getMidX(), bounds.getMaxY()),
		Size(bounds.size.width, thickness));
	auto left = physics2::BoxObstacle::alloc(Vec2(bounds.getMinX(), bounds.getMidY()),
		Size(thickness, bounds.size.height));
	auto right = physics2::BoxObstacle::alloc(Vec2(bounds.getMaxX(), bounds.getMidY()),
		Size(thickness, bounds.size.height));
	walls = { bottom, top, left, right };

	for (auto& wall : walls) {
		wall->setBodyType(b2_staticBody);
		_world->addObstacle(wall);
		wall->setName("wall"); 
	}
}

Rect PhysicsController::getWorldSize() const {
	return _world->getBounds();
}

void PhysicsController::addObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	_world->addObstacle(obs);
}

bool PhysicsController::testForCollision(b2Fixture* a, b2Fixture* b) {
	return true;
}

void PhysicsController::handleCollision(b2Contact* contact) {
	CULog("OW");
	physics2::Obstacle* obs1 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureA()->GetBody()->GetUserData().pointer);
	physics2::Obstacle* obs2 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureB()->GetBody()->GetUserData().pointer);

	if (obs1 == nullptr || obs2 == nullptr) return;
	if (obs1->getName() > obs2->getName()) std::swap(obs1, obs2); 
	// Remove redundancies in comparisons
	// obs1 should now always be whichever name is first alphabetically
	

	//if (obs2->getName() == "wall") {
	//	// NOTE: this is bad code and assumes that no entities will be named lower alphabetically than "wall"
	//	// This should be changed in the future

	//	obs1->
	//}

}

void PhysicsController::update(float dt) {
	_world->update(dt);
}
