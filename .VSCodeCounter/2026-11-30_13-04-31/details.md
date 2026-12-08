# Details

Date : 2026-11-30 13:04:31

Directory /home/martindiaz/Documentos/ProyectosVulkan/Renderer2.0/src

Total : 54 files,  3229 codes, 351 comments, 1036 blanks, all 4616 lines

[Summary](results.md) / Details / [Diff Summary](diff.md) / [Diff Details](diff-details.md)

## Files
| filename | language | code | comment | blank | total |
| :--- | :--- | ---: | ---: | ---: | ---: |
| [src/ResourceLayer/AssetManager.cpp](/src/ResourceLayer/AssetManager.cpp) | C++ | 74 | 7 | 25 | 106 |
| [src/ResourceLayer/AssetManager.hpp](/src/ResourceLayer/AssetManager.hpp) | C++ | 28 | 0 | 9 | 37 |
| [src/ResourceLayer/AssetPool.hpp](/src/ResourceLayer/AssetPool.hpp) | C++ | 56 | 10 | 16 | 82 |
| [src/ResourceLayer/GltfImporter.cpp](/src/ResourceLayer/GltfImporter.cpp) | C++ | 267 | 32 | 91 | 390 |
| [src/ResourceLayer/GltfImporter.hpp](/src/ResourceLayer/GltfImporter.hpp) | C++ | 71 | 5 | 20 | 96 |
| [src/ResourceLayer/ResourceManager.hpp](/src/ResourceLayer/ResourceManager.hpp) | C++ | 39 | 0 | 14 | 53 |
| [src/ResourceLayer/structTypes.hpp](/src/ResourceLayer/structTypes.hpp) | C++ | 119 | 12 | 33 | 164 |
| [src/Tests/Cube.hpp](/src/Tests/Cube.hpp) | C++ | 97 | 16 | 28 | 141 |
| [src/application\_layer/App.cpp](/src/application_layer/App.cpp) | C++ | 69 | 1 | 33 | 103 |
| [src/application\_layer/App.hpp](/src/application_layer/App.hpp) | C++ | 22 | 0 | 8 | 30 |
| [src/core\_layers/Single\_GPU\_Core/Allocator.cpp](/src/core_layers/Single_GPU_Core/Allocator.cpp) | C++ | 20 | 2 | 8 | 30 |
| [src/core\_layers/Single\_GPU\_Core/Allocator.hpp](/src/core_layers/Single_GPU_Core/Allocator.hpp) | C++ | 14 | 0 | 4 | 18 |
| [src/core\_layers/Single\_GPU\_Core/DebugMessenger.cpp](/src/core_layers/Single_GPU_Core/DebugMessenger.cpp) | C++ | 26 | 0 | 3 | 29 |
| [src/core\_layers/Single\_GPU\_Core/DebugMessenger.hpp](/src/core_layers/Single_GPU_Core/DebugMessenger.hpp) | C++ | 15 | 0 | 4 | 19 |
| [src/core\_layers/Single\_GPU\_Core/Instance.cpp](/src/core_layers/Single_GPU_Core/Instance.cpp) | C++ | 53 | 5 | 14 | 72 |
| [src/core\_layers/Single\_GPU\_Core/Instance.hpp](/src/core_layers/Single_GPU_Core/Instance.hpp) | C++ | 11 | 0 | 3 | 14 |
| [src/core\_layers/Single\_GPU\_Core/LogicalDevice.cpp](/src/core_layers/Single_GPU_Core/LogicalDevice.cpp) | C++ | 80 | 12 | 25 | 117 |
| [src/core\_layers/Single\_GPU\_Core/LogicalDevice.hpp](/src/core_layers/Single_GPU_Core/LogicalDevice.hpp) | C++ | 19 | 0 | 6 | 25 |
| [src/core\_layers/Single\_GPU\_Core/PhysicalDeviceSelector.cpp](/src/core_layers/Single_GPU_Core/PhysicalDeviceSelector.cpp) | C++ | 75 | 6 | 19 | 100 |
| [src/core\_layers/Single\_GPU\_Core/PhysicalDeviceSelector.hpp](/src/core_layers/Single_GPU_Core/PhysicalDeviceSelector.hpp) | C++ | 11 | 0 | 2 | 13 |
| [src/core\_layers/Single\_GPU\_Core/RenderDevice.hpp](/src/core_layers/Single_GPU_Core/RenderDevice.hpp) | C++ | 57 | 0 | 6 | 63 |
| [src/core\_layers/Single\_GPU\_Core/Surface.cpp](/src/core_layers/Single_GPU_Core/Surface.cpp) | C++ | 18 | 1 | 4 | 23 |
| [src/core\_layers/Single\_GPU\_Core/Surface.hpp](/src/core_layers/Single_GPU_Core/Surface.hpp) | C++ | 13 | 0 | 7 | 20 |
| [src/main.cpp](/src/main.cpp) | C++ | 24 | 0 | 6 | 30 |
| [src/rendering\_layers/FrameManagement/FrameManager.cpp](/src/rendering_layers/FrameManagement/FrameManager.cpp) | C++ | 127 | 27 | 40 | 194 |
| [src/rendering\_layers/FrameManagement/FrameManager.hpp](/src/rendering_layers/FrameManagement/FrameManager.hpp) | C++ | 37 | 11 | 16 | 64 |
| [src/rendering\_layers/GpuAssets/AssetMaterialManager.cpp](/src/rendering_layers/GpuAssets/AssetMaterialManager.cpp) | C++ | 71 | 4 | 21 | 96 |
| [src/rendering\_layers/GpuAssets/AssetMaterialManager.hpp](/src/rendering_layers/GpuAssets/AssetMaterialManager.hpp) | C++ | 55 | 0 | 13 | 68 |
| [src/rendering\_layers/GpuAssets/AssetMeshManager.cpp](/src/rendering_layers/GpuAssets/AssetMeshManager.cpp) | C++ | 66 | 10 | 28 | 104 |
| [src/rendering\_layers/GpuAssets/AssetMeshManager.hpp](/src/rendering_layers/GpuAssets/AssetMeshManager.hpp) | C++ | 47 | 2 | 9 | 58 |
| [src/rendering\_layers/GpuAssets/AssetTextureManager.cpp](/src/rendering_layers/GpuAssets/AssetTextureManager.cpp) | C++ | 174 | 11 | 53 | 238 |
| [src/rendering\_layers/GpuAssets/AssetTextureManager.hpp](/src/rendering_layers/GpuAssets/AssetTextureManager.hpp) | C++ | 56 | 2 | 11 | 69 |
| [src/rendering\_layers/GpuAssets/DescriptorManager.cpp](/src/rendering_layers/GpuAssets/DescriptorManager.cpp) | C++ | 54 | 6 | 21 | 81 |
| [src/rendering\_layers/GpuAssets/DescriptorManager.hpp](/src/rendering_layers/GpuAssets/DescriptorManager.hpp) | C++ | 23 | 10 | 12 | 45 |
| [src/rendering\_layers/GpuAssets/GpuAssetManager.cpp](/src/rendering_layers/GpuAssets/GpuAssetManager.cpp) | C++ | 8 | 0 | 4 | 12 |
| [src/rendering\_layers/GpuAssets/GpuAssetManager.hpp](/src/rendering_layers/GpuAssets/GpuAssetManager.hpp) | C++ | 43 | 0 | 19 | 62 |
| [src/rendering\_layers/GpuAssets/GpuBuffer.hpp](/src/rendering_layers/GpuAssets/GpuBuffer.hpp) | C++ | 37 | 3 | 15 | 55 |
| [src/rendering\_layers/GpuImage.hpp](/src/rendering_layers/GpuImage.hpp) | C++ | 60 | 10 | 14 | 84 |
| [src/rendering\_layers/PipelineBuilder.cpp](/src/rendering_layers/PipelineBuilder.cpp) | C++ | 110 | 13 | 49 | 172 |
| [src/rendering\_layers/PipelineBuilder.hpp](/src/rendering_layers/PipelineBuilder.hpp) | C++ | 44 | 10 | 15 | 69 |
| [src/rendering\_layers/QueueSubmitter.hpp](/src/rendering_layers/QueueSubmitter.hpp) | C++ | 40 | 1 | 9 | 50 |
| [src/rendering\_layers/RenderGraph.cpp](/src/rendering_layers/RenderGraph.cpp) | C++ | 234 | 69 | 73 | 376 |
| [src/rendering\_layers/RenderGraph.hpp](/src/rendering_layers/RenderGraph.hpp) | C++ | 70 | 16 | 28 | 114 |
| [src/rendering\_layers/Renderer.cpp](/src/rendering_layers/Renderer.cpp) | C++ | 162 | 10 | 76 | 248 |
| [src/rendering\_layers/Renderer.hpp](/src/rendering_layers/Renderer.hpp) | C++ | 63 | 1 | 16 | 80 |
| [src/rendering\_layers/RendererConfig.hpp](/src/rendering_layers/RendererConfig.hpp) | C++ | 7 | 4 | 1 | 12 |
| [src/rendering\_layers/SceneDataManager.cpp](/src/rendering_layers/SceneDataManager.cpp) | C++ | 19 | 1 | 8 | 28 |
| [src/rendering\_layers/SceneDataManager.hpp](/src/rendering_layers/SceneDataManager.hpp) | C++ | 41 | 1 | 11 | 53 |
| [src/rendering\_layers/ShaderLoader.cpp](/src/rendering_layers/ShaderLoader.cpp) | C++ | 27 | 1 | 7 | 35 |
| [src/rendering\_layers/ShaderLoader.hpp](/src/rendering_layers/ShaderLoader.hpp) | C++ | 7 | 0 | 2 | 9 |
| [src/rendering\_layers/swapchain/Swapchain.cpp](/src/rendering_layers/swapchain/Swapchain.cpp) | C++ | 126 | 9 | 26 | 161 |
| [src/rendering\_layers/swapchain/Swapchain.hpp](/src/rendering_layers/swapchain/Swapchain.hpp) | C++ | 45 | 3 | 18 | 66 |
| [src/scene\_management\_layer/Camera.cpp](/src/scene_management_layer/Camera.cpp) | C++ | 55 | 1 | 15 | 71 |
| [src/scene\_management\_layer/Camera.hpp](/src/scene_management_layer/Camera.hpp) | C++ | 43 | 6 | 18 | 67 |

[Summary](results.md) / Details / [Diff Summary](diff.md) / [Diff Details](diff-details.md)