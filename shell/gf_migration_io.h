#pragma once
/* Included in main.cpp after the existing file and bubble helpers are declared.
 * Only runs before the normal scan/settings writes. No permanent heap use. */
#define GF_DIR "ux0:data/psp2xmb/"
#define GF_MARK GF_DIR "game-focused.version"
#define GF_PENDING GF_DIR "game-focused.pending"
#define GF_BACKUP GF_DIR "backup/"
static const char *const gf_files[] = {"categories.txt", "settings.txt", "state.txt", "names.txt", "order.txt", "played.txt", "la_gate.off", "la_gate.pending", "pool.txt"};
static const int gf_file_count = sizeof gf_files / sizeof gf_files[0];
static const int gf_limit = 16384; // the upstream readers' configuration limit
static int gf_stat(const char *path) {
    SceIoStat st;
    int r = sceIoGetstat(path, &st);
    return r >= 0 ? 1 : (unsigned)r == 0x80010002u ? 0 : -1;
}
static void gf_path(char *p, int n, int slot, const char *name) {
    if (slot) sceClibSnprintf(p,n,GF_BACKUP "%04d/%s",slot,name);
    else sceClibSnprintf(p,n,GF_DIR "%s",name);
}
/* Exact, bounded read; missing is distinct from I/O error and empty. */
static int gf_read(const char *p, Scratch &s) {
    int exists=gf_stat(p);
    if (exists<=0) return exists==0 ? -2 : -1;
    if (!s.p) return -1;
    SceUID fd=sceIoOpen(p,SCE_O_RDONLY,0);
    if(fd<0) return -1;
    int64_t len=sceIoLseek(fd,0,SCE_SEEK_END);
    int ok=len>=0 && len<s.n && sceIoLseek(fd,0,SCE_SEEK_SET)==0;
    if(ok && len) ok=sceIoRead(fd,s.p,(int)len)==len;
    if(sceIoClose(fd)<0) ok=0;
    if(!ok) return -1;
    s.p[len]=0;
    return (int)len;
}
static int gf_write(const char *path,const char *data,int n) {
    SceUID fd=sceIoOpen(path,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);
    if(fd<0) return 0;
    int ok=!n || sceIoWrite(fd,data,n)==n;
    if(sceIoClose(fd)<0) ok=0;
    if(!ok) return 0;
    fd=sceIoOpen(path,SCE_O_RDONLY,0);
    if(fd<0) return 0;
    char check[512]; int off=0;
    while(off<n && ok) {
        int k=n-off>512?512:n-off;
        ok=sceIoRead(fd,check,k)==k && !sceClibMemcmp(data+off,check,k);
        off+=k;
    }
    if(ok) ok=sceIoRead(fd,check,1)==0;
    if(sceIoClose(fd)<0) ok=0;
    return ok;
}
static int gf_remove(const char *path) {
    int e=gf_stat(path);
    return e==0 || (e==1 && sceIoRemove(path)>=0);
}
/* A marker is published by renaming a verified temporary file to a new name. */
static int gf_publish(const char *path,const char *data,int n) {
    char tmp[96]; sceClibSnprintf(tmp,sizeof tmp,"%s.tmp",path);
    return gf_stat(path)==0 && gf_write(tmp,data,n) && sceIoSync("ux0:",0)>=0 && sceIoRename(tmp,path)>=0 && sceIoSync("ux0:",0)>=0;
}
static int gf_marked(void) {
    Scratch s(16); int n=gf_read(GF_MARK,s);
    return n==-2 ? 0 : n==2 && !sceClibMemcmp(s.p,"1\n",2) ? 1 : -1;
}
static int gf_mark(void) { return gf_publish(GF_MARK,"1\n",2); }
static int gf_backup(int &slot,int &mask) {
    sceIoMkdir(GF_DIR,0777); sceIoMkdir(GF_BACKUP,0777);
    char p[96], q[96]; slot=0; mask=0;
    for(int i=1;i<=9999;i++) {
        sceClibSnprintf(p,sizeof p,GF_BACKUP "%04d",i);
        int e=gf_stat(p); if(e<0) return 0;
        if(!e) { if(sceIoMkdir(p,0777)<0) return 0; slot=i; break; }
    }
    if(!slot) return 0;
    // Config files only; never copy artwork or generated cache.
    Scratch s(32769);
    if(!s.p) return 0;
    for(int i=0;i<gf_file_count;i++) {
        gf_path(p,sizeof p,0,gf_files[i]); gf_path(q,sizeof q,slot,gf_files[i]);
        int n=gf_read(p,s); if(n==-2) continue;
        if(n<0 || !gf_write(q,s.p,n)) return 0;
        mask|=1<<i;
    }
    return sceIoSync("ux0:",0)>=0;
}
static int gf_restore(int slot,int mask) {
    Scratch s(gf_limit); if(!s.p) return 0;
    char p[96],q[96];
    // Only the three files migration can write.
    for(int i=0;i<3;i++) {
        gf_path(p,sizeof p,0,gf_files[i]); gf_path(q,sizeof q,slot,gf_files[i]);
        if(mask&(1<<i)) { int n=gf_read(q,s); if(n<0||!gf_write(p,s.p,n)) return 0; }
        else if(!gf_remove(p)) return 0;
    }
    return sceIoSync("ux0:",0)>=0;
}
static int gf_recover(void) {
    Scratch s(32); int n=gf_read(GF_PENDING,s);
    if(n==-2) return 1;
    if(n<=0) return 0;
    const char *p=s.p; int slot=0,mask=0;
    for(;*p>='0'&&*p<='9';++p) { if(slot>999) return 0; slot=slot*10+*p-'0'; }
    if(*p!=' ') return 0;
    ++p;
    for(;*p>='0'&&*p<='9';++p) { if(mask>51) return 0; mask=mask*10+*p-'0'; }
    if(*p!='\n'||p[1]||slot<1||slot>9999||mask>511) return 0;
    int marked=gf_marked();
    if(marked<0) return 0;
    if(!marked) {
        char path[96]; gf_path(path,sizeof path,slot,"migration.txt");
        Scratch manifest(32);
        if(gf_read(path,manifest)!=n||sceClibMemcmp(s.p,manifest.p,n)||!gf_restore(slot,mask)) return 0;
    }
    return gf_remove(GF_PENDING);
}
// Read-only bubble classification using the same metadata as normal app scanning.
struct GfBubble { char id[10]; char cat; };
struct GfBubbles { GfBubble *items; int count; };
static int gf_platform(const char *id,void *ctx) {
    GfBubbles *b=(GfBubbles *)ctx;
    for(int i=0;i<b->count;i++) if(!sceClibMemcmp(id,b->items[i].id,9)) return b->items[i].cat;
    return 0;
}
/* Match the ordinary scan's device order. Optional devices may be absent. */
static int gf_scan_bubbles(GfBubbles &b) {
    Scratch sfo(8192);
    if(!sfo.p) return 0;
    for(int dev=0;dev<3;dev++) {
        SceUID d=sceIoDopen(k_app_dirs[dev]);
        if(d<0) { if(!dev) return 0; continue; }
        SceIoDirent e; int r;
        while(1) {
            sce_paf_memset(&e,0,sizeof e); r=sceIoDread(d,&e); if(r<=0) break;
            if(!SCE_S_ISDIR(e.d_stat.st_mode)||sceClibStrnlen(e.d_name,256)!=9) continue;
            if(!sceClibStrncmp(e.d_name,"PSPEMUCFW",9)||!sceClibStrncmp(e.d_name,"RETROVITA",9)||!sceClibStrncmp(e.d_name,"RETROLNCR",9)||!bubble_id(e.d_name,dev)) continue;
            // Like scan_dir, require a title on additional devices and prefer earlier copies.
            if(dev) {
                char path[64]; wchar_t title[64];
                sceClibSnprintf(path,sizeof path,"%s/%.9s/sce_sys/param.sfo",k_app_dirs[dev],e.d_name);
                if(!sfo_title(path,title,64,NULL,sfo)) continue;
                int duplicate=0;
                for(int prior=0;prior<dev&&!duplicate;prior++) {
                    SceIoStat st;
                    sceClibSnprintf(path,sizeof path,"%s/%.9s",k_app_dirs[prior],e.d_name);
                    if(sceIoGetstat(path,&st)<0||!SCE_S_ISDIR(st.st_mode)) continue;
                    if(!prior) duplicate=1;
                    else {
                        sceClibSnprintf(path,sizeof path,"%s/%.9s/sce_sys/param.sfo",k_app_dirs[prior],e.d_name);
                        duplicate=sfo_title(path,title,64,NULL,sfo);
                    }
                }
                if(duplicate) continue;
            }
            int cat=bubble_platform_id(e.d_name,dev);
            if(cat!=2&&cat!=3) continue;
            if(b.count>=MAX_APPS) { r=-1; break; }
            sceClibMemcpy(b.items[b.count].id,e.d_name,9); b.items[b.count].id[9]=0;
            b.items[b.count++].cat=(char)cat;
        }
        sceIoDclose(d); if(r<0) return 0;
    }
    return 1;
}
static int gf_migrate(int slot,int mask) {
    Scratch table(sizeof(GfBubble)*MAX_APPS), in(gf_limit), out(gf_limit);
    if(!table.p||!in.p||!out.p) return 0;
    GfBubbles b={(GfBubble *)table.p,0};
    if(!gf_scan_bubbles(b)) return 0;
    char p[96],q[96];
    // Validate and stage every output before touching the originals.
    for(int i=0;i<3;i++) {
        gf_path(p,sizeof p,slot,gf_files[i]);
        int n=mask&(1<<i)?gf_read(p,in):0;
        if(n<0) return 0;
        if(!n) in.p[0]=0;
        if((int)sceClibStrnlen(in.p,in.n)!=n) return 0;
        int len=i==0?gf_categories(in.p,out.p,out.n,gf_platform,&b):i==1?gf_settings(in.p,out.p,out.n):gf_state(in.p,out.p,out.n,gf_platform,&b);
        if(len<0) return 0;
        sceClibSnprintf(q,sizeof q,GF_BACKUP "%04d/%s.new",slot,gf_files[i]);
        if(!gf_write(q,out.p,len)) return 0;
    }
    char journal[32]; int n=sceClibSnprintf(journal,sizeof journal,"%d %d\n",slot,mask);
    gf_path(q,sizeof q,slot,"migration.txt");
    if(!gf_write(q,journal,n)||!gf_publish(GF_PENDING,journal,n)) return 0;
    for(int i=0;i<3;i++) {
        sceClibSnprintf(q,sizeof q,GF_BACKUP "%04d/%s.new",slot,gf_files[i]);
        gf_path(p,sizeof p,0,gf_files[i]);
        int len=gf_read(q,out);
        if(len<0||!gf_write(p,out.p,len)) return 0; // pending journal restores on retry/boot
    }
    if(sceIoSync("ux0:",0)<0||!gf_mark()) return 0;
    gf_remove(GF_PENDING); // committed marker takes precedence during recovery
    for(int i=0;i<3;i++) {
        sceClibSnprintf(q,sizeof q,GF_BACKUP "%04d/%s.new",slot,gf_files[i]);
        gf_remove(q);
    }
    xs_log("boot: Game Focused migrated %d recognized bubbles; backup %04d",b.count,slot);
    return 1;
}
/* 0 = ready, 1 = migration choice, 2 = ambiguous origin, 3 = error. */
static int gf_detect(void) {
    if(!gf_recover()) return 3;
    int marked=gf_marked(); if(marked) return marked==1?0:3;
    int existing=0; char p[96];
    for(int i=0;i<gf_file_count;i++) { gf_path(p,sizeof p,0,gf_files[i]); int e=gf_stat(p); if(e<0) return 3; existing|=e; }
    if(!existing) { sceIoMkdir(GF_DIR,0777); return gf_mark()?0:3; }
    char magic[4]; SceUID fd=sceIoOpen(APPS_CACHE,SCE_O_RDONLY,0);
    int n=fd>=0?sceIoRead(fd,magic,4):0; if(fd>=0) sceIoClose(fd);
    int original=n==4&&(!sceClibMemcmp(magic,"AXP2",4)||!sceClibMemcmp(magic,"AXP3",4));
    int refined=n==4&&(!sceClibMemcmp(magic,"AXP4",4)||!sceClibMemcmp(magic,"AXP5",4)||!sceClibMemcmp(magic,"AXP6",4));
    if(original||refined) {
        // Corroborate using the generated listing. Contradictory/missing evidence asks once.
        Scratch a(32769); int len=gf_read(GF_DIR "apps.txt",a);
        int old=0,local=0;
        if(len>0) for(const char *l=a.p;*l;) {
            const char *e=l; while(*e&&*e!='\n') ++e;
            if(e-l>=20 && l[9]==' ' && l[19]==' ') {
                const char *c=l+10;
                old|=!sceClibMemcmp(c,"Game     ",9)||!sceClibMemcmp(c,"Photo    ",9)||!sceClibMemcmp(c,"Music    ",9)||!sceClibMemcmp(c,"Video    ",9);
                local|=!sceClibMemcmp(c,"Vita     ",9)||!sceClibMemcmp(c,"PSP      ",9)||!sceClibMemcmp(c,"PS1      ",9)||!sceClibMemcmp(c,"Media    ",9);
            }
            l=*e?e+1:e;
        }
        if(refined&&local&&!old) return gf_mark()?0:3;
        if(original&&old&&!local) return 1;
    }
    return 2;
}
static int gf_choose(int migrate) {
    if(!gf_recover()) return 0;
    int marked=gf_marked();
    if(marked) return marked==1;
    int slot,mask;
    if(!gf_backup(slot,mask)) return 0;
    return migrate?gf_migrate(slot,mask):gf_mark();
}
