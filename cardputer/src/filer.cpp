#if defined(IS_CARDPUTER)
#include <SD.h> // Must precede M5GFX/M5Cardputer for drawJpgFile(fs::FS,...)
#include <M5Cardputer.h>
#include <SPI.h>
#include <time.h>
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
// #include <ESP32-targz.h>
#include "filer.hpp"
#include "cardputer_artwork.hpp"
#include "misakiSJIS.h"

int vol = 96;
bool loopflag = false;
bool menuflag = false;
bool playall = false;
bool playend = false;
char *gtitle = nullptr;
int sel = 0;
int disp = 0;
int pcmvol = 0;
int pcmskip = 0;


struct fl *filelist = nullptr;

int filenum = 0;
uint8_t cdir[PATHMAX] = "/";
uint8_t dirs[DIRMAX][PATHMAX] = {"/"};
int dirnum = 0;

const char statstr[STATNUM][STATMAX] = {"         ", "loading ", "playing  ", "play all "}; 
// ビットパターン表示
// d: 8ビットパターンデータ
//
void bitdisp(byte x, byte y, uint8_t d ) {
  for (byte i=0; i<8;i++) {
    if (d & 0x80>>i) {
      if(x + i < 232 && y < 64){
          M5.Display.drawPixel(x + i ,y , WHITE);
          M5.Display.drawPixel(x + i ,y + 1 , WHITE);
          M5.Display.drawPixel(x + i + 1 ,y , WHITE);
          M5.Display.drawPixel(x + i + 1 ,y + 1, WHITE);
      }
    }      
  }
}
// フォントパターンを画面に表示する
// 引数
// x,y 表示位置
//  pUTF8 表示する文字列
// ※半角文字は全角文字に置き換えを行う
//
void drawJPChar(byte x, byte y, char *data) {
  byte buf[60][8];  //160x8ドットのバナー表示パターン
  int n = 0;
  // バナー用パターン作成
  for (byte i=0; i < 60 && data[i] != 0; i++) {
    data = getFontData(&buf[i][0], data, false);  // フォントデータの取得    
    n++;
  }
  // ドット表示
  for (byte i=0; i < 8; i++) {
    for (byte j=0; j < n; j++){
        bitdisp(x * 2 + (j * 8) ,y * 2 + i , buf[j][i]);
    }
  }
}

/* void disptitle(int stat, char *title){
  M5Cardputer.Display.setTextSize(2.0f);
  M5Cardputer.Display.setCursor(0, 0);
  M5Cardputer.Display.fillRect(0, 0, 240, 34, BLACK);
  M5Cardputer.Display.setTextColor(OLIVE);
  M5Cardputer.Display.printf("vgmM5 %.1f ", VERSION);
  // M5Cardputer.Display.setTextColor(GREEN);
    // M5Cardputer.Display.printf("%s", statstr[stat % STATNUM]);
  M5Cardputer.Display.drawLine(0,33,240,33,OLIVE);
  if(title){
    M5Cardputer.Display.setCursor(0, 18);
    M5Cardputer.Display.setTextColor(WHITE);
    M5Cardputer.Display.setTextSize(1.5f);
    M5Cardputer.Display.printf("%.*s", 26, title);
    M5Cardputer.Display.setTextSize(2);
  }
} */

// R67 browser help is a full-screen overlay. M toggles without losing cursor.
static bool browser_help_visible = false;

void dispmenu() {
  browser_help_visible = true;
  auto& lcd = M5Cardputer.Display;
  lcd.fillScreen(BLACK);
  lcd.setTextSize(2.0f);
  lcd.setTextColor(CYAN);
  lcd.drawString("KEY HELP", 5, 2);
  lcd.setTextSize(1.5f);
  lcd.setTextColor(GREEN);
  lcd.drawString("M:CLOSE", 180, 6);
  lcd.drawLine(0, 26, 239, 26, 0x2C68);
  lcd.setTextColor(WHITE);
  lcd.drawString("; / .    MOVE UP/DOWN", 7, 32);
  lcd.drawString(", / /    PAGE UP/DOWN", 7, 52);
  lcd.drawString("SPACE    PLAY / STOP", 7, 72);
  lcd.drawString("A ALL    B BACK", 7, 92);
  lcd.drawString("+/-      VOLUME", 7, 112);
}

void hitkey(){
  M5Cardputer.update();
  if (M5Cardputer.Keyboard.isChange()) {
    if (M5Cardputer.Keyboard.isKeyPressed(' ')){
      playend = true;
      playall = false;
     // printf("space pressed \n");
    }
    if (M5Cardputer.Keyboard.isKeyPressed('=')){
      int v = M5.Speaker.getVolume() + 20;
      if(v > 255) v = 255;
      M5.Speaker.setVolume(v);
    }
    if (M5Cardputer.Keyboard.isKeyPressed('-')){
      int v = M5.Speaker.getVolume() - 20;
      if(v < 0) v = 0;
      M5.Speaker.setVolume(v);
    }
    if (M5Cardputer.Keyboard.isKeyPressed('7')){
      pcmskip -= 10;
      if(pcmskip < 200)
        pcmskip = 200;
    }
    if (M5Cardputer.Keyboard.isKeyPressed('8')){
      pcmskip += 10;
      if(pcmskip > 400)
        pcmskip = 400;
    }
    if (M5Cardputer.Keyboard.isKeyPressed('9')){
      pcmvol -= 20;
      if(pcmvol < -255)
        pcmvol = -255;
    }
    if (M5Cardputer.Keyboard.isKeyPressed('0')){
      pcmvol += 20;
      if(pcmvol > 255)
        pcmvol = 255;
    }
    if (M5Cardputer.Keyboard.isKeyPressed('a')){
      playall = !playall;
      loopflag = false;
      disptitle(playall? STATALL: STATCLR, gtitle);
      //printf("a pressed \n");
    }
    if (M5Cardputer.Keyboard.isKeyPressed('m')){
      menuflag = !menuflag;
      if(menuflag)
        dispmenu();
      //printf("m pressed \n");
    }
    if (M5Cardputer.Keyboard.isKeyPressed('l')){
      loopflag = !loopflag;
      //printf("p pressed \n");
    }
  }
}

bool isvgmfile(const char *fileName) {
  int i; char exttmp[5];
  exttmp[4] = 0;
  const char *ext = strrchr(fileName, '.');
  if(ext == NULL)
    return false;
  if (strlen(ext) != 4) return false;
  for(i = 0; i < 4; i++)
    exttmp[i] = tolower((unsigned char)ext[i]);

  return (strcmp(".vgm", exttmp) == 0 || strcmp(".vgz", exttmp) == 0);
}

bool ismdxfile(const char *fileName) {
  int i; char exttmp[5];
  exttmp[4] = 0;
  const char *ext = strrchr(fileName, '.');
  if(ext == NULL)
    return false;
  if (strlen(ext) != 4) return false;
  for(i = 0; i < 4; i++)
    exttmp[i] = tolower((unsigned char)ext[i]);
  return (strcmp(".mdx", exttmp) == 0);
}

static int makevgmlist_sync(fs::FS &fs) {
  int i = 0;
  if (filelist == nullptr) {
      filelist = (struct fl *)malloc(sizeof(struct fl) * LISTMAX);
  }
  if (filelist == nullptr) return 0;
 // printf("ck1\n");
   //printf("ck6 %s\n", cdir);
  File root = fs.open((const char *)cdir);
  if (!root.isDirectory()) {
    return 0;
  }
  //printf("ck7 %d\n", dirnum);
  memset(filelist, 0, sizeof(struct fl) * LISTMAX);
  if(dirnum > 0){
    strcpy((char *)filelist[0].filename, (char *)dirs[dirnum - 1]);
    filelist[0].type = TYPE_UDIR;
    i++;
  }
  File file = root.openNextFile();
  while (file) {
 //   printf("ck8 %s\n", file.name());
    if (i == LISTMAX)
      break;
//    sprintf((char *)filelist[i].filename, "/%.*s", PATHMAX - 2, file.name());
//    printf("ck4 %d %s\n", i, filelist[i]);
    if (isvgmfile((const char *)file.name())){
      snprintf((char*)filelist[i].filename, PATHMAX, "%s", file.name());
      filelist[i].type = TYPE_VGM;
      i++;
    } else if (ismdxfile((const char *)file.name())){
      snprintf((char*)filelist[i].filename, PATHMAX, "%s", file.name());
      filelist[i].type = TYPE_MDX;
      i++;
    } else if(file.isDirectory()){
      const char* fname = file.name();
      if (strcmp(fname, "System Volume Information") != 0 && strcmp(fname, "/System Volume Information") != 0) {
        snprintf((char*)filelist[i].filename, PATHMAX, "%s", fname);
        filelist[i].type = TYPE_SDIR;
        i++;
      }
    }
//    printf("ck5 %d %s\n", i, filelist[i]);
    file = root.openNextFile();
//    printf("ck6\n");
  }
  return i;
}


// FIX8: the microSD file system is enumerated in a low-priority Core0 worker.
// The UI's filelist is NEVER touched by the worker. Only eight entries are
// staged at a time (2.1KiB), avoiding a second 65KiB table on PSRAM-less S3.
// The active screen and keyboard never wait for openNextFile()/SD I/O.
namespace {
constexpr unsigned BROWSE_BATCH = 8;
portMUX_TYPE browse_request_mux = portMUX_INITIALIZER_UNLOCKED;
std::atomic<uint32_t> browse_generation{0};
std::atomic<uint32_t> browse_published{0};
std::atomic<bool> browse_scan_done{true};
TaskHandle_t browse_task_handle = nullptr;
char browse_request_path[PATHMAX] = "/";
int browse_request_limit = LISTMAX;
struct fl browse_staged[BROWSE_BATCH];
uint8_t browse_staged_count = 0;
bool browse_staged_last = false;

static bool browse_publish(uint32_t generation,const struct fl *items,
                           uint8_t count,bool last) {
    while(browse_published.load(std::memory_order_acquire) != 0) {
        if(browse_generation.load(std::memory_order_acquire) != generation)
            return false; // the user has already entered another folder
        vTaskDelay(1);
    }
    if(browse_generation.load(std::memory_order_acquire) != generation)
        return false;
    if(count) memcpy(browse_staged,items,(size_t)count*sizeof(struct fl));
    browse_staged_count=count;
    browse_staged_last=last;
    browse_published.store(generation,std::memory_order_release);
    while(browse_published.load(std::memory_order_acquire) != 0) {
        if(browse_generation.load(std::memory_order_acquire) != generation)
            return false;
        vTaskDelay(1);
    }
    return browse_generation.load(std::memory_order_acquire) == generation;
}
static void browse_worker(void*) {
    uint32_t handled=0;
    static struct fl chunk[BROWSE_BATCH]; // one worker instance; do not consume 2KiB of FreeRTOS task stack
    while(true) {
        const uint32_t wanted=browse_generation.load(std::memory_order_acquire);
        if(wanted==handled) {
            ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
            continue;
        }
        handled=wanted;
        char path[PATHMAX];
        int limit=LISTMAX;
        portENTER_CRITICAL(&browse_request_mux);
        snprintf(path,sizeof(path),"%s",browse_request_path);
        limit=browse_request_limit;
        portEXIT_CRITICAL(&browse_request_mux);
        File root=SD.open(path,FILE_READ);
        uint8_t chunk_count=0;
        int total=0;
        if(root && root.isDirectory()) {
            File item=root.openNextFile();
            while(item && browse_generation.load(std::memory_order_acquire)==handled) {
                struct fl entry={};
                const char* name=item.name();
                if(item.isDirectory()) {
                    if(strcmp(name,"System Volume Information")!=0 &&
                       strcmp(name,"/System Volume Information")!=0) {
                        entry.type=TYPE_SDIR;
                    }
                } else if(isvgmfile(name)) {
                    entry.type=TYPE_VGM;
                } else if(ismdxfile(name)) {
                    entry.type=TYPE_MDX;
                }
                if(entry.type) {
                    snprintf((char*)entry.filename,PATHMAX,"%s",name);
                    entry.size_bytes=(uint32_t)item.size();
                    // File headers are read on the worker, never in UI drawing.
                    if(entry.type==TYPE_VGM && entry.size_bytes>=0xB0 &&
                       !cardputer_artwork::ext_is(name,".vgz")) {
                        uint8_t header[0xB0]={};
                        if(item.read(header,sizeof(header))==(int)sizeof(header) &&
                           memcmp(header,"Vgm ",4)==0) {
                            const bool opm=header[0x30]||header[0x31]||
                                           header[0x32]||header[0x33];
                            const bool c140=header[0xA8]||header[0xA9]||
                                            header[0xAA]||header[0xAB];
                            entry.chip_info=opm?(c140?1:2):(c140?3:0);
                        }
                    }
                    chunk[chunk_count++]=entry;
                    ++total;
                    if(chunk_count==BROWSE_BATCH) {
                        if(!browse_publish(handled,chunk,chunk_count,false))break;
                        chunk_count=0;
                    }
                }
                item.close();
                if(total>=limit)break;
                item=root.openNextFile();
            }
            if(item)item.close();
            root.close();
        } else if(root) root.close();
        if(browse_generation.load(std::memory_order_acquire)==handled)
            (void)browse_publish(handled,chunk,chunk_count,true);
    }
}
} // namespace

bool browser_async_busy() { return !browse_scan_done.load(std::memory_order_acquire); }

void browser_async_cancel() {
    browse_generation.fetch_add(1,std::memory_order_acq_rel);
    browse_published.store(0,std::memory_order_release);
    browse_scan_done.store(true,std::memory_order_release);
    if(browse_task_handle)xTaskNotifyGive(browse_task_handle);
}

bool browser_async_poll() {
    const uint32_t ready=browse_published.load(std::memory_order_acquire);
    if(!ready)return false;
    if(ready!=browse_generation.load(std::memory_order_acquire)) {
        browse_published.store(0,std::memory_order_release);
        return false;
    }
    const unsigned added=(unsigned)browse_staged_count;
    if(filelist && added && filenum+added<=LISTMAX) {
        memcpy(&filelist[filenum],browse_staged,added*sizeof(struct fl));
        filenum+=(int)added;
    }
    if(browse_staged_last)browse_scan_done.store(true,std::memory_order_release);
    browse_published.store(0,std::memory_order_release);
    return added!=0||browse_staged_last;
}

int makevgmlist(fs::FS &fs) {
    if(!filelist)filelist=(struct fl*)malloc(sizeof(struct fl)*LISTMAX);
    if(!filelist)return 0;
    if(!browse_task_handle) {
        const BaseType_t ok=xTaskCreatePinnedToCore(
            browse_worker,"VgmFolderScan",4096,nullptr,1,&browse_task_handle,0);
        if(ok!=pdPASS) {
            browse_task_handle=nullptr;
            return makevgmlist_sync(fs); // graceful fallback on low-memory
        }
    }
    // The caller returns immediately; parent navigation is usable even
    // before the first batch of directory entries is available.
    filenum=0;
    if(dirnum>0) {
        memset(&filelist[0],0,sizeof(filelist[0]));
        snprintf((char*)filelist[0].filename,PATHMAX,"%s",(char*)dirs[dirnum-1]);
        filelist[0].type=TYPE_UDIR;
        filenum=1;
    }
    browse_scan_done.store(false,std::memory_order_release);
    browse_published.store(0,std::memory_order_release);
    portENTER_CRITICAL(&browse_request_mux);
    snprintf(browse_request_path,sizeof(browse_request_path),"%s",(char*)cdir);
    browse_request_limit=LISTMAX-filenum;
    browse_generation.fetch_add(1,std::memory_order_release);
    portEXIT_CRITICAL(&browse_request_mux);
    xTaskNotifyGive(browse_task_handle);
    return filenum;
}

// Actual Cardputer screen: 240x135 pixels.
// Header 0..26; list x=0..141 (5 x 21px rows); detail x=145..239.
// Do not use the bottom 19px for permanently visible help text.
static bool browser_make_path(char* out, size_t cap, const char* item) {
  if (!out || !cap || !item || !*item) return false;
  int written;
  if (*item == '/') written = snprintf(out, cap, "%s", item);
  else written = snprintf(out, cap, "%s%s%s", (const char*)cdir,
                          strcmp((const char*)cdir, "/")==0 ? "" : "/", item);
  return written >= 0 && (size_t)written < cap;
}

static bool browser_draw_info(int selection,bool load_artwork) {
  auto& lcd=M5Cardputer.Display;
  lcd.fillRect(144,27,96,108,BLACK);
  lcd.drawFastVLine(143,27,108,0x2C68);
  if(selection<0||selection>=filenum||!filelist)return true;
  const struct fl& entry=filelist[selection];
  const bool dir=entry.type==TYPE_SDIR||entry.type==TYPE_UDIR;
  const char* stored=(const char*)entry.filename;
  const char* slash=strrchr(stored,'/');
  const char* name=slash&&slash[1]?slash+1:stored;
  char path[PATHMAX+16]={};
  if(!browser_make_path(path,sizeof(path),stored))return true;
  const cardputer_artwork::Kind kind =
      entry.type==TYPE_UDIR ? cardputer_artwork::PARENT :
      entry.type==TYPE_SDIR ? cardputer_artwork::FOLDER :
      entry.type==TYPE_MDX ? cardputer_artwork::MDX : cardputer_artwork::VGM;
  // Scrolling never opens/decodes artwork or headers. Decode at most once
  // after the cursor settles; decoded RGB565 thumbnails stay cached in RAM.
  if(!load_artwork) {
    cardputer_artwork::draw_placeholder(path,kind,161,31,62);
    return true;
  }
  if(!cardputer_artwork::draw_async(path,kind,161,31,62))
    return false; // render pending in Core0 worker: never block keys

  const char* format=dir?"DIR":entry.type==TYPE_MDX?"MDX":"VGM";
  String ext=String(strrchr(name,'.')?strrchr(name,'.'):"");
  ext.toLowerCase();
  if(!dir&&ext==".vgz")format="VGZ";
  String sizeinfo="";
  String chips=dir?(entry.type==TYPE_UDIR?"PARENT /":"OPEN /"):"AUDIO FILE";

  if(!dir) {
    const uint32_t length=entry.size_bytes;
    if(length) {
      char human[16];
      if(length>=1048576u)snprintf(human,sizeof(human),"%lu.%luM",
        (unsigned long)(length/1048576u),
        (unsigned long)((length%1048576u)*10u/1048576u));
      else snprintf(human,sizeof(human),"%luK",(unsigned long)((length+1023u)/1024u));
      sizeinfo=human;
    }
    if(entry.chip_info==1)chips="OPM+C140";
    else if(entry.chip_info==2)chips="YM2151";
    else if(entry.chip_info==3)chips="C140";
    else if(ext==".vgz")chips="COMPRESSED";
    else if(entry.type==TYPE_MDX)chips="X68000 MDX";
  }
  lcd.setTextSize(1.5f);
  lcd.setTextColor(dir?CYAN:0x9FE7);
  String line=String(format)+(sizeinfo.length()?" "+sizeinfo:"");
  while(line.length()>0&&lcd.textWidth(line)>87)line.remove(line.length()-1);
  lcd.drawString(line,148,99);
  lcd.setTextColor(WHITE);
  while(chips.length()>0&&lcd.textWidth(chips)>87)chips.remove(chips.length()-1);
  lcd.drawString(chips,148,117);
  return true;
}

void dispfiles(int offset, int chosen, bool start) {
  if(browser_help_visible)return;
  auto& lcd=M5Cardputer.Display;
  lcd.fillRect(0,27,143,108,BLACK);
  lcd.setTextSize(1.5f);
  lcd.setTextWrap(false);
  for(int row=0;row<DISPMAX&&row+offset<filenum;++row) {
    const int idx=row+offset;
    if(idx<0||!filelist)break;
    const int y=29+row*21;
    const bool focus=idx==chosen;
    const bool dir=filelist[idx].type==TYPE_SDIR ||
                   filelist[idx].type==TYPE_UDIR;
    if(focus)lcd.fillRoundRect(2,y,139,20,2,start?0x5BC0:0x03A0);
    lcd.setTextColor(focus?BLACK:(dir?CYAN:
                     filelist[idx].type==TYPE_MDX?YELLOW:WHITE));
    const char* name=(const char*)filelist[idx].filename;
    const char* slash=strrchr(name,'/');
    if(slash&&slash[1])name=slash+1;
    // Cyan folder names end with a slash to keep the list compact.
    String text=String(name);
    if(dir && (text.length()==0 || !text.endsWith("/")))text += "/";
    const int width=130;
    while(text.length() && lcd.textWidth(text)>width) {
      int cut=(int)text.length()-1;
      // Preserve folder "/" on truncated names.
      const bool suffix=dir&&text.endsWith("/");
      if(suffix) {
        text.remove(text.length()-1);
        cut=(int)text.length()-1;
      }
      while(cut>0 && (((uint8_t)text[(unsigned)cut]&0xC0u)==0x80u))--cut;
      text.remove((unsigned)cut);
      if(suffix)text += "/";
    }
    lcd.drawString(text,6,y+2);
  }
  browser_draw_info(chosen,false);
}

int selectfile() {
  browser_help_visible=false;
  bool artwork_loaded=false;
  uint32_t artwork_idle_since=millis();
  if(filenum<0)filenum=0;
  if(filenum>0&&sel>=filenum)sel=filenum-1;
  if(sel<0)sel=0;
  if(disp>sel)disp=sel;
  if(filenum>0) {
    disp=(sel/DISPMAX)*DISPMAX;
    dispfiles(disp,sel,false);
  } else {
    auto& lcd=M5Cardputer.Display;
    lcd.fillRect(0,27,240,108,BLACK);
    lcd.setTextSize(1.5f);
    lcd.setTextColor(YELLOW);
    lcd.drawString(browser_async_busy()?"SCANNING FOLDER":"NO MUSIC FILES",7,45);
    lcd.setTextColor(WHITE);
    lcd.drawString("Put VGM/VGZ/MDX",7,67);
    lcd.drawString("on microSD",7,87);
    lcd.drawString("B: RESCAN",7,107);
  }

  // Folder auto-play must wait until the background SD scan has completed.
  // Otherwise a folder containing only the immediately-known parent entry
  // appears empty and silently clears playall before the songs arrive.

  while(1) {
    delay(10); // Keyboard polling must yield to the sound and DMA tasks.
    if(browser_async_poll()) {
      if(sel>=filenum)sel=filenum?filenum-1:0;
      if(filenum>0) {
        disp=(sel/DISPMAX)*DISPMAX;
        if(!browser_help_visible) {
          dispfiles(disp,sel,false);
          artwork_loaded=false;
          artwork_idle_since=millis();
        }
      } else if(!browser_async_busy() && !browser_help_visible) {
        auto& lcd=M5Cardputer.Display;
        lcd.fillRect(0,27,240,108,BLACK);
        lcd.setTextSize(1.5f);lcd.setTextColor(YELLOW);
        lcd.drawString("NO MUSIC FILES",7,45);
        lcd.setTextColor(WHITE);lcd.drawString("B: RESCAN",7,78);
      }
    }
    if(playall && !browser_async_busy()) {
      bool found=false;
      if(filenum>0) {
        int next=sel;
        for(int attempt=0;attempt<filenum;++attempt) {
          next=(next+1)%filenum;
          if(filelist[next].type==TYPE_VGM||filelist[next].type==TYPE_MDX) {
            sel=next;
            disp=(sel/DISPMAX)*DISPMAX;
            dispfiles(disp,sel,true);
            cardputer_artwork::cancel_async();
            browser_async_cancel();
            return sel;
          }
        }
      }
      if(!found)playall=false;
    }
    M5Cardputer.update();
    if(!M5Cardputer.Keyboard.isChange()) {
      if(!browser_help_visible && !artwork_loaded && filenum>0 &&
          (uint32_t)(millis()-artwork_idle_since)>=130u) {
        artwork_loaded=browser_draw_info(sel,true);
      }
      continue;
    }
    const auto state=M5Cardputer.Keyboard.keysState();

    if(M5Cardputer.Keyboard.isKeyPressed('m')) {
      if(browser_help_visible) {
        browser_help_visible=false;
        disptitle(STATCLR,(char*)"");
        if(filenum>0) {dispfiles(disp,sel,false); artwork_loaded=false; artwork_idle_since=millis();}
        else return -1;
      } else {
        dispmenu();
      }
      continue;
    }
    if(browser_help_visible) {
      browser_help_visible=false;
      disptitle(STATCLR,(char*)"");
      if(filenum>0) {dispfiles(disp,sel,false); artwork_loaded=false; artwork_idle_since=millis();}
      else return -1;
      continue;
    }
    if(filenum==0) {
      if(M5Cardputer.Keyboard.isKeyPressed('b')||
         M5Cardputer.Keyboard.isKeyPressed(0x60)||
         M5Cardputer.Keyboard.isKeyPressed('\b')) {
        cardputer_artwork::cancel_async();
        browser_async_cancel();
        if(dirnum>0) {
          --dirnum;snprintf((char*)cdir,PATHMAX,"%s",(char*)dirs[dirnum]);
          sel=disp=0;
        }
        return -1;
      }
      continue;
    }

    bool moved=false;
    if(M5Cardputer.Keyboard.isKeyPressed(';')&&sel>0) {
      --sel; moved=true;
    } else if(M5Cardputer.Keyboard.isKeyPressed('.')&&sel+1<filenum) {
      ++sel; moved=true;
    } else if(M5Cardputer.Keyboard.isKeyPressed(',')&&sel>0) {
      sel=sel>=DISPMAX?sel-DISPMAX:0; moved=true;
    } else if(M5Cardputer.Keyboard.isKeyPressed('/')&&sel<filenum-1) {
      sel=sel+DISPMAX<filenum?sel+DISPMAX:filenum-1; moved=true;
    }
    if(moved) {
      cardputer_artwork::cancel_async();
      artwork_loaded=false;
      artwork_idle_since=millis();
      disp=(sel/DISPMAX)*DISPMAX;
      dispfiles(disp,sel,false);
      continue;
    }
    if(M5Cardputer.Keyboard.isKeyPressed(' ')||state.enter) {
      cardputer_artwork::cancel_async();
      browser_async_cancel();
      playall=false;
      dispfiles(disp,sel,true);
      return sel;
    }
    if(M5Cardputer.Keyboard.isKeyPressed('a')&&
       (filelist[sel].type==TYPE_VGM||filelist[sel].type==TYPE_MDX)) {
      cardputer_artwork::cancel_async();
      browser_async_cancel();
      playall=true;
      loopflag=false;
      dispfiles(disp,sel,true);
      return sel;
    }
    if(M5Cardputer.Keyboard.isKeyPressed('b')||
       M5Cardputer.Keyboard.isKeyPressed(0x60)||
       M5Cardputer.Keyboard.isKeyPressed('\b')) {
      cardputer_artwork::cancel_async();
      browser_async_cancel();
      return -1;
    }
    if(M5Cardputer.Keyboard.isKeyPressed('=')) {
      int value=(int)M5.Speaker.getVolume()+20;
      M5.Speaker.setVolume(value>255?255:value);
    } else if(M5Cardputer.Keyboard.isKeyPressed('-')) {
      int value=(int)M5.Speaker.getVolume()-20;
      M5.Speaker.setVolume(value<0?0:value);
    }
  }
}

bool cnvfile(fs::FS &fs, struct fl *srct, uint8_t *dst){
  bool ret = true;
  //printf("ck4 %d\n", srct->type);
  switch(srct->type){
    case TYPE_VGM:
    case TYPE_MDX:
      if (srct->filename[0] == '/') {
          strcpy((char *)dst, (char *)srct->filename);
      } else {
          sprintf((char *)dst, "%s%s%s", cdir, (strcmp((char*)cdir, "/") == 0)?"":"/",(char *)srct->filename);
      }
      break;
    case TYPE_SDIR:
      if(dirnum == DIRMAX-1)
        break;
      dirnum++;   
      if (srct->filename[0] == '/') {
          strcpy((char *)dirs[dirnum], (char *)srct->filename);
      } else {
          sprintf((char *)dirs[dirnum], "%s%s%s", (char *)cdir, (strcmp((char*)cdir, "/") == 0)?"":"/",(char *)srct->filename);
      }
      strcpy((char *)cdir, (char *)dirs[dirnum]);
      sel = disp = 0;
      ret = false;
      break;
    case TYPE_UDIR:
      dirnum--;   
      strcpy((char *)cdir, (char *)dirs[dirnum]);
//      printf("chk spri4: %s, %d, %d\n", (char *)dirs[dirnum], strlen((char *)dirs[dirnum]), dirnum);
      sel = disp = 0;
      ret = false;
      break;
  }
//  printf("ck5 %s %s %d\n", cdir, dst, ret);
  return ret;
}

void filerinit(){
  sel=0;
  disp=0;
  dirnum=0;
  playall=false;
  snprintf((char*)cdir,PATHMAX,"/");
  snprintf((char*)dirs[0],PATHMAX,"/");
}
#endif // ARDUINO_M5STACK_Cardputer
