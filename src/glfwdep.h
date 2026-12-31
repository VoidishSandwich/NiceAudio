#pragma once 

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif


#include <stdio.h>

#include <GLFW/glfw3.h> // Will drag system OpenGL headers
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <dwmapi.h>

static void glfwErrorCallback(int error, const char* description){
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

namespace glfw {
    inline int Init(){return glfwInit();}

    inline void SetWindowSizeLimits(GLFWwindow* win, int minX, int minY, int maxX, int maxY){
        glfwSetWindowSizeLimits(win, minX, minY, maxX, maxY);
    }
    inline void InitErrorCallback(){glfwSetErrorCallback(glfwErrorCallback);}
    inline void WindowHint(int hint, int value){glfwWindowHint(hint, value);}
    inline void MakeContextCurrent(GLFWwindow* window){glfwMakeContextCurrent(window);}
    inline void SwapBuffers(GLFWwindow* window){glfwSwapBuffers(window);}
    inline void SwapInterval(int interval){glfwSwapInterval(interval);}
    inline void GetFramebufferSize(GLFWwindow *window, int *width, int *height){glfwGetFramebufferSize(window, width, height);}
    inline void PollEvents(){glfwPollEvents();}
    inline void SetWindowUserPointer(GLFWwindow *window, void *pointer){glfwSetWindowUserPointer(window, pointer);}
    inline bool WindowShouldClose(GLFWwindow* window) {return glfwWindowShouldClose(window);}

    inline void DestroyWindow(GLFWwindow *window){glfwDestroyWindow(window);}
    inline void Terminate(){glfwTerminate();}

    inline int   GetWindowAttribute(GLFWwindow *window, int attrib){return glfwGetWindowAttrib(window, attrib);}
    inline void* GetWindowUserPointer(GLFWwindow *window){return glfwGetWindowUserPointer(window);}
    inline auto  SetWindowRefreshCallback(GLFWwindow* window, GLFWwindowrefreshfun callback){return glfwSetWindowRefreshCallback(window, callback);}
    inline auto* MakeWindow(int width, int height, const char *title){return glfwCreateWindow(width, height, title, nullptr, nullptr);}
    inline auto* GetPrimaryMonitor(){return glfwGetPrimaryMonitor();}
}

#undef PlaySound
#undef CreateWindow
#undef CreateDirectory
#undef DeleteFile
#undef CopyFile
#undef DrawText
#undef GetMessage
#undef SendMessage
#undef ERROR
