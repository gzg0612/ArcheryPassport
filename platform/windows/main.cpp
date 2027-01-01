#include "platform/desktop/simulator.h"
#include <cstring>
#include <windows.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR args, int) {
  bool smoke = std::strcmp(args, "--smoke") == 0;
  HANDLE lock =
      smoke ? nullptr
            : CreateMutexW(nullptr, FALSE, L"Local\\ArcheryPassportTraining");
  if (!smoke && (!lock || GetLastError() == ERROR_ALREADY_EXISTS)) {
    MessageBoxW(nullptr, L"请使用已打开的训练窗口。", L"Archery Passport",
                MB_OK);
    return 1;
  }
  int code = runSimulator(smoke, GetCurrentProcessId());
  if (lock)
    CloseHandle(lock);
  return code;
}
