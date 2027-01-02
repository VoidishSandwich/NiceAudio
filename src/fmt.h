#pragma once

#include <string>
#include <cmath>

std::string FormatDuration(double duration){
    if (!std::isfinite(duration) || duration < 0.0){
        return "Unknown";
    }
    
    const int totalSeconds = static_cast<int>(duration + 0.5);
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    const int seconds = totalSeconds % 60;

    char buffer[32];
    if (hours > 0){
        std::snprintf(buffer, sizeof(buffer), "%d:%02d:%02d", hours, minutes, seconds);
    } else {
        std::snprintf(buffer, sizeof(buffer), "%d:%02d", minutes, seconds);
    }
    return buffer;
}
