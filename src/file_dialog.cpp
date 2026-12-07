#include "file_dialog.h"

#ifndef NOMINMAX
    #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>

namespace FileDialog
{
    std::string OpenTelemetryFile()
    {
        char filename[MAX_PATH] = "";
        OPENFILENAMEA ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = "Binary Telemetry (*.bin)\0*.bin\0All Files (*.*)\0*.*\0";
        ofn.lpstrFile = filename;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

        if (GetOpenFileNameA(&ofn))
        {
            return std::string(filename);
        }
        return "";
    }

    std::string SaveCsvFile()
    {
        char filename[MAX_PATH] = "";
        OPENFILENAMEA ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = "CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
        ofn.lpstrFile = filename;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = "csv";
        ofn.Flags = OFN_OVERWRITEPROMPT  | OFN_PATHMUSTEXIST  | OFN_NOCHANGEDIR;

        if (GetSaveFileNameA(&ofn))
        {
            return std::string(filename);
        }
        return "";
    }
}
