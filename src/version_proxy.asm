OPTION CASEMAP:NONE
EXTERN PGetFileVersionInfoW:QWORD
EXTERN PGetFileVersionInfoA:QWORD
EXTERN PGetFileVersionInfoSizeW:QWORD
EXTERN PVerQueryValueA:QWORD
EXTERN PVerQueryValueW:QWORD
EXTERN PGetFileVersionInfoByHandle:QWORD
EXTERN PGetFileVersionInfoExA:QWORD
EXTERN PGetFileVersionInfoExW:QWORD
EXTERN PGetFileVersionInfoSizeA:QWORD
EXTERN PGetFileVersionInfoSizeExA:QWORD
EXTERN PGetFileVersionInfoSizeExW:QWORD
EXTERN PVerFindFileA:QWORD
EXTERN PVerFindFileW:QWORD
EXTERN PVerInstallFileA:QWORD
EXTERN PVerInstallFileW:QWORD
.code
GetFileVersionInfoW PROC
    jmp qword ptr [PGetFileVersionInfoW]
GetFileVersionInfoW ENDP
GetFileVersionInfoA PROC
    jmp qword ptr [PGetFileVersionInfoA]
GetFileVersionInfoA ENDP
GetFileVersionInfoSizeW PROC
    jmp qword ptr [PGetFileVersionInfoSizeW]
GetFileVersionInfoSizeW ENDP
VerQueryValueA PROC
    jmp qword ptr [PVerQueryValueA]
VerQueryValueA ENDP
VerQueryValueW PROC
    jmp qword ptr [PVerQueryValueW]
VerQueryValueW ENDP
GetFileVersionInfoByHandle PROC
    jmp qword ptr [PGetFileVersionInfoByHandle]
GetFileVersionInfoByHandle ENDP
GetFileVersionInfoExA PROC
    jmp qword ptr [PGetFileVersionInfoExA]
GetFileVersionInfoExA ENDP
GetFileVersionInfoExW PROC
    jmp qword ptr [PGetFileVersionInfoExW]
GetFileVersionInfoExW ENDP
GetFileVersionInfoSizeA PROC
    jmp qword ptr [PGetFileVersionInfoSizeA]
GetFileVersionInfoSizeA ENDP
GetFileVersionInfoSizeExA PROC
    jmp qword ptr [PGetFileVersionInfoSizeExA]
GetFileVersionInfoSizeExA ENDP
GetFileVersionInfoSizeExW PROC
    jmp qword ptr [PGetFileVersionInfoSizeExW]
GetFileVersionInfoSizeExW ENDP
VerFindFileA PROC
    jmp qword ptr [PVerFindFileA]
VerFindFileA ENDP
VerFindFileW PROC
    jmp qword ptr [PVerFindFileW]
VerFindFileW ENDP
VerInstallFileA PROC
    jmp qword ptr [PVerInstallFileA]
VerInstallFileA ENDP
VerInstallFileW PROC
    jmp qword ptr [PVerInstallFileW]
VerInstallFileW ENDP
END
