#pragma once
#include <cstdint>
#include <string_view>
#include <string>
#include <vector>
namespace qbc {
struct Kf8Flow { uint32_t begin, end; };
struct Kf8Layout { uint32_t textSize, textRecords, fdstRecord, flowCount; std::vector<Kf8Flow> flows; };
// Returns KF8 header record, or UINT32_MAX for legacy MOBI.
uint32_t kf8HeaderRecord(std::string_view file);
// Inspect unencrypted KF8.
Kf8Layout inspectKf8(std::string_view file);
}
namespace qbc {
// Extract raw flows, not reconstructed chapters. Reject unsupported compression.
std::vector<std::string> extractKf8Flows(std::string_view file);
}
