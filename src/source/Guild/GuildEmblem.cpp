#include "stdafx.h"
#include "Guild/GuildEmblem.h"
#ifdef _WIN32
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <commdlg.h>
#include <wincred.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <thread>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <map>
#include <fstream>
#include <filesystem>
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"credui.lib")
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"crypt32.lib")
#pragma comment(lib,"comdlg32.lib")

namespace Guild::Emblem
{
namespace {
using Microsoft::WRL::ComPtr;
constexpr unsigned Side = 256, Bytes = Side * Side * 4;
using Pixels = std::vector<unsigned char>;
struct HttpHandle {
    HINTERNET value;
    ~HttpHandle() { if(value) WinHttpCloseHandle(value); }
    operator HINTERNET() const { return value; }
};
std::wstring Escape(const std::wstring& text)
{
    char utf8[128]{};
    int size = WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),utf8,sizeof utf8,nullptr,nullptr);
    std::wstring out;
    for(int i=0;i<size;++i) {
        unsigned c=static_cast<unsigned char>(utf8[i]);
        if((c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9')) out+=static_cast<wchar_t>(c);
        else { wchar_t hex[5]; swprintf_s(hex,L"%%%02X",c); out+=hex; }
    }
    return out;
}
struct Job { std::wstring guild, character, header; Pixels pixels; HWND window{}; std::wstring tag; };
DWORD Transfer(Job& job, Pixels& received)
{
    const bool put = !job.character.empty();
    HttpHandle session{WinHttpOpen(L"ParisGuild/1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!session) return 0;
    WinHttpSetTimeouts(session,4000,4000,6000,6000);
    HttpHandle conn{WinHttpConnect(session,L"ws.hispanogaming.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!conn) return 0;
    auto route=L"/launcher-api/guild-emblems/"+Escape(job.guild);
    if(put) route+=L"/"+Escape(job.character);
    HttpHandle req{WinHttpOpenRequest(conn,put?L"PUT":L"GET",route.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    if(!req) return 0;
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)) return 0;
    DWORD len=static_cast<DWORD>(job.pixels.size());
    if (!put && !job.tag.empty()) job.header=L"If-None-Match: "+job.tag;
    if(!WinHttpSendRequest(req,job.header.empty()?nullptr:job.header.c_str(),job.header.empty()?0:DWORD(-1),put?job.pixels.data():nullptr,len,len,0) ||
        !WinHttpReceiveResponse(req,nullptr)) return 0;
    DWORD status{}, size=sizeof status;
    if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr)) return 0;
    if(!put && status==200) {
        wchar_t tag[80]{}; DWORD tagBytes=sizeof tag;
        job.tag=WinHttpQueryHeaders(req,WINHTTP_QUERY_ETAG,nullptr,tag,&tagBytes,nullptr)?tag:L"";
        received.resize(Bytes); DWORD used=0, count=0;
        while(used<Bytes) {
            if(!WinHttpReadData(req,received.data()+used,Bytes-used,&count) || !count) return 0;
            used+=count;
        }
        unsigned char extra;
        if(!WinHttpReadData(req,&extra,1,&count) || count) return 0;
    }
    return status;
}
Pixels Decode(const wchar_t* file)
{
    std::error_code ec;
    auto length=std::filesystem::file_size(file,ec);
    if(ec || length>4*1024*1024) return {};
    ComPtr<IWICImagingFactory> factory; ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICBitmapScaler> scaler; ComPtr<IWICFormatConverter> converter;
    GUID format{}; UINT w{},h{};
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) ||
       FAILED(factory->CreateDecoderFromFilename(file,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder)) ||
       FAILED(decoder->GetContainerFormat(&format)) || !IsEqualGUID(format,GUID_ContainerFormatPng) ||
       FAILED(decoder->GetFrame(0,&frame)) || FAILED(frame->GetSize(&w,&h)) || !w || !h || w>4096 || h>4096) return {};
    const auto longest=(std::max)(w,h);
    w=(std::max)(1u,w*Side/longest); h=(std::max)(1u,h*Side/longest);
    if(FAILED(factory->CreateBitmapScaler(&scaler)) ||
       FAILED(scaler->Initialize(frame.Get(),w,h,WICBitmapInterpolationModeFant)) ||
       FAILED(factory->CreateFormatConverter(&converter)) ||
       FAILED(converter->Initialize(scaler.Get(),GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))) return {};
    Pixels result(Bytes);
    const unsigned offset=((Side-h)/2*Side+(Side-w)/2)*4;
    if(FAILED(converter->CopyPixels(nullptr,Side*4,Bytes-offset,result.data()+offset))) return {};
    return result;
}
struct WrittenFiles {
    std::mutex lock;
    std::vector<std::string> bases;
    ~WrittenFiles() {
        std::error_code error;
        for(const auto& base:bases) for(const auto* extension:{".OZT",".tga"})
            std::filesystem::remove(base+extension,error);
    }
};
WrittenFiles& Files() { static WrittenFiles storage; return storage; }
std::string WriteArt(const Pixels& image)
{
    // Unique per process and revision. Textures open only after both files are complete.
    static std::atomic<unsigned> revision{0};
    std::string base="Data/Interface/ParisGuild/Cache/"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(++revision);
    std::error_code ec;
    std::filesystem::create_directories("Data/Interface/ParisGuild/Cache",ec);
    if(ec) return {};
    { auto& files=Files(); std::lock_guard guard(files.lock); files.bases.push_back(base); }
    unsigned char h[18]{}; h[2]=2; h[13]=1; h[15]=1; h[16]=32; h[17]=8;
    for(bool packed:{false,true}) {
        std::ofstream stream(base+(packed?".OZT":".tga"),std::ios::binary);
        if(packed) stream.write(reinterpret_cast<char*>(h),4);
        stream.write(reinterpret_cast<char*>(h),18);
        for(unsigned y=Side;y>0;--y) stream.write(reinterpret_cast<const char*>(image.data()+(y-1)*Side*4),Side*4);
        stream.close();
        if(!stream) return {};
    }
    return base+".tga";
}
struct Entry { std::wstring tag; std::string path; Pixels pixels; ULONGLONG next{}; bool pending{}; };
class Service
{
public:
    std::mutex lock; std::condition_variable wake; std::deque<Job> jobs; std::map<std::wstring,Entry> entries;
    std::string message;
    std::wstring feedbackGuild, stagedGuild; std::string stagedPath; Pixels staged; bool stopping{},publishing{};
    std::thread worker;
    Service():worker([this]{ Run(); }) {}
    ~Service() { { std::lock_guard guard(lock); stopping=true; } wake.notify_one(); worker.join(); }
    void Run() {
        for(;;) {
            Job job;
            { std::unique_lock guard(lock); wake.wait(guard,[this]{return stopping || !jobs.empty();});
              if(stopping) return; job=std::move(jobs.front()); jobs.pop_front(); }
            Pixels response; DWORD status=Transfer(job,response);
            if(!job.header.empty()) SecureZeroMemory(job.header.data(),job.header.size()*sizeof(wchar_t));
            const bool put=!job.character.empty();
            { std::lock_guard guard(lock);
              auto& entry=entries[job.guild]; entry.pending=false;
              if(put) {
                  publishing=false;
                  message=status==204?"Logo guardado":status==403?"Solo el maestro puede guardar":status==401?"Cuenta o clave incorrecta":"Error de conexion. Reintenta.";
              }
              if(status==404 && !put) { entry.tag.clear(); entry.path.clear(); entry.pixels.clear(); }
              if((put && status==204) || (!put && status==200)) {
                  entry.tag=put?L"":job.tag;
                  const Pixels& updated=put?job.pixels:response;
                  if(entry.pixels!=updated) {
                      auto file=WriteArt(updated);
                      if(!file.empty()){entry.path=std::move(file);entry.pixels=updated;}
                  }
                  if(put && stagedGuild==job.guild && staged==updated) { staged.clear(); stagedPath.clear(); stagedGuild.clear(); }
              }
              entry.next=GetTickCount64()+(status==200 || status==204 || status==304 || status==404?30000:10000);
            }
        }
    }
};
Service& Art() { (void)Files(); static Service service; return service; }
}
std::string Path(const std::wstring& guild,bool preview)
{
    if(guild.empty() || guild.size()>8) return {};
    auto& s=Art(); std::lock_guard guard(s.lock);
    if(preview && s.stagedGuild==guild && !s.stagedPath.empty()) return s.stagedPath;
    auto it=s.entries.find(guild);
    if(it==s.entries.end()) {
        if(s.entries.size()>=256) {
            auto victim=std::min_element(s.entries.begin(),s.entries.end(),[](const auto& a,const auto& b){return a.second.next<b.second.next;});
            if(victim->second.pending || victim->second.next>GetTickCount64()) return {};
            s.entries.erase(victim);
        }
        it=s.entries.try_emplace(guild).first;
    }
    auto& entry=it->second;
    if(!entry.pending && GetTickCount64()>=entry.next && s.jobs.size()<32) {
        entry.pending=true; s.jobs.push_back(Job{guild}); s.jobs.back().tag=entry.tag; s.wake.notify_one();
    }
    return entry.path;
}
std::string Feedback(const std::wstring& guild)
{
    auto& s=Art(); std::lock_guard guard(s.lock);
    return s.feedbackGuild==guild && !s.message.empty()?s.message:"PNG - 256 x 256 px";
}
void Choose(const std::wstring& guild)
{
    wchar_t path[32768]{}; OPENFILENAMEW dialog{sizeof dialog};
    dialog.hwndOwner=GetActiveWindow(); dialog.lpstrFilter=L"Logo PNG\0*.png\0\0"; dialog.lpstrFile=path;
    dialog.nMaxFile=static_cast<DWORD>(std::size(path)); dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dialog)) return;
    HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    Pixels pixels=Decode(path);
    if(SUCCEEDED(init)) CoUninitialize();
    auto file=pixels.empty()?std::string{}:WriteArt(pixels);
    if(file.empty()) {MessageBoxW(dialog.hwndOwner,L"Selecciona un PNG de hasta 4 MB y 4096 pixeles por lado.",L"MU Paris - Clan",MB_OK);return;}
    auto& s=Art(); std::lock_guard guard(s.lock);
    s.feedbackGuild=guild; s.message="Vista previa. Pulsa Guardar logo."; s.stagedGuild=guild;s.staged=std::move(pixels);s.stagedPath=std::move(file);
}
void Publish(const std::wstring& guild,const std::wstring& character)
{
    auto& s=Art(); Job job; job.guild=guild;job.character=character;job.window=GetActiveWindow();
    { std::lock_guard guard(s.lock); if(s.publishing) return; if(s.stagedGuild==guild) job.pixels=s.staged; }
    if(job.pixels.empty()) {MessageBoxW(job.window,L"Primero selecciona el PNG del clan.",L"MU Paris - Clan",MB_OK);return;}
    CREDUI_INFOW ui{sizeof ui,job.window,L"Usa tu cuenta de MU Paris para guardar el emblema.",L"Guardar logo del clan",nullptr};
    wchar_t user[256]{},pass[256]{}; BOOL remember=FALSE;
    auto res=CredUIPromptForCredentialsW(&ui,L"MU Paris",nullptr,0,user,256,pass,256,&remember,
        CREDUI_FLAGS_GENERIC_CREDENTIALS|CREDUI_FLAGS_ALWAYS_SHOW_UI|CREDUI_FLAGS_DO_NOT_PERSIST|CREDUI_FLAGS_EXCLUDE_CERTIFICATES);
    if(res!=NO_ERROR){SecureZeroMemory(pass,sizeof pass);return;}
    std::wstring combined=std::wstring(user)+L":"+pass;
    SecureZeroMemory(pass,sizeof pass);
    char utf8[2048]{}; int len=WideCharToMultiByte(CP_UTF8,0,combined.data(),static_cast<int>(combined.size()),utf8,sizeof utf8,nullptr,nullptr);
    SecureZeroMemory(combined.data(),combined.size()*sizeof(wchar_t));
    wchar_t encoded[4096]{};DWORD size=4096;
    BOOL valid=len>0 && CryptBinaryToStringW(reinterpret_cast<BYTE*>(utf8),len,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,encoded,&size);
    SecureZeroMemory(utf8,sizeof utf8);
    if(!valid) return;
    job.header=L"Content-Type: application/octet-stream\r\nAuthorization: Basic ";job.header+=encoded;
    SecureZeroMemory(encoded,sizeof encoded);
    std::lock_guard guard(s.lock);s.publishing=true;s.message="Guardando logo...";s.jobs.push_front(std::move(job));s.wake.notify_one();
}
}
#else
namespace Guild::Emblem {
std::string Path(const std::wstring&,bool){return {};}
std::string Feedback(const std::wstring&){return {};}
void Choose(const std::wstring&){}
void Publish(const std::wstring&,const std::wstring&){}
}
#endif
