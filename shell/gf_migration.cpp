#include "gf_migration.h"
#include <string.h>

namespace {
struct Line {
    const char *p; int n, raw;
    explicit Line(const char *s): p(s), n(0), raw(0) {
        while (s[raw] && s[raw] != '\n') ++raw;
        n = raw;
        if (n && s[n-1] == '\r') --n;
        if (s[raw]) ++raw;
    }
    bool starts(const char *s) const { int k = (int)strlen(s); return n >= k && !memcmp(p,s,k); }
};
struct Out {
    char *p; int cap, n;
    Out(char *s,int c):p(s),cap(c),n(0) { if(c>0) p[0]=0; }
    bool add(const char *s,int k) { if(k<0 || k>=cap-n) return false; memcpy(p+n,s,k); n+=k; p[n]=0; return true; }
    bool line(const Line &l) { return add(l.p,l.raw); }
    bool ch(char c) { return add(&c,1); }
    bool text(const char *s) { return add(s,(int)strlen(s)); }
    bool mapped(const Line &l,int pos,char c) { return add(l.p,pos) && ch(c) && add(l.p+pos+1,l.raw-pos-1); }
};
int cat(char c) { return c >= '0' && c <= ';' ? c-'0' : -1; }
char media(char c) { return c=='2'||c=='3' ? '1':c; }
int platform_id(const char *p,GfPlatform f,void *ctx) { char id[10]; memcpy(id,p,9); id[9]=0; int c=f(id,ctx); return c==2||c==3?c:0; }
bool id_ok(const char *p) { for(int i=0;i<9;i++) if((unsigned char)p[i]<=32) return false; return true; }
/* Decimal fields in state.txt, unlike the one-character settings/category IDs. */
bool number(const Line &l,int &i,int &v) { v=0; int start=i; while(i<l.n && l.p[i]>='0' && l.p[i]<='9') { if(v>1000000) return false; v=v*10+l.p[i++]-'0'; } return i>start; }
bool space(const Line &l,int &i) { return i<l.n && l.p[i++]==' '; }
bool folder(const Line &l,int &id,int &c,int &pos) { int i=2; if(!number(l,i,id)||!space(l,i)) return false; pos=i; return number(l,i,c)&&i-pos==(c>=10?2:1)&&space(l,i)&&i<l.n&&id>=1&&id<=GF_MAX_FOLDERS&&c>=0&&c<12; }
bool member(const Line &l,int &id) { int i=11; return l.n>=13&&id_ok(l.p+2)&&space(l,i)&&number(l,i,id)&&i==l.n&&id>=1&&id<=GF_MAX_FOLDERS; }
}
int gf_settings(const char *src,char *out,int cap) {
    Out o(out,cap);
    for(const char *p=src;*p;) {
        Line l(p); p+=l.raw;
        if(l.starts("hide ")) { if(l.n!=6||cat(l.p[5])<0) return -1; if(l.p[5]>='1'&&l.p[5]<='4') continue; }
        if(l.starts("order ")) continue; // deliberately use the new default
        if(l.starts("start_cat ")) {
            if(l.n==11&&cat(l.p[10])>=0) { if(!o.mapped(l,10,media(l.p[10]))) return -1; continue; }
            if(l.n!=12||memcmp(l.p+10,"-1",2)) return -1;
        }
        if(l.starts("ucat ")) {
            if(l.n<10||l.p[6]!=' '||l.p[8]!=' '||cat(l.p[5])<8||cat(l.p[7])<0) return -1;
            if(!o.mapped(l,7,media(l.p[7]))) return -1;
            continue;
        }
        if(!o.line(l)) return -1;
    }
    if(o.n&&o.p[o.n-1]!='\n'&&!o.ch('\n')) return -1;
    return o.text("order " GF_DEFAULT_ORDER "\n")?o.n:-1;
}
int gf_categories(const char *src,char *out,int cap,GfPlatform f,void *ctx) {
    Out o(out,cap);
    for(const char *p=src;*p;) {
        Line l(p); p+=l.raw;
        if(!l.n) { if(!o.line(l)) return -1; continue; }
        if(l.n!=11||!id_ok(l.p)||l.p[9]!=' '||(cat(l.p[10])<0&&l.p[10]!='h')) return -1;
        int c=l.p[10]=='h'?0:platform_id(l.p,f,ctx);
        if(!o.mapped(l,10,c?'0'+c:media(l.p[10]))) return -1;
    }
    return o.n;
}
int gf_state(const char *src,char *out,int cap,GfPlatform f,void *ctx) {
    Out o(out,cap);
    if(!*src) return 0;
    Line first(src); int i=0,c,it;
    if(!number(first,i,c)||!space(first,i)||!number(first,i,it)||i!=first.n||c<0||c>=12) return -1;
    // Reset the row: migration changes list contents even when category ID stays the same.
    if(c>=10) { if(!o.ch('1')||!o.ch('0'+c-10)) return -1; }
    else if(!o.ch(media('0'+c))) return -1;
    if(!o.text(" 0\n")) return -1;
    int removed[GF_MAX_FOLDERS+1]={}, kept[GF_MAX_FOLDERS+1]={}; bool defined[GF_MAX_FOLDERS+1]={};
    for(const char *p=src+first.raw;*p;) {
        Line l(p); p+=l.raw; int id,fc,pos;
        if(l.starts("F ")) { if(!folder(l,id,fc,pos)||defined[id]) return -1; defined[id]=true; }
        else if(l.starts("A ")) { if(!member(l,id)) return -1; if(platform_id(l.p+2,f,ctx)) ++removed[id]; else ++kept[id]; }
        else if(l.n) return -1;
    }
    for(const char *p=src+first.raw;*p;) {
        Line l(p); p+=l.raw; int id,fc,pos;
        if(l.starts("F ")) {
            if(!folder(l,id,fc,pos)) return -1;
            if(removed[id]&&!kept[id]) continue;
            if(fc==2||fc==3) { if(!o.mapped(l,pos,'1')) return -1; continue; }
        } else if(l.starts("A ")) {
            if(!member(l,id)) return -1;
            if(platform_id(l.p+2,f,ctx)) continue;
        }
        if(!o.line(l)) return -1;
    }
    return o.n;
}
