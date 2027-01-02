#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <string>
using namespace std;
namespace fs=std::filesystem;
constexpr int W=770,H=500;
#include <iostream>
// Test-host mode only ever addresses this temporary, non-startup key.
struct StartupFixture {
 wstring path;
 HKEY key=nullptr;
 bool create(DWORD pid){
  path=L"Software\\VoxBloodD3D12.Test."+to_wstring(pid);
  DWORD d=0;
  if(RegCreateKeyEx(HKEY_CURRENT_USER,path.c_str(),0,nullptr,REG_OPTION_VOLATILE,KEY_QUERY_VALUE|KEY_SET_VALUE,nullptr,&key,&d))return false;
  if(d==REG_CREATED_NEW_KEY)return true;
  RegCloseKey(key);key=nullptr;return false;
 }
 ~StartupFixture(){if(key){RegCloseKey(key);RegDeleteKey(HKEY_CURRENT_USER,path.c_str());}}
};
int wmain(int argc,wchar_t** argv){
 wstring name=L"VoxSmoke"+to_wstring(GetTickCount64());
 HDESK desk=CreateDesktop(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
 if(!desk||!SetThreadDesktop(desk))return 2;
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 STARTUPINFO info{sizeof info};info.lpDesktop=name.data();PROCESS_INFORMATION pi{};
 wstring cmd=(argc==2&&wstring(argv[1])==L"--candidate"?L"dist\\Vox-next.exe":L"dist\\VoxBlood.exe")+wstring(L" --test-host --window");
 bool software=argc==2&&wstring(argv[1])==L"--software";
 if(software)cmd+=L" --software";
 if(!CreateProcess(nullptr,cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&info,&pi))return 3;
 HWND h=nullptr;
 auto state=[&](int k){return int(SendMessage(h,WM_APP+5,k,0));};
 auto test=[](bool ok,const char* msg){cout<<(ok?"PASS ":"FAIL ")<<msg<<endl;if(!ok)throw 1;};
 int fail=0;
 try{
  for(int i=0;i<140;i++){Sleep(60);h=FindWindow(L"VoxBlood.Dictation.Test.1",nullptr);if(h&&state(0)==10)break;}
  test(h&&state(0)==10,"native engine initialized on private desktop");
  HWND e=GetDlgItem(h,101);auto draft=[&](){wchar_t b[2048]{};SendMessage(e,WM_GETTEXT,2048,(LPARAM)b);return wstring(b);};
  RECT r{};GetClientRect(h,&r);
  // Queue input like desktop mouse events so the Blood event loop runs between down and up.
  auto mouse=[&](int id,int x,int y){PostMessage(h,id,id==WM_LBUTTONDOWN?MK_LBUTTON:0,MAKELPARAM(x*r.right/770,y*r.bottom/500));Sleep(220);};
  auto click=[&](int x,int y){SendMessage(h,WM_PAINT,0,0);Sleep(80);mouse(WM_LBUTTONDOWN,x,y);mouse(WM_LBUTTONUP,x,y);};
  cout<<"client "<<r.right<<" x "<<r.bottom<<" start edit "<<IsWindowVisible(e)<<" dpi "<<GetDpiForWindow(h)<<endl;
  SendMessage(h,WM_PAINT,0,0);Sleep(150);
  auto rounded=[&](){
    if(IsZoomed(h))return false;
    if(GetPropW(h,L"VoxBlood.NativeCorners"))return (GetWindowLongPtrW(h,GWL_STYLE)&WS_THICKFRAME)!=0;
    RECT client{};GetClientRect(h,&client);
    HRGN region=CreateRectRgn(0,0,0,0);
    bool valid=GetWindowRgn(h,region)==COMPLEXREGION;
    for(int x:{0,int(client.right)-1})for(int y:{0,int(client.bottom)-1})
      valid=valid&&!PtInRegion(region,x,y);
    valid=valid&&PtInRegion(region,client.right/2,0)&&PtInRegion(region,0,client.bottom/2);
    DeleteObject(region);return valid;
  };
  auto checkStrip=[&](){
    RECT client{};GetClientRect(h,&client);
    double scale=min(client.right/double(W),client.bottom/double(H));
    auto zone=[&](int x){
      POINT p{x,lround(28*scale)};ClientToScreen(h,&p);
      return SendMessage(h,WM_NCHITTEST,0,MAKELPARAM(p.x,p.y));
    };
    for(int x=lround(24*scale);x<=lround(67*scale);x++)if(zone(x)!=HTCLIENT)return false;
    return zone(lround(80*scale))==HTCAPTION && zone(lround(110*scale))==HTCAPTION;
  };
  test(rounded()&&checkStrip(),"custom corners and uninterrupted button strip next to draggable title");
  auto frames=[&](const wchar_t* prop){return reinterpret_cast<UINT_PTR>(GetProp(h,prop));};
  HWND panel=GetDlgItem(h,100);
  test(panel&&!IsWindowEnabled(panel)&&IsWindowVisible(panel)&&!(GetWindowLongPtr(h,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP),"DXGI child yields input and keeps native editors composited");
  auto asr=frames(L"asr_thread");
  test(asr!=0&&asr!=GetWindowThreadProcessId(h,nullptr),"TinyASR model and decoder owned by worker");
  test(!frames(L"hud_surface")&&!frames(L"gpu_hud"),"no overlay surface while idle");
  // Model a focus notification eaten by the native popup's modal message loop.
  click(590,128);
  HWND menu=FindWindow(L"#32768",nullptr);
  bool opened=menu&&IsWindowVisible(menu);
  bool pending=opened&&SetPropW(h,L"focus_pending",(HANDLE)1);
  PostMessage(h,WM_CANCELMODE,0,0);
  for(int i=0;i<100&&(IsWindowVisible(menu)||frames(L"focus_pending"));++i)Sleep(15);
  test(pending&&!IsWindowVisible(menu)&&!frames(L"focus_pending"),"lost focus notification recovers after popup");
  auto before=frames(L"gpu");
  test(before>0 && frames(L"adapter")== (software?2u:1u),"Blood UI D3D12 window submitted to DXGI");
  cout<<"D3D12 adapter "<<(frames(L"adapter")==1?"hardware":"WARP")<<endl;
  PostMessage(h,WM_NCLBUTTONDBLCLK,HTCAPTION,0);
  Sleep(280);
  test(IsZoomed(h)&&!rounded()&&checkStrip(),"maximize from title bar and keep window controls anchored");
  PostMessage(h,WM_NCLBUTTONDBLCLK,HTCAPTION,0);
  Sleep(280);
  test(!IsZoomed(h)&&rounded()&&checkStrip(),"restore from title bar");
  test(frames(L"gpu")>before,"GPU frames advanced through maximize and restore");
  click(56,28);test(IsIconic(h),"minimize with yellow button");
  PostMessage(h,WM_APP+3,0,0);Sleep(280);
  test(!IsIconic(h)&&rounded(),"restore after minimize");
  StartupFixture startup;
  test(startup.create(pi.dwProcessId),"isolated per-user registry fixture");
  click(100,176);test(!IsWindowVisible(e),"general tab");
  auto startupOn=[&]{return GetPropW(h,L"startup")!=nullptr;};
  constexpr auto name=L"VoxBloodD3D12";
  wchar_t value[300]={};DWORD bytes=sizeof value;
  test(!startupOn()&&!GetPropW(h,L"startup_note")&&RegQueryValueEx(startup.key,name,nullptr,nullptr,nullptr,nullptr)==ERROR_FILE_NOT_FOUND,"startup defaults off");
  click(709,160);
  wchar_t exe[32768]={};DWORD count=32768;
  test(QueryFullProcessImageName(pi.hProcess,0,exe,&count)&&RegGetValue(startup.key,nullptr,name,RRF_RT_REG_SZ,nullptr,value,&bytes)==0
       &&wstring(value)==L"\""+wstring(exe)+L"\" --tray"&&bytes==(wcslen(value)+1)*sizeof(wchar_t)&&startupOn(),"startup registers quoted Unicode executable and tray flag");
  click(100,134);click(100,176);
  test(startupOn(),"startup survives tab changes");
  click(334,160);
  test(!startupOn()&&RegQueryValueEx(startup.key,name,nullptr,nullptr,nullptr,nullptr)==ERROR_FILE_NOT_FOUND,"startup row removes registration");
  const wchar_t other[]=L"unrelated";
  test(RegSetValueEx(startup.key,name,0,REG_SZ,(BYTE*)other,sizeof other)==0,"place conflicting entry");
  click(709,160);bytes=sizeof value;
  test(!startupOn()&&GetPropW(h,L"startup_note")&&RegGetValue(startup.key,nullptr,name,RRF_RT_REG_SZ,nullptr,value,&bytes)==0&&wstring(value)==other,"unrelated registration is preserved");
  RegDeleteValue(startup.key,name);
  click(100,176);
  auto toggle=[&](){return GetPropW(h,L"toggle_shortcut")!=nullptr;};
  test(!toggle(),"hold is the default");
  click(674,288);test(toggle(),"select press");
  PostMessage(h,WM_APP+1,24,VK_F8);Sleep(200);test(state(6)==VK_F8,"custom shortcut");
  click(336,344);test(state(6)==VK_MBUTTON&&toggle(),"reset binding keeps activation");
  click(567,288);test(!toggle(),"select hold");
  click(674,288);test(toggle(),"return to press");
  for(int i=0;i<3;i++){PostMessage(h,WM_APP+1,23,i);Sleep(100);test(state(2)==i&&state(3)==0,"separate locale and speech");}
  click(100,222);
  HWND hud=FindWindow(L"STATIC",L"Vox test HUD");cout<<"hud exists "<<!!hud<<" edit "<<IsWindowVisible(e)<<" main "<<IsWindowVisible(h)<<endl;test(hud&&IsWindowVisible(hud),"overlay preview");
  auto hudFrames=frames(L"gpu_hud");
  Sleep(200);
  test(hudFrames>0&&frames(L"gpu_hud")>hudFrames,"Blood UI D3D12 HUD animation presented");
  test(frames(L"hud_surface")==1,"first preview creates GPU surface");
  click(100,264);
  Sleep(2100);
  test(!frames(L"hud_surface"),"hidden preview releases GPU surface");
  HWND term=GetDlgItem(h,201),aliases=GetDlgItem(h,202),search=GetDlgItem(h,203);
  auto fieldText=[](HWND f){wchar_t b[512]{};SendMessage(f,WM_GETTEXT,512,(LPARAM)b);return wstring(b);};
  auto wheel=[&](int ticks){SendMessage(h,WM_MOUSEWHEEL,MAKEWPARAM(0,ticks*WHEEL_DELTA),0);Sleep(90);};
  test(IsWindowVisible(search)&&!IsWindowVisible(term)&&state(8)==220,"search and all active spellings");
  click(545,148);
  test(IsWindowVisible(term)&&fieldText(term)==L"Blender"&&fieldText(aliases)==L"блендер","second column opens editor");
  click(551,418);
  wheel(-2);test(state(10)==2,"row wheel scroll");
  mouse(WM_LBUTTONDOWN,731,148);mouse(WM_MOUSEMOVE,731,384);mouse(WM_LBUTTONUP,731,384);
  test(state(10)==103,"drag scrollbar to last row");
  SendMessage(search,WM_SETTEXT,0,(LPARAM)L"гітхаб");
  // The Blood window callback queues edits to the controller.
  for(int i=0;i<50 && (state(10)!=0 || state(8)==220);i++)Sleep(10);
  test(state(10)==0&&state(8)>0&&state(8)<6,"filter variants and reset scroll");
  click(271,148);
  test(fieldText(term).starts_with(L"GitHub"),"search by Ukrainian pronunciation");
  click(551,418);
  SendMessage(search,WM_SETTEXT,0,(LPARAM)L"");
  click(271,420);test(state(11)==6,"categories manager");
  click(696,194);test(state(9)==178,"only AI turned off");
  click(696,153);test(state(9)==137,"CG independent");
  click(696,153);click(696,194);test(state(9)==220,"restore all categories");
  click(670,94);test(IsWindowVisible(term)&&!IsWindowVisible(aliases),"new category form");
  SendMessage(term,WM_SETTEXT,0,(LPARAM)L"Demo FX");
  click(680,418);test(state(11)==7&&state(8)==0&&IsWindowVisible(search),"create and browse empty category");
  click(685,94);
  SendMessage(term,WM_SETTEXT,0,(LPARAM)L"SceneForge");
  SendMessage(aliases,WM_SETTEXT,0,(LPARAM)L"сцена тест");
  click(681,418);
  auto lex=fs::path(L"build")/(L"test-words-"+to_wstring(pi.dwProcessId)+L".json");
  test(fs::exists(lex)&&state(8)==1&&state(9)==221,"assign and save custom word");
  click(271,420);wheel(-1);test(state(10)==1,"scroll custom groups");
  click(695,363);test(state(9)==220,"disable custom category");
  click(610,363);test(fieldText(term)==L"Demo FX","open rename");
  SendMessage(term,WM_SETTEXT,0,(LPARAM)L"Demo Studio");click(680,418);
  click(695,363);test(state(9)==221,"enable renamed category");
  click(278,363);test(state(8)==1,"renamed category retains entry");
  click(272,149);
  test(fieldText(term)==L"SceneForge"&&fieldText(aliases)==L"сцена тест","edit custom spelling");
  click(551,418);
  click(685,94);
  SendMessage(term,WM_SETTEXT,0,(LPARAM)L"VoxLexicon");
  SendMessage(aliases,WM_SETTEXT,0,(LPARAM)L"похвал; похвалы; похвала; похвалу; похвалой; похвалить; похвалил");
  click(679,418);test(state(8)==2&&state(9)==222,"save second term");
  click(270,420);click(611,363);
  test(fieldText(term)==L"Demo Studio","persisted category name");
  // Only confirm the expected owned dialog on this test's private desktop.
  click(270,420);
  HWND dialog=nullptr;
  for(int i=0;i<20&&!dialog;++i){dialog=FindWindow(L"#32770",L"Demo Studio");Sleep(40);}
  if(!dialog||GetWindow(dialog,GW_OWNER)!=h){
    if(dialog)PostMessage(dialog,WM_CLOSE,0,0);
    test(false,"owned category deletion prompt");
  }
  PostMessage(dialog,WM_COMMAND,IDYES,(LPARAM)GetDlgItem(dialog,IDYES));Sleep(340);
  test(state(11)==6&&state(9)==222,"delete category without losing its terms");
  click(273,363);test(state(8)==2,"former category entries are personal");
  click(100,135);test(IsWindowVisible(e)&&!IsWindowVisible(hud),"dictation tab");
  wstring sample;
  for(int i=0;i<60;i++)sample+=L"Проверяем перенос слов в ComfyUI и Blender при диктовке ";
  SendMessage(e,WM_SETTEXT,0,(LPARAM)sample.c_str());
  int lines=(int)SendMessage(e,EM_GETLINECOUNT,0,0);
  test(lines>15,"long document wraps");
  for(int i=1;i<lines;i++){
    auto at=SendMessage(e,EM_LINEINDEX,i,0);
    if(at<=0||at>=sample.size()||sample[at-1]!=L' ')test(false,"no broken words");
  }
  SendMessage(e,WM_VSCROLL,SB_BOTTOM,0);
  test(SendMessage(e,EM_GETFIRSTVISIBLELINE,0,0)>0,"vertical scroll and Cyrillic word boundaries");
  SendMessage(e,WM_SETTEXT,0,(LPARAM)L"Hello");
  auto middle=[&](){PostMessage(h,0x8051,0,0);PostMessage(h,0x8052,0,0);Sleep(180);};
  auto hotkey=[&](int id){PostMessage(h,WM_HOTKEY,id,0);Sleep(180);};
  test(toggle(),"activation survives language and tab changes");
  test(frames(L"model_resident")==1,"speech model starts resident by default");
  click(710,244);
  PostMessage(h,WM_TIMER,6,0);
  for(int i=0;i<100&&frames(L"model_resident");++i)Sleep(20);
  test(!frames(L"model_resident"),"sleep releases the speech model");
  middle();test(state(1)==1&&IsWindowVisible(hud)&&GetPropW(h,L"eligible")==h,"first click stays active and hook accepts next click");
  middle();test(state(1)!=1&&!GetPropW(h,L"eligible"),"second click stops and releases mouse hook eligibility");
  for(int i=0;i<300&&state(1);i++)Sleep(60);
  test(state(5)==20&&draft().find(L"VoxLexicon")!=wstring::npos,"press mode delivers corrected WAV");
  test(frames(L"model_resident")==1,"dictation wakes the model and decodes the WAV");
  click(710,244);
  PostMessage(h,WM_TIMER,6,0);
  Sleep(150);
  test(frames(L"model_resident")==1,"default mode prevents an idle unload");
  SendMessage(e,WM_SETTEXT,0,(LPARAM)L"Hello");
  PostMessage(h,WM_APP+1,24,VK_F8);Sleep(160);
  hotkey(1);test(state(1)==1,"press stays active without a held keyboard key");
  hotkey(2);test(state(1)==0&&draft()==L"Hello","Esc cancels and preserves draft");
  hotkey(1);hotkey(1);test(state(1)!=1,"second keyboard press stops");
  for(int i=0;i<300&&state(1);i++)Sleep(60);
  test(state(5)==20,"keyboard result delivered");
  PostMessage(h,WM_APP+1,24,VK_MBUTTON);Sleep(160);
  click(100,176);click(570,288);click(100,135);
  PostMessage(h,0x8051,0,0);Sleep(160);test(state(1)==1,"hold starts on down");
  PostMessage(h,0x8052,0,0);Sleep(160);test(state(1)!=1,"hold ends on release");
  for(int i=0;i<300&&state(1);i++)Sleep(60);
  SendMessage(e,WM_SETTEXT,0,(LPARAM)L"Hello");
  mouse(WM_LBUTTONDOWN,710,398);test(state(1)==1&&IsWindowVisible(hud),"hold on microphone");
  PostMessage(h,WM_APP+1,104,0);Sleep(130);mouse(WM_LBUTTONUP,710,398);
  test(draft()==L"Hello"&&!state(1),"cancel keeps draft");
  mouse(WM_LBUTTONDOWN,710,398);mouse(WM_LBUTTONUP,710,398);
  test(state(1)==2 && frames(L"hud_surface")==1,"HUD recreated on demand and WAV running");
  PostMessage(h,WM_APP+1,104,0);Sleep(130);
  test(!state(1)&&draft()==L"Hello","cancel in-flight decode without waiting for WAV");
  SendMessage(e,WM_SETTEXT,0,(LPARAM)L"");mouse(WM_LBUTTONDOWN,710,398);
  test(state(1)==1 && draft().empty(),"previous generation cannot deliver into new recording");
  mouse(WM_LBUTTONUP,710,398);test(state(1)!=1,"release ends recording");
  for(int i=0;i<300&&state(1);i++)Sleep(60);
  cout<<"WAV phase "<<state(1)<<" status "<<state(5)<<" characters "<<draft().size()<<endl;
  test(draft().find(L"VoxLexicon")!=wstring::npos&&state(5)==20,"Russian WAV decoded and dictionary replacement applied");
  test(draft().find(L"похвал")==wstring::npos,"only corrected spelling remains");
  click(712,35);mouse(WM_LBUTTONDOWN,710,398);test(!state(1),"paused");mouse(WM_LBUTTONUP,710,398);
  click(712,35);click(27,27);test(!IsWindowVisible(h),"hide");
  for(int i=0;i<300&&frames(L"adapter");++i)Sleep(10);
  test(!frames(L"gpu")&&!frames(L"adapter")&&!frames(L"hud_surface")&&state(0)==10,"tray releases graphics and keeps speech ready");
  PostMessage(h,WM_APP+2,1,WM_LBUTTONUP);
  for(int i=0;i<500&&(!IsWindowVisible(h)||!frames(L"gpu"));++i)Sleep(10);
  test(IsWindowVisible(h)&&frames(L"gpu")&&frames(L"adapter")== (software?2u:1u),"restore and present on requested adapter");
 }catch(...){fail=1;}
 if(h)PostMessage(h,WM_APP+1,0,0);
 if(WaitForSingleObject(pi.hProcess,6000)!=WAIT_OBJECT_0)fail=1;
 cout<<"RESULT "<<fail<<endl;return fail;
}
