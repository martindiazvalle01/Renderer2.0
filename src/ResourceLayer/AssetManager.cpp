#include "AssetManager.hpp"
#include <structTypes.hpp>
#include <utility>
#include <vector>

Handle<Model> AssetManager::loadModel(IntermediateStruct&& data){
    Model model;

    //Creacion de Texturas
    std::vector<Handle<Texture>> textures;
    textures.reserve(data.textures.size());

    for (auto& texture : data.textures){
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

Handle<Texture> AssetManager::GetOrCreateTexture(Texture&& data){
    // Sin ruta no hay forma de reconocerla: siempre se crea una nueva, sin tocar la caché
    if (data.filePath.empty()) {
        return texturePool.Create(std::move(data));
    }

    // Con ruta: si ya existe, reutilizamos
    auto it = textureCache.find(data.filePath);
    if (it != textureCache.end()) {
        return it->second;
    }

    // Si no existe, la creamos y la registramos
    std::string key = data.filePath;   // copiar la clave ANTES del move
    Handle<Texture> out = texturePool.Create(std::move(data));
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