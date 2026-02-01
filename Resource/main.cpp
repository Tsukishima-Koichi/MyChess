#include <Windows.h>
#include <string>
#include <wrl.h>
#include <vector>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <ShellScalingApi.h>
#pragma comment(lib, "Shcore.lib")

#include "WebView2.h"
#include "../Header/Board.h"

using namespace Microsoft::WRL;
namespace fs = std::filesystem;

Board g_board;
ComPtr<ICoreWebView2Controller> webviewController;
ComPtr<ICoreWebView2> webview;

void SendMessageToWeb(const std::wstring& type, const std::string& data) {
    if (!webview) return;
    std::wstring wData(data.begin(), data.end());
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

void HandleWebMessage(const std::wstring& msg) {
    if (msg.find(L"MOVE:") == 0) {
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
    }
    else if (msg.find(L"GET_FEN") == 0) {
        SendMessageToWeb(L"UPDATE_FEN", g_board.getFen());
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_SIZE:
        if (webviewController != nullptr) {
            RECT bounds; GetClientRect(hWnd, &bounds);
            webviewController->put_Bounds(bounds);
        }
        break;
    case WM_DESTROY: PostQuitMessage(0); break;
    default: return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

int CALLBACK WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g_board.reset();

    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WndProc, 0, 0, hInstance, nullptr, nullptr, (HBRUSH)(COLOR_WINDOW + 1), nullptr, L"MyChessWindow", nullptr };
    RegisterClassEx(&wc);
    HWND hWnd = CreateWindow(L"MyChessWindow", L"MyChess - Lichess Style", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, 1200, 800, nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hWnd, nCmdShow);

    wchar_t buffer[MAX_PATH]; GetModuleFileName(NULL, buffer, MAX_PATH);
    fs::path exePath(buffer);
    fs::path htmlPath = exePath.parent_path() / "WebUI" / "index.html";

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
                        // [¹Ø¼üÐÞ¸´] ²¶»ñ hWnd£¬±ÜÃâ±àÒë´íÎó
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