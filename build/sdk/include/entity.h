#pragma once

#include <any>
#include <functional>
#include <memory>
#include <atomic>
#include "./manager.h"
#include "./inputs.h"
#include "./physics.h"

//base gameobject entity class
class Entity {

    bool m_is_spawn;

    //key val data to be assigned to entity object

	std::map<std::string, std::any> m_data;

	public: 

        Graphics::Texture2D texture;

        enum { GENERIC, UI, SPRITE, GEOMETRY, TEXT, TILE };

		int depth, render_layer;
        uint32_t drawStyle;
		float rotation, alpha, outlineWidth;  
		
        bool flipX, 
             flipY, 
             active, 
             renderable, 
             cull,
             alive,
             outlineEnabled,
             shadowEnabled;

		Math::Vector3 tint, outlineColor, shadowColor; 
		Math::Vector2 position, scale, scrollFactor;
		std::string ID, parentID, name, key, shaderKey;

		template<typename T>
		inline const T GetData(const std::string& key) { 
            if (m_data.find(key) != m_data.end())
                return std::any_cast<T>(m_data.at(key)); 
            return T();
        }

        inline void SetDrawStyle(uint32_t style) { drawStyle = style; }
        inline const int GetType() { return m_type; }
        inline const bool IsSpawn() { return m_is_spawn; }
		inline void SetDepth(int depth) { this->depth = depth; }
		inline void SetAlpha(float alpha) { this->alpha = alpha; }
		inline void SetRotation(float rotation) { this->rotation = rotation; }
		inline void SetPosition(const Math::Vector2& position) { this->position = position; }
		inline void ClearTint() { tint = { 1.0f, 1.0f, 1.0f }; }
		inline void SetTint(const Math::Vector3& tint) { this->tint = tint; }
		inline void SetFlipX(bool flipX) { this->flipX = flipX; }
		inline void SetFlipY(bool flipY) { this->flipY = flipY; }
        inline void SetName(const std::string& name) { this->name = name; }
        inline void SetCull(bool cull) { this->cull = cull; }
        inline void SetScrollFactor(const Math::Vector2& scrollFactor) { this->scrollFactor = scrollFactor; }
        inline void SetStatic(bool is_static) { m_isStatic = is_static; }
		 
        virtual void Update() {}
		virtual void Render(int shaderID = -1) {}
        virtual ~Entity() { s_count--; }

		Entity(int type, bool isSpawn = false);
		Entity(int type, float x, float y, bool isSpawn = false);
        
        const bool IsSprite();
        void SetShader(const std::string& key);
        void SetData(const std::string& key, const std::any& value);
		void SetFlip(bool flipX, bool flipY);
		void SetScale(float scaleX, float scaleY = 1.0f);
		void SetEnabled(bool isEnabled);
        void SetPosition(float x, float y);

        static const std::string GenerateID();
        static bool SortFB(const std::shared_ptr<Entity>& a, const std::shared_ptr<Entity>& b);
        static bool SortBF(const std::shared_ptr<Entity>& a, const std::shared_ptr<Entity>& b);

        static inline int s_depth = 0, 
                          s_count = 0, 
                          s_rendered = 0;

    protected:

        int m_type;
        bool m_isStatic;

    private:

        void Init();
};


//container for shapes 
class Geometry : public Entity {

    public:

		float width, height, radius;

        inline void SetThickness(float thickness) { m_thickness = thickness; }
		inline void SetSize(float radius) { this->radius = radius; } 

		//quad

		Geometry(float x, float y, float width, float height, bool isSpawn = false);

        //TODO: circle

		~Geometry();

		void Render(int shaderID = -1) override;
        void SetSize(float width, float height);

	private:

        enum { QUAD, CIRCLE };

    	int m_type;
        float m_thickness;
};


//text (fonts, embedded fallback)
class Text : public Entity {

    public:	
    
        enum { DEFAULT, FONT };

        static void Init(); 
        static void ShutDown();

        int textType;

        float shadowOffsetX, 
              shadowOffsetY, 
              charoffsetX, 
              charoffsetY;

        std::string content, font; 
       
        void Render(int shaderID = -1) override;
		void SetText(const std::string& content);
        void SetStroke(bool isOutlined, const Math::Vector3& color = { 1.0f, 1.0f, 1.0f }, float width = 1.0f);
        void SetShadow(bool isShadow, const Math::Vector3& color = { 1.0f, 1.0f, 1.0f }, float offsetX = 0.0f, float offsetY = 0.0f);
        void SetSlant(float offsetX, float offsetY);

        const Math::Vector2 GetTextDimensions();
 
       Text(
            const std::string& content, 
            float x, 
            float y, 
            const std::string& font = "", 
            float scale = 1.0f, 
            const Math::Vector3& tint = { 1.0f, 1.0f, 1.0f }
        );

       ~Text();

    private:

        struct Character {
            unsigned int TextureID; //ID handle of the glyph texture
            Math::Vector2   Size;      //size of glyph
            Math::Vector2   Bearing;   //offset from baseline to left/top of glyph
            unsigned int Advance;   //horizontal offset to advance to next glyph
        };

        unsigned int m_pixel_height;

        static inline unsigned int m_VAO, 
                                   m_VBO;

        static inline const unsigned int MAX_CHARS = 128; 

        std::map<char, Character> m_chars;

        void* GetGLTPointer();

};


//sprite container
class Sprite : public Entity { 

	public:  

        enum class ContactDirection { NONE, LEFT, RIGHT, BOTTOM, TOP };

        struct Contact { bool active, top, bottom, left, right; };
        
        struct Anim 
        { 
            std::string key; 
            
            int start = 0, end = 0, 
                rate = 2, repeat = -1; 

            bool yoyo = false, reverse = false; 

            std::function<void()> callback = nullptr;
        };

		int frames, currentFrame;

		float velocityX, velocityY;

		std::map<const std::string, std::pair<int, int>> anims;

        inline const Anim& GetCurrentAnimation() { return m_currentAnim; }
		inline const Contact& IsContacting() { return m_contact; }
		inline const bool IsSpritesheet() const { return m_isSpritesheet; } 
		inline const bool IsAnimComplete() { return m_animComplete; }
        inline void SetFrame(int frame) { currentFrame = frame; }

		const int GetBodyDataType();
        const bool CheckOverlap(const std::shared_ptr<Sprite>& spriteA, const std::shared_ptr<Sprite>& spriteB);
		void SetAsUI(bool isUI);
		void ReadSpritesheetData();
        void RemoveBodies(); 
        void AddBody(const std::shared_ptr<Physics::Body>& body);

        std::shared_ptr<Physics::Body> GetBody(int index = 0);
        std::vector<std::shared_ptr<Physics::Body>>& GetBodies();  
        
        void SetContact(bool active, ContactDirection direction = ContactDirection::NONE);
		void SetTexture(const std::string& key);
        void SetStroke(bool isOutlined, const Math::Vector3& color = { 1.0f, 1.0f, 1.0f }, float width = 1.0f);
        
        void StopAnimation();
        void PauseAnimation(bool pause);
		void PlayAnimation(
            const std::string& key, 
            bool yoyo = false, 
            int rate = 2, 
            int repeat = -1, 
            bool reverse = false, 
            std::function<void()>&& callback = nullptr
        );

		void SetVelocity(float velX = 0.0f, float velY = 0.0f);
		void SetVelocityX(float velX);
		void SetVelocityY(float velY);

        //physics bodies only, defaults to SetVelocity()
		void SetImpulse(float x, float y);

        //physics bodies only, defaults to SetVelocityX()
		void SetImpulseX(float x);

        //physics bodies only, defaults to SetVelocityY()
		void SetImpulseY(float y);

        std::shared_ptr<Sprite> Clone();
        
        Sprite(const std::string& key, float x = 0.0f, float y = 0.0f, bool isSpawn = false, bool isTile = false);
		Sprite(const std::string& key, const Math::Vector2& position);
        Sprite(const Sprite& sprite);
	   
	    ~Sprite();

       	void Render(int shaderID = -1) override;
        void Update() override;

	private:

        int m_animDirection = 1;

        float m_animTimer = 0.0f,
              m_lastSceneTime = 0.0f;

		bool m_isSpritesheet = false, 
			 m_animComplete = false,
             m_animFinished = false,
             m_isAnimPlaying = false,
             m_animPaused = false,
			 m_anim_yoyo = false;

        std::string m_animKey = "",
                    m_lastAnimKey = "";

        Contact m_contact;

		Math::Vector2 m_velocity;
        
        //physics bodies
        std::vector<std::shared_ptr<Physics::Body>> m_bodies; 

		//internal spritesheet data 
		std::vector<std::array<unsigned int, 6>> m_resourceData; 		

        Anim m_currentAnim;
};



