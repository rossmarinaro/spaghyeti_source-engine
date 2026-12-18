#include <algorithm>

#include "./node.h"
#include "../editor.h"
#include "../assets/assets.h"

using namespace editor;

//--------------------------------- record current captured editor settings per node


json Node::WriteData(const std::shared_ptr<Node>& node)
{
    json data;

    //scripts

    json scripts = json::array();

    for (const auto& behavior : node->behaviors)
        scripts.push_back({
            { "key", behavior.first }, 
            { "value", behavior.second }
        });

    //shader

    json shader = {};

    if (node->shader.first.length())
        shader = {
                { "key", node->shader.first }, 
                { "vertex", node->shader.second.first },
                { "fragment", node->shader.second.second }
            };

    //-----------sprite

    if (node->type == SPRITE)
    {
        const auto sn = std::dynamic_pointer_cast<SpriteNode>(node); 

        //frames

        json frames = json::array();

        for (const auto& frame : sn->frames)
            frames.push_back({
                { "offset x", frame.x },
                { "offset y", frame.y },
                { "width", frame.width },
                { "height", frame.height },
                { "factor x", frame.factorX },
                { "factor y", frame.factorY }
            });

        //animations

        json animations = json::array();

        for (const auto& anim : sn->animations)
            if (anim.key.size()) 
                 animations.push_back({
                    { "key", anim.key },
                    { "start", anim.start },
                    { "end", anim.end },
                    { "rate", anim.rate },
                    { "repeat", anim.repeat },
                    { "yoyo", anim.yoyo }
                });  
        
        //physics bodies

        json bodies = json::array();

        for (const auto& body : sn->bodies)
            bodies.push_back({
                { "type", body.second->type },
                { "shape", body.second->shape },
                { "body_width", std::trunc(body.second->width) },
                { "body_height", std::trunc(body.second->height) },
                { "radius", std::trunc(body.second->radius) },
                { "bodyX", std::trunc(body.second->x) },
                { "bodyY", std::trunc(body.second->y) },
                { "pointer", body.second->pointer },
                { "sensor", body.second->isSensor },
                { "friction", std::trunc(body.second->friction) },
                { "restitution", std::trunc(body.second->restitution) },
                { "density", std::trunc(body.second->density) }
            });

        //settings

        data = {
            { "U1", sn->U1 },
            { "V1", sn->V1 },
            { "U2", sn->U2 },
            { "V2", sn->V2 },
            { "currentTexture", sn->key },
            { "tint", {
                    { "x", sn->tint.x },
                    { "y", sn->tint.y },
                    { "z", sn->tint.z }
                }
            },
            { "alpha", sn->alpha },
            { "stroke", sn->isStroked }, 
            { "stroke color", {
                    { "x", sn->strokeColor.x },
                    { "y", sn->strokeColor.y },
                    { "z", sn->strokeColor.z }
                }
            },   
            { "stroke width", sn->strokeWidth },
            { "positionX", std::trunc(sn->positionX) },
            { "positionY", std::trunc(sn->positionY) },
            { "actual positionX",  sn->spriteHandle ? std::trunc(sn->spriteHandle->position.x) : std::trunc(sn->positionX) },
            { "actual positionY",  sn->spriteHandle ? std::trunc(sn->spriteHandle->position.y) : std::trunc(sn->positionY) },
            { "rotation", sn->spriteHandle ? sn->spriteHandle->rotation : sn->rotation },
            { "scaleX", sn->spriteHandle ? sn->spriteHandle->scale.x : sn->scaleX },
            { "scaleY", sn->spriteHandle ? sn->spriteHandle->scale.y : sn->scaleY },
            { "flipX", sn->flippedX },
            { "flipY", sn->flippedY },
            { "depth", sn->depth },
            { "scroll factor x", sn->scrollFactorX },
            { "scroll factor y", sn->scrollFactorY },
            { "lock", sn->lock_in_place },
            { "cull", sn->cull },
            { "makeUI", sn->make_UI },
            { "frames", frames },
            { "current frame", sn->currentFrame },
            { "components", {
                    { "physics", {
                            { "exists", sn->HasComponent(Component::PHYSICS) },
                            { "bodies", bodies }
                        }
                    },
                    { "animator", {
                            { "exists", sn->HasComponent(Component::ANIMATOR) },
                            { "animations", animations },
                            { "on start", {
                                    { "key", sn->anim_to_play_on_start.key }, 
                                    { "rate", sn->anim_to_play_on_start.rate }, 
                                    { "repeat", sn->anim_to_play_on_start.repeat }, 
                                    { "yoyo", sn->anim_to_play_on_start.yoyo } 
                                } 
                            }
                        }
                    },
                    { "script", {
                            { "exists", sn->HasComponent(Component::SCRIPT) },
                            { "scripts", scripts }
                        }
                    },
                    { "shader", {
                            { "exists", sn->HasComponent(Component::SHADER) },
                            { "shaders", shader }
                        }
                    }
                }
            }
        }; 
    } 

    //------------tilemap

    if (node->type == TILEMAP)
    {
        const auto tmn = std::dynamic_pointer_cast<TilemapNode>(node);

        //layers

        json layers = json::array();

        if (tmn->map.layers.size())
            for (const auto& layer : tmn->map.layers) 
                layers.push_back({
                    { "id", layer.ID },
                    { "scroll factor x", layer.scrollFactorX },
                    { "scroll factor y", layer.scrollFactorY },
                    { "shader", layer.shader },
                    { "depth", layer.depth },
                    { "name", layer.name },
                    { "key", layer.dataKey },
                    { "path", layer.dataPath },
                    { "texture", layer.textureKey },
                    { "alpha", layer.alpha },
                    { "tint", {
                            { "x", layer.tint.x },
                            { "y", layer.tint.y },
                            { "z", layer.tint.z }
                        }
                    }
                });
   
        //physics bodies

        json bodies = json::array();

        if (tmn->map.bodies.size())
            for (const auto& body : tmn->map.bodies) 
                bodies.push_back({ { "body_width", body->width }, { "body_height", body->height }, { "bodyX", body->x }, { "bodyY", body->y } });

        data = {
            { "position x", std::trunc(tmn->positionX) },
            { "position y", std::trunc(tmn->positionY) },
            { "rotation", std::trunc(tmn->rotation) },
            { "scale x", tmn->scaleX },
            { "scale y", tmn->scaleY },
            { "layers", layers },
            { "map_width", tmn->map_width },
            { "map_height", tmn->map_height },
            { "tile_width", tmn->tile_width },
            { "tile_height", tmn->tile_height },
            { "components", {
                    { "physics", {
                            { "exists", tmn->HasComponent(Component::PHYSICS) },
                            { "bodies", bodies }
                        }
                    }
                }
            }
        };
    }

    //-------------audio

    if (node->type == AUDIO)
    {
        const auto an = std::dynamic_pointer_cast<AudioNode>(node);

        data = {
            { "source name", an->audio_source_name },
            { "volume", an->volume },
            { "loop", an->loop }
        };
    }

    //------------- empty

    if (node->type == EMPTY)
    {
        const auto en = std::dynamic_pointer_cast<EmptyNode>(node);

        data = {
            { "debug graphics", en->show_debug },
            { "fill", en->debug_fill },
            { "width", en->debugGraphic ? std::trunc(en->debugGraphic->width) : std::trunc(en->rectWidth) },
            { "height", en->debugGraphic ? std::trunc(en->debugGraphic->height) : std::trunc(en->rectHeight) },
            { "radius", en->radius },
            { "shape", en->currentShape },
            { "position x", std::trunc(en->positionX) },
            { "position y", std::trunc(en->positionY) },
            { "actual position x", en->debugGraphic ? std::trunc(en->debugGraphic->position.x) : std::trunc(en->positionX) },
            { "actual position y", en->debugGraphic ? std::trunc(en->debugGraphic->position.y) : std::trunc(en->positionY) },
            { "scale x", en->debugGraphic ? en->debugGraphic->scale.x : en->scaleX },
            { "scale y", en->debugGraphic ? en->debugGraphic->scale.y : en->scaleY },
            { "line weight", en->line_weight },
            { "depth", en->depth },
            { "tint", {
                    { "x", en->debugGraphic ? en->debugGraphic->tint.x : 0 },
                    { "y", en->debugGraphic ? en->debugGraphic->tint.y : 0 },
                    { "z", en->debugGraphic ? en->debugGraphic->tint.z : 0 }
                }
            },
            { "alpha", en->debugGraphic ? en->debugGraphic->alpha : 0 },
            { "components", {
                    { "script", {
                            { "exists", en->HasComponent(Component::SCRIPT) },
                            { "scripts", scripts }
                        }
                    },
                    { "shader", {
                            { "exists", en->HasComponent(Component::SHADER) },
                            { "shaders", shader }
                        }
                    }
                }
            }
        };
    }


    //--------------- text


    if (node->type == TEXT)
    {
        const auto tn = std::dynamic_pointer_cast<TextNode>(node);

        data = {
            { "content", tn->textBuf },
            { "tint", {
                    { "x", tn->tint.x },
                    { "y", tn->tint.y },
                    { "z", tn->tint.z }
                }
            },
            { "shadow", tn->isShadow }, 
            { "stroke", tn->isStroked }, 
            { "stroke color", {
                    { "x", tn->strokeColor.x },
                    { "y", tn->strokeColor.y },
                    { "z", tn->strokeColor.z }
                }
            },   
            { "shadow color", {
                    { "x", tn->shadowColor.x },
                    { "y", tn->shadowColor.y },
                    { "z", tn->shadowColor.z }
                }
            }, 
            { "shadow distance x", tn->shadowDistanceX },
            { "shadow distance y", tn->shadowDistanceY },
            { "stroke width", tn->strokeWidth },
            { "UIFlag", tn->UIFlag }, 
            { "alpha", tn->alpha },    
            { "position x", tn->positionX },      
            { "position y", tn->positionY }, 
            { "actual position x", tn->textHandle ? tn->textHandle->position.x : tn->positionX },      
            { "actual position y", tn->textHandle ? tn->textHandle->position.y : tn->positionY }, 
            { "scale x", tn->textHandle ? tn->textHandle->scale.x : tn->scaleX },     
            { "scale y", tn->textHandle ? tn->textHandle->scale.y : tn->scaleY },
            { "depth", tn->depth },
            { "character offset x", tn->charOffsetX },
            { "character offset y", tn->charOffsetY },
            { "current font", tn->currentFont },
            { "components", {
                    { "script", {
                            { "exists", tn->HasComponent(Component::SCRIPT) },
                            { "scripts", scripts }
                        }
                    }
                }
            }
        };
    }


    //--------------- group


    if (node->type == GROUP)
    {
        const auto gn = std::dynamic_pointer_cast<GroupNode>(node);

        json nodeData = json::array();

        for (const auto& _node : gn->_nodes) 
        {
            json _data = WriteData(_node);

            nodeData.push_back({ 
                { "data", _data },
                { "type", _node->type }
            });
        }
        
        data = { 
            { "position x", gn->positionX },      
            { "position y", gn->positionY }, 
            { "scale x", gn->scaleX },     
            { "scale y", gn->scaleY },
            { "nodes", nodeData } 
        };
    }

    //--------------- spawner


    if (node->type == SPAWNER)
    {
        const auto sn = std::dynamic_pointer_cast<SpawnerNode>(node);

        data = {
   
            { "position x", sn->positionX },      
            { "position y", sn->positionY }, 
            { "actual position x", sn->rectHandle ? std::trunc(sn->rectHandle->position.x) : std::trunc(sn->positionX) },      
            { "actual position y", sn->rectHandle ? std::trunc(sn->rectHandle->position.y) : std::trunc(sn->positionY) }, 
            { "width", std::trunc(sn->width) },      
            { "height", std::trunc(sn->height) },
            { "spawn width", std::trunc(sn->spawnWidth) },      
            { "spawn height", std::trunc(sn->spawnHeight) },
            { "depth", sn->depth }, 
            { "alpha", sn->alpha },      
            { "loop", sn->loop },
            { "type of", sn->typeOf }, 
            { "category", sn->category }, 
            { "animation key", sn->animationKey }, 
            { "texture key", sn->textureKey }, 
            { "behavior key", sn->behaviorKey },
            { "sprite sheet key", {
                    { "first", sn->spriteSheetKey.first },
                    { "second", sn->spriteSheetKey.second}
                }
            },
            { "tint", {
                    { "x", sn->tint.x },
                    { "y", sn->tint.y },
                    { "z", sn->tint.z }
                }
            },
            { "body", {
                    { "exist", sn->body.exist },
                    { "is sensor", sn->body.self.isSensor },
                    { "type", sn->body.self.type },
                    { "xOff", std::trunc(sn->body.self.x) },
                    { "yOff", std::trunc(sn->body.self.y) },
                    { "w", std::trunc(sn->body.self.width) },
                    { "h", std::trunc(sn->body.self.height) },
                    { "radius", std::trunc(sn->body.self.radius) },
                    { "density", std::trunc(sn->body.self.density) },
                    { "friction", std::trunc(sn->body.self.friction) },
                    { "restitution", std::trunc(sn->body.self.restitution) }
                } 
            }
        };
    }

    data["type"] = GetType(node->type); 
    data["name"] = node->name;

    return data;
}



//--------------------------------- read data and create node of specific type



std::shared_ptr<Node> Node::ReadData(json& data, bool makeNode, void* scene, std::vector<std::shared_ptr<Node>>& arr)
{
    try { 

        if (!data.contains("type")) {
            Editor::Log("Error reading data. 'type' key not found.");
            return nullptr;
        }
        
        Scene* _scene;
        std::vector<std::string> names; 
        
        if (!makeNode) 
           _scene = static_cast<Scene*>(scene); 

        //sprite

        if (data["type"] == "Sprite") 
        {
            std::shared_ptr<SpriteNode> sn;

            if (makeNode) 
                sn = Make<SpriteNode>(false, arr);  
            
            else 
                sn = Scene::CreateObject<SpriteNode>(_scene);  

            if (!sn)
                return nullptr;

            if (data.contains("name"))
                sn->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("positionX"))
                sn->positionX = data["positionX"];

            if (data.contains("positionY"))
                sn->positionY = data["positionY"];

            if (data.contains("actual positionX"))
                sn->actualPositionX = data["actual positionX"];

            if (data.contains("actual positionY"))
                sn->actualPositionY = data["actual positionY" ];

            if (data.contains("rotation"))
                sn->rotation = data["rotation"];

            if (data.contains("scaleX"))
                sn->scaleX = data["scaleX"];

            if (data.contains("scaleY"))
                sn->scaleY = data["scaleY"];

            if (data.contains("flipX"))
                sn->flippedX = data["flipX"];

            if (data.contains("flipY"))
                sn->flippedY = data["flipY"];

            if (data.contains("depth"))
                sn->depth = data["depth"];

            if (data.contains("scroll factor x"))
                sn->scrollFactorX = data["scroll factor x"];

            if (data.contains("scroll factor y"))
                sn->scrollFactorY = data["scroll factor y"];

            if (data.contains("lock"))
                sn->lock_in_place = data["lock"]; 

            if (data.contains("cull"))
                sn->cull = data["cull"]; 

            if (data.contains("makeUI"))
                sn->make_UI = data["makeUI"];

            if (data.contains("U1"))
                sn->U1 = data["U1"]; 

            if (data.contains("V1"))
                sn->V1 = data["V1"];
            
            if (data.contains("U2"))
                sn->U2 = data["U2"]; 

            if (data.contains("V2"))
                sn->V2 = data["V2"];

            if (data.contains("currentTexture"))
                sn->key = data["currentTexture"];

            if (data.contains("alpha"))
                sn->alpha = data["alpha"];

            if (data.contains("tint"))
                sn->tint = { data["tint"]["x"], data["tint"]["y"], data["tint"]["z"] };

            if (data.contains("stroke"))
                sn->isStroked = data["stroke"];

            if (data.contains("stroke color"))
                sn->strokeColor = { data["stroke color"]["x"], data["stroke color"]["y"], data["stroke color"]["z"] };

            if (data.contains("stroke width"))
                sn->strokeWidth = data["stroke width"];

            if (data.contains("currentTexture") && makeNode) 
            { 
                const std::string currentTexture = data["currentTexture"];

                if (currentTexture.length()) {
                    sn->ApplyTexture(data["currentTexture"]);  
                    sn->spriteHandle->SetTexture(data["currentTexture"]); 
                }
            }

            if (data.contains("frames") && data["frames"].size())
            {
                for (const auto& frame : data["frames"]) 
                {   
                    const int xOff = frame.contains("offset x") ? static_cast<int>(frame["offset x"]) : 0,
                              yOff = frame.contains("offset y") ? static_cast<int>(frame["offset y"]) : 0;

                    const float frWidth = frame.contains("width") ? static_cast<float>(frame["width"]) : 0.0f,
                                frHeight = frame.contains("height") ? static_cast<float>(frame["height"]) : 0.0f,
                                fX = frame.contains("factor x") ? static_cast<float>(frame["factor x"]) : 0.0f,
                                fY = frame.contains("factor y") ? static_cast<float>(frame["factor y"]) : 0.0f;

                    const SpriteNode::Frame fr = { xOff, yOff, frWidth, frHeight, fX, fY };
                    sn->frames.emplace_back(fr); 
                }

                if (data.contains("current frame"))
                    sn->currentFrame = data["current frame"];
    
                sn->RegisterFrames();

                if (makeNode) {
                    sn->framesApplied = true; 
                    sn->spriteHandle->ReadSpritesheetData();
                }
            }
            
            //animator

            if (data.contains("components"))
            {
                //animator 

                if (data["components"]["animator"]["exists"]) 
                {
                    sn->AddComponent(Component::ANIMATOR, false);

                    for (const auto& animation : data["components"]["animator"]["animations"]) 
                    {    
                        Sprite::Anim anim;
                        
                        anim.key = animation.contains("key") ? animation["key"] : ""; 
                        anim.start = animation.contains("start") ? static_cast<int>(animation["start"]) : 0;
                        anim.end = animation.contains("end") ? static_cast<int>(animation["end"]) : 0;
                        anim.rate = animation.contains("rate") ? static_cast<int>(animation["rate"]) : 2;
                        anim.repeat = animation.contains("repeat") ? static_cast<int>(animation["repeat"]) : 0;
                        anim.yoyo = animation.contains("yoyo") ? static_cast<int>(animation["yoyo"]) : 0;
                        
                        sn->animations.emplace_back(anim);
                        sn->ApplyAnimation(animation["key"]);
                    }
          
                    sn->anim_to_play_on_start.key = data["components"]["animator"]["on start"]["key"];
                    sn->anim_to_play_on_start.rate = data["components"]["animator"]["on start"]["rate"];
                    sn->anim_to_play_on_start.repeat = data["components"]["animator"]["on start"]["repeat"];
                    sn->anim_to_play_on_start.yoyo = data["components"]["animator"]["on start"]["yoyo"];
                }

                //physics 

                if (data["components"]["physics"]["exists"]) 
                {
                    sn->AddComponent(Component::PHYSICS, false);

                    if (data["components"]["physics"]["bodies"].size()) 
                        for (const auto& body : data["components"]["physics"]["bodies"]) 
                        {
                            bool sensor = body.contains("sensor") ? static_cast<bool>(body["sensor"]) : false;

                            int physType = body.contains("type") ? static_cast<int>(body["type"]) : Physics::Body::Type::DYNAMIC,
                                shape = body.contains("shape") ? static_cast<int>(body["shape"]) : Physics::Body::Shape::BOX,
                                pointer = body.contains("pointer") ? static_cast<int>(body["pointer"]) : 0;

                            float x = body.contains("bodyX") ? static_cast<float>(body["bodyX"]) : 0.0f,
                                  y = body.contains("bodyY") ? static_cast<float>(body["bodyY"]) : 0.0f,
                                  width = body.contains("body_width") ? static_cast<float>(body["body_width"]) : 0.0f,
                                  height = body.contains("body_height") ? static_cast<float>(body["body_height"]) : 0.0f,
                                  radius = body.contains("radius") ? static_cast<float>(body["radius"]) : 0.0f,
                                  density = body.contains("density") ? static_cast<float>(body["density"]) : 0.0f,
                                  friction = body.contains("friction") ? static_cast<float>(body["friction"]) : 0.0f,
                                  restitution = body.contains("restitution") ? static_cast<float>(body["restitution"]) : 0.0f;

                            auto pb = std::make_shared<Physics::Body>();

                            if (makeNode) {
                                pb = sn->CreateBody(physType, shape, x, y, width, height, radius, restitution, density, friction, sensor, pointer);
                                sn->UpdateBody(pb);
                            }

                            else 
                            {                                
                                pb->x = x; 
                                pb->y = y;
                                pb->type = physType;
                                pb->shape = shape;
                                pb->width = width;
                                pb->height = height;
                                pb->radius = radius;
                                pb->density = density;
                                pb->friction = friction;
                                pb->restitution = restitution;
                                pb->isSensor = sensor;
                                pb->pointer = pointer;

                                const std::string physTypeStr = sn->BodyTypeToString(pb->type);
                                const std::pair b = { physTypeStr, pb };

                                sn->bodies.emplace_back(b);
                            } 
                        }         
                }

                //behavior script

                if (data["components"]["script"]["exists"]) 
                {
                    sn->AddComponent(Component::SCRIPT, false);

                    if (data["components"]["script"]["scripts"].size())
                        for (const auto& scripts : data["components"]["script"]["scripts"])
                            for (const auto& file : std::filesystem::recursive_directory_iterator(Editor::projectPath + AssetManager::Get()->script_dir))
                                if (file.exists() && static_cast<std::string>(scripts["key"]) == Editor::Get()->events->GetScriptName(file.path().string()))
                                    sn->behaviors.insert({ static_cast<std::string>(scripts["key"]).c_str(), static_cast<std::string>(scripts["value"]).c_str() });   
                }

                //shader

                if (data["components"]["shader"].contains("exists") && data["components"]["shader"]["exists"]) 
                {
                    sn->AddComponent(Component::SHADER, false); 

                    if (data["components"]["shader"].contains("shaders") && data["components"]["shader"]["shaders"].size()) 
                    {
                        const std::string key = data["components"]["shader"]["shaders"].contains("key") ? static_cast<std::string>(data["components"]["shader"]["shaders"]["key"]) : "",
                                          vertex = data["components"]["shader"]["shaders"].contains("vertex") ? static_cast<std::string>(data["components"]["shader"]["shaders"]["vertex"]) : "",
                                          fragment = data["components"]["shader"]["shaders"].contains("fragment") ? static_cast<std::string>(data["components"]["shader"]["shaders"]["fragment"]) : "";

                        LoadShader(sn, key, vertex, fragment);
                    }
                }
            }

            return sn;
        }

        //tilemap

        if (data["type"] == "Tilemap")
        {
            std::shared_ptr<TilemapNode> tmn;

            if (makeNode)
                tmn = Make<TilemapNode>(false, arr); 
            
            else 
                tmn = Scene::CreateObject<TilemapNode>(_scene);  

            if (!tmn)
                return nullptr;

            if (data.contains("name"))
                tmn->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("positionX"))
                tmn->positionX = data["positionX"];

            if (data.contains("positionY"))
                tmn->positionY = data["positionY"];

            if (data.contains("rotation"))
                tmn->rotation = data["rotation"];

            if (data.contains("scaleX"))
                tmn->scaleX = data["scaleX"];

            if (data.contains("scaleY"))
                tmn->scaleY = data["scaleY"];    

            if (data.contains("map_width"))
                tmn->map_width = data["map_width"];

            if (data.contains("map_height"))
                tmn->map_height = data["map_height"];

            if (data.contains("tile_width"))
                tmn->tile_width = data["tile_width"];

            if (data.contains("tile_height"))
                tmn->tile_height = data["tile_height"];

            int layerIndex = 0;

            if (data.contains("layers"))
            {
                for (const auto& layer : data["layers"]) 
                {
                    int ID = layer.contains("id") ? static_cast<int>(layer["id"]) : 0,
                        depth = layer.contains("depth") ? static_cast<int>(layer["depth"]) : 0;

                    float scrollFactorX = layer.contains("scroll factor x") ? static_cast<float>(layer["scroll factor x"]) : 1.0f,
                          scrollFactorY = layer.contains("scroll factor y") ? static_cast<float>(layer["scroll factor y"]) : 1.0f,
                          alpha = layer.contains("alpha") ? static_cast<float>(layer["alpha"]) : 1.0f;

                    const std::string key = layer.contains("key") ? static_cast<std::string>(layer["key"]) : "", 
                                      path = layer.contains("path") ? static_cast<std::string>(layer["path"]) : "", 
                                      layerName = layer.contains("name") ? static_cast<std::string>(layer["name"]) : "", 
                                      texture = layer.contains("texture") ? static_cast<std::string>(layer["texture"]) : "",
                                      shader = layer.contains("shader") ? static_cast<std::string>(layer["shader"]) : "";

                    Math::Vector3 tint;
                    
                    if (layer.contains("tint"))
                        tint = { layer["tint"]["x"], layer["tint"]["y"], layer["tint"]["z"] };
                    else 
                        tint = { 1.0f, 1.0f, 1.0f };
                    
                    //edit

                    if (makeNode) 
                    {
                        System::Resources::Manager::LoadTilemapFrames(texture, tmn->map_width, tmn->map_height, tmn->tile_width, tmn->tile_height);

                        auto _layer = System::Game::GetScene()->CreateTileLayer(
                            ID, 
                            texture.c_str(), 
                            key.c_str(), 
                            tmn->map_width, tmn->map_height, 
                            tmn->tile_width, tmn->tile_height, 
                            depth, 
                            layerIndex,
                            0.0f,
                            0.0f,
                            scrollFactorX,
                            scrollFactorY,
                            layerName,
                            shader
                        ); 

                        _layer.alpha = alpha;
                        _layer.tint = tint;
                        _layer.scrollFactorX = scrollFactorX;
                        _layer.scrollFactorY = scrollFactorY;

                        tmn->map.layers.emplace_back(_layer);
                    }
                    else //build 
                    {
                        tmn->map.key = key;
                        tmn->map.path = path;

                        System::Scene::TilemapLayer _layer;

                        _layer.textureKey = texture;
                        _layer.dataKey = key;
                        _layer.dataPath = "assets/" + key;
                        _layer.ID = ID;
                        _layer.key = "";
                        _layer.depth = depth;
                        _layer.shader = shader;
                        _layer.scrollFactorX = scrollFactorX;
                        _layer.scrollFactorY = scrollFactorY;
                        _layer.alpha = alpha;
                        _layer.tint = tint;

                        tmn->map.layers.emplace_back(_layer);
                    }
                  
                    layerIndex++;
                }

                tmn->map.key = tmn->map.layers.size() ? 
                    tmn->map.layers[0].dataKey : ""; //define map as first layer's dataKey (json or csv)
            }

            if (makeNode)
                tmn->SetInitialPosition();

            if (data.contains("components"))
            {
                //physics  

                if (data["components"]["physics"]["exists"]) 
                   tmn->AddComponent(Component::PHYSICS, false);

                if (data["components"]["physics"]["bodies"].size())
                {
                    unsigned int i = 0;

                    for (const auto& body : data["components"]["physics"]["bodies"]) 
                    {
                        const float x = static_cast<float>(body["bodyX"]),
                                    y = static_cast<float>(body["bodyY"]), 
                                    width = static_cast<float>(body["body_width"]),
                                    height = static_cast<float>(body["body_height"]);
                        //edit

                        if (makeNode) {
                            tmn->CreateBody(x, y, width, height); 
                            tmn->UpdateBody(i);
                        }

                        else //build
                        {
                            auto pb = std::make_shared<Physics::Body>();

                            pb->x = x;
                            pb->y = y; 
                            pb->width = width;
                            pb->height = height;
                            
                            tmn->map.bodies.emplace_back(pb);
                        }

                        i++;
                    } 
                }
            }

            return tmn;
        }

        //audio

        if (data["type"] == "Audio")
        {
            std::shared_ptr<AudioNode> an;

            if (makeNode)
                an = Make<AudioNode>(false, arr); 
                
            if (!an)
                return nullptr;

            if (data.contains("name"))
                an->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("source name"))
                an->audio_source_name = data["source name"];

            if (data.contains("volume"))
                an->volume = data["volume"];

            if (data.contains("loop"))
                an->loop = data["loop"];
        }

        //empty

        if (data["type"] == "Empty")
        {
            std::shared_ptr<EmptyNode> en;

            if (makeNode)
                en = Make<EmptyNode>(false, arr); 
            
            else 
                en = Scene::CreateObject<EmptyNode>(_scene);   

            if (!en)
                return nullptr;

            if (data.contains("name"))
                en->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("debug graphics"))
                en->show_debug = data["debug graphics"]; 

            if (data.contains("fill"))
                en->debug_fill = data["fill"];

            if (data.contains("width"))
                en->rectWidth = data["width"];  

            if (data.contains("height"))
                en->rectHeight = data["height"]; 

            if (data.contains("line weight"))
                en->line_weight = data["line weight"];

            if (data.contains("radius"))
                en->radius = data["radius"]; 

            if (data.contains("position x"))
                en->positionX = data["position x"]; 

            if (data.contains("position y"))
                en->positionY = data["position y"];

            if (data.contains("actual position x"))
                en->actualPositionX = data["actual position x"];

            if (data.contains("actual position y"))
                en->actualPositionY = data["actual position y" ];

            if (data.contains("depth"))
                en->depth = data["depth"];

            if (data.contains("shape") && static_cast<std::string>(data["shape"]).length()) {

                en->CreateShape(data["shape"]);

                if (en->debugGraphic) {
                    en->debugGraphic->tint.x = data["tint"]["x"];
                    en->debugGraphic->tint.y = data["tint"]["y"];
                    en->debugGraphic->tint.z = data["tint"]["z"];
                    en->debugGraphic->alpha = data["alpha"];
                }
            }

            if (data.contains("components"))
            {
                //script

                if (data["components"]["script"]["exists"]) 
                {
                    en->AddComponent(Component::SCRIPT, false);

                    if (data["components"]["script"]["scripts"].size())
                        for (const auto& scripts : data["components"]["script"]["scripts"])
                            for (const auto& file : std::filesystem::recursive_directory_iterator(Editor::projectPath + AssetManager::Get()->script_dir))
                                if (file.exists() && static_cast<std::string>(scripts["key"]) == Editor::Get()->events->GetScriptName(file.path().string()))
                                    en->behaviors.insert({ static_cast<std::string>(scripts["key"]), static_cast<std::string>(scripts["value"]) });
                }

                //shader

                if (data["components"]["shader"]["exists"]) 
                {
                    en->AddComponent(Component::SHADER, false);

                    if (data["components"]["shader"]["shaders"].size())
                        LoadShader(en, 
                            static_cast<std::string>(data["components"]["shader"]["shaders"]["key"]).c_str(),
                            static_cast<std::string>(data["components"]["shader"]["shaders"]["vertex"]).c_str(),
                            static_cast<std::string>(data["components"]["shader"]["shaders"]["fragment"]).c_str()
                        );
                }
            }

            return en;
        }

        //text

        if (data["type"] == "Text")
        {
            std::shared_ptr<TextNode> tn;

            if (makeNode)
                tn = Make<TextNode>(false, arr); 
            
            else 
                tn = Scene::CreateObject<TextNode>(_scene);

            if (!tn)
                return nullptr;

            if (data.contains("name"))
                tn->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("content"))
                tn->textBuf = data["content"];

            if (data.contains("tint"))
                tn->tint = { data["tint"]["x"], data["tint"]["y"], data["tint"]["z"] };     

            if (data.contains("alpha"))
                tn->alpha = data["alpha"];  

            if (data.contains("shadow"))
                tn->isShadow = data["shadow"];
                
            if (data.contains("stroke"))
                tn->isStroked = data["stroke"];

            if (data.contains("character offset x"))
                tn->charOffsetX = data["character offset x"];

            if (data.contains("character offset y"))
                tn->charOffsetY = data["character offset y"];

            if (data.contains("stroke color"))
                tn->strokeColor = { data["stroke color"]["x"], data["stroke color"]["y"], data["stroke color"]["z"] };

            if (data.contains("shadow color"))
                tn->shadowColor = { data["shadow color"]["x"], data["shadow color"]["y"], data["shadow color"]["z"] };

            if (data.contains("stroke width"))
                tn->strokeWidth = data["stroke width"]; 

            if (data.contains("shadow distance x"))
                tn->shadowDistanceX = data["shadow distance x"]; 

            if (data.contains("shadow distance y"))
                tn->shadowDistanceY = data["shadow distance y"]; 

            if (data.contains("position x"))
                tn->positionX = data["position x"];   

            if (data.contains("position y"))
                tn->positionY = data["position y"];   

            if (data.contains("actual position x"))
                tn->actualPositionX = data["actual position x"];

            if (data.contains("actual position y"))
                tn->actualPositionY = data["actual position y" ];

            if (data.contains("scale x"))
                tn->scaleX = data["scale x"];      

            if (data.contains("scale y"))
                tn->scaleY = data["scale y"];

            if (data.contains("depth"))
                tn->depth = data["depth"];    

            if (data.contains("UIFlag"))
                tn->UIFlag = data["UIFlag"]; 

            if (data.contains("current font")) {
                tn->currentFont = data["current font"];
                if (makeNode)
                    tn->ChangeFont(tn->currentFont);
            }

            //script

            if (data.contains("components") && data["components"]["script"]["exists"]) 
            {
                tn->AddComponent(Component::SCRIPT, false);

                if (data["components"]["script"]["scripts"].size())
                    for (const auto& scripts : data["components"]["script"]["scripts"])
                        for (const auto& file : std::filesystem::recursive_directory_iterator(Editor::projectPath + AssetManager::Get()->script_dir))
                            if (file.exists() && static_cast<std::string>(scripts["key"]) == Editor::Get()->events->GetScriptName(file.path().string()))
                                tn->behaviors.insert({ static_cast<std::string>(scripts["key"]).c_str(), static_cast<std::string>(scripts["value"]).c_str() });
            }

            return tn;
        }

        //group

        if (data["type"] == "Group")
        {
            std::shared_ptr<GroupNode> gn;

            if (makeNode)
                gn = Make<GroupNode>(false, arr); 
            
            else 
                gn = Scene::CreateObject<GroupNode>(_scene);

            if (!gn)
                return nullptr;
            
            if (data.contains("name"))
                gn->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("position x"))
                gn->positionX = data["position x"];
            if (data.contains("position y"))
                gn->positionY = data["position y"];
            if (data.contains("scale x"))
                gn->scaleX = data["scale x"];
            if (data.contains("scale y"))
                gn->scaleY = data["scale y"];

            if (data.contains("nodes") && data["nodes"].size()) 
                for (auto& node : data["nodes"]) 
                    ReadData(node["data"], makeNode, makeNode ? nullptr : _scene, gn->_nodes);
            
            return gn;
        }

        //spawner

        if (data["type"] == "Spawner")
        {
            std::shared_ptr<SpawnerNode> sn;

            if (makeNode) {
                sn = Make<SpawnerNode>(false, arr); 
                sn->CreateMarker();
            }
            
            else 
                sn = Scene::CreateObject<SpawnerNode>(_scene);

            if (!sn)
                return nullptr;

            if (data.contains("name"))
                sn->name = CheckName(data["name"], makeNode ? s_names : names);

            if (data.contains("type of"))
                sn->typeOf = data["type of"]; 

            if (data.contains("category"))
                sn->category = data["category"];

            if (data.contains("loop"))
                sn->loop = data["loop"];

            if (data.contains("depth"))
                sn->depth = data["depth"];

            if (data.contains("alpha"))
                sn->alpha = data["alpha"];

            if (data.contains("tint"))
                sn->tint = { data["tint"]["x"], data["tint"]["y"], data["tint"]["z"] };

            if (data.contains("behavior key"))
                sn->behaviorKey = data["behavior key"]; 

            if (data.contains("animation key"))
                sn->animationKey = data["animation key"]; 

            if (data.contains("texture key")) {
                sn->textureKey = data["texture key"];
                if (sn->textureKey.length() && makeNode) 
                    sn->ApplyTexture(sn->textureKey);
            }

            if (data.contains("sprite sheet key"))
                sn->spriteSheetKey = { data["sprite sheet key"]["first"], data["sprite sheet key"]["second"] };
        
            if (data.contains("position x"))
                sn->positionX = data["position x"];   

            if (data.contains("position y"))
                sn->positionY = data["position y"];  

            if (data.contains("actual position x"))
                sn->actualPositionX = data["actual position x"];   

            if (data.contains("actual position y"))
                sn->actualPositionY = data["actual position y"];  

            if (data.contains("width"))
                sn->width = data["width"];   

            if (data.contains("height"))
                sn->height = data["height"];  

            if (data.contains("spawn width"))
                sn->spawnWidth = data["spawn width"];   

            if (data.contains("spawn height"))
                sn->spawnHeight = data["spawn height"];  

            if (data.contains("body")) {
                sn->body.self.type = data["body"].contains("type") ? static_cast<int>(data["body"]["type"]) : Physics::Body::Type::DYNAMIC;
                sn->body.exist = data["body"].contains("exist") ? static_cast<bool>(data["body"]["exist"]) : false; 
                sn->body.self.isSensor = data["body"].contains("is sensor") ? static_cast<bool>(data["body"]["is sensor"]) : false; 
                sn->body.self.width = data["body"].contains("w") ? static_cast<float>(data["body"]["w"]) : 0.0f; 
                sn->body.self.height = data["body"].contains("h") ? static_cast<float>(data["body"]["h"]) : 0.0f;
                sn->body.self.radius = data["body"].contains("radius") ? static_cast<float>(data["body"]["radius"]) : 0.0f;
                sn->body.self.x = data["body"].contains("xOff") ? static_cast<float>(data["body"]["xOff"]) : 0.0f;
                sn->body.self.y = data["body"].contains("yOff") ? static_cast<float>(data["body"]["yOff"]) : 0.0f;
                sn->body.self.density = data["body"].contains("density") ? static_cast<float>(data["body"]["density"]) : 0.0f;
                sn->body.self.friction = data["body"].contains("friction") ? static_cast<float>(data["body"]["friction"]) : 0.0f;
                sn->body.self.restitution = data["body"].contains("restitution") ? static_cast<float>(data["body"]["restitution"]) : 0.0f;
            }

            return sn;
        }
    } 

    catch (std::runtime_error& err) {
        Editor::Log("error reading data: " + (std::string)err.what());
    }
}