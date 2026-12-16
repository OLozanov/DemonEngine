#include "Resources.h"

#include "Resources/Formats/Formats.h"

#include "Utils/Lexer.h"
#include "Render/Render.h"

#include <filesystem>
#include <iostream>

std::vector<std::string> ResourceManager::m_dataPaths;
std::vector<Package> ResourceManager::m_packages;

HashMap<Image> ResourceManager::m_images;
HashMap<Material> ResourceManager::m_materials;
HashMap<Model> ResourceManager::m_models;
HashMap<Sound> ResourceManager::m_sounds;

Image* ResourceManager::m_flatNormal = nullptr;

std::vector<AnimatedMap> ResourceManager::m_animatedMaps;

Render::StreamBuffer<MaterialData> ResourceManager::m_materialHeap(512);
std::vector<uint32_t> ResourceManager::m_freeMaterials;
uint32_t ResourceManager::m_matHeapOffset = 0;

static std::map<std::string, uint32_t> m_giTypes = { { "sky", 1 },
                                                     { "lava", 2}, 
                                                     { "slime", 3}};

Material::~Material()
{
    ResourceManager::FreeMaterial(id);
}

inline std::string GetFullPath()
{
    constexpr DWORD BufferSize = 512;

    CHAR pathBuffer[BufferSize];

    DWORD size = GetModuleFileNameA(nullptr, pathBuffer, BufferSize);

    if (size == 0 || size == BufferSize)
    {
        return {};
    }

    CHAR* lastSlash = strrchr(pathBuffer, L'\\');

    if (lastSlash)
    {
        *(lastSlash + 1) = L'\0';
    }

    return std::string(pathBuffer);
}

MaterialId ResourceManager::AllocateMaterial()
{
    if (!m_freeMaterials.empty())
    {
        uint32_t matid = m_freeMaterials.back();
        m_freeMaterials.pop_back();

        return matid;
    }

    if (m_matHeapOffset == m_materialHeap.size()) m_materialHeap.expand();

    return m_matHeapOffset++;
}

void ResourceManager::FreeMaterial(MaterialId matid)
{
    m_freeMaterials.push_back(matid);
}

MaterialData* ResourceManager::MaterialData(MaterialId matid)
{
    return m_materialHeap.data() + matid;
}

void ResourceManager::AnimateMaps(float dt)
{
    for (auto& animatedMap : m_animatedMaps) animatedMap.update(dt);
}

Image* ResourceManager::GetImage(const std::string& name)
{
    Image* image = m_images[name];

    if (!image)
    {
        std::string path = GetFullPath() + "Textures/" + name;

        size_t extpos = path.find_last_of('.');
        std::string extension = extpos != path.npos ? path.substr(++extpos) : "";

        image = nullptr;

        std::unique_ptr<ResourceFile> file(OpenFile(path));

        if (file)
        {
            if (extension == "bmp") image = LoadBmp(*file);
            if (extension == "tga") image = LoadTga(*file);
            if (extension == "png") image = LoadPng(*file);
            if (extension == "dds") image = LoadDds(*file);
        }

        if (image)
        {
            Render::GpuInstance& gpuInstance = Render::GpuInstance::GetInstance();

            gpuInstance.createTexture(image);
            m_images.add(name, image);
        }
	}

    return image;
}

bool ResourceManager::LoadMaterialMap(Lexer& lexer, Material* material, uint32_t mapn)
{
    if (!lexer.match(Lexer::lex_assign)) return false;

    Lexer::Token tk = lexer.read();

    if (tk == Lexer::lex_string)
    {
        const std::string& tname = lexer.tokenValue();

        size_t pos = tname.find('$');

        if (pos != std::string::npos)
        {
            m_animatedMaps.emplace_back(material, mapn, tname);
        }
        else
        {
            Image* image = GetImage(tname);

            if (image)
            {
                material->img[mapn] = image;
                material->maps[mapn] = image->handle;
                material->flags |= 1 << mapn;
            }
        }
    }

    return true;
}

bool ResourceManager::ReadBool(Lexer& lexer, bool& param)
{
    if (!lexer.match(Lexer::lex_assign)) return false;
    Lexer::Token tk = lexer.read();

    if (tk == Lexer::lex_id && lexer.tokenValue() == "true")
        param = true;
    else
        param = false;

    return true;
}

bool ResourceManager::ReadParam(Lexer& lexer, float& param)
{
    if (!lexer.match(Lexer::lex_assign)) return false;
    Lexer::Token tk = lexer.read();

    if (tk == Lexer::lex_num) param = atof(lexer.tokenValue().c_str());

    return true;
}

bool ResourceManager::ReadString(Lexer& lexer, std::string& str)
{
    if (!lexer.match(Lexer::lex_assign)) return false;
    Lexer::Token tk = lexer.read();

    if (tk == Lexer::lex_string) str = lexer.tokenValue();

    return true;
}

bool ResourceManager::ReadColor(Lexer& lexer, vec3& color)
{
    if (!lexer.match(Lexer::lex_assign)) return false;
    if (!lexer.match(Lexer::lex_bropen)) return false;

    Lexer::Token tk = lexer.read();
    if (tk == Lexer::lex_num) color.x = atof(lexer.tokenValue().c_str());
    else return false;

    if (!lexer.match(Lexer::lex_coma)) return false;

    tk = lexer.read();
    if (tk == Lexer::lex_num) color.y = atof(lexer.tokenValue().c_str());
    else return false;

    if (!lexer.match(Lexer::lex_coma)) return false;

    tk = lexer.read();
    if (tk == Lexer::lex_num) color.z = atof(lexer.tokenValue().c_str());
    else return false;

    if (!lexer.match(Lexer::lex_brclose)) return false;

    return true;
}

uint32_t ResourceManager::FindGiType(const std::string& type)
{
    auto it = m_giTypes.find(type);
   
    return it == m_giTypes.end() ? Material::InvalidId : it->second;
}

bool ResourceManager::ReadType(Lexer& lexer, Material::MaterialType& type, uint32_t& gitype)
{
    if (!lexer.match(Lexer::lex_colon)) return false;
    
    Lexer::Token tk = lexer.read();

    if (tk == Lexer::lex_id)
    {
        const std::string& value = lexer.tokenValue();

        type = Material::material_regular;

        if (value == "transparent") type = Material::material_transparent;
        else if (value == "emissive") type = Material::material_emissive;
        else gitype = FindGiType(value);
    }

    return true;
}

Material* ResourceManager::GetMaterial(const std::string& name)
{
    Material* material = m_materials[name];

    if (!material)
    {
        material = new Material();

        material->id = AllocateMaterial();

        material->maps[Material::map_diffuse] = InvalidImage;
        material->maps[Material::map_normal] = InvalidImage;
        material->maps[Material::map_roughness] = InvalidImage;
        material->maps[Material::map_metalness] = InvalidImage;
        material->maps[Material::map_luminosity] = InvalidImage;
        material->maps[Material::map_height] = InvalidImage;
        material->maps[Material::map_ao] = InvalidImage;

        std::string filename = "Textures/";
        filename += name;
        filename += ".mtl";

        try
        {
            ResourceFile* file = OpenFile(filename);
            Lexer lexer(file);

            if (!lexer.match(Lexer::lex_id, "material")) return nullptr;
            if (!lexer.match(Lexer::lex_blopen)) return nullptr;

            while (1)
            {
                Lexer::Token tk = lexer.read();

                if (tk == Lexer::lex_id)
                {
                    // Maps
                    if (lexer.tokenValue() == "diffuse")
                    {
                        LoadMaterialMap(lexer, material, Material::map_diffuse);
                        continue;
                    }

                    if (lexer.tokenValue() == "normal")
                    {
                        LoadMaterialMap(lexer, material, Material::map_normal);
                        continue;
                    }

                    if (lexer.tokenValue() == "roughness_map")
                    {
                        LoadMaterialMap(lexer, material, Material::map_roughness);
                        continue;
                    }

                    if (lexer.tokenValue() == "metalness_map")
                    {
                        LoadMaterialMap(lexer, material, Material::map_metalness);
                        continue;
                    }

                    if (lexer.tokenValue() == "luminosity_map")
                    {
                        LoadMaterialMap(lexer, material, Material::map_luminosity);
                        continue;
                    }

                    if (lexer.tokenValue() == "height_map")
                    {
                        LoadMaterialMap(lexer, material, Material::map_height);
                        continue;
                    }

                    // Parameters
                    if (lexer.tokenValue() == "color") ReadColor(lexer, material->color);
                    if (lexer.tokenValue() == "alpha") ReadParam(lexer, material->alpha);
                    if (lexer.tokenValue() == "metalness") ReadParam(lexer, material->metalness);
                    if (lexer.tokenValue() == "roughness") ReadParam(lexer, material->roughness);
                    if (lexer.tokenValue() == "luminosity") ReadParam(lexer, material->luminosity);

                    // Type
                    if (lexer.tokenValue() == "type") ReadType(lexer, material->type, material->gitype);

                    // Shadow mask
                    if (lexer.tokenValue() == "shadow_mask")
                    {
                        bool val;
                        ReadBool(lexer, val);

                        if (val) material->flags |= Material::mat_shadow_mask;
                    }
                }

                if (tk == Lexer::lex_blclose)
                {
                    if (!lexer.match(Lexer::lex_eof)) throw(std::exception());
                    break;
                }
            }
        }
        catch (...)
        {
            std::cout << "Fail to parse material file " << filename << std::endl;
        }

        if (material->gitype) material->luminosity = std::min(material->luminosity, 4.0f);
        if (material->type == Material::material_transparent) material->alpha = std::min(material->alpha, 0.5f);

        m_materialHeap[material->id].color = material->color;
        m_materialHeap[material->id].alpha = material->alpha;
        m_materialHeap[material->id].metalness = material->metalness;
        m_materialHeap[material->id].roughness = material->roughness;
        m_materialHeap[material->id].luminosity = material->luminosity;
        m_materialHeap[material->id].flags = material->flags;

        for (size_t i = 0; i < Material::map_count; i++) m_materialHeap[material->id].maps[i] = material->maps[i];

        m_materials.add(name, material);
    }

    return material;
}

Model* ResourceManager::GetModel(const std::string& name)
{
    Model* model = m_models[name];

    if (!model)
    {
        std::string path = std::string("Models/") + name;
        
        std::unique_ptr<ResourceFile> file(OpenFile(path));

        if (file)
        {
            model = Model::LoadModel(*file);
            m_models.add(name, model);
        }
        else
            model = Model::GetDefaultModel();
    }

    return model;
}

Sound* ResourceManager::GetSound(const std::string& name)
{
    Sound* sound = m_sounds[name];

    if (!sound)
    {
        std::string path = GetFullPath() + "Sounds/" + name;

        size_t extpos = path.find_last_of('.');
        std::string extension = extpos != path.npos ? path.substr(++extpos) : "";

        if (extension == "wav")
        {
            std::unique_ptr<ResourceFile> file(OpenFile(path));

            if (file) sound = LoadWav(*file);
        }
    }

    return sound;
}

bool ResourceManager::MaterialExist(const std::string& name)
{
    return m_materials.exist(name);
}

bool ResourceManager::ModelExist(const std::string& name)
{
    return m_models.exist(name);
}

void ResourceManager::CleanupAnimatedMaps()
{
    std::vector<AnimatedMap> animatedMaps;

    for (AnimatedMap& map : m_animatedMaps)
    {
        if (map.referenceCount() != 0) animatedMaps.push_back(map);
    }

    m_animatedMaps.swap(animatedMaps);
}

void ResourceManager::Cleanup()
{
    m_models.cleanup();
    CleanupAnimatedMaps();
    m_materials.cleanup();
    m_images.cleanup();
    m_sounds.cleanup();
}

void ResourceManager::SetDataPath(const std::string& path)
{
    m_dataPaths.push_back(path);

    for (const auto& entry : std::filesystem::directory_iterator(path))
    {
        if (!entry.is_regular_file()) continue;

        auto ext = entry.path().extension();
        
        if (ext == ".pkg")
        {
            std::string fname = entry.path().string();
            m_packages.emplace_back(fname);
        }
    }
}

ResourceFile* ResourceManager::OpenFile(std::string& name)
{
    for (Package& package : m_packages)
    {
        Package::FileId fileId = package.find(name);

        if (fileId != Package::InvalidFileId)
            return package.open(fileId);
    }

    FILE* file;

    //Open file
    errno_t error = fopen_s(&file, name.c_str(), "rb");

    if (error)
    {
        std::cout << "Can't open file " << name << std::endl;
        return nullptr;
    }

    return new DiskFile(file);
}