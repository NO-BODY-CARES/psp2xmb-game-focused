/* Host-side tests of the real migration functions and I/O transaction.
 * POSIX adapters model Vita file calls; no PAF or Vita hardware is emulated. */
#include "../shell/gf_migration.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <map>
namespace fs=std::filesystem;
using SceUID=int;
using SceIoStat=struct stat;
struct SceIoDirent { struct stat d_stat; char d_name[256]; };
#define SCE_O_RDONLY O_RDONLY
#define SCE_O_WRONLY O_WRONLY
#define SCE_O_CREAT O_CREAT
#define SCE_O_TRUNC O_TRUNC
#define SCE_SEEK_END SEEK_END
#define SCE_SEEK_SET SEEK_SET
#define SCE_S_ISDIR S_ISDIR
#define sceClibSnprintf snprintf
#define sceClibMemcmp memcmp
#define sceClibMemcpy memcpy
#define sceClibStrncmp strncmp
#define sceClibStrnlen strnlen
#define sce_paf_memset memset
#define MAX_APPS 2048
#define APPS_CACHE "ux0:data/psp2xmb/apps.bin"
static fs::path root;
static std::string fail_path;
static fs::path path(const char *p) {
    if(!strncmp(p,"ux0:",4)) return root/(p+4);
    if(!strncmp(p,"ur0:",4)) return root/"ur0"/(p+4);
    assert(!strncmp(p,"gro0:",5)); return root/"gro0"/(p+5);
}
static int sceIoGetstat(const char *p,SceIoStat *s) { if(stat(path(p).c_str(),s)==0) return 0; return errno==ENOENT?(int)0x80010002u:-1; }
static int sceIoOpen(const char *p,int f,int m) { if((f&O_WRONLY)&&fail_path==p) return -1; return open(path(p).c_str(),f,m); }
static int sceIoRead(int f,void *b,int n) { return read(f,b,n); }
static int sceIoWrite(int f,const void *b,int n) { return write(f,b,n); }
static int sceIoClose(int f) { return close(f); }
static int64_t sceIoLseek(int f,int64_t n,int w) { return lseek(f,n,w); }
static int sceIoMkdir(const char *p,int m) { return mkdir(path(p).c_str(),m); }
static int sceIoRemove(const char *p) { return unlink(path(p).c_str()); }
static int sceIoRename(const char *p,const char *q) { return rename(path(p).c_str(),path(q).c_str()); }
static int sceIoSync(const char *,int) { return 0; }
static DIR *dir;
static int sceIoDopen(const char *p) { dir=opendir(path(p).c_str()); return dir?1:-1; }
static int sceIoDread(int,SceIoDirent *e) { auto *d=readdir(dir); if(!d) return 0; snprintf(e->d_name,sizeof e->d_name,"%s",d->d_name); return fstatat(dirfd(dir),d->d_name,&e->d_stat,0)==0?1:-1; }
static int sceIoDclose(int) { return closedir(dir); }
struct Scratch { char *p; int n; explicit Scratch(int n):p((char*)malloc(n)),n(n){} ~Scratch(){free(p);} };
static const char *const k_app_dirs[3]={"ux0:app","ur0:app","gro0:app"};
static int bubble_id(const char *id,int dev) { return !strncmp(id,"PSPEMU",6)||(dev==1&&!strcmp(id,"URBUBBLE1")); }
static int bubble_platform_id(const char *id,int dev) { return !strcmp(id,"PSPEMU001")?(dev?2:3):!strcmp(id,"PSPEMU002")?2:dev==1&&!strcmp(id,"URBUBBLE1")?3:0; }
// Only the extra-device title-presence rule is modeled; not the SFO parser.
static int sfo_title(const char *p,wchar_t *,int,wchar_t *,Scratch &) { return fs::is_regular_file(path(p)); }
static void xs_log(const char *,...) {}
#include "../shell/gf_migration_io.h"
static void put(const char *p,const std::string &s) { std::ofstream f(path(p),std::ios::binary); f<<s; assert(f.good()); }
static std::string get(const char *p) { std::ifstream f(path(p),std::ios::binary); assert(f.good()); return {std::istreambuf_iterator<char>(f),{}}; }
static void reset() { fs::remove_all(root); fs::create_directories(root/"data/psp2xmb"); fs::create_directories(root/"app/PSPEMU001"); fs::create_directories(root/"app/PSPEMU002"); fail_path.clear(); }
static const char *cats="PSPEMU001 8\nPSPEMU002 4\nPSPEMU002 h\nMEDIA0001 3\nMISSING01 2\nVITAGAME1 9\n";
static const char *settings="hide 1\nhide 2\nhide 3\nhide 4\nhide 5\nhide :\nstart_cat 3\nucat 8 2 Ports\nucat 9 8 Custom PNG\nucat : 4 Games\nwave stock\norder 0123456789:;\n";
static const char *state="3 8\nF 1 4 PSP\nF 2 8 Mixed\nF 3 3 Videos\nF 4 10 Empty\nA PSPEMU001 1\nA PSPEMU002 2\nA VITAGAME1 2\nA MEDIA0001 3\nA MISSING02 3\n";
static void original() { reset(); put(APPS_CACHE,"AXP2"); put(GF_DIR "apps.txt","VITAGAME1 Game      u Game\n"); put(GF_DIR "categories.txt",cats); put(GF_DIR "settings.txt",settings); put(GF_DIR "state.txt",state); put(GF_DIR "names.txt","VITAGAME1=Custom name\n"); put(GF_DIR "order.txt","VITAGAME1 3\n"); put(GF_DIR "played.txt","VITAGAME1 4\n"); }
int main(int argc,char **argv) {
    char tmp[]="/tmp/gf-test-XXXXXX"; root=mkdtemp(tmp); assert(!root.empty());
    reset(); assert(gf_detect()==0); assert(gf_marked()==1); assert(gf_detect()==0); puts("PASS fresh install and marker");
    original(); assert(gf_detect()==1); assert(gf_choose(1)); assert(gf_detect()==0);
    assert(get(GF_DIR "categories.txt")=="PSPEMU001 3\nPSPEMU002 2\nPSPEMU002 h\nMEDIA0001 1\nMISSING01 1\nVITAGAME1 9\n");
    assert(get(GF_DIR "settings.txt")=="hide 5\nhide :\nstart_cat 1\nucat 8 1 Ports\nucat 9 8 Custom PNG\nucat : 4 Games\nwave stock\norder 4327165089:;\n");
    assert(get(GF_DIR "state.txt")=="1 0\nF 2 8 Mixed\nF 3 1 Videos\nF 4 10 Empty\nA VITAGAME1 2\nA MEDIA0001 3\nA MISSING02 3\n");
    assert(get(GF_BACKUP "0001/categories.txt")==cats); assert(get(GF_BACKUP "0001/settings.txt")==settings); assert(get(GF_BACKUP "0001/state.txt")==state);
    assert(get(GF_DIR "names.txt")==get(GF_BACKUP "0001/names.txt")); assert(get(GF_DIR "order.txt")==get(GF_BACKUP "0001/order.txt")); assert(get(GF_DIR "played.txt")==get(GF_BACKUP "0001/played.txt"));
    assert(gf_choose(1)); assert(!fs::exists(path(GF_BACKUP "0002"))); put(GF_PENDING,get(GF_BACKUP "0001/migration.txt")); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")!=cats); assert(gf_stat(GF_PENDING)==0); puts("PASS migration, folders, hidden apps, custom slots, backups, idempotence");
    original(); assert(gf_choose(0)); assert(get(GF_DIR "categories.txt")==cats&&get(GF_DIR "settings.txt")==settings&&get(GF_DIR "state.txt")==state); assert(get(GF_BACKUP "0001/state.txt")==state); puts("PASS keep settings with backup");
    original(); put(APPS_CACHE,"AXP4"); put(GF_DIR "apps.txt","PSPEMU001 PSP       u Game\n"); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")==cats); assert(!fs::exists(path(GF_BACKUP))); puts("PASS recognized prior Refined without rewriting");
    original(); put(APPS_CACHE,"AXP4"); assert(gf_detect()==2); fs::remove(path(APPS_CACHE)); assert(gf_detect()==2); puts("PASS conflicting or missing cache asks origin");
    original(); put(APPS_CACHE,"AXP3"); put(GF_DIR "apps.txt","VITAGAME1 Game      u Game\n"); assert(gf_detect()==1); puts("PASS upstream v0.4.1 (AXP3) prompts migration");
    original(); put(APPS_CACHE,"AXP3"); put(GF_DIR "apps.txt","PSPEMU001 PSP       u Game\n"); assert(gf_detect()==2); assert(gf_marked()==0); assert(get(GF_DIR "categories.txt")==cats); puts("PASS original cache with local listing asks origin");
    original(); fs::remove(path(GF_DIR "apps.txt")); assert(gf_detect()==2); assert(gf_marked()==0); puts("PASS missing listing asks origin");
    original(); put(APPS_CACHE,"AXP5"); put(GF_DIR "apps.txt","PSPEMU001 PSP       u Game\n"); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")==cats); puts("PASS existing GF (AXP5) config recognized, no re-prompt");
    original(); put(APPS_CACHE,"AXP6"); put(GF_DIR "apps.txt","PSPEMU001 PSP       u Game\n"); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")==cats); puts("PASS new GF (AXP6) cache recognized as already GF");
    original(); fail_path=GF_BACKUP "0001/settings.txt"; assert(!gf_choose(1)); assert(get(GF_DIR "categories.txt")==cats); assert(!gf_marked()); fail_path.clear(); assert(gf_choose(0)); assert(fs::exists(path(GF_BACKUP "0002/settings.txt"))); puts("PASS failed backup blocks changes, retry preserves old backup");
    original(); fail_path=GF_DIR "settings.txt"; assert(!gf_choose(1)); assert(gf_stat(GF_PENDING)==1); assert(get(GF_DIR "categories.txt")!=cats); fail_path.clear(); assert(gf_detect()==1); assert(get(GF_DIR "categories.txt")==cats&&get(GF_DIR "settings.txt")==settings&&get(GF_DIR "state.txt")==state); assert(gf_stat(GF_PENDING)==0); assert(gf_choose(1)); puts("PASS interrupted write restores originals before retry");
    original(); fail_path=GF_MARK ".tmp"; assert(!gf_choose(1)); assert(gf_stat(GF_PENDING)==1); fail_path.clear(); assert(gf_detect()==1); assert(get(GF_DIR "categories.txt")==cats); puts("PASS failure before commit marker restores originals");
    original(); put(GF_DIR "state.txt","broken\n"); assert(!gf_choose(1)); assert(get(GF_DIR "categories.txt")==cats); assert(gf_stat(GF_PENDING)==0); puts("PASS malformed state rejected before writes");
    char out[256]; assert(gf_settings("start_cat :\r\nucat ; 8 Name\r\n",out,sizeof out)>0); assert(strstr(out,"start_cat :\r\n")); assert(gf_settings("hide 3\n",out,4)<0); assert(gf_state("4 0\nF 1 02 Invalid\n",out,sizeof out,gf_platform,nullptr)<0); puts("PASS CRLF, extended slots, bounds and malformed numeric fields");
    if(argc>1) { reset(); for(auto &f:fs::directory_iterator(argv[1])) if(f.is_regular_file()) fs::copy_file(f.path(),root/"data/psp2xmb"/f.path().filename()); auto before=get(GF_DIR "categories.txt"); auto before2=get(GF_DIR "settings.txt"); auto before3=get(GF_DIR "state.txt"); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")==before&&get(GF_DIR "settings.txt")==before2&&get(GF_DIR "state.txt")==before3); puts("PASS supplied real Refined configuration unchanged"); }
    original(); assert(gf_choose(0)); put(APPS_CACHE,"AXP5"); assert(gf_detect()==0); put(APPS_CACHE,"AXP3"); assert(gf_detect()==0); fs::remove(path(APPS_CACHE)); assert(gf_detect()==0); assert(get(GF_DIR "categories.txt")==cats); puts("PASS committed marker wins over old or missing cache");
    /* 48-folder support: real memberships in high slots; remove only newly emptied folders. */
    original(); put(APPS_CACHE,"AXP3");
    const char *large_state="4 8\nF 30 4 Vita Folder\nF 46 8 Empty\nF 47 8 PSP\nF 48 7 Emu Folder\nA PSPEMU001 47\nA PSPEMU002 30\nA VITAGAME1 30\nA ROMGAME01 48\n";
    put(GF_DIR "state.txt",large_state);
    assert(gf_detect()==1); assert(gf_choose(1));
    assert(get(GF_DIR "state.txt")=="4 0\nF 30 4 Vita Folder\nF 46 8 Empty\nF 48 7 Emu Folder\nA VITAGAME1 30\nA ROMGAME01 48\n");
    assert(get(GF_BACKUP "0001/state.txt")==large_state);
    std::string full="4 0\n";
    for(int i=1;i<=GF_MAX_FOLDERS;i++) full+="F "+std::to_string(i)+" 4 Folder\n";
    char full_out[2048]; GfBubbles none={nullptr,0};
    assert(gf_state(full.c_str(),full_out,sizeof full_out,gf_platform,&none)==(int)full.size()); assert(full==full_out);
    assert(gf_state("4 0\nF 49 4 Invalid\n",full_out,sizeof full_out,gf_platform,&none)<0);
    puts("PASS 48-folder migration, full capacity, memberships and bounds");
    original(); put(APPS_CACHE,"AXP3");
    fs::create_directories(path("ur0:app/URBUBBLE1/sce_sys")); put("ur0:app/URBUBBLE1/sce_sys/param.sfo","fixture");
    fs::create_directories(path("ur0:app/PSPEMU001/sce_sys")); put("ur0:app/PSPEMU001/sce_sys/param.sfo","fixture");
    fs::create_directories(path("gro0:app/PSPEMU002/sce_sys")); put("gro0:app/PSPEMU002/sce_sys/param.sfo","fixture");
    put(GF_DIR "categories.txt","PSPEMU001 8\nPSPEMU002 4\nURBUBBLE1 9\n");
    put(GF_DIR "state.txt","4 0\nF 48 9 Extra\nA URBUBBLE1 48\n");
    assert(gf_detect()==1); assert(gf_choose(1));
    assert(get(GF_DIR "categories.txt")=="PSPEMU001 3\nPSPEMU002 2\nURBUBBLE1 3\n");
    assert(get(GF_DIR "state.txt")=="4 0\n");
    puts("PASS migration across app devices, duplicate precedence");
    fs::remove_all(root);
}
