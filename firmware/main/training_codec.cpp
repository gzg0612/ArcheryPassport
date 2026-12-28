#include "training_codec.h"
#include <climits>

namespace passport {
namespace {
using Buffer = std::vector<uint8_t>;
uint32_t checksum(const uint8_t* p, size_t n) {
  uint32_t hash=2166136261u;
  for(size_t i=0;i<n;++i) hash=(hash^p[i])*16777619u;
  return hash;
}
struct Writer {
  Buffer& b;
  void put(uint64_t n, unsigned width=1) {
    for(unsigned i=0;i<width;++i){b.push_back(uint8_t(n)); n >>= 8;}
  }
  void plan(const Plan& p) {
    put(int(p.type));put(p.distance);put(p.face);put(p.x);put(p.per);put(p.ends);
  }
  void session(const Session& a) {
    put(a.id,4);put(a.date,4);put(a.tag);put(a.revision,4);put(a.elapsed,8);
    plan(a.plan);put(a.sealed,2);put(a.size(),2);
    b.insert(b.end(),a.arrows.begin(),a.arrows.end());
  }
};
struct Reader {
  const uint8_t* p;
  size_t left;
  bool ok=true;
  uint64_t get(unsigned width=1) {
    if(width>left){ok=false;return 0;}
    uint64_t v=0;
    for(unsigned i=0;i<width;++i)v|=uint64_t(*p++)<<(8*i);
    left-=width;
    return v;
  }
  bool flag(){
    auto n=get();
    if(n>1)ok=false;
    return n!=0;
  }
  bool plan(Plan& v){
    v.type=Bow(get());v.distance=get();v.face=get();v.x=flag();v.per=get();v.ends=get();
    return ok&&v.allowed();
  }
  bool session(Session& a,bool draft) {
    a.id=int(get(4));a.date=int(get(4));a.tag=get();a.revision=int(get(4));a.elapsed=get(8);
    if(!plan(a.plan))return false;
    a.sealed=get(2);
    int n=int(get(2));
    if(!ok||a.id<=0||!dateOK(a.date)||a.tag>3||a.revision<n||a.revision==INT_MAX||
       n>maxArrows||n>int(left)||a.sealed>n||(a.plan.ends&&n>a.plan.target()))return false;
    if(draft){
      if(a.sealed%a.plan.per||n-a.sealed>a.plan.per||(a.plan.ends&&a.sealed==a.plan.target()))return false;
    }else if(!n||a.sealed!=n)return false;
    for(int j=0;j<n;++j)if(!valid(p[j],a.plan.x))return false;
    a.arrows.assign(p,p+n);p+=n;left-=n;
    return true;
  }
};
} // namespace
bool encode(const Data& d,Buffer& out) {
  out.clear();
  if(d.history.size()>maxSessions||d.draft.size()>maxArrows||d.nickname.size()>12||
     (d.draft.id&&d.history.size()==maxSessions))return false;
  Writer w{out};
  w.put('A');w.put('P');w.put(1);
  w.put(d.sequence,4);w.put(d.fast);w.put(d.inverted);w.put(d.brightness);w.put(d.nickname.size());
  out.insert(out.end(),d.nickname.begin(),d.nickname.end());
  w.plan(d.last);w.put(d.draft.id!=0);
  if(d.draft.id)w.session(d.draft);
  w.put(d.history.size());
  for(auto& a:d.history){
    if(a.size()>maxArrows)return false;
    w.session(a);
    if(out.size()>maxBytes-4)return false;
  }
  w.put(checksum(out.data(),out.size()),4);
  return out.size()<=maxBytes;
}
bool decode(const uint8_t* bytes,size_t length,Data& data){
  if(!bytes||length<8||length>maxBytes)return false;
  Reader crc{bytes+length-4,4};
  if(crc.get(4)!=checksum(bytes,length-4))return false;
  Reader r{bytes,length-4};
  if(r.get()!='A'||r.get()!='P'||r.get()!=1)return false;
  Data d;
  d.sequence=int(r.get(4));d.fast=r.flag();d.inverted=r.flag();d.brightness=r.get();
  auto chars=r.get();
  if(!r.ok||d.sequence<0||d.sequence==INT_MAX||chars<1||chars>12||d.brightness<30||d.brightness>100)return false;
  d.nickname.clear();
  for(unsigned i=0;i<chars;++i)d.nickname+=char(r.get());
  if(d.nickname.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")!=std::string::npos)return false;
  if(!r.plan(d.last))return false;
  if(r.flag()&&(!r.session(d.draft,true)||d.draft.id!=d.sequence))return false;
  auto count=r.get();
  if(!r.ok||count+(d.draft.id?1:0)>maxSessions)return false;
  int last=0;
  for(unsigned i=0;i<count;++i){
    Session s;
    if(!r.session(s,false)||s.id<=last||s.id>d.sequence)return false;
    last=s.id;d.history.push_back(std::move(s));
  }
  if(!r.ok||r.left||(d.draft.id&&d.draft.id<=last))return false;
  data=std::move(d);return true;
}
} // namespace passport
