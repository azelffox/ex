#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WINVER
#define WINVER 0x0600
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
#include <utility>

#ifndef PROC_THREAD_ATTRIBUTE_PARENT_PROCESS
#define PROC_THREAD_ATTRIBUTE_PARENT_PROCESS 0x00020000
#endif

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
	wc.lpszClassName = L"ExTransparentSink";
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

static bool SpawnSelfAsChildOf(DWORD parentPid)
{
	HANDLE hParent = OpenProcess(PROCESS_CREATE_PROCESS, FALSE, parentPid);
	if (!hParent)
	{
		return false;
	}
	wchar_t selfPath[MAX_PATH];
	DWORD len = GetModuleFileNameW(NULL, selfPath, MAX_PATH);
	if (len == 0 || len >= (DWORD)MAX_PATH)
	{
		CloseHandle(hParent);
		return false;
	}
	std::wstring cmd = std::wstring(L"\"") + selfPath + L"\" --child " + std::to_wstring(parentPid);

	SIZE_T listSize = 0;
	InitializeProcThreadAttributeList(NULL, 1, 0, &listSize);
	LPPROC_THREAD_ATTRIBUTE_LIST attrList =
		static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(HeapAlloc(GetProcessHeap(), 0, listSize));
	if (!attrList)
	{
		CloseHandle(hParent);
		return false;
	}
	if (!InitializeProcThreadAttributeList(attrList, 1, 0, &listSize))
	{
		HeapFree(GetProcessHeap(), 0, attrList);
		CloseHandle(hParent);
		return false;
	}
	if (!UpdateProcThreadAttribute(attrList, 0, PROC_THREAD_ATTRIBUTE_PARENT_PROCESS,
			&hParent, sizeof(HANDLE), NULL, NULL))
	{
		DeleteProcThreadAttributeList(attrList);
		HeapFree(GetProcessHeap(), 0, attrList);
		CloseHandle(hParent);
		return false;
	}

	STARTUPINFOEXW si;
	ZeroMemory(&si, sizeof(STARTUPINFOEXW));
	si.StartupInfo.cb = sizeof(STARTUPINFOEXW);
	si.lpAttributeList = attrList;
	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	BOOL ok = CreateProcessW(NULL, &cmd[0], NULL, NULL, FALSE,
		EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW, NULL, NULL,
		&si.StartupInfo, &pi);

	DeleteProcThreadAttributeList(attrList);
	HeapFree(GetProcessHeap(), 0, attrList);
	CloseHandle(hParent);
	if (ok)
	{
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}
	return false;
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

static bool TryRandomSpawn(std::vector<DWORD> pool, DWORD& outChosen)
{
	while (!pool.empty())
	{
		size_t idx = size_t(rand() % pool.size());
		DWORD guess = pool[idx];
		pool.erase(pool.begin() + ptrdiff_t(idx));
		if (SpawnSelfAsChildOf(guess))
		{
			outChosen = guess;
			return true;
		}
	}
	return false;
}


int wmain(int argc, wchar_t** argv)
{
	srand((unsigned)(time(NULL) ^ GetTickCount()));
	bool childMode = false;
	DWORD hostPid = 0;
	for (int i = 1; i < argc; ++i)
	{
		if (wcscmp(argv[i], L"--child") == 0 && i + 1 < argc)
		{
			childMode = true;
			hostPid = (DWORD)wcstoul(argv[i + 1], NULL, 10);
			++i;
		}
	}

	if (childMode)
	{
		std::wstring parentName = ProcessNameFor(hostPid);
		std::wstring line = L"I am running as a child subprocess of ";
		line += parentName;
		line += L" (PID " + std::to_wstring(hostPid) + L").";
		WriteLog(line);
		PrintNotice(line);
		ShowToast(L"ex - fully transparent", line);
		return 0;
	}

	std::vector<ProcessInfo> all = EnumerateProcesses();
	std::vector<DWORD> rootPreferred;
	std::vector<DWORD> preferred;
	std::vector<DWORD> fallback;
	for (size_t i = 0; i < all.size(); ++i)
	{
		DWORD pid = all[i].pid;
		if (pid == GetCurrentProcessId() || pid == 0 || pid < 8)
		{
			continue;
		}
		if (all[i].name.empty())
		{
			continue;
		}
		bool isPref = IsPreferredName(all[i].name);
		bool isRoot = CaseInsensitiveEqual(ParentNameOf(all, pid), L"explorer.exe");
		if (isPref && isRoot)
		{
			rootPreferred.push_back(pid);
		}
		else if (isPref)
		{
			preferred.push_back(pid);
		}
		else
		{
			fallback.push_back(pid);
		}
	}

	DWORD chosen = 0;
	if (!TryRandomSpawn(rootPreferred, chosen) &&
		!TryRandomSpawn(preferred, chosen))
	{
		TryRandomSpawn(fallback, chosen);
	}

	std::wstring msg;
	if (chosen != 0)
	{
		msg = L"Launched a second instance of myself as a child subprocess of ";
		msg += ProcessNameFor(chosen);
		msg += L" (PID " + std::to_wstring(chosen) + L"). Check the matching toast and the log file.";
	}
	else
	{
		msg = L"Could not attach to any random process as a child. Nothing was changed.";
	}
	WriteLog(msg);
	PrintNotice(msg);
	ShowToast(L"ex - transparent self-launch", msg);
	return chosen != 0 ? 0 : 1;
}