#include "libretro.h"
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <string>
static retro_keyboard_callback keyboard{};
static const char* directory;
static unsigned W,H;
static int16_t mouse[4];
static bool held[RETROK_LAST]{};
static std::vector<uint32_t> rgb;
static std::vector<int16_t> audio;
static uint8_t *dos=nullptr;
static size_t dos_size=0;
static bool env(unsigned cmd,void* p){
    switch(cmd){
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:{
        auto m=(retro_memory_map*)p;
        dos=nullptr; dos_size=0;
        if(m->num_descriptors==3){
            const auto &d=m->descriptors[1];
            const auto &first=m->descriptors[0];
            if(d.ptr && (uintptr_t)d.ptr+d.len==(uintptr_t)first.ptr && d.len+first.len>=640*1024){
                dos=(uint8_t*)d.ptr+d.offset;
                dos_size=640*1024;
            }
        }
        return true;
    }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:return *(int*)p==RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK:keyboard=*(retro_keyboard_callback*)p;return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:*(const char**)p=directory;return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE:{
        auto v=(retro_variable*)p;
        if(!strcmp(v->key,"dosbox_pure_cycles")){v->value="13400";return true;}
        if(!strcmp(v->key,"dosbox_pure_audiorate")){v->value="48000";return true;}
        v->value=nullptr;return false;}
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:*(bool*)p=true;return true;
    default:return false;
    }
}
static size_t sound(const int16_t* p,size_t n){
    if(p&&n) audio.insert(audio.end(),p,p+2*n);
    return n;
}
static void video(const void* p,unsigned w,unsigned h,size_t pitch){
    if(!p||w>2048||h>2048)return;
    W=w; H=h; rgb.resize(w*h);
    for(unsigned y=0;y<h;y++)
        memcpy(rgb.data()+w*y,(const uint8_t*)p+pitch*y,4*w);
}
extern "C" {
bool leggi(unsigned addr,unsigned bytes,void* out){
    if (!dos || !out || addr>=dos_size || bytes>dos_size-addr) return false;
    memcpy(out,dos+addr,bytes);
    return true;
}
static int rate;
int frequenza(){return rate;}
bool avvia(const char* root,const char* exe){
    static std::string path,folder;
    path=exe;folder=root;directory=folder.c_str();
    retro_set_environment(env); retro_set_video_refresh(video);
    retro_set_audio_sample([](int16_t a,int16_t b){audio.push_back(a);audio.push_back(b);});
    retro_set_audio_sample_batch(sound);
    retro_set_input_poll([](){});
    retro_set_input_state([](unsigned port,unsigned dev,unsigned,unsigned id)->int16_t{
        if(!port && dev==RETRO_DEVICE_KEYBOARD && id<RETROK_LAST) return held[id];
        return !port&&dev==RETRO_DEVICE_MOUSE&&id<4?mouse[id]:0;
    });
    retro_init();
    retro_game_info game={path.c_str(),nullptr,0,nullptr};
    if (!retro_load_game(&game)) return false;
    retro_system_av_info av{}; retro_get_system_av_info(&av);
    rate=av.timing.sample_rate; return true;
}
void tasto(bool down,int key){if(key<0 || key>=RETROK_LAST) return;held[key]=down;if(keyboard.callback)keyboard.callback(down,key,0,0);}
// Il profilo originale resta visibile fra due frame emulati.
static unsigned ds_sfida=0,indice=0,spinta=0;
void duello(unsigned ds,unsigned pilota,unsigned forza) {
    ds_sfida=ds;indice=pilota;spinta=forza;
}
void passo(int x,int y,int left,int right){
    mouse[0]=x;mouse[1]=y;mouse[2]=left;mouse[3]=right;
    audio.clear();
    static const unsigned char profili[][16]={
{120,75,50,40,30,20,60,40,20,90,115,20,30,70,80,50},
{150,120,100,40,30,20,80,60,40,120,115,30,30,100,120,50},
{120,120,100,40,30,20,80,60,40,110,115,20,30,100,120,50},
{150,120,80,20,10,5,50,40,30,120,115,20,30,70,120,50},
{170,140,100,40,30,20,70,60,40,140,115,20,30,120,120,50},
{200,150,100,50,30,20,100,80,40,175,115,60,50,150,140,50},
    };
    const unsigned ds=ds_sfida;
    ds_sfida=0;
    uint8_t *ram=dos;
    const bool gara=ram && ds && ds<dos_size && dos_size-ds>0xa642 &&
        indice>=1 && indice<=6 && spinta>=76 && spinta<=200 &&
        !ram[ds+0xa642] && !ram[ds+0x926a] && ram[ds+0x923a]==indice &&
        !ram[ds+0x8e76+201] && !ram[ds+0x8f46+201] &&
        !memcmp(ram+ds+0x95e0,profili[indice-1],16);
    if(gara) ram[ds+0x95e0]=spinta;
    retro_run();
    if(gara && dos==ram && ram[ds+0x95e0]==spinta && ram[ds+0x923a]==indice)
        ram[ds+0x95e0]=profili[indice-1][0];
}
const uint32_t* schermo(unsigned* w,unsigned* h){*w=W;*h=H;return rgb.data();}
const int16_t* suono(unsigned* n){*n=audio.size()*2;return audio.data();}
void chiudi(){dos=nullptr;dos_size=0;retro_unload_game();retro_deinit();}
}
