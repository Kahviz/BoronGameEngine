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

int main() {
    BoronCore::BStr8 stringTest = "Hello you weird world";
    
    for (const auto& word : stringTest.split()) {
        std::cout << word.c_str() << '\n';
    }

    CreateInfo("BoronEngine started - Editor");
    GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::Vulkan);

    #if DIRECTX11 == 1
        GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::DirectX11);
    #endif

    #if VULKAN == 1
        GraphicsAPI::setGraphicsAPIType(GraphicsAPIType::Vulkan);
    #endif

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
