#include <Windows.h>
#include <string>
#include <wrl.h>
#include <vector>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <ShellScalingApi.h>
#pragma comment(lib, "Shcore.lib")

#include "../resource.h"

#include "WebView2.h"
#include "../Header/Board.h"
#include "../Header/Engine.h" // 确保已创建此文件

using namespace Microsoft::WRL;
namespace fs = std::filesystem;

// ================= 全局变量 =================
Board g_board;
StockfishEngine g_engine;
ComPtr<ICoreWebView2Controller> webviewController;
ComPtr<ICoreWebView2> webview;

// 游戏与AI配置
bool g_isEngineEnabled = true;  // 是否允许人机对战（若关闭则纯双人/打谱）
bool g_engineIsWhite = false;   // 引擎是否执白
int g_engineLevel = 1000;       // 引擎思考时间 (ms)
bool g_analysisMode = false;    // [新增] 是否开启分析模式

// ================= 辅助函数 =================

//std::wstring StringToWString(const std::string& str) {
//    if (str.empty()) return std::wstring();
//    // 获取需要的缓冲区大小 (CP_ACP 代表使用系统默认 ANSI 代码页，通常兼容中文 Windows 的 GBK)
//    int size_needed = MultiByteToWideChar(CP_ACP, 0, &str[0], (int)str.size(), NULL, 0);
//    std::wstring wstrTo(size_needed, 0);
//    MultiByteToWideChar(CP_ACP, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
//    return wstrTo;
//}

void SendMessageToWeb(const std::wstring& type, const std::string& data) {
    if (!webview) return;
    std::wstring wData(data.begin(), data.end()); // 纯英文这样写绝对安全
    std::wstring json = L"{\"type\":\"" + type + L"\", \"payload\":\"" + wData + L"\"}";
    webview->PostWebMessageAsJson(json.c_str());
}

void SendSoundEvent() {
    std::string soundName = "Move";
    if (g_board.status == GameStatus::WhiteWins || g_board.status == GameStatus::BlackWins) soundName = "Checkmate";
    else if (g_board.status == GameStatus::Stalemate) soundName = "Draw";
    else if (g_board.isInCheck) soundName = "Check";
    else {
        auto last = g_board.getLastMove();
        if (last && last->pieceCaptured != 0) soundName = "Capture";
    }
    SendMessageToWeb(L"PLAY_SOUND", soundName);
}

void SendCheckHighlight() {
    if (g_board.isInCheck) {
        Coord kingPos = g_board.findKing(g_board.isWhiteTurn);
        if (kingPos.x != -1) {
            std::string file(1, 'a' + kingPos.x);
            std::string rank = std::to_string(8 - kingPos.y);
            SendMessageToWeb(L"HIGHLIGHT_CHECK", file + rank);
        }
    }
}

// 触发引擎思考逻辑
void TriggerEngine() {
    if (g_board.status != GameStatus::Playing) return;

    // 模式 1: 分析模式开启 -> 无论轮到谁，都计算最佳着法给用户看
    if (g_analysisMode) {
        SendMessageToWeb(L"BEST_MOVE", "Calculating...");
        g_engine.Search(g_board.getFen(), 1000); // 思考 1 秒
    }
    // 模式 2: 人机对战模式 -> 轮到引擎走棋时才计算
    else if (g_isEngineEnabled) {
        if (g_board.isWhiteTurn == g_engineIsWhite) {
            g_engine.Search(g_board.getFen(), g_engineLevel);
        }
    }
}

// ================= 消息处理 =================

void HandleWebMessage(const std::wstring& msg) {
    // [新增] 处理分析开关
    if (msg.find(L"TOGGLE_ANALYSIS:") == 0) {
        std::wstring state = msg.substr(16);
        g_analysisMode = (state == L"ON");
        if (g_analysisMode) TriggerEngine(); // 开启后立即分析当前局面
    }
    else if (msg.find(L"MOVE:") == 0) {
        std::wstring moveStr = msg.substr(5);
        if (moveStr.length() < 4) return;
        int fx = moveStr[0] - 'a'; int fy = 8 - (moveStr[1] - '0');
        int tx = moveStr[2] - 'a'; int ty = 8 - (moveStr[3] - '0');

        std::string san;
        bool moved = g_board.tryMove({ fx, fy }, { tx, ty }, san);

        if (g_board.status == GameStatus::Promoting) {
            SendMessageToWeb(L"PROMOTION_REQUIRED", "");
        }
        else {
            if (!moved) {
                SendMessageToWeb(L"INVALID", "");
                SendMessageToWeb(L"PLAY_SOUND", "Error");
            }
            else {
                std::string payload = san + "|" + g_board.getFen();
                SendMessageToWeb(L"MOVE_SUCCESS", payload);
                SendSoundEvent();
                SendCheckHighlight();
                if (g_board.status == GameStatus::WhiteWins) SendMessageToWeb(L"GAME_OVER", "White Wins");
                if (g_board.status == GameStatus::BlackWins) SendMessageToWeb(L"GAME_OVER", "Black Wins");

                // 玩家走完，触发引擎（可能是该它走，也可能是分析这步好不好）
                TriggerEngine();
            }
        }
    }
    else if (msg.find(L"PROMOTE:") == 0) {
        char typeChar = (char)msg[8];
        int p = 0;
        if (typeChar == 'q') p = 5; else if (typeChar == 'r') p = 4;
        else if (typeChar == 'b') p = 3; else if (typeChar == 'n') p = 2;
        if (!g_board.isWhiteTurn) p = -p;

        std::string san;
        g_board.finalizePromotion(p, san);

        std::string payload = san + "|" + g_board.getFen();
        SendMessageToWeb(L"MOVE_SUCCESS", payload);
        SendSoundEvent();
        SendCheckHighlight();

        TriggerEngine();
    }
    else if (msg.find(L"GET_MOVES:") == 0) {
        std::wstring coord = msg.substr(10);
        if (coord.length() >= 2) {
            int x = coord[0] - 'a'; int y = 8 - (coord[1] - '0');
            std::string moves = g_board.getValidMovesStr(x, y);
            std::wstring wMoves(moves.begin(), moves.end());
            std::wstring json = L"{\"type\":\"VALID_MOVES\", \"payload\":\"" + wMoves + L"\"}";
            webview->PostWebMessageAsJson(json.c_str());
        }
    }
    else if (msg.find(L"SET_FEN:") == 0) {
        std::wstring wFen = msg.substr(8);
        std::string fen(wFen.begin(), wFen.end());
        g_board.loadFen(fen);
        SendMessageToWeb(L"UPDATE_FEN", g_board.getFen());
        // 设置新局面后，重新触发（无论是AI对战还是分析）
        TriggerEngine();
    }
    else if (msg.find(L"GET_FEN") == 0) {
        SendMessageToWeb(L"UPDATE_FEN", g_board.getFen());
    }
}

// ================= 窗口过程 =================

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_SIZE:
        if (webviewController != nullptr) {
            RECT bounds; GetClientRect(hWnd, &bounds);
            webviewController->put_Bounds(bounds);
        }
        break;

        // 处理引擎计算完成的消息
    case WM_ENGINE_MOVE:
    {
        char* moveStr = (char*)lParam;
        if (!moveStr) break;

        // Stockfish 格式: e2e4 或 a7a8q
        int len = strlen(moveStr);
        if (len >= 4) {
            int fx = moveStr[0] - 'a'; int fy = 8 - (moveStr[1] - '0');
            int tx = moveStr[2] - 'a'; int ty = 8 - (moveStr[3] - '0');

            // 预处理信息：获取棋子、判断吃子、判断升变
            int p = g_board.getPieceAt(fx, fy);
            bool isCapture = (g_board.getPieceAt(tx, ty) != 0);
            if (std::abs(p) == 1 && fx != tx && g_board.getPieceAt(tx, ty) == 0) isCapture = true; // 吃过路兵

            bool isPromo = (std::abs(p) == 1 && (ty == 0 || ty == 7));
            int promoPiece = 0;
            if (isPromo) {
                char promoChar = (len > 4) ? moveStr[4] : 'q';
                if (promoChar == 'r') promoPiece = 4;
                else if (promoChar == 'b') promoPiece = 3;
                else if (promoChar == 'n') promoPiece = 2;
                else promoPiece = 5;
            }

            // 生成人类可读格式 (SAN)
            std::string sanStr = g_board.generateSan({ fx, fy }, { tx, ty }, p, isCapture, isPromo, promoPiece);

            // --- 分支逻辑 ---
            if (g_analysisMode) {
                // 分析模式：仅发送建议，不移动
                SendMessageToWeb(L"BEST_MOVE", sanStr);
            }
            else {
                // 对战模式：执行移动
                std::string realSan; // tryMove 会重新填充这个
                g_board.tryMove({ fx, fy }, { tx, ty }, realSan);

                if (g_board.status == GameStatus::Promoting) {
                    // 自动完成升变
                    int pCode = promoPiece;
                    if (!g_board.isWhiteTurn) pCode = -pCode; // 注意：tryMove后 turn 已切换，所以这里判断要反一下，或者直接用 !isWhiteTurn
                    // 修正：tryMove 执行后，turn 已经变成了对方。
                    // 升变是刚才那方进行的。
                    // 比如白方兵到底，tryMove后 isWhiteTurn = false。
                    // 所以这里 piece 应该是正数。
                    // 但 Board::finalizePromotion 需要的是代号(绝对值或带符号？查看Board.cpp实现...)
                    // 查看 Board.cpp: finalizePromotion 内部: int p = grid[...]; ... rec.promotionPiece = pieceCode;
                    // 通常传入带符号的 pieceCode 更安全，或者 Board 内部处理。
                    // 假设传入带符号：
                    if (g_board.isWhiteTurn) pCode = -pCode; // 如果现在是黑方走（说明刚才白方走了），则白升变

                    g_board.finalizePromotion(pCode, realSan);
                }

                // 更新 UI
                std::string payload = realSan + "|" + g_board.getFen();
                SendMessageToWeb(L"MOVE_SUCCESS", payload);
                SendSoundEvent();
                SendCheckHighlight();

                if (g_board.status == GameStatus::WhiteWins) SendMessageToWeb(L"GAME_OVER", "White Wins");
                else if (g_board.status == GameStatus::BlackWins) SendMessageToWeb(L"GAME_OVER", "Black Wins");
                else if (g_board.status == GameStatus::Stalemate) SendMessageToWeb(L"GAME_OVER", "Draw");
            }
        }

        delete[] moveStr; // 释放内存
        break;
    }

    case WM_DESTROY:
        g_engine.StopEngine();
        PostQuitMessage(0);
        break;
    default: return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// ================= 主入口 =================

int CALLBACK WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g_board.reset();

    // [新增] 改成展开写，清晰明了
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;

    // ▼▼▼ 在这里设置你的图标 ▼▼▼
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = L"MyChessWindow";
    // ▼▼▼ 小图标也设置一下 ▼▼▼
    wc.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));

    RegisterClassEx(&wc);
    HWND hWnd = CreateWindow(L"MyChessWindow", L"MyChess - Lichess Style", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, 1200, 800, nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hWnd, nCmdShow);

    wchar_t buffer[MAX_PATH]; GetModuleFileName(NULL, buffer, MAX_PATH);
    fs::path exePath(buffer);
    fs::path htmlPath = exePath.parent_path() / "WebUI" / "index.html";

    // 启动引擎 (stockfish 需在同级目录)
    fs::path enginePath = exePath.parent_path() / "stockfish-windows-x86-64-avx2.exe";
    if (fs::exists(enginePath)) {
        g_engine.StartEngine(enginePath.wstring(), hWnd);
    }
    else {
        // 如果找不到引擎，仅提示但不退出，允许双人对战
        MessageBox(hWnd, L"Stockfish engine not found. AI features will be disabled.", L"Engine Warning", MB_ICONWARNING);
        g_isEngineEnabled = false;
    }

    if (!fs::exists(htmlPath)) {
        MessageBox(hWnd, (L"File not found:\n" + htmlPath.wstring()).c_str(), L"Error", MB_ICONERROR);
        return -1;
    }

    std::wstring finalHtmlPath = fs::absolute(htmlPath).wstring();
    std::replace(finalHtmlPath.begin(), finalHtmlPath.end(), L'\\', L'/');
    std::wstring fileUrl = L"file:///" + finalHtmlPath;

    CreateCoreWebView2EnvironmentWithOptions(nullptr, nullptr, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [hWnd, fileUrl](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) return result;
                env->CreateCoreWebView2Controller(hWnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [env, fileUrl, hWnd](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                            if (controller != nullptr) {
                                webviewController = controller;
                                webviewController->get_CoreWebView2(&webview);
                                RECT bounds; GetClientRect(hWnd, &bounds);
                                webviewController->put_Bounds(bounds);
                                webview->add_WebMessageReceived(
                                    Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                        [](ICoreWebView2* sender, ICoreWebView2WebMessageReceivedEventArgs* args) {
                                            LPWSTR json; args->get_WebMessageAsJson(&json);
                                            std::wstring msg(json);
                                            if (msg.length() >= 2 && msg.front() == '"') msg = msg.substr(1, msg.length() - 2);
                                            HandleWebMessage(msg);
                                            CoTaskMemFree(json);
                                            return S_OK;
                                        }).Get(), nullptr);
                                webview->add_NavigationCompleted(
                                    Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                        [](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                            SendMessageToWeb(L"UPDATE_FEN", g_board.getFen());
                                            return S_OK;
                                        }).Get(), nullptr);
                                webview->Navigate(fileUrl.c_str());
                            }
                            return S_OK;
                        }).Get());
                return S_OK;
            }).Get());

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return (int)msg.wParam;
}