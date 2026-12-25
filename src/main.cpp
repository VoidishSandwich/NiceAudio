// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).

#include "deps.h"

void darkenWindowTopbar(GLFWwindow* window){
    HWND hwnd = glfwGetWin32Window(window);
    BOOL useDarkMode = TRUE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDarkMode, sizeof(useDarkMode));
}

// Main code
int main(int, char**){
    glfw::InitErrorCallback();
    if (!glfw::Init()){
        return 1;
    }

    const char* glsl_version = nullptr;
    
    glfw::WindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfw::WindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    // Valid on GLFW 3.3+ only
    auto* monitor = glfw::GetPrimaryMonitor();
    float mainScale = ImGui_ImplGlfw_GetContentScaleForMonitor(monitor); 
    int width = 1280 * mainScale;
    int height = 800 * mainScale;

    auto* window = glfw::MakeWindow(width, height, "NiceAudio huh");
    if (window == nullptr) return 1;

    glfw::MakeContextCurrent(window);
    glfw::SwapInterval(1); // Enable vsync
    darkenWindowTopbar(window);

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    // ImGui::StyleColorsLight();
    // style.FontSizeBase = 16.0f;           // Default to 13.0f when unspecified, which allows crisp legacy font for non-4K screens.
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;

    style.ScaleAllSizes(mainScale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = mainScale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    ImVec4 bgColor = ImVec4(0.09f, 0.09f, 0.11f, 1.00f); // MODIFY THIS FOR CUSTOM BG COLOR

    auto renderFrame = [&]() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        /*///////////// MAIN WINDOW /////////////*/ {
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);

            ImGuiWindowFlags widgetFlags = ImGuiWindowFlags_NoDecoration;
            widgetFlags |= ImGuiWindowFlags_NoMove;
            widgetFlags |= ImGuiWindowFlags_NoBackground;

            ImGui::Begin("nobody sees this text", nullptr, widgetFlags);

            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.09f, 1.00f)); // Dark gray-black
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);                       // Rounded corners
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));       // Inner padding

            if (ImGui::BeginChild("DarkPanel", ImVec2(300, 1000), ImGuiChildFlags_Borders)){
                ImGui::Text("Elements inside the dark box");
                ImGui::Button("Click me");
            }
            ImGui::EndChild(); // Always call EndChild() outside the if-block!

            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();

            ImGui::End();
        }

        ImGui::Render();

        int displayW, displayH;
        glfw::GetFramebufferSize(window, &displayW, &displayH);

        glViewport(0, 0, displayW, displayH);
        glClearColor(bgColor.x * bgColor.w, bgColor.y * bgColor.w, bgColor.z * bgColor.w, bgColor.w);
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
