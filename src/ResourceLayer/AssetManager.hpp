#pragma once
#include "AssetPool.hpp"
#include <structTypes.hpp>
#include <unordered_map>
class AssetManager{

    public:
        Handle<Model> loadModel(IntermediateStruct&& data);
        void unloadModel(Handle<Model> model){
            modelPool.Release(model);
        }

         
        AssetPool<Model>&          GetModelPool()          { return modelPool; }
        const AssetPool<Model>&    GetModelPool()    const { return modelPool; }

        AssetPool<Mesh>&           GetMeshPool()           { return meshPool; }
        const AssetPool<Mesh>&     GetMeshPool()     const { return meshPool; }

        AssetPool<Material>&       GetMaterialPool()       { return materialPool; }
        const AssetPool<Material>& GetMaterialPool() const { return materialPool; }



        AssetPool<NodeInstance>&        GetNodeInstancePool()        { return nodeInstancePool; }
        const AssetPool<NodeInstance>&  GetNodeInstancePool()  const { return nodeInstancePool; }

        AssetPool<RawImageData>&        GetRawImagePool()        { return rawImagePool; }
        const AssetPool<RawImageData>&  GetRawImagePool()  const { return rawImagePool; }

    private:
        AssetPool<Model>        modelPool;
        AssetPool<Mesh>         meshPool;
        AssetPool<Material>     materialPool;
        AssetPool<NodeInstance> nodeInstancePool;
        AssetPool<RawImageData> rawImagePool;

        std::unordered_map<std::string, Handle<RawImageData>>  textureCache;
        Handle<RawImageData> GetOrCreateTexture(Texture&& data);
        Handle<Material>   loadMaterial(const MaterialData& materialData);
        Handle<Mesh>     loadMesh(Mesh meshData);
        RawImageData      transformToRawData(const Texture& data);

};