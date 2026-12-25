#ifdef _WIN32
#define NOMINMAX
#define PSAPI_VERSION 1
#include <windows.h>
#include <psapi.h>
#endif
#include "../src/full_copy_store.hpp"
#include "../src/delta_chain_store.hpp"
#include "../src/persistent_tree_store.hpp"
#include <algorithm>
#include <chrono>
#include <random>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
using namespace std;
using Clock = chrono::steady_clock;

struct Update { int parent, key, value; };
struct Query { int version, key; };
struct Trace {
    vector<Update> writes;
    vector<Query> reads;
    int branches = 0;
};

// Generate all inputs before starting the timer.
Trace generate(int keys, int count, int hot, int branch, int seed)
{
    mt19937 rng(seed);
    Trace t;
    for (int i=0; i<count; ++i) {
        int parent=i;
        if (i>0 && int(rng()%100)<branch) {
            parent=rng()%i;
            ++t.branches;
        }
        int limit=int(rng()%100)<hot ? max(1,keys/10) : keys;
        int key=rng()%limit;
        int value=int(rng()%201)-100;
        t.writes.push_back({parent,key,value});
    }
    for (int i=0; i<4096; ++i)
        t.reads.push_back({int(rng()%(count+1)),int(rng()%keys)});
    return t;
}

long long peakBytes()
{
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS info{};
    if (GetProcessMemoryInfo(GetCurrentProcess(),&info,sizeof(info)))
        return info.PeakWorkingSetSize;
#else
    ifstream status("/proc/self/status");
    string line;
    while (getline(status,line))
        if (line.find("VmHWM:")==0) return stoll(line.substr(6))*1024;
#endif
    return -1;
}

double ns(Clock::time_point a, Clock::time_point b)
{
    return chrono::duration<double,nano>(b-a).count();
}

template<class Store>
int measure(string name,int keys,const Trace& t)
{
    // Warm up on a small prefix with a separate store.
    volatile int sink=0;
    {
        Store warm(keys);
        for (int i=0;i<64;++i) {
            auto w=t.writes[i];
            int v=warm.update(w.parent,w.key,w.value);
            sink=warm.get(v,w.key).value_or(0);
        }
    }
    (void)sink;
    vector<optional<int>> answers(t.reads.size());
    auto start=Clock::now();
    Store store(keys);
    auto built=Clock::now();
    for (auto w:t.writes) store.update(w.parent,w.key,w.value);
    auto written=Clock::now();
    for (size_t i=0;i<t.reads.size();++i) {
        auto q=t.reads[i];
        answers[i]=store.get(q.version,q.key);
    }
    auto end=Clock::now();
    auto peak=peakBytes();

    // Logical retained payload for power-of-two key counts.
    long long versions=t.writes.size()+1;
    int levels=1;
    for (int n=keys;n>1;n/=2) ++levels;
    struct NodeModel { optional<int> value; shared_ptr<const NodeModel> left,right; };
    long long bytes=versions*3*sizeof(int);
    if (name=="Full") bytes=versions*(sizeof(vector<optional<int>>)+keys*sizeof(optional<int>));
    if (name=="Tree") bytes=versions*sizeof(shared_ptr<const NodeModel>)
        +(versions-1)*levels*sizeof(NodeModel);

    // Check every timed answer outside the measurement interval.
    FullCopyStore oracle(keys);
    for (auto w:t.writes) oracle.update(w.parent,w.key,w.value);
    for (size_t i=0;i<t.reads.size();++i) {
        auto q=t.reads[i];
        if (answers[i]!=oracle.get(q.version,q.key)) {
            cerr<<"Mismatch V"<<q.version<<" key "<<q.key;
            return 1;
        }
    }
    double u=ns(built,written)/t.writes.size(), r=ns(written,end)/t.reads.size();
    cout<<setprecision(12)<<t.branches<<","<<ns(start,built)<<","<<ns(start,written)/1e6
        <<","<<u<<","<<r<<","<<1e9/u<<","<<1e9/r<<","<<bytes<<","<<peak;
    return peak<0 ? 2 : 0;
}

int main(int argc,char** argv)
{
    if (argc!=7) return 1;
    string name=argv[1];
    int keys=stoi(argv[2]), count=stoi(argv[3]);
    if (keys<=0 || (keys & (keys-1)) || count<64) return 1;
    Trace t=generate(keys,count,stoi(argv[4]),stoi(argv[5]),stoi(argv[6]));
    if (name=="Full") return measure<FullCopyStore>(name,keys,t);
    if (name=="Delta") return measure<DeltaChainStore>(name,keys,t);
    if (name=="Tree") return measure<PersistentTreeStore>(name,keys,t);
    return 1;
}
