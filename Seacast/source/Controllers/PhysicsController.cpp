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
    
    _toDestroy.clear();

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
	BodyData* obs1 = reinterpret_cast<BodyData*>(
		contact->GetFixtureA()->GetBody()->GetUserData().pointer);
	BodyData* obs2 = reinterpret_cast<BodyData*>(
		contact->GetFixtureB()->GetBody()->GetUserData().pointer);

	if (obs1 == nullptr || obs2 == nullptr) return;
    

    if ((obs1->type == ObjectType::PLAYER && obs2->type == ObjectType::OBSTACLE) || (obs2->type == ObjectType::PLAYER && obs1->type == ObjectType::OBSTACLE))
    {

        _toDestroy.insert(obs1);
        _toDestroy.insert(obs2);
    }
    if ((obs1->type == ObjectType::PLAYER && obs2->type == ObjectType::PROJECTILE) || (obs2->type == ObjectType::PLAYER && obs1->type == ObjectType::PROJECTILE))
    {
        _toDestroy.insert(obs1);
        _toDestroy.insert(obs2);
    }
}

void PhysicsController::update(float dt) {
    if(_toDestroy.size() > 0)
        _toDestroy.clear();
	_world->update(dt);
}
