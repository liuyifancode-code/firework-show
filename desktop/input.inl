void Game::releasePointer(){
 nearButton=false;close.mouse=false;focusZoom=false;
 haveAbsolute=false;wheelCarry=0;
 spin=locking=dragging=false;ui.sliding.reset();
 if(clipped&&!testing){ClipCursor(nullptr);clipped=false;}
 if(GetCapture()==hwnd)ReleaseCapture();
 if(hideCursor&&!testing){SetCursor(LoadCursor(nullptr,IDC_ARROW));hideCursor=false;}
}
void Game::freeCursor(){
 steer=false;resumeClick=true;close.release();releasePointer();
 ui.notify(L"鼠标已释放  ·  单击空白处或按 F 继续游戏",1.7f);
}
void Game::updatePointer(){
 bool want=steer&&active&&ready&&!minimized&&ui.page==Page::None&&!editing();
 if(!testing)want=want&&GetForegroundWindow()==hwnd&&GetFocus()==hwnd;
 if(locking&&!want)releasePointer();
 if(want&&!locking&&!spin&&!dragging&&!nearButton)lockPointer(true);
}
void Game::jump(){
 if(paused||aboard||ui.page!=Page::None)return;
 if(cfg.view)changeView(0);
 if(!player.jump())return;
 close.release();close.lean=0;
 close.fallBack=0;close.valid=false;close.nearest=0;
 mix.queue({Sound::Rustle,player.feet+Y,.31f,1.34f});
}
void Game::lockPointer(bool toggle){
 if(ui.page!=Page::None)return;
 if(toggle&&locking)return;
 if(dragging||spin)releasePointer();
 if(toggle){locking=true;resumeClick=false;ui.x=ui.y=-800;}else spin=true;
 if(!testing){
    SetCapture(hwnd);
    POINT center{g.window.w/2,g.window.h/2};
    ClientToScreen(hwnd,&center);
    GetCursorPos(&initialPointer);SetCursorPos(center.x,center.y);SetCursor(nullptr);hideCursor=true;
    if(toggle&&rawMouse){
       RECT client{};GetClientRect(hwnd,&client);
       MapWindowPoints(hwnd,nullptr,reinterpret_cast<POINT*>(&client),2);
       if(client.right>client.left&&client.bottom>client.top)clipped=ClipCursor(&client)!=FALSE;
    }
 }
 hold={g.window.w/2,g.window.h/2};
}
void Game::rawMotion(USHORT flags,LONG dx,LONG dy){
 if(!locking||!active||ui.page!=Page::None)return;
 if(flags&MOUSE_MOVE_ABSOLUTE){
    // Tablet / hypervisor coordinates span [0,65535]. Only motion from the
    // second report onwards belongs to this lock. The desktop origin cancels.
    bool virtualDesk=(flags&MOUSE_VIRTUAL_DESKTOP)!=0;
    POINT p{
       MulDiv(dx,max(1,GetSystemMetrics(virtualDesk?SM_CXVIRTUALSCREEN:SM_CXSCREEN)-1),65535),
       MulDiv(dy,max(1,GetSystemMetrics(virtualDesk?SM_CYVIRTUALSCREEN:SM_CYSCREEN)-1),65535)};
    POINT old=absoluteAt;absoluteAt=p;
    if(!haveAbsolute){haveAbsolute=true;return;}
    dx=p.x-old.x;dy=p.y-old.y;
 }else if(dx||dy)haveAbsolute=false;
 if(dx||dy)look(float(dx),float(dy));
}
void Game::mouseMove(int x,int y){
 lastPointer=elapsed;
 if(isLooking()&&!dragging){
   if(rawMouse&&locking&&!testing)return;
   int dx=x-hold.x,dy=y-hold.y;
   if((dx||dy)&&active){
      look(float(dx),float(dy));
      if(!testing){
         auto center=hold;ClientToScreen(hwnd,&center);
         SetCursorPos(center.x,center.y);
      }else hold={x,y};
   }
   return;
 }
 if(!tracking&&!testing){
    TRACKMOUSEEVENT req{sizeof(req),TME_LEAVE,hwnd,0};TrackMouseEvent(&req);tracking=true;
 }
 ui.setCursor(x,y);
 if(ui.sliding)ui.adjust(*this,*ui.sliding);
 if(dragging){
    int dx=x-hold.x,dy=y-hold.y;
    if(!spin&&abs(dx)+abs(dy)>4)spin=true;
    if(spin){look(float(dx),float(dy));hold={x,y};}
 }
 if(ui.page==Page::None&&fireworks.wandUntil>fireworks.now)aim={float(x)/g.window.w,float(y)/g.window.h};
}
void Game::onMouse(UINT m,WPARAM wp,LPARAM lp){
 int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
 if(m==WM_MOUSEWHEEL){
    int delta=GET_WHEEL_DELTA_WPARAM(wp);
    if(ui.page==Page::None){wheelCarry=0;zoomBy(float(delta)/WHEEL_DELTA);}
    else{
       wheelCarry+=delta;int d=wheelCarry/WHEEL_DELTA;wheelCarry-=d*WHEEL_DELTA;
       if(d)ui.wheel(*this,d);
    }
    return;
 }
 if(m==WM_MOUSEMOVE){mouseMove(x,y);return;}
 if(!isLooking())ui.setCursor(x,y);
 if(m==WM_MBUTTONDOWN){recenter();return;}
 if(m==WM_RBUTTONDOWN){
   if(ui.page!=Page::None){releasePointer();ui.open(ui.editList?Page::Show:Page::None);return;}
   if(locking)focusZoom=true;
   else lockPointer(false);
   return;
 }
 if(m==WM_RBUTTONUP){
   focusZoom=false;
   if(!locking&&spin&&!dragging){
      releasePointer();
      if(!testing&&active)SetCursorPos(initialPointer.x,initialPointer.y);
   }
   return;
 }
 if(m==WM_LBUTTONUP&&nearButton){
    nearButton=false;close.mouse=false;if(GetCapture()==hwnd&&!locking&&!spin)ReleaseCapture();return;
 }
 if(m==WM_LBUTTONDOWN){
    if(!locking&&resumeClick&&ui.page==Page::None&&ui.mouseTarget().action==Act::Ignore){
       steer=true;updatePointer();ui.toastUntil=0;return;
    }
    if(close.active&&ui.page==Page::None){
       auto hit=ui.mouseTarget().action;
       if(locking||hit==Act::Ignore||hit==Act::Fire){nearButton=true;nearPress();if(!testing&&!locking)SetCapture(hwnd);return;}
    }
    if(!close.active&&ui.page==Page::None&&atDock()>=0&&(locking||ui.mouseTarget().action==Act::Ignore)){board();return;}
    if(locking){emit();return;}
    auto target=ui.mouseTarget();
    if(target.action!=Act::Ignore){
       if(target.action==Act::Slider){
          ui.sliding=target;ui.adjust(*this,target);
          if(!testing)SetCapture(hwnd);
       }else ui.press(*this,target.action,target.arg);
       return;
    }
    if(ui.page!=Page::None){ui.open(Page::None);return;}
    if(spin)return;
    if(!testing)SetCapture(hwnd);dragging=true;hold={x,y};
 }
 if(m==WM_LBUTTONUP){
   if(ui.sliding){
      ui.adjust(*this,*ui.sliding);ui.sliding.reset();if(GetCapture()==hwnd)ReleaseCapture();return;
   }
   if(dragging){
      bool shot=!spin;
      releasePointer();
      if(shot&&ui.page==Page::None)emit(float(x)/g.window.w,float(y)/g.window.h);
   }
 }
}
void Game::copyIntoField(){
 if(!editing()||!OpenClipboard(hwnd))return;
 HANDLE text=GetClipboardData(CF_UNICODETEXT);
 if(text){
    auto data=(wchar_t*)GlobalLock(text);
    if(data){
       auto count=min<size_t>(GlobalSize(text)/sizeof(wchar_t),128);
       ui.text(wstring(data,wcsnlen_s(data,count)),*this);GlobalUnlock(text);
    }
 }
 CloseClipboard();
}
void Game::onKey(UINT vk,bool down,bool held){
 if(vk>=256)return;
 if(!down){key[vk]=false;return;}
 key[vk]=ui.page==Page::None||vk==VK_CONTROL||vk==VK_SHIFT||vk==VK_MENU;
 if(vk==VK_ESCAPE){
    if(held)return;
    if(editing()){ui.focus(Input::None);return;}
    if(movieCountdown>0&&ui.page==Page::None){toggleMovie();return;}
    if(ui.page!=Page::None){ui.open(ui.editList?Page::Show:Page::None);return;}
    if(isLooking()){freeCursor();return;}
    if(ui.hidden){ui.hidden=false;return;}
    if(close.active){leaveNear();return;}
    ui.open(Page::Exit);return;
 }
 if(editing()){
    if(vk=='V'&&key[VK_CONTROL])copyIntoField();
    if(vk==VK_BACK){
       auto& s=ui.editing==Input::Wish?cfg.wish:ui.query;
       if(!s.empty()){if(s.back()>=0xDC00&&s.back()<=0xDFFF&&s.size()>1)s.pop_back();s.pop_back();}
       ui.first=0;
    }
    if(vk==VK_RETURN){
       if(ui.editing==Input::Search){
          auto ids=ui.filtered(cfg);if(!ids.empty())ui.press(*this,Act::Select,ids.front());
       }
       ui.focus(Input::None);
    }
    return;
 }
 if(held&&vk!=VK_OEM_MINUS&&vk!=VK_OEM_PLUS)return;
 if(vk==VK_F11){setFullscreen(!fullscreen);return;}
 if(vk==VK_F12){requestPhoto();return;}
 if(vk==VK_F9){toggleMovie();return;}
 if(vk==VK_F10){pauseMovie();return;}
 if(vk==VK_F3){ui.performance=!ui.performance;return;}
 if(vk==VK_F1){releasePointer();ui.open(ui.page==Page::Help?Page::None:Page::Help);return;}
 auto menu=[&](Page p){releasePointer();ui.open(ui.page==p?Page::None:p);};
 if(vk=='B'||vk==VK_TAB){menu(Page::Library);return;}
 if(vk==VK_F8){menu(Page::Recording);return;}
 if(vk=='G'){menu(Page::Show);return;}
 if(vk=='K'){menu(Page::Effect);return;}
 if(vk=='J'&&(ui.page==Page::None||ui.page==Page::Effect)){
    cfg.style=(cfg.style+1)%5;ui.notify(wstring(items[cfg.effect].name)+L"  ·  "+styleName(cfg.effect,cfg.style),1.63f);return;
 }
 if(vk=='N'&&(ui.page==Page::None||ui.page==Page::Effect||ui.page==Page::Library)){ui.open(Page::None);steer=true;resumeClick=false;toggleNear();updatePointer();return;}
 if(vk=='T'){menu(Page::Scene);return;}
 if(vk=='L'&&cfg.scene==hetouScene){menu(Page::Guide);return;}
 if(vk=='U'&&cfg.scene==hetouScene&&(ui.page==Page::None||ui.page==Page::Guide)){board();return;}
 if(vk=='C'){menu(Page::View);return;}
 if(vk=='O'){menu(Page::Settings);return;}
 if(vk==VK_RETURN&&ui.page==Page::Exit){closing=true;return;}
 if(ui.page!=Page::None){
   if(ui.page==Page::Effect&&vk==VK_RETURN){ui.press(*this,Act::Fire);return;}
   if(ui.page==Page::Library){
      if(vk==VK_PRIOR||vk==VK_LEFT)ui.press(*this,Act::PageBack);
      if(vk==VK_NEXT||vk==VK_RIGHT)ui.press(*this,Act::PageNext);
      if(vk=='F'&&key[VK_CONTROL])ui.press(*this,Act::Find);
   }
   return;
 }
 switch(vk){
  case 'V':if(cfg.view)changeView(0);else{cfg.third=!cfg.third;player.zoom=1;}syncCamera(0);title();ui.notify(cfg.third?L"第三人称":L"第一人称",1.28f);break;
  case 'R':recenter();break;
  case VK_HOME:reset(false);ui.notify(L"已回到观景台");break;
  case 'F':if(locking)freeCursor();else{steer=true;updatePointer();ui.toastUntil=0;}break;
  case 'H':ui.hidden=!ui.hidden;break;
  case 'M':toggleAudio();break;
  case VK_SPACE:jump();break;
  case 'Y':if(close.active)pickup();break;
  case 'P':paused=!paused;if(paused)speaker.halt();break;
  case VK_DELETE:case VK_BACK:stop(true);break;
  case 'Q':case VK_OEM_4:ui.press(*this,Act::Prev);break;
  case 'E':case VK_OEM_6:ui.press(*this,Act::Next);break;
  case VK_OEM_MINUS:case VK_SUBTRACT:zoomBy(-1);break;
  case VK_OEM_PLUS:case VK_ADD:zoomBy(1);break;
  case VK_RETURN:if(key[VK_MENU])setFullscreen(!fullscreen);else if(show.running||show.scheduled)stop(false);else play();break;
  case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8':case '9':
    if(key[VK_CONTROL]&&vk<'1'+placeCount)changeScene(vk-'1');
    else ui.press(*this,Act::Select,vk-'1');break;
 }
}
LRESULT Game::message(UINT m,WPARAM wp,LPARAM lp){
 switch(m){
   case WM_CLOSE:closing=true;return 0;
   case WM_DESTROY:PostQuitMessage(0);return 0;
   case WM_ERASEBKGND:return 1;
   case WM_PAINT:{PAINTSTRUCT p;BeginPaint(hwnd,&p);EndPaint(hwnd,&p);return 0;}
   case WM_GETMINMAXINFO:{
      auto info=(MINMAXINFO*)lp;info->ptMinTrackSize={864,532};return 0;
   }
   case WM_DPICHANGED:{
      auto r=(RECT*)lp;
      SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE|SWP_NOZORDER);return 0;
   }
   case WM_SIZE:
      if(locking)releasePointer();
      minimized=wp==SIZE_MINIMIZED;
      if(!minimized&&LOWORD(lp)>0&&HIWORD(lp)>0){resizeW=LOWORD(lp);resizeH=HIWORD(lp);}
      else if(minimized){speaker.halt();if(capturing())finishMovie();}
      return 0;
   case WM_ACTIVATEAPP:
      active=wp!=0;
      if(!active){close.release();releasePointer();std::fill(std::begin(key),std::end(key),false);speaker.halt();}
      return 0;
   case WM_MOUSEACTIVATE:
      // A click to return from another application must not light a parcel.
      if(LOWORD(lp)==HTCLIENT&&steer&&ui.page==Page::None)return MA_ACTIVATEANDEAT;
      break;
   case WM_SETFOCUS:active=true;return 0;
   case WM_KILLFOCUS:active=false;close.release();std::fill(std::begin(key),std::end(key),false);releasePointer();return 0;
   case WM_INPUT:{
      if(rawMouse&&locking&&active&&ui.page==Page::None){
         RAWINPUT packet{};UINT n=sizeof(packet);
         if(GetRawInputData((HRAWINPUT)lp,RID_INPUT,&packet,&n,sizeof(RAWINPUTHEADER))==sizeof(packet)&&packet.header.dwType==RIM_TYPEMOUSE){
            auto& m=packet.data.mouse;
            rawMotion(m.usFlags,m.lLastX,m.lLastY);
         }
      }
      return DefWindowProcW(hwnd,m,wp,lp);
   }
   case WM_CAPTURECHANGED:if((HWND)lp!=hwnd)releasePointer();return 0;
   case WM_SETCURSOR:
      if(LOWORD(lp)==HTCLIENT){
         auto over=ui.mouseTarget();
         auto icon=over.action==Act::Find||over.action==Act::Wish?IDC_IBEAM:over.action!=Act::Ignore&&over.action!=Act::ClickBody?IDC_HAND:IDC_ARROW;
         SetCursor(hideCursor?nullptr:LoadCursor(nullptr,icon));return TRUE;
      }
      break;
   case WM_MOUSELEAVE:tracking=false;ui.x=-800;ui.y=-800;return 0;
   case WM_MOUSEMOVE:case WM_MOUSEWHEEL:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
   case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONDOWN:onMouse(m,wp,lp);return 0;
   case WM_KEYDOWN:case WM_KEYUP:onKey(UINT(wp),m==WM_KEYDOWN,(lp&0x40000000)!=0);return 0;
   case WM_SYSKEYUP:if(wp==VK_F10){onKey(VK_F10,false,false);return 0;}break;
   case WM_SYSKEYDOWN:
     if(wp==VK_F10){onKey(VK_F10,true,(lp&0x40000000)!=0);return 0;}
     if(wp==VK_RETURN){setFullscreen(!fullscreen);return 0;}break;
   case WM_IME_COMPOSITION:
      if(editing()&&(lp&GCS_RESULTSTR)){
         auto im=ImmGetContext(hwnd);
         if(im){
            auto bytes=ImmGetCompositionStringW(im,GCS_RESULTSTR,nullptr,0);
            if(bytes>0&&bytes<8192){wstring s(bytes/2,0);ImmGetCompositionStringW(im,GCS_RESULTSTR,s.data(),bytes);ui.text(s,*this);}
            ImmReleaseContext(hwnd,im);
         }
         return 0;
      }
      break;
   case WM_CHAR:
      if(editing()&&wp>=32&&wp!=127)ui.text(wstring(1,(wchar_t)wp),*this);
      return 0;
 }
 return DefWindowProcW(hwnd,m,wp,lp);
}

