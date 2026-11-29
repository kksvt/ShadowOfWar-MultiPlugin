#pragma once
#include <Windows.h>
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>

namespace sow::console {
// Game threads never touch the console handle or CRT stdout lock. Only this
// worker can wait for QuickEdit/selection; producers drop output under pressure.
inline constexpr std::size_t capacity=256,lineSize=2048;
struct Line {std::array<char,lineSize> text{};DWORD size=0;};
inline std::array<Line,capacity> queue{};
inline std::mutex mutex;
inline std::condition_variable wake;
inline std::atomic<bool> accepting{false},stopping{false};
inline std::atomic<unsigned> dropped{0};
inline std::atomic<unsigned> totalDropped{0};
inline std::thread worker;
inline HANDLE output=INVALID_HANDLE_VALUE;
inline std::size_t head=0,tail=0,count=0;
inline void Drop() noexcept {dropped.fetch_add(1,std::memory_order_relaxed);totalDropped.fetch_add(1,std::memory_order_relaxed);}
inline bool TryWrite(const char* text) noexcept {
    if(!text || !accepting.load(std::memory_order_acquire))return false;
    std::unique_lock<std::mutex> lock(mutex,std::try_to_lock);
    if(!lock.owns_lock()){Drop();return false;}
    if(!accepting.load(std::memory_order_relaxed))return false;
    if(count==capacity){Drop();return false;}
    auto& line=queue[tail];line.size=static_cast<DWORD>(strnlen_s(text,lineSize-1));
    std::memcpy(line.text.data(),text,line.size);line.text[line.size]=0;
    tail=(tail+1)%capacity;++count;lock.unlock();wake.notify_one();return true;
}
inline void Write(const char* text) noexcept {(void)TryWrite(text);}
inline void Print(const char* format,...) noexcept {
    if(!accepting.load(std::memory_order_relaxed))return;
    char line[lineSize]{};va_list args;va_start(args,format);
    std::vsnprintf(line,sizeof(line),format,args);va_end(args);Write(line);
}
inline void Puts(const char* text) noexcept {Print("%s\n",text?text:"");}
inline void PutChar(int c) noexcept {const char text[]{static_cast<char>(c),0};Write(text);}
inline bool Emit(const char* text,DWORD size){
    std::array<char,lineSize*2> converted{};DWORD used=0;
    for(DWORD i=0;i<size;++i){if(text[i]=='\n' && (!i || text[i-1]!='\r'))converted[used++]='\r';converted[used++]=text[i];}
    DWORD offset=0;
    while(offset<used && !stopping.load(std::memory_order_acquire)){
        DWORD written=0;if(!WriteFile(output,converted.data()+offset,used-offset,&written,nullptr) || !written)return false;
        offset+=written;
    }
    return true;
}
inline void Run(){
    for(;;){
        Line line;
        {std::unique_lock<std::mutex> lock(mutex);wake.wait(lock,[]{return stopping.load() || count;});
            if(stopping.load())break;line=queue[head];head=(head+1)%capacity;--count;}
        // No queue or gameplay lock is held while the host might block output.
        if(!Emit(line.text.data(),line.size)){if(!stopping.load())accepting.store(false);break;}
        const auto lost=dropped.exchange(0);if(lost){char message[160]{};
            const int length=std::snprintf(message,sizeof(message),"[Console] dropped %u console messages while output was busy; gameplay continued\n",lost);
            if(!Emit(message,static_cast<DWORD>(length))){if(!stopping.load())accepting.store(false);break;}}
    }
}
inline bool Start(HANDLE handle){
    if(worker.joinable() || !handle || handle==INVALID_HANDLE_VALUE)return false;
    {std::lock_guard<std::mutex> lock(mutex);head=tail=count=0;}
    output=handle;dropped=0;totalDropped=0;stopping=false;
    try{worker=std::thread(&Run);}catch(...){output=INVALID_HANDLE_VALUE;return false;}
    accepting.store(true,std::memory_order_release);return true;
}
inline bool Install(){return Start(GetStdHandle(STD_OUTPUT_HANDLE));}
inline bool Remove(){
    accepting.store(false,std::memory_order_release);stopping.store(true,std::memory_order_release);wake.notify_all();
    if(worker.joinable()){
        // Cancellation can race the beginning of a synchronous host write, so
        // retry within a bounded shutdown interval. Never unload a live worker.
        bool ended=false;
        for(unsigned i=0;i<30;++i){CancelSynchronousIo(worker.native_handle());
            if(WaitForSingleObject(worker.native_handle(),50)==WAIT_OBJECT_0){ended=true;break;}}
        if(!ended)return false;worker.join();
    }
    {std::lock_guard<std::mutex> lock(mutex);head=tail=count=0;}
    output=INVALID_HANDLE_VALUE;return true;
}
} // namespace sow::console
