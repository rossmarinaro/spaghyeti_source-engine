//save and load scenes as binary files

#pragma pack(push, 1)

struct SceneHeader {
    char magic[4] = {'S', 'C', 'N', '2'};
    uint32_t version = 1,
             entityCount = 0;
};

struct SpriteRecord {
    float x;
};

#pragma pack(pop)


bool SaveSceneBinary(const std::string& filepath, const std::vector<SceneEntity>& entities)
{
    std::ofstream out(filepath, std::ios::binary);

    if (!out.is_open()) return false;

    SceneHeader header;
    header.entityCount = static_cast<uint32_t>(entities.size());
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));

    for (const auto& e : entities)
    {
        SpriteRecord rec{};
        //example rec.x = e.x;

        out.write(reinterpret_cast<const char*>(&rec), sizeof(rec));

        uint32_t pathLen = static_cast<uint32_t>(e.texturePath.size());
        out.write(reinterpret_cast<const char*>(&pathLen), sizeof(pathLen));
        if (pathLen > 0)
            out.write(e.texturePath.data(), pathLen);
    }

    return out.good();
}


bool LoadSceneBinary(const std::string& filepath, const std::vector<SceneEntity>& entities)
{
    std::ifstream in(filepath, std::ios::binary);

    if (!in.is_open()) return false;

    SceneHeader header{};
    
    if (!in.read(reinterpret_cast<char*>(&header), sizeof(header))) return false;
    if (std::memcmp(header.magic, "SCN2", 4) != 0 || header.version != 1) return false;

    entities.clear();
    entities.reserve(header.entitCount);

    for (uint32_t = 0; i != header.entityCount; ++i)
    {
        SpriteRecord rec{};

        in.read((char*)&rec, sizeof(rec));

        if (!in) 
            return false;

        uint32_t pathLen = 0;
        in.read((char*)&pathLen, sizeof(pathLen));

        if (!in) 
            return false;

        std::string texturePath(pathLen, '\0');
        if (pathLen > 0) {
            in.read(texturePath.data(), pathLen);
            if (!in) 
                return false;
        }

        SceneEntity e;
        e.texturePath = std::move(texturePath);
        //example e.x = rec.x;

        entities.emplace_back(std::move(e));

    }

    return true;
}
