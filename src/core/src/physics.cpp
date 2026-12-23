#include <set>

#include "../../vendors/box2d/include/box2d/box2d.h"
#include "../../vendors/UUID.hpp"

#include "../../../build/sdk/include/app.h"
#include "../../../build/sdk/include/physics.h"


static std::set<std::pair<const std::string, b2Body*>> _bodiesToRemove;
static std::set<std::pair<const std::string, b2Joint*>> _jointsToRemove;
static std::map<const std::string, std::pair<const std::shared_ptr<Physics::Body>, b2Body*>> _active_b2d_bodies;
static std::map<const std::string, std::pair<const std::shared_ptr<Physics::Joint>, b2Joint*>> _active_b2d_joints;
static b2World* _world;
static int _bodyCount = 0;


//---------------------------------- return underlying box2d body pointer to be used internally


static b2Body* _GetBox2DBody(const std::string& id) {
    auto it = _active_b2d_bodies.find(id);

    if (it != _active_b2d_bodies.end())
        return it->second.second;
 
    return nullptr;
}


//---------------------------------- return underlying box2d joint pointer to be used internally


static b2Joint* _GetBox2DJoint(const std::string& id) {
    auto it = _active_b2d_joints.find(id);

    if (it != _active_b2d_joints.end())
        return it->second.second;
 
    return nullptr;
}


//----------------------------------


Physics::Physics()
{
    enableDebug = false;
    sleeping = true;
    setWarmStart = false;
    continuous = true;
    subStep = false;
    clearForces = false;

    b2Vec2 grav(gravityX, gravityY);

    _world = new b2World(grav);

    LOG("Physics: initialized.");
}


//----------------------------------


Physics::~Physics() 
{
    ClearBodies();

    delete _world;
    _world = nullptr;

    LOG("Physics: world destroyed.");
}



//------------------------------------


void* Physics::GetWorld() {
    return _world ? _world : nullptr;
}



//----------------------------------


void Physics::SetGravity(float x, float y) {
    gravityX = x;
    gravityY = y;
}


//------------------------------


void Physics::ClearBodies()
{
    if (_active_b2d_bodies.size())
        for (const auto& body : _active_b2d_bodies) { 
            _bodiesToRemove.insert({ body.first, body.second.second }); }

    _active_b2d_bodies.clear();

    Cleanup();

    LOG("Physics: bodies cleared.");
}

//------------------------------


void Physics::ClearJoints()
{
    if (_active_b2d_joints.size())
        for (const auto& joint : _active_b2d_joints) 
            _jointsToRemove.insert({ joint.first, joint.second.second }); 

    _active_b2d_joints.clear();

    Cleanup();

    LOG("Physics: joints cleared.");
}



//------------------------------


std::shared_ptr<Physics::Body> Physics::GetBody(const std::string& id) {
    const auto it = std::find_if(_active_b2d_bodies.begin(), _active_b2d_bodies.end(), [&id](const auto& body) { return body.first == id; });
    return it != _active_b2d_bodies.end() ? (*it).second.first : nullptr;
}


//------------------------------


std::shared_ptr<Physics::Joint> Physics::GetJoint(const std::string& id) {
    const auto it = std::find_if(_active_b2d_joints.begin(), _active_b2d_joints.end(), [&id](const auto& joint) { return joint.first == id; });
    return it != _active_b2d_joints.end() ? (*it).second.first : nullptr;
}


//-------------------------------


void Physics::Cleanup() 
{
    //remove joints

    for (auto it = _jointsToRemove.begin(); it != _jointsToRemove.end(); ++it)
    {
        const auto joint = *it;

        auto j_it = std::find_if(_active_b2d_joints.begin(), _active_b2d_joints.end(), [joint](const auto& j) { return j.first == joint.first; });

        if (j_it != _active_b2d_joints.end()) 
            j_it = _active_b2d_joints.erase(j_it);

        if (joint.second != nullptr) 
            _world->DestroyJoint(joint.second);
    }

    _jointsToRemove.clear();

    //destroy phys-body in set before clearing 

    for (auto it = _bodiesToRemove.begin(); it != _bodiesToRemove.end(); ++it)
    {
        const auto body = *it;

        //remove associated joints

        b2JointEdge* edge = body.second->GetJointList();

        while (edge) {
            b2JointEdge* next = edge->next;
            b2Joint* joint = edge->joint;
            _world->DestroyJoint(joint);
            edge = next;
        }

        //target and remove active body

        auto b_it = std::find_if(_active_b2d_bodies.begin(), _active_b2d_bodies.end(), [body](const auto& b) { return b.first == body.first; });

        if (b_it != _active_b2d_bodies.end()) 
            b_it = _active_b2d_bodies.erase(b_it);

        if (body.second != nullptr) 
            _world->DestroyBody(body.second); 
    }

    _bodiesToRemove.clear(); 
}


//-------------------------------


void Physics::Update()
{
    if (!_world)
        return;

    //timestep update

    static double accumulator = 0.0;

    accumulator += System::Application::game->time->delta;
 
    while (accumulator >= System::Application::game->time->timeStep) 
    {
        //update sprites without rigid bodies

        for (const auto& entity : System::Game::GetScene()->entities) {
            if (entity->GetType() == Entity::SPRITE) {
                const auto sprite = std::static_pointer_cast<Sprite>(entity);
                if (!sprite->GetBodies().size()) {
                    (sprite->position.x += sprite->velocityX) * System::Application::game->time->GetSeconds();
                    (sprite->position.y += sprite->velocityY) * System::Application::game->time->GetSeconds();
                }
            }
        }

        //update sprites with rigid bodies

        _world->Step(System::Application::game->time->timeStep, s_velocityIterations, s_positionIterations);
        
        accumulator -= System::Application::game->time->timeStep;
    }

    //apply attributes

	_world->SetAllowSleeping(sleeping);
	_world->SetWarmStarting(setWarmStart);
	_world->SetContinuousPhysics(continuous);
	_world->SetSubStepping(subStep);
    _world->SetAutoClearForces(clearForces);
    _world->SetGravity(b2Vec2(gravityX, gravityY));

    //cleanup removed bodies

    Cleanup();
}


//------------------------------------


b2Body* InitBox2DBody(int physicsType, float x, float y, int pointer)
{
    b2BodyDef b2d_def;
    b2BodyType bodyType;

    if (physicsType == Physics::Body::Type::STATIC)
        bodyType = b2_staticBody;

    else if (physicsType == Physics::Body::Type::KINEMATIC)
        bodyType = b2_kinematicBody;

    else if (physicsType == Physics::Body::Type::DYNAMIC)
        bodyType = b2_dynamicBody;

    else {
        LOG("Physics: invalid body type argument, defaulting to static.");
        bodyType = b2_staticBody;
    }

    #if STANDALONE == 0
        b2d_def.enabled = false;
    #endif

    b2d_def.type = bodyType;
    b2d_def.userData.pointer = pointer <= -1 ? pointer : _bodyCount;
    b2d_def.position.Set(x, y); 

    b2Body* b2d_body = _world->CreateBody(&b2d_def); 

    if (pointer > -1)
        _bodyCount++;

    return b2d_body;
}


//------------------------------------ rect


std::shared_ptr<Physics::Body> Physics::CreateBody(
    int physicsType, 
    float x, 
    float y, 
    float width, 
    float height, 
    bool isSensor, 
    int pointer, 
    float density, 
    float friction, 
    float restitution,
    float xOff, 
    float yOff
)
{
    if (width <= 0.0f)
        width = 1.0f;

    if (height <= 0.0f)
        height = 1.0f;

    const auto body = std::make_shared<Body>(
        physicsType, 
        x, 
        y, 
        width, 
        height,
        pointer <= -1 ? pointer : _bodyCount, 
        isSensor, 
        density, 
        friction, 
        restitution, 
        xOff, 
        yOff
    );
    
    b2Body* b2d_body = InitBox2DBody(physicsType, x, y, pointer);

    _active_b2d_bodies.insert({ body->id, { body, b2d_body } });

    body->CreateFixture(width, height, isSensor, density, friction, restitution); 
  
    return body;
}


//------------------------------------ circle


std::shared_ptr<Physics::Body> Physics::CreateBody(
    int physicsType, 
    float x, 
    float y,  
    float radius, 
    bool isSensor, 
    int pointer, 
    float density, 
    float friction, 
    float restitution,
    float xOff, 
    float yOff
)
{
    if (radius <= 0.0f)
        radius = 1.0f;

    const auto body = std::make_shared<Body>(
        physicsType, 
        x, 
        y, 
        radius, 
        pointer <= -1 ? pointer : _bodyCount, 
        isSensor, 
        density, 
        friction, 
        restitution, 
        xOff, 
        yOff
    );

    b2Body* b2d_body = InitBox2DBody(physicsType, x, y, pointer);

    _active_b2d_bodies.insert({ body->id, { body, b2d_body } });

    body->CreateFixture(radius, isSensor, density, friction, restitution); 

    return body;
}


//-----------------------------


std::shared_ptr<Physics::Joint> Physics::CreateJoint(
    float xPos,
    float yPos,
    float motorSpeed, 
    float maxMotorTorque,
    bool enableMotor, 
    bool enableLimit, 
    std::shared_ptr<Body>& prevSegment,
    std::shared_ptr<Body>& nextSegment
)
{
    b2Vec2 anchor(xPos, yPos);
    b2RevoluteJointDef jointDef;

    const auto b2d_prev_body = _GetBox2DBody(prevSegment->id);
    const auto b2d_next_body = _GetBox2DBody(nextSegment->id);

    jointDef.Initialize(b2d_prev_body, b2d_next_body, anchor);
    jointDef.enableMotor = enableMotor;
    jointDef.enableLimit = enableLimit;
    jointDef.maxMotorTorque = maxMotorTorque;
    jointDef.motorSpeed = motorSpeed;
    jointDef.lowerAngle = -b2_pi / 3.0f;
    jointDef.upperAngle = b2_pi / 3.0f;
    jointDef.collideConnected = false;

    b2RevoluteJoint* b2d_joint = (b2RevoluteJoint*)_world->CreateJoint(&jointDef);

    const auto joint = std::make_shared<Joint>(enableMotor, enableLimit, motorSpeed, maxMotorTorque);

    _active_b2d_joints.insert({ joint->id, { joint, b2d_joint } });

    prevSegment = nextSegment;

    return joint;
}


//-----------------------------


std::shared_ptr<Physics::Joint> Physics::CreateJoint(
    float xPos,
    float yPos,
    float damping, 
    float stiffness,
    std::shared_ptr<Body>& prevSegment,
    std::shared_ptr<Body>& nextSegment
)
{
    b2Vec2 anchor(xPos, yPos);
    b2DistanceJointDef jointDef;

    const auto b2d_prev_body = _GetBox2DBody(prevSegment->id);
    const auto b2d_next_body = _GetBox2DBody(nextSegment->id);

    b2Vec2 anchorA = b2d_prev_body->GetWorldCenter(),
           anchorB = b2d_next_body->GetWorldCenter();

    jointDef.Initialize(b2d_prev_body, b2d_next_body, anchorA, anchorB);
    jointDef.damping = damping; 
    jointDef.stiffness = stiffness;
    jointDef.collideConnected = false;
    jointDef.userData.pointer = 1;
    b2DistanceJoint* b2d_joint = (b2DistanceJoint*)_world->CreateJoint(&jointDef);

    const auto joint = std::make_shared<Joint>(damping, stiffness);

    _active_b2d_joints.insert({ joint->id, { joint, b2d_joint } });

    prevSegment = nextSegment;

    return joint;
}



//-----------------------------


void Physics::DestroyBody(const std::shared_ptr<Body>& body) 
{
    const auto b2d_body = _GetBox2DBody(body->id);
    
    if (b2d_body) {
        _bodiesToRemove.insert({ body->id, b2d_body });   
        _bodyCount--; 
    }
}


//-----------------------------


void Physics::DestroyJoint(const std::shared_ptr<Joint>& joint) 
{
    const auto b2d_joint = _GetBox2DJoint(joint->id);

    if (b2d_joint) 
        _jointsToRemove.insert({ joint->id, b2d_joint });  
}


/* Body */


//------------------------------------- box


Physics::Body::Body(
    int physicsType, 
    float x, 
    float y, 
    float width, 
    float height, 
    int pointer, 
    bool isSensor, 
    float density, 
    float friction, 
    float restitution, 
    float xOff, 
    float yOff
) 
{
    this->width = width;
    this->height = height;
    this->shape = Shape::BOX;

    Init(physicsType, x, y, pointer, isSensor, density, friction, restitution, xOff, yOff);
}


//----------------------------------- circle


Physics::Body::Body(
    int physicsType, 
    float x, 
    float y, 
    float radius, 
    int pointer, 
    bool isSensor, 
    float density, 
    float friction, 
    float restitution,
    float xOff, 
    float yOff
) 
{
    this->radius = radius;
    this->shape = Shape::CIRCLE;
    
    Init(physicsType, x, y, pointer, isSensor, density, friction, restitution, xOff, yOff);
}


//----------------------------------


void Physics::Body::Init(
    int physicsType, 
    float x, 
    float y, 
    int pointer, 
    bool isSensor, 
    float density, 
    float friction, 
    float restitution,
    float xOff, 
    float yOff
)
{
    id = UUID::generate_uuid().c_str();
    type = physicsType;
    
    this->x = x;
    this->y = y;
    this->pointer = pointer;
    this->isSensor = isSensor;
    this->density = density; 
    this->friction = friction;
    this->restitution = restitution;
    this->xOff = xOff;
    this->yOff = yOff;
}


//----------------------------------


b2FixtureDef MakeFixtureDef(bool isSensor, float density, float friction, float restitution) 
{
    b2FixtureDef def;

    def.isSensor = isSensor;
    def.density = density; 
    def.friction = friction; 
    def.restitution = restitution; 

    return def;
}


//----------------------------------


void Physics::Body::CreateFixture(float width, float height, bool isSensor, float density, float friction, float restitution) 
{
   const auto body = _GetBox2DBody(id);

    if (body) 
    {
        b2PolygonShape polygon;
        b2FixtureDef def = MakeFixtureDef(isSensor, density, friction, restitution);
        polygon.SetAsBox(width, height);
        def.shape = &polygon;

        body->CreateFixture(&def);
    }
}


//----------------------------------


void Physics::Body::CreateFixture(float radius, bool isSensor, float density, float friction, float restitution) 
{
   const auto body = _GetBox2DBody(id);

    if (body) 
    {
        b2CircleShape polygon;
        b2FixtureDef def = MakeFixtureDef(isSensor, density, friction, restitution);
        polygon.m_p.Set(0.0f, 0.0f);
        polygon.m_radius = radius;
        def.shape = &polygon;

        body->CreateFixture(&def);
    }
}


//----------------------------------


void Physics::Body::UpdateFixture(float width, float height, bool isSensor, float density, float friction, float restitution) 
{
    if (shape != Shape::BOX)
        return;

    DestroyFixture();
    CreateFixture(width, height, isSensor, density, friction, restitution);
}


//----------------------------------


void Physics::Body::UpdateFixture(float radius, bool isSensor, float density, float friction, float restitution) 
{
    if (shape != Shape::CIRCLE)
        return;

    DestroyFixture();
    CreateFixture(radius, isSensor, density, friction, restitution);
}


//----------------------------------


void Physics::Body::DestroyFixture() 
{ 
    const auto body = _GetBox2DBody(id);

    if (body) {

        b2Fixture* fixture = body->GetFixtureList(); 

        #if STANDALONE == 1
            fixture = body->GetFixtureList()->GetNext();
        #endif

        if (fixture)
            body->DestroyFixture(fixture); 
    }
}

//----------------------------------


const bool Physics::Body::CollidesWith(const std::shared_ptr<Physics::Body>& bodyB)
{
    const auto bA = _GetBox2DBody(id),
               bB = _GetBox2DBody(bodyB->id);

    if (!bA || !bB)
        return false;

    const auto aFix = bA->GetFixtureList(),
               bFix = bB->GetFixtureList();

    if (!aFix || !bFix)
        return false;

    return b2TestOverlap(aFix->GetAABB(0), bFix->GetAABB(0));
}


//----------------------------------


const std::vector<std::shared_ptr<Physics::Body>> Physics::Body::GetContacts()
{
    std::vector<std::shared_ptr<Physics::Body>> contacts;

    const auto body = _GetBox2DBody(id); 

    if (body) 
        for (b2ContactEdge* edge = body->GetContactList(); edge != nullptr; edge = edge->next) 
        {
            b2Contact* contact = edge->contact;
            
            if (contact->IsTouching()) {
                b2Body* otherBody = edge->other; 
                const auto it = std::find_if(_active_b2d_bodies.begin(), _active_b2d_bodies.end(), [otherBody](const auto& body) { return body.second.second == otherBody; });
                if (it != _active_b2d_bodies.end()) 
                    contacts.emplace_back(it->second.first);
            }
        }

    return contacts;
}


//----------------------------------


const bool Physics::Body::IsEnabled() {
    const auto body = _GetBox2DBody(id); 
    if (body)
        return body->IsEnabled();
    return false;
}


//----------------------------------


const bool Physics::Body::IsSensor() {
    const auto body = _GetBox2DBody(id);
    if (body) 
        return !body->GetFixtureList() ? false : body->GetFixtureList()->IsSensor();

    return false;
}


//----------------------------------


const Math::Vector2 Physics::Body::GetPosition() {

    const auto body = _GetBox2DBody(id);

    if (body) {
        const b2Vec2& pos = body->GetPosition();
        return { pos.x, pos.y };
    }

    return { 0.0f, 0.0f };
}


//----------------------------------


const Math::Vector2 Physics::Body::GetLinearVelocity() {

    const auto body = _GetBox2DBody(id);

    if (body) { 
        const b2Vec2& vel = body->GetLinearVelocity();
        return { vel.x, vel.y };
    }

    return { 0.0f, 0.0f };
}


//----------------------------------


const int Physics::Body::GetType() 
{
    const auto body = _GetBox2DBody(id);

    if (body) 
    {
        b2BodyType bodyType = body->GetType();

        if (bodyType == b2_staticBody)
            return Type::STATIC;

        else if (bodyType == b2_kinematicBody)
            return Type::KINEMATIC;

        else if (bodyType == b2_dynamicBody)
            return Type::DYNAMIC; 
    }

    return 0;
}

//----------------------------------


void Physics::Body::SetType(int type)
{
    const auto body = _GetBox2DBody(id);
    
    if (body) 
    {
        if (type == Type::STATIC)
            body->SetType(b2_staticBody);

        else if (type == Type::KINEMATIC)
            body->SetType(b2_kinematicBody);

        else if (type == Type::DYNAMIC)
            body->SetType(b2_dynamicBody);

        else
            return;

        this->type = type;
    }
}


//----------------------------------


void Physics::Body::SetEnabled(bool isEnabled) {
    const auto body = _GetBox2DBody(id);
    if (body)
        body->SetEnabled(isEnabled);
}


//----------------------------------


void Physics::Body::SetFixedRotation(bool isFixedRotation) {
    const auto body = _GetBox2DBody(id);
    if (body)
        body->SetFixedRotation(isFixedRotation);
}



//----------------------------------


void Physics::Body::SetLinearVelocity(float velocityX, float velocityY) {
    const auto body = _GetBox2DBody(id);
    if (body) {
        body->SetAwake(true);
        body->SetLinearVelocity(b2Vec2(velocityX, velocityY));
    }
}


//----------------------------------


void Physics::Body::ApplyLinearImpulse(float velocityX, float velocityY) {
    const auto body = _GetBox2DBody(id);
    if (body) 
        body->ApplyLinearImpulse(b2Vec2(velocityX, velocityY), body->GetWorldCenter(), true);
}


//----------------------------------


void Physics::Body::ApplyTorque(float torque) {
    const auto body = _GetBox2DBody(id);
    if (body) 
        body->ApplyTorque(torque, true);
}


//----------------------------------


void Physics::Body::SetTransform(float x, float y, float angle) {
    const auto body = _GetBox2DBody(id);
    if (body)
        body->SetTransform(b2Vec2(x, y), angle);
}


//----------------------------------


void Physics::Body::SetGravityScale(float gs) {
    const auto body = _GetBox2DBody(id);
    if (body)
        body->SetGravityScale(gs);
}


//----------------------------------


void Physics::Body::SetSensor(bool isSensor) 
{
    const auto body = _GetBox2DBody(id);
    
    if (body) 
    {
        const auto fixtureList = body->GetFixtureList();

        if (fixtureList)
            fixtureList->SetSensor(isSensor);
    }
}


//----------------------------------


void Physics::Body::SetMass(float mass, float inertia, float centerX, float centerY) 
{
    const auto body = _GetBox2DBody(id);
    
    if (body) 
    {
        b2MassData massData;

        massData.mass = mass;
        massData.I = inertia;
        massData.center = b2Vec2(centerX, centerY);

        body->SetMassData(&massData);
    }
}


//----------------------------------


void Physics::Body::SetDensity(float density) 
{
    const auto body = _GetBox2DBody(id);
    
    if (body) 
    {
        for (b2Fixture* fixture = body->GetFixtureList(); fixture; fixture = fixture->GetNext())
            fixture->SetDensity(density);

        body->ResetMassData();
    }
}


/* joint */

//----------------------------------


Physics::Joint::Joint(bool enableMotor, bool enableLimit, float motorSpeed, float maxMotorTorque) 
{
    this->enableMotor = enableMotor;
    this->enableLimit = enableLimit;
    this->motorSpeed = motorSpeed;
    this->maxMotorTorque = maxMotorTorque;

    id = UUID::generate_uuid().c_str();
    damping = 0.0f;
    stiffness = 0.0f;
}

//----------------------------------


Physics::Joint::Joint(float damping, float stiffness) 
{
    this->damping = damping;
    this->stiffness = stiffness;

    id = UUID::generate_uuid().c_str();
    enableMotor = false;
    enableLimit = false;
    motorSpeed = 0.0f;
    maxMotorTorque = 0.0f;
}

//----------------------------------


void Physics::Joint::SetMotorSpeed(float speed) 
{
    const auto joint = _GetBox2DJoint(id);

    if (joint && joint->GetType() == e_revoluteJoint)              
        static_cast<b2RevoluteJoint*>(joint)->SetMotorSpeed(speed);
}
