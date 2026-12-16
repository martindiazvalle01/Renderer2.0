#include <IblLoader.hpp>
#include <structTypes.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "spdlog/spdlog.h"
#include <stb_image.h>
#include "IblLoader.hpp"

// Por ahora esta fuerza a que termine como RGBA
RawImageData IblLoader::loadIBL(std::string hdrImage){
    stbi_set_flip_vertically_on_load(false);
    float* pixels = stbi_loadf(hdrImage.c_str(), &width, &height, &channels, 4);
    if(!pixels) {
        spdlog::error("Error al cargar imagen HDR");
    }
    size = vk::DeviceSize(width) * height * 4 * sizeof(float);

    RawImageData out;
    out.data = pixels;
    out.format = vk::Format::eR32G32B32A32Sfloat;
    out.height = height;
    out.size = size;
    out.width = width;

    return out;
}