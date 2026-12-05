#pragma once
#include <Windows.h>
#include <atomic>
#include <algorithm>
#include <cwchar>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#pragma comment(lib,"User32.lib")
#pragma comment(lib,"Gdi32.lib")

// This worker owns only a Win32 window and copied text. It never reads game data
// or calls engine functions. Remove before unloading the DLL.
namespace sow::text_overlay {
struct Config {int right=24,top=160,fontPixels=16;unsigned opacity=220;};
struct Frame {std::wstring text;ULONGLONG sampled=0;};
inline Config config{};inline std::mutex frameMutex;inline Frame frame{};
inline HANDLE stopEvent=nullptr,readyEvent=nullptr;inline std::thread worker;
inline std::atomic<bool> ready{false};
inline constexpr wchar_t className[]=L"SoWPlugin_DamageText_v1";
inline constexpr COLORREF transparent=RGB(1,1,1);
inline constexpr DWORD extendedStyle=WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST;
struct View {std::wstring text;HFONT font=nullptr;int lineHeight=22;};
inline void Publish(std::wstring text,ULONGLONG now){std::lock_guard<std::mutex> lock(frameMutex);frame={std::move(text),now};}
inline void Paint(HDC dc,const RECT& rect,const View& view){
    const auto brush=CreateSolidBrush(transparent);FillRect(dc,&rect,brush);DeleteObject(brush);
    const auto old=SelectObject(dc,view.font);SetBkMode(dc,TRANSPARENT);
    int y=2;std::size_t start=0;
    while(start<view.text.size()){
        const auto end=view.text.find(L'\n',start),count=(end==std::wstring::npos?view.text.size():end)-start;
        RECT line{2,y,rect.right-2,y+view.lineHeight};RECT shadow=line;OffsetRect(&shadow,1,1);
        SetTextColor(dc,RGB(0,0,0));DrawTextW(dc,view.text.data()+start,static_cast<int>(count),&shadow,DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        SetTextColor(dc,RGB(225,236,245));DrawTextW(dc,view.text.data()+start,static_cast<int>(count),&line,DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        y+=view.lineHeight;if(end==std::wstring::npos)break;start=end+1;
    }
    SelectObject(dc,old);
}
inline LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM w,LPARAM l){
    if(message==WM_NCHITTEST)return HTTRANSPARENT;
    if(message==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_PAINT){PAINTSTRUCT paint{};const auto dc=BeginPaint(window,&paint);
        const auto view=reinterpret_cast<View*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if(view){RECT rect{};GetClientRect(window,&rect);
            const auto memory=CreateCompatibleDC(dc);const auto bitmap=CreateCompatibleBitmap(dc,rect.right,rect.bottom);
            if(memory && bitmap){const auto old=SelectObject(memory,bitmap);Paint(memory,rect,*view);BitBlt(dc,0,0,rect.right,rect.bottom,memory,0,0,SRCCOPY);SelectObject(memory,old);}
            else Paint(dc,rect,*view);
            if(bitmap)DeleteObject(bitmap);if(memory)DeleteDC(memory);
        }EndPaint(window,&paint);return 0;}
    return DefWindowProcW(window,message,w,l);
}
struct Search {HWND exclude=nullptr,best=nullptr;long long area=0;};
inline BOOL CALLBACK FindGame(HWND window,LPARAM parameter){
    auto& search=*reinterpret_cast<Search*>(parameter);DWORD pid=0;GetWindowThreadProcessId(window,&pid);
    if(pid!=GetCurrentProcessId() || window==search.exclude || window==GetConsoleWindow() || !IsWindowVisible(window) || IsIconic(window) || GetWindow(window,GW_OWNER))return TRUE;
    wchar_t name[64]{};GetClassNameW(window,name,64);
    if(std::wcscmp(name,L"ConsoleWindowClass")==0 || std::wcscmp(name,className)==0)return TRUE;
    RECT rect{};if(!GetClientRect(window,&rect))return TRUE;
    const auto area=static_cast<long long>(rect.right)*rect.bottom;
    if(rect.right>=640 && rect.bottom>=360 && area>search.area){search.best=window;search.area=area;}return TRUE;
}
inline bool Fresh(const Frame& value,ULONGLONG now){return value.sampled && now>=value.sampled && now-value.sampled<1500 && !value.text.empty();}
inline void Run(){
    // Thread-local DPI awareness avoids changing the game's process policy.
    const auto prior=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HMODULE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&WindowProc),&module);
    WNDCLASSW cls{};cls.hInstance=module;cls.lpfnWndProc=&WindowProc;cls.lpszClassName=className;
    if(!RegisterClassW(&cls)){SetEvent(readyEvent);if(prior)SetThreadDpiAwarenessContext(prior);return;}
    View view{};const auto window=CreateWindowExW(extendedStyle,className,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,module,nullptr);
    if(!window){UnregisterClassW(className,module);SetEvent(readyEvent);if(prior)SetThreadDpiAwarenessContext(prior);return;}
    SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&view));
    ready=SetLayeredWindowAttributes(window,transparent,static_cast<BYTE>(config.opacity),LWA_COLORKEY|LWA_ALPHA)!=FALSE;
    SetEvent(readyEvent);unsigned dpi=0;
    try{while(ready.load() && WaitForSingleObject(stopEvent,100)==WAIT_TIMEOUT){
        MSG message{};while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}
        Frame copy;{std::lock_guard<std::mutex> lock(frameMutex);copy=frame;}
        Search search{window};EnumWindows(&FindGame,reinterpret_cast<LPARAM>(&search));
        if(!search.best || GetAncestor(GetForegroundWindow(),GA_ROOT)!=search.best || !Fresh(copy,GetTickCount64())){ShowWindow(window,SW_HIDE);continue;}
        const auto currentDpi=GetDpiForWindow(search.best);const auto effectiveDpi=currentDpi?currentDpi:96U;
        if(dpi!=effectiveDpi){dpi=effectiveDpi;
            if(view.font)DeleteObject(view.font);const int pixels=MulDiv(config.fontPixels,static_cast<int>(dpi),96);
            view.font=CreateFontW(-pixels,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
            view.lineHeight=pixels+6;view.text.clear();}
        const bool changed=view.text!=copy.text;if(changed)view.text=std::move(copy.text);
        RECT client{};GetClientRect(search.best,&client);POINT origin{};ClientToScreen(search.best,&origin);
        const int clientWidth=static_cast<int>(client.right),clientHeight=static_cast<int>(client.bottom);
        const int width=(std::min)(clientWidth,MulDiv(540,static_cast<int>(dpi),96));
        const int lines=static_cast<int>(std::count(view.text.begin(),view.text.end(),L'\n'))+1;
        const int height=(std::min)(clientHeight,lines*view.lineHeight+4);
        const int x=origin.x+(std::max)(0,clientWidth-width-MulDiv(config.right,static_cast<int>(dpi),96));
        const int y=origin.y+(std::min)((std::max)(0,clientHeight-height),MulDiv(config.top,static_cast<int>(dpi),96));
        RECT old{};GetWindowRect(window,&old);const bool moved=old.left!=x || old.top!=y || old.right-old.left!=width || old.bottom-old.top!=height;
        if(moved || !IsWindowVisible(window))SetWindowPos(window,HWND_TOPMOST,x,y,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        if(changed || moved)InvalidateRect(window,nullptr,FALSE);
    }}catch(...){/* Do not propagate a presentation failure into the game. */}
    DestroyWindow(window);if(view.font)DeleteObject(view.font);UnregisterClassW(className,module);
    ready=false;if(prior)SetThreadDpiAwarenessContext(prior);
}
inline void Remove(){if(stopEvent)SetEvent(stopEvent);if(worker.joinable())worker.join();
    if(stopEvent)CloseHandle(stopEvent);if(readyEvent)CloseHandle(readyEvent);stopEvent=readyEvent=nullptr;ready=false;Publish({},0);}
inline bool Install(Config requested={}){
    if(worker.joinable() || requested.right<0 || requested.top<0 || requested.fontPixels<10 || requested.fontPixels>48 || !requested.opacity || requested.opacity>255)return false;
    config=requested;stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);readyEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!stopEvent || !readyEvent){Remove();return false;}
    try{worker=std::thread(&Run);}catch(...){Remove();return false;}
    if(WaitForSingleObject(readyEvent,3000)!=WAIT_OBJECT_0 || !ready.load()){Remove();return false;}return true;
}
} // namespace sow::text_overlay
