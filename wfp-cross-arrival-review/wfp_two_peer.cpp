// Source-only disposable GitHub runner fixture; no production authority is minted.
// Actual TCP/UDP echo + distinct WSARecvMsg IP_PKTINFO interface LUID proof.
// Native code is guarded by explicit CI environment/token and compiled separately.
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <iphlpapi.h>
#include <windows.h>
#include <sddl.h>
#include <objbase.h>
#include <aclapi.h>
#include <cstdio>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <sstream>
#include <vector>
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"iphlpapi.lib")
#pragma comment(lib,"fwpuclnt.lib")
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"ole32.lib")
#define CAMLINK_WFP_PRODUCTION_BROKER_REVIEW
#include "production_wfp_broker_review.cpp"
using namespace clv_wfp_production_review;
namespace {
constexpr UINT16 tcpPort=51080,udpPort=51082;
bool env(const wchar_t* key,const wchar_t* value){wchar_t x[256]{};return GetEnvironmentVariableW(key,x,256)&&!wcscmp(x,value);}
bool is_ci(){
 return env(L"GITHUB_ACTIONS",L"true")&&env(L"RUNNER_ENVIRONMENT",L"github-hosted")&&env(L"RUNNER_OS",L"Windows")&&
 env(L"CLWFP_TWO_PEER_DISPOSABLE",L"1")&&env(L"GITHUB_REPOSITORY",L"WhyYouSilent/camlink")&&env(L"GITHUB_REF",L"refs/heads/camlink-wfp-lab"); // not authority; separately restricted by disposable job
}
bool private4(UINT32 ip){return (ip&0xff000000u)==0x0a000000u||(ip&0xfff00000u)==0xac100000u||(ip&0xffff0000u)==0xc0a80000u;}
bool addr(const wchar_t* text,UINT32& value){IN_ADDR x{};if(InetPtonW(AF_INET,text,&x)!=1)return false;value=ntohl(x.S_un.S_addr);return private4(value);}
sockaddr_in sa(UINT32 address,UINT16 port){sockaddr_in s{};s.sin_family=AF_INET;s.sin_addr.S_un.S_addr=htonl(address);s.sin_port=htons(port);return s;}
struct Socket{SOCKET s=INVALID_SOCKET;~Socket(){if(s!=INVALID_SOCKET)closesocket(s);}Socket()=default;Socket(const Socket&)=delete;};
struct LocalSd{PSECURITY_DESCRIPTOR p=nullptr;~LocalSd(){if(p)LocalFree(p);}};
struct Blob{FWP_BYTE_BLOB* p=nullptr;~Blob(){if(p)FwpmFreeMemory0((void**)&p);}};
struct Peer{
 UINT32 host=0,arrivalHost=0,remote=0,index=0;UINT64 luid=0;UINT32 prefix=0;
 Socket tcp,udp;
 LPFN_WSARECVMSG msg=nullptr;
 std::atomic<unsigned> tcpCount{0},udpCount{0},bad{0};
 std::atomic<UINT32> observedIndex{0};std::atomic<UINT64> observedLuid{0};std::atomic<UINT16> observedTcpPort{0},observedUdpPort{0};
};
bool choose_local(Peer& p){
 ULONG size=0;DWORD flags=GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER;
 if(GetAdaptersAddresses(AF_INET,flags,nullptr,nullptr,&size)!=ERROR_BUFFER_OVERFLOW||size>1024*1024)return false;
 std::vector<UINT8> buf(size);
 auto* first=(IP_ADAPTER_ADDRESSES*)buf.data();
 if(GetAdaptersAddresses(AF_INET,flags,nullptr,first,&size)!=NO_ERROR)return false;
 unsigned hits=0;
 for(auto* a=first;a;a=a->Next)if(a->OperStatus==IfOperStatusUp&&a->IfType!=IF_TYPE_SOFTWARE_LOOPBACK)
  for(auto* u=a->FirstUnicastAddress;u;u=u->Next)if(u->Address.lpSockaddr&&u->Address.lpSockaddr->sa_family==AF_INET&&
   ntohl(((sockaddr_in*)u->Address.lpSockaddr)->sin_addr.S_un.S_addr)==p.arrivalHost){
   ++hits;p.index=a->IfIndex;p.luid=a->Luid.Value;p.prefix=u->OnLinkPrefixLength;
  }
 if(hits!=1||!p.index||!p.luid||p.prefix<16||p.prefix>30)return false;
 return p.remote!=p.host;
}
bool bind_socket(Socket& s,UINT32 host,UINT16 port,int type){
 s.s=socket(AF_INET,type,type==SOCK_STREAM?IPPROTO_TCP:IPPROTO_UDP);if(s.s==INVALID_SOCKET)return false;
 BOOL on=TRUE;if(setsockopt(s.s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&on,sizeof(on)))return false;
 auto a=sa(host,port);return bind(s.s,(sockaddr*)&a,sizeof(a))==0;
}
bool open_peer(Peer& p){
 if(!choose_local(p)||!bind_socket(p.tcp,p.host,tcpPort,SOCK_STREAM)||listen(p.tcp.s,4)||
    !bind_socket(p.udp,p.host,udpPort,SOCK_DGRAM))return false;
 BOOL on=TRUE;DWORD received=0;GUID g=WSAID_WSARECVMSG;
 return !setsockopt(p.udp.s,IPPROTO_IP,IP_PKTINFO,(char*)&on,sizeof(on))&&
 !WSAIoctl(p.udp.s,SIO_GET_EXTENSION_FUNCTION_POINTER,&g,sizeof(g),&p.msg,sizeof(p.msg),&received,nullptr,nullptr)&&p.msg;
}
bool exact_source(sockaddr_in& source,Peer& p){return source.sin_family==AF_INET&&ntohl(source.sin_addr.S_un.S_addr)==p.remote;}
bool exact_message(const char* x,int n,const std::string& nonce){return n==(int)nonce.size()&&!memcmp(x,nonce.data(),nonce.size());}
Peer* source_peer(sockaddr_in& source,Peer& a,Peer& b){if(exact_source(source,a))return &a;if(exact_source(source,b))return &b;return nullptr;}
void tcp_once(Peer& listener,Peer& a,Peer& foreign,const std::string& nonce){
 sockaddr_in src{};int len=sizeof(src);Socket client;client.s=accept(listener.tcp.s,(sockaddr*)&src,&len);
 if(client.s==INVALID_SOCKET){++a.bad;return;}
 auto* selected=source_peer(src,a,foreign);if(!selected){++a.bad;return;}auto& p=*selected;
 DWORD t=1200;setsockopt(client.s,SOL_SOCKET,SO_RCVTIMEO,(char*)&t,sizeof(t));setsockopt(client.s,SOL_SOCKET,SO_SNDTIMEO,(char*)&t,sizeof(t));
 char b[64]{};int count=0;while(count<(int)nonce.size()){int n=recv(client.s,b+count,(int)nonce.size()-count,0);if(n<=0){++p.bad;return;}count+=n;}
 if(!exact_message(b,count,nonce)||send(client.s,b,count,0)!=count){++p.bad;return;}p.observedTcpPort=ntohs(src.sin_port);++p.tcpCount;
}
void udp_once(Peer& listener,Peer& a,Peer& foreign,const std::string& nonce){
 sockaddr_in src{};char b[64]{};alignas(WSACMSGHDR) char ctl[WSA_CMSG_SPACE(sizeof(IN_PKTINFO))]{};
 WSABUF data{sizeof(b),b};WSAMSG m{};m.name=(sockaddr*)&src;m.namelen=sizeof(src);m.lpBuffers=&data;m.dwBufferCount=1;m.Control={sizeof(ctl),ctl};
 DWORD got=0;if(listener.msg(listener.udp.s,&m,&got,nullptr,nullptr)||m.dwFlags&(MSG_TRUNC|MSG_CTRUNC)||!exact_message(b,(int)got,nonce)){++a.bad;return;}
 auto* selected=source_peer(src,a,foreign);if(!selected){++a.bad;return;}auto& p=*selected;
 unsigned matches=0;UINT32 index=0;
 for(WSACMSGHDR* c=WSA_CMSG_FIRSTHDR(&m);c;c=WSA_CMSG_NXTHDR(&m,c))
  if(c->cmsg_level==IPPROTO_IP&&c->cmsg_type==IP_PKTINFO&&c->cmsg_len>=WSA_CMSG_LEN(sizeof(IN_PKTINFO))){
    const auto* inf=(const IN_PKTINFO*)WSA_CMSG_DATA(c);if(ntohl(inf->ipi_addr.S_un.S_addr)!=p.host){++p.bad;return;}
    ++matches;index=inf->ipi_ifindex;
  }
 NET_LUID luid{};
 if(matches!=1||!index||ConvertInterfaceIndexToLuid(index,&luid)!=NO_ERROR||index!=p.index||luid.Value!=p.luid){++p.bad;return;}
 p.observedIndex=index;p.observedLuid=luid.Value;
 if(sendto(listener.udp.s,b,(int)got,0,(sockaddr*)&src,sizeof(src))!=(int)got){++p.bad;return;}p.observedUdpPort=ntohs(src.sin_port);++p.udpCount;
}
struct Phase {
 Peer& a;Peer& b;std::string nonce;std::thread t;std::atomic<bool> stop{false};
 Phase(Peer& a0,Peer& b0,const std::string& n):a(a0),b(b0),nonce(n){
  for(Peer* p:{&a,&b}){p->tcpCount=0;p->udpCount=0;p->bad=0;p->observedIndex=0;p->observedLuid=0;p->observedTcpPort=0;p->observedUdpPort=0;}
  t=std::thread([this](){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(60);
    while(!stop&&std::chrono::steady_clock::now()<end){
      fd_set f;FD_ZERO(&f);FD_SET(a.tcp.s,&f);FD_SET(a.udp.s,&f);
      timeval tv{0,100000};int n=select(0,&f,nullptr,nullptr,&tv);
      if(n<0){++a.bad;break;}if(!n)continue;
      if(FD_ISSET(a.tcp.s,&f))tcp_once(a,a,b,nonce);if(FD_ISSET(a.udp.s,&f))udp_once(a,a,b,nonce);
    }});
 }
 ~Phase(){finish();}
 void finish(){stop=true;if(t.joinable())t.join();}
 bool result(bool allowA,bool allowB,const std::array<UINT16,4>& ports){finish();bool allow[]={allowA,allowB};unsigned j=0;
  for(Peer* p:{&a,&b}){unsigned k=j++;bool yes=allow[k];if(p->bad||p->tcpCount!=(yes?1u:0u)||p->udpCount!=(yes?1u:0u)||
   (yes&&(p->observedIndex!=p->index||p->observedLuid!=p->luid||p->observedTcpPort!=ports[2*k]||p->observedUdpPort!=ports[2*k+1])))return false;}
  return true;
 }
};
bool guid(GUID& x){return SUCCEEDED(CoCreateGuid(&x));}
bool owner_sd(LocalSd& sd,FWP_BYTE_BLOB& b){
 HANDLE t=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&t))return false;
 DWORD size=0;GetTokenInformation(t,TokenUser,nullptr,0,&size);if(!size||size>4096){CloseHandle(t);return false;}
 std::vector<UINT8> v(size);bool ok=GetTokenInformation(t,TokenUser,v.data(),size,&size)!=FALSE;CloseHandle(t);
 LPWSTR text=nullptr;if(!ok||!ConvertSidToStringSidW(((TOKEN_USER*)v.data())->User.Sid,&text))return false;
 std::wstring s=L"O:SYG:SYD:P(A;;0x1;;;";s+=text;s+=L")";LocalFree(text);ULONG n=0;
 if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(s.c_str(),SDDL_REVISION_1,&sd.p,&n))return false;
 b={n,(UINT8*)sd.p};return true;
}
bool drop_for(HANDLE e,const FWP_BYTE_BLOB* app,UINT64 filter,const Peer& p,UINT16 port,UINT16 remotePort,UINT8 protocol,FILETIME start){
 FWPM_NET_EVENT_ENUM_TEMPLATE0 t{};t.startTime=start;GetSystemTimeAsFileTime(&t.endTime);
 FWPM_FILTER_CONDITION0 f=condition(FWPM_CONDITION_ALE_APP_ID,FWP_MATCH_EQUAL,FWP_BYTE_BLOB_TYPE);
 f.conditionValue.byteBlob=const_cast<FWP_BYTE_BLOB*>(app);t.numFilterConditions=1;t.filterCondition=&f;
 HANDLE h=nullptr;if(FwpmNetEventCreateEnumHandle0(e,&t,&h)!=ERROR_SUCCESS||!h)return false;
 bool hit=false,good=true,done=false;
 constexpr UINT32 need=FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET|FWPM_NET_EVENT_FLAG_IP_VERSION_SET|FWPM_NET_EVENT_FLAG_APP_ID_SET|
 FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET|FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET|FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET|FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET;
 for(unsigned round=0;round<8&&!done&&good;++round){FWPM_NET_EVENT0** es=nullptr;UINT32 n=0;
  DWORD d=FwpmNetEventEnum0(e,h,128,&es,&n);good=d==ERROR_SUCCESS&&n<=128&&(!n||es);
  if(good)for(UINT32 j=0;j<n;++j){auto* x=es[j];if(!x||x->type!=FWPM_NET_EVENT_TYPE_CLASSIFY_DROP||!x->classifyDrop)continue;
   auto& z=x->header;if(x->classifyDrop->filterId==filter&&(z.flags&need)==need&&z.ipVersion==FWP_IP_VERSION_V4&&
    z.ipProtocol==protocol&&z.localAddrV4==p.host&&z.remoteAddrV4==p.remote&&z.localPort==port&&z.remotePort==remotePort&&equal_blob(&z.appId,app))hit=true;}
  if(es)FwpmFreeMemory0((void**)&es);done=n<128;
 }
 return FwpmNetEventDestroyEnumHandle0(e,h)==ERROR_SUCCESS&&good&&done&&hit;
}
struct FixturePolicy {
 OwnedInputs i{};Blob app;LocalSd owner,acl;FWP_BYTE_BLOB ownerBlob{};Engine resident,lease;
 UINT16 weight=0;UINT64 inboundFilter=0;bool created=false;FWP_V4_ADDR_AND_MASK cidr{};
 bool setup(Peer& a){
  wchar_t file[32768]{};DWORD n=GetModuleFileNameW(nullptr,file,32768);if(!n||n>=32768)return false;
  if(FwpmGetAppIdFromFileName0(file,&app.p)||!app.p||!owner_sd(owner,ownerBlob)||
     !ConvertStringSecurityDescriptorToSecurityDescriptorW(L"O:BAG:BAD:P(A;;GA;;;SY)(A;;GA;;;BA)",SDDL_REVISION_1,&acl.p,nullptr))return false;
  i.appId=app.p;i.ownerSd=&ownerBlob;i.objectAcl=acl.p;
  i.s={a.luid,a.index,GetCurrentThreadCompartmentId(),a.host,a.host&(0xffffffffu<<(32-a.prefix)),0xffffffffu<<(32-a.prefix),{51080,51081,51082}};
  if(!guid(i.sublayer))return false;for(unsigned x=0;x<4;++x)if(!guid(i.guard[x])||!guid(i.lease[x]))return false;
  if(!valid_inputs(i)||resident.open(false)||!sub_absent(resident.h,i.sublayer)||!guards_absent(resident.h,i)||!leases_absent(resident.h,i))return false;
  // Actual event collection is required. Do not silently enable or change the global engine option.
  FWP_VALUE0* collect=nullptr;DWORD e=FwpmEngineGetOption0(resident.h,FWPM_ENGINE_COLLECT_NET_EVENTS,&collect);
  bool on=e==ERROR_SUCCESS&&collect&&collect->type==FWP_UINT32&&collect->uint32!=0;if(collect)FwpmFreeMemory0((void**)&collect);if(!on)return false;
  auto g=guards(i);{Transaction t(resident.h);if(!t.begin())return false;
    FWPM_SUBLAYER0 sub{};sub.subLayerKey=i.sublayer;sub.displayData.name=const_cast<wchar_t*>(brokerName);sub.flags=FWPM_SUBLAYER_FLAG_PERSISTENT;sub.weight=0x8000;
    if(FwpmSubLayerAdd0(resident.h,&sub,i.objectAcl))return false;
    for(auto& d:g)if(!add(resident.h,i,d))return false;
    if(!t.commit())return false;created=true;}
  if(!sub_readback(resident.h,i,weight,true)||!all_exact(resident.h,i,g)||!leases_absent(resident.h,i))return false;
  ScopedFilter f;if(FwpmFilterGetByKey0(resident.h,&i.guard[0],&f.f)||!f.f)return false;inboundFilter=f.f->filterId;
  cidr={i.s.network,i.s.mask};if(lease.open(true))return false;auto ds=permits(i,cidr);if(ds.size()!=4)return false;
  {Transaction t(lease.h);if(!t.begin())return false;for(auto& d:ds)if(!add(lease.h,i,d))return false;if(!t.commit())return false;}
  return all_exact(lease.h,i,ds)&&all_exact(resident.h,i,g)&&sub_readback(resident.h,i,weight,false);
 }
 bool revoke(){auto g=guards(i);return lease.close()==ERROR_SUCCESS&&leases_absent(resident.h,i)&&all_exact(resident.h,i,g)&&sub_readback(resident.h,i,weight,false);}
 bool cleanup(){
  if(!created)return true;if(!revoke())return false;auto g=guards(i);
  {Transaction t(resident.h);if(!t.begin()||!all_exact(resident.h,i,g)||!sub_readback(resident.h,i,weight,false)||!leases_absent(resident.h,i))return false;
   for(auto& d:g)if(FwpmFilterDeleteByKey0(resident.h,&d.key))return false;
   if(FwpmSubLayerDeleteByKey0(resident.h,&i.sublayer)||!t.commit())return false;}
  Engine v;bool ok=v.open(false)==0&&guards_absent(v.h,i)&&leases_absent(v.h,i)&&sub_absent(v.h,i.sublayer);if(ok)created=false;return ok;
 }
 ~FixturePolicy(){if(created)cleanup();}
};
bool nonce_valid(const std::string& s){return s.size()==32&&s.find_first_not_of("0123456789abcdef")==std::string::npos;}
bool run_phase(Peer& a,Peer& b,const char* label,bool allowA,bool allowB,std::array<UINT16,4>& ports,FILETIME* start=nullptr){
 std::string nonce;if(!std::getline(std::cin,nonce)||!nonce_valid(nonce))return false;
 if(start)GetSystemTimeAsFileTime(start);
 Phase p(a,b,nonce);std::cout<<"READY "<<label<<std::endl;
 std::string line,command,extra;if(!std::getline(std::cin,line))return false;
 std::istringstream input(line);if(!(input>>command)||command!="CHECK")return false;
 for(auto& port:ports){unsigned v=0;if(!(input>>v)||v<1024||v>65535)return false;port=(UINT16)v;}
 if(input>>extra)return false;
 bool good=p.result(allowA,allowB,ports);std::cout<<"OBS "<<label<<" "<<(good?"PASS":"FAIL")<<std::endl;return good;
}
bool blocked(FixturePolicy& f,const Peer& p,FILETIME start,UINT16 tcpSource,UINT16 udpSource){
 for(unsigned retry=0;retry<8;++retry){if(drop_for(f.resident.h,f.i.appId,f.inboundFilter,p,tcpPort,tcpSource,IPPROTO_TCP,start)&&
 drop_for(f.resident.h,f.i.appId,f.inboundFilter,p,udpPort,udpSource,IPPROTO_UDP,start))return true;Sleep(250);}return false;
}
int run(int argc,wchar_t**argv){
 if(argc!=6||wcscmp(argv[1],L"--disposable-two-peer-fixture-only")||!is_ci())return 2;
 WSADATA w{};if(WSAStartup(MAKEWORD(2,2),&w))return 3;
 Peer a,b;
 if(!addr(argv[2],a.host)||!addr(argv[3],a.remote)||!addr(argv[4],b.arrivalHost)||!addr(argv[5],b.remote))return 4;
 a.arrivalHost=a.host;b.host=a.host;
 if(a.host==b.arrivalHost||a.remote==b.remote||!open_peer(a)||!choose_local(b)||a.index==b.index||a.luid==b.luid)return 4;
 UINT32 mask=0xffffffffu<<(32-a.prefix),net=a.host&mask;
 for(auto* p:{&a,&b})if((p->remote&mask)!=net||p->remote==net||p->remote==(net|~mask))return 4;
 std::array<UINT16,4> ports{};
 if(!run_phase(a,b,"BASELINE",true,true,ports)||!a.observedLuid||!b.observedLuid||a.observedLuid==b.observedLuid)return 5;
 std::cout<<"SAME_SCOPE_DISTINCT_ARRIVAL_LUIDS PASS"<<std::endl;
 FixturePolicy f;if(!f.setup(a))return 6;FILETIME live{},closed{};
 if(!run_phase(a,b,"LIVE",true,false,ports,&live)||!blocked(f,b,live,ports[2],ports[3]))return 7;
 std::cout<<"EXACT_CROSS_ARRIVAL_DROP_IDS PASS"<<std::endl;
 if(!f.revoke()||!run_phase(a,b,"CLOSED",false,false,ports,&closed)||!blocked(f,a,closed,ports[0],ports[1])||!blocked(f,b,closed,ports[2],ports[3]))return 8;
 std::cout<<"EXACT_CLOSED_DROP_IDS PASS"<<std::endl;
 if(!f.cleanup()||!run_phase(a,b,"RESTORED",true,true,ports))return 9;
 std::cout<<"TWO_PEER_NEW_FLOW_ACCEPTANCE PASS"<<std::endl;
 return 0;
}
}
int wmain(int argc,wchar_t**argv){return run(argc,argv);}



