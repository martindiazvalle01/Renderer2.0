#pragma once
#include <glm/fwd.hpp>
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>
#include <ResourceLayer/structTypes.hpp>

#define MaxNodes 100000000

class AssetNodeManager{
    public:
        // Contiene los datos necesarios para un nodo
        struct GpuNode {
            glm::mat4 transform = glm::mat4(1.0f);
            uint32_t  meshIndex = 0;
        };

        //Retorna todos los Nodes que se han subido
        const std::vector<GpuNode>& GetNodes() const{ return nodes;}

        void uploadNode(const NodeInstance& node);
        void unloadNode(uint32_t index);

    private:
        std::vector<GpuNode> nodes;
        std::vector<uint32_t> freeSlots;
        uint32_t nextSlot = 0;
};
