#pragma comment(linker, "/export:vox_proc")
#pragma comment(linker, "/export:vox_middle")
#pragma comment(linker, "/export:vox_focus")
#pragma comment(linker, "/export:vox_hud")

#include <windows.h>
#include <psapi.h>

unsigned int vox_app_ram_mib(void) {
    PROCESS_MEMORY_COUNTERS memory = {0};
    if (!K32GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory)))
        return 0;
    return (unsigned int)((memory.WorkingSetSize + 524288) / 1048576);
}
