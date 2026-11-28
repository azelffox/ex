#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <wchar.h>
#include <stdio.h>
#include <ctime>
#include <string>
#include <vector>

struct ProcessInfo
{
	DWORD pid;
	DWORD parentPid;
	std::wstring name;
};

static std::vector<ProcessInfo> EnumerateProcesses()
{
	std::vector<ProcessInfo> result;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap != INVALID_HANDLE_VALUE)
	{
		PROCESSENTRY32W pe;
		pe.dwSize = sizeof(PROCESSENTRY32W);
		if (Process32FirstW(snap, &pe))
		{
			do
			{
				ProcessInfo info;
				info.pid = pe.th32ProcessID;
				info.parentPid = pe.th32ParentProcessID;
				info.name = std::wstring(pe.szExeFile);
				result.push_back(info);
			} while (Process32NextW(snap, &pe));
		}
		CloseHandle(snap);
	}
	return result;
}

static int IndexOfPid(const std::vector<ProcessInfo>& all, DWORD targetId)
{
	for (size_t i = 0; i < all.size(); ++i)
	{
		if (all[i].pid == targetId)
		{
			return (int)i;
		}
	}
	return -1;
}

static std::wstring NameOfPid(const std::vector<ProcessInfo>& all, DWORD targetId)
{
	int idx = IndexOfPid(all, targetId);
	if (idx < 0)
	{
		return std::wstring();
	}
	return all[(size_t)idx].name;
}

static std::wstring ProcessNameFor(DWORD targetId)
{
	std::vector<ProcessInfo> all = EnumerateProcesses();
	std::wstring name = NameOfPid(all, targetId);
	if (name.empty())
	{
		name = L"unknown";
	}
	return name;
}

static std::wstring ParentNameOf(const std::vector<ProcessInfo>& all, DWORD targetId)
{
	int idx = IndexOfPid(all, targetId);
	if (idx < 0)
	{
		return std::wstring();
	}
	return NameOfPid(all, all[(size_t)idx].parentPid);
}

static bool CaseInsensitiveEqual(const std::wstring& a, const std::wstring& b)
{
	if (a.size() != b.size())
	{
		return false;
	}
	for (size_t i = 0; i < a.size(); ++i)
	{
		wchar_t ca = a[i];
		wchar_t cb = b[i];
		if (ca >= L'a' && ca <= L'z') ca = ca - 32;
		if (cb >= L'a' && cb <= L'z') cb = cb - 32;
		if (ca != cb)
		{
			return false;
		}
	}
	return true;
}

static bool IsPreferredName(const std::wstring& name)
{
	const wchar_t* pref[] = {
		L"msedge.exe", L"chrome.exe", L"notepad.exe", L"firefox.exe",
		L"opera.exe", L"brave.exe", L"vivaldi.exe", L"explorer.exe",
		L"winword.exe", L"excel.exe", L"powerpnt.exe", L"outlook.exe",
		L"onenote.exe", L"teams.exe", L"code.exe", L"spotify.exe",
		L"discord.exe", L"slack.exe", L"zoom.exe", L"youtube.exe",
		L"notepad++.exe", L"sublime_text.exe"
	};
	for (size_t i = 0; i < _countof(pref); ++i)
	{
		if (CaseInsensitiveEqual(name, std::wstring(pref[i])))
		{
			return true;
		}
	}
	return false;
}

static std::wstring LogPath()
{
	wchar_t tmp[MAX_PATH];
	DWORD n = GetTempPathW(MAX_PATH, tmp);
	if (n == 0 || n > (DWORD)MAX_PATH)
	{
		wcscpy_s(tmp, L"C:\\");
	}
	return std::wstring(tmp) + L"ex_transparent.log";
}

static void WriteLog(const std::wstring& message)
{
	FILE* f = _wfopen(LogPath().c_str(), L"a, ccs=UTF-8");
	if (f)
	{
		fwprintf(f, L"[pid=%u tick=%u] %ls\n",
			(unsigned int)GetCurrentProcessId(), (unsigned int)GetTickCount(),
			message.c_str());
		fclose(f);
	}
}

static void PrintNotice(const std::wstring& message)
{
	wprintf(L"%ls\n", message.c_str());
	MessageBeep(MB_ICONINFORMATION);
}

static void ShowToast(const std::wstring& title, const std::wstring& body)
{
	WNDCLASSEXW wc;
	ZeroMemory(&wc, sizeof(WNDCLASSEXW));
	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.lpfnWndProc = DefWindowProcW;
	wc.hInstance = GetModuleHandleW(NULL);
	wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszClassName = L"ExInjectionSink";
	RegisterClassExW(&wc);

	HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"ex", 0,
		0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);

	NOTIFYICONDATAW nid;
	ZeroMemory(&nid, sizeof(NOTIFYICONDATAW));
	nid.cbSize = sizeof(NOTIFYICONDATAW);
	nid.hWnd = hwnd;
	nid.uID = 1;
	nid.uFlags = NIF_ICON | NIF_INFO | NIF_TIP;
	nid.hIcon = LoadIconW(NULL, IDI_INFORMATION);
	nid.dwInfoFlags = NIIF_INFO;
	lstrcpynW(nid.szInfoTitle, title.c_str(), _countof(nid.szInfoTitle));
	lstrcpynW(nid.szInfo, body.c_str(), _countof(nid.szInfo));
	lstrcpynW(nid.szTip, body.c_str(), _countof(nid.szTip));

	Shell_NotifyIconW(NIM_ADD, &nid);
	nid.uFlags = NIF_INFO;
	Shell_NotifyIconW(NIM_MODIFY, &nid);

	MSG msg;
	DWORD stop = GetTickCount() + 8000;
	while (GetTickCount() < stop)
	{
		while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		Sleep(50);
	}
	Shell_NotifyIconW(NIM_DELETE, &nid);
	DestroyWindow(hwnd);
	UnregisterClassW(wc.lpszClassName, wc.hInstance);
}
