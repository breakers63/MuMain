#include "stdafx.h"
#include "EventDeviceProtocol.h"
#include "Network/Server/WSclient.h"
#include "Engine/Object/ZzzCharacter.h"
#include <array>
#if defined(_WIN32)
#include <wincrypt.h>
#include <cwchar>
#include <future>
#include <chrono>
#include <system_error>
#include "ParisStartupAdmission.h"
extern BOOL g_bGameServerConnected;
#pragma comment(lib, "Advapi32.lib")

namespace Network::Paris::EventDevice
{
    namespace
    {
        constexpr DWORD ProbeInterval = 30000;
        constexpr size_t DigestLength = 32;
        constexpr BYTE DeviceSubCode = 0xD4;


    }

    namespace
    {
        int scope = -1;
        unsigned long long until = 0;
        std::wstring reason;
        bool closing = false;
        DWORD last = 0;
        std::future<ParisStartupAdmission::Decision> reconnectAccess;

        void FinishSession(int target,unsigned long long expiry,const std::wstring& explanation,bool inWorld)
        {
            closing = true;
            g_bGameServerConnected = FALSE;
            // The game will close when the notice is acknowledged. Remove its last
            // rendered frame so a frozen retry button cannot appear behind the notice.
            ShowWindow(g_hWnd,SW_HIDE);
            ShowParisRestriction(g_hWnd,target,expiry,explanation,inWorld);
            PostMessage(g_hWnd,WM_DESTROY,0,0);
        }

        void Announce()
        {
            if (!SocketClient || !SocketClient->IsConnected()) return;
            static std::array<BYTE, DigestLength> digest{};
            if (std::all_of(digest.begin(), digest.end(), [](BYTE b) { return b == 0; }))
                digest = ParisStartupAdmission::DeviceDigest();
            bool available = std::any_of(digest.begin(), digest.end(), [](BYTE b) { return b != 0; });
            BYTE packet[38] = {0xC1, static_cast<BYTE>(available ? 38 : 6), 0xFA, DeviceSubCode, 2, 2};
            if (available) std::copy(digest.begin(), digest.end(), packet + 6);
            SocketClient->Send(packet, packet[1]);
    BYTE build[10] = {0xC1,10,0xFA,DeviceSubCode,3,packet[5],26,12,3,5};
    SocketClient->Send(build, sizeof(build));
            last = timeGetTime();
        }
    }

    bool AllowParisStartup(const wchar_t* host, unsigned short port)
    {
        // Other servers can use different client protocols.
        if (!host || std::wcscmp(host,L"147.135.91.68") != 0) return true;
        return ParisStartupAdmission::AllowStartup(host,port);
    }

    void CheckReconnectAccess(const wchar_t* host,unsigned short port)
    {
        if (closing || reconnectAccess.valid() || !host || std::wcscmp(host,L"147.135.91.68")!=0) return;
        IN_ADDR ip{};
        if (InetPtonW(AF_INET,host,&ip)!=1) return;
        try {
            reconnectAccess=std::async(std::launch::async,[ip,port] {
                const auto digest=ParisStartupAdmission::DeviceDigest();
                if (std::all_of(digest.begin(),digest.end(),[](BYTE b){return b==0;}))
                    return ParisStartupAdmission::Decision{};
                return ParisStartupAdmission::QueryGame(ip,port,GetTickCount64()+2500,digest);
            });
        } catch (const std::system_error&) {
            // Login still checks admission when the network becomes available.
        }
    }

    bool CheckingReconnectAccess() { return reconnectAccess.valid(); }

    void PollReconnectAccess()
    {
        if (closing || !reconnectAccess.valid() ||
            reconnectAccess.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
        auto result=reconnectAccess.get();
        if (result.status==ParisStartupAdmission::Status::Restricted)
            FinishSession(result.scope,result.until,result.reason,true);
    }

    void Joined()
    { MossPrice = 0;
        if (closing) return;
        scope = -1;
        reason.clear();
        Announce();
    }

    void Probe()
    {
        if (!closing && SceneFlag == MAIN_SCENE && timeGetTime() - last >= ProbeInterval) Announce();
    }

    bool ClosingForModeration() { return closing; }

    void ReceiveModeration(std::wstring_view line)
{
    if (line.substr(0, 2) == L"Q|")
    {
        unsigned long long value = 0;
        if (line.size() < 3 || line.size() > 12 || !SocketClient) return;
        for (const auto c : line.substr(2))
        {
            if (c < L'0' || c > L'9') return;
            value = value * 10 + (c - L'0');
        }
        if (value == 0 || value > 2147483647ULL) return;
        MossPrice = static_cast<int>(value);
        BYTE ack[9] = {0xC1,9,0xFA,DeviceSubCode,4};
        for (unsigned i=0;i<4;i++) ack[i+5]=static_cast<BYTE>(value >> (8*i));
        SocketClient->Send(ack, sizeof(ack));
        return;
    }
        if (closing) return;
        if (line.size() >= 5 && line.substr(0, 2) == L"B|")
        {
            scope = -1;
            reason.clear();
            if (line[2] < L'0' || line[2] > L'4' || line[3] != L'|' || line.size() > 16) return;
            auto stamp = line.substr(4);
            if (stamp.empty() || stamp.find_first_not_of(L"0123456789") != stamp.npos) return;
            until = std::wcstoull(std::wstring(stamp).c_str(), nullptr, 10);
            scope = line[2] - L'0';
        }
        else if (scope >= 0 && !line.empty() && line.front() == L'+' && reason.size() + line.size() <= 301)
            reason.append(line.substr(1));
        else if (scope >= 0 && line == L"E" && !reason.empty())
        {
            FinishSession(scope,until,reason,SceneFlag==MAIN_SCENE);
        }
    }
}
#else
namespace Network::Paris::EventDevice {
    void CheckReconnectAccess(const wchar_t*,unsigned short) {}
    bool CheckingReconnectAccess() { return false; }
    void PollReconnectAccess() {}
    void Joined() { MossPrice = 0;}
    void Probe() {}
    bool ClosingForModeration() { return false; }
    void ReceiveModeration(std::wstring_view) {}
}
#endif
