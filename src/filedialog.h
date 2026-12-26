#include <optional>

#include "vendor/pfd.h"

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