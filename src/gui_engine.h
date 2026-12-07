#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <functional>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_opengl3.h"

#if defined(USE_IMPLOT) || __has_include("implot.h")
    #define HAS_IMPLOT 1
    #include "implot.h"
#endif

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace GuiEngine {
    inline HWND g_hwnd = nullptr;
    inline HDC g_hdc = nullptr;
    inline HGLRC g_hrc = nullptr;
    inline WNDCLASSEXW g_wc = {};
    inline int g_width = 1280;
    inline int g_height = 720;

    inline LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;
        switch (msg) {
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                g_width = LOWORD(lParam);
                g_height = HIWORD(lParam);
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    inline bool Init(const wchar_t* title, int width, int height) {
        g_width = width;
        g_height = height;
        g_wc = { sizeof(g_wc), CS_OWNDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ImGuiGLClass", nullptr };
        RegisterClassExW(&g_wc);
        g_hwnd = CreateWindowW(g_wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, 150, 50, width, height, nullptr, nullptr, g_wc.hInstance, nullptr);

        g_hdc = GetDC(g_hwnd);
        PIXELFORMATDESCRIPTOR pfd = {};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;

        int pf = ChoosePixelFormat(g_hdc, &pfd);
        SetPixelFormat(g_hdc, pf, &pfd);
        g_hrc = wglCreateContext(g_hdc);
        wglMakeCurrent(g_hdc, g_hrc);

        ShowWindow(g_hwnd, SW_SHOWDEFAULT);
        UpdateWindow(g_hwnd);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;

        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding    = 0.0f;
        style.ChildRounding     = 0.0f;
        style.FrameRounding     = 2.0f;
        style.PopupRounding     = 0.0f;
        style.ScrollbarRounding = 0.0f;
        style.GrabRounding      = 1.0f;
        style.TabRounding       = 2.0f;
        style.WindowBorderSize  = 1.0f;
        style.ChildBorderSize   = 1.0f;
        style.PopupBorderSize   = 1.0f;
        style.FrameBorderSize   = 1.0f;
        style.TabBorderSize     = 1.0f;
        style.WindowPadding     = ImVec2(8.0f, 8.0f);
        style.FramePadding      = ImVec2(6.0f, 4.0f);
        style.ItemSpacing       = ImVec2(6.0f, 5.0f);
        style.ItemInnerSpacing  = ImVec2(4.0f, 4.0f);
        style.ScrollbarSize     = 14.0f;

#ifdef HAS_IMPLOT
        ImPlot::CreateContext();
        ImPlot::StyleColorsDark();
#endif

        ImGui_ImplWin32_InitForOpenGL(g_hwnd);
        ImGui_ImplOpenGL3_Init("#version 130");
        return true;
    }

    inline void Run(const std::function<void()>& drawUi, const char* rootWindowName = "MainRoot") {
        MSG msg;
        bool done = false;
        const ImGuiWindowFlags root_flags = ImGuiWindowFlags_NoDecoration
                                          | ImGuiWindowFlags_NoMove
                                          | ImGuiWindowFlags_NoBringToFrontOnFocus
                                          | ImGuiWindowFlags_NoSavedSettings
                                          | ImGuiWindowFlags_NoScrollWithMouse;

        while (!done) {
            while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
                if (msg.message == WM_QUIT) done = true;
            }
            if (done) break;

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

            ImGui::Begin(rootWindowName, nullptr, root_flags);
            ImGui::PopStyleVar(2);

            drawUi();

            ImGui::End();

            ImGui::Render();
            glViewport(0, 0, g_width, g_height);

            glClearColor(0.06f, 0.06f, 0.06f, 1.00f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            SwapBuffers(g_hdc);
            Sleep(1);
        }
    }

    inline void Shutdown() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplWin32_Shutdown();
#ifdef HAS_IMPLOT
        ImPlot::DestroyContext();
#endif
        ImGui::DestroyContext();
        wglMakeCurrent(nullptr, nullptr);
        if (g_hrc) { wglDeleteContext(g_hrc); g_hrc = nullptr; }
        if (g_hdc && g_hwnd) { ReleaseDC(g_hwnd, g_hdc); g_hdc = nullptr; }
        if (g_hwnd && IsWindow(g_hwnd)) DestroyWindow(g_hwnd);
        UnregisterClassW(g_wc.lpszClassName, g_wc.hInstance);
    }
}
