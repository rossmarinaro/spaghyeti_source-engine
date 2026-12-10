#include "../../../../build/sdk/include/app.h"
#include "../assets/assets.h"
#include "../editor.h"
#include "./gui.h"


void editor::GUI::ShowSettings()
{
    auto session = Editor::Get();
    auto am = AssetManager::Get();

    //scenes

    if (ImGui::BeginMenu("Scenes")) 
    {
        if (ImGui::BeginMenu("scenes in queue")) {
            for (int i = 0; i < session->scenes.size(); i++) 
                ImGui::Text(("scene " + std::to_string(i) + ": " + session->scenes[i]).c_str());

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("add"))  
        {
            for (const auto& filename : std::filesystem::directory_iterator(Editor::projectPath)) 
            {
                const auto IterateScenes = [&](const std::filesystem::directory_entry& path) -> void 
                {
                    std::string name = path.path().filename().string();
                    const std::string scene = System::Utils::ReplaceFrom(name, ".", ""); 
                    const auto session = Editor::Get();

                    if (session->events->s_currentScene != scene)
                        if (ImGui::MenuItem((scene).c_str())) 
                            if (std::find_if(session->scenes.begin(), session->scenes.end(), [&](const std::string& s) { return s == scene; }) == session->scenes.end()) 
                                session->scenes.push_back(scene); 
                };

                std::string sceneDir = Editor::projectPath + "scenes";

                std::replace(sceneDir.begin(), sceneDir.end(), '\\', '/');

                if (filename.exists() && System::Utils::str_endsWith(filename.path().string(), ".scene")) 
                    IterateScenes(filename);

                else if (filename.is_directory() && filename.path().string() == sceneDir)
                    for (const auto& f : std::filesystem::directory_iterator(sceneDir)) 
                        if (f.exists() && System::Utils::str_endsWith(f.path().string(), ".scene"))
                            IterateScenes(f);
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("remove")) 
        {
            for (auto scene_it = session->scenes.begin(); scene_it != session->scenes.end(); scene_it++) 
            {
                if (session->events->s_currentScene != *scene_it)
                {
                    if (ImGui::MenuItem((*scene_it).c_str())) {

                        auto it = std::find_if(session->scenes.begin(), session->scenes.end(), [&](const std::string& s ) { return s == *scene_it; });
  
                        if (it != session->scenes.end()) {
                            scene_it = session->scenes.erase(it); 
                            --scene_it;
                        }
                    }
                } 

                else if (session->scenes.size() == 1)
                    ImGui::Text("cannot remove base scene.");
            }

            ImGui::EndMenu();
        }
    
        ImGui::EndMenu();
    }

    //scene global vars

    if (ImGui::BeginMenu("Globals"))
    {

        ImGui::Text("Global Variables");

        ImGui::Separator();

        for (int i = 0; i < session->globals.size(); i++)
        {

            ImGui::PushID(i);

            ImGui::Text("var: %d", i);

            if (ImGui::InputText("name", &session->globals[i].first))
                session->globals_applied = false;

            ImGui::SameLine();

            static const char* items[] = { "int", "float", "bool", "string", "int[]", "float[]", "string[]" };

            if (ImGui::BeginCombo("type", session->globals[i].second.c_str()))
            {
                for (int n = 0; n < IM_ARRAYSIZE(items); n++)
                {
                    bool is_sel = (session->globals[i].second == items[n]);

                    if (ImGui::Selectable(items[n], is_sel)) {
                        session->globals[i].second = items[n];
                        session->globals_applied = false;
                    }

                    if (is_sel)
                        ImGui::SetItemDefaultFocus();
                }

                ImGui::EndCombo();
            }

            ImGui::Separator();

            ImGui::PopID();
        }

        if (ImGui::Button("add"))
            session->globals.push_back({"", ""});

        ImGui::SameLine();

        if (ImGui::Button("delete"))
            if (session->globals.size())
            {
                const std::string type = session->globals.back().second,
                                  var = session->globals.back().first;

                session->globals.pop_back();
                session->globals_applied = false;

                Editor::Log("global variable: " + type + " " + var + " removed.");
            }

        ImGui::SameLine();

        if (ImGui::Button("apply"))
            for (const auto &var : session->globals) 
            {
                if ((!var.first.length() || 
                    !var.second.length()) || 
                    std::adjacent_find(session->globals.begin(), session->globals.end()) != session->globals.end())
                        break;

                Editor::Log("global variable: " + var.second + " " + var.first + " added.");

                session->globals_applied = true;
            }
    
        ImGui::SameLine();

        if (session->globals_applied)
            ImGui::Text("variables applied.");


        ImGui::EndMenu();
    }
    

    //world physics

    if (ImGui::BeginMenu("Physics"))
    {
        ImGui::InputFloat("gravity x", &session->gravityX);
        ImGui::InputFloat("gravity y", &session->gravityY);
        ImGui::Checkbox("continuous", &session->gravity_continuous);
        ImGui::Checkbox("sleeping", &session->gravity_sleeping);

        ImGui::EndMenu();
    }

    //world bounds

    if (ImGui::BeginMenu("World Bounds"))
    {
        if (ImGui::BeginMenu("width")) {
            ImGui::InputFloat("begin width", &session->game->camera->currentBoundsWidthBegin); 
            ImGui::InputFloat("end width", &session->game->camera->currentBoundsWidthEnd);

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("height")) {
            ImGui::InputFloat("begin height", &session->game->camera->currentBoundsHeightBegin);
            ImGui::InputFloat("end height", &session->game->camera->currentBoundsHeightEnd);

            ImGui::EndMenu();
        }

        ImGui::EndMenu();
    }

    //scene data loader
        
    if (ImGui::BeginMenu("Load Data"))
    {
        //preload assets

        if (ImGui::BeginMenu("preload assets"))
        {
            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::BeginMenu("add"))
            {
                for (auto& asset : am->loadedAssets) 
                {
                    std::string key = asset.first,
                                path = asset.second;

                    key.erase(std::remove(key.begin(), key.end(), '\"'), key.end());
                    path.erase(std::remove(path.begin(), path.end(), '\"'), path.end());

                    if (ImGui::MenuItem(path.c_str()))  
                        AssetManager::Register(key);
                }

                ImGui::EndMenu();
            }

            ImGui::PopItemFlag();
            ImGui::Separator(); 
            
            int i = 0;

            if (am->assets.size())
                for (auto& asset : am->assets) 
                {
                    i++; 

                    std::string path = "build/assets/" + asset;

                    if (Editor::platform != "WebGL")
                        path = "assets/" + asset;

                    if (ImGui::BeginMenu((asset + ": " + path).c_str()))
                    {
                        ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                        if (ImGui::MenuItem("delete")) 
                        {
                            auto it = std::find(am->assets.begin(), am->assets.end(), asset);

                            if (it != am->assets.end())
                                am->assets.erase(it);
                        }
                        ImGui::PopItemFlag();

                        ImGui::EndMenu();
                    }

                    if (i < am->assets.size())
                        ImGui::Separator();
                }

            else
                ImGui::MenuItem("no assets loaded.");

            ImGui::EndMenu();
        }

        //preload shaders

        if (ImGui::BeginMenu("preload shaders"))
        {
            if (ImGui::Button("add"))
                session->shaders.push_back({ "", "none selected", "none selected", session->shaders.size() });

            ImGui::SameLine();

            if (ImGui::Button("delete")) {
                if (session->shaders.size()) 
                {
                    const std::string key = session->shaders.back().key;
                    Editor::Log("shader: " + key + " removed.");

                    session->shaders.pop_back();
                    session->shaders_applied = false;
                }
            }

            ImGui::SameLine();

            if (ImGui::Button("apply"))
            {
                for (const auto& shader : session->shaders)  
                {
                    if ((!shader.key.length() || shader.vertex == "none selected" || shader.fragment == "none selected") || 
                        std::adjacent_find(session->shaders.begin(), session->shaders.end(), [](const auto& a, const auto& b) { return a.key == b.key; }) != session->shaders.end())
                        break;

                    session->shaders_applied = true;

                    Editor::Log("shader: " + shader.key + " added.");
                }
            }

            ImGui::Separator();

            const auto iterate = [&] (const std::string& type, const std::string& p, int index) -> void 
            {
                if (System::Utils::str_endsWith(p, type)) 
                    if (ImGui::MenuItem(p.c_str())) {
                        if (type == ".vert")
                            Editor::Get()->shaders[index].vertex = p;
                        if (type == ".frag")
                            Editor::Get()->shaders[index].fragment = p;
                    }
            };

            const auto searchShaderFolders = [&am, &iterate](int index, const std::string& type) -> void 
            {
                for (const auto& shader : std::filesystem::directory_iterator(Editor::projectPath + am->shader_dir)) 
                {
                    std::string path = shader.path().string();
                    std::replace(path.begin(), path.end(), '\\', '/');

                    const std::string name = shader.path().filename().string();

                    if (shader.is_directory()) { 
                        for (const auto& folder : std::filesystem::directory_iterator(shader)) {
                            if (!folder.is_directory()) {
                                std::string p = folder.path().string();
                                std::replace(p.begin(), p.end(), '\\', '/'); 
                                iterate(type, p, index);
                            }
                        }
                    }
                    else
                        iterate(type, path, index);
                }
            };

            if (session->shaders.size())
                for (int i = 0; i < session->shaders.size(); i++)
                {
                    ImGui::PushID(i);

                    if (session->shaders[i].key == "sprite") {
                        ImGui::Text("standard sprite renderer");
                        ImGui::InputInt("depth", &session->shaders[i].depth);
                    }
                    else 
                    {
                        ImGui::Separator();

                        ImGui::InputText("key", &session->shaders[i].key);
                        ImGui::InputInt("depth", &session->shaders[i].depth);

                        ImGui::Text(("vertex: " + session->shaders[i].vertex).c_str());

                        ImGui::SameLine();
                        
                        ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                        if (ImGui::BeginMenu(".vert")) {
                            searchShaderFolders(i, ".vert");
                            ImGui::EndMenu();
                        }
                        ImGui::PopItemFlag();

                        ImGui::Text(("fragment: " + session->shaders[i].fragment).c_str());

                        ImGui::SameLine();

                        ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                        if (ImGui::BeginMenu(".frag")) {
                            searchShaderFolders(i, ".frag");
                            ImGui::EndMenu();
                        }
                        ImGui::PopItemFlag();

                        if (ImGui::Button("remove")) {
                            auto it = std::find_if(session->shaders.begin(), session->shaders.end(), [&session, &i](const auto& sh) { return sh.key == session->shaders[i].key; });

                            if (it != session->shaders.end()) {
                                it = session->shaders.erase(it);
                                --it;
                            }
                        }
                    }

                    ImGui::PopID();
                }
            else
                ImGui::MenuItem("no shaders loaded.");

            ImGui::EndMenu();
        }

        //preload spritesheets

        if (ImGui::BeginMenu("preload spritesheets"))
        {
            if (ImGui::Button("add"))
                session->spritesheets.push_back({ "", "" });

            ImGui::SameLine();

            if (ImGui::Button("delete"))
                if (session->spritesheets.size())
                    session->spritesheets.pop_back();

            ImGui::Separator();

            int i = 0;

            if (session->spritesheets.size())
                for (auto& spritesheet : session->spritesheets)
                {
                    ImGui::PushID(i);

                    i++;

                    ImGui::Separator();

                    std::string alias_key = spritesheet.first;

                    ImGui::InputText("texture key", &alias_key);

                    spritesheet.first = alias_key;

                    ImGui::SameLine();

                    if (ImGui::BeginCombo("path", spritesheet.second.c_str()))
                    {
                        for (const auto& asset : am->loadedAssets)
                        {
                            std::string key = asset.first,
                                        path = asset.second;

                            key.erase(std::remove(key.begin(), key.end(), '\"'), key.end());
                            path.erase(std::remove(path.begin(), path.end(), '\"'), path.end());

                            if (System::Utils::str_endsWith(path, ".json")) 
                                if (ImGui::MenuItem(key.c_str())) 
                                    spritesheet.second = path;
                        }

                        ImGui::EndCombo();
                    }

                    ImGui::SameLine();

                    if (ImGui::Button("remove"))
                    {
                        auto it = std::find_if(session->spritesheets.begin(), session->spritesheets.end(), [&spritesheet](const auto& sh) { return sh.first == spritesheet.first; });

                        if (it != session->spritesheets.end()) {
                            it = session->spritesheets.erase(it);
                            --it;
                        }
                    }

                    ImGui::Separator();

                    ImGui::PopID();
                }

            else
                ImGui::MenuItem("no spritesheets loaded.");
            
    
            ImGui::EndMenu();
            
        }

        //preload animations

        if (ImGui::BeginMenu("preload animations"))
        {
            if (ImGui::Button("add")) 
                session->animators.push_back({{}}); 

            ImGui::SameLine();

            if (ImGui::Button("delete")) {
                if (session->animators.size())
                {
                    const std::string key = session->animators.back().textureKey;
                    Editor::Log("animation: " + key + " removed.");

                    session->animators.pop_back();
                    session->animators_applied = false;
                }
            }

            ImGui::SameLine();

            if (ImGui::Button("apply")) {
                Component::ApplyAnimations();
                EventListener::UpdateSession();
            }

            ImGui::Separator();

            for (int i = 0; i < session->animators.size(); i++)
            {
                ImGui::PushID(i);

                ImGui::InputText("texture key", &session->animators[i].textureKey);

                if (ImGui::BeginMenu("animations")) 
                {
                    if (ImGui::Button("add key")) 
                        session->animators[i].animations.push_back({ "", 0, 0 });

                    ImGui::SameLine();

                    if (ImGui::Button("delete key"))
                        if (session->animators[i].animations.size())
                            session->animators[i].animations.pop_back();

                    int j = 0;

                    if (session->animators[i].animations.size())
                        for (auto& animation : session->animators[i].animations) 
                        {
                            ImGui::PushID(j);

                            ImGui::InputText("key", &animation.key);
                            ImGui::InputInt("start", &animation.start);
                            ImGui::InputInt("end", &animation.end);

                            ImGui::PopID();

                            if (session->animators[i].animations.size() > 1)
                                ImGui::Separator();

                            j++;
                        }
                    else
                        ImGui::Text("none applied.");

                    ImGui::EndMenu();
                }

                if (ImGui::Button("remove")) {
                    auto it = std::find_if(session->animators.begin(), session->animators.end(), [&session, &i](const auto& anim) { return anim.textureKey == session->animators[i].textureKey; });
                    if (it != session->animators.end()) {
                        it = session->animators.erase(it);
                        --it;
                    }
                }

                ImGui::Separator();

                ImGui::PopID();

            }

            ImGui::EndMenu();
        }

        ImGui::EndMenu();
    }

}


//----------------------------------------


void editor::GUI::ShowMenu()
{
    auto session = Editor::Get();

    ImGui::MenuItem(("Platform: " + Editor::platform).c_str(), NULL, false, false);
    ImGui::MenuItem(("Build: " + Editor::buildType).c_str(), NULL, false, false);
    ImGui::MenuItem(("Distribution: " + Editor::releaseType).c_str(), NULL, false, false);
    
    if (ImGui::Checkbox("Enable vsync", &session->vsync))
        System::Renderer::SetVsync(session->vsync);

    ImGui::Separator();

    if (ImGui::MenuItem("Build / Run"))
        session->events->buildFlag = true;
    else if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("build application from last save.");

    if (ImGui::BeginMenu("New")) 
    {
        if (ImGui::MenuItem("project"))
            if (!session->events->NewProject())
                Editor::Log("could not create project.");
            else 
                session->events->OpenScene();

        if (ImGui::MenuItem("scene"))
            if (!session->events->NewScene())
                Editor::Log("could not create scene.");

        ImGui::EndMenu();
    }

    if (ImGui::MenuItem("Open", "Ctrl+O"))
        session->events->OpenScene();

    if (ImGui::MenuItem("Save", "Ctrl+S"))
        if(!session->events->SaveScene())
            Editor::Log("could not save scene.");
 
    if (ImGui::MenuItem("Save As.."))
        if (!session->events->SaveScene(true))
            Editor::Log("could not save scene.");

    ImGui::Separator();

    if (ImGui::MenuItem("Quit", "Alt+F4"))
        show_quit = true; 

    if (ImGui::BeginMenu("Options"))
    {
        //build 

        if (ImGui::BeginMenu("Build"))
        {  
            ImGui::Text(("platform: " + Editor::platform).c_str());
            ImGui::Text(("version: " + std::to_string(session->maxVersion) + "." + std::to_string(session->midVersion) + "." + std::to_string(session->minVersion)).c_str());
            
            ImGui::InputInt("minVersion", &session->minVersion);
            ImGui::InputInt("midVersion", &session->midVersion);
            ImGui::InputInt("maxVersion", &session->maxVersion); 

            static const std::string items[] = { "-O0", "-O1", "-O2", "-O3", "-Oz", "-Og" };

            if (ImGui::BeginCombo("compile-time optimization", session->CTO.c_str()))
            {
                for (int n = 0; n < IM_ARRAYSIZE(items); n++) {
                    bool is_sel = (session->CTO == items[n]);
                    if (ImGui::Selectable((items[n]).c_str(), is_sel)) 
                        session->CTO = items[n];
                    if (is_sel)
                        ImGui::SetItemDefaultFocus();
                }

                ImGui::EndCombo();
            }

            ImGui::Checkbox("enable link-time optimization (-flto)", &session->LTO);

            ImGui::Separator();

            ImGui::Checkbox("full screen (high performance)", &session->isFullscreen);
            ImGui::InputInt("screen width", &session->screenWidth);
            ImGui::InputInt("screen height", &session->screenHeight);
            ImGui::InputInt("pixel dimensions x", &session->resolutionWidth);
            ImGui::InputInt("pixel dimensions y", &session->resolutionHeight);

            ImGui::Separator();

            if (ImGui::BeginMenu("configurations")) 
            {
                if (Editor::platform == "WebGL") 
                {
                    ImGui::Checkbox("use pthreads", &session->use_pthreads);
                    ImGui::Checkbox("shared memory", &session->shared_memory);
                    ImGui::Checkbox("allow memory growth", &session->allow_memory_growth);
                    ImGui::Checkbox("allow exception catching", &session->allow_exception_catching);
                    ImGui::Checkbox("export all", &session->export_all);
                    ImGui::Checkbox("WASM", &session->wasm);
                    ImGui::Checkbox("GL assertions", &session->gl_assertions);
                    ImGui::Checkbox("use WebGL2", &session->use_webgl2);
                    ImGui::Checkbox("full ES3", &session->full_es3);
                    ImGui::Checkbox("embed assets", &session->webgl_embed_files);

                    session->isMultiThreaded = session->use_pthreads;

                    if (session->isMultiThreaded) {
                        session->shared_memory = true;
                        session->allow_memory_growth = true;
                    }
                    else 
                        session->shared_memory = false;
                }

                else {
                    ImGui::Checkbox("embed assets", &session->embed_files);
                    ImGui::Checkbox("multi threaded", &session->isMultiThreaded);
                }
                
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("distribution")) 
            {
                if (Editor::platform == "WebGL")
                    ImGui::Text("WebGL builds are release by default.");

                else if (Editor::buildType == "static")
                    ImGui::Text("static builds are release by default.");

                else {
                    ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                    if (ImGui::MenuItem("debug"))
                        Editor::releaseType = "debug";
                    ImGui::PopItemFlag();

                    ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                    if (ImGui::MenuItem("release"))
                        Editor::releaseType = "release";
                    ImGui::PopItemFlag();
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("type")) 
            {
                if (Editor::platform == "WebGL")
                    ImGui::Text("WebGL builds are static by default.");
                else 
                {
                    ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                    if (ImGui::MenuItem("static")) {
                        Editor::buildType = "static";
                        Editor::releaseType = "release";
                    }
                    ImGui::PopItemFlag();

                    ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                    if (ImGui::MenuItem("dynamic"))
                        Editor::buildType = "dynamic";
                    ImGui::PopItemFlag();
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("icon")) 
            {
                const char* icon = AssetManager::Get()->projectIcon.length() ? 
                    ("icon path: " + AssetManager::Get()->projectIcon).c_str() : "No icon assigned.";
                
                ImGui::Text(icon);

                ImGui::Separator();

                ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
                if (ImGui::MenuItem("select icon")) 
                    session->events->OpenFile(); 
                ImGui::PopItemFlag();
                
                ImGui::EndMenu();
            }

            ImGui::Checkbox("preserve source file", &session->preserveSrc);

            ImGui::EndMenu();
        }

        //platform

        if (ImGui::BeginMenu("Switch Platform"))
        {
            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::MenuItem("Windows"))
                Editor::platform = "Windows";
            ImGui::PopItemFlag();

            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::MenuItem("WebGL")) 
            {
                Editor::platform = "WebGL";
                Editor::releaseType = "release";
                Editor::buildType = "static";
            }
            ImGui::PopItemFlag();

            ImGui::EndMenu();
        }

        //editor theme

        if (ImGui::BeginMenu("Change Theme"))
        {
            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::MenuItem("classic"))
                ImGui::StyleColorsClassic();
            ImGui::PopItemFlag();

            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::MenuItem("light"))
                ImGui::StyleColorsLight();
            ImGui::PopItemFlag();
 
            ImGui::PushItemFlag(ImGuiItemFlags_SelectableDontClosePopup, true);
            if (ImGui::MenuItem("dark"))
                ImGui::StyleColorsDark();
            ImGui::PopItemFlag();

            ImGui::EndMenu();
        }


        ImGui::EndMenu();
    }


}

//----------------------------------------- right panel viewport


void editor::GUI::ShowViewport()
{
    auto session = Editor::Get();

    //viewport display inverted camera coords

    ImGui::Text("viewport"); 
    ImGui::Separator();

    char bufX[32];
    ImFormatString(bufX, IM_ARRAYSIZE(bufX), "%.2f", -session->game->camera->GetPosition()->x);
    char bufY[32];
    ImFormatString(bufY, IM_ARRAYSIZE(bufY), "%.2f", -session->game->camera->GetPosition()->y);

    ImGui::InputInt("width", &session->worldWidth);
    ImGui::InputInt("height", &session->worldHeight); 
    ImGui::SliderFloat("x", (float*)&session->game->camera->GetPosition()->x, session->worldWidth, -session->worldWidth, bufX);
    ImGui::SliderFloat("y", (float*)&session->game->camera->GetPosition()->y, session->worldHeight, -session->worldHeight, bufY); 
    ImGui::SliderFloat("zoom", session->game->camera->GetZoom(), 0.01f, 1.99f);
    ImGui::SliderFloat("rotation", session->game->camera->GetRotation(), 0.0f, 360.0f);
    ImGui::SliderFloat("vignette", &session->vignetteVisibility, 0.0f, 1.0f);
    ImGui::ColorEdit4("background color", (float*)session->game->camera->GetBackgroundColor()); 
    ImGui::Checkbox("depth sort", &session->depthSort);
    session->game->GetScene()->SetDepthSort(session->depthSort);

    if (ImGui::Button("reset camera orientation")) {
        session->game->camera->SetPosition({ 0.0f, 0.0f });
        session->game->camera->SetRotation(0.0f);
        session->game->camera->SetZoom(1.0f);
    }

    else if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("reset viewport x, y, rotation, and zoom.");

    //vignette visibility

    session->game->GetScene()->vignette->SetAlpha(session->vignetteVisibility);

    //grid
    
    ImGui::Text("grid");
    ImGui::Separator();

    ImGui::SliderFloat("line pitch", (float*)&grid_quantity, 0.0f, 200.0f);

    ImGui::ColorEdit3("grid color", (float*)&grid_color);

    if (grid)
        ImGui::SliderFloat("grid alpha", (float*)&grid->alpha, 0.0f, 1.0f);
    
}