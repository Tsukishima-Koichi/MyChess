#include "../Header/Engine.h"
#include <iostream>
#include <vector>

StockfishEngine::StockfishEngine()
    : g_hChildStd_IN_Rd(NULL), g_hChildStd_IN_Wr(NULL),
    g_hChildStd_OUT_Rd(NULL), g_hChildStd_OUT_Wr(NULL),
    hChildProcess(NULL), // [新增] 初始化为空
    isRunning(false), hMainWindow(NULL) {
}

StockfishEngine::~StockfishEngine() {
    StopEngine();
}

bool StockfishEngine::StartEngine(std::wstring path, HWND hWnd) {
    hMainWindow = hWnd;
    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;

    if (!CreatePipe(&g_hChildStd_OUT_Rd, &g_hChildStd_OUT_Wr, &saAttr, 0)) return false;
    if (!SetHandleInformation(g_hChildStd_OUT_Rd, HANDLE_FLAG_INHERIT, 0)) return false;
    if (!CreatePipe(&g_hChildStd_IN_Rd, &g_hChildStd_IN_Wr, &saAttr, 0)) return false;
    if (!SetHandleInformation(g_hChildStd_IN_Wr, HANDLE_FLAG_INHERIT, 0)) return false;

    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.hStdError = g_hChildStd_OUT_Wr;
    si.hStdOutput = g_hChildStd_OUT_Wr;
    si.hStdInput = g_hChildStd_IN_Rd;
    si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    std::vector<wchar_t> cmdLine(path.begin(), path.end());
    cmdLine.push_back(0);

    if (!CreateProcess(NULL, cmdLine.data(), NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        return false;
    }

    // [关键修改] 保存进程句柄，不要关闭它！
    hChildProcess = pi.hProcess;

    CloseHandle(pi.hThread); // 线程句柄没用，可以关
    CloseHandle(g_hChildStd_OUT_Wr);
    CloseHandle(g_hChildStd_IN_Rd);

    isRunning = true;
    readerThread = std::thread(&StockfishEngine::ReadLoop, this);

    SendCommand("uci");
    SendCommand("isready");
    SendCommand("ucinewgame");

    return true;
}

void StockfishEngine::StopEngine() {
    // 防止重复调用
    if (!isRunning && !readerThread.joinable()) return;

    isRunning = false;

    // 1. 先尝试礼貌退出
    SendCommand("quit");

    // 2. [关键] 强制杀掉 Stockfish 进程
    // 只要进程一死，管道就会断开，ReadFile 就会立刻返回错误，从而解开死锁
    if (hChildProcess) {
        WaitForSingleObject(hChildProcess, 100); // 给它 100ms 自己死
        TerminateProcess(hChildProcess, 0);      // 不死就强制杀
        CloseHandle(hChildProcess);
        hChildProcess = NULL;
    }

    // 3. 此时 ReadLoop 肯定已经结束了，可以安全 join
    if (readerThread.joinable()) readerThread.join();

    // 4. 清理管道句柄
    if (g_hChildStd_IN_Wr) { CloseHandle(g_hChildStd_IN_Wr); g_hChildStd_IN_Wr = NULL; }
    if (g_hChildStd_OUT_Rd) { CloseHandle(g_hChildStd_OUT_Rd); g_hChildStd_OUT_Rd = NULL; }
}

void StockfishEngine::SendCommand(const std::string& cmd) {
    if (!g_hChildStd_IN_Wr) return;
    DWORD dwWritten;
    std::string fullCmd = cmd + "\n";
    WriteFile(g_hChildStd_IN_Wr, fullCmd.c_str(), fullCmd.length(), &dwWritten, NULL);
}

void StockfishEngine::Search(const std::string& fen, int moveTimeMs) {
    SendCommand("position fen " + fen);
    SendCommand("go movetime " + std::to_string(moveTimeMs));
}

void StockfishEngine::ReadLoop() {
    DWORD dwRead;
    CHAR chBuf[4096];
    std::string buffer = "";

    while (isRunning) {
        // 当 Stockfish 进程被杀死时，ReadFile 会返回 FALSE (ERROR_BROKEN_PIPE)，循环就会退出
        if (!ReadFile(g_hChildStd_OUT_Rd, chBuf, 4096, &dwRead, NULL) || dwRead == 0) break;

        buffer.append(chBuf, dwRead);
        size_t pos = 0;
        while ((pos = buffer.find('\n')) != std::string::npos) {
            std::string line = buffer.substr(0, pos);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            buffer.erase(0, pos + 1);

            if (line.find("bestmove") == 0) {
                size_t firstSpace = line.find(' ');
                if (firstSpace != std::string::npos) {
                    size_t secondSpace = line.find(' ', firstSpace + 1);
                    std::string moveStr;
                    if (secondSpace == std::string::npos)
                        moveStr = line.substr(firstSpace + 1);
                    else
                        moveStr = line.substr(firstSpace + 1, secondSpace - firstSpace - 1);

                    if (!moveStr.empty()) {
                        char* moveData = new char[moveStr.length() + 1];
                        strcpy_s(moveData, moveStr.length() + 1, moveStr.c_str());
                        PostMessage(hMainWindow, WM_ENGINE_MOVE, 0, (LPARAM)moveData);
                    }
                }
            }
        }
    }
}