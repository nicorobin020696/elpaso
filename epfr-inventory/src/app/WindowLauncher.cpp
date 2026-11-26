#include <cstdlib>

#include "Application.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif

void openAppWindow(const std::string& url) {
#ifdef _WIN32
    // Edge ships with Windows 10/11. "--app" gives a clean window without tabs or an address bar.
    std::string args = "--app=" + url + " --window-size=1360,860";
    HINSTANCE r = ShellExecuteA(nullptr, "open", "msedge", args.c_str(), nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    std::string cmd = "open '" + url + "' >/dev/null 2>&1 &";
    std::system(cmd.c_str());
#else
    std::string cmd = "xdg-open '" + url + "' >/dev/null 2>&1 &";
    std::system(cmd.c_str());
#endif
}
