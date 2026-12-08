#pragma once
// Cardputer R67 artwork shared by the microSD browser and now-playing view.
// No cloud DB and no network requests: sidecar JPEG/PNG or an always-visible
// deterministic local cover tile. Designed for the 240x135 Cardputer display.
#if defined(IS_CARDPUTER)
#include <M5Cardputer.h>
#include <SD.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

namespace cardputer_artwork {
enum Kind : uint8_t { FOLDER=0, VGM=1, MDX=2, PARENT=3 };

static inline uint32_t hash_path(const char* text) {
  uint32_t result=2166136261u;
  if (text) for (const uint8_t* p=(const uint8_t*)text; *p; ++p) {
    result=(result ^ *p)*16777619u;
  }
  return result;
}
static inline bool ext_is(const char* name,const char* expected) {
  if(!name||!expected)return false;
  const char* dot=strrchr(name,'.');
  if(!dot)return false;
  while(*dot&&*expected) {
    char a=*dot++,b=*expected++;
    if(a>='A'&&a<='Z')a+=32;
    if(b>='A'&&b<='Z')b+=32;
    if(a!=b)return false;
  }
  return !*dot && !*expected;
}
static inline bool exists_regular(const char* path) {
  if(!path||!SD.exists(path))return false;
  File file=SD.open(path,FILE_READ);
  // Real album-art PNG files (often 512-1024px RGBA) commonly exceed
  // the previous 2MiB guard. PNG is streamed; file size itself is not
  // a valid reason to silently hide otherwise supported artwork.
  const uint32_t limit=ext_is(path,".png")?8u*1024u*1024u:4u*1024u*1024u;
  const bool ok=file&&!file.isDirectory()&&file.size()>0
                &&file.size()<=limit;
  if(file)file.close();
  return ok;
}
static inline bool try_candidate(const char* path,char* out,size_t cap,
                                 unsigned desired,unsigned& matched) {
  if(!out||cap==0||!path||!exists_regular(path))return false;
  // Skip candidates that decoded unsuccessfully so a valid PNG can be
  // selected even if a damaged JPEG with the same name also exists.
  if(matched++ != desired)return false;
  const int n=snprintf(out,cap,"%s",path);
  return n>0 && (size_t)n<cap;
}

// Find JPG/PNG with the file's own name, then directory cover/folder art.
// Sibling art is optional. Neither the image nor any metadata DB is required.
static inline bool resolve(const char* fullpath,Kind kind,char* out,size_t cap,
                           unsigned requested=0) {
  if(!fullpath||!out||cap<8)return false;
  out[0]=0;
  if(kind==PARENT)return false;
  unsigned matched=0;

  char stem[320]={};
  char path[320]={};
  const int n=snprintf(stem,sizeof(stem),"%s",fullpath);
  if(n<=0||(size_t)n>=sizeof(stem))return false;

  if(kind!=FOLDER) {
    char* slash=strrchr(stem,'/');
    char* dot=strrchr(stem,'.');
    if(dot && (!slash||dot>slash))*dot=0;
    // Prefer PNG when supplied explicitly, without depending on a JPEG.
    // A damaged/unreadable candidate cannot mask a valid later file.
    const char* extensions[]={".png",".PNG",".jpg",".JPG",".jpeg",".JPEG"};
    for(const char* ext:extensions) {
      const int count=snprintf(path,sizeof(path),"%s%s",stem,ext);
      if(count>0&&(size_t)count<sizeof(path)&&try_candidate(path,out,cap,requested,matched))return true;
    }
  }
  const char* cover_names[]={"cover.png","Cover.png","COVER.PNG","cover.PNG",
                              "folder.png","Folder.png","FOLDER.PNG",
                              "cover.jpg","Cover.jpg","COVER.JPG","cover.jpeg",
                              "folder.jpg","Folder.jpg","FOLDER.JPG"};
  char directory[320]={};
  if(kind==FOLDER) {
    const int count=snprintf(directory,sizeof(directory),"%s",fullpath);
    if(count<=0||(size_t)count>=sizeof(directory))return false;
  } else {
    const char* slash=strrchr(fullpath,'/');
    if(!slash)return false;
    const size_t size=slash==fullpath?1u:(size_t)(slash-fullpath);
    if(size>=sizeof(directory))return false;
    memcpy(directory,fullpath,size);
    directory[size]=0;
  }
  const size_t size=strlen(directory);
  for(const char* name:cover_names) {
    const int count=snprintf(path,sizeof(path),"%s%s%s",directory,
                             size && directory[size-1]=='/'?"":"/",name);
    if(count>0&&(size_t)count<sizeof(path)&&try_candidate(path,out,cap,requested,matched))return true;
  }
  return false;
}

// Read the JPEG's SOF marker to choose an appropriate downscale for covers
// supplied as 128/256/512/1024px instead of only 64x64 thumbnails.
static inline bool jpg_dimensions(const char* path,int& width,int& height) {
  File f=SD.open(path,FILE_READ);
  if(!f)return false;
  if(f.read()!=0xFF||f.read()!=0xD8){f.close();return false;}
  while(f.available()>8 && f.position()<16384u) {
    int m=f.read();
    if(m!=0xFF)continue;
    do{m=f.read();}while(m==0xFF&&f.available());
    if(m<0||m==0xD9||m==0xDA)break;
    if(m==0x01||(m>=0xD0&&m<=0xD7))continue;
    const int hi=f.read(),lo=f.read();
    if(hi<0||lo<0)break;
    const int len=(hi<<8)|lo;
    if(len<2 || (uint32_t)f.position()+(uint32_t)len-2u>f.size())break;
    if((m>=0xC0&&m<=0xC3)||(m>=0xC5&&m<=0xC7)||
       (m>=0xC9&&m<=0xCB)||(m>=0xCD&&m<=0xCF)) {
      if(len<7)break;
      f.read(); // sample precision
      height=(f.read()<<8)|f.read();
      width=(f.read()<<8)|f.read();
      f.close();
      return width>0&&height>0;
    }
    f.seek(f.position()+(size_t)len-2u);
  }
  f.close();
  return false;
}
static inline bool png_dimensions(const char* path,int& width,int& height) {
  File f=SD.open(path,FILE_READ);
  if(!f)return false;
  uint8_t header[24]={};
  const bool valid=f.read(header,sizeof(header))==(int)sizeof(header);
  f.close();
  const uint8_t magic[8]={137,80,78,71,13,10,26,10};
  if(!valid||memcmp(header,magic,8)!=0 ||
     memcmp(header+12,"IHDR",4)!=0)return false;
  const uint32_t w=((uint32_t)header[16]<<24)|((uint32_t)header[17]<<16)|
                   ((uint32_t)header[18]<<8)|header[19];
  const uint32_t h=((uint32_t)header[20]<<24)|((uint32_t)header[21]<<16)|
                   ((uint32_t)header[22]<<8)|header[23];
  if(w==0||h==0||w>8192u||h>8192u)return false;
  width=(int)w;
  height=(int)h;
  return true;
}
static inline float scale_to_fit(int width,int height,int side) {
  const int longest=width>height?width:height;
  return longest>side ? (float)side/(float)longest : 1.0f;
}
template<typename Target>
static inline bool draw_real(Target& lcd,const char* path,int x,int y,int side) {
  // Candidate existence/regularity was checked during resolve(); the
  // image reader itself validates the opened file and handles bad data.
  if(!path)return false;
  int width=side,height=side;
  bool is_png=ext_is(path,".png");
  if(is_png) {
    if(!png_dimensions(path,width,height))return false;
  } else {
    if(!jpg_dimensions(path,width,height))return false;
  }
  const float scale=scale_to_fit(width,height,side);
  const int w=(int)(width*scale);
  const int h=(int)(height*scale);
  const int cx=x+(side-w)/2,cy=y+(side-h)/2;
  // In R67 the PNG path always used scale=1.0, which cropped ordinary
  // album-art PNGs larger than 64/72 pixels to a tiny top-left corner.
  // Read IHDR first, scale the *entire* image, then center on the cover tile.
  return is_png
        ? lcd.drawPngFile(SD,path,cx,cy,side,side,0,0,scale)
        : lcd.drawJpgFile(SD,path,cx,cy,side,side,0,0,scale);
}

// Always draws a proper colorful thumbnail even with no matching cover.jpg.
// This makes the browser useful on a plain microSD card full of VGM/MDX files.
template<typename Target>
static inline void draw_default(Target& lcd,const char* track,Kind kind,int x,int y,int side) {
  const uint32_t seed=hash_path(track);
  const uint16_t palette[]={0x1595,0x32B2,0x29AA,0x6264,0x492C,0x3BC5};
  const uint16_t accent=palette[(seed>>4)%6u];
  const uint16_t base=(kind==FOLDER||kind==PARENT)?0x012C:0x0842;
  lcd.fillRoundRect(x,y,side,side,3,base);
  for(int i=0;i<8;i++) {
    const int t=(int)((seed>>(i*3u%23u))&7u);
    lcd.drawLine(x+(side*i)/8,y,x+(side*(i+2))/8,
                 y+side-1,(i&1)?accent:0x22D2);
    if(t&2)lcd.drawFastHLine(x+3,y+4+i*(side-9)/9,side-6,0x11A8);
  }
  if(kind==FOLDER||kind==PARENT) {
    lcd.fillRoundRect(x+12,y+21,side-24,side/2,3,0xFCC0);
    lcd.fillRect(x+12,y+17,side/3,8,0xFDC0);
    lcd.drawFastHLine(x+16,y+32,side-32,0xEE00);
  } else {
    // PCM waveform / musical bars: not a text-only "VGM" placeholder.
    for(int i=0;i<7;i++) {
      const int level=8+(int)((seed>>(i*4u%23u))&15u);
      lcd.fillRect(x+11+i*(side-20)/7,y+side/2-level/2,4,level,
                   i&1?0xFFE0:0x5FFE);
    }
    lcd.fillCircle(x+side/2,y+side/3,5,0xFFFF);
  }
  lcd.fillRect(x+3,y+side-18,side-6,15,0x0020);
  lcd.setTextSize(1.5f);
  lcd.setTextColor(kind==FOLDER||kind==PARENT?0xFFE0:0xAFE9);
  lcd.drawCenterString(kind==FOLDER?"DIR":kind==PARENT?"../":
                        kind==MDX?"MDX":"VGM",x+side/2,y+side-18);
}
// R67 FIX4: shared decoded artwork, not a cache of file *paths* alone.
// The old browser called SD.exists/Open many times and decoded PNG/JPEG on
// *every* selection, then decoded the identical cover on Now Playing.
// This one RAM cache is shared across filer.cpp and voice.cpp via the
// externally-linked inline function (NOT 'static inline', which would make
// a separate cache in each translation unit).
static constexpr int CACHE_SIDE=72;
static constexpr int CACHE_COUNT=3; // 3 * 72 * 72 * 2 = 31,104 RGB565 bytes
struct CoverCache {
  LGFX_Sprite image;
  char key[320];
  Kind kind;
  uint32_t age;
  bool ready;
  CoverCache() : image(&M5Cardputer.Display), kind(PARENT), age(0), ready(false) {
    key[0]=0;
  }
};
inline CoverCache* shared_entries() {
  static CoverCache entries[CACHE_COUNT];
  return entries;
}
inline uint32_t& shared_age() {
  static uint32_t age=0;
  return age;
}
inline CoverCache* find_cached(const char* key,Kind kind) {
  if(!key||!*key)return nullptr;
  CoverCache* entries=shared_entries();
  for(int i=0;i<CACHE_COUNT;++i) {
    if(entries[i].ready && entries[i].kind==kind &&
       strcmp(entries[i].key,key)==0) {
      entries[i].age=++shared_age();
      return &entries[i];
    }
  }
  return nullptr;
}
// Called once for a *settled* highlight after a short idle period, or
// once on playback if there was no time to warm it in the browser.
// A missing/bad sidecar is cached as the local fallback tile too.
inline bool warm(const char* key,Kind kind) {
  if(kind==PARENT || !key || !*key)return false;
  if(find_cached(key,kind))return true;
  CoverCache* entries=shared_entries();
  CoverCache* slot=&entries[0];
  for(int i=0;i<CACHE_COUNT;++i) {
    if(!entries[i].ready) { slot=&entries[i]; break; }
    if(entries[i].age<slot->age)slot=&entries[i];
  }
  // Clear old identity before allocating/repainting. On allocation failure
  // the UI draws a deterministic no-SD fallback instead.
  slot->ready=false;
  const int n=snprintf(slot->key,sizeof(slot->key),"%s",key);
  if(n<0 || (size_t)n>=sizeof(slot->key))return false;
  slot->kind=kind;
  slot->image.setColorDepth(16);
  if(slot->image.getBuffer()==nullptr && !slot->image.createSprite(CACHE_SIDE,CACHE_SIDE))
    return false;
  slot->image.fillScreen(0x0842);
  bool rendered=false;
  char candidate[320]={};
  for(unsigned which=0;which<22 && !rendered;++which) {
    if(!resolve(key,kind,candidate,sizeof(candidate),which))break;
    slot->image.fillRect(0,0,CACHE_SIDE,CACHE_SIDE,0x0842);
    rendered=draw_real(slot->image,candidate,0,0,CACHE_SIDE);
    if(!rendered)Serial.printf("Cardputer cover decode failed: %s\n",candidate);
  }
  if(!rendered)draw_default(slot->image,key,kind,0,0,CACHE_SIDE);
  slot->image.setPivot(CACHE_SIDE/2,CACHE_SIDE/2);
  slot->ready=true;
  slot->age=++shared_age();
  return true;
}
// During fast scrolling allow_sd=false: NO SD.exists, File.open or PNG/JPEG
// decoder is executed. Once stable, warm() runs and draw() uses only RGB565.
// Both the 62px browser and 72px playback image reuse the exact same 72px
// decoded bitmap (nearest-neighbour rotate/zoom for the small browser tile).
static inline void draw(const char* fullpath,Kind kind,
                        int x,int y,int side,bool allow_sd=true) {
  auto& lcd=M5Cardputer.Display;
  if(side<16)return;
  lcd.fillRoundRect(x-2,y-2,side+4,side+4,4,0x09C4);
  CoverCache* entry=find_cached(fullpath,kind);
  if(!entry && allow_sd && warm(fullpath,kind))
    entry=find_cached(fullpath,kind);
  if(entry && entry->image.getBuffer()) {
    if(side==CACHE_SIDE)entry->image.pushSprite(x,y);
    else {
      const float scale=(float)side/(float)CACHE_SIDE;
      entry->image.pushRotateZoom((float)x+(float)side*0.5f,
                                  (float)y+(float)side*0.5f,
                                  0.0f,scale,scale);
    }
  } else {
    // Instant default art on cursor move, without touching the SD card.
    lcd.fillRect(x,y,side,side,0x0842);
    draw_default(lcd,fullpath,kind,x,y,side);
  }
  lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
}
} // namespace cardputer_artwork
#endif
