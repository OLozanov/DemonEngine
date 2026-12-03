#pragma once

#ifdef RENDER_D3D

#include "Render/D3D/Buffer.h"
using BufferAddress = D3D12_GPU_VIRTUAL_ADDRESS;

#endif

#include "Resources/Package.h"
#include "Resources/ResourceFile.h"

#include "Resources/Image.h"
#include "Resources/Material.h"
#include "Resources/Model.h"
#include "Resources/Sound.h"

#include "Resources/HashMap.h"
#include "Resources/Resource.h"

#include "Resources/AnimatedMap.h"

using ImagePtr = ResourcePtr<Image>;
using MaterialPtr = ResourcePtr<Material>;
using ModelPtr = ResourcePtr<Model>;
using SoundPtr = ResourcePtr<Sound>;

class Lexer;

class ResourceManager
{
private:
    static std::vector<std::string> m_dataPaths;
    static std::vector<Package> m_packages;

    static HashMap<Image> m_images;
    static HashMap<Material> m_materials;
    static HashMap<Model> m_models;
    static HashMap<Sound> m_sounds;

    static std::map<std::string, uint32_t> m_gitypes;

    static Image* m_flatNormal;

    static std::vector<AnimatedMap> m_animatedMaps;

    // Material management
    static Render::StreamBuffer<MaterialData> m_materialHeap;
    static std::vector<MaterialId> m_freeMaterials;
    static uint32_t m_matHeapOffset;

    static MaterialId AllocateMaterial();
    static void FreeMaterial(MaterialId matid);

    static MaterialData* MaterialData(MaterialId matid);

    static uint32_t FindGiType(const std::string& type);

    static bool LoadMaterialMap(Lexer& lexer, Material* material, uint32_t mapn);
    static bool ReadBool(Lexer& lexer, bool& param);
    static bool ReadParam(Lexer& lexer, float& param);
    static bool ReadString(Lexer& lexer, std::string& str);
    static bool ReadColor(Lexer& lexer, vec3& color);
    static bool ReadType(Lexer& lexer, Material::MaterialType& type, uint32_t& gitype);

    static void CleanupAnimatedMaps();

    friend Material::~Material();
    friend AnimatedMap;

public:
    static void AnimateMaps(float dt);

    static Image* GetImage(const std::string& name);
    static Material* GetMaterial(const std::string& name);
    static Model* GetModel(const std::string& name);
    static Sound* GetSound(const std::string& name);

    static bool MaterialExist(const std::string& name);
    static bool ModelExist(const std::string& name);

    static UINT MaterialHeapHandle() { return m_materialHeap; }
    static BufferAddress MaterialHeap() { return m_materialHeap; }

    static void Cleanup();

    static void SetDataPath(const std::string& path);
    static ResourceFile* OpenFile(std::string& name);
};