#include "PhysicsController.h"
using namespace cugl;

bool PhysicsController::init(const Size& display) {
	_world = std::make_shared<physics2::ObstacleWorld>();
	Rect bounds = Rect(Vec2(0, 0), Vec2(display.width / PHYSICS_SCALE, display.height / PHYSICS_SCALE));
	_world->init(bounds, Vec2(0, 0));
	createWorldBounds(bounds);

	_world->activateCollisionCallbacks(true);
	_world->activateFilterCallbacks(true);
	_world->onBeginContact = [this](b2Contact* contact) { this->detectCollision(contact); };
	_world->shouldCollide = [this](b2Fixture* a, b2Fixture* b) { return this->testForCollision(a, b); };
    
    //_toDestroy.clear();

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
		b2Filter filter;
		filter.categoryBits = PhysicsController::CollisionCategory::WALL;
		filter.maskBits = 0xFFFF;
		filter.groupIndex = 0;
		wall->setFilterData(filter); 
	}
}

Rect PhysicsController::getWorldSize() const {
	return _world->getBounds();
}

void PhysicsController::addObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	_world->addObstacle(obs);
}

void PhysicsController::removeObstacle(shared_ptr<physics2::PolygonObstacle> obs) {
	if (_world == nullptr || obs == nullptr) {
		return;
	}
	_world->removeObstacle(std::static_pointer_cast<physics2::Obstacle>(obs));
}

bool PhysicsController::testForCollision(b2Fixture* a, b2Fixture* b) {
	return true;
}

PhysicsController::CollisionReport PhysicsController::projectileCollision(
	Projectile* proj, physics2::Obstacle* other) {
	//(void)proj;
	//(void)other;

	// TODO: based on what the other is, create a report for all things that need to be added/destroyed
	CollisionReport report;
	return report;
}

PhysicsController::CollisionReport PhysicsController::fieldCollision(
	Field* field, physics2::Obstacle* other) {
	//(void)field;
	//(void)other;
	CollisionReport report;
	return report;
}

PhysicsController::CollisionReport PhysicsController::enemyCollision(
	Enemy* enemy, physics2::Obstacle* other) {
	//(void)enemy;
	//(void)other;
	CollisionReport report;
	return report;
}

PhysicsController::CollisionReport PhysicsController::obstacleCollision(
	Obstacle* obs, physics2::Obstacle* other) {
	//(void)obs;
	//(void)other;
	CollisionReport report;
	return report;
}

void PhysicsController::detectCollision(b2Contact* contact) {
	physics2::Obstacle* obs1 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureA()->GetBody()->GetUserData().pointer);
	physics2::Obstacle* obs2 = reinterpret_cast<physics2::Obstacle*>(
		contact->GetFixtureB()->GetBody()->GetUserData().pointer);

	if (obs1 == nullptr || obs2 == nullptr) return;
	uint16 cat1 = obs1->getFilterData().categoryBits;
	uint16 cat2 = obs2->getFilterData().categoryBits;
	// Remove redundancies in comparisons
	if (cat1 > cat2) std::swap(obs1, obs2); 
	// obs1 should now always be whichever category is first (lower int)

	// See .h file for descriptions of each of these methods
	if (cat1 == CollisionCategory::PROJECTILE) reports.push_back(projectileCollision(reinterpret_cast<Projectile*>(obs1), obs2));
	if (cat1 == CollisionCategory::FIELD) reports.push_back(fieldCollision(reinterpret_cast<Field*>(obs1), obs2));
	if (cat1 == CollisionCategory::ENEMY) reports.push_back(enemyCollision(reinterpret_cast<Enemy*>(obs1), obs2));
	if (cat1 == CollisionCategory::OBSTACLE) reports.push_back(obstacleCollision(reinterpret_cast<Obstacle*>(obs1), obs2));
}

// Returns a report of all collisions: what objects to delete/add after physics world update
vector<PhysicsController::CollisionReport> PhysicsController::update(float dt) {
	_world->update(dt);
	auto output = reports;
	reports.clear();
	return output;
}
