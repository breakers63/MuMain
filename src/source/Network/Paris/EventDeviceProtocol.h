#pragma once
#include <string_view>
namespace Network::Paris::EventDevice
{
#ifdef _WIN32
    bool AllowParisStartup(const wchar_t* host, unsigned short port);
#endif
    void CheckReconnectAccess(const wchar_t* host,unsigned short port);
    bool CheckingReconnectAccess();
    void PollReconnectAccess();
    inline int MossPrice = 0;
void Joined();
    void Probe();
    void ReceiveModeration(std::wstring_view line);
    bool ClosingForModeration();
}
