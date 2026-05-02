#include <windows.h>
#include <stdexcept>

#include "platform/version_proxy/version_proxy.h"

namespace
{
    FARPROC pGetFileVersionInfoA = nullptr;
    FARPROC pGetFileVersionInfoByHandle = nullptr;
    FARPROC pGetFileVersionInfoExA = nullptr;
    FARPROC pGetFileVersionInfoExW = nullptr;
    FARPROC pGetFileVersionInfoSizeA = nullptr;
    FARPROC pGetFileVersionInfoSizeExA = nullptr;
    FARPROC pGetFileVersionInfoSizeExW = nullptr;
    FARPROC pGetFileVersionInfoSizeW = nullptr;
    FARPROC pGetFileVersionInfoW = nullptr;
    FARPROC pVerFindFileA = nullptr;
    FARPROC pVerFindFileW = nullptr;
    FARPROC pVerInstallFileA = nullptr;
    FARPROC pVerInstallFileW = nullptr;
    FARPROC pVerLanguageNameA = nullptr;
    FARPROC pVerLanguageNameW = nullptr;
    FARPROC pVerQueryValueA = nullptr;
    FARPROC pVerQueryValueW = nullptr;
} // namespace

namespace dp::platform::version_proxy
{
    void LoadOriginal()
    {
        wchar_t sys[MAX_PATH];
        const UINT n = GetSystemDirectoryW(sys, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) throw std::runtime_error("GetSystemDirectoryW failed");

        const std::wstring path = std::wstring(sys, n) + L"\\version.dll";
        const HMODULE h = LoadLibraryW(path.c_str());
        if (!h) throw std::runtime_error("Failed to load real version.dll from System32");

#define LOAD(name) p##name = GetProcAddress(h, #name)
        LOAD(GetFileVersionInfoA);
        LOAD(GetFileVersionInfoByHandle);
        LOAD(GetFileVersionInfoExA);
        LOAD(GetFileVersionInfoExW);
        LOAD(GetFileVersionInfoSizeA);
        LOAD(GetFileVersionInfoSizeExA);
        LOAD(GetFileVersionInfoSizeExW);
        LOAD(GetFileVersionInfoSizeW);
        LOAD(GetFileVersionInfoW);
        LOAD(VerFindFileA);
        LOAD(VerFindFileW);
        LOAD(VerInstallFileA);
        LOAD(VerInstallFileW);
        LOAD(VerLanguageNameA);
        LOAD(VerLanguageNameW);
        LOAD(VerQueryValueA);
        LOAD(VerQueryValueW);
#undef LOAD
    }
} // namespace dp::platform::version_proxy

extern "C" {
BOOL WINAPI GetFileVersionInfoA(LPCSTR f, DWORD h, DWORD len, LPVOID data)
{
    using Fn = BOOL (WINAPI*)(LPCSTR, DWORD, DWORD, LPVOID);
    return reinterpret_cast<Fn>(pGetFileVersionInfoA)(f, h, len, data);
}

BOOL WINAPI GetFileVersionInfoW(LPCWSTR f, DWORD h, DWORD len, LPVOID data)
{
    using Fn = BOOL (WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
    return reinterpret_cast<Fn>(pGetFileVersionInfoW)(f, h, len, data);
}

BOOL WINAPI GetFileVersionInfoExA(DWORD flg, LPCSTR f, DWORD h, DWORD len, LPVOID data)
{
    using Fn = BOOL (WINAPI*)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
    return reinterpret_cast<Fn>(pGetFileVersionInfoExA)(flg, f, h, len, data);
}

BOOL WINAPI GetFileVersionInfoExW(DWORD flg, LPCWSTR f, DWORD h, DWORD len, LPVOID data)
{
    using Fn = BOOL (WINAPI*)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
    return reinterpret_cast<Fn>(pGetFileVersionInfoExW)(flg, f, h, len, data);
}

DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR f, LPDWORD h)
{
    using Fn = DWORD (WINAPI*)(LPCSTR, LPDWORD);
    return reinterpret_cast<Fn>(pGetFileVersionInfoSizeA)(f, h);
}

DWORD WINAPI GetFileVersionInfoSizeW(LPCWSTR f, LPDWORD h)
{
    using Fn = DWORD (WINAPI*)(LPCWSTR, LPDWORD);
    return reinterpret_cast<Fn>(pGetFileVersionInfoSizeW)(f, h);
}

DWORD WINAPI GetFileVersionInfoSizeExA(DWORD flg, LPCSTR f, LPDWORD h)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPDWORD);
    return reinterpret_cast<Fn>(pGetFileVersionInfoSizeExA)(flg, f, h);
}

DWORD WINAPI GetFileVersionInfoSizeExW(DWORD flg, LPCWSTR f, LPDWORD h)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPDWORD);
    return reinterpret_cast<Fn>(pGetFileVersionInfoSizeExW)(flg, f, h);
}

BOOL WINAPI GetFileVersionInfoByHandle(int flg, HANDLE hFile, DWORD len, LPVOID data)
{
    using Fn = BOOL (WINAPI*)(int, HANDLE, DWORD, LPVOID);
    if (!pGetFileVersionInfoByHandle) return FALSE;
    return reinterpret_cast<Fn>(pGetFileVersionInfoByHandle)(flg, hFile, len, data);
}

DWORD WINAPI VerFindFileA(DWORD flg, LPCSTR fn, LPCSTR wd, LPCSTR ad,
                          LPSTR cd, PUINT cdLen, LPSTR dd, PUINT ddLen)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT, LPSTR, PUINT);
    return reinterpret_cast<Fn>(pVerFindFileA)(flg, fn, wd, ad, cd, cdLen, dd, ddLen);
}

DWORD WINAPI VerFindFileW(DWORD flg, LPCWSTR fn, LPCWSTR wd, LPCWSTR ad,
                          LPWSTR cd, PUINT cdLen, LPWSTR dd, PUINT ddLen)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
    return reinterpret_cast<Fn>(pVerFindFileW)(flg, fn, wd, ad, cd, cdLen, dd, ddLen);
}

DWORD WINAPI VerInstallFileA(DWORD flg, LPCSTR sf, LPCSTR df, LPCSTR sd, LPCSTR dd, LPCSTR cd,
                             LPSTR tmp, PUINT tmpLen)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT);
    return reinterpret_cast<Fn>(pVerInstallFileA)(flg, sf, df, sd, dd, cd, tmp, tmpLen);
}

DWORD WINAPI VerInstallFileW(DWORD flg, LPCWSTR sf, LPCWSTR df, LPCWSTR sd, LPCWSTR dd, LPCWSTR cd,
                             LPWSTR tmp, PUINT tmpLen)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT);
    return reinterpret_cast<Fn>(pVerInstallFileW)(flg, sf, df, sd, dd, cd, tmp, tmpLen);
}

DWORD WINAPI VerLanguageNameA(DWORD lang, LPSTR buf, DWORD len)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPSTR, DWORD);
    return reinterpret_cast<Fn>(pVerLanguageNameA)(lang, buf, len);
}

DWORD WINAPI VerLanguageNameW(DWORD lang, LPWSTR buf, DWORD len)
{
    using Fn = DWORD (WINAPI*)(DWORD, LPWSTR, DWORD);
    return reinterpret_cast<Fn>(pVerLanguageNameW)(lang, buf, len);
}

BOOL WINAPI VerQueryValueA(LPCVOID blk, LPCSTR sub, LPVOID* out, PUINT len)
{
    using Fn = BOOL (WINAPI*)(LPCVOID, LPCSTR, LPVOID*, PUINT);
    return reinterpret_cast<Fn>(pVerQueryValueA)(blk, sub, out, len);
}

BOOL WINAPI VerQueryValueW(LPCVOID blk, LPCWSTR sub, LPVOID* out, PUINT len)
{
    using Fn = BOOL (WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    return reinterpret_cast<Fn>(pVerQueryValueW)(blk, sub, out, len);
}
} // extern "C"
