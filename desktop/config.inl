namespace {
std::optional<fs::path> customRoot;
fs::path folder(REFKNOWNFOLDERID id){
 PWSTR p=nullptr;
 if(SUCCEEDED(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&p))){
    fs::path path(p);CoTaskMemFree(p);return path;
 }
 return fs::temp_directory_path();
}
fs::path location(bool pictures){
 auto root=customRoot?*customRoot:folder(pictures?FOLDERID_Pictures:FOLDERID_LocalAppData);
 auto path=root/(pictures?L"花火人间":L"Huahuo3D");
 std::error_code error;
 fs::create_directories(path,error);
 if(error){path=fs::temp_directory_path()/L"Huahuo3D";fs::create_directories(path,error);}
 return path;
}
fs::path uniqueCapture(const wchar_t* suffix){
 SYSTEMTIME st{};GetLocalTime(&st);
 auto name=fmt(L"花火_%04d%02d%02d_%02d%02d%02d_%03d",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
 auto folder=outputPath();
 auto result=folder/(name+suffix);
 for(int i=1;fs::exists(result);i++)result=folder/(name+L"_"+to_wstring(i)+suffix);
 return result;
}
}
fs::path settingsPath(){return location(false);}
fs::path outputPath(){return location(true);}
string utf8(const wstring& input){
 if(input.empty())return {};
 int n=WideCharToMultiByte(CP_UTF8,0,input.c_str(),int(input.size()),nullptr,0,nullptr,nullptr);
 string result(n,0);WideCharToMultiByte(CP_UTF8,0,input.c_str(),int(input.size()),result.data(),n,nullptr,nullptr);return result;
}
wstring widen(const string& input){
 if(input.empty())return {};
 int n=MultiByteToWideChar(CP_UTF8,0,input.c_str(),int(input.size()),nullptr,0);
 wstring result(n,0);MultiByteToWideChar(CP_UTF8,0,input.c_str(),int(input.size()),result.data(),n);return result;
}
void logLine(const wstring& line){
 try{
   static std::mutex mux;std::lock_guard lock(mux);
   auto file=settingsPath()/L"运行记录.log";
   std::error_code ec;
   auto mode=fs::exists(file,ec)&&fs::file_size(file,ec)>900000?std::ios::trunc:std::ios::app;
   std::ofstream log(file,std::ios::binary|mode);
   SYSTEMTIME t{};GetLocalTime(&t);
   log<<utf8(fmt(L"%04d-%02d-%02d %02d:%02d:%02d  ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond)+line)<<"\r\n";
 }catch(...){}
}
double wallTime(){
 return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
}
double nextEvent(int minute,bool newYear){
 std::time_t now=std::time(nullptr);
 std::tm local{};localtime_s(&local,&now);
 local.tm_sec=0;local.tm_min=minute%60;local.tm_hour=minute/60;local.tm_isdst=-1;
 if(newYear){local.tm_year++;local.tm_mday=1;local.tm_mon=0;local.tm_hour=0;local.tm_min=0;}
 auto stamp=std::mktime(&local);
 if(!newYear&&stamp<=now){local.tm_mday++;local.tm_isdst=-1;stamp=std::mktime(&local);}
 return double(stamp);
}
wstring hhmm(int m){m=(m%1440+1440)%1440;return fmt(L"%02d:%02d",m/60,m%60);}
void Game::save(){
 try{
    auto folder=settingsPath();
    auto dest=folder/L"偏好.ini";auto tmp=folder/fmt(L"temp-%u.ini",GetCurrentProcessId());
    std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
    out<<"Huahuo3D 2\n";
    #define SAVE(field) out<<#field<<"="<<cfg.field<<"\n"
    SAVE(scene);SAVE(minute);SAVE(clock);SAVE(effect);SAVE(hue);SAVE(style);SAVE(accent);SAVE(count);
    out<<"res="<<(requestedRes?requestedRes:cfg.res)<<"\nquality="<<(requestedQuality<0?cfg.quality:requestedQuality)<<"\n";
    SAVE(program);SAVE(delay);SAVE(duration);SAVE(alarm);SAVE(third);SAVE(visitors);SAVE(invert);SAVE(sync);SAVE(sensitivity);
    SAVE(sound);SAVE(smoke);SAVE(flash);SAVE(reflect);SAVE(shadow);SAVE(ambient);SAVE(tips);
    SAVE(filmDelay);SAVE(filmLength);SAVE(filmHUD);SAVE(filmSound);SAVE(filmExact);SAVE(autoQuality);
    SAVE(wind);SAVE(scale);SAVE(volume);SAVE(bloom);SAVE(speed);SAVE(exposure);SAVE(gap);SAVE(ripple);SAVE(stars);SAVE(moreStars);
    #undef SAVE
    out<<"density="<<density<<"\nwish="<<utf8(cfg.wish)<<"\nlist=";
    for(auto& cue:cfg.list)out<<cue.effect<<' ';
    out<<"\ncues=";for(auto& cue:cfg.list)out<<cue.look.code()<<' ';
    out<<"\nchoices=";for(int i=0;i<FX_COUNT;i++)out<<cfg.lookFor(i).code()<<' ';
    out<<"\n";out.close();
    if(!out||!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))logLine(L"偏好未写入，请检查本地存储空间。");
 }catch(const std::exception& e){logLine(L"偏好保存异常 "+widen(e.what()));}
}
void Game::load(){
 try{
   std::ifstream in(settingsPath()/L"偏好.ini",std::ios::binary);
   string line;std::getline(in,line);if(line!="Huahuo3D 2")return;
   std::map<string,string> table;
   for(int i=0;i<95&&std::getline(in,line);i++){
      auto p=line.find('=');if(p<64&&line.size()<1024)table[line.substr(0,p)]=line.substr(p+1);
   }
   auto get=[&](string name,auto& v,double low=0,double high=1){
      if(table.count(name)){
         std::istringstream parser(table[name]);double value;
         if(parser>>value&&std::isfinite(value))v=(std::remove_reference_t<decltype(v)>)clamp(value,low,high);
      }
   };
   #define GET(field,l,h) get(#field,cfg.field,l,h)
   #define BOOL_FIELD(field) get(#field,cfg.field)
   GET(scene,0,placeCount-1);GET(res,2560,3840);if(cfg.res!=3840)cfg.res=2560;
   GET(minute,0,1439);GET(clock,0,2);GET(effect,0,FX_COUNT-1);GET(hue,0,8);GET(style,0,4);GET(accent,0,8);GET(count,1,5);GET(quality,0,2);
   GET(program,0,int(std::size(modes))-1);GET(delay,0,4);GET(duration,0,600);GET(alarm,0,1439);
   BOOL_FIELD(third);BOOL_FIELD(visitors);BOOL_FIELD(invert);BOOL_FIELD(sync);
   GET(sensitivity,.22,2.4);BOOL_FIELD(sound);BOOL_FIELD(smoke);BOOL_FIELD(flash);BOOL_FIELD(reflect);
   BOOL_FIELD(shadow);BOOL_FIELD(ambient);BOOL_FIELD(tips);
   BOOL_FIELD(filmHUD);BOOL_FIELD(filmSound);BOOL_FIELD(filmExact);BOOL_FIELD(autoQuality);
   GET(filmDelay,0,5);GET(filmLength,0,120);
   if(cfg.filmDelay!=3&&cfg.filmDelay!=5)cfg.filmDelay=0;
   if(cfg.filmLength!=10&&cfg.filmLength!=30&&cfg.filmLength!=60&&cfg.filmLength!=120)cfg.filmLength=0;
   GET(wind,-6,6);GET(scale,.45,1.64);GET(volume,0,1);GET(bloom,0,1.8);GET(speed,.25,1.5);
   GET(exposure,.42,1.63);GET(gap,1,12);GET(ripple,0,2);
   get("density",density,.46,1.5);
   #undef GET
   #undef BOOL_FIELD
   if(table.count("stars")){std::istringstream stream(table["stars"]);stream>>cfg.stars;}
   if(table.count("moreStars")){std::istringstream stream(table["moreStars"]);stream>>cfg.moreStars;}
   if(table.count("wish"))cfg.wish=widen(table["wish"]).substr(0,8);
   if(table.count("choices")){
      std::istringstream prefs(table["choices"]);int value;
      for(auto& choice:cfg.choices){if(!(prefs>>value))break;choice=Look::decode(value);}
   }
   if(table.count("list")){
      cfg.list.clear();std::istringstream stream(table["list"]);int x;
      std::istringstream styles(table["cues"]);
      while(stream>>x&&cfg.list.size()<24){
         int value=0;auto preset=styles>>value?Look::decode(value):Look{cfg.style,cfg.hue,cfg.accent};
         if(x>=0&&x<FX_COUNT)cfg.list.push_back({x,preset});
      }
   }
 }catch(...){logLine(L"偏好损坏，当前使用默认设置。");cfg={};}
}

