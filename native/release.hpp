#pragma once
#include "version.h"
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <cstdint>

namespace santos::update {
using Version = std::array<unsigned,3>;
inline constexpr Version installed{SV_MAJOR,SV_MINOR,SV_PATCH};
inline constexpr std::size_t maxAsset = 32 * 1024 * 1024;
inline constexpr char repository[] = "JalterPlays/Santos-Vitals";

struct Release {
    Version version;
    std::string tag;
    std::string url;
    std::string digest;
    std::size_t size;
    std::string manifestUrl{};
};
std::optional<Version> parseTag(std::string_view s);
// An empty optional means no upgrade is needed. Invalid metadata throws.
std::optional<Release> selectRelease(std::string_view json, Version current=installed);
void readManifest(Release& release, std::string_view data);
bool allowedCDN(std::wstring_view url);
}
