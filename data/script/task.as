#include "define.as"


// These values mirror native task enums. Enqueue reads a descriptor to create
// or find a task. Assigned units can issue engine commands to carry it out.
namespace Task {

enum Priority {
	LOW = 0, NORMAL = 1, HIGH = 2, NOW = 99
}

enum Type {
	NIL, PLAYER, IDLE, WAIT, RETREAT, BUILDER, FACTORY, FIGHTER
}

enum RecruitType {
	BUILDPOWER = 0, FIREPOWER
}

enum BuildType {
	FACTORY = 0,
	NANO,
	STORE,
	PYLON,
	ENERGY,
	GEO,
	GEOUP,
	DEFENCE,
	BUNKER,
	BIG_GUN,  // super weapon
	RADAR,
	SONAR,
	CONVERT,
	MEX,
	MEXUP,
	REPAIR,
	RECLAIM,
	RESURRECT,
	RECRUIT,
	TERRAFORM,
	_SIZE_,  // selectable tasks count
	// Service tasks are updated outside the general builder selection queues.
	// Interruptible guards can still switch their assigned builder to other work.
	PATROL, GUARD, COMBAT, WAIT
}

enum FightType {
	RALLY = 0,
	GUARD,
	DEFEND,
	SCOUT,
	RAID,
	ATTACK,
	BOMB,
	MELEE,
	ARTY,
	AA,
	AH,
	SUPPORT,
	SUPER,
	_SIZE_
}

}  // namespace Task


// Helpers populate descriptors consumed by the builder manager; callers
// can adjust the returned descriptor before enqueueing it. The native value
// type shares storage between some fields (reprDef/target, pointId/spotId,
// shake/radius, and isPlop/isMetal). Use the helper matching the task type;
// setting one member of a pair replaces the other.
//
// Here @ denotes a handle to an AI object exposed by C++. Positions, shake
// and radius are in world units. The task manager checks positive timeouts in
// simulation frames. Ordinary construction usually expires while unassigned.
// Reclaim, resurrection, wait and some other tasks can expire while assigned.
namespace TaskB {

// Common requests construction of buildDef near position. A positive shake
// adds random offsets of up to half that value on each of X and Z before
// the build-site search. isActive=false keeps the task out of general selection
// and timed updates until activation.
SBuildTask Common(Task::BuildType type, Task::Priority priority,
		CCircuitDef@ buildDef, const AIFloat3& in position,
		float shake = SQUARE_SIZE * 32,  // Alter/randomize position by offset
		bool isActive = true,  // Should task go to general queue or remain detached?
		int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = type;
	ti.priority = priority;
	@ti.buildDef = buildDef;
	ti.position = position;
	ti.shake = shake;
	ti.isActive = isActive;
	ti.timeout = timeout;

	ti.cost = SResource(0.f, 0.f);
	@ti.reprDef = null;
	ti.pointId = -1;
	ti.isPlop = false;
	return ti;
}
// For MEX, MEXUP or GEO, supply the metal or geothermal spot index as spotId
// and the matching world position as position. The manager tracks the spot
// by index and uses the supplied position for placement.
SBuildTask Spot(Task::BuildType type, Task::Priority priority,
		CCircuitDef@ buildDef, const AIFloat3& in position, int spotId,
		bool isActive = true, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = type;
	ti.priority = priority;
	@ti.buildDef = buildDef;
	ti.position = position;
	ti.spotId = spotId;
	ti.isActive = isActive;
	ti.timeout = timeout;
	return ti;
}
// reprDef is a representative product used for factory placement checks;
// isPlop marks a special factory-placement request with a reduced task cost.
SBuildTask Factory(Task::Priority priority, CCircuitDef@ buildDef,
		const AIFloat3& in position, CCircuitDef@ reprDef,
		float shake = SQUARE_SIZE * 32, bool isPlop = false,
		bool isActive = true, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = Task::BuildType::FACTORY;
	ti.priority = priority;
	@ti.buildDef = buildDef;
	ti.position = position;
	@ti.reprDef = reprDef;
	ti.shake = shake;
	ti.isPlop = isPlop;
	ti.isActive = isActive;
	ti.timeout = timeout;
	return ti;
}
// cost is stored as the task's metal cost. The native pylon task can also
// use a grid-link pointer, but this script interface does not expose it.
SBuildTask Pylon(Task::Priority priority, CCircuitDef@ buildDef,
		const AIFloat3& in position/*, IGridLink@ link*/, float cost,
		bool isActive = true, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = Task::BuildType::PYLON;
	ti.priority = priority;
	@ti.buildDef = buildDef;
	ti.position = position;
	ti.cost.metal = cost;
	ti.cost.energy = 0.f;
// 	@ti.link = link;
	ti.isActive = isActive;
	ti.timeout = timeout;
	return ti;
}
// Repair requires a non-null target unit; the builder manager reads its ID.
SBuildTask Repair(Task::Priority priority,
		CCircuitUnit@ target, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = Task::BuildType::REPAIR;
	ti.priority = priority;
	@ti.target = target;
	ti.isActive = true;
	ti.timeout = timeout;
	return ti;
}
// Area reclaim uses position, radius and an estimated metal cost. A zero radius
// or missing position (-RgtVector) uses the map center and its X/Z distance to
// the origin as the radius. With isMetal=true, full metal storage blocks
// assignment and aborts the task on reevaluation.
SBuildTask Reclaim(Task::Priority priority,
		const AIFloat3& in position, float cost,
		int timeout, float radius = .0f, bool isMetal = true)
{
	SBuildTask ti;
	ti.type = Task::BuildType::RECLAIM;
	ti.priority = priority;
	ti.position = position;
	ti.cost = SResource(cost, 0.f);
	@ti.target = null;
	ti.radius = radius;
	ti.isMetal = isMetal;
	ti.isActive = true;
	ti.timeout = timeout;
	return ti;
}
// Pass a non-null team unit to reclaim it directly.
SBuildTask Reclaim(Task::Priority priority,
		CCircuitUnit@ target, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = Task::BuildType::RECLAIM;
	ti.priority = priority;
	@ti.target = target;
	ti.isActive = true;
	ti.timeout = timeout;
	return ti;
}
// Request area resurrection with cost as the estimated metal cost. A zero radius
// or missing position (-RgtVector) uses the map center and its X/Z distance to
// the origin as the radius.
SBuildTask Resurrect(Task::Priority priority,
		const AIFloat3& in position, float cost,
		int timeout, float radius = .0f)
{
	SBuildTask ti;
	ti.type = Task::BuildType::RESURRECT;
	ti.priority = priority;
	ti.position = position;
	ti.cost = SResource(cost, 0.f);
	ti.radius = radius;
	ti.isActive = true;
	ti.timeout = timeout;
	return ti;
}
// target selects work around a unit; null selects work at position. The
// current native CmdTerraform wrapper does not send its custom command.
SBuildTask Terraform(Task::Priority priority,
		CCircuitUnit@ target, const AIFloat3& in position = -RgtVector,
		float cost = 1.0f, bool isActive = true, int timeout = ASSIGN_TIMEOUT)
{
	SBuildTask ti;
	ti.type = Task::BuildType::TERRAFORM;
	ti.priority = priority;
	ti.position = position;
	ti.cost = SResource(cost, 0.f);
	@ti.target = target;
	ti.isActive = isActive;
	ti.timeout = timeout;
	return ti;
}

// Service descriptors below represent a builder's patrol, guard, combat or
// wait work rather than a structure to place.
SServBTask Patrol(Task::Priority priority,
		const AIFloat3& in position, int timeout)
{
	SServBTask ti;
	ti.type = Task::BuildType::PATROL;
	ti.priority = priority;
	ti.position = position;
	ti.timeout = timeout;
	return ti;
}
// Pass a non-null team unit to guard. With isInterrupt=true, the builder can
// switch to other work on reevaluation. With false, assignment restarts the
// timeout.
SServBTask Guard(Task::Priority priority,
		CCircuitUnit@ target, bool isInterrupt, int timeout = ASSIGN_TIMEOUT)
{
	SServBTask ti;
	ti.type = Task::BuildType::GUARD;
	ti.priority = priority;
	@ti.target = target;
	ti.isInterrupt = isInterrupt;
	ti.timeout = timeout;
	return ti;
}
// powerMod scales the builder-combat task's threat tolerance when choosing
// targets; it does not change the unit's actual weapon damage.
SServBTask Combat(float powerMod)
{
	SServBTask ti;
	ti.type = Task::BuildType::COMBAT;
	ti.powerMod = powerMod;
	return ti;
}
SServBTask Wait(int timeout)
{
	SServBTask ti;
	ti.type = Task::BuildType::WAIT;
	ti.timeout = timeout;
	return ti;
}

}  // namespace TaskB


// Descriptors for factory production and static-assistant work.
namespace TaskS {

// Recruit queues production of buildDef. Eligible factories can build that
// type and are at most radius world units from position in X/Z. type records
// build power or firepower. priority sets the initial production priority.
SRecruitTask Recruit(Task::RecruitType type,
		Task::Priority priority, CCircuitDef@ buildDef,
		const AIFloat3& in position, float radius)
{
	SRecruitTask ti;
	ti.type = type;
	ti.priority = priority;
	@ti.buildDef = buildDef;
	ti.position = position;
	ti.radius = radius;
	return ti;
}

SServSTask Repair(Task::Priority priority, CCircuitUnit@ target)  // FIXME: CAllyUnit@
{
	SServSTask ti;
	ti.type = Task::BuildType::REPAIR;
	ti.priority = priority;
	@ti.target = target;
	return ti;
}
SServSTask Reclaim(Task::Priority priority,
		const AIFloat3& in position, float radius, int timeout = 0)
{
	SServSTask ti;
	ti.type = Task::BuildType::RECLAIM;
	ti.priority = priority;
	ti.position = position;
	ti.radius = radius;
	ti.timeout = timeout;
	return ti;
}
SServSTask Patrol(Task::Priority priority,
		const AIFloat3& in position, int timeout)
{
	SServSTask ti;
	ti.type = Task::BuildType::PATROL;
	ti.priority = priority;
	ti.position = position;
	ti.timeout = timeout;
	return ti;
}
// With stop=true, request removal of queued commands when waiting begins. For
// a factory this acts on its production queue.
// A positive timeout is measured in simulation frames and restarts on assignment.
SServSTask Wait(bool stop, int timeout)
{
	SServSTask ti;
	ti.type = Task::BuildType::WAIT;
	ti.stop = stop;
	ti.timeout = timeout;
	return ti;
}

}  // namespace TaskS


// Fighter tasks are created by the military manager.
namespace TaskF {

SFightTask Common(Task::FightType type)
{
	SFightTask ti;
	ti.type = type;

	ti.check = type;
	ti.promote = type;
	ti.power = 0.f;
	@ti.vip = null;
	return ti;
}
// vip is the non-null team unit to protect.
SFightTask Guard(CCircuitUnit@ vip)
{
	SFightTask ti;
	ti.type = Task::FightType::GUARD;
	@ti.vip = vip;
	return ti;
}
// Use promote as the type to check and randomize the attack-power threshold.
SFightTask Defend(Task::FightType promote, float power)
{
	SFightTask ti;
	ti.type = Task::FightType::DEFEND;
	ti.check = Task::FightType::_SIZE_;  // NONE
	ti.promote = promote;
	ti.power = power;
	return ti;
}
// Defend until combined attack power reaches power or a task of type check
// already exists. Then reassign the units to a new task of type promote.
SFightTask Defend(Task::FightType check, Task::FightType promote, float power)
{
	SFightTask ti;
	ti.type = Task::FightType::DEFEND;
	ti.check = check;
	ti.promote = promote;
	ti.power = power;
	return ti;
}

}  // namespace TaskF
