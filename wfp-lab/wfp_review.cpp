// SOURCE ONLY. No entry point; authority gate deliberately always false.
#if defined(CAMLINK_WFP_ISOLATED_REVIEW)
#include <winsock2.h>
#include <windows.h>
#include <fwpmu.h>
#include <vector>
#include <cstring>
#include <utility>
namespace clv_wfp_review {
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
static bool exact_readback(HANDLE e,const GUID& sub,Descriptor& d){FWPM_FILTER0* f=nullptr;if(FwpmFilterGetByKey0(e,&d.key,&f)!=ERROR_SUCCESS||!f)return false;bool ok=equal_guid(f->filterKey,d.key)&&equal_guid(f->layerKey,d.layer)&&equal_guid(f->subLayerKey,sub)&&!f->providerKey&&f->flags==d.flags&&f->action.type==d.action&&f->weight.type==FWP_UINT64&&f->weight.uint64&&*f->weight.uint64==d.weight&&f->numFilterConditions==d.cond.size();std::vector<bool> used(d.cond.size());if(ok)for(UINT32 n=0;n<f->numFilterConditions;++n){bool hit=false;for(size_t j=0;j<d.cond.size();++j)if(!used[j]&&same_condition(f->filterCondition[n],d.cond[j])){hit=used[j]=true;break;}if(!hit){ok=false;break;}}FwpmFreeMemory0((void**)&f);return ok;}
static bool add(HANDLE e,const OwnedInputs& i,Descriptor& d){FWPM_FILTER0 f{};f.filterKey=d.key;f.layerKey=d.layer;f.subLayerKey=i.sublayer;f.displayData.name=const_cast<wchar_t*>(L"CamLink isolated guard review");f.flags=d.flags;f.action.type=d.action;f.weight.type=FWP_UINT64;f.weight.uint64=&d.weight;f.numFilterConditions=(UINT32)d.cond.size();f.filterCondition=d.cond.data();return FwpmFilterAdd0(e,&f,i.objectAcl,nullptr)==ERROR_SUCCESS;}
// Explicitly blocked: signed held path/app ID, verified exact owner ACL, sublayer readback,
// policy arbitration/epoch, exclusive ports, physical arrival, mDNS proof and isolation acceptance absent.
static bool authority_and_effective_policy_unimplemented(){return false;}
static bool add_transaction(HANDLE e,const OwnedInputs& i,std::vector<Descriptor>& ds,bool createSublayer){if(ds.size()!=4||!authority_and_effective_policy_unimplemented())return false;if(FwpmTransactionBegin0(e,0)!=ERROR_SUCCESS)return false;bool ok=true;if(createSublayer){FWPM_SUBLAYER0 sub{};sub.subLayerKey=i.sublayer;sub.displayData.name=const_cast<wchar_t*>(L"CamLink isolated guard review");sub.flags=FWPM_SUBLAYER_FLAG_PERSISTENT;sub.weight=0x100;ok=FwpmSubLayerAdd0(e,&sub,i.objectAcl)==ERROR_SUCCESS;}for(auto& d:ds)if(ok)ok=add(e,i,d);for(auto& d:ds)if(ok)ok=exact_readback(e,i.sublayer,d);if(!ok){FwpmTransactionAbort0(e);return false;}if(FwpmTransactionCommit0(e)!=ERROR_SUCCESS){FwpmTransactionAbort0(e);return false;}for(auto& d:ds)if(!exact_readback(e,i.sublayer,d))return false;return true;}
// Future high broker: separate non-dynamic engine for durable guards; read exact ACL/guards,
// open dynamic FWPM_SESSION_FLAG_DYNAMIC for scoped permits, keep until stop and withdraw,
// close on failure, preserve guard on uncertainty. No implemented mint/entrypoint.
}
#endif
