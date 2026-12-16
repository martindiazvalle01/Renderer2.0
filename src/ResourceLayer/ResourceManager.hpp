#pragma once
#include "AssetManager.hpp"
#include <AssetPool.hpp>
#include <IblLoader.hpp>
#include <cstdio>
#include <filesystem>
#include <unordered_map>
#include <utility>
#include "structTypes.hpp"
#include "GltfImporter.hpp"

class ResourceManager{
    public:
        void loadModel(const FileContext& context){
            printf("cwd: %s\n", std::filesystem::current_path().c_str());
            printf("existe: %d\n", std::filesystem::exists(context.filePath));
            AssetFormat formato = formatFromExtension(context.filePath);
            IntermediateStruct structIntermedio;

            switch (formato) {
                case AssetFormat::GLTF:
                    structIntermedio = gltfImporter.Import(context);
                    break;
                
                default:
                    printf("Formato no compatible");
                    return;
            }
            
            models[context.filePath] = manager.loadModel(std::move(structIntermedio));
        }

        
        void unloadModel(const FileContext& context){
            Handle<Model> model = models[context.filePath];
            manager.unloadModel(model);
        }


        Model& getModel(const FileContext& context){
            Handle<Model> model = models[context.filePath];
            return *manager.GetModelPool().Get(model);
        }
        

        void loadEnvironmentMap(std::filesystem::path filePath){
            RawImageData data = iblLoader.loadIBL(filePath.string());
            enviromentMaps[filePath.string()] = manager.GetRawImagePool().Create(std::move(data));
        }

        // TODO: Dejo esto en pausa por un rato, acuerdate que estas cambiando ibl loader y texture para que 
        //       sean RawImageData y asi no tener que usar multiples clases para subir texturas a la GPU
        //       Osea el no hacer codigo de más

        RawImageData getEnviromentMap(std::filesystem::path filePath){
            return*manager.GetRawImagePool().Get(enviromentMaps[filePath.string()]);
            
        }


        AssetManager&       GetAssetManager()       { return manager; }
        const AssetManager& GetAssetManager() const { return manager; }
        

    private:
        std::unordered_map<std::string,Handle<Model>> models;
        std::unordered_map<std::string, Handle<RawImageData>> enviromentMaps;
        AssetManager manager;
        GltfImporter gltfImporter;
        IblLoader iblLoader;

};
