#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <iomanip>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace ff_gpu {

struct CaptureMetadata {
    std::string captured_at_utc;
    std::optional<std::string> capture_session_id;
};

inline bool valid_capture_session_id(std::string_view value) {
    if (value.empty() || value.size() > 64) {
        return false;
    }
    const auto is_alphanumeric = [](char ch) {
        return (ch >= 'A' && ch <= 'Z') ||
               (ch >= 'a' && ch <= 'z') ||
               (ch >= '0' && ch <= '9');
    };
    if (!is_alphanumeric(value.front())) {
        return false;
    }
    for (char ch : value) {
        if (!is_alphanumeric(ch) && ch != '.' && ch != '_' && ch != '-') {
            return false;
        }
    }
    return true;
}

// Capture time is sampled immediately before each probe begins collecting data.
inline std::string current_utc_timestamp() {
    FILETIME file_time{};
    SYSTEMTIME system_time{};
    GetSystemTimeAsFileTime(&file_time);
    if (!FileTimeToSystemTime(&file_time, &system_time)) {
        return {};
    }

    std::ostringstream output;
    output << std::setfill('0')
           << std::setw(4) << system_time.wYear << '-'
           << std::setw(2) << system_time.wMonth << '-'
           << std::setw(2) << system_time.wDay << 'T'
           << std::setw(2) << system_time.wHour << ':'
           << std::setw(2) << system_time.wMinute << ':'
           << std::setw(2) << system_time.wSecond << '.'
           << std::setw(3) << system_time.wMilliseconds << 'Z';
    return output.str();
}

inline CaptureMetadata make_capture_metadata(
    std::optional<std::string> capture_session_id = std::nullopt) {
    return CaptureMetadata{current_utc_timestamp(), std::move(capture_session_id)};
}

inline bool write_capture_metadata_json(
    std::ostream& output,
    const CaptureMetadata& metadata) {
    if (metadata.captured_at_utc.empty()) {
        return false;
    }
    output << "  \"capture_metadata\": {\n"
           << "    \"captured_at_utc\": \"" << metadata.captured_at_utc << "\",\n"
           << "    \"capture_session_id\": ";
    if (metadata.capture_session_id.has_value()) {
        output << '"' << *metadata.capture_session_id << '"';
    } else {
        output << "null";
    }
    output << "\n  },\n";
    return static_cast<bool>(output);
}

} // namespace ff_gpu
