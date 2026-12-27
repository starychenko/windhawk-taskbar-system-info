// Only this test executable sees the injected APIs. The production module is
// included unchanged below; no test switches or synthetic fixtures ship in it.
#pragma once
#include <windows.h>
#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <dxgi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <commctrl.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include <winioctl.h>
#include <windhawk_api.h>

namespace fake {
inline std::vector<MIB_IF_ROW2> networkRows;
inline bool networkError = false;
inline int networkAllocations = 0, networkFrees = 0;
inline NETIO_STATUS WINAPI NetworkTable(MIB_IF_TABLE2** output) {
    *output = nullptr;
    if (networkError) return ERROR_NOT_SUPPORTED;
    size_t size = sizeof(MIB_IF_TABLE2) + networkRows.size() * sizeof(MIB_IF_ROW2);
    auto* table = static_cast<MIB_IF_TABLE2*>(std::calloc(1, size));
    if (!table) return ERROR_NOT_ENOUGH_MEMORY;
    table->NumEntries = static_cast<ULONG>(networkRows.size());
    std::copy(networkRows.begin(), networkRows.end(), table->Table);
    *output = table; ++networkAllocations;
    return NO_ERROR;
}
inline void WINAPI FreeNetworkTable(void* table) { std::free(table); ++networkFrees; }
struct Query { bool closed = false; bool fail = false; int collects = 0; };
struct Counter { Query* query; std::wstring path; };
inline std::vector<std::unique_ptr<Query>> queries;
inline std::vector<std::unique_ptr<Counter>> counters;
inline Query* stale = nullptr;
inline bool freshMemory = true;
inline bool memoryAvailable = true;
inline bool enginesAvailable = true;
inline bool hardArrays = false;
inline bool invalidEngine = false;
inline Query* invalidEngineQuery = nullptr;
inline int growArrayAttempts = 0;
inline int opens = 0;
inline std::wstring instance = L"luid_0x00000000_0x00000042_phys_0";
inline std::vector<BYTE> mapping;
inline size_t mappingOffset = 0;
inline bool mutexTimeout = false;
inline bool mutexAvailable = true;
inline const HANDLE mappingHandle = reinterpret_cast<HANDLE>(10001);
inline const HANDLE mutexHandle = reinterpret_cast<HANDLE>(10002);
inline const HKEY registryKey = reinterpret_cast<HKEY>(10003);
inline std::map<std::wstring, std::wstring> registry;
inline HKEY nativeRegistrySource = nullptr;
inline bool registryInfoFails = false;
inline bool registryChangesDuringRead = false;
inline size_t registryValueReads = 0;
inline uint64_t registryWriteTime = 0;
inline void TouchRegistry() {
    FILETIME now{}; GetSystemTimeAsFileTime(&now);
    uint64_t ticks = (uint64_t{now.dwHighDateTime} << 32) | now.dwLowDateTime;
    registryWriteTime = std::max(ticks, registryWriteTime + 1);
}

inline PDH_STATUS OpenQuery(PCWSTR, DWORD_PTR, PDH_HQUERY* result) {
    queries.push_back(std::make_unique<Query>());
    *result = reinterpret_cast<PDH_HQUERY>(queries.back().get());
    ++opens;
    return ERROR_SUCCESS;
}
inline PDH_STATUS CloseQuery(PDH_HQUERY handle) {
    reinterpret_cast<Query*>(handle)->closed = true;
    return ERROR_SUCCESS;
}
inline PDH_STATUS AddCounter(PDH_HQUERY query, PCWSTR path, DWORD_PTR,
                             PDH_HCOUNTER* result) {
    counters.push_back(std::make_unique<Counter>(
        Counter{reinterpret_cast<Query*>(query), path}));
    *result = reinterpret_cast<PDH_HCOUNTER>(counters.back().get());
    return ERROR_SUCCESS;
}
inline PDH_STATUS RemoveCounter(PDH_HCOUNTER) { return ERROR_SUCCESS; }
inline PDH_STATUS Collect(PDH_HQUERY handle) {
    auto* query = reinterpret_cast<Query*>(handle);
    ++query->collects;
    return query->fail || query->closed ? PDH_INVALID_HANDLE : ERROR_SUCCESS;
}
inline PDH_STATUS Value(PDH_HCOUNTER, DWORD, LPDWORD, PPDH_FMT_COUNTERVALUE value) {
    value->CStatus = PDH_CSTATUS_VALID_DATA;
    value->doubleValue = 25.0;
    return ERROR_SUCCESS;
}
inline PDH_STATUS Array(PDH_HCOUNTER handle, DWORD, LPDWORD bytes,
                        LPDWORD count, PPDH_FMT_COUNTERVALUE_ITEM_W values) {
    const auto& counter = *reinterpret_cast<Counter*>(handle);
    if (hardArrays) return PDH_INVALID_HANDLE;
    bool thermal = counter.path.find(L"Thermal Zone") != std::wstring::npos;
    bool engine = counter.path.find(L"GPU Engine") != std::wstring::npos;
    bool present = thermal || (counter.query != stale &&
        (engine ? enginesAvailable : memoryAvailable &&
                                      (!stale || freshMemory)));
    if (!present) { *bytes = 0; *count = 0; return ERROR_SUCCESS; }
    DWORD required = sizeof(PDH_FMT_COUNTERVALUE_ITEM_W);
    if (growArrayAttempts > 0) {
        --growArrayAttempts;
        *bytes += required;
        *count = 1;
        return PDH_MORE_DATA;
    }
    if (!values || *bytes < required) {
        *bytes = required; *count = 1; return PDH_MORE_DATA;
    }
    values[0].szName = const_cast<PWSTR>(instance.c_str());
    values[0].FmtValue.CStatus = PDH_CSTATUS_VALID_DATA;
    if (engine && (invalidEngine || counter.query == invalidEngineQuery))
        values[0].FmtValue.CStatus = PDH_CSTATUS_INVALID_DATA;
    values[0].FmtValue.doubleValue = thermal ? 323.15 : engine ? 14.0 : 268435456.0;
    *bytes = required; *count = 1;
    return ERROR_SUCCESS;
}
// Every mapping other than HWiNFO's, by the exact name the reader asks for.
// The address of the bytes doubles as the handle.
inline std::map<std::wstring, std::vector<BYTE>> namedMappings;
inline std::vector<std::wstring> openedMappings;
inline std::vector<BYTE>* NamedMapping(HANDLE handle) {
    for (auto& [name, bytes] : namedMappings) {
        if (handle == &bytes) return &bytes;
    }
    return nullptr;
}
inline HANDLE OpenMapping(DWORD, BOOL, LPCWSTR name) {
    openedMappings.push_back(name);
    if (wcscmp(name, L"Global\\HWiNFO_SENS_SM2") == 0) {
        return mapping.empty() ? nullptr : mappingHandle;
    }
    auto it = namedMappings.find(name);
    if (it == namedMappings.end()) return nullptr;
    return &it->second;
}
// What production code holds right now: views, the HWiNFO mutex and its handle,
// and the HWiNFO registry key.
inline std::atomic<int> held{0};
inline HANDLE OpenMutex(DWORD, BOOL, LPCWSTR) {
    if (!mutexAvailable) return nullptr;
    ++held;
    return mutexHandle;
}
// Placement retries: waits on this event expire at once and are recorded next
// to the delays announced in the log.
inline HANDLE instantEvent = nullptr;
inline std::mutex retryMutex;
inline std::vector<DWORD> retryWaits;
inline std::vector<DWORD> announcedRetries;
inline std::vector<std::wstring> logLines;
inline void Log(PCWSTR message, ...) {
    constexpr PCWSTR prefix = L"Taskbar placement failed; retrying in ";
    wchar_t text[1024]{};
    va_list arguments;
    va_start(arguments, message);
    _vsnwprintf(text, std::size(text) - 1, message, arguments);
    va_end(arguments);
    std::lock_guard lock(retryMutex);
    // The real log function takes no memory from the module.
    bool outside = std::exchange(testThread, true);
    logLines.push_back(text);
    testThread = outside;
    if (wcsncmp(text, prefix, wcslen(prefix)) == 0) {
        announcedRetries.push_back(wcstoul(text + wcslen(prefix), nullptr, 10));
    }
}
inline DWORD Wait(HANDLE handle, DWORD timeout) {
    if (handle && handle == instantEvent) {
        std::lock_guard lock(retryMutex);
        retryWaits.push_back(timeout);
        return WAIT_TIMEOUT;
    }
    if (handle != mutexHandle) return WaitForSingleObject(handle, timeout);
    if (mutexTimeout) return WAIT_TIMEOUT;
    ++held;
    return WAIT_OBJECT_0;
}
inline LPVOID Map(HANDLE handle, DWORD, DWORD, DWORD, SIZE_T) {
    ++held;
    if (auto* bytes = NamedMapping(handle)) return bytes->data();
    return mapping.data() + mappingOffset;
}
inline SIZE_T VirtualMemory(LPCVOID address, PMEMORY_BASIC_INFORMATION info, SIZE_T size) {
    if (address == mapping.data() + mappingOffset) {
        *info = {};
        info->BaseAddress = mapping.data();
        info->RegionSize = mapping.size();
        return sizeof(*info);
    }
    for (auto& [name, bytes] : namedMappings) {
        if (address == bytes.data()) {
            *info = {};
            info->BaseAddress = bytes.data();
            info->RegionSize = bytes.size();
            return sizeof(*info);
        }
    }
    return VirtualQuery(address, info, size);
}
inline BOOL Unmap(LPCVOID) { --held; return TRUE; }
inline BOOL Release(HANDLE) { --held; return TRUE; }
inline BOOL CloseHandleChecked(HANDLE handle) {
    if (handle == mutexHandle) --held;
    return handle == mappingHandle || handle == mutexHandle || NamedMapping(handle)
               ? TRUE : CloseHandle(handle);
}
inline LSTATUS OpenRegistry(HKEY, LPCWSTR, DWORD, REGSAM access, PHKEY key) {
    if (nativeRegistrySource) return RegOpenKeyExW(nativeRegistrySource, L"", 0, access, key);
    *key = registryKey;
    ++held;
    return ERROR_SUCCESS;
}
inline LSTATUS CloseRegistry(HKEY key) {
    if (key != registryKey) return RegCloseKey(key);
    --held;
    return ERROR_SUCCESS;
}
inline LSTATUS RegistryInfo(HKEY key, LPWSTR cls, LPDWORD clsLength, LPDWORD reserved,
                           LPDWORD subkeys, LPDWORD maxSubkey, LPDWORD maxClass,
                           LPDWORD values, LPDWORD maxName, LPDWORD maxValue,
                           LPDWORD security, PFILETIME lastWrite) {
    if (key != registryKey) return RegQueryInfoKeyW(key, cls, clsLength, reserved,
        subkeys, maxSubkey, maxClass, values, maxName, maxValue, security, lastWrite);
    if (registryInfoFails) return ERROR_ACCESS_DENIED;
    *lastWrite = {static_cast<DWORD>(registryWriteTime), static_cast<DWORD>(registryWriteTime >> 32)};
    return ERROR_SUCCESS;
}
inline LSTATUS EnumRegistry(HKEY key, DWORD index, LPWSTR name, LPDWORD length,
                             LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD bytes) {
    if (key != registryKey) return RegEnumValueW(key, index, name, length, reserved, type, data, bytes);
    if (index >= registry.size()) return ERROR_NO_MORE_ITEMS;
    auto it = registry.begin();
    std::advance(it, index);
    DWORD required = static_cast<DWORD>(it->first.size());
    if (*length <= required) { *length = required; return ERROR_MORE_DATA; }
    std::copy(it->first.begin(), it->first.end(), name);
    name[required] = 0;
    *length = required;
    return ERROR_SUCCESS;
}
inline LSTATUS RegistryValue(HKEY key, LPCWSTR name, LPDWORD reserved, LPDWORD type,
                                LPBYTE buffer, LPDWORD bytes) {
    if (key != registryKey) return RegQueryValueExW(key, name, reserved, type, buffer, bytes);
    ++registryValueReads;
    if (registryChangesDuringRead) TouchRegistry();
    auto it = registry.find(name);
    if (it == registry.end()) return ERROR_FILE_NOT_FOUND;
    *type = REG_SZ;
    DWORD required = static_cast<DWORD>((it->second.size() + 1) * sizeof(wchar_t));
    if (buffer) {
        if (*bytes < required) { *bytes = required; return ERROR_MORE_DATA; }
        std::memcpy(buffer, it->second.c_str(), required);
    }
    *bytes = required;
    return ERROR_SUCCESS;
}
// The LibreHardwareMonitor client is the module's only Winsock user. Tests that
// do not serve it a local port must not reach one that belongs to the machine.
inline std::atomic<bool> socketsAllowed{false};
inline std::atomic<int> socketsOpened{0};
inline SOCKET WSAAPI OpenSocket(int family, int type, int protocol,
                                LPWSAPROTOCOL_INFOW info, GROUP group, DWORD flags) {
    ++socketsOpened;
    if (!socketsAllowed) { WSASetLastError(WSAEACCES); return INVALID_SOCKET; }
    return WSASocketW(family, type, protocol, info, group, flags);
}
// Drives of the details panel. Every volume is on drive 0, which works a quarter
// of the time and is an NVMe drive of 41 degrees.
inline std::atomic<bool> driveStuck{false};
inline std::atomic<int> driveQuestions{0};
inline std::atomic<LONGLONG> driveClock{0};
// A canceled question takes a while to end, and no other may follow it.
inline std::atomic<bool> driveCanceled{false};
inline std::atomic<int> driveAskedLater{0};
// Nobody writes to this pipe, so a read waits in Windows until it is canceled.
inline HANDLE driveSilence = [] {
    HANDLE read = nullptr, write = nullptr;
    CreatePipe(&read, &write, nullptr, 0);
    return read;
}();
inline HANDLE WINAPI OpenFile(LPCWSTR name, DWORD access, DWORD share,
                              LPSECURITY_ATTRIBUTES security, DWORD disposition,
                              DWORD flags, HANDLE content) {
    if (wcsncmp(name, L"\\\\.\\", 4) == 0) name = L"NUL";
    return CreateFileW(name, access, share, security, disposition, flags, content);
}
inline BOOL WINAPI AskDevice(HANDLE, DWORD code, LPVOID input, DWORD, LPVOID output,
                             DWORD size, LPDWORD returned, LPOVERLAPPED) {
    *returned = size;
    if (code == IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS) {
        *static_cast<VOLUME_DISK_EXTENTS*>(output) = {1, {}};
        return TRUE;
    }
    if (code == IOCTL_DISK_PERFORMANCE) {
        auto* counters = static_cast<DISK_PERFORMANCE*>(output);
        LONGLONG seconds = ++driveClock;
        counters->QueryTime.QuadPart = seconds * 10'000'000;
        counters->IdleTime.QuadPart = seconds * 7'500'000;
        counters->BytesRead.QuadPart = seconds * 3 * 1024 * 1024;
        counters->BytesWritten.QuadPart = seconds * 5 * 1024 * 1024;
        return TRUE;
    }
    if (driveCanceled) ++driveAskedLater;
    auto property = static_cast<STORAGE_PROPERTY_QUERY*>(input)->PropertyId;
    if (property == StorageDeviceProperty) {
        auto* device = static_cast<STORAGE_DEVICE_DESCRIPTOR*>(output);
        device->BusType = BusTypeNvme;
        device->ProductIdOffset = sizeof(*device);
        std::strcpy(static_cast<char*>(output) + sizeof(*device), "Test Drive  ");
        return TRUE;
    }
    if (property == StorageDeviceSeekPenaltyProperty) {
        static_cast<DEVICE_SEEK_PENALTY_DESCRIPTOR*>(output)->IncursSeekPenalty = FALSE;
        return TRUE;
    }
    ++driveQuestions;
    if (driveStuck) {
        BYTE byte = 0;
        DWORD count = 0;
        ReadFile(driveSilence, &byte, 1, &count, nullptr);
        driveCanceled = true;
        Sleep(900);
        return FALSE;
    }
    auto* log = static_cast<BYTE*>(output) + 8 + sizeof(STORAGE_PROTOCOL_SPECIFIC_DATA);
    log[1] = (273 + 41) & 0xFF;
    log[2] = (273 + 41) >> 8;
    return TRUE;
}
// A program on a drive that has to wake up.
inline std::atomic<bool> fileStuck{false};
inline std::atomic<int> fileQuestions{0};
inline HANDLE fileAnswers = CreateEventW(nullptr, TRUE, FALSE, nullptr);
inline DWORD WINAPI FileVersionSize(DWORD flags, LPCWSTR path, LPDWORD ignored) {
    if (fileStuck) {
        ++fileQuestions;
        WaitForSingleObject(fileAnswers, INFINITE);
    }
    return GetFileVersionInfoSizeExW(flags, path, ignored);
}
inline std::map<std::wstring, std::wstring> localStorage;
inline bool localSaveFails = false;
// Portable Windhawk keeps mod storage in an INI file, which has no line breaks:
// 1.7.3 saves each one as a space, 2.0 refuses the value. The registry keeps them.
enum class StorageKind { Registry, Ini17, Ini20 };
inline StorageKind storageKind = StorageKind::Registry;
inline size_t GetLocalString(PCWSTR key, PWSTR buffer, size_t capacity) {
    auto it = localStorage.find(key);
    if (it == localStorage.end()) return 0;
    if (capacity <= it->second.size()) return it->second.size() + 1;
    std::copy(it->second.begin(), it->second.end(), buffer);
    buffer[it->second.size()] = 0;
    return it->second.size();
}
inline BOOL SetLocalString(PCWSTR key, PCWSTR value) {
    if (localSaveFails) return FALSE;
    std::wstring text = value;
    if (storageKind != StorageKind::Registry && text.find_first_of(L"\r\n") != std::wstring::npos) {
        if (storageKind == StorageKind::Ini20) return FALSE;
        std::replace_if(text.begin(), text.end(), [](wchar_t c) { return c == L'\r' || c == L'\n'; }, L' ');
    }
    localStorage[key] = text; return TRUE;
}
} // namespace fake

#define PdhOpenQueryW fake::OpenQuery
#define PdhCloseQuery fake::CloseQuery
#define PdhAddEnglishCounterW fake::AddCounter
#define PdhRemoveCounter fake::RemoveCounter
#define PdhCollectQueryData fake::Collect
#define PdhGetFormattedCounterValue fake::Value
#define PdhGetFormattedCounterArrayW fake::Array
#define OpenFileMappingW fake::OpenMapping
#define OpenMutexW fake::OpenMutex
#define WaitForSingleObject fake::Wait
#define MapViewOfFile fake::Map
#define VirtualQuery fake::VirtualMemory
#define UnmapViewOfFile fake::Unmap
#define ReleaseMutex fake::Release
#define CloseHandle fake::CloseHandleChecked
#define WSASocketW fake::OpenSocket
#define CreateFileW fake::OpenFile
#define DeviceIoControl fake::AskDevice
#undef GetFileVersionInfoSizeExW
#define GetFileVersionInfoSizeExW fake::FileVersionSize
#define RegOpenKeyExW fake::OpenRegistry
#define RegCloseKey fake::CloseRegistry
#define RegQueryValueExW fake::RegistryValue
#define RegQueryInfoKeyW fake::RegistryInfo
#define RegEnumValueW fake::EnumRegistry

#define Wh_Log fake::Log
#define Wh_GetStringValue fake::GetLocalString
#define Wh_SetStringValue fake::SetLocalString

#define GetIfTable2 fake::NetworkTable
#define FreeMibTable fake::FreeNetworkTable
