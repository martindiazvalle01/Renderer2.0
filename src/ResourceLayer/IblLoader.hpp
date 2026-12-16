#pragma once

#include "vulkan/vulkan.hpp"
#include <string>
#include <structTypes.hpp>
class IblLoader{
    public:


        RawImageData loadIBL(std::string hdrImage);
    private:
        // Queria usar uint, pero stb da error si uso eso
        int width = 0;
        int height = 0;
        int channels = 0; //Cantidad de canales que trae el hdr, por ejemplo: si tiene 4 es RGBA

        vk::DeviceSize size = 0; 
};