#pragma once

#include "vendor/sago/sago.h"

#include <filesystem>
#include <string>

#define OverwriteExisting file::copy_options::overwrite_existing

namespace FileSys {
    namespace file = std::filesystem;

    inline bool GetAppDirectory(std::string& result){
        auto dir = file::path(sago::getDataHome()) / "NICE_AUDIO_DIRECTORY_I_GUESS";
        std::error_code err;
        file::create_directories(dir, err);
        result = err ? err.message() : dir.string();
        return !err;
    }
    
    inline std::string GetFileExtension(const std::string& fileName){
        return file::path(fileName).extension().string();
    }

    // returns "" when no errors
    inline std::string DuplicateFile(const std::string& fileName, const std::string& destFolder) {
        std::error_code err;
        auto destPath = file::path(destFolder) / file::path(fileName).filename();
        file::copy_file(fileName, destPath, OverwriteExisting, err);
       
        return (err ? err.message() : "");
    }

    inline std::vector<std::string> GetDirChildren(const std::string& folderPath){
        std::vector<std::string> fileNames;
        std::error_code err;

        for (const auto& entry: file::directory_iterator(folderPath, err)){
            if (err) continue;
            fileNames.push_back(entry.path().string());
        }

        return fileNames;
    }
}

#undef OverwriteExisting