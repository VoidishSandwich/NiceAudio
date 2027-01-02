// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).

#include <unordered_map>
#include <algorithm>
#include <iostream>
#include <numeric>
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

#include "vendor/icons.h"
#include "filesys.h"
#include "glfwdep.h"
#include "ffdep.h"
#include "audio.h"
#include "mygui.h"
#include "fmt.h"
#include <cstring>

void darkenWindowTopbar(GLFWwindow* window){
    HWND hwnd = glfwGetWin32Window(window);
    BOOL useDarkMode = TRUE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDarkMode, sizeof(useDarkMode));
}

ImU32 Float4ToU32(const ImVec4& float4){
    return ImGui::ColorConvertFloat4ToU32(float4);
}

void ensure(bool con, std::string description){
    if (!con){
        throw std::runtime_error(description);
    }
}

constexpr unsigned char kFaSolidFont[] = {
    #embed "fonts/Font Awesome 6 Free-Solid-900.otf"
};

//////////////////// UI CONFIGURATION ////////////////////
constexpr ImVec4 BG_COLOR = ImVec4(0.1, 0.1, 0.1, 1);
constexpr ImVec2 ORIGIN_MARGIN = ImVec2(12.0, 12.0);

constexpr ImVec2 WIN_MIN_SIZE = ImVec2(1200, 650);
constexpr float  DRAWER_TWEEN_DURATION = 0.12;
constexpr int    DRAWER_WIDTH = 600; 

std::unordered_map<std::string, AudioTrack> AudioTracks;

void SetupFonts() {
    ImGuiIO& io = ImGui::GetIO();
    float baseFontSize = 18.0f;

    ImFontConfig base_config;
    base_config.SizePixels = baseFontSize;
    io.Fonts->AddFontDefaultVector(&base_config);
    
    float iconFontSize = baseFontSize * 2.0f / 3.0f;
    static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };

    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.GlyphMinAdvanceX = iconFontSize;
    icons_config.FontDataOwnedByAtlas = false;

    io.Fonts->AddFontFromMemoryTTF(
        const_cast<unsigned char*>(kFaSolidFont),
        static_cast<int>(sizeof(kFaSolidFont)),
        iconFontSize,
        &icons_config,
        icons_ranges
    );
}

int FilterTimeChars(ImGuiInputTextCallbackData* data) {
    ImWchar c = data->EventChar;
    if ((c >= '0' && c <= '9')) {
        return 0;
    } else if (c == ':') {
        const char* buf = static_cast<const char*>(data->UserData);
        if (buf && std::strchr(buf, ':') == nullptr) {
            return 0;
        }
    }
    return 1;
}

int FilterFloatChars(ImGuiInputTextCallbackData* data){
    ImWchar c = data->EventChar;
    if ((c >= '0' && c <= '9')) {
        return 0;
    } else if (c == '.') {
        const char* buf = static_cast<const char*>(data->UserData);
        if (buf && std::strchr(buf, '.') == nullptr) {
            return 0;
        }
    }
    return 1;
}

ImVec2 calcButtonSize(std::string text){
    // 'true' strips "##id" suffixes
    ImVec2 textSize = ImGui::CalcTextSize(text.c_str(), nullptr, true); 
    ImVec2 padding = ImGui::GetStyle().FramePadding;

    return ImVec2(
        textSize.x + padding.x * 2.0f,
        textSize.y + padding.y * 2.0f
    );
}

int main(int, char**){
    glfw::InitErrorCallback();
    if (!glfw::Init()){
        return 1;
    }
    
    glfw::WindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfw::WindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    auto* monitor = glfw::GetPrimaryMonitor();
    float mainScale = ImGui_ImplGlfw_GetContentScaleForMonitor(monitor); 
    int width = 1280 * mainScale;
    int height = 800 * mainScale;
    
    auto* window = glfw::MakeWindow(width, height, "NiceAudio huh");
    if (window == nullptr) return 1;
    glfw::SetWindowSizeLimits(window, WIN_MIN_SIZE.x, 650, GLFW_DONT_CARE, GLFW_DONT_CARE);

    glfw::MakeContextCurrent(window);
    glfw::SwapInterval(1); // Enable vsync
    darkenWindowTopbar(window);
    
    IMGUI_CHECKVERSION();
    
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; 
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;    

    SetupFonts();

    // Setup Dear ImGui style
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.ScaleAllSizes(mainScale);
    style.FontScaleDpi = mainScale;
    
    const char* glsl_version = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);
    
    //////////////////////// MAIN LOGIC ////////////////////////
    std::string AppDirectory{};
    std::string AudioDirectory{};
    ensure(FileSys::GetAppDirectory(AppDirectory), "Cannot get or create NiceAudio directory: " + AppDirectory);
    ensure(FileSys::CreateDirectory(AppDirectory, "data", AudioDirectory), "Cannot get or create Nice Audio's audio directory: " + AppDirectory);

    std::string FFmpegPath = ffmpeg::ExtractSource(AppDirectory);

    std::string currentDirectory = AppDirectory;
    std::string currentFile = "";

    std::cout << "\n";
    std::cout << "Storage Directory: " << AppDirectory << "\n";
    std::cout << "FFmpeg Path: " << FFmpegPath << "\n";

    auto importLocally = [&](){
        auto fileNames = FileDialog::ConsumeFiles();
        for (const std::string& file: fileNames){
            auto res = FileSys::DuplicateFile(file, AudioDirectory);
            ensure(res == "", "Cannot copy file to NiceAudio directory: " + res);

            std::string copiedPath = FileSys::GetDestinationPath(file, AudioDirectory);
            try {
                AudioTracks.try_emplace(copiedPath, FFmpegPath, copiedPath);
            } catch (const std::exception& error) {
                std::cerr << "Cannot load audio file " << copiedPath << ": " << error.what() << "\n";
            }
        }
    };
    
    bool drawerIsOpen = false; // always but only false if drawerProgress = 0
    float drawerProgress = 0; // 0 = hidden, 1 = active

    auto renderFrame = [&]() {
        if (FileDialog::IsReady()){
            importLocally();
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        /*///////////// MAIN WINDOW /////////////*/ {
            auto ImGuiIO = ImGui::GetIO();
            ImVec2 windowSize = ImGuiIO.DisplaySize;
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(windowSize);

            ImGuiWindowFlags widgetFlags = ImGuiWindowFlags_NoDecoration;
            widgetFlags |= ImGuiWindowFlags_NoMove;
            widgetFlags |= ImGuiWindowFlags_NoBackground;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ORIGIN_MARGIN);
            ImGui::Begin("nobody sees this text", nullptr, widgetFlags);
            ImGui::PopStyleVar();

            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.08f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1.00f));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));   
            
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15, 15));
            float panelSizeY = windowSize.y - (ORIGIN_MARGIN.y * 2);
            if (ImGui::BeginChild("lhs", ImVec2(450, panelSizeY), ImGuiChildFlags_Borders)){
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
                
                if (ImGui::BeginChild("inner lhs", ImVec2(450, panelSizeY - 100))){
                    ImGui::PushFont(nullptr, 20.0f);
                    ImGui::Text("Library");
                    ImGui::PopFont();   
                    
                    for (const std::string& audioFile: FileSys::GetDirChildren(AudioDirectory)){
                        if (ImGui::Button(audioFile.c_str())){
                            if (FileSys::IsRegularFile(audioFile)){
                                currentFile = audioFile;
                                if (!AudioTracks.contains(currentFile)){
                                    try {
                                        AudioTracks.try_emplace(currentFile, FFmpegPath, currentFile);
                                    } catch (const std::exception& error) {
                                        std::cerr << "Cannot load audio file " << currentFile << ": " << error.what() << "\n";
                                    }
                                }
                            } else if (FileSys::IsDirectory(audioFile)){
                                currentDirectory = audioFile;
                                currentFile = "";
                            }
                        }
                    }
                }
                ImGui::EndChild();

                ImGui::PopStyleColor(2);

                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.19, 0.19, 0.19, 1));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.13, 0.13, 0.13, 1));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.25, 0.25, 0.25, 1));
                ImGui::PushFont(nullptr, 20);

                if (ImGui::Button("Import Locally", ImVec2(-1, 50))){
                    if (!FileDialog::IsActive()){
                        FileDialog::PollFiles();
                    }
                }

                ImGui::PopStyleColor(3);
                ImGui::PopFont();
            }
            ImGui::EndChild();
            ImGui::SameLine(0.0f, ORIGIN_MARGIN.x * 0.75);
            ImGui::PopStyleVar();

            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(2);

            //////////////////////// RHS ////////////////////////
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.08f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1.00f));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));   

            ImGui::BeginGroup();
            float rhsPanelSizeX = windowSize.x - 450 - ORIGIN_MARGIN.x * 3;
            ImGui::BeginChild("rhs", ImVec2(rhsPanelSizeX, panelSizeY), ImGuiChildFlags_Borders); {
                ImVec2 regionSize = ImGui::GetContentRegionAvail();
                ImVec2 rhsOrigin = ImGui::GetCursorScreenPos();
                ImVec2 rhsEnd = rhsOrigin + regionSize;

                MyGui::BeginCenterVBox("PlayScreen");

                ImGui::TextUnformatted(FileSys::GetFileName(currentFile).c_str());
                ImGui::Dummy(ImVec2(0, 10.0f));
                MyGui::Separator(std::floor(regionSize.x * 0.75));
                ImGui::Dummy(ImVec2(0, 10.0f));

                auto trackIt = AudioTracks.find(currentFile);
                if (trackIt != AudioTracks.end()){
                    auto& track = trackIt->second;
                    MyGui::BeginCenterGroup("Progress");

                    ImGui::TextUnformatted(FormatDuration(Audio::GetAbsProgress(track)).c_str());
                    ImGui::SameLine();
                    
                    static float progress = 0.0f;
                    static bool dragging = false;

                    progress = !dragging ? (Audio::GetAbsProgress(track) / track.Duration) : progress;
                    if (ImGui::SliderFloat("##", &progress, 0.0f, 1.0f) && Audio::IsPlaying(track)) {
                        Audio::Stop(track);
                    }
                    dragging = ImGui::IsItemActive();

                    if (ImGui::IsItemDeactivatedAfterEdit()) {
                        Audio::SeekTo(track, progress * track.Duration);
                        Audio::Resume(track);
                    }

                    ImGui::SameLine();
                    ImGui::TextUnformatted(FormatDuration(trackIt->second.Duration).c_str());
                    ImGui::Dummy(ImVec2(0, 10.0f));

                    MyGui::EndCenterGroup("Progress");

                    //////////////////////////////////////////////

                    MyGui::BeginCenterGroup("PlayBar");
                    ImGui::PushFont(nullptr, 30.0f);

                    if (ImGui::Button(ICON_FA_BACKWARD_STEP)){
                        Audio::SeekTo(track, std::clamp(Audio::GetAbsProgress(track) - 5.0, 0.0, track.Duration));
                        Audio::Resume(track);
                    }
                    ImGui::SameLine();

                    if (!Audio::IsPlaying(track)){
                        if (ImGui::Button(ICON_FA_CIRCLE_PLAY)) Audio::Resume(track);
                    } else {
                        if (ImGui::Button(ICON_FA_CIRCLE_STOP)) Audio::Stop(track);
                    }
                    ImGui::SameLine();

                    if (ImGui::Button(ICON_FA_FORWARD_STEP)){
                        Audio::SeekTo(track, std::clamp(Audio::GetAbsProgress(track) + 5.0, 0.0, track.Duration));
                        Audio::Resume(track);
                    }

                    ImGui::PopFont();
                    MyGui::EndCenterGroup("PlayBar");
                } 
                else if (!currentFile.empty()){
                    ImGui::TextUnformatted("Audio is not loaded");
                }

                MyGui::EndCenterVBox("PlayScreen");
                
                //////////////////////// CONFIG DRAWER ////////////////////////
                int buttonOffset = DRAWER_WIDTH * drawerProgress;
                int buttonSizeX = calcButtonSize("<").x;
                ImGui::SetCursorScreenPos(ImVec2(
                    rhsOrigin.x + regionSize.x - buttonSizeX - buttonOffset,
                    rhsOrigin.y + 40.0f
                ));
                
                ImGui::GetWindowDrawList()->AddRectFilled(rhsOrigin, rhsEnd, Float4ToU32(ImVec4(
                    0, 0, 0, drawerProgress * 0.5
                )), 6.0f);

                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1, 0.1, 0.1, 1));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2, 0.2, 0.2, 1));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.3, 0.3, 0.3, 1));
                if (ImGui::Button("<")){
                    if (!drawerIsOpen)        
                        drawerIsOpen = true;
                    else if (drawerProgress >= 1) 
                        drawerIsOpen = false;
                }
                ImGui::PopStyleColor(3);

                if (drawerIsOpen && drawerProgress < 1){
                    drawerProgress += ImGui::GetIO().DeltaTime / DRAWER_TWEEN_DURATION;
                } else if (!drawerIsOpen && drawerProgress > 0){
                    drawerProgress -= ImGui::GetIO().DeltaTime / DRAWER_TWEEN_DURATION;
                }
                drawerProgress = std::clamp(drawerProgress, 0.0f, 1.0f);
                
                //////////////////////// CONFIG ////////////////////////
                ImGui::SetCursorScreenPos(ImVec2(
                    ImGui::GetItemRectMin().x + buttonSizeX + 5, 
                    rhsOrigin.y
                ));

                ImGui::BeginChild("cf", ImVec2(DRAWER_WIDTH, rhsEnd.y - rhsOrigin.y), ImGuiChildFlags_Borders);
                
                ImGui::Dummy(ImVec2(1, 2.0));
                ImGui::Text("Configuration");
                ImGui::Dummy(ImVec2(0, 1.0));
                MyGui::Separator(DRAWER_WIDTH * 0.9);
                ImGui::Dummy(ImVec2(1, 2.0));

                static char regionStart[16];
                static char regionEnd[16];
                auto startSize = IM_ARRAYSIZE(regionStart);
                auto endSize = IM_ARRAYSIZE(regionEnd);
                
                ImGui::Text("Playback Region");
                ImGui::Dummy(ImVec2(1, 2.0));
                ImGui::SetNextItemWidth(120.0f);
                ImGui::InputTextWithHint("##rs", "0:00", regionStart, startSize, 2097152, FilterTimeChars, regionStart);
                ImGui::SameLine();
                ImGui::Text("to");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(120.0f);
                ImGui::InputTextWithHint("##re", "0:00", regionEnd, endSize, 2097152, FilterTimeChars, regionEnd);

                static char fadeInSec[8];
                static char fadeOutSec[8];
                auto fadeInSize = IM_ARRAYSIZE(fadeInSec);
                auto fadeOutSize = IM_ARRAYSIZE(fadeOutSec);

                ImGui::Dummy(ImVec2(0, 10.0));
                ImGui::Text("Fade In Duration ");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(120.0f);
                ImGui::InputTextWithHint("##fi", "0.0", fadeInSec, fadeInSize, 2097152, FilterFloatChars, fadeInSec);
                ImGui::Text("Fade Out Duration");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(120.0f);
                ImGui::InputTextWithHint("##fo", "0.0", fadeOutSec, fadeOutSize, 2097152, FilterFloatChars, fadeOutSec);

                ImGui::EndChild();
            }
            ImGui::EndChild(); 
            ImGui::EndGroup();
            
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(2);

            ImGui::End();
        }

        ImGui::Render();

        int displayW, displayH;
        glfw::GetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);

        auto bg = BG_COLOR;
        glClearColor(bg.x * bg.w, bg.y * bg.w, bg.z * bg.w, bg.w);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfw::SwapBuffers(window);
    };

    glfw::SetWindowUserPointer(window, &renderFrame);
    glfw::SetWindowRefreshCallback(window, [](GLFWwindow* win) {
        auto* fn = static_cast<decltype(renderFrame)*>(glfw::GetWindowUserPointer(win));
        (*fn)();
    });

    // Main loop
    while (!glfw::WindowShouldClose(window)) {
        // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
        // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
        glfw::PollEvents();
        if (glfw::GetWindowAttribute(window, GLFW_ICONIFIED) != 0){
            ImGui_ImplGlfw_Sleep(10);
            continue;
        }
        renderFrame();
    }
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfw::DestroyWindow(window);
    glfw::Terminate();

    return 0;
}
