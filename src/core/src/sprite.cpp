#if USE_JSON == 1
    #include <fstream>
	#include "../../vendors/nlohmann/json.hpp"
	using json = nlohmann::json;
#endif

#include "../../shared/renderer.h"
#include "../../vendors/glm/gtc/matrix_transform.hpp" 
#include "../../../build/sdk/include/app.h"
#include "../../shared/window.h"

//-------------------------------------- standard sprite / tile


Sprite::Sprite(const std::string& key, float x, float y, bool isSpawn, bool isTile): 
    Entity(SPRITE, x, y, isSpawn)
{   
    this->key = key;

    velocityX = 0.0f;
    velocityY = 0.0f; 

    SetTexture(key);

    const auto animations = System::Resources::Manager::GetAnimations(key);

    if (animations) 
        anims.insert(animations->begin(), animations->end());      

    if (isTile) {
        m_type = TILE; 
        return;
    }

    LOG("Sprite: \"" + key + "\" created. (generic)");
}


//------------------------------ clone


Sprite::Sprite(const Sprite& sprite):
    Entity(SPRITE, sprite.position.x, sprite.position.y)
{
    key = sprite.key;
    currentFrame = sprite.currentFrame; 
    velocityX = sprite.velocityX;
    velocityY = sprite.velocityY;   

    const auto animations = System::Resources::Manager::GetAnimations(key);

    if (animations) 
        anims.insert(animations->begin(), animations->end()); 

    SetTexture(sprite.key);    

    LOG("Sprite: \"" + key + "\" cloned."); 
}

 
//-------------------------------------- UI sprite

 
Sprite::Sprite(const std::string& key, const Math::Vector2& position): 
    Entity(UI, position.x, position.y)
{
    this->key = key; 
    
    SetTexture(key);
    SetShader("sprite");  
    
    LOG("Sprite: \"" + key + "\" created. (UI)"); 
}

  
//-------------------------------------------


Sprite::~Sprite() {
    if (m_type != TILE) {
        LOG("Sprite: \"" + key + "\" destroyed."); 
    }
}


//-------------------------------------------


std::shared_ptr<Sprite> Sprite::Clone() 
{
    const auto clone = std::make_shared<Sprite>(*this);

    clone->ReadSpritesheetData();

    System::Game::GetScene()->entities.push_back(clone); 

    if (m_bodies.size())
        for (const auto& body : m_bodies) 
            clone->AddBody(Physics::CreateBody(Physics::Body::Type::DYNAMIC, body->x, body->y, body->width, body->height, body->isSensor, body->pointer, body->density, body->friction, body->restitution, body->xOff, body->yOff));
            
    return clone;
}


//----------------------------- set UI or world sprite


void Sprite::SetAsUI(bool isUI) 
{ 
    const auto _this = System::Game::GetScene()->GetEntity<Sprite>(ID, true);

    m_type = isUI ? UI : SPRITE; 
    
    if (m_type == UI) 
    {
        auto it = std::find_if(System::Game::GetScene()->entities.begin(), System::Game::GetScene()->entities.end(), [this](const auto e) { return e->ID == ID; });

        if (it != System::Game::GetScene()->entities.end()) {
            _this->render_layer = 1;
            System::Game::GetScene()->UI.emplace_back(_this);
            it = System::Game::GetScene()->entities.erase(std::move(it));
            --it;
        }
    }
    else if (m_type == SPRITE)
    {
        auto it = std::find_if(System::Game::GetScene()->UI.begin(), System::Game::GetScene()->UI.end(), [this](const auto e) { return e->ID == ID; });

        if (it != System::Game::GetScene()->UI.end()) {
            System::Game::GetScene()->entities.emplace_back(_this);
            it = System::Game::GetScene()->UI.erase(std::move(it));
            --it;
        }
    }
}


//------------------------------------ velocity, use physics if available / else default to position update


void Sprite::SetVelocity(float velX, float velY) 
{ 
    if (!active)
        return;

    if (m_bodies.size()) 
    {
        velocityX = velX;
        velocityY = velY;

        const std::shared_ptr<Physics::Body>& body = m_bodies[0];

        if (body->GetType() == Physics::Body::Type::DYNAMIC)
            body->SetLinearVelocity(velocityX, velocityY);
        else if (body->GetType() == Physics::Body::Type::KINEMATIC) {
            const float posX = body->GetPosition().x,
                        posY = body->GetPosition().y;
            body->SetTransform((posX + velocityX), (posY + velocityY));
        }
    }
    else {
        velocityX = velX / 1000.0f;
        velocityY = velY / 1000.0f;
    }
}


//--------------------------------


void Sprite::SetVelocityX(float velX) 
{ 
    if (!active)
        return;

    if (m_bodies.size()) 
    {
        velocityX = velX; 

        const std::shared_ptr<Physics::Body>& body = m_bodies[0];

        if (body->GetType() == Physics::Body::Type::DYNAMIC)
            body->SetLinearVelocity(velocityX, body->GetLinearVelocity().y);

        else if (body->GetType() == Physics::Body::Type::KINEMATIC) {
            const float posX = body->GetPosition().x;
            body->SetTransform((posX + velocityX), body->GetPosition().y);
        }
    }
    else
        velocityX = velX / 1000.0f;    
}


//---------------------------------


void Sprite::SetVelocityY(float velY) 
{ 
    if (!active)
        return;
         
    if (m_bodies.size()) 
    {
        velocityY = velY;

        const std::shared_ptr<Physics::Body>& body = m_bodies[0];

        if (body->GetType() == Physics::Body::Type::DYNAMIC)
            body->SetLinearVelocity(body->GetLinearVelocity().x, velocityY);
            
        else if (body->GetType() == Physics::Body::Type::KINEMATIC) {
            const float posY = body->GetPosition().y;
            body->SetTransform(body->GetLinearVelocity().x, (posY + velocityY));
        }
    }
    else
        velocityY = velY / 1000.0f;  
}


//----------------------------- set impulse x


void Sprite::SetImpulse(float x, float y) 
{
    if (active) 
    {
        if (m_bodies.size()) {
            const std::shared_ptr<Physics::Body>& body = m_bodies[0];
            body->GetType() == Physics::Body::Type::DYNAMIC;
            body->ApplyLinearImpulse(x * 10000, y * 10000);
        }
        else 
            SetVelocity(x, y);
    }
}


//----------------------------- set impulse x


void Sprite::SetImpulseX(float x) 
{
    if (active) 
    {
        if (m_bodies.size()) {
            const std::shared_ptr<Physics::Body>& body = m_bodies[0];
            body->GetType() == Physics::Body::Type::DYNAMIC;
            body->ApplyLinearImpulse(x * 10000, body->GetLinearVelocity().y);
        }
        else 
            SetVelocityX(x);
    }
}


//----------------------------- set impulse y


void Sprite::SetImpulseY(float y) 
{
    if (active) 
    {
        if (m_bodies.size()) {
            const std::shared_ptr<Physics::Body>& body = m_bodies[0];
            body->GetType() == Physics::Body::Type::DYNAMIC;
            body->ApplyLinearImpulse(body->GetLinearVelocity().x, y * 10000);
        }
        else 
            SetVelocityY(y);
    }
}


//----------------------------- physics bodies


void Sprite::RemoveBodies() 
{
    //reset texture position to normal coords

    const float x = (m_bodies[0]->GetPosition().x / scale.x) - m_bodies[0]->xOff,
                y = (m_bodies[0]->GetPosition().y / scale.y) - m_bodies[0]->yOff;

    for (auto it = m_bodies.begin(); it != m_bodies.end(); ++it) 
        Physics::DestroyBody(*it);

    m_bodies.clear();

    SetPosition(x, y);
}


//----------------------------- 

void Sprite::AddBody(const std::shared_ptr<Physics::Body>& body) { 
    m_bodies.emplace_back(body);
}


//----------------------------- 



std::shared_ptr<Physics::Body> Sprite::GetBody(int index) { 
    return index < m_bodies.size() ? m_bodies[index] : nullptr;
}


//----------------------------- 


std::vector<std::shared_ptr<Physics::Body>>& Sprite::GetBodies() {
    return m_bodies;
} 


//-----------------------------


const int Sprite::GetBodyDataType() { 
    for (const auto& body : m_bodies)
        return body->pointer; 
    return 0;
}


//-----------------------------


void Sprite::SetContact(bool active, ContactDirection direction) 
{ 
    switch (direction)
    {
        case ContactDirection::NONE:
        default: break;
        case ContactDirection::LEFT: m_contact.left = active; break;
        case ContactDirection::RIGHT: m_contact.right = active; break;
        case ContactDirection::BOTTOM: m_contact.bottom = active; break;
        case ContactDirection::TOP: m_contact.top = active; break;
    } 

    m_contact.active = (m_contact.left || m_contact.right || m_contact.top || m_contact.bottom);
}


//----------------------------- set texture


void Sprite::SetTexture(const std::string& key)
{  
    if (System::Application::resources->textures.find(key) == System::Application::resources->textures.end()) 
        return;

    this->key = key; 

    texture = *Graphics::Texture2D::Get(key);

    m_isSpritesheet = false;
    m_resourceData.clear();
    m_currentAnim = { "", false, 0, 0, 0 };

    frames = 0;
    currentFrame = 0;
}


//-----------------------------


void Sprite::SetFrame(int frame) 
{ 
    currentFrame = frame; 

    if (m_type == TILE) 
    {
        const uint32_t columns = Graphics::Texture2D::Get(key)->Width / texture.FrameWidth;

        int atlasCol = currentFrame % columns,
            atlasRow = currentFrame / columns,
            pixelX = (atlasCol * texture.FrameWidth),
            pixelY = (atlasRow * texture.FrameHeight); 

        texture.MinU = pixelX / texture.Width;
        texture.MinV = pixelY / texture.Height;
        texture.MaxU = (pixelX + texture.FrameWidth) / texture.Width;
        texture.MaxV = (pixelY + texture.FrameHeight) / texture.Height;
    }
    else {
        texture.MinU = 0.0f;
        texture.MinV = 0.0f;
        texture.MaxU = 1.0f;
        texture.MaxV = 1.0f;
    }
}


//-----------------------------


void Sprite::SetStroke(bool isOutlined, const Math::Vector3& color, float width) 
{
    outlineEnabled = isOutlined;

    if (outlineEnabled) {
        outlineWidth = width;
        outlineColor = color;
    }

    SetShader(outlineEnabled ? "outline sprite" : "sprite");
}


//----------------------------- read frame data


void Sprite::ReadSpritesheetData()
{    
    const auto spritesheet = System::Resources::Manager::GetSpritesheetPath(key);
    const auto rawSpritesheetData = System::Resources::Manager::GetRawSpritesheetData(key);

    //json file

    if (spritesheet && System::Utils::str_endsWith(*spritesheet, ".json")) 
    {
        #if USE_JSON == 1 

            std::ifstream JSON(*spritesheet);

            const json data = json::parse(JSON);

                for (const auto& frame : data["frames"])
                    if (frame.contains("frame")) 
                    {
                        const unsigned int x = frame["frame"]["x"],
                                           y = frame["frame"]["y"],
                                           w = frame["frame"]["w"],
                                           h = frame["frame"]["h"];

                        m_resourceData.push_back({ x, y, w, h });
                    }

            frames = m_resourceData.size();

        #else 
            LOG("Sprite: an attempt to load JSON failed, because JSON has not been enabled.");
        #endif

    }

    //int array

    else if (rawSpritesheetData) {
        frames = rawSpritesheetData->size();
        m_resourceData = *rawSpritesheetData; 
    } 

    //not a spritesheet

    else 
        return;
    
    m_isSpritesheet = true;
}



//------------------------------------------ animations


void Sprite::PlayAnimation (
    const std::string& key, 
    bool yoyo, 
    int rate, 
    int repeat, 
    bool reverse, 
    std::function<void()>&& callback
) 
{ 
    if (key == m_animKey &&  m_currentAnim.reverse == reverse && !m_animFinished)
        return;
        
    const auto anim = anims.find(key.c_str());

    if (anim == anims.end()) 
        return;
    
    m_animKey = key;
    m_lastAnimKey = key;
    m_animTimer = 0.0f;
    m_animComplete = false;
    m_animFinished = false;
    m_lastSceneTime = System::Game::GetScene()->animTimer;

    m_currentAnim.key = key;
    m_currentAnim.reverse = reverse;
    m_currentAnim.repeat = repeat;
    m_currentAnim.yoyo = yoyo;
    m_currentAnim.rate = rate;
    m_animDirection = reverse ? -1 : 1;
    m_currentAnim.callback = callback;
    
    int startFrame = anim->second.first,
        endFrame = anim->second.second;

    SetFrame(reverse ? endFrame : startFrame);
}
		

//------------------------------------------ 


void Sprite::StopAnimation() { 
    m_animTimer = 0.0f;
    m_animComplete = false;
    m_animFinished = false;
    m_animKey = "";
    m_currentAnim.key = "";
}


//-----------------------------------------


void Sprite::PauseAnimation(bool pause) {
    m_animPaused = pause;
}


//------------------------------------------


void Sprite::Update()
{
    //update physics bodies if any

    for (const auto& body : m_bodies)
        if (body->IsEnabled() &&  
            body->GetType() == Physics::Body::Type::DYNAMIC || 
            body->GetType() == Physics::Body::Type::KINEMATIC
        ) {
            const Math::Vector2 pos = body->GetPosition(); 
            SetPosition(pos.x - body->xOff, pos.y - body->yOff);
        }
}  

//------------------------------------------ render sprite / update transformations


void Sprite::Render(int shaderID)
{
    if (!alive)
        return;

    //update spritesheet UV subtexturing if applicable

    if (m_isSpritesheet) 
    {
        const float currentFrameX = (float)m_resourceData[currentFrame][0],
                    currentFrameY = (float)m_resourceData[currentFrame][1],
                    currentFrameWidth = (float)m_resourceData[currentFrame][2],
                    currentFrameHeight = (float)m_resourceData[currentFrame][3],
                    factorX = (float)m_resourceData[currentFrame][4],
                    factorY = (float)m_resourceData[currentFrame][5];

        texture.FrameWidth = currentFrameWidth; 
        texture.FrameHeight = currentFrameHeight;

        //texture coordinates for tiles are varying min and max uvs for texture extrusion

        texture.U1 = m_type == TILE ? (currentFrameX * currentFrameWidth) / texture.Width : (currentFrameX * factorX) / texture.Width;      
        texture.U2 = m_type == TILE ? ((currentFrameX + 1) * currentFrameWidth) / texture.Width : ((currentFrameX + currentFrameWidth) * factorX) / texture.Width;
        texture.V1 = m_type == TILE ? (currentFrameY * currentFrameHeight) / texture.Height : (currentFrameY * factorY) / texture.Height; 
        texture.V2 = m_type == TILE ? ((currentFrameY + 1) * currentFrameHeight) / texture.Height : ((currentFrameY + currentFrameHeight) * factorY) / texture.Height; 
    }

    //sprite model rotation transformation

    glm::mat4 identityMatrix = glm::mat4(1.0f); 

    identityMatrix = glm::translate(identityMatrix, { 0.5f * texture.FrameWidth + position.x, 0.5f * texture.FrameHeight + position.y, 0.0f }); 
    identityMatrix = glm::rotate(identityMatrix, glm::radians(rotation), { 0.0f, 0.0f, 1.0f }); 
    identityMatrix = glm::scale(identityMatrix, { scale.x, scale.y, 1.0f });
    identityMatrix = glm::translate(identityMatrix, { -0.5f * texture.FrameWidth - position.x, -0.5f * texture.FrameHeight - position.y, 0.0f });

    //update texture

    if (active && renderable)
    {
        const auto camera = System::Application::game->camera;

        float scrollX = scrollFactor.x, 
              scrollY = scrollFactor.y;

        #if STANDALONE == 0
            scrollX = 1.0f; 
            scrollY = 1.0f;
        #endif

        float zoom = !IsSprite() ? 1.0f : *System::Application::game->camera->GetZoom();
        const Math::Vector4& pm = System::Application::game->camera->GetProjectionMatrix(System::Display::resolutionWidth, System::Display::resolutionHeight, zoom);
        const Math::Matrix4& vm = camera->GetViewMatrix((camera->GetPosition()->x * scrollX), (camera->GetPosition()->y * scrollY));
        const glm::highp_mat4 projMat = (glm::highp_mat4)glm::ortho(pm.r, pm.g, pm.b, pm.a, -1.0f, 1.0f); 
    
        glm::mat4 mvp = projMat * glm::mat4({ vm.a.r, vm.a.g, vm.a.b, vm.a.a }, 
                                            { vm.b.r, vm.b.g, vm.b.b, vm.b.a }, 
                                            { vm.c.r, vm.c.g, vm.c.b, vm.c.a }, 
                                            { vm.d.r, vm.d.g, vm.d.b, vm.d.a }) * identityMatrix;
   
        if (!IsSprite()) //UI do not have view matrix
            mvp = projMat * glm::mat4(1.0f) * identityMatrix;

        const float r = tint.x, 
                    g = tint.y, 
                    b = tint.z;

        float whiteout = 0.0f; 

        if (texture.Whiteout) 
            whiteout = 1.0f;

        const Math::Vector4 color = { r, g, b, alpha };

        const Math::Matrix4 modelViewProj = { 
            { mvp[0][0], mvp[0][1], mvp[0][2], mvp[0][3] }, 
            { mvp[1][0], mvp[1][1], mvp[1][2], mvp[1][3] },   
            { mvp[2][0], mvp[2][1], mvp[2][2], mvp[2][3] },  
            { mvp[3][0], mvp[3][1], mvp[3][2], mvp[3][3] }
        };

        //update texture

        texture.Update(
            shaderKey, 
            position, 
            color, 
            outlineColor,
            modelViewProj, 
            drawStyle,
            outlineEnabled ? outlineWidth : 0.0f, 
            whiteout,
            depth, 
            flipX, 
            flipY
        );  
    }

    //play current animation

    if (m_isSpritesheet && m_animKey.length())
    {
        auto* scene = System::Game::GetScene();

        if (!m_animPaused && m_isSpritesheet && active)
        {
            const auto anim = anims.find(m_animKey.c_str());
            const float sceneAnimTimer = scene->animTimer;

            if (anim == anims.end() || scene->IsPaused()) 
                return;
            
            int startFrame = anim->second.first,
                endFrame = anim->second.second,
                frameCount = (endFrame - startFrame) + 1;

            float rate = std::max(0.0f, (float)m_currentAnim.rate),
                  frameDuration = 1.0f / rate;

            if (rate <= 0.0f)
                return;

            if (m_animKey != m_lastAnimKey) 
            {
                m_lastAnimKey = m_animKey;
                m_animTimer = 0.0f;
                m_lastSceneTime = sceneAnimTimer;
                m_animDirection = m_currentAnim.reverse ? -1 : 1;
                m_animComplete = false;
                m_animFinished = false;
                
                SetFrame(m_currentAnim.reverse ? endFrame : startFrame);

                if (frameCount > 1) {
                    int cycleSteps = m_currentAnim.yoyo ? (frameCount - 1) * 2 : frameCount;
                    float cycleDuration = cycleSteps * frameDuration;
                    m_lastSceneTime = sceneAnimTimer - std::fmod(sceneAnimTimer, cycleDuration);
                }
                else 
                    m_lastSceneTime = sceneAnimTimer;
            }
  
            if (m_animFinished && m_currentAnim.repeat != -1) 
                return;
            
            if (frameCount <= 1) {
                SetFrame(startFrame);
                return;
            }

            const float dt = sceneAnimTimer - m_lastSceneTime;

            m_lastSceneTime = sceneAnimTimer;

            if (startFrame == endFrame) {
                SetFrame(startFrame);
                return;
            }

            m_animTimer += dt;

            while (m_animTimer >= frameDuration)
            {
                m_animTimer -= frameDuration;
                int nextFrame = currentFrame + m_animDirection;

                if (m_currentAnim.yoyo)
                {
                    if (m_currentAnim.reverse)
                    {
                        if (nextFrame < endFrame) {
                            m_animDirection = 1;
                            nextFrame = startFrame + 1;
                        }
                        else if (m_animDirection == 1 && nextFrame >= endFrame) 
                        {
                            m_animDirection = -1;
                            nextFrame = endFrame;
                            m_animComplete = true;

                            if (m_currentAnim.repeat > 0)
                                m_currentAnim.repeat--;

                            if (m_currentAnim.repeat == 0) {
                                m_animFinished = true;
                                SetFrame(endFrame);
                                break;
                            }
                        }
                    }
                    else
                    {
                        if (nextFrame > endFrame) {
                            m_animDirection = -1;
                            nextFrame = endFrame - 1;
                        }
                        else if (m_animDirection == -1 && nextFrame <= startFrame) 
                        {
                            m_animDirection = 1;
                            nextFrame = startFrame;
                            m_animComplete = true;

                            if (m_currentAnim.repeat > 0)
                                m_currentAnim.repeat--;

                            if (m_currentAnim.repeat == 0) {
                                m_animFinished = true;
                                SetFrame(startFrame);
                                break;
                            }
                        }
                    }
                }
                else 
                {
                    if (m_currentAnim.reverse)
                    {
                        if (nextFrame < startFrame)
                        {
                            m_animComplete = true;

                            if (m_currentAnim.repeat > 0)
                                m_currentAnim.repeat--;

                            if (m_currentAnim.repeat == 0) {
                                m_animFinished = true;
                                SetFrame(startFrame);
                                break;
                            }

                            nextFrame = endFrame;
                        }
                    }
                    else 
                    {
                        if (nextFrame > endFrame)
                        {
                            m_animComplete = true;

                            if (m_currentAnim.repeat > 0)
                                m_currentAnim.repeat--;

                            if (m_currentAnim.repeat == 0) {
                                m_animFinished = true;
                                SetFrame(endFrame);
                                break;
                            }

                            nextFrame = startFrame;
                        }
                    }
                }

                SetFrame(nextFrame);
            }

            //fire animation callback

            if (m_animComplete && m_currentAnim.callback != nullptr) 
                m_currentAnim.callback();
        }

        if (shaderID != -1)
            System::Renderer::Flush(texture.IsOpaque(), shaderID); 
    }
}
 


//----------------------------------- (sprite overlap not box2d related)


const bool Sprite::CheckOverlap(const std::shared_ptr<Sprite>& spriteA, const std::shared_ptr<Sprite>& spriteB)
{
    //x axis

    const bool collisionX = spriteA->position.x + spriteA->texture.FrameWidth / 2 >= spriteB->position.x &&
                            spriteB->position.x + spriteB->texture.FrameWidth / 2 >= spriteA->position.x,

    //y axis

               collisionY = spriteA->position.y + spriteA->texture.FrameHeight / 2 >= spriteB->position.y &&
                            spriteB->position.y + spriteB->texture.FrameHeight / 2 >= spriteA->position.y;

    return collisionX && collisionY;

}
 
