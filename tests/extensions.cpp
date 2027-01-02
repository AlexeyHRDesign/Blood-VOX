// Run only on an isolated desktop, against a disposable copy of the application.
#define wmain history_main
#include "../bench/bench.cpp"
#undef wmain
static uintptr_t prop(HWND h,const wchar_t* name){return (uintptr_t)GetPropW(h,name);}
static void clickTest(App& a,int x,int y){
 a.button(true,x,y);Sleep(35);a.button(false,x,y);Sleep(150);a.send(WM_NULL);
}
static RECT bounds(HWND h){RECT r{};require(GetWindowRect(h,&r),"rect");return r;}
static void command(App& a,int id,int arg){
 PostMessage(a.h,WM_APP+1,id,arg);Sleep(150);
}
static void pass(bool ok,const char* label){require(ok,label);cout<<"PASS "<<label<<endl;}
int wmain(int argc,wchar_t** argv){
 try{
  bool upgrade=argc==3 && wstring(argv[2])==L"--upgrade";
  require(argc==2 || upgrade,"test directory");
  fs::path dir=argv[1];
  require(fs::exists(dir/L"fixture.txt")&&(upgrade||fs::exists(dir/L"models/broken.tzf")),"fixture");
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  wstring desk=L"VoxExtensions-"+to_wstring(GetTickCount64());
  HDESK d=CreateDesktop(desk.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
  require(d&&SetThreadDesktop(d),"private desktop");
  wstring args=L" --window --test-extensions --test-no-snapshots";
  if(upgrade){
   const bool custom=fs::exists(dir/L"test-extensions.json");
   App a(2);a.start(desk,dir,args);
   pass(bool(prop(a.h,L"model_custom"))==custom && !prop(a.h,L"model_original") && a.state(5)!=153,
        custom?"saved third-party model retained":"legacy default switched to RU-IT v2");
   return 0;
  }
  RECT moved{},initial{};
  {
   App a(2);a.start(desk,dir,args);
   pass(prop(a.h,L"model_languages")==3&&a.state(9)==222,"base languages and two studio terms");
   pass(!prop(a.h,L"model_custom"),"RU-IT v2 selected on first launch");
   command(a,150,3);a.until([&]{return a.state(0)!=11;},"original model");
   pass(prop(a.h,L"model_original")&&a.state(5)==45,"switch to original TinyASR");
  }
  {
   App a(2);a.start(desk,dir,args);
   pass(prop(a.h,L"model_original")&&a.state(5)!=153,"original selection persists");
   command(a,150,0);a.until([&]{return a.state(0)!=11;},"RU-IT v2");
   pass(!prop(a.h,L"model_custom")&&a.state(5)==45,"switch back to RU-IT v2");
   clickTest(a,92,352);
   pass(prop(a.h,L"mods_on")&&prop(a.h,L"mod_count")==2,"mods tab discovers files");
   clickTest(a,705,256);
   pass(a.state(9)==220&&prop(a.h,L"mod_disabled")==1,"switch one dictionary off");
   clickTest(a,705,256);
   pass(a.state(9)==222,"switch one dictionary on");
   clickTest(a,704,105);
   pass(!prop(a.h,L"mods_on")&&a.state(9)==220,"master off returns to built-in terms");
   clickTest(a,704,105);command(a,401,2);
   pass(prop(a.h,L"mod_accent")==0xff65dec1&&a.state(9)==222,"theme switches live");
   clickTest(a,640,451);clickTest(a,303,451);
   pass(fs::exists(dir/L"mods/sounds")&&fs::exists(dir/L"mods/icons"),"folder action creates mod folders and refreshes");
   clickTest(a,100,308);command(a,430,0);
   pass(prop(a.h,L"sample_rule")==1,"force rule");
   clickTest(a,625,155);pass(prop(a.h,L"sample_rule")==2,"block rule");
   clickTest(a,709,155);pass(!prop(a.h,L"sample_rule"),"remove rule");
   command(a,430,0);clickTest(a,625,155);
   clickTest(a,105,220);
   a.until([&]{return IsWindowVisible(a.hud)!=0;},"preview");
   initial=bounds(a.hud);
   pass(!(GetWindowLong(a.hud,GWL_EXSTYLE)&WS_EX_TRANSPARENT)&&SendMessage(a.hud,WM_NCHITTEST,0,0)==HTCLIENT,"preview accepts input");
   POINT pt{(initial.right+initial.left)/2,(initial.top+initial.bottom)/2};
   PostMessage(a.hud,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM((initial.right-initial.left)/2,(initial.bottom-initial.top)/2));Sleep(90);
   pt.x+=75;pt.y-=122;ScreenToClient(a.h,&pt);
   PostMessage(a.h,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(pt.x,pt.y));Sleep(100);
   PostMessage(a.h,WM_LBUTTONUP,0,MAKELPARAM(pt.x,pt.y));Sleep(280);
   moved=bounds(a.hud);
   pass(prop(a.h,L"custom_center")&&abs(moved.left-initial.left-75)<=1&&abs(moved.top-initial.top+122)<=1,"drag overlay 75/-122");
   clickTest(a,105,132);
   command(a,150,1);a.until([&]{return a.state(0)!=11;},"select model");
   pass(prop(a.h,L"model_custom")&&a.state(0)==10&&prop(a.h,L"model_languages")==3,"switch to alternate Unicode TZF path");
   command(a,150,2);a.until([&]{return a.state(0)!=11;},"broken model");
   pass(prop(a.h,L"model_custom")&&a.state(0)==10&&a.state(5)==152,"rejected model preserves active model");
   PostMessage(a.h,WM_APP+0x51,0,0);
   a.until([&]{return a.state(1)==1&&IsWindowVisible(a.hud);},"simulated dictation");
   Sleep(120);
   RECT r=bounds(a.hud);
   pass((GetWindowLong(a.hud,GWL_EXSTYLE)&WS_EX_TRANSPARENT)&&SendMessage(a.hud,WM_NCHITTEST,0,0)==HTTRANSPARENT&&abs(r.top-moved.top)<=1,"recording click-through at custom position");
   PostMessage(a.h,WM_APP+0x52,0,0);
   a.until([&]{return a.state(1)==0;},"decode",30000);
   auto length=SendMessage(a.edit,WM_GETTEXTLENGTH,0,0);
   cout<<"result status "<<a.state(5)<<" characters "<<length<<endl;
   pass(a.state(5)==20&&length>10,"recognition with alternate model selection");
  }
  {
   App a(2);a.start(desk,dir,args);
   pass(prop(a.h,L"sample_rule")==2&&prop(a.h,L"model_custom")&&prop(a.h,L"mod_accent")==0xff65dec1,"settings persist across restart");
   clickTest(a,105,220);a.until([&]{return IsWindowVisible(a.hud)!=0;},"restored preview");
   pass(abs(bounds(a.hud).top-moved.top)<=1,"overlay restored after restart");
   clickTest(a,637,450);
   pass(abs(bounds(a.hud).top-initial.top)<=1&&!prop(a.h,L"custom_center"),"reset position");
  }
  fs::rename(dir/L"models/пример.tzf",dir/L"models/renamed.tzf");
  {
   App a(2);a.start(desk,dir,args);
   pass(!prop(a.h,L"model_custom")&&a.state(0)==10&&a.state(5)==153,"missing model falls back at startup");
   command(a,150,0);a.until([&]{return a.state(0)==10;},"default");
   pass(a.state(5)==45,"restore built-in selection");
  }
  fs::rename(dir/L"models/TinyASR-RU-IT-v2.tzf",dir/L"missing.tzf");
  {
   App a(2);a.start(desk,dir,args);
   pass(prop(a.h,L"model_original")&&a.state(5)==153,"legacy one-model installation uses original");
  }
  fs::rename(dir/L"missing.tzf",dir/L"models/TinyASR-RU-IT-v2.tzf");
  {
   App a(2);a.start(desk,dir,args);
   pass(!prop(a.h,L"model_custom")&&a.state(5)!=153,"RU-IT v2 restored without overriding saved choice");
  }
  return 0;
 }catch(exception& e){cerr<<"FAIL "<<e.what()<<endl;return 1;}
}
