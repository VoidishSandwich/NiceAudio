#pragma once

#include "vendor/sago/sago.h"
#include "vendor/pfd.h"

#include <filesystem>
#include <string>

#undef CreateDirectory // mf gotta undefine this manually 

inline std::vector<std::string> CurrentFileNames;
inline std::optional<pfd::open_file> CurrentDialog;

namespace FileDialog {
    void PollFiles(){ 
        CurrentDialog.emplace("Select Audio Files", "", std::vector<std::string>{
            "Audio Files", "*.wav *.mp3 *.aac *.m4a *.oga *.ogg *.alac *.wma *.flac"
        }, pfd::opt::multiselect);
    }

    std::vector<std::string> ConsumeFiles(){
        auto result = CurrentDialog->result();
        CurrentDialog.reset();
        return result;
    }

    bool IsActive(){
        return CurrentDialog.has_value();
    }

    bool IsReady(){
        return IsActive() && CurrentDialog->ready(0);
    }
}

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

    inline bool CreateDirectory(const std::string& parent, const std::string& dirName, std::string& path){
        std::error_code err;
        file::create_directories(file::path(parent) / file::path(dirName), err);
        path = (file::path(parent) / file::path(dirName)).string();
        return !err;
    }

    inline std::string GetFileName(const std::string& filePath){
        return file::path(filePath).filename().string();
    }
    
    inline std::string GetFileExtension(const std::string& fileName){
        return file::path(fileName).extension().string();
    }

    inline std::string GetDestinationPath(const std::string& fileName, const std::string& destFolder){
        return (file::path(destFolder) / file::path(fileName).filename()).string();
    }

    inline bool IsDirectory(const std::string& path) {
        std::error_code err;
        return file::is_directory(path, err); // Returns false if missing or on error
    }

    inline bool IsRegularFile(const std::string& path) {
        std::error_code err;
        return file::is_regular_file(path, err); // Returns false if missing, a dir, or on error
    }

    // returns "" when no errors
    inline std::string DuplicateFile(const std::string& fileName, const std::string& destFolder) {
        std::error_code err;
        auto destPath = file::path(GetDestinationPath(fileName, destFolder));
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