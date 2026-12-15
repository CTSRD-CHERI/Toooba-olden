/* Original Olden TSP heuristic on a deterministic balanced point tree. */
#include "objid.h"
#include <stdlib.h>
#include "../tsp/src/tsp.h"
#ifndef LEVELS
#define LEVELS 7
#endif
#ifndef REPEATS
#define REPEATS 4
#endif
#if LEVELS < 3 || LEVELS > 9
#error "tsp supports LEVELS=3..9"
#endif
#define NODES ((1 << LEVELS) - 1)
static Tree nodes[NODES];
static unsigned char seen[NODES];
#ifdef __CHERI_PURE_CAPABILITY__
/* RISC-V D extension implements the only libm operation used by tsp.c. */
double sqrt(double x) {
    double result;
    __asm__("fsqrt.d %0, %1" : "=f"(result) : "f"(x));
    return result;
}
#endif
static Tree points(int lo, int count) {
    if (!count) return 0;
    int half=count/2, id=lo+half;
    Tree t=malloc(sizeof(*t));
    if (!t) fail(40);
    nodes[id]=t;
    t->sz=count;
    t->x=id;
    t->y=(id*id+17*id+23)%97;
    t->left=points(lo,half);
    t->right=points(id+1,half);
    t->next=t->prev=0;
    return t;
}
/* Check an exact permutation and both links; no TSP helper is used here. */
static void inspect(Tree tour) {
    for (int i=0;i<NODES;++i) seen[i]=0;
    Tree p=tour;
    for (int i=0;i<NODES;++i) {
        if (!p || p->x < 0 || p->x >= NODES) fail(41);
        int id=(int)p->x;
        if (p->x != id || nodes[id] != p || seen[id] ||
            p->y != (id*id+17*id+23)%97) fail(42);
        seen[id]=1;
        if (!p->next || !p->prev || p->next->prev != p || p->prev->next != p)
            fail(43);
        p=p->next;
    }
    if (p != tour) fail(44);
}
int main(void) {
    unsigned long start=cycle();
    Tree root=points(0,NODES);
    unsigned long built=cycle();
    for (int i=0;i<REPEATS;++i) {
        /* 16 forces recursive merge as well as the conquer path. */
        Tree tour=tsp(root,16,1);
        inspect(tour);
    }
#ifdef ALGORITHM_ONLY
    return cycle()-built;
#else
    return cycle()-start;
#endif
}
