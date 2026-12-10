#include "./node.h"
#include "../gui/gui.h"
#include "../editor.h"
#include "../assets/assets.h"
#include "../../../../build/sdk/include/app.h"

using namespace editor;


AudioNode::AudioNode(bool init): 
    Node(init, AUDIO),
        m_audioTexture(Graphics::Texture2D::Get("audio src"))
     
{
    audio_source_name = "";
    loop = false;
    volume = 1.0f;

    System::Resources::Manager::Register();
    
    if (m_init)
        Editor::Log("Audio node " + name + " created.");   
}


//--------------------------


void AudioNode::Load() {
    audio_source_name = AssetManager::Get()->selectedAsset;
    AssetManager::Register(audio_source_name);
    EventListener::UpdateSession();
}



//---------------------------
 

AudioNode::~AudioNode() {
    if (m_init)  
        Editor::Log("audio node " + name + " deleted.");
}


//---------------------------


void AudioNode::Reset(int component_type)
{}


//---------------------------


void AudioNode::Update(std::vector<std::shared_ptr<Node>>& arr)
{
    ImGui::Separator(); 

    {
        ImGui::PushID(("(Audio) " + name).c_str());

        if (GUI::Get()->collapseFolders)
            ImGui::SetNextItemOpen(false, ImGuiCond_Always);

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 1.0f, 1.0f, 1.0f));
        bool open = ImGui::TreeNode(("(Audio) " + name).c_str());
        ImGui::PopStyleColor();

        if (open)
        {   
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
                Editor::Get()->events->selected_nodes = &nodes;

            Node::Update(arr);

            if (show_options)
            {
                if (ImGui::ImageButton("audio source", (void*)(intptr_t)m_audioTexture->ID, ImVec2(25, 25), ImVec2(0, 1), ImVec2(1, 0))) {
                    if (System::Utils::GetFileType(AssetManager::Get()->selectedAsset) == System::Resources::Manager::AUDIO)
                        Load();
                }
                    
                else if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && System::Utils::GetFileType(audio_source_name) != System::Resources::Manager::AUDIO) 
                    ImGui::SetTooltip("cannot set texture because selected asset is not of type audio.");

                ImGui::SameLine();

                ImGui::Text(("source: " + audio_source_name).c_str());

                ImGui::SliderFloat("volume", &volume, 0.0f, 1.0f); 
                if (ImGui::IsItemDeactivatedAfterEdit())
                    EventListener::UpdateSession();

                System::Audio::SetVolume(volume);

                if (ImGui::Checkbox("loop", &loop))
                    EventListener::UpdateSession();

                if (ImGui::Button("play"))
                    System::Audio::Play(audio_source_name, loop, volume); 

                ImGui::SameLine();
                
                if (ImGui::Button("stop"))
                    System::Audio::Stop(audio_source_name); 
            }

            ImGui::TreePop(); 
        }
    }

    ImGui::PopID();

}