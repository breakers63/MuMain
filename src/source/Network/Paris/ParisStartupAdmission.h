#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "ParisRestrictionDialog.h"

#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Advapi32.lib")

namespace ParisStartupAdmission {
using Digest = std::array<BYTE, 32>;

// Windows clients and the launcher hash the same UTF-16 machine ID.
inline Digest DeviceDigest() {
    Digest output{};
    wchar_t value[128]{};
    DWORD size = sizeof(value);
    if (RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Cryptography",L"MachineGuid",
        RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY,nullptr,value,&size) != ERROR_SUCCESS ||
        size <= sizeof(wchar_t) || size > sizeof(value)) return output;
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    DWORD len = static_cast<DWORD>(output.size());
    if (!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) return output;
    if (!CryptCreateHash(provider,CALG_SHA_256,0,0,&hash) ||
        !CryptHashData(hash,reinterpret_cast<const BYTE*>(value),size-sizeof(wchar_t),0) ||
        !CryptGetHashParam(hash,HP_HASHVAL,output.data(),&len,0) || len != output.size()) output.fill(0);
    if (hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    return output;
}

enum class Status { Unavailable, Allowed, Restricted };
struct Decision {
    Status status = Status::Unavailable;
    int scope = -1;
    unsigned long long until = 0;
    std::wstring reason;
};
using Bytes = std::vector<BYTE>;

class Socket {
public:
    explicit Socket(ULONGLONG deadline) : deadline_(deadline) {}
    Socket(const Socket&) = delete;
    ~Socket() { if (socket_ != INVALID_SOCKET) closesocket(socket_); }
    bool Connect(IN_ADDR host, unsigned short port) {
        socket_ = socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        u_long nonblocking=1;
        if (socket_==INVALID_SOCKET || ioctlsocket(socket_,FIONBIO,&nonblocking)) return false;
        sockaddr_in address{}; address.sin_family=AF_INET; address.sin_addr=host; address.sin_port=htons(port);
        if (connect(socket_,reinterpret_cast<const sockaddr*>(&address),sizeof(address))==0) return true;
        if (WSAGetLastError()!=WSAEWOULDBLOCK || !Ready(true)) return false;
        int error=0, len=sizeof(error);
        return getsockopt(socket_,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&error),&len)==0 && error==0;
    }
    bool Send(const Bytes& bytes) {
        int offset=0, size=static_cast<int>(bytes.size());
        while (offset<size && Ready(true)) {
            int n=send(socket_,reinterpret_cast<const char*>(bytes.data()+offset),size-offset,0);
            if(n<=0) return false;
            offset+=n;
        }
        return offset==size;
    }
    Bytes Frame() {
        BYTE header[3]{};
        if (!Read(header,2) || (header[0]!=0xC1 && header[0]!=0xC2)) return {};
        int used=2, size=header[1];
        if (header[0]==0xC2) {
            if(!Read(header+2,1)) return {};
            used=3; size=(size<<8)|header[2];
        }
        if (size<=used || size>4096) return {};
        Bytes frame(size);
        std::copy_n(header,used,frame.begin());
        return Read(frame.data()+used,size-used)?frame:Bytes{};
    }
private:
    bool Ready(bool writing) const {
        ULONGLONG now=GetTickCount64();
        if (now>=deadline_) return false;
        long ms=static_cast<long>(deadline_-now);
        timeval tv{ms/1000,(ms%1000)*1000};
        fd_set io{},errors{}; FD_ZERO(&io);FD_SET(socket_,&io);FD_ZERO(&errors);FD_SET(socket_,&errors);
        return select(0,writing?nullptr:&io,writing?&io:nullptr,&errors,&tv)>0 && !FD_ISSET(socket_,&errors);
    }
    bool Read(BYTE* bytes,int size) {
        int offset=0;
        while (offset<size && Ready(false)) {
            int n=recv(socket_,reinterpret_cast<char*>(bytes+offset),size-offset,0);
            if(n<=0) return false;
            offset+=n;
        }
        return offset==size;
    }
    SOCKET socket_=INVALID_SOCKET;
    ULONGLONG deadline_;
};

inline unsigned short GamePort(IN_ADDR host,unsigned short port,ULONGLONG deadline) {
    Socket directory(deadline);
    if (!directory.Connect(host,port) || directory.Frame().empty() || !directory.Send({0xc1,4,0xf4,6})) return 0;
    auto list=directory.Frame();
    if (list.size()<11 || list[0]!=0xc2 || list[3]!=0xf4 || list[4]!=6 || (list[5]==0 && list[6]==0)) return 0;
    if (!directory.Send({0xc1,6,0xf4,3,list[7],list[8]})) return 0;
    auto route=directory.Frame();
    if (route.size()!=22 || route[0]!=0xc1 || route[2]!=0xf4 || route[3]!=3) return 0;
    return static_cast<unsigned short>(route[20]|(route[21]<<8));
}

inline Bytes Probe(const Digest& id) {
    static constexpr BYTE keys[]{0xab,0x11,0xcd,0xfe,0x18,0x23,0xc5,0xa3,0xca,0x33,0xc1,0xcc,0x66,0x67,0x21,0xf3,0x32,0x12,0x15,0x35,0x29,0xff,0xfe,0x1d,0x44,0xef,0xcd,0x41,0x26,0x3c,0x4e,0x4d};
    Bytes packet{0xc1,38,0xfa,0xd4,2,4};
    packet.insert(packet.end(),id.begin(),id.end());
    for(size_t i=3;i<packet.size();++i) packet[i]^=packet[i-1]^keys[i%32];
    return packet;
}

inline Decision ReadDecision(Socket& connection, Bytes frame = {}) {
    Decision pending;
    for(int i=0;i<20;++i) {
        if (i!=0 || frame.empty()) frame=connection.Frame();
        if (frame.empty()) return {};
        if (frame.size()<14 || frame[0]!=0xc1 || frame[2]!=0x0d || frame[3]!=120) continue;
        std::string line(frame.begin()+13,frame.end());
        if (!line.empty() && line.back()==0) line.pop_back();
        if (line=="OK" && pending.scope<0) return {Status::Allowed};
        if (line.compare(0,2,"B|")==0) {
            if (pending.scope>=0 || line.size()<5 || line.size()>16 || (line[2]!='2' && line[2]!='3') ||
                line[3]!='|' || line.find_first_not_of("0123456789",4)!=std::string::npos) return {};
            pending.scope=line[2]-'0';
            pending.until=std::stoull(line.substr(4));
            if(pending.until>253402300799ULL) return {};
        } else if (pending.scope>=0 && line.size()>1 && line[0]=='+') {
            wchar_t chunk[256]{};
            int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line.data()+1,static_cast<int>(line.size()-1),chunk,255);
            if (count<=0 || pending.reason.size()+count>300) return {};
            pending.reason.append(chunk,count);
        } else if (line=="E" && pending.scope>=0 && !pending.reason.empty()) {
            pending.status=Status::Restricted; return pending;
        }
    }
    return {};
}

inline Decision QueryGame(IN_ADDR ip, unsigned short port, ULONGLONG deadline,const Digest& id) {
    Socket game(deadline);
    if (!game.Connect(ip,port)) return {};
    auto greeting=game.Frame();
    if (greeting.size()>=14 && greeting[2]==0x0d && greeting[3]==120) {
        // Some servers send an IP restriction as soon as the socket opens.
        auto early=ReadDecision(game,std::move(greeting));
        return early.status==Status::Restricted ? early : Decision{};
    }
    if (greeting.size()<5 || greeting[2]!=0xf1 || greeting[3]!=0 || !game.Send(Probe(id))) return {};
    return ReadDecision(game);
}

inline Decision Query(const wchar_t* host,unsigned short port) {
    const auto id=DeviceDigest();
    if (std::all_of(id.begin(),id.end(),[](BYTE b){return b==0;})) return {};
    IN_ADDR ip{};
    if (InetPtonW(AF_INET,host,&ip)!=1) return {};
    ULONGLONG deadline=GetTickCount64()+6000;
    auto gamePort=GamePort(ip,port,deadline);
    return gamePort ? QueryGame(ip,gamePort,deadline,id) : Decision{};
}

inline bool AllowStartup(const wchar_t* host,unsigned short port) {
    do {
        WSADATA ws{};
        Decision decision;
        if (WSAStartup(MAKEWORD(2,2),&ws)==0) {
            const auto started=GetTickCount64();
            decision=Query(host,port);
            if (decision.status==Status::Unavailable && GetTickCount64()-started<1200) {
                // A short-lived disconnect can interrupt the directory or the game reply.
                Sleep(650);
                decision=Query(host,port);
            }
            WSACleanup();
        }
        if (decision.status==Status::Allowed) return true;
        if (decision.status==Status::Restricted) {
            ShowParisRestriction(nullptr,decision.scope,decision.until,decision.reason,false);
            return false;
        }
    } while (RetryParisConnection());
    return false;
}
} // namespace ParisStartupAdmission

