/* Original Olden quadtree and neighbour algorithm, checked by raster edges. */
#include "objid.h"
#include "../perimeter/src/perimeter.h"
#ifndef LEVELS
#define LEVELS 5
#endif
#ifndef REPEATS
#define REPEATS 4
#endif
#if LEVELS < 3 || LEVELS > 7
#error "perimeter supports LEVELS=3..7"
#endif
#define SIDE (1 << LEVELS)
static unsigned char pixels[SIDE][SIDE];
int NumNodes = 1;
int CountTree(QuadTree);
int perimeter(QuadTree, int);
/* Rasterisation does not use any of Olden's neighbour/reflect helpers. */
static unsigned raster(QuadTree t, QuadTree parent, ChildType ct,
                       int x, int y, int width) {
    if (!t || t->parent != parent || t->childtype != ct) fail(30);
    if (t->color == grey) {
        int half = width / 2;
        if (!half) fail(31);
        return raster(t->nw,t,northwest,x,y+half,half)
             + raster(t->ne,t,northeast,x+half,y+half,half)
             + raster(t->sw,t,southwest,x,y,half)
             + raster(t->se,t,southeast,x+half,y,half);
    }
    if (t->nw || t->ne || t->sw || t->se ||
        (t->color != black && t->color != white)) fail(32);
    for (int j=y;j<y+width;++j)
        for (int i=x;i<x+width;++i) pixels[j][i] = t->color == black;
    return 1;
}
static unsigned exposed_edges(void) {
    unsigned edges=0;
    for (int y=0;y<SIDE;++y) for (int x=0;x<SIDE;++x) {
        if (!pixels[y][x]) continue;
        edges += x == 0 || !pixels[y][x-1];
        edges += y == 0 || !pixels[y-1][x];
        edges += x == SIDE-1 || !pixels[y][x+1];
        edges += y == SIDE-1 || !pixels[y+1][x];
    }
    return edges * (4096 / SIDE);
}
int main(void) {
    unsigned long start=cycle();
    /* Original 4096-wide domain, avoiding the Toronto driver's x*x overflow. */
    QuadTree root=MakeTree(2048,0,0,0,0,0,southeast,LEVELS);
    unsigned leaves=raster(root,0,southeast,0,0,SIDE);
    unsigned expected=exposed_edges();
    if (!expected || CountTree(root) != leaves) fail(33);
    unsigned long built=cycle();
    for (int i=0;i<REPEATS;++i)
        if (perimeter(root,4096) != expected) fail(34);
#ifdef ALGORITHM_ONLY
    return cycle()-built;
#else
    return cycle()-start;
#endif
}
