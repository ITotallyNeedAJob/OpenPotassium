bool __fastcall sub_1802CE160(unsigned __int64 a1)
{
  LPVOID lpBaseOfDll; // rdx
  char *v3; // rax
  HMODULE ModuleHandleA; // rdi
  HANDLE CurrentProcess; // rax
  struct _MODULEINFO modinfo; // [rsp+20h] [rbp-28h] BYREF

  if ( a1 == 0 )
    return false;
  lpBaseOfDll = (LPVOID)qword_1804F6BE8;
  if ( qword_1804F6BE8 == 0 || (v3 = (char *)qword_1804F6BE0, qword_1804F6BE0 == 0) )
  {
    ModuleHandleA = GetModuleHandleA(nullptr);
    if ( ModuleHandleA == nullptr )
      return false;
    memset(&modinfo, 0, sizeof(modinfo));
    CurrentProcess = GetCurrentProcess();
    if ( !K32GetModuleInformation(CurrentProcess, ModuleHandleA, &modinfo, 0x18u) )
      return false;
    lpBaseOfDll = modinfo.lpBaseOfDll;
    v3 = (char *)modinfo.lpBaseOfDll + modinfo.SizeOfImage;
    qword_1804F6BE8 = (__int64)modinfo.lpBaseOfDll;
    qword_1804F6BE0 = (__int64)v3;
  }
  return a1 >= (unsigned __int64)lpBaseOfDll && a1 < (unsigned __int64)v3;
}
