#pragma once
#include "AssetMaterialManager.hpp"
#include "AssetMeshManager.hpp"
#include "AssetTextureManager.hpp"
#include "QueueSubmitter.hpp"
#include <AssetNodeManager.hpp>
#include <QueueSubmitter.hpp>
#include <cstdint>
#include <structTypes.hpp>
#include "AssetNodeManager.hpp"

class GpuAssetManager{
    public:
        void init(VmaAllocator allocator, const vk::raii::Device& device,
                  const vk::raii::Queue& queue, uint32_t queueFamilyIndex);

    
        void UploadMesh(const Mesh& mesh){
            meshManager.uploadMesh(mesh, queueSubmitter);
        }

        void UnloadMesh(uint32_t index){
            meshManager.destroyMesh(index);
        }

        void UploadTexture(RawImageData &textureData){
            
            textureManager.StoreTexture(textureData,queueSubmitter);
            
        }

        void UnloadTexture(uint32_t index){
            textureManager.UnloadTexture(index);
        }

        void UploadMaterial(Material& material){
            materialManager.uploadMaterial(material, queueSubmitter);
        }

        void UnloadMaterial(uint32_t index){
            materialManager.unloadMaterial(index);
        }
        void UploadNode(const NodeInstance& node){
            nodeManager.uploadNode(node);
        }

        void UnloadNode(uint32_t index){
            nodeManager.unloadNode(index);
        }

        AssetMaterialManager&       GetMaterialManager()       { return materialManager; }
        const AssetMaterialManager& GetMaterialManager() const { return materialManager; }

        AssetMeshManager&           GetMeshManager()           { return meshManager; }
        const AssetMeshManager&     GetMeshManager()     const { return meshManager; }

        AssetTexutureManager&       GetTextureManager()        { return textureManager; }
        const AssetTexutureManager& GetTextureManager()  const { return textureManager; }

        AssetNodeManager&           GetNodeManager()           { return nodeManager; }
        const AssetNodeManager&     GetNodeManager()     const { return nodeManager; }

        QueueSubmitter&             GetQueueSubmitter()        { return queueSubmitter; }
        const QueueSubmitter&       GetQueueSubmitter()  const { return queueSubmitter; }

        
        

    private:
        AssetMaterialManager materialManager;
        AssetMeshManager     meshManager;
        AssetTexutureManager textureManager;
        AssetNodeManager     nodeManager;
        QueueSubmitter       queueSubmitter;


};