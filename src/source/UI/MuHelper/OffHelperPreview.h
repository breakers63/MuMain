#pragma once

#include <string_view>

namespace UI::MuHelper
{
    void RequestOffHelperPreview();
    void ResetOffHelperPreview();
    void SyncOffHelperPreview();
    bool ReceiveOffHelperPreview(std::wstring_view notice);
}
