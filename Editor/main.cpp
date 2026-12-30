#include <iostream>
#include <format>
#include <thread>

#include "SetupPaths/MakeFiles.h"
#include "Debugging/Profiler/Profiler.h"
#include "Logger/Logger.h"
#include "BoronMathLibrary.h"
#include "GLOBALS.h"

#include "GraphicsAPI.h"
#include "EditorEngine.h"

#include "BStr8.h"

#include <filesystem>
#include <fstream>

int main(int argc, char* argv[]) {
    CreateInfo("BoronEngine started - Editor");

    std::ifstream file("renderer.bge");

    if (!file.is_open()) {
        file.open(appData / "BoronEngine" / "renderer.bge");
        if (!file.is_open()) {
            CreateError("No renderer.bge");
            return -3;
        }
    }

    std::string line{};
    bool foundRenderer = false;

    while (std::getline(file, line)) {
        if (line.find("renderer:") != std::string::npos) {
            foundRenderer = true;
            if (line.find("dx11") != std::string::npos) {
                #ifdef BGE_WIN
                    GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::DirectX11);
                #else
                    #ifdef BGE_VULKAN
                        GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::Vulkan);
                    #endif
                #endif
            }
            else if (line.find("vulkan") != std::string::npos) {
                #ifdef BGE_VULKAN
                    GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::Vulkan);
                #else
                    #ifdef BGE_WIN
                        GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::DirectX11);
                    #endif
                #endif
            } else {
                std::cout << "Unknown: " << line << std::endl;
                return -2;
            }
            break;
        }
    }

    if (!foundRenderer) {
        CreateError("Missing renderer entry in renderer.bge");
        return -2;
    }

    file.close();

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            CreateError("Cannot have multiple graphicsbackends at once");
            return -1;
        }
    }

    if (GraphicsAPI::getGraphicsAPIType() != GraphicsAPIType::DirectX11) {
        if (GraphicsAPI::getGraphicsAPIType() != GraphicsAPIType::Vulkan) {
            CreateError("You have to have one graphics backend");
            return -2;
        }
    }

    MakeFiles mf;
    mf.MakeAPPDATAFolders();

    const int WaitTime = 0;

    #if INEDITOR == 0
        #ifdef NDEBUG
            std::cout << "\033[1;33m[INFO]\033[0m You are in release mode and InEditor Flag is 0." << std::endl;
            std::cout << "\033[1;33m[INFO]\033[0m If you want Editor Gui, set InEditor = 1 in GLOBALS." << std::endl;
            std::cout << "\033[1;33m[INFO]\033[0m This makes it harder to make cheats!" << std::endl;
        #endif
    #endif

    try {
        EditorEngine editorEngine{};
        editorEngine.EngineRun();
    }
    catch (const std::exception& e) {
        CreateError(e.what());
        return -3;
    }
    catch (...) {
        CreateError("Unknown exception happened view logs for more information");
        return -4;
    }

    std::string WaitTimeString = std::format("Waiting For {} second(s) before closing!", WaitTime);

    CreateSuccess(WaitTimeString);
    std::this_thread::sleep_for(std::chrono::seconds(WaitTime));

    CreateSuccess("This is the end...");

    return 0;
}
