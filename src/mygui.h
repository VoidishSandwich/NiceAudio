#pragma once

#include <unordered_map>
#include <string>

#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

static std::unordered_map<std::string, ImVec2> CenterGroupSizes;
static std::unordered_map<std::string, ImVec2> CenterVBoxSizes;

namespace MyGui {
    // Centers a group horizontally while preserving its current row.
    void BeginCenterGroup(const std::string& id){
        auto sizeIt = CenterGroupSizes.find(id);
        if (sizeIt != CenterGroupSizes.end()) {
            ImVec2 groupSize = sizeIt->second;

            ImVec2 areaOrigin = ImGui::GetWindowContentRegionMin();
            ImVec2 areaMax = ImGui::GetWindowContentRegionMax();
            float areaWidth = areaMax.x - areaOrigin.x;

            ImVec2 nextPos = ImVec2(
                areaOrigin.x + (areaWidth - groupSize.x) * 0.5f,
                ImGui::GetCursorPosY()
            );
            
            ImGui::SetCursorPos(nextPos);
        }
        ImGui::BeginGroup();
    }

    void EndCenterGroup(const std::string& id){
        ImGui::EndGroup();
        CenterGroupSizes[id] = ImGui::GetItemRectSize();
    }

    // Centers a vertical stack in both axes.
    void BeginCenterVBox(const std::string& id){
        auto sizeIt = CenterVBoxSizes.find(id);
        if (sizeIt != CenterVBoxSizes.end()) {
            ImVec2 groupSize = sizeIt->second;
            ImVec2 areaOrigin = ImGui::GetWindowContentRegionMin();
            ImVec2 areaMax = ImGui::GetWindowContentRegionMax();
            ImVec2 areaSize = ImVec2(areaMax.x - areaOrigin.x, areaMax.y - areaOrigin.y);

            ImGui::SetCursorPos(ImVec2(
                areaOrigin.x + (areaSize.x - groupSize.x) * 0.5f,
                areaOrigin.y + (areaSize.y - groupSize.y) * 0.5f
            ));
        }
        ImGui::BeginGroup();
    }

    void EndCenterVBox(const std::string& id){
        ImGui::EndGroup();
        CenterVBoxSizes[id] = ImGui::GetItemRectSize();
    }

    void Separator(float width, float thickness = 1.0f) {
        ImVec2 pos = ImGui::GetCursorScreenPos();
        float y = pos.y + thickness * 0.5f;
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(pos.x, y),
            ImVec2(pos.x + width, y),
            ImGui::GetColorU32(ImGuiCol_Separator),
            thickness
        );
        ImGui::Dummy(ImVec2(width, thickness));
    }
}