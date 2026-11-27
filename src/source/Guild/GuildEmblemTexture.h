#pragma once
#include "Guild/GuildEmblem.h"
#include "Render/Sprites/GlobalBitmap.h"
#include <map>
namespace Guild::Emblem {
inline GLuint Texture(const std::wstring& guild, bool preview = false) {
    const auto path = Path(guild, preview);
    if (path.empty()) return BITMAP_UNKNOWN;
    static std::map<std::string,GLuint> handles;
    auto it = handles.find(path);
    if (it != handles.end() && Bitmaps.FindTexture(it->second)) return it->second;
    std::wstring name(path.begin(),path.end());
    auto texture = Bitmaps.LoadImage(name,GL_LINEAR,GL_CLAMP_TO_EDGE);
    if (texture != BITMAP_UNKNOWN) handles[path] = texture;
    return texture;
}
}
