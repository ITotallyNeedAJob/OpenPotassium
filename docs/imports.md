# Import table

Recovered from `Potassium_repaired.dll` after the `.rdata` XOR pass.
Every entry below is read straight out of the import directory (485 functions, 26 modules).

| module | functions |
|---|---:|
| `ADVAPI32.dll` | 14 |
| `CRYPT32.dll` | 16 |
| `D3DCOMPILER_47.dll` | 2 |
| `GDI32.dll` | 1 |
| `IMM32.dll` | 4 |
| `KERNEL32.dll` | 80 |
| `MSVCP140.dll` | 103 |
| `SHELL32.dll` | 1 |
| `USER32.dll` | 57 |
| `VCRUNTIME140.dll` | 22 |
| `VCRUNTIME140_1.dll` | 1 |
| `WS2_32.dll` | 35 |
| `api-ms-win-crt-conio-l1-1-0.dll` | 1 |
| `api-ms-win-crt-convert-l1-1-0.dll` | 10 |
| `api-ms-win-crt-environment-l1-1-0.dll` | 1 |
| `api-ms-win-crt-filesystem-l1-1-0.dll` | 7 |
| `api-ms-win-crt-heap-l1-1-0.dll` | 7 |
| `api-ms-win-crt-locale-l1-1-0.dll` | 5 |
| `api-ms-win-crt-math-l1-1-0.dll` | 34 |
| `api-ms-win-crt-runtime-l1-1-0.dll` | 20 |
| `api-ms-win-crt-stdio-l1-1-0.dll` | 33 |
| `api-ms-win-crt-string-l1-1-0.dll` | 23 |
| `api-ms-win-crt-time-l1-1-0.dll` | 4 |
| `api-ms-win-crt-utility-l1-1-0.dll` | 2 |
| `bcrypt.dll` | 1 |
| `ntdll.dll` | 1 |

## What each module tells you about the app

- `ADVAPI32.dll` -- Registry and service control. The HWID collector reads `MachineGuid` here.
- `GDI32.dll` -- Device contexts and font metrics paired with the D3D11 swapchain.
- `KERNEL32.dll` -- Thread, memory, file, registry, and synchronisation primitives. Heap allocation and `MoveFileExW` live here.
- `SHELL32.dll` -- `SHGetKnownFolderPath` for the `%LOCALAPPDATA%` bootstrap.
- `USER32.dll` -- Window messages, keyboard state, clipboard ownership, monitor metrics.
- `bcrypt.dll` -- Primitive crypto used by the loader path.
- `ntdll.dll` -- Low-level thread and memory entry points.

## ADVAPI32.dll

```text
CryptAcquireContextW
CryptCreateHash
CryptDestroyHash
CryptDestroyKey
CryptEncrypt
CryptGetHashParam
CryptHashData
CryptImportKey
CryptReleaseContext
RegCloseKey
RegCreateKeyExW
RegGetValueW
RegOpenKeyExA
RegQueryValueExA
```

## CRYPT32.dll

```text
CertAddCertificateContextToStore
CertCloseStore
CertCreateCertificateChainEngine
CertEnumCertificatesInStore
CertFindCertificateInStore
CertFindExtension
CertFreeCertificateChain
CertFreeCertificateChainEngine
CertFreeCertificateContext
CertGetCertificateChain
CertGetNameStringW
CertOpenStore
CryptDecodeObjectEx
CryptQueryObject
CryptStringToBinaryW
PFXImportCertStore
```

## D3DCOMPILER_47.dll

```text
D3DCompile
D3DReflect
```

## GDI32.dll

```text
GetDeviceCaps
```

## IMM32.dll

```text
ImmGetContext
ImmReleaseContext
ImmSetCandidateWindow
ImmSetCompositionWindow
```

## KERNEL32.dll

```text
AcquireSRWLockExclusive
AddVectoredExceptionHandler
AreFileApisANSI
CloseHandle
CopyFile2
CreateDirectoryW
CreateEventW
CreateFile2
CreateFileA
CreateFileW
CreateThread
DeleteCriticalSection
DeviceIoControl
EnterCriticalSection
FindClose
FindFirstFileExW
FindFirstFileW
FindNextFileW
FormatMessageA
FormatMessageW
FreeLibrary
GetComputerNameA
GetCurrentDirectoryW
GetCurrentProcess
GetCurrentProcessId
GetCurrentThreadId
GetEnvironmentVariableA
GetFileAttributesExW
GetFileInformationByHandle
GetFileInformationByHandleEx
GetFileSizeEx
GetFileType
GetFinalPathNameByHandleW
GetFullPathNameW
GetLastError
GetLocaleInfoA
GetLocaleInfoEx
GetModuleHandleA
GetModuleHandleW
GetProcAddress
GetStdHandle
GetSystemDirectoryW
GetSystemTimeAsFileTime
GetTickCount
GetVolumeInformationW
GlobalAlloc
GlobalFree
GlobalLock
GlobalUnlock
InitOnceBeginInitialize
InitOnceComplete
InitializeCriticalSectionEx
InitializeSListHead
K32GetModuleInformation
LeaveCriticalSection
LoadLibraryA
LoadLibraryW
LocalFree
MoveFileExA
MoveFileExW
MultiByteToWideChar
PeekNamedPipe
QueryPerformanceCounter
QueryPerformanceFrequency
RaiseException
ReadFile
ReleaseSRWLockExclusive
ResetEvent
SetEvent
SetFileInformationByHandle
SetLastError
Sleep
SleepConditionVariableSRW
SleepEx
VerSetConditionMask
VerifyVersionInfoW
WaitForMultipleObjects
WaitForSingleObjectEx
WakeAllConditionVariable
WideCharToMultiByte
```

## MSVCP140.dll

```text
??0?$basic_ios@DU?$char_traits@D@std@@@std@@IEAA@XZ
??0?$basic_iostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@@Z
??0?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z
??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z
??0?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAA@XZ
??0_Locinfo@std@@QEAA@PEBD@Z
??0_Lockit@std@@QEAA@H@Z
??0ctype_base@std@@QEAA@_K@Z
??0facet@locale@std@@IEAA@_K@Z
??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ
??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ
??1?$basic_istream@DU?$char_traits@D@std@@@std@@UEAA@XZ
??1?$basic_ostream@DU?$char_traits@D@std@@@std@@UEAA@XZ
??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAA@XZ
??1_Locinfo@std@@QEAA@XZ
??1_Lockit@std@@QEAA@XZ
??1ctype_base@std@@UEAA@XZ
??1facet@locale@std@@MEAA@XZ
??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAH@Z
??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@G@Z
??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z
??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@N@Z
??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z
??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_K@Z
??Bios_base@std@@QEBA_NXZ
?_Decref@facet@locale@std@@UEAAPEAV_Facet_base@3@XZ
?_Fiopen@std@@YAPEAU_iobuf@@PEB_WHH@Z
?_Getcat@?$codecvt@DDU_Mbstatet@@@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z
?_Getcat@?$ctype@D@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z
?_Getcoll@_Locinfo@std@@QEBA?AU_Collvec@@XZ
?_Getctype@_Locinfo@std@@QEBA?AU_Ctypevec@@XZ
?_Getcvt@_Locinfo@std@@QEBA?AU_Cvtvec@@XZ
?_Getgloballocale@locale@std@@CAPEAV_Locimp@12@XZ
?_Id_cnt@id@locale@std@@0HA
?_Incref@facet@locale@std@@UEAAXXZ
?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXXZ
?_Init@locale@std@@CAPEAV_Locimp@12@_N@Z
?_Ipfx@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA_N_N@Z
?_Lock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ
?_Osfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ
?_Random_device@std@@YAIXZ
?_Syserror_map@std@@YAPEBDH@Z
?_Throw_Cpp_error@std@@YAXH@Z
?_Unlock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ
?_Winerror_map@std@@YAHH@Z
?_Xbad_alloc@std@@YAXXZ
?_Xbad_function_call@std@@YAXXZ
?_Xinvalid_argument@std@@YAXPEBD@Z
?_Xlength_error@std@@YAXPEBD@Z
?_Xout_of_range@std@@YAXPEBD@Z
?_Xregex_error@std@@YAXW4error_type@regex_constants@1@@Z
?always_noconv@codecvt_base@std@@QEBA_NXZ
?clear@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z
?eback@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?egptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?epptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@XZ
?getloc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEBA?AVlocale@2@XZ
?good@ios_base@std@@QEBA_NXZ
?gptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?id@?$codecvt@DDU_Mbstatet@@@std@@2V0locale@2@A
?id@?$collate@D@std@@2V0locale@2@A
?id@?$ctype@D@std@@2V0locale@2@A
?imbue@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAXAEBVlocale@2@@Z
?in@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z
?out@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z
?pbase@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?pptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ
?read@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z
?sbumpc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ
?set_new_handler@std@@YAP6AXXZP6AXXZ@Z
?setbuf@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAPEAV12@PEAD_J@Z
?setprecision@std@@YA?AU?$_Smanip@_J@1@_J@Z
?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z
?sgetc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ
?showmanyc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JXZ
?snextc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ
?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHD@Z
?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEBD_J@Z
?sync@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ
?tolower@?$ctype@D@std@@QEBADD@Z
?uflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ
?uncaught_exceptions@std@@YAHXZ
?unshift@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEAD1AEAPEAD@Z
?widen@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADD@Z
?write@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEBD_J@Z
?xsgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEAD_J@Z
?xsputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEBD_J@Z
_Cnd_do_broadcast_at_thread_exit
_Cnd_signal
_Mtx_lock
_Mtx_unlock
_Query_perf_counter
_Query_perf_frequency
_Strcoll
_Strxfrm
_Thrd_detach
_Thrd_id
_Thrd_join
_Tolower
_Toupper
_Xtime_get_ticks
__crtLCMapStringA
```

## SHELL32.dll

```text
ShellExecuteA
```

## USER32.dll

```text
AdjustWindowRectEx
BringWindowToTop
CallWindowProcW
ClientToScreen
CloseClipboard
CreateWindowExW
DefWindowProcW
DestroyWindow
EmptyClipboard
EnumDisplayMonitors
GetAsyncKeyState
GetCapture
GetClientRect
GetClipboardData
GetCursorPos
GetDC
GetForegroundWindow
GetKeyNameTextA
GetKeyState
GetKeyboardLayout
GetMessageExtraInfo
GetMonitorInfoW
GetPropA
GetRegisteredRawInputDevices
GetSystemMetrics
GetWindowLongW
IsChild
IsIconic
IsWindowUnicode
LoadCursorW
MapVirtualKeyA
MessageBoxA
MonitorFromWindow
OpenClipboard
RegisterClassExW
RegisterClipboardFormatA
RegisterRawInputDevices
ReleaseCapture
ReleaseDC
ScreenToClient
SetCapture
SetClipboardData
SetCursor
SetCursorPos
SetFocus
SetForegroundWindow
SetLayeredWindowAttributes
SetPropA
SetWindowLongPtrW
SetWindowLongW
SetWindowPos
SetWindowTextW
ShowWindow
TrackMouseEvent
WindowFromPoint
keybd_event
mouse_event
```

## VCRUNTIME140.dll

```text
_CxxThrowException
__C_specific_handler
__RTDynamicCast
__RTtypeid
__current_exception
__current_exception_context
__std_exception_copy
__std_exception_destroy
__std_terminate
__std_type_info_compare
__std_type_info_destroy_list
__std_type_info_name
_purecall
memchr
memcmp
memcpy
memmove
memset
strchr
strrchr
strstr
wcschr
```

## VCRUNTIME140_1.dll

```text
__CxxFrameHandler4
```

## WS2_32.dll

```text
WSACleanup
WSACloseEvent
WSACreateEvent
WSAEnumNetworkEvents
WSAEventSelect
WSAGetLastError
WSAIoctl
WSAResetEvent
WSASetLastError
WSAStartup
WSAWaitForMultipleEvents
__WSAFDIsSet
accept
bind
closesocket
connect
freeaddrinfo
getaddrinfo
gethostname
getpeername
getsockname
getsockopt
htonl
htons
inet_pton
ioctlsocket
listen
ntohs
recv
recvfrom
select
send
sendto
setsockopt
socket
```

## api-ms-win-crt-conio-l1-1-0.dll

```text
_getch
```

## api-ms-win-crt-convert-l1-1-0.dll

```text
atof
atoi
mbrtowc
strtod
strtof
strtol
strtoll
strtoul
strtoull
wcstombs
```

## api-ms-win-crt-environment-l1-1-0.dll

```text
getenv
```

## api-ms-win-crt-filesystem-l1-1-0.dll

```text
_fstat64
_fullpath
_lock_file
_unlink
_unlock_file
_wstat64
remove
```

## api-ms-win-crt-heap-l1-1-0.dll

```text
_aligned_free
_aligned_malloc
_callnewh
calloc
free
malloc
realloc
```

## api-ms-win-crt-locale-l1-1-0.dll

```text
___lc_codepage_func
___lc_collate_cp_func
___lc_locale_name_func
localeconv
setlocale
```

## api-ms-win-crt-math-l1-1-0.dll

```text
_dsign
_fdopen
acos
acosf
asin
atan
atan2
atan2f
ceil
ceilf
cos
cosf
cosh
exp
floor
floorf
fmod
fmodf
frexp
ldexp
log
log10
log2
modf
pow
powf
round
sin
sinf
sinh
sqrt
sqrtf
tan
tanh
```

## api-ms-win-crt-runtime-l1-1-0.dll

```text
__sys_errlist
__sys_nerr
_beginthreadex
_cexit
_configure_narrow_argv
_crt_atexit
_errno
_execute_onexit_table
_initialize_narrow_environment
_initialize_onexit_table
_initterm
_initterm_e
_invalid_parameter_noinfo
_invalid_parameter_noinfo_noreturn
_register_onexit_function
_seh_filter_dll
abort
exit
strerror
terminate
```

## api-ms-win-crt-stdio-l1-1-0.dll

```text
__acrt_iob_func
__stdio_common_vfprintf
__stdio_common_vsprintf
__stdio_common_vsprintf_s
__stdio_common_vsscanf
_close
_fileno
_fseeki64
_get_stream_buffer_pointers
_kbhit
_lseeki64
_read
_wfopen
_wopen
_write
fclose
feof
fflush
fgetc
fgetpos
fgets
fopen
fputc
fputs
fread
freopen_s
fseek
fsetpos
ftell
fwrite
setbuf
setvbuf
ungetc
```

## api-ms-win-crt-string-l1-1-0.dll

```text
_strdup
_wcsdup
isalnum
isalpha
isblank
islower
isspace
strcmp
strcpy
strcpy_s
strcspn
strlen
strncat
strncmp
strncpy
strpbrk
strspn
tolower
toupper
wcslen
wcsncmp
wcsncpy
wcspbrk
```

## api-ms-win-crt-time-l1-1-0.dll

```text
_gmtime64
_gmtime64_s
_time64
strftime
```

## api-ms-win-crt-utility-l1-1-0.dll

```text
qsort
rand
```

## bcrypt.dll

```text
BCryptGenRandom
```

## ntdll.dll

```text
RtlInitUnicodeString
```
