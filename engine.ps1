param([switch]$Trace,[switch]$Baseline)
$ErrorActionPreference='Stop'
$win="build/profile-1024/pkg/ui/win"
$source="build/blood/cache/v1/pkgs/7cda25d0f2e611193ac7998adc1b53ac2fc0fe71621ee56f2705c575b18e3605/win/d3d12_win.c"
if((Get-FileHash $source).Hash -ne '216B38D657FC91B7DDEC3CCD587646CA34D569468C46A6ADF63862BF8AC22707'){throw 'Recheck D3D12 backend before applying the VOX profile'}
$lines=Get-Content $source
$textSource=Join-Path (Split-Path $source) 'text_win.c'
if((Get-FileHash $textSource).Hash -ne '7F63BBD61B0EACC0758260997CF4C37CCE1B63BF356C428A1C6D22E98CA2BA5B'){throw 'Review text cache patch'}
$text=Get-Content $textSource -Raw
if(!$Baseline){
 # A newly created committed texture already has a zero background. Backfill cached glyphs + one padding row.
 # Preserve full invalidation for existing textures when the atlas rolls over.
 $text+=@"

uint32_t ui_vox_atlas_rows(const UiText *t) {
    uint32_t end=t->shelf_y + t->shelf_h + 1u;
    return end < UI_ATLAS_DIM ? end : UI_ATLAS_DIM;
}
"@
 $lines[40]+="`nextern uint32_t ui_vox_atlas_rows(const UiText *t);"
 $lines[4189]='                cy1 = ui_vox_atlas_rows(g->text);'
 # The CT staging buffer is only scratch space. Reuse it from offset zero after its fence has signalled.
 $lines[838]+="`n    uint32_t vox_upload_rows;"
 $lines[2198]='    uint32_t rows = 128u; while (rows < ui_vox_atlas_rows(g->text)) rows *= 2u; uint64_t bytes = (uint64_t)UI_ATLAS_DIM * rows * 4uLL;'
 $lines[2218]+="`n    g->vox_upload_rows = rows;"
 $lines[2220]+=@"

static bool vox_grow_upload(UiGpu *g, uint32_t rows) {
    if (rows <= g->vox_upload_rows) return true;
    uint32_t cap = 128u;
    while (cap < rows) cap *= 2u;
    ID3D12Resource *up = create_buffer(g->shared->device, D3D12_HEAP_TYPE_UPLOAD,
        (uint64_t)UI_ATLAS_DIM * cap * 4uLL, D3D12_RESOURCE_STATE_GENERIC_READ);
    if (!up) return false;
    uint8_t *ptr = NULL;
    D3D12_RANGE empty = {0,0};
    if (FAILED(ID3D12Resource_Map(up, 0u, &empty, (void **)&ptr)) || !ptr) {
        COM_RELEASE(up);
        return false;
    }
    ID3D12Resource_Unmap(g->atlas_ct_upload, 0u, NULL);
    COM_RELEASE(g->atlas_ct_upload);
    g->atlas_ct_upload = up;
    g->atlas_ct_upload_ptr = ptr;
    g->vox_upload_rows = cap;
    return true;
}
"@
 $lines[4205]+=@"

    if (need_ct && !vox_grow_upload(g, cy1-cy0)) {
        ui_text_mark_dirty_rgba_range(g->text, cy0, cy1);
        need_ct = ct_ready = false;
    }
"@
 $lines[4235]=$lines[4235].Replace('g->atlas_ct_upload_ptr + (size_t)cy0 * pitch','g->atlas_ct_upload_ptr')
 $lines[4246]='                .Offset = 0u,'
 # Two buffered frames. Keep draw limits and the existing fence checks. Triangle/image buffers grow on demand.
 $lines[47]='#define RING_COUNT 2u'
 $lines[48]='#define SWAPCHAIN_BUFFERS 2u'
 $lines[58]='#define INITIAL_TRIS 256u'
 $lines[60]='#define INITIAL_IMAGE_INSTS 128u'
 $lines[68]='#define UPLOAD_ALLOC_COUNT 2u'
}
# Expose a retained reference to the existing device cache. No HWND, COM apartment object or swapchain crosses threads.
$lines[704]+=@"

// Device bootstrap for the VOX package. Paired with ui_vox_release_device after the surface takes its reference.
uintptr_t ui_vox_prepare_device(void) {
    return (uintptr_t)shared_acquire(env_is_one("BLOOD_UI_FORCE_WARP"));
}
void ui_vox_release_device(uintptr_t token) {
    shared_release((UiWinShared *)token, env_is_one("BLOOD_UI_FORCE_WARP"));
}
"@
if($Trace){
 $lines[40]+=@"

#include <psapi.h>
static void mark_vox(const char* label) {
 static int frame;
 if (frame>0) return;
 LARGE_INTEGER t,f;
 QueryPerformanceCounter(&t);QueryPerformanceFrequency(&f);
 static long long start;
 if(!start)start=t.QuadPart;
 PROCESS_MEMORY_COUNTERS_EX p={0};
 p.cb=sizeof(p);
 K32GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p));
 FILE* log=fopen("vox-start.csv","a");
 if(log){
  fprintf(log,"%lu,%s,%.3f,%.3f,%.3f\n",GetCurrentProcessId(),label,(double)(t.QuadPart-start)*1000/f.QuadPart,p.WorkingSetSize/1048576.,p.PrivateUsage/1048576.);
  fclose(log);
 }
 if(!strcmp(label,"presented"))frame++;
}
"@
 $lines[517]='mark_vox("pso"); '+$lines[517]
 $lines[561]='mark_vox("factory"); '+$lines[561]
 $lines[573]='mark_vox("enumerate"); '+$lines[573]
 $lines[592]='mark_vox("device"); '+$lines[592]
 $lines[618]='mark_vox("queue"); '+$lines[618]
 $lines[625]='mark_vox("pipeline"); '+$lines[625]
 $lines[2127]='mark_vox("ring"); '+$lines[2127]
 $lines[2162]='mark_vox("atlas"); '+$lines[2162]
 $lines[2187]='mark_vox("swapchain"); '+$lines[2187]
 $lines[2191]='mark_vox("configured"); '+$lines[2191]
 $lines[2223]='mark_vox("start"); '+$lines[2223]
 $lines[2246]='mark_vox("calloc"); '+$lines[2246]
 $lines[2247]='mark_vox("text"); '+$lines[2247]
 $lines[2249]='mark_vox("gpu_objects"); '+$lines[2249]
 $lines[2257]='mark_vox("created"); '+$lines[2257]
 $lines[3821]='mark_vox("render"); '+$lines[3821]
 $lines[4343]='mark_vox("present"); '+$lines[4343]
 $lines[4344]='mark_vox("presented"); '+$lines[4344]
}
$text|Set-Content "$win/text_win.c" -Encoding utf8
$lines|Set-Content "$win/d3d12_win.c" -Encoding utf8
