#include <filesystem>
#include <optional>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif

    #include <windows.h>
    #include <commdlg.h>
#endif

namespace vision::other {
    static std::optional<std::filesystem::path> open_image_dialog() {
        #ifdef _WIN32
            char fileBuffer[MAX_PATH] = { };

            OPENFILENAMEA ofn { };
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = nullptr;
            ofn.lpstrFile = fileBuffer;
            ofn.nMaxFile = sizeof(fileBuffer);
            ofn.lpstrFilter = "Image Files\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

            if (GetOpenFileNameA(&ofn)) {
                return std::filesystem::path { fileBuffer };
            }
        #endif
        
        return std::nullopt;
    }
}