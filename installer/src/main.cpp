#include <windows.h>
#include <commctrl.h>

#include <array>
#include <string>

#include "install.h"
#include "resource.h"

namespace
{
    std::string WideToUtf8(const std::wstring& w)
    {
        if (w.empty()) return {};
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                    nullptr, 0, nullptr, nullptr);
        std::string out(static_cast<size_t>(n), '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                            out.data(), n, nullptr, nullptr);
        return out;
    }

    std::wstring GetDlgText(const HWND hDlg, const int id, const int maxLen = 1024)
    {
        std::wstring buf(static_cast<size_t>(maxLen), L'\0');
        const UINT n = GetDlgItemTextW(hDlg, id, buf.data(), maxLen);
        buf.resize(n);
        return buf;
    }

    std::wstring TrimWs(const std::wstring& s)
    {
        auto isWs = [](const wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; };
        size_t a = 0, b = s.size();
        while (a < b && isWs(s[a])) ++a;
        while (b > a && isWs(s[b - 1])) --b;
        return s.substr(a, b - a);
    }

    void PopulateUdpCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_UDP_MODE);
        constexpr std::array<const wchar_t*, 5> items = {
            L"auto", L"quic", L"file", L"legacy", L"off",
        };
        for (auto* it : items)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
    }

    void PopulateSchemeCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_SCHEME);
        constexpr std::array<const wchar_t*, 2> items = {L"http", L"socks5"};
        for (auto* it : items)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));
        }
        SendMessageW(combo, CB_SETCURSEL, 0, 0);
    }

    struct PacketChoice
    {
        const wchar_t* label;
        dpi::PacketPreset preset;
    };

    constexpr std::array<PacketChoice, 4> kPacketChoices = {
        {
            {L"Built in QUIC", dpi::PacketPreset::Builtin},
            {L"QUIC google.com", dpi::PacketPreset::GoogleQuic},
            {L"QUIC dbankcloud.ru", dpi::PacketPreset::DbankQuic},
            {L"STUN", dpi::PacketPreset::Stun},
        }
    };

    void PopulatePacketCombo(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_PACKET);
        for (const auto& c : kPacketChoices)
        {
            SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c.label));
        }
        SendMessageW(combo, CB_SETCURSEL, 1, 0);
    }

    dpi::PacketPreset ReadPacketPreset(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_PACKET);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        if (sel < 0 || sel >= static_cast<int>(kPacketChoices.size()))
        {
            return dpi::PacketPreset::Builtin;
        }
        return kPacketChoices[sel].preset;
    }

    void RefreshDetected(const HWND hDlg)
    {
        const HWND list = GetDlgItem(hDlg, IDC_DETECTED);
        SendMessageW(list, LB_RESETCONTENT, 0, 0);
        const auto dirs = dpi::DetectAppDirs();
        if (dirs.empty())
        {
            SendMessageW(list, LB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(L"no Discord installations found"));
            SetDlgItemTextW(hDlg, IDC_STATUS,
                            L"No Discord installations found in %LocalAppData%");
            return;
        }
        for (const auto& d : dirs)
        {
            SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(d.c_str()));
        }
        std::wstring s = std::to_wstring(dirs.size()) + L" Discord install dir detected";
        if (const auto running = dpi::FindRunningDiscord(); !running.empty())
        {
            s += L"   Discord is running ";
            s += std::to_wstring(running.size());
            s += L" processes";
        }
        SetDlgItemTextW(hDlg, IDC_STATUS, s.c_str());
    }

    void SetProxyMode(const HWND hDlg, const int radioId)
    {
        CheckRadioButton(hDlg, IDC_RADIO_URL, IDC_RADIO_FIELDS, radioId);

        const BOOL urlOn = radioId == IDC_RADIO_URL;
        const BOOL fieldOn = !urlOn;
        EnableWindow(GetDlgItem(hDlg, IDC_PROXY_URL), urlOn);
        EnableWindow(GetDlgItem(hDlg, IDC_SCHEME), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_HOST), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_PORT), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_USER), fieldOn);
        EnableWindow(GetDlgItem(hDlg, IDC_PASS), fieldOn);
    }

    bool EnsureDiscordClosed(const HWND hDlg, const wchar_t* action)
    {
        const auto procs = dpi::FindRunningDiscord();
        if (procs.empty()) return true;

        std::wstring listing;
        for (const auto& p : procs)
        {
            listing += L"   ";
            listing += p.name;
            listing += L" (PID ";
            listing += std::to_wstring(p.pid);
            listing += L")\n";
        }

        std::wstring msg = L"Discord running:\n\n";
        msg += listing;
        msg += L"\nClose it before ";
        msg += action;
        msg += L"Yes to force close Discord to continue\n";
        msg += L"Cancel to abort";

        const int choice = MessageBoxW(hDlg, msg.c_str(), L"Discord Proxy Installer",
                                 MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON1);
        if (choice == IDCANCEL) return false;
        if (choice == IDYES)
        {
            if (!dpi::ForceCloseDiscord())
            {
                MessageBoxW(hDlg,
                            L"Discord is still running\n"
                            L"Close it manually",
                            L"Discord Proxy Installer", MB_OK | MB_ICONERROR);
                return false;
            }
        }
        return true;
    }

    std::wstring BuildUrlFromFields(const HWND hDlg)
    {
        const HWND combo = GetDlgItem(hDlg, IDC_SCHEME);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        wchar_t scheme[32]{};
        if (sel >= 0)
        {
            SendMessageW(combo, CB_GETLBTEXT, sel, reinterpret_cast<LPARAM>(scheme));
        }
        else
        {
            wcscpy_s(scheme, L"http");
        }

        const std::wstring host = TrimWs(GetDlgText(hDlg, IDC_HOST, 256));
        const std::wstring port = TrimWs(GetDlgText(hDlg, IDC_PORT, 8));
        const std::wstring user = TrimWs(GetDlgText(hDlg, IDC_USER, 256));
        const std::wstring pass = GetDlgText(hDlg, IDC_PASS, 256);

        if (host.empty() || port.empty()) return {};

        std::wstring url = scheme;
        url += L"://";
        if (!user.empty())
        {
            url += user;
            url += L":";
            url += pass;
            url += L"@";
        }
        url += host;
        url += L":";
        url += port;
        return url;
    }

    dpi::Settings ReadSettings(const HWND hDlg)
    {
        dpi::Settings s;

        const bool urlMode = IsDlgButtonChecked(hDlg, IDC_RADIO_URL) == BST_CHECKED;
        const std::wstring fromUrl = TrimWs(GetDlgText(hDlg, IDC_PROXY_URL));
        const std::wstring fromFields = BuildUrlFromFields(hDlg);
        std::wstring chosen;
        if (urlMode)
        {
            chosen = !fromUrl.empty() ? fromUrl : fromFields;
        }
        else
        {
            chosen = !fromFields.empty() ? fromFields : fromUrl;
        }
        s.proxyUrl = WideToUtf8(chosen);

        const HWND combo = GetDlgItem(hDlg, IDC_UDP_MODE);
        const int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        wchar_t mode[32]{};
        if (sel >= 0) SendMessageW(combo, CB_GETLBTEXT, sel, reinterpret_cast<LPARAM>(mode));
        s.udpMode = WideToUtf8(mode);
        if (s.udpMode.empty()) s.udpMode = "auto";

        const int v = _wtoi(GetDlgText(hDlg, IDC_RESEND, 16).c_str());
        s.resendIntervalSec = (v < 0) ? 0u : static_cast<uint32_t>(v);

        s.packet = ReadPacketPreset(hDlg);
        s.verboseLog = (IsDlgButtonChecked(hDlg, IDC_VERBOSE_LOG) == BST_CHECKED);

        return s;
    }

    void DoInstall(const HWND hDlg)
    {
        if (!EnsureDiscordClosed(hDlg, L"installing")) return;
        const auto r = dpi::Install(ReadSettings(hDlg));
        SetDlgItemTextW(hDlg, IDC_STATUS, r.summary.c_str());
        const UINT icon = r.failed ? MB_ICONWARNING : MB_ICONINFORMATION;
        MessageBoxW(hDlg, r.summary.c_str(), L"Discord Proxy Installer", MB_OK | icon);
        RefreshDetected(hDlg);
    }

    void DoUninstall(const HWND hDlg)
    {
        if (!EnsureDiscordClosed(hDlg, L"uninstalling")) return;
        const auto r = dpi::Uninstall();
        SetDlgItemTextW(hDlg, IDC_STATUS, r.summary.c_str());
        const UINT icon = r.failed ? MB_ICONWARNING : MB_ICONINFORMATION;
        MessageBoxW(hDlg, r.summary.c_str(), L"Discord Proxy Installer", MB_OK | icon);
        RefreshDetected(hDlg);
    }

    INT_PTR CALLBACK DlgProc(const HWND hDlg, const UINT msg, const WPARAM wp, LPARAM /*lp*/)
    {
        switch (msg)
        {
        case WM_INITDIALOG:
            PopulateUdpCombo(hDlg);
            PopulateSchemeCombo(hDlg);
            PopulatePacketCombo(hDlg);
            SetDlgItemTextW(hDlg, IDC_RESEND, L"0");
            SetProxyMode(hDlg, IDC_RADIO_FIELDS);
            RefreshDetected(hDlg);
            return TRUE;

        case WM_COMMAND:
            switch (LOWORD(wp))
            {
            case IDC_RADIO_URL:
                if (HIWORD(wp) == BN_CLICKED) SetProxyMode(hDlg, IDC_RADIO_URL);
                return TRUE;
            case IDC_RADIO_FIELDS:
                if (HIWORD(wp) == BN_CLICKED) SetProxyMode(hDlg, IDC_RADIO_FIELDS);
                return TRUE;

            case IDC_INSTALL: DoInstall(hDlg);
                return TRUE;
            case IDC_UNINSTALL: DoUninstall(hDlg);
                return TRUE;
            case IDC_REFRESH: RefreshDetected(hDlg);
                return TRUE;
            case IDCANCEL: EndDialog(hDlg, 0);
                return TRUE;
            default: break;
            }
            break;

        case WM_CLOSE:
            EndDialog(hDlg, 0);
            return TRUE;

        default: break;
        }
        return FALSE;
    }
} // namespace

int APIENTRY wWinMain(const HINSTANCE hInstance, HINSTANCE, LPWSTR, int)
{
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);
    DialogBoxParamW(hInstance, MAKEINTRESOURCEW(IDD_MAIN), nullptr, DlgProc, 0);
    return 0;
}
