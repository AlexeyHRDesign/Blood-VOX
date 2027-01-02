// External benchmark for VOX 0.3.0. No code injected into the tested programs.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <mmsystem.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <filesystem>
#include <map>
#include <algorithm>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace std;
using namespace chrono;
namespace fs=std::filesystem;
double now(){return duration<double,milli>(steady_clock::now().time_since_epoch()).count();}
void require(bool ok,const char* msg){if(!ok)throw runtime_error(msg);}
void pauseTo(double t){while(now()<t) Sleep(1);}
const char* names[]={"original","blood","d3d12"};
wstring root;
struct App {
 PROCESS_INFORMATION proc{};
 HWND h=nullptr,edit=nullptr,search=nullptr,hud=nullptr;
 int v; RECT r{};double shown,ready;
 App(int i):v(i){}
 LRESULT send(UINT id,WPARAM k=0){
   DWORD_PTR res=0;
   require(SendMessageTimeout(h,id,k,0,SMTO_BLOCK|SMTO_ABORTIFHUNG,10000,&res),"message timeout");
   return res;
 }
 int state(int k){return int(send(WM_APP+5,k));}
 template<class F>void until(F f,const char* msg,double timeout=10000){
   double deadline=now()+timeout;
   while(!f()){
    if(now()>deadline||WaitForSingleObject(proc.hProcess,0)!=WAIT_TIMEOUT)throw runtime_error(msg);
    Sleep(1);
   }
 }
 void start(wstring& desk,fs::path custom={},wstring flags=L"",bool hidden=false){
   fs::path dir=fs::path(root)/(v==0?L"Vox":v==1?L"Vox Blood":L"Vox Blood D3D12")/L"dist";
   if(!custom.empty())dir=fs::absolute(custom);
   auto exe=(dir/(v?L"VoxBlood.exe":L"Vox.exe")).wstring();
   wstring cmd=L"\""+exe+L"\" --test-host"+flags;
   STARTUPINFO info{sizeof info};if(!desk.empty())info.lpDesktop=desk.data();
   auto t=now();
   require(CreateProcess(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&info,&proc),"CreateProcess");
   until([&]{
     auto window=FindWindow(v?L"VoxBlood.Dictation.Test.1":L"Vox.Dictation.Test.1",nullptr);
     DWORD pid=0;if(window)GetWindowThreadProcessId(window,&pid);
     if(pid!=proc.dwProcessId)return false;
     h=window;return hidden||IsWindowVisible(h)!=0;
   },"window timeout");
   shown=hidden?0:now()-t;
   until([&]{return state(0)==10;},"model timeout");
   ready=now()-t;
   edit=GetDlgItem(h,101);search=GetDlgItem(h,203);
   hud=FindWindow(L"STATIC",L"Vox test HUD");
   DWORD pid=0;if(hud)GetWindowThreadProcessId(hud,&pid);
   require(edit&&search&&pid==proc.dwProcessId&&GetClientRect(h,&r),"controls missing");
 }
 void locale(){
   PostMessage(h,WM_APP+1,23,0);
   until([&]{return state(2)==0;},"locale");Sleep(200);
   require(state(3)==0&&state(9)==220,"dictionary / language mismatch");
 }
 void button(bool down,int x,int y){
   require(PostMessage(h,down?WM_LBUTTONDOWN:WM_LBUTTONUP,down?MK_LBUTTON:0,MAKELPARAM(x*r.right/770,y*r.bottom/500)),"button");
 }
 void click(int y){button(true,100,y);button(false,100,y);}
 ~App(){
   if(h)PostMessage(h,WM_APP+1,0,0);
   if(proc.hProcess){
    if(WaitForSingleObject(proc.hProcess,6500)==WAIT_TIMEOUT){cerr<<"test child stuck\n";TerminateProcess(proc.hProcess,3);}
    CloseHandle(proc.hThread);CloseHandle(proc.hProcess);
   }
 }
};
using Raw=map<wstring,long long>;
struct Counters{
 PDH_HQUERY q{};PDH_HCOUNTER eng{},vram{},shared{};
 wstring key;
 Counters(DWORD pid){
   key=L"pid_"+to_wstring(pid)+L"_";
   require(!PdhOpenQuery(nullptr,0,&q),"PdhOpenQuery");
   add(eng,L"\\GPU Engine(*)\\Running Time");
   add(vram,L"\\GPU Process Memory(*)\\Dedicated Usage");
   add(shared,L"\\GPU Process Memory(*)\\Shared Usage");
   collect();
 }
 void add(PDH_HCOUNTER& c,const wchar_t* path){
   auto ret=PdhAddEnglishCounter(q,path,0,&c);
   if(ret)wcerr<<path<<" status "<<hex<<ret<<dec<<endl;
   require(!ret,"PDH add");
 }
 void collect(){require(!PdhCollectQueryData(q),"PDH collect");}
 Raw read(PDH_HCOUNTER c){
   DWORD bytes=0,count=0;
   auto ret=PdhGetRawCounterArray(c,&bytes,&count,nullptr);
   require(ret==PDH_MORE_DATA,"PDH sizes");
   vector<unsigned char> b(bytes);
   auto it=(PDH_RAW_COUNTER_ITEM*)b.data();
   require(!PdhGetRawCounterArray(c,&bytes,&count,it),"PDH array");
   Raw data;
   for(DWORD i=0;i<count;i++){
     wstring name=it[i].szName;
     if(name.rfind(key,0)==0&&it[i].RawValue.CStatus<=1)data[name]=it[i].RawValue.FirstValue;
   }
   return data;
 }
 ~Counters(){PdhCloseQuery(q);}
};
double mb(unsigned long long n){return double(n)/1048576;}
double total(const Raw& r){unsigned long long n=0;for(auto& p:r)n+=p.second;return mb(n);}
struct Snap{
 ULONGLONG cycles=0;
 double t,cpu,ws,priv,commit,peak,vram,shared;Raw gpu;
 Snap(App& a,Counters& q){
   q.collect();
   t=now();
   FILETIME c,x,k,u;
   auto count=[](FILETIME f){return ((ULONGLONG)f.dwHighDateTime<<32)+f.dwLowDateTime;};
   require(GetProcessTimes(a.proc.hProcess,&c,&x,&k,&u),"times");
   require(QueryProcessCycleTime(a.proc.hProcess,&cycles),"cycles");
   cpu=(count(k)+count(u))/10000.;
   PROCESS_MEMORY_COUNTERS_EX2 m{}; m.cb=sizeof m;
   require(GetProcessMemoryInfo(a.proc.hProcess,(PROCESS_MEMORY_COUNTERS*)&m,sizeof m),"memory");
   ws=mb(m.WorkingSetSize);priv=mb(m.PrivateWorkingSetSize);commit=mb(m.PrivateUsage);peak=mb(m.PeakWorkingSetSize);
   gpu=q.read(q.eng);vram=total(q.read(q.vram));shared=total(q.read(q.shared));
 }
};
ofstream out,ui;
void bench(int v,int run,wstring& desk,bool full,int secondsPerPhase){
 App a(v);a.start(desk);
 string id=to_string(run)+","+names[v]+","+to_string(a.proc.dwProcessId)+",";
 auto record=[&](string phase){out<<id<<phase<<","<<a.shown<<","<<a.ready<<","<<a.r.right<<","<<a.r.bottom;};
 record("launch");out<<",,,,,,,,,,,,,,,"<<endl;
 cout<<id<<a.shown<<" / "<<a.ready<<endl;
 if(!full){Sleep(120);return;}
 a.locale();
 Counters q(a.proc.dwProcessId);
 auto report=[&](string phase,Snap& start,double maxPing=0,int chars=0){
   Snap end(a,q);
   double dt=end.t-start.t,cpu=(end.cpu-start.cpu)*100/dt/GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
   double maxbusy=0;wstring engine=L"-";
   for(auto& [name,value]:end.gpu){
     double busy=(value-start.gpu[name])/10000.*100/dt;
     if(busy>maxbusy){maxbusy=busy;engine=name.substr(name.find(L"engtype_")+8);}
   }
   record(phase);
   out<<","<<dt<<","<<cpu<<","<<(end.cpu-start.cpu)<<","<<end.ws<<","<<end.priv<<","<<end.commit<<","<<end.peak
      <<","<<maxbusy<<","<<(engine==L"-"?"-":engine==L"3D"?"3D":"other")<<","<<end.vram<<","<<end.shared<<","<<end.gpu.size()<<","<<maxPing<<","<<chars<<","<<(end.cycles-start.cycles)/1000./dt<<endl;
   cout<<phase<<" cpu="<<cpu<<" ws="<<end.ws<<" GPU="<<maxbusy<<" VRAM="<<end.vram<<" nodes="<<end.gpu.size()<<" ping="<<maxPing<<endl;
 };
 Sleep(400);
 Snap idle(a,q);Sleep(secondsPerPhase*1000);report("idle",idle);
 auto flip=[&](bool dict){
   double t=now();a.click(dict?264:135);
   a.until([&]{return !!IsWindowVisible(a.search)==dict&&!!IsWindowVisible(a.edit)!=dict;},"tab");
   auto visible=now();
   a.send(WM_NULL);
   auto ack=now();
   ui<<id<<(dict?"dictionary":"dictation")<<","<<visible-t<<","<<ack-t<<endl;
 };
 flip(true);Sleep(170);flip(false);Sleep(170);
 Snap navigation(a,q);
 int flips=secondsPerPhase==1?10:30;
 for(int i=0;i<flips;i++){flip(i%2==0);pauseTo(navigation.t+(i+1)*100.);}
 report("navigation",navigation);
 a.click(222);a.until([&]{return !!IsWindowVisible(a.hud);},"HUD");Sleep(400);
 auto frames=[&]{return (uintptr_t)GetProp(a.h,L"gpu_hud");};auto f=frames();
 Snap overlay(a,q);Sleep(secondsPerPhase*1000);report("overlay",overlay);
 require(IsWindowVisible(a.hud)&&(v!=2||frames()>f),"stalled HUD");
 if(v==2)cout<<"HUD frames: "<<frames()-f<<endl;
 a.click(135);a.until([&]{return IsWindowVisible(a.edit)&&!IsWindowVisible(a.hud);},"return");Sleep(250);
 a.button(true,710,398);a.until([&]{return a.state(1)==1;},"start WAV");Sleep(120);
 Snap decode(a,q);
 a.button(false,710,398);double worst=0;
 for(;;){
   Sleep(5);double t=now();int state=a.state(1);worst=max(worst,now()-t);
   if(!state)break;
   require(now()-decode.t<20000,"decode timeout");
 }
 wchar_t buf[2048]{};int chars=(int)SendMessage(a.edit,WM_GETTEXT,2048,(LPARAM)buf);
 cout<<"decoded "<<chars<<" status "<<a.state(5)<<endl;
 require(chars>10&&a.state(5)==20,"WAV result");report("decode",decode,worst,chars);
 Sleep(350);Snap after(a,q);Sleep(700);report("after",after);
}

int wmain(int argc,wchar_t** argv){
 try{
  require(argc==3,"bench <pilot|all> <output-prefix>");
  root=(fs::current_path()/L"samples").wstring();
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  auto name=L"VoxPerf"+to_wstring(GetTickCount64());
  HDESK d=CreateDesktop(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
  require(d&&SetThreadDesktop(d),"private desktop");
  timeBeginPeriod(1);
  out.open(fs::path(wstring(argv[2])+L".csv"));ui.open(fs::path(wstring(argv[2])+L"-ui.csv"));
  out<<fixed<<setprecision(5)<<"round,app,pid,phase,show_ms,ready_ms,width,height,duration_ms,cpu_pct,cpu_ms,ws_mib,private_ws_mib,commit_mib,peak_ws_mib,gpu_pct,engine,dedicated_mib,shared_mib,nodes,max_ping_ms,chars,mcycles_s"<<endl;
  ui<<fixed<<setprecision(5)<<"round,app,pid,tab,visible_ms,ack_ms"<<endl;
  if(wstring(argv[1])==L"pilot"){
    for(int v:{2,0,1})bench(v,0,name,true,1);
  }else{
    for(int r=1;r<=9;r++)for(int i=0;i<3;i++){
      bench((r-1+i)%3,r,name,r==1||r==5||r==9,5);Sleep(180);
    }
  }
  timeEndPeriod(1);return 0;
 }catch(exception& e){cerr<<e.what()<<" error "<<GetLastError()<<endl;return 1;}
}
