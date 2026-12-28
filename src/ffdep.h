#pragma once

#include <filesystem>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <string>
#include <cstdio>
#include <vector>

#include <windows.h>

namespace file = std::filesystem;

extern "C" {
    extern const char _binary_src_lib_ffmpeg_exe_start[];
    extern const char _binary_src_lib_ffmpeg_exe_end[];
}

#define ffmpegExeStart _binary_src_lib_ffmpeg_exe_start
#define ffmpegExeEnd _binary_src_lib_ffmpeg_exe_end

namespace ffmpeg {
    struct AudioData {
        std::vector<float> Samples; // Mono float samples [-1.0, 1.0]
        double Duration = -1.0;     // Duration in seconds, or -1 on failure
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

    inline std::wstring Utf8ToWide(const std::string& text){
        if (text.empty()){
            return {};
        }
        const int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
        if (size <= 0){
            return {};
        }
        std::wstring result(static_cast<std::size_t>(size), L'\0');
        if (MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), size) <= 0){
            return {};
        }
        result.resize(static_cast<std::size_t>(size - 1));
        return result;
    }

    inline std::wstring QuoteArgument(const std::string& argument){
        return L"\"" + Utf8ToWide(argument) + L"\"";
    }

    inline AudioData DecodeAudio(const std::string& ffmpegPath, const std::string& audioPath, int sampleRate = 44100) {
        AudioData data;
        SECURITY_ATTRIBUTES security{};
        security.nLength = sizeof(security);
        security.bInheritHandle = TRUE;

        HANDLE readPipe = nullptr;
        HANDLE writePipe = nullptr;
        if (!CreatePipe(&readPipe, &writePipe, &security, 0)){
            return data;
        }
        if (!SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0)){
            CloseHandle(readPipe);
            CloseHandle(writePipe);
            return data;
        }

        std::wstring commandLine = QuoteArgument(ffmpegPath);
        commandLine += L" -nostdin -hide_banner -loglevel error -i ";
        commandLine += QuoteArgument(audioPath);
        commandLine += L" -vn -ac 1 -ar " + std::to_wstring(sampleRate) + L" -f f32le pipe:1";

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = writePipe;
        startup.hStdInput = nullptr;
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);

        PROCESS_INFORMATION process{};
        if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE,
                            CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)){
            CloseHandle(readPipe);
            CloseHandle(writePipe);
            return data;
        }
        CloseHandle(writePipe);

        unsigned char bytes[4096];
        DWORD bytesRead = 0;
        while (ReadFile(readPipe, bytes, sizeof(bytes), &bytesRead, nullptr) && bytesRead > 0){
            const std::size_t floatCount = bytesRead / sizeof(float);
            const float* samples = reinterpret_cast<const float*>(bytes);
            data.Samples.insert(data.Samples.end(), samples, samples + floatCount);
        }
        CloseHandle(readPipe);

        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD exitCode = 1;
        GetExitCodeProcess(process.hProcess, &exitCode);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);

        if (exitCode == 0){
            data.Duration = static_cast<double>(data.Samples.size()) / sampleRate;
        }
        return data;
    }
}

#undef ffmpegExeStart
#undef ffmpegExeEnd
