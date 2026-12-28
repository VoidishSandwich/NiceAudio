#pragma once

#include <filesystem>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <string>
#include <cstdio>
#include <vector>

namespace file = std::filesystem;

extern "C" {
    extern const char _binary_src_lib_ffmpeg_exe_start[];
    extern const char _binary_src_lib_ffmpeg_exe_end[];
}

#define OpenPipe _popen
#define ClosePipe _pclose

#define ffmpegExeStart _binary_src_lib_ffmpeg_exe_start
#define ffmpegExeEnd _binary_src_lib_ffmpeg_exe_end

namespace ffmpeg {
    struct AudioData {
        std::vector<float> Samples; // Mono float samples [-1.0, 1.0]
        double Duration = 0.0;      // Duration in seconds
    };
    
    inline std::string ExtractSource(const std::string& homeDir){
        const char* start = ffmpegExeStart;
        const auto size = static_cast<std::size_t>(ffmpegExeEnd - start);

        auto outPath = file::path(homeDir) / "bin" / "ffmpeg.exe";
        std::error_code fileError;
        if (file::exists(outPath, fileError) && !fileError){
            const auto existingSize = file::file_size(outPath, fileError);
            if (!fileError && existingSize == size){
                return outPath.string();
            }
        }
        
        std::error_code directoryError;
        file::create_directories(outPath.parent_path(), directoryError);
        if (directoryError) return "";
        
        std::ofstream out(outPath, std::ios::binary);
        if (!out) return "";

        out.write(start, static_cast<std::streamsize>(size));
        if (!out){
            out.close();
            file::remove(outPath, fileError);
            return "";
        }
        out.close();

        fileError.clear();
        if (!file::exists(outPath, fileError) || fileError){
            return "";
        }
        const auto extractedSize = file::file_size(outPath, fileError);
        return !fileError && extractedSize == size ? outPath.string() : "";
    }

    inline bool Exec(const std::string& ffmpegPath, const std::string& args){
        std::string cmd = "\"" + ffmpegPath + "\" -nostdin -hide_banner -loglevel error " + args;
        return std::system(cmd.c_str()) == 0;
    }

    inline AudioData DecodeAudio(const std::string& ffmpegPath, const std::string& audioPath, int sampleRate = 44100) {
        std::string cmd = "\"" + ffmpegPath + "\" -nostdin -hide_banner -loglevel error -i \"" + audioPath;
        cmd += "\" -vn -ac 1 -ar " + std::to_string(sampleRate);
        cmd += " -f f32le pipe:1";

        auto* pipe = OpenPipe(cmd.c_str(), "rb");
        if (!pipe) return {};

        AudioData data;
        float buffer[4096];
        std::size_t readCount = 0;

        while ((readCount = std::fread(buffer, sizeof(float), 4096, pipe)) > 0) {
            data.Samples.insert(data.Samples.end(), buffer, buffer + readCount);
        }
        ClosePipe(pipe);

        data.Duration = static_cast<double>(data.Samples.size()) / sampleRate;
        return data;
    }
}

#undef OpenPipe
#undef ClosePipe
#undef ffmpegExeStart
#undef ffmpegExeEnd
