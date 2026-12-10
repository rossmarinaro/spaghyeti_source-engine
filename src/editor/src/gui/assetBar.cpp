#include "./gui.h"
#include "../assets/assets.h"
#include "../editor.h"

static int _thumbnail_begin = 0;

//-------------- apply currently opened folder

void SetFolder(bool isOpen, const std::string& type = "") {
    editor::AssetManager::Get()->folderSelected = isOpen;
    if (type.length())
        editor::AssetManager::Get()->currentFolder = type;
}

//--------------- display thumbnail


void editor::GUI::displayThumbnail(const std::vector<std::pair<std::string, unsigned int>>& vec) 
{
    if (vec.empty()) 
        return;

    ImGui::BeginGroup();

    const ImVec2 thumbnailSize = ImVec2(70, 70);

    const int stride = 5,
              totalItems = static_cast<int>(vec.size());

    int columnCount = std::clamp(30, 1, totalItems),
        maxValidBegin = std::max(0, totalItems - columnCount),
        currentBegin = _thumbnail_begin;

    bool disableBack = (currentBegin <= 0),
         disableNext = (currentBegin >= maxValidBegin);

    if (disableBack) 
        ImGui::BeginDisabled();

    if (ImGui::Button("back")) 
        currentBegin -= stride;

    if (disableBack) 
        ImGui::EndDisabled();

    ImGui::SameLine();

    if (disableNext) 
        ImGui::BeginDisabled();

    if (ImGui::Button("next")) 
        currentBegin += stride;

    if (disableNext) 
        ImGui::EndDisabled();

    ImGui::EndGroup();

    _thumbnail_begin = std::clamp(currentBegin, 0, maxValidBegin);

    int itemsToRender = std::min(columnCount, totalItems - _thumbnail_begin);
    bool isImagesVec = (&vec == &AssetManager::Get()->images);
    const std::string& currentFolder = AssetManager::Get()->currentFolder;

    ImGui::Columns(5, "image thumbnails", false);

    for (int step = 0; step < itemsToRender; step++) 
    {
        int i = _thumbnail_begin + step;

        if (i < 0 || i >= totalItems) 
            break;

        const std::string& assetName = vec[i].first;
        const std::string folder = AssetManager::GetFolder(assetName);
         
        if (folder.empty() || folder != currentFolder) 
            continue;

        const auto tex = Graphics::Texture2D::Get(assetName);

        if (!tex) 
            continue;

        unsigned int rawID = static_cast<unsigned int>(tex->ID);

        if (rawID == 0 || !glIsTexture(rawID)) 
            continue;

        int textureID = isImagesVec ? tex->ID : vec[i].second;

        if (textureID <= 0) 
            continue;

        ImGui::PushID(i);

        if (tex->Width > 2048 || tex->Height > 2048) {
            if (ImGui::Button("Large\nImg", thumbnailSize)) 
                AssetManager::Get()->selectedAsset = assetName;
            ImGui::PopID();
            continue;
        }

        /* if (ImGui::Button(assetName.c_str(), thumbnailSize)) { */if (ImGui::ImageButton("##thumbnail_slot", (void*)(intptr_t)textureID, thumbnailSize)) {
            AssetManager::Get()->selectedAsset = assetName;
            Editor::Log("Current asset selected: " + assetName);
        }

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) 
            ImGui::SetTooltip("%s", assetName.c_str()); 

        ImGui::NextColumn();
        ImGui::PopID();
    }

    ImGui::Columns(1);
}


//--------------- render folder contents


void editor::GUI::RenderAssets()
{

    if (ImGui::MenuItem("Open", "Ctrl+A"))
        Editor::Get()->events->OpenFile();

    if (AssetManager::Get()->folderSelected)
        if (ImGui::MenuItem("Go Back"))
            SetFolder(false);

    if (editor::AssetManager::Get()->folderSelected) 
    {
        std::vector<std::pair<std::string, GLuint>>* vec;

        if (AssetManager::Get()->currentFolder == "/images/")
            vec = &AssetManager::Get()->images;

        if (AssetManager::Get()->currentFolder == "/audio/") 
            vec = &AssetManager::Get()->audio;

        if (AssetManager::Get()->currentFolder == "/data/")
            vec = &AssetManager::Get()->data;

        if (AssetManager::Get()->currentFolder == "/fonts/")
            vec = &AssetManager::Get()->text;
    }
    
    ImGui::Separator();  

    if (AssetManager::Get()->folderSelected)
    {
        if (AssetManager::Get()->currentFolder == "/images/")
            displayThumbnail(AssetManager::Get()->images);

        if (AssetManager::Get()->currentFolder == "/audio/") 
            displayThumbnail(AssetManager::Get()->audio);

        if (AssetManager::Get()->currentFolder == "/data/")
            displayThumbnail(AssetManager::Get()->data);

        if (AssetManager::Get()->currentFolder == "/fonts/")
            displayThumbnail(AssetManager::Get()->text);
    }

    else 
    {
        if (ImGui::ImageButton("image", (void*)(intptr_t) Graphics::Texture2D::Get("folder src")->ID, ImVec2(70, 70)/* , ImVec2(0, 1), ImVec2(1, 0) */))
            SetFolder(true, "/images/");
 
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("images");

        ImGui::SameLine(); 

        if (ImGui::ImageButton("audio", (void*)(intptr_t) Graphics::Texture2D::Get("folder src")->ID, ImVec2(70, 70)/* , ImVec2(0, 1), ImVec2(1, 0) */))
            SetFolder(true, "/audio/");

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("audio");

        ImGui::SameLine(); 

        if (ImGui::ImageButton("data", (void*)(intptr_t) Graphics::Texture2D::Get("folder src")->ID, ImVec2(70, 70)/* , ImVec2(0, 1), ImVec2(1, 0) */))
            SetFolder(true, "/data/");

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("data");

        ImGui::SameLine(); 

        if (ImGui::ImageButton("fonts", (void*)(intptr_t) Graphics::Texture2D::Get("folder src")->ID, ImVec2(70, 70)/* , ImVec2(0, 1), ImVec2(1, 0) */))
            SetFolder(true, "/fonts/");

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("fonts");
    }

}