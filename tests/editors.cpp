#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <thread>
#include <atomic>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;
namespace fs=std::filesystem;
static fs::path root;
static wstring testDesktop;
static void check(bool ok,const char* label){
 cout<<(ok?"PASS ":"FAIL ")<<label<<endl;
 if(!ok) throw 1;
}
template<class F> bool waitUntil(F f,int ms=5000){
 auto end=GetTickCount64()+ms;
 do {if(f())return true;Sleep(35);}while(GetTickCount64()<end);
 return false;
}
static DWORD pid(HWND h){DWORD p=0;GetWindowThreadProcessId(h,&p);return p;}
static wstring cls(HWND h){wchar_t b[128]={};GetClassName(h,b,128);return b;}
struct Child{
 PROCESS_INFORMATION p{};
 HWND h{};
 Child(const fs::path &exe,wstring args,const wchar_t* type){
   STARTUPINFO s{sizeof s};
   if(!testDesktop.empty())s.lpDesktop=testDesktop.data();
   wstring cmd=L"\""+exe.wstring()+L"\" "+args;
   if(!CreateProcess(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,exe.parent_path().c_str(),&s,&p))throw 1;
   CloseHandle(p.hThread);
   waitUntil([&]{
     for(HWND x=GetTopWindow(nullptr);x;x=GetWindow(x,GW_HWNDNEXT))
       if(pid(x)==p.dwProcessId&&cls(x)==type){h=x;return true;}
     return false;
   },7500);
 }
 ~Child(){
   if(h&&pid(h)==p.dwProcessId)PostMessage(h,cls(h)==L"VoxBlood.Dictation.Test.1"?WM_APP+1:WM_CLOSE,0,0);
   // Only our direct children, never an existing editor or user's tray instance.
   if(WaitForSingleObject(p.hProcess,1500)==WAIT_TIMEOUT)TerminateProcess(p.hProcess,1);
   CloseHandle(p.hProcess);
 }
};
HWND focus(HWND top){
 GUITHREADINFO g{sizeof g};
 if(GetForegroundWindow()!=top||!GetGUIThreadInfo(GetWindowThreadProcessId(top,nullptr),&g))return nullptr;
 return g.hwndFocus;
}
uintptr_t prop(HWND h,const wchar_t* s){return uintptr_t(GetProp(h,s));}
void activate(HWND top){
 if(GetForegroundWindow()!=top){
    auto owner=GetWindowThreadProcessId(GetForegroundWindow(),nullptr);
    auto me=GetCurrentThreadId();
    bool joined=owner&&AttachThreadInput(me,owner,TRUE);
    BringWindowToTop(top);
    SetForegroundWindow(top);
    if(joined)AttachThreadInput(me,owner,FALSE);
 }
 Sleep(350);
}
void exercise(bool npp){
 auto path=root/L"VOX-test.txt";
 if(npp)ofstream(path,ios::binary|ios::trunc)<<"test ";
 wchar_t sys[MAX_PATH];GetSystemDirectory(sys,MAX_PATH);
 Child editor(npp?root/L"npp/notepad++.exe":fs::path(sys)/L"charmap.exe",
   npp?L"-multiInst -nosession -noPlugin -noUpdater \""+path.wstring()+L"\"":L"",npp?L"Notepad++":L"#32770");
 auto top=editor.h;
 check(top&&waitUntil([&]{return IsWindowVisible(top);}),"new editor window by process ID");
 Sleep(500);
 activate(top);
 cout<<"foreground "<<(GetForegroundWindow()==top)<<" desktop active "<<(GetForegroundWindow()!=nullptr)<<endl;
 if(!npp){
   HWND field=nullptr;
   EnumChildWindows(top,[](HWND h,LPARAM p)->BOOL{
     auto c=cls(h);
     if(IsWindowVisible(h)&&IsWindowEnabled(h)&&(c==L"Edit"||c.starts_with(L"RichEdit")||c.starts_with(L"RICHEDIT"))&&!(GetWindowLongPtr(h,GWL_STYLE)&(ES_READONLY|ES_PASSWORD))){
        *reinterpret_cast<HWND*>(p)=h;return FALSE;
     }
     return TRUE;
   },LPARAM(&field));
   check(field!=nullptr,"Character Map text field");
   SendMessage(top,WM_NEXTDLGCTL,WPARAM(field),TRUE);
 }
 check(waitUntil([&]{return focus(top)&&pid(focus(top))==editor.p.dwProcessId;},1800),"test window has system focus");
 HWND field=focus(top);
 wcout<<L"focused class "<<cls(field)<<endl;
 if(npp){
   check(waitUntil([&]{return SendMessage(field,2006,0,0)==5;}),"Notepad++ finished loading");
   check(cls(field)==L"Scintilla"&&SendMessage(field,2006,0,0)==5,"Notepad++ owns only temporary document");
   SendMessage(field,2025,5,0);
 }else check(SendMessage(field,WM_GETTEXTLENGTH,0,0)==0,"empty control");
 auto length=[&]{return int(SendMessage(field,npp?2006:WM_GETTEXTLENGTH,0,0));};
 auto existing=FindWindow(L"VoxBlood.D3D12.Settings.1",nullptr);
 if(existing)cout<<"existing VOX eligibility="<<(GetProp(existing,L"eligible")==top)<<endl;
 for(int mode:{0,1,2}){
   if(!npp&&!mode)continue;
   cout<<(npp?"Notepad++":"Character Map")<<" mode "<<mode<<endl;
   ofstream out(root/L"dist/test-extensions.json");
   out<<R"({"own_rules":true,"rules":[)";
   if(mode)out<<R"({"name":")"<<(npp?"NOTEPAD++.EXE":"CHARMAP.EXE")<<R"(","mode":)"<<mode<<"}";
   out<<"]}";out.close();
   Child app(root/L"dist/VoxBlood.exe",L"--test-host --test-extensions --test-no-snapshots --tray",L"VoxBlood.Dictation.Test.1");
   auto h=app.h;
   check(h&&waitUntil([&]{return prop(h,L"engine")==10;}),"WAV fixture ready");
   check(prop(h,L"sample_rule")==mode,"correct rule loaded");
   check(focus(top)==field&&pid(top)==editor.p.dwProcessId&&SetProp(h,L"test_target",top),"pinned editor foreground");
   auto hud=FindWindow(L"STATIC",L"Vox test HUD");
   check(hud&&pid(hud)==app.p.dwProcessId,"overlay belongs to fixture");
   auto ready=[&]{return GetProp(h,L"eligible")==top;};
   auto down=[&]{check(focus(top)==field&&pid(top)==editor.p.dwProcessId,"test field remains focused");PostMessage(h,0x8051,WPARAM(top),0);};
   auto up=[&]{PostMessage(h,0x8052,0,0);};
   auto inactive=[&]{Sleep(430);return !ready()&&!prop(h,L"phase")&&!IsWindowVisible(hud);};
   int start=length();
   check(mode==2||(npp?start==5:start==0),"test editor still unchanged");
   if(npp){check(SendMessage(field,2570,0,0)==1,"single caret");}
   if(mode==2){
     check(inactive(),"block releases middle button");
     down();check(inactive()&&length()==start,"block rejects queued activation, no HUD or text");
     continue;
   }
   if(npp&&mode==1){
     SendMessage(field,2171,1,0);
     check(waitUntil(ready),"force is available on a read-only document");
     down();
     check(waitUntil([&]{return prop(h,L"phase")==1&&IsWindowVisible(hud);}),"read-only capture displays overlay");
     up();
     check(waitUntil([&]{return !prop(h,L"phase")&&!IsWindowVisible(hud);},12000)
       &&prop(h,L"status")==175&&prop(h,L"saved_result")&&length()==start,"read-only unchanged, result retained");
     SendMessage(field,2171,0,0);
     check(focus(top)==field,"test still focused after read-only check");
     check(waitUntil(ready),"writable again");
     down();check(waitUntil([&]{return IsWindowVisible(hud);}),"overlay before caret change");
     SendMessage(field,2025,0,0);up();
     check(waitUntil([&]{return !prop(h,L"phase")&&!IsWindowVisible(hud);},10000)&&length()==start,"caret moved, insertion cancelled");
     SendMessage(field,2025,start,0);
   }
   check(waitUntil(ready),"middle button eligible");
   down();
   check(waitUntil([&]{return prop(h,L"phase")==1&&IsWindowVisible(hud)&&prop(h,L"gpu_hud");}),"overlay visible and rendered during recording");
   check(focus(top)==field&&length()==start,"overlay leaves focus and content intact");
   up();
   check(waitUntil([&]{return !prop(h,L"phase")&&!IsWindowVisible(hud);},12000),"recording and HUD finished");
   int last=length(); auto stable=GetTickCount64();
   waitUntil([&]{if(length()!=last){last=length();stable=GetTickCount64();}return last>start&&GetTickCount64()-stable>750;},5000);
   if(focus(top)!=field){
     auto front=GetForegroundWindow();
     cout<<"foreground same pid "<<(pid(front)==editor.p.dwProcessId)<<" same top "<<(front==top)<<" fixture "<<(pid(front)==app.p.dwProcessId)<<endl;
     if(pid(front)==editor.p.dwProcessId){
       wchar_t title[120]={};GetWindowText(front,title,120);
       wcout<<"new window "<<cls(front)<<L" title "<<title<<L" focused "<<cls(focus(front))<<endl;
     }
   }
   cout<<"status "<<prop(h,L"status")<<" length "<<start<<" -> "<<length()<<endl;
   check(prop(h,L"status")==20&&length()>start&&focus(top)==field,"final transcription inserted");
   if(npp){
      SendMessage(top,WM_COMMAND,41006,0);
      Sleep(160);
      ifstream file(path,ios::binary);string text((istreambuf_iterator<char>(file)),{});
      cout<<"saved "<<text.size()<<" bytes, document "<<length()<<" bytes"<<endl;
      check(text.starts_with("test ")&&text.size()==length()&&text.find("\xd0",start)!=string::npos,"UTF-8 Cyrillic saved to temporary file");
      if(mode==0){
         SendMessage(field,2160,5,length()); // SCI_SETSEL
         SendMessage(field,2180,0,0); // SCI_CLEAR, leave original prefix
         check(length()==5,"reset temporary buffer");
      }
   }
 }
}
void browser(fs::path exe,bool live){
 auto suffix=to_wstring(GetTickCount64());
 wstring tag=L"VOX-local-"+suffix+L"-";
 auto profile=root/(L"browser-"+suffix);
 wstring flags=L"--no-first-run --no-default-browser-check --disable-background-networking --disable-sync --disable-background-mode --user-data-dir=\""+profile.wstring()+L"\" --app=\"file:///"+(root/L"editor-fields.html").generic_wstring()+L"#"+suffix+L"\"";
 Child web(exe,flags,L"Chrome_WidgetWin_1");
 auto title=[](HWND h){wchar_t b[260]={};GetWindowText(h,b,260);return wstring(b);};
 check(waitUntil([&]{
   for(auto x=GetTopWindow(nullptr);x;x=GetWindow(x,GW_HWNDNEXT))
      if(cls(x)==L"Chrome_WidgetWin_1"&&IsWindowVisible(x)&&title(x).starts_with(tag)){web.h=x;return true;}
   return false;
 },12000),"private browser and local fixture");
 auto top=web.h;
 struct CloseFixture { HWND h;wstring tag;~CloseFixture(){wchar_t b[140]={};GetWindowText(h,b,140);if(wstring(b).starts_with(tag))PostMessage(h,WM_CLOSE,0,0);}} cleanup{top,tag};
 DWORD owner=pid(top);
 activate(top);
 auto pinned=[&]{return GetForegroundWindow()==top&&pid(top)==owner&&title(top).starts_with(tag);};
 check(pinned(),"local page focused");
 wcout<<L"browser field class "<<cls(focus(top))<<endl;
 for(int mode:{0,1,2}){
   cout<<"browser mode "<<mode<<endl;
   ofstream out(root/L"dist/test-extensions.json");
   out<<R"({"own_rules":true,"rules":[)";
   if(mode)out<<R"({"name":")"<<exe.filename().string()<<R"(","mode":)"<<mode<<"}";
   out<<"]}";out.close();
   Child host(root/L"dist/VoxBlood.exe",L"--test-host --test-extensions --test-no-snapshots --tray",L"VoxBlood.Dictation.Test.1");
   HWND h=host.h;
   check(h&&waitUntil([&]{return prop(h,L"engine")==10;})&&prop(h,L"sample_rule")==mode,"engine and browser rule");
   check(pinned()&&SetProp(h,L"test_target",top),"pinned local browser");
   auto hud=FindWindow(L"STATIC",L"Vox test HUD");
   check(hud&&pid(hud)==host.p.dwProcessId,"HUD handle");
   auto ready=[&]{return GetProp(h,L"eligible")==top;};
   auto go=[&](wstring id,bool allowed){
      if(!id.empty()){
         check(pinned(),"focus inside temporary profile");
         auto f=focus(top);
         PostMessage(f,WM_KEYDOWN,VK_TAB,0x000f0001);
         PostMessage(f,WM_KEYUP,VK_TAB,0xc00f0001);
         check(waitUntil([&]{return title(top).starts_with(tag+id+L"-");},1500),"Tab reached next field");
      }
      Sleep(600);
      wcout<<L"field "<<title(top).substr(tag.size(),15)<<endl;
      check(pinned(),"expected focus");
      if(allowed)check(waitUntil(ready,3200),"eligible");
      else check(!ready(),"ignored");
   };
   auto feed=[&](int id){SetProp(h,L"sci_feed",HANDLE(INT_PTR(id)));};
   auto drafts=[&](wstring id){
      for(auto [action,label]:{pair{5,L"one"},pair{6,L"two"},pair{4,L"short"}}){
         feed(action);
         bool ok=waitUntil([&]{return pinned()&&title(top).starts_with(tag+id+L"-"+label);},2500);
         if(!ok)wcout<<L"expected "<<label<<L", got "<<title(top).substr(min(tag.size(),title(top).size()),18)<<L" phase "<<prop(h,L"phase")<<endl;
         check(ok&&prop(h,L"phase")==1,"updated and corrected draft before release");
      }
   };
   auto dictate=[&](wstring id){
      check(pinned()&&title(top).starts_with(tag+id+L"-")&&ready(),"editable field active");
      if(live){
         RemoveProp(h,L"sci_sent");
         feed(5);
      }
      PostMessage(h,0x8051,WPARAM(top),0);
      check(waitUntil([&]{return prop(h,L"phase")==1&&IsWindowVisible(hud);}),"recording overlay");
      if(live){
         drafts(id);
         PostMessage(h,WM_APP+1,104,0);
         check(waitUntil([&]{return pinned()&&!prop(h,L"phase")&&title(top).starts_with(tag+id+L"-0");}),"cancel removes draft");
         check(waitUntil(ready),"ready for WAV");
         bool wave=id==L"rich";
         feed(wave?1:5);
         PostMessage(h,0x8051,WPARAM(top),0);
         check(waitUntil([&]{return prop(h,L"phase")==1;}),"restart capture");
         if(wave){
            auto last=title(top);int changes=0;auto start=GetTickCount64();
            while(pinned()&&prop(h,L"phase")==1&&!prop(h,L"sci_sent")&&GetTickCount64()-start<24000){
               auto current=title(top);
               if(current!=last){changes++;last=current;}
               Sleep(32);
            }
            cout<<"live WAV changes "<<changes<<endl;
            check(changes>=3&&prop(h,L"sci_sent")&&prop(h,L"phase")==1,"WAV streamed before release");
         }else drafts(id);
      }
      PostMessage(h,0x8052,0,0);
      check(waitUntil([&]{return !prop(h,L"phase");},12000),"decode finished");
      cout<<"status "<<prop(h,L"status")<<endl;
      check(prop(h,L"status")==20&&waitUntil([&]{return title(top).starts_with(tag+id+L"-same");}),"matching Cyrillic transcription");
   };
   if(mode==0){
      go(L"",true);dictate(L"plain");
      go(L"secret",false);check(title(top).starts_with(tag+L"secret-0"),"password stays empty");go(L"locked",false);go(L"button",false);
      go(L"rich",true);dictate(L"rich");
   }else if(mode==1){
      go(L"line",true);dictate(L"line");
      go(L"valueOnly",true);
      if(live){
         SetProp(h,L"no_range",HANDLE(1));
         dictate(L"valueOnly");
         RemoveProp(h,L"no_range");
      }
      go(L"blank",true);
      if(live)feed(5);
      auto before=title(top);
      PostMessage(h,0x8051,WPARAM(top),0);
      check(waitUntil([&]{return prop(h,L"phase")==1&&IsWindowVisible(hud);}),"forced activation without editor");
      PostMessage(h,0x8052,0,0);
      check(waitUntil([&]{return !prop(h,L"phase");},12000)&&prop(h,L"status")==175&&prop(h,L"saved_result")&&before==title(top),"no blind input, result saved");
      check(pinned(),"still on button");
      PostMessage(h,0x8051,WPARAM(top),0);
      check(waitUntil([&]{return prop(h,L"phase")==1&&IsWindowVisible(hud);}),"start before selecting field");
      go(L"late",false);
      if(live)drafts(L"late");
      PostMessage(h,0x8052,0,0);
      check(waitUntil([&]{return !prop(h,L"phase");},12000)&&prop(h,L"status")==20&&waitUntil([&]{return title(top).starts_with(tag+L"late-same");}),"insert after field appears");
   }else{
      go(L"",false);
      PostMessage(h,0x8051,WPARAM(top),0);Sleep(500);
      check(!prop(h,L"phase")&&!IsWindowVisible(hud),"blocked browser cannot record");
   }
 }
}
static void native_field(bool rich,int mode){
 cout<<(rich?"RichEdit":"Edit")<<" mode "<<mode<<endl;
 atomic<HWND> window{};
 jthread ui([&](stop_token done){
    auto desktop=OpenDesktop(testDesktop.c_str(),0,FALSE,GENERIC_ALL);
    if(!desktop||!SetThreadDesktop(desktop))return;
    if(rich)LoadLibrary(L"Msftedit.dll");
    auto parent=CreateWindow(L"STATIC",L"VOX temporary editor",WS_OVERLAPPEDWINDOW|WS_VISIBLE,20,20,600,240,nullptr,nullptr,nullptr,nullptr);
    auto field=CreateWindow(rich?L"RICHEDIT50W":L"EDIT",L"left | right",WS_CHILD|WS_VISIBLE|ES_MULTILINE,10,10,540,180,parent,HMENU(101),nullptr,nullptr);
    SetFocus(field);SendMessage(field,EM_SETSEL,5,5);
    window.store(parent);
    while(!done.stop_requested()){
       MSG m{};
       while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}
       MsgWaitForMultipleObjects(0,nullptr,FALSE,20,QS_ALLINPUT);
    }
    DestroyWindow(parent);
 });
 check(waitUntil([&]{return window.load()!=nullptr;}),"created native test window");
 auto top=window.load(), field=GetDlgItem(top,101);
 auto read=[&]{wchar_t buf[2048]={};SendMessage(field,WM_GETTEXT,2048,LPARAM(buf));return wstring(buf);};
 check(read()==L"left | right","native buffer baseline");
 ofstream(root/L"dist/test-extensions.json")<<(mode?R"({"own_rules":true,"rules":[{"name":"editors.exe","mode":1}]})":R"({"own_rules":true})");
 Child app(root/L"dist/VoxBlood.exe",L"--test-host --test-extensions --test-no-snapshots --tray",L"VoxBlood.Dictation.Test.1");
 HWND h=app.h;
 check(h&&waitUntil([&]{return prop(h,L"engine")==10;})&&prop(h,L"sample_rule")==mode,"VOX correct rule");
 SetProp(h,L"test_target",top);SetProp(h,L"sci_isolated",HANDLE(1));
 auto feed=[&](int n){SetProp(h,L"sci_feed",HANDLE(INT_PTR(n)));};
 auto start=[&](int n){
    check(waitUntil([&]{return GetProp(h,L"eligible")==top;}),"native field eligible");
    feed(n);PostMessage(h,0x8051,WPARAM(top),0);
    check(waitUntil([&]{return prop(h,L"phase")==1;}),"capture active");
 };
 auto cancel=[&]{PostMessage(h,WM_APP+1,104,0);check(waitUntil([&]{return !prop(h,L"phase");}),"cancelled");};
 auto expect=[&](wstring v){
    bool ok=waitUntil([&]{return read()==L"left "+v+L"| right";},1800);
    if(!ok)cout<<"native length "<<read().size()<<" status "<<prop(h,L"status")<<endl;
    check(ok&&prop(h,L"phase")==1,"live correction preserves adjacent text");
 };
 start(2);expect(L"Привет 😀 мост");
 feed(3);expect(L"Привет 😀 море");
 feed(4);expect(L"Привет");
 cancel();check(read()==L"left | right","cancel restored original");
 SendMessage(field,EM_SETSEL,0,5);start(5);Sleep(250);
 check(read()==L"left | right","selection is not overwritten during speech");cancel();
 SendMessage(field,EM_SETSEL,5,5);
 if(mode){
    start(1);auto since=GetTickCount64();int changes=0;auto previous=read();
    while(prop(h,L"phase")==1&&!prop(h,L"sci_sent")&&GetTickCount64()-since<20000){
       auto now=read();if(now!=previous){previous=now;changes++;}
       Sleep(28);
    }
    cout<<"live WAV changes "<<changes<<endl;
    check(changes>=3&&prop(h,L"phase")==1&&prop(h,L"sci_sent"),"native streaming before release");
    PostMessage(h,0x8052,0,0);
    check(waitUntil([&]{return !prop(h,L"phase");},12000)&&prop(h,L"status")==20,"native completion");
    ifstream in(root/L"dist/reference.txt",ios::binary);
    string result((istreambuf_iterator<char>(in)),{});
    wchar_t out[2048]={};
    check(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,result.c_str(),-1,out,2048)>100&&read()==L"left "+wstring(out)+L"| right","exact native transcription");
 }else{
    start(5);expect(L"Привет мир");
    auto before=read();SendMessage(field,EM_SETSEL,0,0);feed(6);Sleep(350);
    cancel();check(read()==before,"moved caret prevents corrections and rollback");
 }
}
static void scintilla(){
 auto path=root/L"live.txt";
 ofstream(path,ios::binary|ios::trunc)<<"left | right";
 Child editor(root/L"npp/notepad++.exe",L"-multiInst -nosession -noPlugin -noUpdater \""+path.wstring()+L"\"",L"Notepad++");
 HWND top=editor.h,field=nullptr;
 check(top&&waitUntil([&]{
   GUITHREADINFO g{sizeof g};
   if(!GetGUIThreadInfo(GetWindowThreadProcessId(top,nullptr),&g))return false;
   field=g.hwndFocus;
   return field&&cls(field)==L"Scintilla"&&pid(field)==editor.p.dwProcessId&&SendMessage(field,2006,0,0)==12;
 }),"isolated Notepad++ with a focused UTF-8 buffer");
 auto msg=[&](UINT id,WPARAM w=0,LPARAM l=0){return SendMessage(field,id,w,l);};
 auto read=[&](){
    string data;
    auto size=msg(2006);
    for(int i=0;i<size&&i<3000;i++)data+=char(msg(2007,i)&255);
    return data;
 };
 const string original="left | right";
 for(int mode:{0,1}){
   cout<<"mode "<<mode<<endl;
   ofstream(root/L"dist/test-extensions.json")<<(mode?R"({"own_rules":true,"rules":[{"name":"Notepad++.exe","mode":1}]})":R"({"own_rules":true})");
   Child app(root/L"dist/VoxBlood.exe",L"--test-host --test-extensions --test-no-snapshots --tray",L"VoxBlood.Dictation.Test.1");
   HWND h=app.h;
   check(h&&waitUntil([&]{return prop(h,L"engine")==10;})&&prop(h,L"sample_rule")==mode,"VOX loaded correct rule");
   SetProp(h,L"test_target",top);SetProp(h,L"sci_isolated",HANDLE(1));
   auto phase=[&]{return prop(h,L"phase");};
   auto feed=[&](int id){SetProp(h,L"sci_feed",HANDLE(INT_PTR(id)));};
   auto down=[&](int id){
     check(waitUntil([&]{return GetProp(h,L"eligible")==top;}),"eligible before activation");
     feed(id);PostMessage(h,0x8051,WPARAM(top),0);
     check(waitUntil([&]{return phase()==1&&prop(h,L"gpu_hud")!=0;}),"overlay and recording active");
   };
   auto cancel=[&]{PostMessage(h,WM_APP+1,104,0);check(waitUntil([&]{return !phase();}),"cancel finished");};
   auto expect=[&](string value){
     const string wanted="left "+value+"| right";
     bool ok=waitUntil([&]{return msg(2006)==wanted.size()&&read()==wanted;},1800);
     if(!ok)cout<<"phase="<<phase()<<" status="<<prop(h,L"status")<<" bytes="<<msg(2006)<<" pos="<<msg(2008)<<" anchor="<<msg(2009)<<endl;
     check(ok&&phase()==1,"draft before release with untouched adjacent text");
   };
   msg(2025,5);
   down(2);expect("Привет 😀 мост");
   feed(3);expect("Привет 😀 море");
   feed(4);expect("Привет");
   cancel();check(read()==original&&msg(2008)==5,"cancel removes only dictated text");
   msg(2160,0,5);down(2);Sleep(320);
   check(read()==original&&msg(2009)==0&&msg(2008)==5,"no draft over original selection");
   cancel();msg(2025,5);
   down(1);
   int changes=0;auto prev=msg(2006);auto start=GetTickCount64();
   while(phase()==1&&!prop(h,L"sci_sent")&&GetTickCount64()-start<20000){
      auto size=msg(2006);
      if(size!=prev){prev=size;changes++;if(changes==1)cout<<"first live change ms "<<GetTickCount64()-start<<endl;}
      Sleep(24);
   }
   cout<<"changes before release "<<changes<<endl;
   check(changes>=3&&phase()==1&&prop(h,L"sci_sent"),"TinyASR updated the document during WAV playback");
   PostMessage(h,0x8052,0,0);
   check(waitUntil([&]{return phase()==0;},12000)&&prop(h,L"status")==20,"final result delivered");
   ifstream in(root/L"dist/reference.txt",ios::binary);
   string result((istreambuf_iterator<char>(in)),{});
   check(result.size()>100&&read()=="left "+result+"| right","exact final decoder output without duplicates");
   msg(2160,5,5+result.size());msg(2180);
   check(read()==original,"restore test buffer");
   down(2);expect("Привет 😀 мост");
   auto unchanged=read();msg(2025,0);feed(3);
   check(waitUntil([&]{return phase()==0;},12000)&&read()==unchanged&&msg(2008)==0,"caret change stops writing");
   msg(2160,5,5+unchanged.size()-original.size());msg(2180);msg(2025,5);
   check(read()==original,"neighbours preserved");
 }
 msg(2014);
}
int wmain(int argc,wchar_t** argv){
 if(argc<2||argc>4)return 2;
 if(argc==3&&(wstring(argv[2])==L"--scintilla"||wstring(argv[2])==L"--native")){
   root=argv[1];
   if(!fs::exists(root/L"npp/doLocalConf.xml")||!fs::exists(root/L"app/fixture.blood"))return 3;
   testDesktop=L"VoxSci"+to_wstring(GetTickCount64());
   auto desk=CreateDesktop(testDesktop.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
   if(!desk||!SetThreadDesktop(desk))return 5;
   try{
     if(wstring(argv[2])==L"--native"){for(bool rich:{false,true})for(int mode:{0,1})native_field(rich,mode);}
     else scintilla();
     return 0;
   }catch(...){return 1;}
 }
 LASTINPUTINFO li{sizeof li};
 if(!waitUntil([&]{return GetLastInputInfo(&li)&&GetTickCount()-li.dwTime>8000;},60000)){
   cout<<"SKIP active desktop"<<endl;return 4;
 }
 root=argv[1];
 if(!fs::exists(root/L"npp/doLocalConf.xml")||!fs::exists(root/L"dist/stamp.ok"))return 3;
 int fail=0;
 if(argc>=3){try{browser(argv[2],argc==4);return 0;}catch(...){return 1;}}
 for(bool npp:{true,false})try{exercise(npp);}catch(...){fail=1;}
 return fail;
}
