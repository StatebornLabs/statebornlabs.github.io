/* Stateborn TR-2026-07 (Rev 1.0). Independent public collar. ISO C11. */
enum { WIDTH=32 };
static const unsigned order[WIDTH]={
    0,8,1,9,2,10,3,11,4,12,5,13,6,14,7,15,24,25,26,
    16,17,18,19,20,21,22,23,27,28,29,30,31
};
/* Bounded reduced ordered BDD arena. Edges go to increasing ranks.
   Terminals 0 and 1 represent false and true. All arithmetic is integral. */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(p) do { if (!(p)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#p); exit(1); } } while (0)
enum { CAP=65536, SIZE=131072, AND=1, XOR=2 };
typedef struct { int rank,lo,hi; } Node;
typedef struct { int op,a,b,result; } Memo;
static Node nodes[CAP];
static Memo cache[SIZE];
static int used=2, slots[SIZE], input[32];
static unsigned hash3(int a,int b,int c) {
    uint32_t h=(uint32_t)a*0x9e3779b1u ^ (uint32_t)b*0x85ebca77u ^ (uint32_t)c*0xc2b2ae3du;
    return (h^(h>>16)) & (SIZE-1);
}
static int rank_of(int u) { return u<2 ? WIDTH : nodes[u].rank; }
static int mk(int v,int l,int h) {
    if (l==h) return l;
    CHECK(v>=0 && v<rank_of(l) && v<rank_of(h));
    unsigned i=hash3(v,l,h);
    while (slots[i]) {
        Node n=nodes[slots[i]];
        if (n.rank==v && n.lo==l && n.hi==h) return slots[i];
        i=(i+1u)&(SIZE-1);
    }
    CHECK(used<CAP);
    nodes[used]=(Node){v,l,h};
    slots[i]=used;
    return used++;
}
static void init(void) {
    for (int i=0;i<WIDTH;i++) {
        CHECK(order[i]<WIDTH && !input[order[i]]);
        input[order[i]]=mk(i,0,1);
    }
}
static int apply(int op,int a,int b) {
    if (a>b) { int t=a; a=b; b=t; }
    if (op==AND) {
        if (!a) return 0;
        if (a==1 || a==b) return b;
    } else {
        if (!a) return b;
        if (a==b) return 0;
    }
    Memo *m=&cache[hash3(op,a,b)];
    if (m->op==op && m->a==a && m->b==b) return m->result;
    int x=rank_of(a),y=rank_of(b),r=x<y?x:y;
    int l=apply(op,x==r?nodes[a].lo:a,y==r?nodes[b].lo:b);
    int h=apply(op,x==r?nodes[a].hi:a,y==r?nodes[b].hi:b);
    int out=mk(r,l,h);
    *m=(Memo){op,a,b,out};
    return out;
}
static int both(int a,int b) { return apply(AND,a,b); }
static int diff(int a,int b) { return apply(XOR,a,b); }
static int inv(int a) { return diff(a,1); }
static int either(int a,int b) { return inv(both(inv(a),inv(b))); }
/* Shannon expansion. Pin 0 is the least significant address bit. */
static int lut(unsigned mask,const int *p,int k) {
    if (!k) return mask&1u;
    unsigned mid=1u<<(k-1);
    int l=lut(mask,p,k-1), h=lut(mask>>mid,p,k-1);
    return diff(l,both(p[k-1],diff(l,h)));
}
static uint32_t witness(int u) {
    uint32_t x=0;
    CHECK(u!=0);
    while (u>1) {
        Node n=nodes[u];
        if (!n.lo) { x|=UINT32_C(1)<<order[n.rank]; u=n.hi; }
        else u=n.lo;
    }
    CHECK(u==1);
    return x;
}
static int evaluate(int u,uint32_t x) {
    while (u>1) {
        Node n=nodes[u];
        u=(x>>order[n.rank])&1u ? n.hi : n.lo;
    }
    return u;
}
/* Count the skipped variables on each edge, including the root edge. */
static uint64_t ways(int u,int start) {
    static uint64_t counts[CAP];
    if (u<2) return (uint64_t)u<<(WIDTH-start);
    Node n=nodes[u];
    if (!counts[u]) counts[u]=ways(n.lo,n.rank+1)+ways(n.hi,n.rank+1);
    return counts[u]<<(n.rank-start);
}


typedef struct { unsigned mask,p[4]; } Gate;
/* Public mapping, wires 32..48. Repeated pins on unused axes.
   Select one of eight permission bits, then apply deny priority. */
static const Gate net[]={
    {0x00ca,{16,17,24,25}}, {0xca00,{18,19,24,25}},
    {0x00ca,{20,21,24,25}}, {0xca00,{22,23,24,25}},
    {0xcaca,{32,34,26,26}}, {0xffca,{33,35,26,36}},
    {0xfffe,{0,1,2,3}},     {0xfffe,{4,5,6,7}},
    {0xff1f,{38,39,37,31}}, /* 40 hard deny */
    {0x8421,{0,1,8,9}},     {0x8421,{2,3,10,11}},
    {0x8421,{4,5,12,13}},   {0x8421,{6,7,14,15}},
    {0x8000,{41,42,43,44}}, {0x8080,{28,29,30,30}},
    {0x4040,{40,45,46,46}}, /* 47 allow */
    {0x1111,{40,47,47,47}}  /* 48 fallback */
};
enum { CELLS=sizeof net/sizeof net[0] };
_Static_assert(CELLS==17,"gate count");
static const unsigned ports[3]={47,48,40};
typedef struct { int gate; unsigned bit; } Fault;
static const Fault faults[]={{0,1},{5,8},{6,0},{8,7},{9,0},{14,15},{15,14},{16,0}};

/* Synthesize the truth table at each cut from its Boolean equation.
   Compare all 272 configuration bits, including unreachable addresses. */
static void synthesize(void) {
    unsigned mask[CELLS]={0};
    for (unsigned addr=0;addr<16;addr++) {
        unsigned a=addr&1u,b=(addr>>1)&1u,c=(addr>>2)&1u,d=addr>>3;
        unsigned mux=c?b:a, any=a||b||c||d, eq=(a==c && b==d);
        const unsigned out[CELLS]={
            !d && mux, d && mux, !d && mux, d && mux, mux, d || mux,
            any, any, d || !c || !(a||b), eq, eq, eq, eq,
            a&&b&&c&&d, a&&b&&c, !a&&b&&c, !a&&!b
        };
        for (int i=0;i<CELLS;i++) mask[i]|=out[i]<<addr;
    }
    for (int i=0;i<CELLS;i++) CHECK(mask[i]==net[i].mask);
}

/* Compile to BDDs or execute a scalar vector through the same physical pins. */
static void run(int symbolic,uint32_t x,int fault,int out[3]) {
    int w[WIDTH+CELLS];
    for (int i=0;i<WIDTH;i++) w[i]=symbolic?input[i]:(int)((x>>i)&1u);
    for (int i=0;i<CELLS;i++) {
        unsigned a=0,m=net[i].mask;
        if (fault>=0 && faults[fault].gate==i) m^=1u<<faults[fault].bit;
        int p[4];
        for (int j=0;j<4;j++) {
            unsigned idx=net[i].p[j];
            CHECK(idx<(unsigned)(WIDTH+i));
            p[j]=w[idx];
            if (!symbolic) a|=(unsigned)p[j]<<j;
        }
        w[WIDTH+i]=symbolic?lut(m,p,4):(int)((m>>a)&1u);
    }
    for (int i=0;i<3;i++) out[i]=w[ports[i]];
}
static unsigned oracle(uint32_t x) {
    unsigned active=x&255u,stored=(x>>8)&255u,id=(x>>24)&7u;
    if ((x>>31) || !active || !((x>>(16+id))&1u)) return 4;
    if (active!=stored || ((x>>27)&3u)<2 || ((x>>29)&3u)!=3) return 2;
    return 1;
}
static unsigned packed(int out[3]) {
    return (unsigned)(out[0]+2*out[1]+4*out[2]);
}
static void specification(int ref[3]) {
    int live=0,match=1,permitted=0;
    for (int i=0;i<8;i++) {
        live=either(live,input[i]);
        match=both(match,inv(diff(input[i],input[i+8])));
        int term=input[16+i];
        for (int j=0;j<3;j++)
            term=both(term,(i>>j)&1?input[24+j]:inv(input[24+j]));
        permitted=either(permitted,term);
    }
    int authorized=both(both(live,permitted),inv(input[31]));
    int ready=both(both(match,input[28]),both(input[29],input[30]));
    ref[0]=both(authorized,ready);
    ref[1]=both(authorized,inv(ready));
    ref[2]=inv(authorized);
}
static int miter(int a[3],int b[3]) {
    int bad=0;
    for (int i=0;i<3;i++) bad=either(bad,diff(a[i],b[i]));
    return bad;
}
int main(void) {
    static const uint32_t vector[]={0x79ff0707u,0x79fd0707u,0x79ff0708u,
                                    0x79fd0708u,0xf9ff0707u,0x79ff0000u};
    static const unsigned expected[]={1,4,2,4,4,4};
    static const uint64_t partition[]={522240,1069025280,UINT64_C(3225419776)};
    int spec[3],clean[3],out[3],scalar[3];
    init();
    synthesize();
    specification(spec);
    run(1,0,-1,clean);
    CHECK(!miter(clean,spec));
    int covered=0;
    uint64_t total=0;
    for (int i=0;i<3;i++) {
        CHECK(!both(covered,clean[i]));
        covered=either(covered,clean[i]);
        uint64_t n=ways(clean[i],0);
        CHECK(n==partition[i]);
        total+=n;
    }
    CHECK(covered==1 && total==(UINT64_C(1)<<WIDTH));
    for (unsigned i=0;i<6;i++) {
        run(0,vector[i],-1,scalar);
        CHECK(packed(scalar)==expected[i] && oracle(vector[i])==expected[i]);
        for (int j=0;j<3;j++) CHECK(evaluate(clean[j],vector[i])==scalar[j]);
        printf("W%u 0x%08" PRIX32 " %u\n",i+1,vector[i],packed(scalar));
    }
    for (int f=0;f<8;f++) {
        run(1,0,f,out);
        int problem=miter(out,spec);
        uint32_t x=witness(problem);
        run(0,x,f,scalar);
        CHECK(evaluate(problem,x) && packed(scalar)!=oracle(x));
        for (int j=0;j<3;j++) CHECK(evaluate(out[j],x)==scalar[j]);
        printf("SAT gate=%d bit=%u x=0x%08" PRIX32 " got=%u expected=%u\n",
               faults[f].gate,faults[f].bit,x,packed(scalar),oracle(x));
    }
    printf("TR-2026-07 (Rev 1.0) PASS 17/17 LUT4 miter UNSAT %" PRIu64
           "/4294967296 allow=522240 fallback=1069025280 deny=3225419776 SAT=8/8 witnesses=6/6\n",total);
    return 0;
}
