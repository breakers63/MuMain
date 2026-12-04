#pragma once

#if defined(_WIN32)
#include <windows.h>
#include <bcrypt.h>
#include <psapi.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "psapi.lib")
#endif

namespace Network::Paris::ClientIntegrity
{
    enum class Status : BYTE { Unverified, Matches, Changed };
    enum class Part : BYTE { None, Main, Starter, Library, Code, Catalog };
    using Digest = std::array<BYTE, 32>;
    struct Result { Status status = Status::Unverified; Part part = Part::Catalog; Digest catalog{}; };
    using PublicKey = std::array<BYTE, 64>;
    inline constexpr PublicKey ReleaseKey = { 0x0C, 0xDB, 0x7D, 0x2E, 0x73, 0x0F, 0x2A, 0x82, 0xAE, 0x49, 0xF3, 0x00, 0x7A, 0xA8, 0xC5, 0x46, 0xB0, 0x7E, 0x12, 0xAC, 0x63, 0xE9, 0x98, 0x78, 0xE2, 0xDC, 0x16, 0x2E, 0x04, 0x4F, 0xD4, 0xDF, 0xBC, 0x11, 0x54, 0x67, 0x77, 0xD6, 0xA5, 0x7D, 0xB6, 0xB5, 0x23, 0x84, 0x55, 0x30, 0x21, 0xBD, 0xC3, 0xA1, 0x6F, 0xCE, 0xB0, 0xF7, 0xBE, 0x28, 0x67, 0xAA, 0x2C, 0xD4, 0x7F, 0xB3, 0x23, 0xA0 };
    inline constexpr size_t Fixed = 153; // magic, renderer, four digests, RVA, size, preferred base, relocation count
    inline constexpr size_t SignatureBytes = 64;
    inline constexpr size_t MaxCatalogBytes = 4 * 1024 * 1024;

    struct Algorithm
    {
        BCRYPT_ALG_HANDLE handle = nullptr;
        explicit Algorithm(LPCWSTR name) { BCryptOpenAlgorithmProvider(&handle, name, nullptr, 0); }
        ~Algorithm() { if (handle) BCryptCloseAlgorithmProvider(handle, 0); }
        Algorithm(const Algorithm&) = delete;
    };

    template<class T>
    T Read(const BYTE* bytes)
    {
        T value;
        std::memcpy(&value, bytes, sizeof(value));
        return value;
    }

    inline bool Hash(const BYTE* bytes, size_t size, Digest& out)
    {
        Algorithm sha(BCRYPT_SHA256_ALGORITHM);
        return sha.handle && size <= MAXDWORD &&
            BCryptHash(sha.handle, nullptr, 0, const_cast<BYTE*>(bytes), static_cast<ULONG>(size), out.data(), static_cast<ULONG>(out.size())) >= 0;
    }

    inline bool HashFile(const std::filesystem::path& path, Digest& out)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;
        Algorithm sha(BCRYPT_SHA256_ALGORITHM);
        BCRYPT_HASH_HANDLE hash = nullptr;
        if (!sha.handle || BCryptCreateHash(sha.handle, &hash, nullptr, 0, nullptr, 0, 0) < 0) return false;
        std::unique_ptr<void, decltype(&BCryptDestroyHash)> owner(hash, BCryptDestroyHash);
        std::array<BYTE, 32768> block;
        while (file)
        {
            file.read(reinterpret_cast<char*>(block.data()), block.size());
            if (file.gcount() && BCryptHashData(hash, block.data(), static_cast<ULONG>(file.gcount()), 0) < 0) return false;
        }
        return file.eof() && !file.bad() && BCryptFinishHash(hash, out.data(), static_cast<ULONG>(out.size()), 0) >= 0;
    }

    inline bool Signed(const std::vector<BYTE>& catalog, const PublicKey& publicKey)
    {
        Digest digest{};
        size_t signedSize = catalog.size() - SignatureBytes;
        if (!Hash(catalog.data(), signedSize, digest)) return false;
        Algorithm ecdsa(BCRYPT_ECDSA_P256_ALGORITHM);
        struct { BCRYPT_ECCKEY_BLOB header; PublicKey coordinates; } blob{{BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32}, publicKey};
        BCRYPT_KEY_HANDLE key = nullptr;
        if (!ecdsa.handle || BCryptImportKeyPair(ecdsa.handle, nullptr, BCRYPT_ECCPUBLIC_BLOB, &key,
            reinterpret_cast<BYTE*>(&blob), sizeof(blob), 0) < 0) return false;
        std::unique_ptr<void, decltype(&BCryptDestroyKey)> owner(key, BCryptDestroyKey);
        return BCryptVerifySignature(key, nullptr, digest.data(), static_cast<ULONG>(digest.size()),
            const_cast<BYTE*>(catalog.data() + signedSize), SignatureBytes, 0) >= 0;
    }

    inline bool ReadCatalog(const std::filesystem::path& path, BYTE renderer, const PublicKey& key, std::vector<BYTE>& out)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const std::streamoff size = file.tellg();
        if (size < static_cast<std::streamoff>(Fixed + SignatureBytes) || size > MaxCatalogBytes) return false;
        out.resize(static_cast<size_t>(size));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(out.data()), size) || std::memcmp(out.data(), "PCI1", 4) || out[4] != renderer) return false;
        const size_t count = Read<uint32_t>(out.data() + Fixed - 4);
        return count == (out.size() - Fixed - SignatureBytes) / 4 && out.size() == Fixed + SignatureBytes + count * 4 && Signed(out, key);
    }

    inline Result CheckCode(const std::vector<BYTE>& catalog)
    {
        const auto bytes = catalog.data();
        const auto rva = Read<uint32_t>(bytes + 133);
        const auto size = Read<uint32_t>(bytes + 137);
        const auto preferredBase = Read<uint64_t>(bytes + 141);
        const auto count = Read<uint32_t>(bytes + 149);
        MODULEINFO image{};
        const auto self = GetCurrentProcess();
        if (!GetModuleInformation(self, GetModuleHandleW(nullptr), &image, sizeof(image)) || !size ||
            size > 128 * 1024 * 1024 || rva > image.SizeOfImage || size > image.SizeOfImage - rva) return {Status::Unverified, Part::Code};
        std::vector<BYTE> code(size);
        SIZE_T read = 0;
        if (!ReadProcessMemory(self, static_cast<const BYTE*>(image.lpBaseOfDll) + rva, code.data(), size, &read) || read != size)
            return {Status::Unverified, Part::Code};
        // Restore the signed file's address values in our private copy after loader relocation.
        const uint64_t delta = reinterpret_cast<uintptr_t>(image.lpBaseOfDll) - preferredBase;
        size_t previousEnd = 0;
        for (uint32_t i = 0; i < count; ++i)
        {
            const auto encoded = Read<uint32_t>(bytes + Fixed + i * 4);
            const size_t offset = encoded >> 1;
            const size_t width = (encoded & 1) ? 8 : 4;
            if (offset < previousEnd || offset > size || width > size - offset) return {Status::Unverified, Part::Catalog};
            auto* word = code.data() + offset;
            if (width == 4)
            {
                uint32_t original = Read<uint32_t>(word) - static_cast<uint32_t>(delta);
                std::memcpy(word, &original, sizeof(original));
            }
            else
            {
                uint64_t original = Read<uint64_t>(word) - delta;
                std::memcpy(word, &original, sizeof(original));
            }
            previousEnd = offset + width;
        }
        Digest digest{};
        if (!Hash(code.data(), code.size(), digest)) return {Status::Unverified, Part::Code};
        if (std::memcmp(bytes + 101, digest.data(), digest.size())) return {Status::Changed, Part::Code};
        return {Status::Matches, Part::None};
    }

    inline Result Inspect(BYTE renderer, const PublicKey& key = ReleaseKey)
    {
        std::array<wchar_t, 32768> path{};
        const auto chars = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!chars || chars >= path.size()) return {Status::Unverified, Part::Main};
        std::filesystem::path exe(path.data());
        auto folder = exe.parent_path();
        std::vector<BYTE> catalog;
        if (!ReadCatalog(folder / L"ParisIntegrity.bin", renderer, key, catalog)) return {};
        Digest reference{};
        if (!Hash(catalog.data(), catalog.size(), reference)) return {};
        const std::array<std::filesystem::path, 3> files{exe, folder / L"Jugar.exe", folder / L"MUnique.Client.Library.dll"};
        constexpr Part parts[] = {Part::Main, Part::Starter, Part::Library};
        for (size_t i = 0; i < files.size(); ++i)
        {
            Digest digest{};
            if (!HashFile(files[i], digest)) return {Status::Unverified, parts[i], reference};
            if (std::memcmp(catalog.data() + 5 + i * digest.size(), digest.data(), digest.size()))
                return {Status::Changed, parts[i], reference};
        }
        auto result = CheckCode(catalog);
        result.catalog = reference;
        return result;
    }
}
#endif
