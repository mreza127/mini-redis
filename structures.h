// structures.h
#ifndef STRUCTURES_H
#define STRUCTURES_H

// ---------- MyString: replacement for std::string ----------
class MyString {
    char* data;
    int len;
    static int rawLen(const char* s) { 
        int n = 0; 
        while (s[n]) n++; 
        return n; 
    }
public:
    MyString() : data(new char[1]), len(0) { data[0] = '\0'; }
    MyString(const char* s) {
        len = rawLen(s);
        data = new char[len + 1];
        for (int i = 0; i <= len; i++) data[i] = s[i];
    }
    MyString(const MyString& o) {
        len = o.len;
        data = new char[len + 1];
        for (int i = 0; i <= len; i++) data[i] = o.data[i];
    }
    MyString& operator=(const MyString& o) {
        if (this == &o) return *this;
        char* nd = new char[o.len + 1];
        for (int i = 0; i <= o.len; i++) nd[i] = o.data[i];
        delete[] data; 
        data = nd; 
        len = o.len;
        return *this;
    }
    ~MyString() { delete[] data; }

    int length() const { return len; }
    const char* c_str() const { return data; }
    char at(int i) const { return data[i]; }

    bool equals(const MyString& o) const {
        if (len != o.len) return false;
        for (int i = 0; i < len; i++) if (data[i] != o.data[i]) return false;
        return true;
    }
    unsigned long hash() const { // djb2
        unsigned long h = 5381;
        for (int i = 0; i < len; i++) h = ((h << 5) + h) + (unsigned char)data[i];
        return h;
    }
    long long toInt() const {
        long long r = 0; int i = 0; bool neg = false;
        if (len > 0 && data[0] == '-') { 
            neg = true; 
            i = 1; 
        }
        for (; i < len; i++) {
            if (data[i] < '0' || data[i] > '9') { 
                r = 0; 
                break; 
            }
            r = r * 10 + (data[i] - '0');
        }
        return neg ? -r : r;
    }
};

// ---------- HashMap<T>: generic separate-chaining hash table ----------
template <typename T>
class HashMap {
    struct Node { MyString key; T value; Node* next;
        Node(const MyString& k, const T& v) : key(k), value(v), next(nullptr) {} };
    Node** buckets; int bucketCount; int entryCount;

    int idx(const MyString& k, int n) const { return (int)(k.hash() % (unsigned long)n); }

    void rehash(int newCount) {
        Node** nb = new Node*[newCount];
        for (int i = 0; i < newCount; i++) nb[i] = nullptr;
        for (int i = 0; i < bucketCount; i++) {
            Node* c = buckets[i];
            while (c) { 
                Node* nx = c->next; 
                int j = idx(c->key, newCount); 
                c->next = nb[j]; 
                nb[j] = c; 
                c = nx; 
            }
        }
        delete[] buckets; 
        buckets = nb; 
        bucketCount = newCount;
    }
public:
    HashMap(int initial = 16) : bucketCount(initial), entryCount(0) {
        buckets = new Node*[bucketCount];
        for (int i = 0; i < bucketCount; i++) buckets[i] = nullptr;
    }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;
    ~HashMap() {
        for (int i = 0; i < bucketCount; i++) { 
            Node* c = buckets[i]; 
            while (c) { 
                Node* nx = c->next; 
                delete c; 
                c = nx; 
            } 
        }
        delete[] buckets;
    }

    bool put(const MyString& k, const T& v) { 
        if (entryCount + 1 > bucketCount * 3 / 2) rehash(bucketCount * 2);
        int i = idx(k, bucketCount);
        for (Node* c = buckets[i]; c; c = c->next) 
            if (c->key.equals(k)) { 
                c->value = v; 
                return false; 
            }
        Node* n = new Node(k, v); 
        n->next = buckets[i]; 
        buckets[i] = n; 
        entryCount++;
        return true;
    }
    bool get(const MyString& k, T& out) const {
        for (Node* c = buckets[idx(k, bucketCount)]; c; c = c->next)
            if (c->key.equals(k)) { 
                out = c->value; 
                return true; 
            }
        return false;
    }
    bool contains(const MyString& k) const { T t; return get(k, t); }
    bool remove(const MyString& k) {
        int i = idx(k, bucketCount); 
        Node* c = buckets[i]; 
        Node* p = nullptr;
        while (c) {
            if (c->key.equals(k)) {
                if (p) p->next = c->next; 
                else buckets[i] = c->next;
                delete c; 
                entryCount--; 
                return true;
            }
            p = c; 
            c = c->next;
        }
        return false;
    }
    template <typename Func> void forEach(Func f) const {
        for (int i = 0; i < bucketCount; i++) 
            for (Node* c = buckets[i]; c; c = c->next) 
                f(c->key, c->value);
    }
};

// ---------- LinkedList: doubly linked list backing the LIST type ----------
class LinkedList {
    struct Node { MyString value; Node* prev; Node* next;
        Node(const MyString& v) : value(v), prev(nullptr), next(nullptr) {} };
    Node* head; Node* tail;
    int count;
public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedList() { 
        Node* c = head; 
        while (c) { 
            Node* nx = c->next; 
            delete c; 
            c = nx; 
        } 
    }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    void pushFront(const MyString& v) {
        Node* n = new Node(v);
        n->next = head;
        if (head) head->prev = n;
        head = n;
        if (!tail) tail = n;
        count++;
    }
    void pushBack(const MyString& v) {
        Node* n = new Node(v);
        n->prev = tail;
        if (tail) tail->next = n;
        tail = n;
        if (!head) head = n;
        count++;
    }
    bool popFront(MyString& out) {
        if (!head) return false;
        Node* o = head; 
        out = o->value; 
        head = head->next;
        if (head) head->prev = nullptr; 
        else tail = nullptr;
        count--;
        delete o; 
        return true;
    }
    bool popBack(MyString& out) {
        if (!tail) return false;
        Node* o = tail; 
        out = o->value; 
        tail = tail->prev;
        if (tail) tail->next = nullptr; 
        else head = nullptr;
        count--;
        delete o; 
        return true;
    }
    void printRange(long long start, long long end, void (*emit)(const char*)) const {
        if (start < 0) start = 0;
        if (end >= count) end = count - 1;
        if (start > end || count == 0) return;
        Node* c = head; long long i = 0; bool first = true;
        while (c && i <= end) {
            if (i >= start) { 
                if (!first) emit(" "); 
                emit(c->value.c_str()); 
                first = false; 
            }
            c = c->next; 
            i++;
        }
    }
};

// ---------- SkipList: backs the ZSET type (ZADD/ZREM/ZSCORE/ZRANK) ----------
class SkipList {
    static const int MAX_LEVEL = 24;
    struct SkipNode {
        MyString member; long long score; SkipNode** forward; int* span; int level;
        SkipNode(const MyString& m, long long s, int lvl) : member(m), score(s), level(lvl) {
            forward = new SkipNode*[lvl]; 
            span = new int[lvl];
            for (int i = 0; i < lvl; i++) { 
                forward[i] = nullptr; 
                span[i] = 0; 
            }
        }
        ~SkipNode() { delete[] forward; delete[] span; }
    };
    SkipNode* header; int currentLevel; int count; unsigned long rngState;
    HashMap<long long> memberScore;

    unsigned long nextRand() { 
        rngState = rngState * 1103515245UL + 12345UL; 
        return (rngState >> 16) & 0x7fff; 
    }
    int randomLevel() { 
        int l = 1; 
        while ((nextRand() % 4) == 0 && l < MAX_LEVEL) l++; 
        return l; 
    }

    static bool before(long long sA, const MyString& mA, long long sB, const MyString& mB) {
        if (sA != sB) return sA < sB;
        int la = mA.length(), lb = mB.length(), n = la < lb ? la : lb;
        for (int i = 0; i < n; i++) if (mA.at(i) != mB.at(i)) return mA.at(i) < mB.at(i);
        return la < lb;
    }
public:
    SkipList() {
        header = new SkipNode(MyString(""), 0, MAX_LEVEL);
        currentLevel = 1; count = 0; rngState = 88172645463325252UL % 2147483647UL + 1;
    }
    ~SkipList() { 
        SkipNode* c = header->forward[0]; 
        while (c) { 
            SkipNode* nx = c->forward[0]; 
            delete c; 
            c = nx; 
        } 
        delete header; 
    }
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    bool insertOrUpdate(const MyString& member, long long score) {
        long long old;
        if (memberScore.get(member, old)) {
            if (old == score) return false;
            removeInternal(member, old);
            insertInternal(member, score);
            memberScore.put(member, score);
            return false;
        }
        insertInternal(member, score);
        memberScore.put(member, score);
        return true;
    }
    bool remove(const MyString& member) {
        long long score;
        if (!memberScore.get(member, score)) return false;
        removeInternal(member, score);
        memberScore.remove(member);
        return true;
    }
    bool getScore(const MyString& member, long long& out) const { 
        return memberScore.get(member, out); 
    }

    int getRank(const MyString& member) const {
        long long score;
        if (!memberScore.get(member, score)) return -1;
        SkipNode* cur = header; int rank = 0;
        for (int i = currentLevel - 1; i >= 0; i--)
            while (cur->forward[i] && before(cur->forward[i]->score, cur->forward[i]->member, score, member)) {
                rank += cur->span[i]; 
                cur = cur->forward[i];
            }
        return rank;
    }
private:
    void insertInternal(const MyString& member, long long score) {
        SkipNode* update[MAX_LEVEL]; int rankAcc[MAX_LEVEL]; SkipNode* cur = header;
        for (int i = currentLevel - 1; i >= 0; i--) {
            rankAcc[i] = (i == currentLevel - 1) ? 0 : rankAcc[i + 1];
            while (cur->forward[i] && before(cur->forward[i]->score, cur->forward[i]->member, score, member)) {
                rankAcc[i] += cur->span[i]; 
                cur = cur->forward[i];
            }
            update[i] = cur;
        }
        int newLevel = randomLevel();
        if (newLevel > currentLevel) {
            for (int i = currentLevel; i < newLevel; i++) { 
                update[i] = header; 
                update[i]->span[i] = count; 
                rankAcc[i] = 0; 
            }
            currentLevel = newLevel;
        }
        SkipNode* node = new SkipNode(member, score, newLevel);
        for (int i = 0; i < newLevel; i++) {
            node->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = node;
            node->span[i] = update[i]->span[i] - (rankAcc[0] - rankAcc[i]);
            update[i]->span[i] = (rankAcc[0] - rankAcc[i]) + 1;
        }
        for (int i = newLevel; i < currentLevel; i++) update[i]->span[i]++;
        count++;
    }
    void removeInternal(const MyString& member, long long score) {
        SkipNode* update[MAX_LEVEL]; SkipNode* cur = header;
        for (int i = currentLevel - 1; i >= 0; i--) {
            while (cur->forward[i] && before(cur->forward[i]->score, cur->forward[i]->member, score, member)) 
                cur = cur->forward[i];
            update[i] = cur;
        }
        SkipNode* target = cur->forward[0];
        if (!target || !target->member.equals(member)) return;
        for (int i = 0; i < currentLevel; i++) {
            if (update[i]->forward[i] == target) { 
                update[i]->span[i] += target->span[i] - 1; 
                update[i]->forward[i] = target->forward[i]; 
            }
            else update[i]->span[i]--;
        }
        while (currentLevel > 1 && !header->forward[currentLevel - 1]) currentLevel--;
        delete target;
        count--;
    }
};

#endif
