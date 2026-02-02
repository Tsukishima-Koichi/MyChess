#pragma once
#include <windows.h>
#include <string>
#include <thread>
#include <atomic>

// 自定义消息
#define WM_ENGINE_MOVE (WM_USER + 1)

class StockfishEngine {
public:
    StockfishEngine();
    ~StockfishEngine();

    bool StartEngine(std::wstring path, HWND hWnd);
    void StopEngine();
    void SendCommand(const std::string& cmd);
    void Search(const std::string& fen, int moveTimeMs = 1000);

private:
    void ReadLoop();

    HANDLE g_hChildStd_IN_Rd;
    HANDLE g_hChildStd_IN_Wr;
    HANDLE g_hChildStd_OUT_Rd;
    HANDLE g_hChildStd_OUT_Wr;

    // [新增] 保存子进程句柄，以便 kill 掉它
    HANDLE hChildProcess;

    std::thread readerThread;
    std::atomic<bool> isRunning;
    HWND hMainWindow;
};