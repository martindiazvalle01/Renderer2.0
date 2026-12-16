#include "AssetManager.hpp"
#include "spdlog/spdlog.h"
#include "vulkan/vulkan.hpp"
#include <structTypes.hpp>
#include <utility>
#include <vector>

Handle<Model> AssetManager::loadModel(IntermediateStruct&& data){
    Model model;

    //Creacion de Texturas
    std::vector<Handle<RawImageData>> textures;
    textures.reserve(data.textures.size());

    for (auto& texture : data.textures){
        spdlog::info("GetOrCreate: path='{}' ktx={}", texture.filePath, (void*)texture.ktxTex);
        textures.push_back(GetOrCreateTexture(std::move(texture)));
        
    }

    //Creacion de Materiales

    std::vector<Handle<Material>> materials;

    for(auto& material : data.materials){
        materials.push_back(loadMaterial(material));
    }

    model.materials.swap(materials);
    model.textures.swap(textures);
    
    //Creacion de Meshes

    std::vector<Handle<Mesh>> meshes;
    meshes.reserve(data.meshes.size());

    for(auto& mesh : data.meshes){
        meshes.push_back(loadMesh(mesh));
    }


    model.meshes.swap(meshes);

    std::vector<Handle<NodeInstance>> nodeInstances;
    nodeInstances.reserve(data.instances.size());
    for (auto&  instances : data.instances) {
        nodeInstances.push_back(nodeInstancePool.Create(std::move(instances)));
    }

    // Si el importador no entregó instancias (OBJ, glTF sin escena, etc.),
    // se dibuja cada mesh una vez, en su origen
    if (model.instances.empty()) {
            for (uint32_t i = 0; i < model.meshes.size(); ++i) {
            model.instances.push_back(nodeInstancePool.Create({ i, glm::mat4(1.0f) }));
        }
    }

    model.instances.swap(nodeInstances);


    Handle<Model> out = modelPool.Create(std::move(model));
    return out;
}

Handle<RawImageData> AssetManager::GetOrCreateTexture(Texture&& data){
    // Sin ruta no hay forma de reconocerla: siempre se crea una nueva, sin tocar la caché
    if (data.filePath.empty()) {
        //Hacer un throw
    }
    

    // Con ruta: si ya existe, reutilizamos
    auto it = textureCache.find(data.filePath);
    if (it != textureCache.end()) {
        return it->second;
    }

    // Si no existe, la creamos y la registramos
    
    std::string key = data.filePath;   // copiar la clave ANTES del move
    Handle<RawImageData> out = rawImagePool.Create(transformToRawData(data));
    textureCache[key] = out;
    return out;
}

Handle<Material> AssetManager::loadMaterial(const MaterialData& materialData){
    Material material;


    material.texture           = materialData.textureIdx;
    material.normal            = materialData.normalIdx;
    material.metallicRoughness = materialData.metallicRoughnessIdx;
    material.emissive          = materialData.emissiveIdx;
    material.occlusion         = materialData.occlusionIdx;


    material.baseColorFactor = materialData.baseColorFactor;
    material.metallicFactor = materialData.metallicFactor;
    material.roughnessFactor = materialData.roughnessFactor;
    material.emissiveFactor = materialData.emissiveFactor;
    material.emissiveStrength = materialData.emissiveStrength;
    material.occlusionStrength = materialData.occlusionStrength;
    material.normalScale      = materialData.normalScale;
    material.doubleSided     = materialData.doubleSided;
    material.alphaMode  = materialData.alphaMode;
    material.alphaCutoff     = materialData.alphaCutoff;


    Handle<Material> out = materialPool.Create(std::move(material));

    return out;
}


Handle<Mesh> AssetManager::loadMesh(Mesh meshData){
    Handle<Mesh> out = meshPool.Create(std::move(meshData));
    return out;
}

RawImageData  AssetManager::transformToRawData(const Texture& data){
    RawImageData out;
    out.data = data.ktxTex->pData;
    out.format = static_cast<vk::Format>(data.ktxTex->vkFormat);
    out.height = data.ktxTex->baseHeight;
    out.mipLevels = data.ktxTex->numLevels;

    // Sacamos el offset de cada mipmap
    out.mipOffsets.resize(data.ktxTex->numLevels);
    for (uint32_t l = 0; l < data.ktxTex->numLevels; ++l) {
        ktx_size_t off = 0;
        if (ktxTexture_GetImageOffset(ktxTexture(data.ktxTex), l, 0, 0, &off) != KTX_SUCCESS)
            throw std::runtime_error("No se pudo obtener el offset del mip");
        out.mipOffsets[l] = off;
    }

    out.size = data.ktxTex->dataSize;
    out.width = data.ktxTex->baseWidth;
    out.filepath = data.filePath;
    return out;
}