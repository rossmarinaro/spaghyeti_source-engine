#include "./node.h"
#include "../gui/gui.h"
#include "../editor.h"
#include "../assets/assets.h"
#include "../../../../build/sdk/include/app.h"

using namespace editor;


SpawnerNode::SpawnerNode(bool init):  
    Node(init, SPAWNER), 
    m_spawnType("sprite"),
    m_bodyType("kinematic"),
    m_shapeType("box"),
    m_category("red")
{  
    typeOf = Entity::SPRITE;
    category = 0;
    textureKey = "";
    behaviorKey = "";
    animationKey = ""; 
    width = 0.0f;
    height = 0.0f;
    spawnWidth = System::Display::resolutionWidth;
    spawnHeight = System::Display::resolutionHeight;
    loop = false;
    alpha = 1.0f;
    tint = { 1.0f, 1.0f, 1.0f }; 

    body = { false, {}};

    rectHandle = nullptr;
    m_textHandle = nullptr; 

    if (m_init) {
        CreateMarker();
        Editor::Log("Spawner node " + name + " created.");   
    }
}


//---------------------------


SpawnerNode::~SpawnerNode() {
    if (m_init)
        Editor::Log("Spawner node " + name + " deleted.");
}


//---------------------------


void SpawnerNode::Reset(int component_type)
{
    const auto scene = System::Game::GetScene();
    
    if (rectHandle)
        scene->DestroyEntity(rectHandle);

    if (m_textHandle)
        scene->DestroyEntity(m_textHandle);
} 

//---------------------------


void SpawnerNode::ApplyTexture(const std::string& asset) {
    m_currentTexture = Graphics::Texture2D::Get(asset)->ID;  
    textureKey = asset;
    EventListener::UpdateSession();
}

//---------------------------


void SpawnerNode::CreateMarker() 
{
    const auto scene = System::Game::GetScene();
    rectHandle = scene->CreateGeom(0.0f, 0.0f, 80.0f, 80.0f);
    m_textHandle = scene->CreateText("spawner", 0.0f, 0.0f, "", 2);

    rectHandle->SetTint({ 1.0f, 0.0f, 0.0f });
    m_textHandle->SetTint({ 0.0f, 0.0f, 1.0f });

    scene->SetInteractive(rectHandle); 
    EventListener::UpdateSession();
}


//---------------------------  


void SpawnerNode::Update(std::vector<std::shared_ptr<Node>>& arr)
{
    ImGui::Separator(); 

    {
        assert(active);

        ImGui::PushID(("(Spawner) " + name).c_str());

        std::string selText = (Editor::selectedEntity && rectHandle) && Editor::selectedEntity->ID == rectHandle->ID ? "<SELECTED> " : "";

        if (GUI::Get()->collapseFolders)
            ImGui::SetNextItemOpen(false, ImGuiCond_Always);

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.25f, 0.5f, 0.25f, 1.0f));
        bool open = ImGui::TreeNodeEx((void*)(intptr_t)0, ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick, (selText + "(Spawner) " + name).c_str());
        ImGui::PopStyleColor();

        if (open)
        {
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
                Editor::Get()->events->selected_nodes = &nodes;

            Node::Update(arr);

            if (ImGui::Button("Select") && rectHandle) 
                Editor::FocusEntity(rectHandle);

            if (show_options)
            {
                static const char* items[] = { "sprite", "geometry" };

                if (ImGui::BeginCombo("type", m_spawnType.c_str()))
                {
                    for (int n = 0; n < IM_ARRAYSIZE(items); n++)
                    {
                        bool is_sel = (m_spawnType == items[n]);

                        if (ImGui::Selectable(items[n], is_sel)) 
                            switch (n) {
                                case 0: typeOf = Entity::SPRITE; break;
                                case 1: typeOf = Entity::GEOMETRY; break;
                                default: break;
                            }

                        if (is_sel)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                static const char* colors[] = { "red", "orange", "yellow", "green", "blue", "indigo", "violet", "black", "white" };

                if (ImGui::BeginCombo("category", m_category.c_str()))
                {
                    for (int n = 0; n < IM_ARRAYSIZE(colors); n++)
                    {
                        bool is_sel = (m_category == colors[n]);

                        if (ImGui::Selectable(colors[n], is_sel)) 
                            category = n;

                        if (is_sel)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                if (ImGui::BeginMenu("select behavior script")) 
                {
                    if (behaviorKey.size())
                        ImGui::Text(behaviorKey.c_str());
                    else 
                        ImGui::Text("no behavior selected.");

                    ImGui::Separator();

                    if (ImGui::MenuItem("no behavior")) {
                        behaviorKey = "";
                        EventListener::UpdateSession();
                    }

                    //iterate over script dirs

                    std::string scriptDir = AssetManager::Get()->script_dir;

                    if (!std::filesystem::is_empty(Editor::projectPath + scriptDir))
                        for (const auto& script : std::filesystem::recursive_directory_iterator(Editor::projectPath + scriptDir)) 
                            if (!script.is_directory()) 
                            {
                                std::string filename = script.path().filename().string();

                                if (System::Utils::str_endsWith(filename, ".h")) {

                                    std::string file_name = System::Utils::ReplaceFrom(filename, ".", "");

                                    if (ImGui::MenuItem(file_name.c_str())) { 
                                        std::string className(file_name);
                                        className[0] = toupper(className[0]);
                                        behaviorKey = className;
                                        EventListener::UpdateSession();
                                    }
                                }
                        
                            }

                    ImGui::EndMenu();
                }

                //sprite

                if (typeOf == Entity::SPRITE)
                {
                    if (ImGui::ImageButton("texture button", (void*)(intptr_t)m_currentTexture, ImVec2(50, 50)) && System::Utils::GetFileType(AssetManager::Get()->selectedAsset) == System::Resources::Manager::IMAGE)
                        ApplyTexture(AssetManager::Get()->selectedAsset);
                
                    else if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && AssetManager::Get()->selectedAsset.length() && System::Utils::GetFileType(AssetManager::Get()->selectedAsset) != System::Resources::Manager::IMAGE)
                        ImGui::SetTooltip("cannot set texture because selected asset is not of type image."); 

                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && m_currentTexture)
                        ImGui::SetTooltip(textureKey.c_str());

                    if (ImGui::BeginMenu("select preloaded spritesheet")) 
                    {
                        if (spriteSheetKey.first.size())
                            ImGui::Text(spriteSheetKey.first.c_str());
                        else 
                            ImGui::Text("no spritesheet selected.");

                        ImGui::Separator();

                        if (Editor::Get()->spritesheets.size())
                            for (const auto& spritesheet : Editor::Get()->spritesheets) {   
                                if (ImGui::MenuItem(spritesheet.first.c_str())) {
                                    spriteSheetKey = spritesheet;
                                    EventListener::UpdateSession();
                                }
                            }
                        else
                            ImGui::Text("no spritesheets loaded.");

                        ImGui::EndMenu();
                    }

                    if (ImGui::BeginMenu("select preloaded animations")) 
                    {
                        if (animationKey.size())
                            ImGui::Text(animationKey.c_str());
                        else 
                            ImGui::Text("no animation selected.");

                        ImGui::Separator();

                        if (Editor::Get()->animators.size())
                            for (const auto& animator : Editor::Get()->animators) {   
                                if (ImGui::MenuItem(animator.textureKey.c_str())) {
                                    animationKey = animator.textureKey;
                                    EventListener::UpdateSession();
                                }
                            }
                        else
                            ImGui::Text("no spritesheets loaded.");

                        ImGui::EndMenu();
                    }

                    if (ImGui::BeginMenu("define physics body")) 
                    {
                        const std::string exists = body.exist ? "true" : "false";

                        if (ImGui::Button(("exists: " + exists).c_str())) 
                            body.exist = !body.exist;

                        if (m_shapeType == "box") 
                        { 
                            ImGui::SliderFloat("width", &body.self.width, 0.0f, Editor::Get()->worldWidth); 
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();

                            ImGui::SliderFloat("height", &body.self.height, 0.0f, Editor::Get()->worldHeight);
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();
                        }

                        if (m_shapeType == "circle") {
                            ImGui::SliderFloat("radius", &body.self.radius, 0.0f, Editor::Get()->worldWidth);
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();
                        }

                        ImGui::SliderFloat("offset x", &body.self.x, -Editor::Get()->worldWidth, Editor::Get()->worldWidth);  
                        if (ImGui::IsItemDeactivatedAfterEdit())
                            EventListener::UpdateSession();

                        ImGui::SliderFloat("offset y", &body.self.y, -Editor::Get()->worldHeight, Editor::Get()->worldHeight);
                        if (ImGui::IsItemDeactivatedAfterEdit())
                            EventListener::UpdateSession();

                        if (ImGui::Checkbox("is sensor", &body.self.isSensor))
                            EventListener::UpdateSession();
                        
                        static const char* pt_items[] = { "dynamic", "kinematic", "static" };

                        if (ImGui::BeginCombo("type", m_bodyType.c_str()))
                        {
                            for (int n = 0; n < IM_ARRAYSIZE(pt_items); n++)
                            {
                                bool is_sel = (m_bodyType == pt_items[n]);

                                if (ImGui::Selectable(pt_items[n], is_sel)) 
                                {
                                    m_bodyType = pt_items[n];
                                    
                                    if (m_bodyType == "static")
                                        body.self.type = Physics::Body::Type::STATIC;

                                    if (m_bodyType == "dynamic")
                                        body.self.type = Physics::Body::Type::DYNAMIC;

                                    if (m_bodyType == "kinematic")
                                        body.self.type = Physics::Body::Type::KINEMATIC;
                                }

                                if (is_sel)
                                    ImGui::SetItemDefaultFocus();
                            }

                            ImGui::EndCombo();
                        }

                        static const char* shape_items[] = { "box", "circle" };

                        if (ImGui::BeginCombo("shape", m_shapeType.c_str()))
                        {
                            for (int n = 0; n < IM_ARRAYSIZE(shape_items); n++)
                            {
                                bool is_sel = (m_shapeType == shape_items[n]);

                                if (ImGui::Selectable(shape_items[n], is_sel)) 
                                    m_shapeType = shape_items[n];

                                if (is_sel)
                                    ImGui::SetItemDefaultFocus();
                            }

                            ImGui::EndCombo();
                        }

                        if (body.self.type == Physics::Body::Type::DYNAMIC) 
                        {
                            ImGui::SliderFloat("density", &body.self.density, 0.0f, 1000.0f);
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();

                            ImGui::SliderFloat("friction", &body.self.friction, 0.0f, 1.0f);
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();

                            ImGui::SliderFloat("restitution", &body.self.restitution, 0.0f, 1.0f);
                            if (ImGui::IsItemDeactivatedAfterEdit())
                                EventListener::UpdateSession();
                        }

                        ImGui::EndMenu();
                    }
                }

                //geometry

                if (typeOf == Entity::GEOMETRY)
                {
                    ImGui::SliderFloat("width", &width, -Editor::Get()->worldWidth, Editor::Get()->worldWidth); 
                    if (ImGui::IsItemDeactivatedAfterEdit())
                        EventListener::UpdateSession();

                    ImGui::SliderFloat("height", &height, -Editor::Get()->worldHeight, Editor::Get()->worldHeight); 
                    if (ImGui::IsItemDeactivatedAfterEdit())
                        EventListener::UpdateSession();
                }

                ImGui::SliderFloat("position x", &positionX, 0.0f, Editor::Get()->worldWidth);
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::SliderFloat("position y", &positionY, 0.0f, Editor::Get()->worldHeight); 
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::SliderFloat("spawn width", &spawnWidth, 0.0f, Editor::Get()->worldWidth);  
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::SliderFloat("spawn height", &spawnHeight, 0.0f, Editor::Get()->worldHeight); 
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::ColorEdit3("tint", (float*)&tint); 
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::SliderInt("depth", &depth, 0, 1000);
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                ImGui::SliderFloat("alpha", &alpha, 0.0f, 1.0f);
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                if (ImGui::Checkbox("loop", &loop))
                    EventListener::UpdateSession();
            }

            ImGui::TreePop();
        }

        ImGui::PopID();

    }

}


//------------------------------------


void SpawnerNode::Render(float _positionX, float _positionY, float _rotation, float _scaleX, float _scaleY)
{
    if (rectHandle && m_textHandle) 
    {
        rectHandle->SetPosition(positionX + _positionX, positionY + _positionY);
        m_textHandle->SetPosition((positionX + _positionX) + 8.0f, (positionY + _positionY) + 15.0f);
        m_textHandle->SetDepth(m_textHandle->depth + 1);

        //color coded types

        switch (category) {
            case 0: default:
                m_category = "red";
                rectHandle->SetTint({ 1.0f, 0.0f, 0.0f }); 
                m_textHandle->SetTint({ 0.0f, 0.0f, 1.0f });
            break;
            case 1: 
                m_category = "orange";
                rectHandle->SetTint({ 1.0f, 0.5f, 0.0f }); 
                m_textHandle->SetTint({ 0.0f, 0.0f, 1.0f });
            break;
            case 2: 
                m_category = "yellow";
                rectHandle->SetTint({ 1.0f, 1.0f, 0.0f }); 
                m_textHandle->SetTint({ 0.0f, 1.0f, 0.0f });
            break; 
            case 3: 
                m_category = "green";
                rectHandle->SetTint({ 0.0f, 1.0f, 0.0f }); 
                m_textHandle->SetTint({ 1.0f, 0.0f, 0.0f });
            break; 
            case 4: 
                m_category = "blue";
                rectHandle->SetTint({ 0.0f, 0.0f, 1.0f }); 
                m_textHandle->SetTint({ 1.0f, 0.0f, 0.0f });
            break; 
            case 5: 
                m_category = "indigo";
                rectHandle->SetTint({ 0.5f, 0.0f, 0.5f });
                m_textHandle->SetTint({ 1.0f, 1.0f, 1.0f });
            break; 
            case 6: 
                m_category = "violet";
                rectHandle->SetTint({ 0.25f, 0.0f, 0.4f }); 
                m_textHandle->SetTint({ 1.0f, 1.0f, 1.0f });
            break; 
            case 7: 
                m_category = "black";
                rectHandle->SetTint({ 0.0f, 0.0f, 0.0f }); 
                m_textHandle->SetTint({ 1.0f, 1.0f, 1.0f });
            break; 
            case 8: 
                m_category = "white";
                rectHandle->SetTint({ 1.0f, 1.0f, 1.0f }); 
                m_textHandle->SetTint({ 0.0f, 0.0f, 1.0f });
            break; 
        }
    }

    switch (typeOf) {
        case Entity::SPRITE: m_spawnType = "sprite"; break;
        case Entity::GEOMETRY: m_spawnType = "geometry"; break;
        default: break;
    }

    if (body.exist)
        switch (body.self.type) {
            case Physics::Body::Type::STATIC: m_bodyType = "static"; break;
            case Physics::Body::Type::KINEMATIC: m_bodyType = "kinematic"; break;
            case Physics::Body::Type::DYNAMIC: default: m_bodyType = "dynamic"; break;
        }

    if (System::Game::GetScene()->ListenForInteraction(rectHandle) && ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::GetIO().WantCaptureMouse)
        Editor::FocusEntity(rectHandle);
}


