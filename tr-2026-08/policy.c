/* Stateborn TR-2026-08 (Rev 1.0). Independent public circuit. ISO C11. */
enum { WIDTH=32 };
static const unsigned order[WIDTH]={0,16,1,17,2,18,3,19,4,20,5,21,6,22,7,23,8,24,9,25,10,26,11,27,12,28,13,29,14,30,15,31};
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

#include <time.h>

static const unsigned masks[]={0xe8a0,0xe0a0,0xa888,0xe880,0xfee8};
enum { CELLS=51 };
typedef struct { unsigned t; int p[4]; } Gate;
static Gate net[CELLS];
static int count;
static int gate(unsigned t,int a,int b,int c,int d) {
    CHECK(count<CELLS);
    net[count]=(Gate){t,{a,b,c,d}};
    return WIDTH+count++;
}
static int mux(int a,int b,int sel) { return gate(0xcaca,a,b,sel,sel); }
/* A second path decomposes a mask into four two-variable functions.
   A disagreement at any leaf or the root suppresses both output rails. */
static void map_network(unsigned edit,int direct_only) {
    int direct[5],shadow[5],mismatch[5],flags[16];
    count=0;
    for (int i=0;i<16;i++) flags[i]=i;
    for (int i=0;i<5;i++) {
        int *a=i==4 ? direct : flags+4*i;
        int *b=i==4 ? shadow : flags+4*i;
        unsigned t=masks[i]^(i==4?edit:0);
        direct[i]=gate(t,a[0],a[1],a[2],a[3]);
        if (direct_only) t=masks[i];
        int c[4];
        for (int j=0;j<4;j++) {
            unsigned slice=(t>>(4*j))&15u;
            c[j]=gate(slice*0x1111u,b[0],b[1],b[0],b[1]);
        }
        int low=mux(c[0],c[1],b[2]);
        int high=mux(c[2],c[3],b[2]);
        shadow[i]=mux(low,high,b[3]);
        mismatch[i]=gate(0x6666,direct[i],shadow[i],0,0);
    }
    int bad=mismatch[0];
    for (int i=1;i<5;i++) bad=gate(0xeeee,bad,mismatch[i],0,0);
    gate(0x2222,direct[4],bad,0,0);
    gate(0x1111,direct[4],bad,0,0);
    CHECK(count==CELLS);
}
static int build(int require_valid,int base) {
    int w[WIDTH+CELLS];
    for (int i=0;i<16;i++) w[i]=input[base+i];
    for (int i=0;i<CELLS;i++) {
        int p[4];
        for (int j=0;j<4;j++) {
            int v=net[i].p[j];
            CHECK(v>=0 && (v<16 || (v>=WIDTH && v<WIDTH+i)));
            p[j]=w[v];
        }
        w[WIDTH+i]=lut(net[i].t,p,4);
    }
    int yes=w[WIDTH+CELLS-2],no=w[WIDTH+CELLS-1];
    CHECK(!both(yes,no));
    if (require_valid) CHECK(diff(yes,no)==1);
    return require_valid?yes:inv(either(yes,no));
}
static int scalar(unsigned x,unsigned edit) {
    unsigned a=0;
    for (int i=0;i<4;i++) a|=((masks[i]>>((x>>(4*i))&15u))&1u)<<i;
    return ((masks[4]^edit)>>a)&1u;
}
static int cofactor(int u,int rank,int high) {
    if (rank_of(u)>rank) return u;
    Node n=nodes[u];
    if (n.rank==rank) return high?n.hi:n.lo;
    int l=cofactor(n.lo,rank,high),h=cofactor(n.hi,rank,high);
    return mk(n.rank,l,h);
}
static int reachable(int u) {
    static unsigned char seen[CAP];
    if (u<2 || seen[u]) return 0;
    seen[u]=1;
    int l=reachable(nodes[u].lo);
    return 1+l+reachable(nodes[u].hi);
}
static int policy(unsigned edit) {
    int edges=0,anchors=0,failures=0;
    for (int i=0;i<5;i++) {
        unsigned t=masks[i]^(i==4?edit:0);
        anchors+=(!(t&1u))+(int)(t>>15);
        for (unsigned a=0;a<16;a++)
            for (unsigned bit=1;bit<16;bit*=2) if (!(a&bit)) {
                edges++;
                failures+=(int)((t>>a)&1u)>(int)((t>>(a|bit))&1u);
            }
    }
    CHECK(anchors==10 && edges==160);
    return failures;
}
int main(void) {
    struct timespec begin,finish;
    CHECK(timespec_get(&begin,TIME_UTC)==TIME_UTC);
    clock_t start=clock();
    init();
    CHECK(!policy(0));
    map_network(0,0);
    int clean=build(1,0);
    /* The second vector is free in one-vector queries. Use interleaved
       variables to test the implication (x subset y) => f(x) <= f(y). */
    const uint64_t copies=UINT64_C(65536);
    CHECK(reachable(clean)==31 && ways(clean,0)==26090*copies);
    int upper=build(1,16),comparable=1;
    for (int i=0;i<16;i++)
        comparable=both(comparable,either(inv(input[i]),input[i+16]));
    int violation=both(comparable,both(clean,inv(upper)));
    CHECK(violation==0 && ways(comparable,0)==43046721);
    uint64_t pairs=ways(inv(violation),0);
    CHECK(pairs==(UINT64_C(1)<<32));
    for (int i=0;i<16;i++)
        CHECK(!both(cofactor(clean,2*i,0),inv(cofactor(clean,2*i,1))));
    unsigned edit=1u<<7;
    CHECK(policy(edit)>0);
    map_network(edit,0);
    int mutant=build(1,0);
    int bad_pair=both(comparable,both(mutant,inv(build(1,16))));
    CHECK(bad_pair!=0);
    int fall=both(cofactor(mutant,0,0),inv(cofactor(mutant,0,1)));
    uint32_t x=witness(fall);
    printf("SAT 0x%04" PRIX32 " -> 0x%04" PRIX32 "\n",x,x|1u);
    CHECK(x==0x0de4 && scalar(x,edit)==1 && scalar(x|1u,edit)==0);
    CHECK(evaluate(bad_pair,x|((x|1u)<<16)));
    map_network(edit,1);
    int alarm=build(0,0);
    CHECK(alarm==diff(clean,mutant) && ways(alarm,0)>0);
    unsigned edges=0,ones=0,falls=0;
    for (unsigned a=0;a<65536u;a++) {
        int y=scalar(a,0),z=scalar(a,edit);
        CHECK(y==evaluate(clean,a) && z==evaluate(mutant,a));
        ones+=(unsigned)y;
        for (unsigned bit=1;bit<65536u;bit*=2) if (!(a&bit)) {
            CHECK(y<=scalar(a|bit,0));
            falls+=z>scalar(a|bit,edit);
            edges++;
        }
    }
    CHECK(ones==26090 && edges==524288 && falls==9900 && ways(alarm,0)==1650*copies && ways(mutant,0)==24440*copies);
    clock_t stop=clock();
    CHECK(timespec_get(&finish,TIME_UTC)==TIME_UTC);
    CHECK(start!=(clock_t)-1 && stop>=start);
    int64_t ns=((int64_t)finish.tv_sec-(int64_t)begin.tv_sec)*INT64_C(1000000000)
               +finish.tv_nsec-begin.tv_nsec;
    CHECK(ns>=0);
    uint64_t us=(uint64_t)(stop-start)*1000000u/CLOCKS_PER_SEC;
    printf("TR-2026-08 (Rev 1.0) PASS 51/51 LUT4 nodes=31 UNSAT=16/16 "
           "anchors=10/10 local=160/160 states=65536/65536 ones=%u edges=%u/524288 "
           "fault_falls=%u suppressed=%" PRIu64 " pairs=%" PRIu64 "/4294967296 comparable=43046721 cpu_us=%" PRIu64 " elapsed_us=%" PRId64 "\n",
           ones,edges,falls,ways(alarm,0)/copies,pairs,us,ns/1000);
    return 0;
}
