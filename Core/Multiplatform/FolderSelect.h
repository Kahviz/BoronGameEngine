#pragma once

#include <string>
#include "BoronPlatform.h"

#ifdef BGE_WIN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <ShObjIdl_core.h>
#endif

namespace Multiplatform {
inline void SelectFolderPopUp(std::string& p_picked) {
#ifdef BGE_WIN
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    IFileOpenDialog* dialog = nullptr;

    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&dialog)))) {
        DWORD options = 0;

        dialog->GetOptions(&options);
        dialog->SetOptions(options | FOS_PICKFOLDERS);

        IShellItem* startFolder = nullptr;

        if (SUCCEEDED(SHCreateItemFromParsingName(fs::absolute(savings).wstring().c_str(), nullptr, IID_PPV_ARGS(&startFolder)))) {
            dialog->SetFolder(startFolder);
            startFolder->Release();
        }

        if (SUCCEEDED(dialog->Show(nullptr))) {
            IShellItem* result = nullptr;
            if (SUCCEEDED(dialog->GetResult(&result))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(result->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    p_picked = fs::path(path).string();
                    CoTaskMemFree(path);
                }
                result->Release();
            }
        }
        dialog->Release();
    }
#elif BGE_MACOS
    FILE* pipe = popen("osascript -e 'POSIX path of (choose folder)'", "r");
    if (pipe) {
        char buffer[1024];
        if (fgets(buffer, sizeof(buffer), pipe)) picked = buffer;
        pclose(pipe);
    }
#else
    FILE* pipe = popen("zenity --file-selection --directory 2>/dev/null", "r");
    if (pipe) {
        char buffer[1024];
        if (fgets(buffer, sizeof(buffer), pipe)) picked = buffer;
        pclose(pipe);
    }
#endif
}
}