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
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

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
template<typename Canvas>
static inline bool draw_real(Canvas& lcd,const char* path,int x,int y,int side) {
  if(!path||!exists_regular(path))return false;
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
template<typename Canvas>
static inline void draw_default(Canvas& lcd,const char* track,Kind kind,int x,int y,int side) {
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
// R67 FIX4: cache *decoded RGB565 pixels*, not just image paths or raw JPEG.
// Four recent cover bitmaps in RAM; no writes to microSD and no background
// decode during fast cursor movement. Both browser and playback reuse sprites.
struct DecodedThumb {
  LGFX_Sprite image;
  char name[320];
  Kind kind;
  uint16_t side;
  uint32_t age;
  bool valid;
  DecodedThumb():image(&M5Cardputer.Display),kind(VGM),side(0),age(0),valid(false) {
    name[0] = 0;
  }
};
inline DecodedThumb* thumbnails() {
  static DecodedThumb cache[4];
  return cache;
}
inline uint32_t& age_counter() {
  static uint32_t age = 0;
  return age;
}
template<typename Canvas>
static inline void render_cover(Canvas& lcd,const char* fullpath,Kind kind,
                                int x,int y,int side) {
  lcd.fillRoundRect(x-2,y-2,side+4,side+4,4,0x09C4);
  char candidate[320]={};
  bool rendered=false;
  for(unsigned which=0;which<22&&!rendered;++which) {
    if(!resolve(fullpath,kind,candidate,sizeof(candidate),which))break;
    lcd.fillRect(x,y,side,side,0x0842);
    rendered=draw_real(lcd,candidate,x,y,side);
    if(!rendered)Serial.printf("Cardputer cover decode failed: %s\n",candidate);
  }
  if(!rendered)draw_default(lcd,fullpath,kind,x,y,side);
  lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
}
// Fast, SD-free placeholder while the user scrolls through filenames.
static inline void draw_placeholder(const char* fullpath,Kind kind,
                                    int x,int y,int side) {
  auto& lcd=M5Cardputer.Display;
  if(side<16)return;
  lcd.fillRect(x-2,y-2,side+4,side+4,0x09C4);
  draw_default(lcd,fullpath,kind,x,y,side);
  lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
}
static inline void draw(const char* fullpath,Kind kind,
                        int x,int y,int side) {
  auto& lcd=M5Cardputer.Display;
  if(!fullpath||side<16)return;
  // A recent selection is pasted directly from the decoded sprite.
  // No SD.exists, SD.open, JPEG marker scan, PNG header read or decode.
  DecodedThumb* cache=thumbnails();
  uint32_t stamp=++age_counter();
  for(unsigned i=0;i<4;++i) {
    DecodedThumb& e=cache[i];
    if(e.valid&&e.side==side&&e.kind==kind
        &&strcmp(e.name,fullpath)==0) {
      e.age=stamp;
      lcd.fillRect(x-2,y-2,side+4,side+4,0x09C4);
      e.image.pushSprite(x,y);
      lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
      return;
    }
  }
  unsigned victim=0;
  for(unsigned i=0;i<4;++i) {
    if(!cache[i].valid){victim=i;break;}
    if(cache[i].age<cache[victim].age)victim=i;
  }
  DecodedThumb& e=cache[victim];
  e.valid=false;
  if(e.side!=side) {
    e.image.deleteSprite();
    e.image.setColorDepth(16);
    if(!e.image.createSprite(side,side)) {
      // Still render in a low-memory situation; never hide artwork.
      render_cover(lcd,fullpath,kind,x,y,side);
      return;
    }
    e.side=(uint16_t)side;
  }
  // Leave a small margin in the sprite for its border.
  e.image.fillSprite(0x09C4);
  // The browser/frame covers use a 2px border; render it on LCD, while
  // the cached bitmap contains the actual square artwork.
  char candidate[320]={};
  bool rendered=false;
  for(unsigned which=0;which<22&&!rendered;++which) {
    if(!resolve(fullpath,kind,candidate,sizeof(candidate),which))break;
    e.image.fillRect(0,0,side,side,0x0842);
    rendered=draw_real(e.image,candidate,0,0,side);
    if(!rendered)Serial.printf("Cardputer cover decode failed: %s\n",candidate);
  }
  if(!rendered)draw_default(e.image,fullpath,kind,0,0,side);
  snprintf(e.name,sizeof(e.name),"%s",fullpath);
  e.kind=kind; e.age=stamp; e.valid=true;
  lcd.fillRect(x-2,y-2,side+4,side+4,0x09C4);
  e.image.pushSprite(x,y);
  lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
}

// FIX8: true asynchronous browser artwork. The worker owns a separate
// 16-bit sprite and performs ALL microSD probing/JPEG/PNG decoding off
// the keyboard/display thread. UI only transfers finished RGB565 pixels
// into the existing 4-entry decoded cover cache and calls pushSprite.
// The now-playing screen retains the original synchronous cached draw().
struct AsyncCover {
  LGFX_Sprite scratch;
  char path[320]={};
  Kind kind=VGM;
  uint16_t side=62;
  std::atomic<uint32_t> requested{0};
  std::atomic<uint32_t> published{0};
  uint32_t completed=0;
  bool bitmap_valid=false;
  TaskHandle_t task=nullptr;
  portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
  AsyncCover():scratch(&M5Cardputer.Display){}
};
inline AsyncCover& pending_cover() {static AsyncCover job;return job;}
static inline void cover_worker(void*) {
  AsyncCover& job=pending_cover();
  uint32_t handled=0;
  while(true) {
    const uint32_t requested=job.requested.load(std::memory_order_acquire);
    if(requested==handled) {
      ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
      continue;
    }
    handled=requested;
    char path[320];
    Kind kind;int side;
    portENTER_CRITICAL(&job.mux);
    snprintf(path,sizeof(path),"%s",job.path);
    kind=job.kind;side=job.side;
    portEXIT_CRITICAL(&job.mux);
    // Never modify the backing sprite while the UI is transferring it.
    while(job.published.load(std::memory_order_acquire)) {
      if(job.requested.load(std::memory_order_acquire)!=handled)break;
      vTaskDelay(1);
    }
    if(job.requested.load(std::memory_order_acquire)!=handled)continue;
    bool good=true;
    if(job.scratch.width()!=side || job.scratch.height()!=side) {
      job.scratch.deleteSprite();
      job.scratch.setColorDepth(16);
      good=job.scratch.createSprite(side,side)!=nullptr;
    }
    if(good) {
      job.scratch.fillSprite(0x09C4);
      char candidate[320]={};
      bool rendered=false;
      // Background decoder: foreground never calls SD.exists/open.
      for(unsigned which=0;which<22&&!rendered;++which) {
        if(job.requested.load(std::memory_order_acquire)!=handled)break;
        if(!resolve(path,kind,candidate,sizeof(candidate),which))break;
        job.scratch.fillRect(0,0,side,side,0x0842);
        rendered=draw_real(job.scratch,candidate,0,0,side);
      }
      if(job.requested.load(std::memory_order_acquire)!=handled)continue;
      if(!rendered)draw_default(job.scratch,path,kind,0,0,side);
    }
    if(job.requested.load(std::memory_order_acquire)!=handled)continue;
    job.bitmap_valid=good;
    job.published.store(handled,std::memory_order_release);
    while(job.published.load(std::memory_order_acquire)!=0) {
      if(job.requested.load(std::memory_order_acquire)!=handled)break;
      vTaskDelay(1);
    }
  }
}
static inline void cancel_async() {
  AsyncCover& job=pending_cover();
  job.requested.fetch_add(1,std::memory_order_acq_rel);
  job.published.store(0,std::memory_order_release);
  portENTER_CRITICAL(&job.mux);
  job.path[0]=0;
  portEXIT_CRITICAL(&job.mux);
  job.completed=0;
  if(job.task)xTaskNotifyGive(job.task);
}
static inline bool draw_async(const char* fullpath,Kind kind,int x,int y,int side) {
  if(!fullpath||side<16)return true;
  auto& lcd=M5Cardputer.Display;
  DecodedThumb* cache=thumbnails();
  for(unsigned i=0;i<4;++i) {
    DecodedThumb& e=cache[i];
    if(e.valid&&e.side==side&&e.kind==kind&&strcmp(e.name,fullpath)==0) {
      e.age=++age_counter();
      lcd.fillRect(x-2,y-2,side+4,side+4,0x09C4);
      e.image.pushSprite(x,y);
      lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
      return true;
    }
  }
  AsyncCover& job=pending_cover();
  if(!job.task) {
    if(xTaskCreatePinnedToCore(cover_worker,"CoverDecode",6144,nullptr,1,&job.task,0)!=pdPASS) {
      job.task=nullptr;
      return true; // low-memory fallback: placeholder remains, never block keys
    }
  }
  const uint32_t ready=job.published.load(std::memory_order_acquire);
  const uint32_t current=job.requested.load(std::memory_order_acquire);
  if(ready && ready==current && strcmp(job.path,fullpath)==0 &&
     job.kind==kind && job.side==side) {
    const bool valid=job.bitmap_valid;
    if(valid) {
      unsigned victim=0;
      for(unsigned i=0;i<4;++i) {
        if(!cache[i].valid){victim=i;break;}
        if(cache[i].age<cache[victim].age)victim=i;
      }
      DecodedThumb& e=cache[victim];
      e.valid=false;
      if(e.side!=side) {
        e.image.deleteSprite();
        e.image.setColorDepth(16);
        if(e.image.createSprite(side,side))e.side=(uint16_t)side;
      }
      if(e.side==side&&e.image.getBuffer()&&job.scratch.getBuffer()) {
        memcpy(e.image.getBuffer(),job.scratch.getBuffer(),(size_t)side*side*2u);
        snprintf(e.name,sizeof(e.name),"%s",fullpath);
        e.kind=kind;e.age=++age_counter();e.valid=true;
        lcd.fillRect(x-2,y-2,side+4,side+4,0x09C4);
        e.image.pushSprite(x,y);
        lcd.drawRoundRect(x-2,y-2,side+4,side+4,4,0x35AA);
      }
    }
    job.completed=current;
    job.published.store(0,std::memory_order_release);
    return true;
  }
  if(!ready && job.completed==current && current&&job.path[0]&&
     strcmp(job.path,fullpath)==0 && job.kind==kind && job.side==side)
    return true;
  if(strcmp(job.path,fullpath)==0&&job.kind==kind&&job.side==side)
    return false; // already queued/decoding on worker; keep polling
  portENTER_CRITICAL(&job.mux);
  snprintf(job.path,sizeof(job.path),"%s",fullpath);
  job.kind=kind;
  job.side=(uint16_t)side;
  job.completed=0;
  job.published.store(0,std::memory_order_release);
  job.requested.fetch_add(1,std::memory_order_release);
  portEXIT_CRITICAL(&job.mux);
  xTaskNotifyGive(job.task);
  return false;
}
} // namespace cardputer_artwork
#endif
