// main.cpp
#include <iostream>
#include <ctime>
#include "structures.h"
#include "graph.h"

// ---------- database ----------
enum EntryType { TYPE_STRING, TYPE_LIST, TYPE_ZSET };

struct Entry {
    EntryType type;
    MyString strValue;
    LinkedList* listValue;
    SkipList* zsetValue;
    long long expireAt; // -1 = never expires

    Entry() : type(TYPE_STRING), listValue(nullptr), zsetValue(nullptr), expireAt(-1) {}
    ~Entry() { delete listValue; delete zsetValue; }
};

static HashMap<Entry*> db;
static HashMap<Graph*> graphs;

// returns the live (non-expired) entry, lazily deleting it if its TTL passed
static Entry* fetch(const MyString& key) {
    Entry* e;
    if (!db.get(key, e)) return nullptr;
    if (e->expireAt != -1 && e->expireAt <= (long long)time(nullptr)) { 
        db.remove(key); 
        delete e; 
        return nullptr; 
    }
    return e;
}

static Entry* getOrCreateList(const MyString& key) {
    Entry* e = fetch(key);
    if (e) return e->type == TYPE_LIST ? e : nullptr;
    e = new Entry(); 
    e->type = TYPE_LIST; 
    e->listValue = new LinkedList(); 
    db.put(key, e);
    return e;
}
static Entry* getOrCreateZSet(const MyString& key) {
    Entry* e = fetch(key);
    if (e) return e->type == TYPE_ZSET ? e : nullptr;
    e = new Entry(); 
    e->type = TYPE_ZSET; 
    e->zsetValue = new SkipList(); 
    db.put(key, e);
    return e;
}

// ---------- commands ----------
static void emitToStdout(const char* s) { std::cout << s; }

static void cmdSET(const MyString& k, const MyString& v) {
    Entry* e;
    if (db.get(k, e)) { 
        delete e->listValue; 
        e->listValue = nullptr; 
        delete e->zsetValue; 
        e->zsetValue = nullptr; 
    }
    else { 
        e = new Entry(); 
        db.put(k, e); 
    }
    e->type = TYPE_STRING; 
    e->strValue = v; 
    e->expireAt = -1;
}
static void cmdGET(const MyString& k) {
    Entry* e = fetch(k);
    std::cout << ((e && e->type == TYPE_STRING) ? e->strValue.c_str() : "NULL") << "\n";
}
static void cmdDEL(const MyString& k) { 
    Entry* e; 
    if (db.get(k, e)) { 
        db.remove(k); 
        delete e; 
    } 
}
static void cmdEXISTS(const MyString& k) { std::cout << (fetch(k) ? 1 : 0) << "\n"; }

static void cmdEXPIRE(const MyString& k, long long sec) {
    Entry* e = fetch(k);
    if (!e) return; 
    e->expireAt = (long long)time(nullptr) + sec;
}
static void cmdTTL(const MyString& k) {
    Entry* e = fetch(k);
    if (!e) { std::cout << -2 << "\n"; return; }
    if (e->expireAt == -1) { std::cout << -1 << "\n"; return; }
    long long r = e->expireAt - (long long)time(nullptr);
    std::cout << (r < 0 ? 0 : r) << "\n";
}

static void cmdLPUSH(const MyString& k, const MyString& v) {
    Entry* e = getOrCreateList(k);
    if (!e) { std::cout << "ERROR\n"; return; }
    e->listValue->pushFront(v);
}
static void cmdRPUSH(const MyString& k, const MyString& v) {
    Entry* e = getOrCreateList(k);
    if (!e) { std::cout << "ERROR\n"; return; }
    e->listValue->pushBack(v);
}
static void cmdLPOP(const MyString& k) {
    Entry* e = fetch(k); MyString out;
    if (!e || e->type != TYPE_LIST || !e->listValue->popFront(out)) { std::cout << "NULL\n"; return; }
    std::cout << out.c_str() << "\n";
}
static void cmdRPOP(const MyString& k) {
    Entry* e = fetch(k); MyString out;
    if (!e || e->type != TYPE_LIST || !e->listValue->popBack(out)) { std::cout << "NULL\n"; return; }
    std::cout << out.c_str() << "\n";
}
static void cmdLRANGE(const MyString& k, int start, int end) {
    Entry* e = fetch(k);
    if (!e || e->type != TYPE_LIST) { std::cout << "NULL\n"; return; }
    e->listValue->printRange(start, end, emitToStdout);
    std::cout << "\n";
}

static void cmdZADD(const MyString& k, long long score, const MyString& member) {
    Entry* e = getOrCreateZSet(k);
    if (!e) { std::cout << "ERROR\n"; return; }
    std::cout << (e->zsetValue->insertOrUpdate(member, score) ? 1 : 0) << "\n";
}
static void cmdZREM(const MyString& k, const MyString& member) {
    Entry* e = fetch(k);
    if (!e || e->type != TYPE_ZSET) { std::cout << "NULL\n"; return; }
    std::cout << (e->zsetValue->remove(member) ? 1 : 0) << "\n";
}
static void cmdZSCORE(const MyString& k, const MyString& member) {
    Entry* e = fetch(k); long long score;
    if (!e || e->type != TYPE_ZSET || !e->zsetValue->getScore(member, score)) { std::cout << "NULL\n"; return; }
    std::cout << score << "\n";
}
static void cmdZRANK(const MyString& k, const MyString& member) {
    Entry* e = fetch(k);
    int rank = (!e || e->type != TYPE_ZSET) ? -1 : e->zsetValue->getRank(member);
    if (rank == -1) std::cout << "NULL\n"; else std::cout << rank << "\n";
}

static void cmdGCREATE(const MyString& name) {
    Graph* g;
    if (!graphs.get(name, g)) graphs.put(name, new Graph());
}
static void cmdGADDNODE(const MyString& gname, const MyString& node) {
    Graph* g;
    if (!graphs.get(gname, g)) { std::cout << "NULL\n"; return; } 
    g->addNode(node);
}
static void cmdGADDEDGE(const MyString& gname, const MyString& a, const MyString& b, long long w) {
    Graph* g;
    if (!graphs.get(gname, g)) { std::cout << "NULL\n"; return; }
    g->addEdge(a, b, w);
}
static void cmdGCONNECTED(const MyString& gname, const MyString& a, const MyString& b) {
    Graph* g;
    if (!graphs.get(gname, g)) { std::cout << "NULL\n"; return; }
    std::cout << (g->connected(a, b) ? 1 : 0) << "\n";
}
static void cmdGMST(const MyString& gname) { 
    Graph* g;
    if (!graphs.get(gname, g)) { std::cout << "NULL\n"; return; }
    std::cout << g->mstTotalWeight() << "\n";
}

static void cleanupAll() {
    db.forEach([](const MyString&, Entry* e) { delete e; });
    graphs.forEach([](const MyString&, Graph* g) { delete g; });
}

// ---------- input parsing ----------
const int MAX_LINE = 4096;
const int MAX_TOKENS = 8;

static int splitLine(char* line, MyString tokens[]) {
    int count = 0, i = 0;
    while (line[i] && count < MAX_TOKENS) {
        while (line[i] == ' ' || line[i] == '\t' || line[i] == '\r' || line[i] == '\n') i++;
        if (!line[i]) break;
        int start = i;
        while (line[i] && line[i] != ' ' && line[i] != '\t' && line[i] != '\r' && line[i] != '\n') i++;
        int wl = i - start;
        char* w = new char[wl + 1];
        for (int k = 0; k < wl; k++) w[k] = line[start + k];
        w[wl] = '\0';
        tokens[count++] = MyString(w);
        delete[] w;
    }
    return count;
}
static bool is(const MyString& s, const char* lit) { return s.equals(MyString(lit)); }

// ---------- main ----------
int main() {
    std::ios::sync_with_stdio(false);
    char line[MAX_LINE];

    while (std::cin.getline(line, MAX_LINE)) {
        MyString tokens[MAX_TOKENS];
        int n = splitLine(line, tokens);
        if (n == 0) continue;
        const MyString& cmd = tokens[0];

        if (is(cmd, "EXIT") || is(cmd, "QUIT")) break;

        else if (is(cmd, "SET"))        { if (n >= 3) cmdSET(tokens[1], tokens[2]); }
        else if (is(cmd, "GET"))        { if (n >= 2) cmdGET(tokens[1]); }
        else if (is(cmd, "DEL"))        { if (n >= 2) cmdDEL(tokens[1]); }
        else if (is(cmd, "EXISTS"))     { if (n >= 2) cmdEXISTS(tokens[1]); }
        else if (is(cmd, "EXPIRE"))     { if (n >= 3) cmdEXPIRE(tokens[1], tokens[2].toInt()); }
        else if (is(cmd, "TTL"))        { if (n >= 2) cmdTTL(tokens[1]); }
        else if (is(cmd, "LPUSH"))      { if (n >= 3) cmdLPUSH(tokens[1], tokens[2]); }
        else if (is(cmd, "RPUSH"))      { if (n >= 3) cmdRPUSH(tokens[1], tokens[2]); }
        else if (is(cmd, "LPOP"))       { if (n >= 2) cmdLPOP(tokens[1]); }
        else if (is(cmd, "RPOP"))       { if (n >= 2) cmdRPOP(tokens[1]); }
        else if (is(cmd, "LRANGE"))     { if (n >= 4) cmdLRANGE(tokens[1], (int)tokens[2].toInt(), (int)tokens[3].toInt()); }
        else if (is(cmd, "ZADD"))       { if (n >= 4) cmdZADD(tokens[1], tokens[2].toInt(), tokens[3]); }
        else if (is(cmd, "ZREM"))       { if (n >= 3) cmdZREM(tokens[1], tokens[2]); }
        else if (is(cmd, "ZSCORE"))     { if (n >= 3) cmdZSCORE(tokens[1], tokens[2]); }
        else if (is(cmd, "ZRANK"))      { if (n >= 3) cmdZRANK(tokens[1], tokens[2]); }
        else if (is(cmd, "GCREATE"))    { if (n >= 2) cmdGCREATE(tokens[1]); }
        else if (is(cmd, "GADDNODE"))   { if (n >= 3) cmdGADDNODE(tokens[1], tokens[2]); }
        else if (is(cmd, "GADDEDGE"))   { if (n >= 5) cmdGADDEDGE(tokens[1], tokens[2], tokens[3], tokens[4].toInt()); }
        else if (is(cmd, "GCONNECTED")) { if (n >= 4) cmdGCONNECTED(tokens[1], tokens[2], tokens[3]); }
        else if (is(cmd, "GMST"))       { if (n >= 2) cmdGMST(tokens[1]); }
        // unknown command or wrong argument count: silently ignored
    }

    cleanupAll();
    return 0;
}