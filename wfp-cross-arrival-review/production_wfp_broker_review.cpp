// SOURCE ONLY. No entry point; authority gate deliberately always false.
#if defined(CAMLINK_WFP_PRODUCTION_BROKER_REVIEW)
#include <winsock2.h>
#include <windows.h>
#include <fwpmu.h>
#include <vector>
#include <cstring>
#include <utility>
#include <memory>
#include <array>
#include <mutex>
namespace clv_wfp_production_review {
struct Scope {UINT64 luid; UINT32 index,compartment,hostAddress,network,mask; UINT16 ports[3];};
struct OwnedInputs {GUID sublayer; GUID guard[4]; GUID lease[4]; FWP_BYTE_BLOB* appId; FWP_BYTE_BLOB* ownerSd; PSECURITY_DESCRIPTOR objectAcl; Scope s;};
struct Descriptor {GUID key, layer; UINT32 flags; FWP_ACTION_TYPE action; UINT64 weight; std::vector<FWPM_FILTER_CONDITION0> cond;};
static FWPM_FILTER_CONDITION0 condition(GUID k,FWP_MATCH_TYPE m,FWP_DATA_TYPE t){FWPM_FILTER_CONDITION0 c{};c.fieldKey=k;c.matchType=m;c.conditionValue.type=t;return c;}
static void blob(Descriptor& d,GUID k,FWP_DATA_TYPE t,FWP_BYTE_BLOB* b){auto c=condition(k,FWP_MATCH_EQUAL,t);if(t==FWP_SECURITY_DESCRIPTOR_TYPE)c.conditionValue.sd=b;else c.conditionValue.byteBlob=b;d.cond.push_back(c);}
static void u32(Descriptor& d,GUID k,UINT32 v,FWP_MATCH_TYPE m=FWP_MATCH_EQUAL){auto c=condition(k,m,FWP_UINT32);c.conditionValue.uint32=v;d.cond.push_back(c);}
static void u64(Descriptor& d,GUID k,UINT64* v){auto c=condition(k,FWP_MATCH_EQUAL,FWP_UINT64);c.conditionValue.uint64=v;d.cond.push_back(c);}
static void u16(Descriptor& d,GUID k,UINT16 v){auto c=condition(k,FWP_MATCH_EQUAL,FWP_UINT16);c.conditionValue.uint16=v;d.cond.push_back(c);}
static void u8(Descriptor& d,GUID k,UINT8 v){auto c=condition(k,FWP_MATCH_EQUAL,FWP_UINT8);c.conditionValue.uint8=v;d.cond.push_back(c);}
static Descriptor base(const OwnedInputs& i,GUID key,GUID layer,bool permit){Descriptor d{key,layer,permit?0u:FWPM_FILTER_FLAG_PERSISTENT,static_cast<FWP_ACTION_TYPE>(permit?FWP_ACTION_PERMIT:FWP_ACTION_BLOCK),permit?1000ull:10ull,{}};blob(d,FWPM_CONDITION_ALE_APP_ID,FWP_BYTE_BLOB_TYPE,i.appId);return d;}
static std::vector<Descriptor> guards(const OwnedInputs& i){return {base(i,i.guard[0],FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4,false),base(i,i.guard[1],FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V6,false),base(i,i.guard[2],FWPM_LAYER_ALE_AUTH_CONNECT_V4,false),base(i,i.guard[3],FWPM_LAYER_ALE_AUTH_CONNECT_V6,false)};}
// Caller retains Scope and CIDR unchanged; pointers stay live through readback.
static std::vector<Descriptor> permits(OwnedInputs& i,FWP_V4_ADDR_AND_MASK& cidr){if(cidr.addr!=i.s.network||cidr.mask!=i.s.mask)return {};std::vector<Descriptor> ds;for(unsigned n=0;n<4;++n){bool in=n<3;auto d=base(i,i.lease[n],in?FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4:FWPM_LAYER_ALE_AUTH_CONNECT_V4,true);blob(d,FWPM_CONDITION_ALE_USER_ID,FWP_SECURITY_DESCRIPTOR_TYPE,i.ownerSd);u32(d,FWPM_CONDITION_IP_LOCAL_ADDRESS,i.s.hostAddress);u32(d,FWPM_CONDITION_COMPARTMENT_ID,i.s.compartment);auto c=condition(FWPM_CONDITION_IP_REMOTE_ADDRESS,FWP_MATCH_EQUAL,FWP_V4_ADDR_MASK);c.conditionValue.v4AddrMask=&cidr;d.cond.push_back(c);u8(d,FWPM_CONDITION_IP_PROTOCOL,static_cast<UINT8>(n<2?IPPROTO_TCP:IPPROTO_UDP));u16(d,FWPM_CONDITION_IP_LOCAL_PORT,i.s.ports[n<3?n:2]);u64(d,in?FWPM_CONDITION_IP_ARRIVAL_INTERFACE:FWPM_CONDITION_IP_NEXTHOP_INTERFACE,&i.s.luid);u32(d,in?FWPM_CONDITION_ARRIVAL_INTERFACE_INDEX:FWPM_CONDITION_NEXTHOP_INTERFACE_INDEX,i.s.index);UINT32 denied=FWP_CONDITION_FLAG_IS_REAUTHORIZE|FWP_CONDITION_FLAG_IS_RAW_ENDPOINT;if(in)denied|=FWP_CONDITION_FLAG_IS_LOOPBACK;else denied|=FWP_CONDITION_FLAG_IS_CONNECTION_REDIRECTED|FWP_CONDITION_FLAG_IS_PROXY_CONNECTION;u32(d,FWPM_CONDITION_FLAGS,denied,FWP_MATCH_FLAGS_NONE_SET);ds.push_back(std::move(d));}return ds;}
static bool equal_guid(const GUID& a,const GUID& b){return !!InlineIsEqualGUID(a,b);}
static bool equal_blob(const FWP_BYTE_BLOB* a,const FWP_BYTE_BLOB* b){return a&&b&&a->size==b->size&&a->size&&a->data&&b->data&&!memcmp(a->data,b->data,a->size);}
static bool same_condition(const FWPM_FILTER_CONDITION0& a,const FWPM_FILTER_CONDITION0& b){if(!equal_guid(a.fieldKey,b.fieldKey)||a.matchType!=b.matchType||a.conditionValue.type!=b.conditionValue.type)return false;const auto& x=a.conditionValue;const auto& y=b.conditionValue;switch(x.type){case FWP_UINT8:return x.uint8==y.uint8;case FWP_UINT16:return x.uint16==y.uint16;case FWP_UINT32:return x.uint32==y.uint32;case FWP_UINT64:return x.uint64&&y.uint64&&*x.uint64==*y.uint64;case FWP_BYTE_BLOB_TYPE:return equal_blob(x.byteBlob,y.byteBlob);case FWP_SECURITY_DESCRIPTOR_TYPE:return equal_blob(x.sd,y.sd);case FWP_V4_ADDR_MASK:return x.v4AddrMask&&y.v4AddrMask&&x.v4AddrMask->addr==y.v4AddrMask->addr&&x.v4AddrMask->mask==y.v4AddrMask->mask;default:return false;}}
static bool exact_readback(HANDLE e,const GUID& sub,Descriptor& d){FWPM_FILTER0* f=nullptr;if(FwpmFilterGetByKey0(e,&d.key,&f)!=ERROR_SUCCESS||!f)return false;bool ok=equal_guid(f->filterKey,d.key)&&equal_guid(f->layerKey,d.layer)&&equal_guid(f->subLayerKey,sub)&&!f->providerKey&&(f->flags&~FWPM_FILTER_FLAG_INDEXED)==d.flags&&f->action.type==d.action&&f->weight.type==FWP_UINT64&&f->weight.uint64&&*f->weight.uint64==d.weight&&f->effectiveWeight.type==FWP_UINT64&&f->effectiveWeight.uint64&&*f->effectiveWeight.uint64==d.weight&&f->numFilterConditions==d.cond.size()&&f->filterCondition&&f->rawContext==0&&f->providerData.size==0&&!f->reserved&&f->filterId!=0&&f->displayData.name&&!wcscmp(f->displayData.name,L"CamLink protected ingress guard")&&(!f->displayData.description||!*f->displayData.description);std::vector<bool> used(d.cond.size());if(ok)for(UINT32 n=0;n<f->numFilterConditions;++n){bool hit=false;for(size_t j=0;j<d.cond.size();++j)if(!used[j]&&same_condition(f->filterCondition[n],d.cond[j])){hit=used[j]=true;break;}if(!hit){ok=false;break;}}FwpmFreeMemory0((void**)&f);return ok;}
static bool add(HANDLE e,const OwnedInputs& i,Descriptor& d){FWPM_FILTER0 f{};f.filterKey=d.key;f.layerKey=d.layer;f.subLayerKey=i.sublayer;f.displayData.name=const_cast<wchar_t*>(L"CamLink protected ingress guard");f.flags=d.flags;f.action.type=d.action;f.weight.type=FWP_UINT64;f.weight.uint64=&d.weight;f.numFilterConditions=(UINT32)d.cond.size();f.filterCondition=d.cond.data();return FwpmFilterAdd0(e,&f,i.objectAcl,nullptr)==ERROR_SUCCESS;}
// REAL BFE API implementation, unreachable without independently minted current
// effective-policy authority. Structural/API fixture success is not authority.
struct Engine {
 HANDLE h=nullptr;
 Engine()=default;Engine(const Engine&)=delete;Engine& operator=(const Engine&)=delete;
 ~Engine(){if(h)FwpmEngineClose0(h);}
 DWORD open(bool dynamic){if(h)return ERROR_INVALID_STATE;FWPM_SESSION0 session{};session.flags=dynamic?FWPM_SESSION_FLAG_DYNAMIC:0;session.txnWaitTimeoutInMSec=1000;return FwpmEngineOpen0(nullptr,RPC_C_AUTHN_WINNT,nullptr,&session,&h);}
 DWORD close(){if(!h)return ERROR_SUCCESS;DWORD d=FwpmEngineClose0(h);if(!d)h=nullptr;return d;}
};
struct Transaction {
 HANDLE h;bool active=false;
 explicit Transaction(HANDLE e):h(e){}
 ~Transaction(){if(active)FwpmTransactionAbort0(h);}
 bool begin(){if(active)return false;DWORD d=FwpmTransactionBegin0(h,0);active=d==ERROR_SUCCESS;return active;}
 bool commit(){if(!active)return false;DWORD d=FwpmTransactionCommit0(h);if(!d)active=false;return d==ERROR_SUCCESS;}
};
struct ScopedFilter {FWPM_FILTER0* f=nullptr;~ScopedFilter(){if(f)FwpmFreeMemory0(reinterpret_cast<void**>(&f));}};
struct ScopedSubLayer {FWPM_SUBLAYER0* s=nullptr;~ScopedSubLayer(){if(s)FwpmFreeMemory0(reinterpret_cast<void**>(&s));}};
struct ScopedSecurity {PSECURITY_DESCRIPTOR p=nullptr;~ScopedSecurity(){if(p)FwpmFreeMemory0(reinterpret_cast<void**>(&p));}};
static constexpr wchar_t brokerName[]=L"CamLink protected ingress guard";
static bool same_sd(PSECURITY_DESCRIPTOR actual,PSECURITY_DESCRIPTOR expected){
 if(!actual||!expected||!IsValidSecurityDescriptor(actual)||!IsValidSecurityDescriptor(expected))return false;
 PSID ao=nullptr,eo=nullptr,ag=nullptr,eg=nullptr;BOOL d=FALSE;
 if(!GetSecurityDescriptorOwner(actual,&ao,&d)||!GetSecurityDescriptorOwner(expected,&eo,&d)||!ao||!eo||!EqualSid(ao,eo))return false;
 if(!GetSecurityDescriptorGroup(actual,&ag,&d)||!GetSecurityDescriptorGroup(expected,&eg,&d)||(ag==nullptr)!=(eg==nullptr)||(ag&& !EqualSid(ag,eg)))return false;
 BOOL ap=FALSE,ep=FALSE;PACL aa=nullptr,ea=nullptr;
 if(!GetSecurityDescriptorDacl(actual,&ap,&aa,&d)||!GetSecurityDescriptorDacl(expected,&ep,&ea,&d)||!ap||!ep||!aa||!ea||!IsValidAcl(aa)||!IsValidAcl(ea))return false;
 SECURITY_DESCRIPTOR_CONTROL ac{},ec{};DWORD ar=0,er=0;
 if(!GetSecurityDescriptorControl(actual,&ac,&ar)||!GetSecurityDescriptorControl(expected,&ec,&er)||((ac^ec)&SE_DACL_PROTECTED))return false;
 return aa->AclSize==ea->AclSize&&!memcmp(aa,ea,aa->AclSize);
}
static bool filter_acl(HANDLE e,const GUID& key,PSECURITY_DESCRIPTOR expected){
 ScopedSecurity sec;DWORD d=FwpmFilterGetSecurityInfoByKey0(e,&key,OWNER_SECURITY_INFORMATION|GROUP_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,nullptr,nullptr,nullptr,nullptr,&sec.p);
 return d==ERROR_SUCCESS&&same_sd(sec.p,expected);
}
static bool sub_acl(HANDLE e,const GUID& key,PSECURITY_DESCRIPTOR expected){
 ScopedSecurity sec;DWORD d=FwpmSubLayerGetSecurityInfoByKey0(e,&key,OWNER_SECURITY_INFORMATION|GROUP_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,nullptr,nullptr,nullptr,nullptr,&sec.p);
 return d==ERROR_SUCCESS&&same_sd(sec.p,expected);
}
static bool sub_readback(HANDLE e,const OwnedInputs& i,UINT16& assigned,bool first){
 ScopedSubLayer x;if(FwpmSubLayerGetByKey0(e,&i.sublayer,&x.s)||!x.s)return false;auto& b=*x.s;
 if(!equal_guid(b.subLayerKey,i.sublayer)||b.providerKey||b.flags!=FWPM_SUBLAYER_FLAG_PERSISTENT||b.providerData.size!=0||!b.displayData.name||wcscmp(b.displayData.name,brokerName)||(b.displayData.description&&*b.displayData.description)||!sub_acl(e,i.sublayer,i.objectAcl))return false;
 if(first){assigned=b.weight;return assigned!=0;}return assigned==b.weight;
}
static bool filter_absent(HANDLE e,const GUID& key){ScopedFilter f;DWORD d=FwpmFilterGetByKey0(e,&key,&f.f);return d==FWP_E_FILTER_NOT_FOUND&&!f.f;}
static bool sub_absent(HANDLE e,const GUID& key){ScopedSubLayer x;DWORD d=FwpmSubLayerGetByKey0(e,&key,&x.s);return d==FWP_E_SUBLAYER_NOT_FOUND&&!x.s;}
static bool all_exact(HANDLE e,const OwnedInputs& i,std::vector<Descriptor>& ds){
 if(ds.size()!=4)return false;
 for(auto& d:ds)if(!exact_readback(e,i.sublayer,d)||!filter_acl(e,d.key,i.objectAcl))return false;return true;
}
static bool leases_absent(HANDLE e,const OwnedInputs& i){for(const GUID& g:i.lease)if(!filter_absent(e,g))return false;return true;}
static bool guards_absent(HANDLE e,const OwnedInputs& i){for(const GUID& g:i.guard)if(!filter_absent(e,g))return false;return true;}

// Trusted future authority must own held image/AppID/SD/ACL lifetimes, exact
// signed owner/receiver/parent process and route, independent actual policy
// arbitration and effective two-interface/reauth proof. No public constructor
// or mint exists today. Current API/shape-only fixture cannot create it.
static bool valid_scope(const Scope& s){
 if(!s.luid||!s.index||!s.compartment||s.ports[0]!=51080||s.ports[1]!=51081||s.ports[2]!=51082)return false;
 unsigned prefix=0;UINT32 m=s.mask;while(m&0x80000000u){++prefix;m<<=1;}if(m||prefix<16||prefix>30)return false;
 auto private4=[](UINT32 ip){return (ip&0xff000000u)==0x0a000000u||(ip&0xfff00000u)==0xac100000u||(ip&0xffff0000u)==0xc0a80000u;};
 return (s.network&s.mask)==s.network&&(s.hostAddress&s.mask)==s.network&&s.hostAddress!=s.network&&s.hostAddress!=(s.network|~s.mask)&&private4(s.network)&&private4(s.network|~s.mask);
}
static bool valid_inputs(const OwnedInputs& i){
 if(!valid_scope(i.s)||!i.appId||!i.appId->data||i.appId->size<2||i.appId->size>65536||!i.ownerSd||!i.ownerSd->data||i.ownerSd->size<20||i.ownerSd->size>65536||
 !IsValidSecurityDescriptor(i.ownerSd->data)||!i.objectAcl||!IsValidSecurityDescriptor(i.objectAcl))return false;
 SECURITY_DESCRIPTOR_CONTROL c{};DWORD rev=0;
 if(!GetSecurityDescriptorControl(i.objectAcl,&c,&rev)||!(c&SE_SELF_RELATIVE)||!(c&SE_DACL_PROTECTED))return false;
 if(GetSecurityDescriptorLength(i.ownerSd->data)!=i.ownerSd->size||GetSecurityDescriptorLength(i.objectAcl)>65536)return false;
 std::array<GUID,9> keys{};keys[0]=i.sublayer;for(unsigned n=0;n<4;n++){keys[n+1]=i.guard[n];keys[n+5]=i.lease[n];}
 const GUID nil{};for(unsigned n=0;n<keys.size();n++){if(equal_guid(keys[n],nil))return false;for(unsigned j=0;j<n;j++)if(equal_guid(keys[n],keys[j]))return false;}
 return true;
}
class OwnedInputStorage {
 std::vector<UINT8> app_,owner_,acl_;
 FWP_BYTE_BLOB appBlob_{},ownerBlob_{};
 OwnedInputs value_{};
public:
 explicit OwnedInputStorage(const OwnedInputs& source){
  if(!valid_inputs(source))return;
  app_.assign(source.appId->data,source.appId->data+source.appId->size);
  owner_.assign(source.ownerSd->data,source.ownerSd->data+source.ownerSd->size);
  auto acl=static_cast<const UINT8*>(source.objectAcl);acl_.assign(acl,acl+GetSecurityDescriptorLength(source.objectAcl));
  value_=source;appBlob_.size=static_cast<UINT32>(app_.size());appBlob_.data=app_.data();
  ownerBlob_.size=static_cast<UINT32>(owner_.size());ownerBlob_.data=owner_.data();
  value_.appId=&appBlob_;value_.ownerSd=&ownerBlob_;value_.objectAcl=acl_.data();
 }
 OwnedInputStorage(const OwnedInputStorage&)=delete;OwnedInputStorage& operator=(const OwnedInputStorage&)=delete;
 OwnedInputs& view(){return value_;}
};
// Independent candidate arbitration inventory, not effective traffic proof.
// FWPM_FILTER_ENUM_TEMPLATE0 actionMask=0xffffffff includes all actions;
// OVERLAPPING with the exact APP_ID includes matching generic/app filters.
// One explicit READ_ONLY transaction yields a consistent snapshot; access/read
// coverage and actual two-NIC classification remain separate proof obligations.
struct FilterEnumeration {
 HANDLE engine,handle=nullptr;
 explicit FilterEnumeration(HANDLE e):engine(e){}
 ~FilterEnumeration(){if(handle)FwpmFilterDestroyEnumHandle0(engine,handle);}
 bool close(){if(!handle)return true;DWORD d=FwpmFilterDestroyEnumHandle0(engine,handle);if(!d)handle=nullptr;return d==ERROR_SUCCESS;}
};
static bool own_filter_key(const OwnedInputs& i,const GUID& key){
 for(const GUID& g:i.guard)if(equal_guid(g,key))return true;
 for(const GUID& g:i.lease)if(equal_guid(g,key))return true;return false;
}
static bool foreign_action_candidate(const FWPM_FILTER0& f){
 if(f.flags&FWPM_FILTER_FLAG_DISABLED)return true;
 // External blocks remain in force; never remove/override them.
 if(f.action.type==FWP_ACTION_BLOCK)return true;
 // A hard foreign permit or unknown callout/redirect/terminating action can
 // override/reclassify. Reject it, do not claim arbitration in that policy.
 if(f.flags&FWPM_FILTER_FLAG_CLEAR_ACTION_RIGHT)return false;
 if(f.action.type==FWP_ACTION_PERMIT||f.action.type==FWP_ACTION_CONTINUE)return !(f.flags&FWPM_FILTER_FLAG_HAS_PROVIDER_CONTEXT);
 return false;
}
static bool layer_overlap_candidate(HANDLE e,const OwnedInputs& i,const GUID& layer){
 FWPM_FILTER_CONDITION0 app=condition(FWPM_CONDITION_ALE_APP_ID,FWP_MATCH_EQUAL,FWP_BYTE_BLOB_TYPE);app.conditionValue.byteBlob=i.appId;
 FWPM_FILTER_ENUM_TEMPLATE0 t{};t.layerKey=layer;t.enumType=FWP_FILTER_ENUM_OVERLAPPING;t.numFilterConditions=1;t.filterCondition=&app;t.actionMask=0xffffffffu;
 FilterEnumeration enumeration(e);if(FwpmFilterCreateEnumHandle0(e,&t,&enumeration.handle)!=ERROR_SUCCESS||!enumeration.handle)return false;
 constexpr UINT32 page=128,limit=4096;UINT32 total=0;bool exhausted=false,ok=true;
 for(unsigned round=0;round<=limit/page&&ok;++round){
  FWPM_FILTER0** entries=nullptr;UINT32 count=0;DWORD d=FwpmFilterEnum0(e,enumeration.handle,page,&entries,&count);
  if(d!=ERROR_SUCCESS||count>page||(count&&!entries)||count>limit-total)ok=false;
  if(ok){total+=count;for(UINT32 n=0;n<count;++n){const FWPM_FILTER0* f=entries[n];if(!f||!equal_guid(f->layerKey,layer)||(!own_filter_key(i,f->filterKey)&&!foreign_action_candidate(*f))){ok=false;break;}}}
  if(entries)FwpmFreeMemory0(reinterpret_cast<void**>(&entries));
  if(!ok)break;if(count<page){exhausted=true;break;}
 }
 return enumeration.close()&&ok&&exhausted;
}
static bool foreign_policy_candidate(HANDLE e,const OwnedInputs& i){
 // The four guard ALE layers plus connect redirect layers. Unsupported
 // enumeration, access denial, unknown action or bounded overflow denies.
 const GUID layers[]={FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4,FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V6,
  FWPM_LAYER_ALE_AUTH_CONNECT_V4,FWPM_LAYER_ALE_AUTH_CONNECT_V6,
  FWPM_LAYER_ALE_CONNECT_REDIRECT_V4,FWPM_LAYER_ALE_CONNECT_REDIRECT_V6};
 if(FwpmTransactionBegin0(e,FWPM_TXN_READ_ONLY)!=ERROR_SUCCESS)return false;bool good=true;
 for(const GUID& layer:layers)if(!layer_overlap_candidate(e,i,layer)){good=false;break;}
 DWORD end=good?FwpmTransactionCommit0(e):FwpmTransactionAbort0(e);
 if(good&&end!=ERROR_SUCCESS){FwpmTransactionAbort0(e);return false;}return good&&end==ERROR_SUCCESS;
}

class IndependentEffectivePolicyProof {
public:
 virtual ~IndependentEffectivePolicyProof()=default;
 virtual bool revalidate_current_exact_owner_route_and_effective_policy(const OwnedInputs&)=0;
};
class VerifiedBrokerAuthority final {
 OwnedInputStorage storage_;OwnedInputs& inputs_;
 std::shared_ptr<IndependentEffectivePolicyProof> effective_;
 // Actual future mint must additionally keep all pointed-to data and held
 // image/process identities alive. No current factory/accessor can construct.
 VerifiedBrokerAuthority(const OwnedInputs& i,std::shared_ptr<IndependentEffectivePolicyProof> p):storage_(i),inputs_(storage_.view()),effective_(std::move(p)){}
 friend class ProductionDynamicLease;
 friend class PersistentGuardPreparation;
 bool current(){return valid_inputs(inputs_)&&effective_&&effective_->revalidate_current_exact_owner_route_and_effective_policy(inputs_);}
public:
 ~VerifiedBrokerAuthority()=default;
 VerifiedBrokerAuthority(const VerifiedBrokerAuthority&)=delete;
 VerifiedBrokerAuthority& operator=(const VerifiedBrokerAuthority&)=delete;
};
// Explicit durable guard preparation is a separate high consent, never a
// side-effect of opening a media session. No reachable consent mint today.
class PersistentGuardConsent final {
 const VerifiedBrokerAuthority* exact_;
 explicit PersistentGuardConsent(const VerifiedBrokerAuthority* a):exact_(a){}
 friend class PersistentGuardPreparation;
};
enum class GuardPreparationResult { NotAttempted,AlreadyExact,CreatedExact,PreservedUnconfirmed };
class PersistentGuardPreparation {
public:
 static GuardPreparationResult prepare(VerifiedBrokerAuthority& authority,const PersistentGuardConsent& consent){
  using R=GuardPreparationResult;
  if(consent.exact_!=&authority||!authority.current())return R::NotAttempted;
  auto& i=authority.inputs_;Engine e;if(e.open(false)!=ERROR_SUCCESS)return R::NotAttempted;auto g=guards(i);UINT16 assigned=0;
  bool existing=sub_readback(e.h,i,assigned,true);
  if(existing)return all_exact(e.h,i,g)&&leases_absent(e.h,i)&&foreign_policy_candidate(e.h,i)&&authority.current()?R::AlreadyExact:R::PreservedUnconfirmed;
  // Unknown or partial resident state: never overwrite and never adopt.
  if(!sub_absent(e.h,i.sublayer)||!guards_absent(e.h,i)||!leases_absent(e.h,i)||!foreign_policy_candidate(e.h,i))return R::PreservedUnconfirmed;
  bool committed=false;
  {
   Transaction t(e.h);if(!t.begin())return R::NotAttempted;
   FWPM_SUBLAYER0 sub{};sub.subLayerKey=i.sublayer;sub.displayData.name=const_cast<wchar_t*>(brokerName);
   sub.flags=FWPM_SUBLAYER_FLAG_PERSISTENT;sub.weight=0x8000;
   bool good=FwpmSubLayerAdd0(e.h,&sub,i.objectAcl)==ERROR_SUCCESS&&sub_readback(e.h,i,assigned,true);
   for(auto& d:g)if(good)good=add(e.h,i,d);
   if(good&&all_exact(e.h,i,g)&&sub_readback(e.h,i,assigned,false)&&leases_absent(e.h,i))committed=t.commit();
  } // Abort guard transaction before independent absent/readback check.
  if(!committed)return sub_absent(e.h,i.sublayer)&&guards_absent(e.h,i)&&leases_absent(e.h,i)?R::NotAttempted:R::PreservedUnconfirmed;
  // No automatic persistent guard deletion on failure/uncertainty.
  return all_exact(e.h,i,g)&&sub_readback(e.h,i,assigned,false)&&leases_absent(e.h,i)&&foreign_policy_candidate(e.h,i)&&authority.current()?R::CreatedExact:R::PreservedUnconfirmed;
 }
};
// Owns exactly one dynamic BFE session; lease filters disappear on engine
// close. Persistent app-only guards remain even if parent/child dies.
enum class LeaseOpenResult { NotAttempted,RejectedVerifiedClosed,ExactLive,PreservedUnconfirmed };
class ProductionDynamicLease {
 std::shared_ptr<VerifiedBrokerAuthority> authority_;
 Engine resident_,dynamic_;
 FWP_V4_ADDR_AND_MASK cidr_{};
 UINT16 assignedWeight_=0;
 bool opened_=false,uncertain_=false;mutable std::mutex gate_;
 explicit ProductionDynamicLease(std::shared_ptr<VerifiedBrokerAuthority> a):authority_(std::move(a)){}
 bool exact_live(){
  if(!authority_||!authority_->current()||!opened_||!resident_.h||!dynamic_.h)return false;
  auto& i=authority_->inputs_;auto g=guards(i);auto p=permits(i,cidr_);
  return sub_readback(resident_.h,i,assignedWeight_,false)&&all_exact(resident_.h,i,g)&&all_exact(dynamic_.h,i,p)&&foreign_policy_candidate(resident_.h,i)&&authority_->current();
 }
public:
 ProductionDynamicLease(const ProductionDynamicLease&)=delete;ProductionDynamicLease& operator=(const ProductionDynamicLease&)=delete;
 ~ProductionDynamicLease(){if(opened_)revoke();}
 static std::unique_ptr<ProductionDynamicLease> open(std::shared_ptr<VerifiedBrokerAuthority> a,LeaseOpenResult& result){
  using R=LeaseOpenResult;result=R::NotAttempted;
  if(!a||!a->current())return {};
  auto session=std::unique_ptr<ProductionDynamicLease>(new ProductionDynamicLease(std::move(a)));
  auto& i=session->authority_->inputs_;auto g=guards(i);
  if(session->resident_.open(false)!=ERROR_SUCCESS)return {};
  if(!sub_readback(session->resident_.h,i,session->assignedWeight_,true)||
     !all_exact(session->resident_.h,i,g)||!leases_absent(session->resident_.h,i)||!foreign_policy_candidate(session->resident_.h,i)||!session->authority_->current()){
   result=R::PreservedUnconfirmed;session->uncertain_=true;return session;
  }
  if(session->dynamic_.open(true)!=ERROR_SUCCESS)return {};
  session->cidr_.addr=i.s.network;session->cidr_.mask=i.s.mask;auto p=permits(i,session->cidr_);
  bool committed=false;
  {
   Transaction tx(session->dynamic_.h);bool good=p.size()==4&&tx.begin();
   for(auto& d:p)if(good)good=add(session->dynamic_.h,i,d);
   if(good&&all_exact(session->dynamic_.h,i,p)&&all_exact(session->dynamic_.h,i,g)&&sub_readback(session->dynamic_.h,i,session->assignedWeight_,false))committed=tx.commit();
  } // Abort partial transaction before closing dynamic session.
  if(!committed){bool closed=session->revoke();result=closed?R::RejectedVerifiedClosed:R::PreservedUnconfirmed;return closed?nullptr:std::move(session);}
  session->opened_=true;
  if(!session->exact_live()){bool closed=session->revoke();result=closed?R::RejectedVerifiedClosed:R::PreservedUnconfirmed;return closed?nullptr:std::move(session);}
  result=R::ExactLive;return session;
 } bool revalidate(){std::lock_guard<std::mutex> hold(gate_);if(!exact_live()){revoke_locked();return false;}return true;}
 bool revoke(){std::lock_guard<std::mutex> hold(gate_);return revoke_locked();}
private:
 bool revoke_locked(){
  if(!authority_)return false;
  auto& i=authority_->inputs_;bool closed=dynamic_.close()==ERROR_SUCCESS;opened_=false;
  Engine verify;bool absent=verify.open(false)==ERROR_SUCCESS&&leases_absent(verify.h,i);
  auto g=guards(i);bool guardStill=verify.h&&sub_readback(verify.h,i,assignedWeight_,false)&&all_exact(verify.h,i,g);
  uncertain_=!closed||!absent||!guardStill;return !uncertain_;
 }
public:
 bool unconfirmed() const {std::lock_guard<std::mutex> hold(gate_);return uncertain_;}
};
// No exported entry, UI, IPC dispatch, or authority mint in this source.
// Windows filter shape/readback alone cannot establish effective traffic proof.
}
#endif