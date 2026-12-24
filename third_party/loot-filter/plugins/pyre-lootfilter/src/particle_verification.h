#pragma once
#include "particle_children.h"
#include <windows.h>
#include <bcrypt.h>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <system_error>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace LootFilter::NativeBeams {

inline constexpr std::string_view ShaftDigest =
    "8d1652818037d38dc10aa023b48d882a4464ec3cc427391bf8ac9306a9db2f9e";
inline constexpr std::string_view FanDigest =
    "4bd7e4304fe40be7fa370125f7efa8db11faa013ee754e12008ca5c2d0182884";

// Unpacked mods place data under <root>/<mod>.mpq/data. Packed mods have a regular
// <root>/<mod>.mpq archive file with loose graphs staged beside it under <root>/data.
// Prefer an unpacked .mpq directory when present; otherwise fall back to <root>.
inline std::filesystem::path ResolveParticleContentRoot(const std::filesystem::path& root) noexcept {
    if (root.empty()) return {};
    try {
        auto normalized = root.lexically_normal();
        if (normalized.filename().empty() && normalized.has_parent_path()) {
            normalized = normalized.parent_path();
        }
        if (normalized.empty()) return {};
        const auto name = normalized.filename().wstring();
        if (!name.empty()) {
            const auto mpq = normalized / (name + L".mpq");
            std::error_code ec{};
            if (std::filesystem::is_directory(mpq, ec) && !ec) return mpq;
        }
        return normalized;
    } catch (...) {
        return {};
    }
}

inline bool VerifyParticleFile(const std::filesystem::path& path, std::string_view digest) noexcept {
    if (path.empty() || digest.size() != 64) return false;
    try {
        std::error_code ec{};
        if (!std::filesystem::is_regular_file(path, ec) || ec) return false;
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) return false;
        const auto size = input.tellg();
        if (size <= 0 || size > 1024 * 1024) return false;
        std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
        input.seekg(0);
        if (!input.read(reinterpret_cast<char*>(bytes.data()),
                        static_cast<std::streamsize>(bytes.size()))) {
            return false;
        }
        BCRYPT_ALG_HANDLE sha{};
        if (BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
        unsigned char result[32]{};
        const auto status = BCryptHash(
            sha, nullptr, 0, bytes.data(), static_cast<ULONG>(bytes.size()), result, 32);
        BCryptCloseAlgorithmProvider(sha, 0);
        if (status < 0) return false;
        constexpr char digits[] = "0123456789abcdef";
        std::size_t i = 0;
        for (auto x : result) {
            if (digits[x >> 4] != digest[i++] || digits[x & 15] != digest[i++]) return false;
        }
        return true;
    } catch (...) {
        return false;
    }
}

// The two private graphs have a different attribute contract from the stock files.
// Admit only checked loose mod data. Never substitute a stock graph or modify global assets.
inline bool VerifiedParticleFiles(const std::filesystem::path& root,
                                  std::string_view shaftDigest = ShaftDigest,
                                  std::string_view fanDigest = FanDigest) noexcept {
    const auto content = ResolveParticleContentRoot(root);
    if (content.empty()) return false;
    try {
        return VerifyParticleFile(content / ShaftPath, shaftDigest) &&
               VerifyParticleFile(content / FanPath, fanDigest);
    } catch (...) {
        return false;
    }
}

} // namespace LootFilter::NativeBeams
