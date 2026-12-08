#include "AssetNodeManager.hpp"

#include <cstdint>
#include <stdexcept>

#include <structTypes.hpp>


void AssetNodeManager::uploadNode(const NodeInstance& node){
    GpuNode newNode;
    newNode.transform = node.transform;
    newNode.meshIndex = node.meshIndex;

    // Elegir el slot
    uint32_t index;

    if(!freeSlots.empty()){
        index = freeSlots.back();
        freeSlots.pop_back();
    }else{
        if(nextSlot >= MaxNodes){
            throw std::runtime_error("Nodes: Se alcanzo el limite de nodos");
        }
        index = nextSlot++;
    }

    if (index >= nodes.size()) nodes.resize(index + 1);
    nodes[index] = newNode;
}


void AssetNodeManager::unloadNode(uint32_t index) {
    nodes[index].transform = glm::mat4(1.0f);
    nodes[index].meshIndex = 0;

    freeSlots.push_back(index);
}
