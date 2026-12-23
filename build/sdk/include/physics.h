#pragma once

#include <memory>
#include <vector>

//game physics powered by Box2D
class Physics {

    public:

        //wrapper type for Box2D rigid bodies
        struct Body 
        {
            enum Type { STATIC, KINEMATIC, DYNAMIC };
            enum Shape { BOX, CIRCLE };

            int type, shape, pointer;
            bool isSensor, isEnabled;
            
            float x, y, 
                 width = 0.0f, height = 0.0f, radius = 0.0f, 
                 density, friction, restitution, xOff, yOff;

            std::string id; 

            Body(int physicsType, float x, float y, float width, float height, int pointer, bool isSensor, float density, float friction, float restitution, float xOff, float yOff);
            Body(int physicsType, float x, float y, float radius, int pointer, bool isSensor, float density, float friction, float restitution, float xOff, float yOff);
            Body() = default;

            const Math::Vector2 GetPosition();
            const Math::Vector2 GetLinearVelocity();
            
            void Init(int physicsType, float x, float y, int pointer, bool isSensor, float density, float friction, float restitution, float xOff, float yOff);
            void SetTransform(float x, float y, float angle = 0.0f);
            void SetLinearVelocity(float velocityX, float velocityY); 
            void ApplyLinearImpulse(float velocityX, float velocityY);
            void ApplyTorque(float torque);
            void SetEnabled(bool enabled);
            void SetSensor(bool sensor);
            void SetType(int type); 
            void SetFixedRotation(bool isFixedRotation);
            void SetMass(float mass, float inertia = 0.0f, float centerX = 0.0f, float centerY = 0.0f); 
            void SetDensity(float density); 
            void SetGravityScale(float gs);
            void CreateFixture(float width, float height, bool isSensor, float density, float friction, float restitution);
            void CreateFixture(float radius, bool isSensor, float density, float friction, float restitution);
            void UpdateFixture(float width, float height, bool isSensor = false, float density = 0.0f, float friction = 0.0f, float restitution = 0.0f);
            void UpdateFixture(float radius, bool isSensor = false, float density = 0.0f, float friction = 0.0f, float restitution = 0.0f);
            void DestroyFixture();

            const int GetType();
            const bool CollidesWith(const std::shared_ptr<Body>& bodyB);
            const std::vector<std::shared_ptr<Physics::Body>> GetContacts();
            const bool IsEnabled(); 
            const bool IsSensor(); 
        };

        //wrapper type for Box2D joints
        struct Joint 
        {
            float lowerAngle, 
                  upperAngle, 
                  motorSpeed, 
                  maxMotorTorque,
                  stiffness,
                  damping;

            bool enableMotor, enableLimit;

            std::string id; 

            Joint(bool enableMotor, bool enableLimit, float motorSpeed, float maxMotorTorque);
            Joint(float damping, float stiffness);
            Joint() = default;

            void SetMotorSpeed(float speed);
        };

        float gravityX = 0.0f, 
              gravityY = 500.0f;

        bool enableDebug,
             sleeping, 
             setWarmStart,  
             continuous, 
             subStep,
             clearForces;

        //factory for dynamic, static, and kinematic rectangle bodies
        static std::shared_ptr<Body> CreateBody(
            int type, 
            float x, 
            float y, 
            float width = 0.0f, 
            float height = 0.0f, 
            bool isSensor = false, 
            int pointer = -1, 
            float density = 0.0f, 
            float friction = 0.0f, 
            float restitution = 0.0f, 
            float xOff = 0.0f, 
            float yOff = 0.0f
        );

        //factory for dynamic, static, and kinematic circle bodies
        static std::shared_ptr<Body> CreateBody(
            int type, 
            float x, 
            float y, 
            float radius = 0.0f,
            bool isSensor = false, 
            int pointer = -1, 
            float density = 0.0f, 
            float friction = 0.0f, 
            float restitution = 0.0f,
            float xOff = 0.0f, 
            float yOff = 0.0f
        );

        //factory for revolute joints
        static std::shared_ptr<Joint> CreateJoint(    
            float xPos,
            float yPos,
            float motorSpeed, 
            float maxMotorTorque,
            bool enableMotor, 
            bool enableLimit, 
            std::shared_ptr<Body>& prevSegment,
            std::shared_ptr<Body>& nextSegment
        );

        //factory for distance joints
        static std::shared_ptr<Joint> CreateJoint(
            float xPos,
            float yPos,
            float damping, 
            float stiffness,
            std::shared_ptr<Body>& prevSegment,
            std::shared_ptr<Body>& nextSegment
        );

        //does not destroy body immediately. body will be destroyed after next timestep
        static void DestroyBody(const std::shared_ptr<Body>& body);
        static void DestroyJoint(const std::shared_ptr<Joint>& joint);
        
        static std::shared_ptr<Body> GetBody(const std::string& id);
        static std::shared_ptr<Joint> GetJoint(const std::string& id);

        void Update();
        void ClearBodies();
        void ClearJoints();
        void SetGravity(float x, float y);
        
        Physics();
        ~Physics();

        void* GetWorld();

    private:

        static inline const signed int s_velocityIterations = 3,
                                       s_positionIterations = 2;

        void Cleanup();

};

 