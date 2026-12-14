// graph.h
#ifndef GRAPH_H
#define GRAPH_H

#include <climits>
#include "structures.h"

// Splay-tree Link-Cut Tree specialized for ONLINE minimum spanning forest
// maintenance. Every vertex AND every edge kept in the forest is a Node.
class LinkCutTree {
public:
    struct Node {
        Node* child[2]; Node* parent; bool reversed;
        long long weight; Node* maxInSubtree;
        Node* endpointA; Node* endpointB;      // only meaningful for edge nodes
        Node* liveEdgePrev; Node* liveEdgeNext; // bookkeeping for Graph's cleanup only
        explicit Node(long long w) : parent(nullptr), reversed(false), weight(w),
            endpointA(nullptr), endpointB(nullptr), liveEdgePrev(nullptr), liveEdgeNext(nullptr) {
            child[0] = child[1] = nullptr; maxInSubtree = this;
        }
    };
private:
    static bool isSplayRoot(Node* x) { 
        return !x->parent || (x->parent->child[0] != x && x->parent->child[1] != x); 
    }
    static void pushUp(Node* x) {
        x->maxInSubtree = x;
        if (x->child[0] && x->child[0]->maxInSubtree->weight > x->maxInSubtree->weight) 
            x->maxInSubtree = x->child[0]->maxInSubtree;
        if (x->child[1] && x->child[1]->maxInSubtree->weight > x->maxInSubtree->weight) 
            x->maxInSubtree = x->child[1]->maxInSubtree;
    }
    static void pushDown(Node* x) {
        if (!x->reversed) return;
        Node* t = x->child[0]; x->child[0] = x->child[1]; x->child[1] = t;
        if (x->child[0]) x->child[0]->reversed = !x->child[0]->reversed;
        if (x->child[1]) x->child[1]->reversed = !x->child[1]->reversed;
        x->reversed = false;
    }
    static void pushDownPath(Node* x) { 
        if (!isSplayRoot(x)) pushDownPath(x->parent); 
        pushDown(x); 
    }
    void rotate(Node* x) {
        Node* p = x->parent; Node* g = p->parent; int d = (p->child[1] == x) ? 1 : 0;
        if (!isSplayRoot(p)) { 
            if (g->child[0] == p) g->child[0] = x; 
            else g->child[1] = x; 
        }
        x->parent = g;
        p->child[d] = x->child[d ^ 1]; 
        if (x->child[d ^ 1]) x->child[d ^ 1]->parent = p;
        x->child[d ^ 1] = p; 
        p->parent = x;
        pushUp(p); pushUp(x);
    }
    void splay(Node* x) {
        pushDownPath(x);
        while (!isSplayRoot(x)) {
            Node* p = x->parent; Node* g = p->parent;
            if (!isSplayRoot(p)) rotate(((g->child[0] == p) == (p->child[0] == x)) ? p : x);
            rotate(x);
        }
    }
    void access(Node* x) { 
        Node* last = nullptr; 
        for (Node* y = x; y; y = y->parent) { 
            splay(y); 
            y->child[1] = last; 
            pushUp(y); 
            last = y; 
        } 
        splay(x); 
    }
    void makeRoot(Node* x) { access(x); x->reversed = !x->reversed; }
    void cutFromParent(Node* x) { 
        access(x); 
        if (x->child[0]) { 
            x->child[0]->parent = nullptr; 
            x->child[0] = nullptr; 
            pushUp(x); 
        } 
    }
public:
    Node* makeVertex() { return new Node(LLONG_MIN); }
    Node* findRoot(Node* x) { 
        access(x); 
        while (x->child[0]) { 
            pushDown(x); 
            x = x->child[0]; 
        } 
        splay(x); 
        return x; 
    }
    bool connected(Node* x, Node* y) { return findRoot(x) == findRoot(y); }
    void link(Node* x, Node* y) { makeRoot(x); x->parent = y; }
    Node* maxOnPath(Node* x, Node* y) { makeRoot(x); access(y); return y->maxInSubtree; }
    Node* addEdgeNode(long long w, Node* a, Node* b) { 
        Node* e = new Node(w); 
        e->endpointA = a; e->endpointB = b; 
        return e; 
    }
    // fully detaches edge node `e` (endpoints a,b), splitting the tree in two
    void removeEdge(Node* e, Node* a, Node* b) { 
        makeRoot(a); cutFromParent(e); 
        makeRoot(e); cutFromParent(b); 
    }
};

// Undirected weighted graph
class Graph {
    HashMap<LinkCutTree::Node*> vertexOf;
    LinkCutTree lct;
    long long mstWeight;
    int vertexCount;
    int mstEdgeCount;
    LinkCutTree::Node* liveEdgeHead;

    void trackLive(LinkCutTree::Node* e) {
        e->liveEdgePrev = nullptr; e->liveEdgeNext = liveEdgeHead;
        if (liveEdgeHead) liveEdgeHead->liveEdgePrev = e;
        liveEdgeHead = e;
    }
    void untrackLive(LinkCutTree::Node* e) {
        if (e->liveEdgePrev) e->liveEdgePrev->liveEdgeNext = e->liveEdgeNext; 
        else liveEdgeHead = e->liveEdgeNext;
        if (e->liveEdgeNext) e->liveEdgeNext->liveEdgePrev = e->liveEdgePrev;
    }
    void updateMST(const MyString& a, const MyString& b, long long w) {
        if (a.equals(b)) return; 
        LinkCutTree::Node* na = nullptr; vertexOf.get(a, na);
        LinkCutTree::Node* nb = nullptr; vertexOf.get(b, nb);
        if (!lct.connected(na, nb)) {
            LinkCutTree::Node* e = lct.addEdgeNode(w, na, nb);
            lct.link(na, e); lct.link(e, nb); 
            trackLive(e); 
            mstWeight += w; mstEdgeCount++;
            return;
        }
        LinkCutTree::Node* heavy = lct.maxOnPath(na, nb);
        if (heavy->weight > w) {
            LinkCutTree::Node* A = heavy->endpointA; LinkCutTree::Node* B = heavy->endpointB;
            mstWeight -= heavy->weight;
            lct.removeEdge(heavy, A, B); 
            untrackLive(heavy); 
            delete heavy;
            LinkCutTree::Node* e = lct.addEdgeNode(w, na, nb);
            lct.link(na, e); lct.link(e, nb); 
            trackLive(e); 
            mstWeight += w;
        }
    }
public:
    Graph() : mstWeight(0), vertexCount(0), mstEdgeCount(0), liveEdgeHead(nullptr) {}
    ~Graph() {
        vertexOf.forEach([](const MyString&, LinkCutTree::Node* v) { delete v; });
        LinkCutTree::Node* c = liveEdgeHead; 
        while (c) { 
            LinkCutTree::Node* nx = c->liveEdgeNext; 
            delete c; 
            c = nx; 
        }
    }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    void addNode(const MyString& node) {
        if (!vertexOf.contains(node)) { vertexOf.put(node, lct.makeVertex()); vertexCount++;}
    }
    void addEdge(const MyString& a, const MyString& b, long long w) {
        addNode(a); addNode(b);
        updateMST(a, b, w);
    }
    bool connected(const MyString& src, const MyString& dst) {
        LinkCutTree::Node* ns = nullptr;
        LinkCutTree::Node* nd = nullptr;
        if (!vertexOf.get(src, ns) || !vertexOf.get(dst, nd)) return false;
        return lct.connected(ns, nd);
    }
    long long mstTotalWeight() const { 
        if (vertexCount == 0) return 0;
        return (mstEdgeCount == vertexCount - 1) ? mstWeight : -1;
    }
};

#endif
