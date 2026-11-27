#pragma once
#include <string>
namespace Guild::Emblem
{
    // Resource path relative to the game directory, empty until the image is ready.
    std::string Path(const std::wstring& guild, bool preview = false);
    void Choose(const std::wstring& guild);
    void Publish(const std::wstring& guild, const std::wstring& character);
}
