#include <bitset>
#include <sstream>

#ifndef __EMSCRIPTEN__
    #include <bits/stdc++.h>
#endif
#if USE_JSON == 1
	#include "../../vendors/nlohmann/json.hpp"
	using json = nlohmann::json;
#endif

#include "../../../build/sdk/include/app.h"
#include "../../vendors/UUID.hpp"
#include "../../shared/renderer.h"
using namespace System;


//---------------------------------------------- construct tilemap on the fly from a loaded map json file

Scene::Tilemap Scene::CreateTilemapFromJSON(const std::string& key) 
{
    #if USE_JSON == 1

    json data;
    std::string path = "";

    //read / parse file data

    const auto pathPointer = Resources::Manager::GetFilePath(key); 

    if (!pathPointer) 
    {
        const auto pathData = Resources::Manager::GetResource(key);

        if (!pathData) {
            LOG("Tilemap: Cannot create map - data filepath not found.");
            return {};
        }

        std::string jsonStr(reinterpret_cast<const char*>(pathData->array_buffer), pathData->byte_length);
        data = json::parse(jsonStr);
    }
    else {
        path = *pathPointer;
        std::ifstream in(path);
        data = json::parse(in);
    }

    if (!data.contains("layers") && !data.contains("width") && !data.contains("height") && !data.contains("tilewidth") && !data.contains("tileheight")) {
        LOG("Tilemap: Cannot create map - JSON must have following values [layers, width, height, tilewidth, tileheight].");
        return {};
    }

    unsigned int index = 0,
                 map_width = 0, 
                 map_height = 0,
                 tile_width = 0,
                 tile_height = 0;

    //containers to populate and return

    std::vector<Scene::TilemapLayer> layers;
    std::vector<std::shared_ptr<Physics::Body>> bodies;

    if (data.contains("width"))
        map_width = data["width"];

    if (data.contains("height"))
        map_height = data["height"];

    if (data.contains("tilewidth"))
        tile_width = data["tilewidth"];

    if (data.contains("tileheight"))
        tile_height = data["tileheight"];

    //iterate over layers key in json

    for (const auto& layer : data["layers"]) 
    {
        if (static_cast<std::string>(layer["type"]) == "tilelayer")
        {
            //assign corresponding texture key

            std::string textureKey = "", 
                        ext = "";

            uint32_t columns = 0;

            if (data.contains("tilesets") && data["tilesets"].size()) 
            {   
                const auto applyTexture = [&] (int tileset) -> void {

                    std::string p = static_cast<std::string>(data["tilesets"][tileset]["image"]);

                    ext = Utils::GetFileExtension(p);
                    textureKey = static_cast<std::string>(data["tilesets"][tileset]["name"]) + ext;  
                    columns = data["tilesets"][tileset]["columns"];
                };

                applyTexture(index < data["tilesets"].size() ? index : 0);  
            }
            else {
                LOG("Tilemap: Cannot create map - no tilesets referenced.");
                return {};
            }

            const uint32_t ID = layer.contains("id") ? static_cast<uint32_t>(layer["id"]) : index,
                           depth = layer.contains("z") ? static_cast<uint32_t>(layer["z"]) : index;

            const float x = layer.contains("x") ? static_cast<float>(layer["x"]) : 0.0f,
                        y = layer.contains("y") ? static_cast<float>(layer["y"]) : 0.0f,
                        scrollFactorX = layer.contains("parallaxx") ? static_cast<float>(layer["parallaxx"]) : 1.0f,
                        scrollFactorY = layer.contains("parallaxy") ? static_cast<float>(layer["parallaxy"]) : 1.0f;

            //create the tile layer
            
            const std::string name = layer.contains("name") ? static_cast<std::string>(layer["name"]) : "",
                              texture_key = textureKey;
 
            //if a map exists with the same texture, load a new texture with the tilemap key prepended

            // if (std::find_if(tilemaps.begin(), tilemaps.end(), [&texture_key](const auto& map) 
            // { return texture_key == map.second; }) != tilemaps.end())
            //     texture_key = (key + "_" + textureKey); 
            // else 
            //     tilemaps.push_back({ key, texture_key });

            const auto tileLayer = CreateTileLayer(ID, texture_key.c_str(), key.c_str(), map_width, map_height, tile_width, tile_height, depth, index, x, y, scrollFactorX, scrollFactorY, name);  
            
            layers.emplace_back(tileLayer);

            index++;
        }

        //bodies

        if (layer.contains("objects")) 
            for (const auto& body : layer["objects"]) 
            {
                const float x = body.contains("x") ? static_cast<float>(body["x"]) : 0.0f,
                            y = body.contains("y") ? static_cast<float>(body["y"]) : 0.0f,
                            width = body.contains("width") ? static_cast<float>(body["width"]) : 0.0f,
                            height = body.contains("height") ? static_cast<float>(body["height"]) : 0.0f;
                
                std::shared_ptr<Physics::Body> pb;

                #if STANDALONE == 0
                    pb = Physics::CreateBody(Physics::Body::Type::STATIC, x, y, width, height); 
                    pb->UpdateFixture(pb->width / 2, pb->height / 2);
                    pb->SetTransform(pb->x + pb->width / 2, pb->y + pb->height / 2);
                #else 
                    pb = Physics::CreateBody(Physics::Body::Type::STATIC, x + (width / 2), y + (height / 2), width / 2, height / 2); 
                #endif

                bodies.emplace_back(pb);
            }
    } 
 
    return { key, path, map_width, map_height, tile_width, tile_height, layers, bodies };

    #else
        LOG("Tilemap: Cannot create tilemap from JSON - USE_JSON=0");
    #endif

    return {};
}


//----------------------------------------------


Scene::TilemapLayer Scene::CreateTileLayer(
    int ID,
    const char* texture_key,
    const char* data_key,
    uint32_t mapWidth,
    uint32_t mapHeight,
    uint32_t tileWidth,
    uint32_t tileHeight,
    uint32_t depth,
    int index,
    float posX,
    float posY,
    float scrollFactorX,
    float scrollFactorY, 
    const std::string& name,
    const std::string& shaderKey
)
{  
    Scene::TilemapLayer layer;

    layer.ID = ID;
    layer.name = name;
    layer.textureKey = texture_key;
    layer.dataKey = data_key;
    layer.dataPath = *Resources::Manager::GetFilePath(data_key);
    layer.key = UUID::generate_uuid();
    layer.depth = depth;
    layer.shader = shaderKey.size() ? shaderKey : "sprite";
    layer.scrollFactorX = scrollFactorX;
    layer.scrollFactorY = scrollFactorY;
    layer.alpha = 1.0f;
    layer.tint = { 1.0f, 1.0f, 1.0f };
    
    auto data = Resources::Manager::ParseMapData(data_key, index);

    if (!data.size()) {                                       
        LOG("Tilemap: layer data not found. Expected " + (std::string)data_key);
        return layer;
    }

    std::stringstream ss; 
    std::string line; 

    //remove commas from array before parsing

    for (int i = 0; i < data.size(); i++) 
        ss << data[i]; 

    data.clear();

    while(getline(ss, line, ','))
       data.emplace_back(line);

    //create tilesprites and add to entity queue

    const uint32_t columns = Graphics::Texture2D::Get(texture_key)->Width / tileWidth;

    for (int row = 0; row < mapHeight; ++row)
        for (int column = 0; column < mapWidth; ++column) 
        {
            if ((data.begin() + (column + row * mapWidth)) == data.end()) {
                LOG("Tilemap: Error - data overflow.");
                return layer;
            }

            //convert string to int at index

            int tileType = atoi(data[column + row * mapWidth].c_str());

            //skip if no tile

            if (tileType != -1) 
            {
                int atlasCol = tileType % columns,
                    atlasRow = tileType / columns,
                    pixelX = (atlasCol * tileWidth),
                    pixelY = (atlasRow * tileHeight); 
  
                bool flipX = false, 
                     flipY = false,
                     diag = false;

                //number larger than total tiles indicates flip or rotation
                //convert to binary to extract bit flags

                if ((tileType < -1) || (tileType > mapWidth * mapHeight)) 
                { 
                    //flags: 1=flipX, 2=flipY, 3=diagonal

                    std::bitset<32> bin(tileType);

                    std::string flags = bin.to_string().substr(0, 3),
                                bin_reset = bin.to_string();

                    bin_reset[0] = '0'; 
                    bin_reset[1] = '0';
                    bin_reset[2] = '0';
                    tileType = Utils::BinToDec(atoi(bin_reset.c_str()));       
                                
                    flipX = flags[0] == '1'; 
                    flipY = flags[1] == '1';
                    diag = flags[2] == '1';     
                    
                    atlasCol = tileType % columns,
                    atlasRow = tileType / columns,
                    pixelX = (atlasCol * tileWidth),
                    pixelY = (atlasRow * tileHeight); 
                }

                //create tilesprite entity

                const auto tile = std::make_shared<Sprite>(texture_key, (column * tileWidth) + posX, (row * tileHeight) + posY, false, true);

                tile->ReadSpritesheetData();
                tile->SetFrame(tileType);
                tile->SetName((std::string)data_key);
                tile->SetDepth(depth); 
                tile->SetScrollFactor({ scrollFactorX, scrollFactorY });
                tile->SetCull(true);
                tile->SetShader(shaderKey);

                //apply layer data to tilesprite

                tile->SetData(data_key, true);
                tile->SetData("layer id", layer.ID);
                tile->SetData("layer key", layer.key);
                tile->SetData("layer name", layer.name);

                // float texelWidth = 1.0f / mapTexture->Width,
                // texelHeight = 1.0f / mapTexture->Height;

                // float pixelLeft = static_cast<float>(pixelX),
                // pixelRight = static_cast<float>(pixelX + tileWidth),
                // pixelTop = static_cast<float>(pixelY),
                // pixelBottom = static_cast<float>(pixelY + tileHeight);

                // float left = (pixelLeft + 0.5f) * texelWidth,
                // top = (pixelTop + 0.5f) * texelHeight,
                // right = (pixelRight - 0.5f) * texelWidth,
                // bottom = (pixelBottom - 0.5f) * texelHeight;

                //set min and max uvs

                tile->texture.MinU = pixelX / tile->texture.Width;
                tile->texture.MinV = pixelY / tile->texture.Height;
                tile->texture.MaxU = (pixelX + tileWidth) / tile->texture.Width;
                tile->texture.MaxV = (pixelY + tileHeight) / tile->texture.Height;

                //transform tile

                if (flipX && flipY && diag) {
                    tile->SetRotation(90.0f); 
                    tile->SetFlipX(true);
                }
                else if (flipX && diag) 
                    tile->SetRotation(90.0f); 

                else if (flipY && diag)
                    tile->SetRotation(270.0f); 

                else if (diag) {
                   tile->SetRotation(90.0f);
                   tile->SetFlipY(true);
                }
                else {
                  tile->SetFlip(flipX, flipY); 
                }

                entities.emplace_back(tile);
            }
        }

    LOG("Tilemap: Initialized layer: " + layer.name + " (" + layer.key + ") with texture key: " + (std::string)texture_key + " and data key: " + (std::string)data_key);

    return layer;

}

//------------------------------------- get map


std::vector<std::shared_ptr<Sprite>> Scene::GetTileMapSprites(const std::string& key) 
{
    std::vector<std::shared_ptr<Sprite>> tilesprites;
    const auto tiles = entities;

    for (auto it = tiles.begin(); it != tiles.end(); ++it) 
    {
        const auto entity = *it;

        if (entity->GetType() != Entity::TILE)
            continue;

        //if entity has the dataKey boolean data, add to vector
            
        if (entity->GetData<bool>(key)) {
           const auto tile = std::static_pointer_cast<Sprite>(entity);
           tilesprites.emplace_back(tile);
        }
    }

    return tilesprites;
}


//------------------------------------- get layer by id


std::vector<std::shared_ptr<Sprite>> Scene::GetTileLayerSprites(const std::string& mapKey, int layerID) 
{
    std::vector<std::shared_ptr<Sprite>> tilesprites;
    
    for (const auto& tilesprite : GetTileMapSprites(mapKey)) 
        if (tilesprite->GetData<int>("layer id") == layerID) 
            tilesprites.emplace_back(tilesprite);
        
    return tilesprites;
}


//------------------------------------- get layer by name


std::vector<std::shared_ptr<Sprite>> Scene::GetTileLayerSprites(const std::string& mapKey, const std::string& layerName) 
{
    std::vector<std::shared_ptr<Sprite>> tilesprites;
    
    for (const auto& tilesprite : GetTileMapSprites(mapKey)) 
        if (tilesprite->GetData<std::string>("layer name") == layerName) 
            tilesprites.emplace_back(tilesprite);
        
    return tilesprites;
}



//------------------------------------- remove map


void Scene::RemoveTilemap(const std::string& key) 
{
    for (const auto& tilesprite : GetTileMapSprites(key)) 
        DestroyEntity(tilesprite);

    LOG("Tilemap: layer " + key + " removed.");
}


//------------------------------------- remove layer


void Scene::RemoveTileLayer(const std::string& mapKey, int layerID) 
{
    for (const auto& tilesprite : GetTileMapSprites(mapKey)) 
        if (tilesprite->GetData<int>("layer id") == layerID) 
            DestroyEntity(tilesprite); 

    LOG("Tilemap: layer " + std::to_string(layerID) + " removed from map: " +  mapKey + ".");
}






