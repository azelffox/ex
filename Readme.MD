
# ex — Windows Process Internals

A Windows C++ project focused on exploring Windows internals, process management, and low-level operating system functionality, with an emphasis on techniques and concepts relevant to game hacking and reverse engineering.

The project consists of two source files, each demonstrating different aspects of Windows process interaction.

## Files

| File | Description |
|---|---|
| `ex_transparent.cpp` | Demonstrates process enumeration, parent-process identification, and process creation with a specified parent process. |
| `ex_injection.cpp` | Provides process enumeration, process identification, executable filtering, logging, and Windows notification functionality. |

## Features

- **Process Enumeration:** Enumerates active processes using the Windows Tool Help API.
- **Process Identification:** Retrieves process names, PIDs, and parent PIDs.
- **Parent Process Analysis:** Examines process relationships and parent-process metadata.
- **Process Creation:** Demonstrates the use of extended startup information and `PROC_THREAD_ATTRIBUTE_PARENT_PROCESS`.
- **Executable Filtering:** Identifies selected applications using case-insensitive executable-name matching.
- **Logging:** Writes process-related information to a UTF-8 log file.
- **Notifications:** Displays Windows notification-area messages and console output.

## 1. ex_transparent.cpp

The first implementation focuses on Windows process creation and parent-process metadata.

### Execution Flow

1. Enumerates currently running processes.
2. Retrieves process names, PIDs, and parent PIDs.
3. Filters processes against a predefined list of preferred applications.
4. Prioritizes processes whose parent is `explorer.exe`.
5. Randomly selects a candidate from the available process groups.
6. Creates a second instance using `CreateProcessW` and extended startup attributes.
7. Reports the result through console output, a Windows notification, and a log file.

### Windows APIs

- `CreateToolhelp32Snapshot`
- `Process32FirstW`
- `Process32NextW`
- `OpenProcess`
- `InitializeProcThreadAttributeList`
- `UpdateProcThreadAttribute`
- `CreateProcessW`
- `PROC_THREAD_ATTRIBUTE_PARENT_PROCESS`

## 2. ex_injection.cpp

The second implementation focuses on process inspection and supporting Windows API functionality.

### Features

- Enumerating running processes.
- Resolving PIDs to executable names.
- Identifying parent processes.
- Case-insensitive executable-name comparison.
- Filtering preferred applications.
- Writing process-related information to disk.
- Displaying Windows notification-area messages.

This source file currently provides helper functionality rather than implementing an actual DLL injection or memory manipulation mechanism.

## Logging

Both implementations use the following log file:

`%TEMP%\ex_transparent.log`

Log entries contain:

- Current process PID.
- Windows tick count.
- Descriptive execution message.

## Build Requirements

- Windows 7 or newer.
- C++ compiler with Windows SDK support.
- MSVC or another compatible Windows C++ toolchain.

### Dependencies

**Windows API:**
- `windows.h`
- `shellapi.h`
- `tlhelp32.h`

**Standard Library:**
- `string`
- `vector`
- `ctime`
- `stdio.h`
- `wchar.h`

### Compilation

Using the MSVC Developer Command Prompt:

```bat
cl /EHsc /W4 /DUNICODE /D_UNICODE ex_transparent.cpp /link Shell32.lib User32.lib
````

The second source file is currently a helper implementation without an entry point and is intended to be integrated into another executable.

## Technical Notes

- Uses wide-character Windows APIs.
- Targets Windows Vista API compatibility through `_WIN32_WINNT`.
- Uses process snapshots, meaning enumeration results can become outdated.
- Parent-process metadata does not imply shared memory, execution context, or inherited privileges.
- Process creation may fail due to access restrictions or process termination.
- The notification implementation uses the Windows Shell notification API.

## Purpose

The project is intended for educational research and experimentation involving:

- Windows internals.
- Game hacking concepts.
- Reverse engineering.
- Process architecture and relationships.
- Low-level Windows API programming.
- Understanding process creation and metadata.

The focus is on understanding how Windows handles processes and how these mechanisms relate to techniques encountered in game hacking and reverse engineering.

Disclaimer: For educational purposes and authorized research only.

```
```
