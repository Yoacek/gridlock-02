// Native Win32 shell for the original Game; the game simulation, meshes, shaders and menus remain shared.
#include "frame_clock.hpp"
#include "street_kit_pad.hpp"
namespace winhost {
static HWND win;static HDC dc;static HGLRC rc;static Held held;static Pacer pace;
static bool quit=false,ready=false,grabbed=false,full=false;static int width=1280,height=720;static WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
static FILE* logFile=nullptr;
static void trace(const char*s){if(logFile){fprintf(logFile,"%s\n",s);fflush(logFile);}}
static double clockSec(){using C=std::chrono::steady_clock;return std::chrono::duration<double>(C::now().time_since_epoch()).count();}
static DriveFrameClock motionClock;
static StreetKitPad streetPad;
static HMONITOR pacingMonitor=nullptr;
static bool monitorMoved=true,modeChanged=true;
static void checkMonitor(){
 if(!monitorMoved&&!modeChanged)return;
 HMONITOR m=MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST);monitorMoved=false;
 if(m==pacingMonitor&&!modeChanged)return;
 modeChanged=false;pacingMonitor=m;
 MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);DEVMODEW dm{};dm.dmSize=sizeof(dm);
 if(!m||!GetMonitorInfoW(m,&mi)||!EnumDisplaySettingsW(mi.szDevice,ENUM_CURRENT_SETTINGS,&dm))return;
 double hz=dm.dmDisplayFrequency;
 if(hz<24||hz>500||std::abs(pace.hz-hz)<.5)return;
 pace=Pacer();pace.screen(hz);
}
// A millisecond Sleep can overshoot an entire beat on a high-refresh display.
// Use a private high-resolution timer where supported, only when we must wait.
// The OS closes the handle at process exit even if window setup throws.
struct FlipWait{
 HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_MODIFY_STATE|SYNCHRONIZE);
 ~FlipWait(){if(timer)CloseHandle(timer);}
 void until(double deadline){
   double d=deadline-clockSec();if(d<=0)return;
   if(timer){LARGE_INTEGER due{};due.QuadPart=-std::max<LONGLONG>(1,(LONGLONG)(d*1e7));
     if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)&&WaitForSingleObject(timer,INFINITE)==WAIT_OBJECT_0)return;}
   if(d>.001)Sleep((DWORD)(d*1000));
 }
};
static bool menu(){return game.mode==Game::TITLE||game.mode==Game::PAUSE;}
static int key(WPARAM v){
 const struct Pair{WPARAM v;int src;} keys[]={{'W',13},{VK_UP,126},{'S',1},{VK_DOWN,125},{'A',0},{VK_LEFT,123},{'D',2},{VK_RIGHT,124},{VK_SPACE,49},{'J',38},{'K',40},{'L',37},{'U',32},{'I',34},{'O',31},{'N',45},{'M',46},{'Z',6},{'C',8},{'R',15},{'B',11},{'Y',16},{'P',35},{VK_ESCAPE,53},{VK_TAB,48},{VK_F2,120},{'F',3},{'G',5},{'H',4},{'E',14},{'Q',12},{'X',7},{'V',9},{'T',17},{'1',18},{'2',19},{'3',20},{'4',21},{'5',23},{'6',22},{VK_RETURN,36},{VK_SHIFT,SRC_SHIFT},{VK_CONTROL,SRC_CTRL}};
 for(auto k:keys)if(k.v==v)return k.src;return -1;
}
static void captureMouse(bool on){if(on==grabbed)return;grabbed=on;if(on){RECT r{};GetClientRect(win,&r);MapWindowPoints(win,nullptr,(POINT*)&r,2);ClipCursor(&r);SetCursor(nullptr);}else{ClipCursor(nullptr);SetCursor(LoadCursor(nullptr,IDC_ARROW));}}
static void toggleFull(){if(!full){GetWindowPlacement(win,&saved);MONITORINFO m{sizeof(m)};GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongPtr(win,GWL_STYLE,WS_POPUP|WS_VISIBLE);SetWindowPos(win,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);}else{SetWindowLongPtr(win,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);SetWindowPlacement(win,&saved);SetWindowPos(win,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);}full=!full;}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_MOVE:monitorMoved=true;break;
 case WM_DISPLAYCHANGE:modeChanged=true;break;
 case WM_CLOSE: quit=true;return 0;
 case WM_SIZE:width=std::max(1,(int)LOWORD(lp));height=std::max(1,(int)HIWORD(lp));return 0;
 case WM_ERASEBKGND:return 1;
 case WM_KILLFOCUS:captureMouse(false);held.none(game.in);game.cancelStreetKitFocus();front.press=false;if(ready&&game.mode==Game::PLAY){game.mode=Game::PAUSE;front.openPause();}return 0;
 case WM_KEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:case WM_SYSKEYDOWN:{
 bool down=m==WM_KEYDOWN||m==WM_SYSKEYDOWN;
 if(wp==VK_F11||(wp==VK_RETURN&&(lp&(1<<29)))){if(down&&!(lp&(1<<30)))toggleFull();return 0;}
 if(wp==VK_F4&&(lp&(1<<29)))break;if(ready){int k=key(wp);if(k>=0){held.set(k,down,game.in);return 0;}}break;}
 case WM_SETCURSOR:if(grabbed&&LOWORD(lp)==HTCLIENT){SetCursor(nullptr);return TRUE;}break;
 case WM_MOUSEMOVE:if(ready&&menu())front.point(float((short)LOWORD(lp))/width,float((short)HIWORD(lp))/height);return 0;
 case WM_MOUSEWHEEL:if(ready&&menu())front.wheel+=(short)HIWORD(wp)/120.f;return 0;
 case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:if(ready){bool l=m==WM_LBUTTONDOWN||m==WM_LBUTTONUP,down=m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN;
 if(menu()){front.point(float((short)LOWORD(lp))/width,float((short)HIWORD(lp))/height);if(l){if(down)front.press=true;else{front.click=front.press;front.press=false;}}}else{if(down&&!grabbed)captureMouse(true);held.set(l?SRC_LEFT:SRC_RIGHT,down,game.in);}}return 0;
 case WM_INPUT:if(ready&&grabbed){RAWINPUT input{};UINT sz=sizeof input;if(GetRawInputData((HRAWINPUT)lp,RID_INPUT,&input,&sz,sizeof(RAWINPUTHEADER))!=UINT(-1)&&input.header.dwType==RIM_TYPEMOUSE){game.in.mx+=(float)input.data.mouse.lLastX;game.in.my+=(float)input.data.mouse.lLastY;}}break;
 }return DefWindowProc(h,m,wp,lp);
}
static void pump(){MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){quit=true;break;}TranslateMessage(&msg);DispatchMessage(&msg);}}
static void run(){
 SetProcessDPIAware();auto inst=GetModuleHandle(nullptr);WNDCLASSW wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"Gridlock02Window";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
 auto dir=std::filesystem::path(Saves::folder());std::error_code ec;if(!dir.empty()){std::filesystem::create_directories(dir,ec);logFile=_wfopen((dir/L"windows.log").c_str(),L"wb");}
 RECT desk{};SystemParametersInfoW(SPI_GETWORKAREA,0,&desk,0);int w=std::min(1280,(int)((desk.right-desk.left)*.9)),h=std::min(w*9/16,(int)((desk.bottom-desk.top)*.85));
 RECT r{0,0,w,h};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);win=CreateWindowW(wc.lpszClassName,L"GRIDLOCK '02",WS_OVERLAPPEDWINDOW,(desk.right-w)/2,(desk.bottom-h)/2,r.right-r.left,r.bottom-r.top,nullptr,nullptr,inst,nullptr);if(!win)throw std::runtime_error("Window creation failed");
 dc=GetDC(win);PIXELFORMATDESCRIPTOR pf{};pf.nSize=sizeof pf;pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;pf.cDepthBits=24;pf.cStencilBits=8;int fmt=ChoosePixelFormat(dc,&pf);if(!fmt||!SetPixelFormat(dc,fmt,&pf))throw std::runtime_error("No OpenGL pixel format.");
 auto boot=wglCreateContext(dc);if(!boot||!wglMakeCurrent(dc,boot))throw std::runtime_error("Could not start desktop OpenGL.");auto create=(PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");if(!create)throw std::runtime_error("OpenGL 4.1 required: install the graphics vendor's Windows driver.");int attrs[]={WGL_CONTEXT_MAJOR_VERSION_ARB,4,WGL_CONTEXT_MINOR_VERSION_ARB,1,WGL_CONTEXT_PROFILE_MASK_ARB,WGL_CONTEXT_CORE_PROFILE_BIT_ARB,0};rc=create(dc,nullptr,attrs);
 if(!rc)throw std::runtime_error("OpenGL 4.1 core is unavailable.");wglMakeCurrent(nullptr,nullptr);wglDeleteContext(boot);wglMakeCurrent(dc,rc);loadGameGL();
 trace((const char*)glGetString(GL_RENDERER));trace((const char*)glGetString(GL_VERSION));
 auto vs=(PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");if(vs)vs(1);
 RAWINPUTDEVICE dev{1,2,0,win};RegisterRawInputDevices(&dev,1,sizeof dev);
 ShowWindow(win,SW_SHOW);UpdateWindow(win);SetForegroundWindow(win);
 saves.open(Saves::folder());int milestone=-1;auto loading=[&](float t){pump();if(quit)throw std::runtime_error("Closed during loading");if((int)(t*10)>milestone){milestone=(int)(t*10);trace(("Loading "+std::to_string((int)(t*100))+"%").c_str());}glBindFramebuffer(GL_FRAMEBUFFER,0);front.loading(t,0,width,height);SwapBuffers(dc);};
 FlipWait wait;checkMonitor();
 game.init(loading);game.warm(0,width,height,[&](float k){loading(.95f+.05f*k);});game.in=Input();held.none(game.in);ready=true;snd.start();trace("Title ready");int prev=-1;while(!quit&&!front.quit){pump();if(quit)break;if(IsIconic(win)){Sleep(100);continue;}bool active=GetForegroundWindow()==win;ears.away=!active;R.dozing=!active;
 checkMonitor();captureMouse(!menu()&&active);double t=clockSec();streetPad.step(game.in,active,t);game.frame(motionClock.step(t,pace.hz),0,width,height);
 if(prev!=(int)game.mode){prev=(int)game.mode;trace(("Mode "+std::to_string(prev)).c_str());}
 pace.cost(std::max(float((clockSec()-t)*1000),R.gpuMs));double now=clockSec(),d=pace.wait(now);if(d>0){glFlush();wait.until(now+d);}double a=clockSec();SwapBuffers(dc);pace.shown(a,clockSec());if(!active)Sleep(35);
 }captureMouse(false);saves.quit();snd.stop();W.shut();trace("Closed normally");wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);ReleaseDC(win,dc);DestroyWindow(win);
}
}
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int){ULONG_PTR gp=0;Gdiplus::GdiplusStartupInput cfg;if(Gdiplus::GdiplusStartup(&gp,&cfg,nullptr)!=Gdiplus::Ok)return 1;
 try{winhost::run();}catch(const std::exception&e){winhost::trace(e.what());if(!winhost::quit)MessageBoxA(nullptr,e.what(),"GRIDLOCK '02",MB_OK|MB_ICONERROR);return 1;}Gdiplus::GdiplusShutdown(gp);return 0;}
