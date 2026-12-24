#pragma once
#include "core.h"

// The gallery gets its final file only after WIC or Media Foundation has
// committed and released every stream. Never replace an existing capture.
class CaptureFile{
 fs::path target;
 bool owned=false;
 public:
 fs::path working;
 explicit CaptureFile(const fs::path& destination):target(destination){
    auto suffix=fmt(L".writing-%lu-%lu",GetCurrentProcessId(),GetCurrentThreadId());
    working=target.parent_path()/(target.stem().wstring()+suffix+target.extension().wstring());
    HANDLE f=CreateFileW(working.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)check(HRESULT_FROM_WIN32(GetLastError()),"Create capture file");
    CloseHandle(f);owned=true;
 }
 CaptureFile(const CaptureFile&)=delete;
 CaptureFile& operator=(const CaptureFile&)=delete;
 void commit(){
    if(!MoveFileExW(working.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH))
       check(HRESULT_FROM_WIN32(GetLastError()),"Publish capture file");
    owned=false;
 }
 ~CaptureFile(){if(owned)DeleteFileW(working.c_str());}
};
