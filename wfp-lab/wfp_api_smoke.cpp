// GitHub-hosted disposable runner API smoke ONLY. No sockets, packet, device,
// production paths or effective-policy claims. Never run on a user PC.
#define CAMLINK_WFP_ISOLATED_REVIEW 1
#include "wfp_review.cpp"
#include <sddl.h>
#include <bcrypt.h>
#include <objbase.h>
#include <cstdio>
#include <string>
#include <array>
#include <algorithm>
#ifndef CAMLINK_FIXTURE_SHA256
#define CAMLINK_FIXTURE_SHA256 L""
#endif
namespace {
using namespace clv_wfp_review;
constexpr auto Repo=L"WhyYouSilent/camlink";
constexpr auto Ref=L"refs/heads/camlink-wfp-lab";
constexpr auto Work=L"WhyYouSilent/camlink/.github/workflows/wfp-api-smoke.yml@refs/heads/camlink-wfp-lab";
constexpr auto Root=L"C:\\CamLinkWfpLab";
constexpr auto App=L"C:\\CamLinkWfpLab\\receiver.exe";
constexpr auto Self=L"C:\\CamLinkWfpLab\\api-smoke.exe";
struct Held{HANDLE h=INVALID_HANDLE_VALUE;~Held(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}};
struct Engine{HANDLE h{};~Engine(){if(h)FwpmEngineClose0(h);}bool close(){if(!h)return true;if(FwpmEngineClose0(h)!=ERROR_SUCCESS)return false;h=nullptr;return true;}};
struct Memory{PSECURITY_DESCRIPTOR p{};~Memory(){if(p)LocalFree(p);}};
struct Blob{FWP_BYTE_BLOB* p{};~Blob(){if(p)FwpmFreeMemory0((void**)&p);}};
static std::wstring env(const wchar_t* key){wchar_t out[512]{};DWORD n=GetEnvironmentVariableW(key,out,512);return n&&n<512?std::wstring(out,n):L"";}
static bool sha40(const std::wstring&s){return s.size()==40&&std::all_of(s.begin(),s.end(),[](wchar_t c){return(c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f');});}
static bool runner_guard(){wchar_t self[1024]{};DWORD n=GetModuleFileNameW(nullptr,self,1024);auto sha=env(L"GITHUB_SHA");return n&&n<1024&&_wcsicmp(self,Self)==0&&env(L"GITHUB_ACTIONS")==L"true"&&env(L"RUNNER_ENVIRONMENT")==L"github-hosted"&&env(L"RUNNER_OS")==L"Windows"&&env(L"GITHUB_REPOSITORY")==Repo&&env(L"GITHUB_REF")==Ref&&env(L"GITHUB_WORKFLOW_REF")==Work&&env(L"GITHUB_EVENT_NAME")==L"push"&&sha40(sha)&&env(L"GITHUB_WORKFLOW_SHA")==sha;}
static bool hold_exact(Held& out,const wchar_t* path,bool directory){out.h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|(directory?FILE_FLAG_BACKUP_SEMANTICS:0),nullptr);if(out.h==INVALID_HANDLE_VALUE)return false;BY_HANDLE_FILE_INFORMATION bi{};return GetFileInformationByHandle(out.h,&bi)&&!(bi.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&!!(bi.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==directory&&(directory||bi.nNumberOfLinks==1);}
static bool hash_fixture(HANDLE h){const std::wstring expected=CAMLINK_FIXTURE_SHA256;if(expected.size()!=64)return false;LARGE_INTEGER size{};if(!GetFileSizeEx(h,&size)||size.QuadPart<=0||size.QuadPart>1024*1024)return false;BCRYPT_ALG_HANDLE alg{};BCRYPT_HASH_HANDLE hash{};struct G{BCRYPT_ALG_HANDLE&a;BCRYPT_HASH_HANDLE&h;~G(){if(h)BCryptDestroyHash(h);if(a)BCryptCloseAlgorithmProvider(a,0);}} g{alg,hash};if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;DWORD bytes=0,len=0;if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&len,sizeof(len),&bytes,0)<0||!len||len>65536)return false;std::vector<unsigned char> obj(len),data((size_t)size.QuadPart);if(!ReadFile(h,data.data(),(DWORD)data.size(),&bytes,nullptr)||bytes!=data.size()||BCryptCreateHash(alg,&hash,obj.data(),len,nullptr,0,0)<0||BCryptHashData(hash,data.data(),bytes,0)<0)return false;unsigned char digest[32]{};if(BCryptFinishHash(hash,digest,32,0)<0)return false;wchar_t hex[65]{};for(unsigned i=0;i<32;++i)swprintf_s(hex+2*i,3,L"%02x",digest[i]);return _wcsicmp(hex,expected.c_str())==0;}
static bool own_sd(Memory& owner,Memory& acl,FWP_BYTE_BLOB& blob){HANDLE token{};if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return false;DWORD n=0;GetTokenInformation(token,TokenUser,nullptr,0,&n);if(!n||n>65536){CloseHandle(token);return false;}std::vector<unsigned char> u(n);BOOL ok=GetTokenInformation(token,TokenUser,u.data(),n,&n);CloseHandle(token);if(!ok)return false;LPWSTR sid=nullptr;if(!ConvertSidToStringSidW(((TOKEN_USER*)u.data())->User.Sid,&sid))return false;wchar_t sddl[256]{};swprintf_s(sddl,L"D:P(A;;0x%08x;;;%ls)",(unsigned)FWP_ACTRL_MATCH_FILTER,sid);ULONG bytes=0;ok=ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl,SDDL_REVISION_1,&owner.p,&bytes);std::wstring a=L"D:P(A;;GA;;;SY)(A;;GA;;;";a+=sid;a+=L")";LocalFree(sid);if(!ok||!bytes||!ConvertStringSecurityDescriptorToSecurityDescriptorW(a.c_str(),SDDL_REVISION_1,&acl.p,nullptr))return false;blob.size=bytes;blob.data=(UINT8*)owner.p;return true;}
static bool open_engine(Engine& e,bool dynamic){FWPM_SESSION0 s{};s.flags=dynamic?FWPM_SESSION_FLAG_DYNAMIC:0;s.txnWaitTimeoutInMSec=2000;DWORD rc=FwpmEngineOpen0(nullptr,RPC_C_AUTHN_WINNT,nullptr,&s,&e.h);std::printf("ENGINE %s %08lx\n",dynamic?"dynamic":"durable",(unsigned long)rc);return rc==ERROR_SUCCESS&&e.h;}
static bool filter_absent(HANDLE e,const GUID& k){FWPM_FILTER0* f=nullptr;DWORD rc=FwpmFilterGetByKey0(e,&k,&f);if(f)FwpmFreeMemory0((void**)&f);return rc==FWP_E_FILTER_NOT_FOUND;}
static bool sub_absent(HANDLE e,const GUID& k){FWPM_SUBLAYER0* s=nullptr;DWORD rc=FwpmSubLayerGetByKey0(e,&k,&s);if(s)FwpmFreeMemory0((void**)&s);return rc==FWP_E_SUBLAYER_NOT_FOUND;}
static bool sub_exact(HANDLE e,const GUID& k,bool persistent){FWPM_SUBLAYER0* s=nullptr;DWORD rc=FwpmSubLayerGetByKey0(e,&k,&s);bool ok=rc==ERROR_SUCCESS&&s&&equal_guid(k,s->subLayerKey)&&!s->providerKey&&s->weight==0x100&&s->flags==(persistent?FWPM_SUBLAYER_FLAG_PERSISTENT:0u);if(s)FwpmFreeMemory0((void**)&s);return ok;}
static bool schema(HANDLE e,const Descriptor& d,unsigned id){FWPM_LAYER0* layer=nullptr;DWORD rc=FwpmLayerGetByKey0(e,&d.layer,&layer);bool ok=rc==ERROR_SUCCESS&&layer&&layer->field&&layer->numFields&&layer->numFields<=256&&equal_guid(d.layer,layer->layerKey);if(ok)for(size_t n=0;n<d.cond.size();++n){unsigned count=0;for(UINT32 j=0;j<layer->numFields;++j)if(layer->field[j].fieldKey&&equal_guid(*layer->field[j].fieldKey,d.cond[n].fieldKey))++count;std::printf("SCHEMA descriptor=%u field=%zu matches=%u\n",id,n,count);if(count!=1)ok=false;}if(layer)FwpmFreeMemory0((void**)&layer);return ok;}
static DWORD add_status(HANDLE e,const OwnedInputs&i,Descriptor& d){FWPM_FILTER0 f{};f.filterKey=d.key;f.layerKey=d.layer;f.subLayerKey=i.sublayer;f.displayData.name=const_cast<wchar_t*>(L"CamLink WFP CI inert synthetic fixture");f.flags=d.flags;f.action.type=d.action;f.weight.type=FWP_UINT64;f.weight.uint64=&d.weight;f.numFilterConditions=(UINT32)d.cond.size();f.filterCondition=d.cond.data();return FwpmFilterAdd0(e,&f,i.objectAcl,nullptr);}
static bool add_set(HANDLE e,OwnedInputs&i,std::vector<Descriptor>& ds,bool addSub,bool persistent,bool& committed){if(ds.empty()||FwpmTransactionBegin0(e,0)!=ERROR_SUCCESS)return false;bool ok=true;if(addSub){FWPM_SUBLAYER0 s{};s.subLayerKey=i.sublayer;s.displayData.name=const_cast<wchar_t*>(L"CamLink WFP CI inert synthetic fixture");s.flags=persistent?FWPM_SUBLAYER_FLAG_PERSISTENT:0;s.weight=0x100;DWORD rc=FwpmSubLayerAdd0(e,&s,i.objectAcl);std::printf("SUB_ADD %08lx\n",(unsigned long)rc);ok=rc==ERROR_SUCCESS;}for(unsigned n=0;n<ds.size()&&ok;++n){DWORD rc=add_status(e,i,ds[n]);std::printf("FILTER_ADD %u %08lx\n",n,(unsigned long)rc);ok=rc==ERROR_SUCCESS;}for(auto&d:ds)if(ok)ok=exact_readback(e,i.sublayer,d);if(!ok){FwpmTransactionAbort0(e);return false;}DWORD rc=FwpmTransactionCommit0(e);if(rc!=ERROR_SUCCESS){FwpmTransactionAbort0(e);return false;}committed=true;if(!sub_exact(e,i.sublayer,persistent||!addSub))return false;for(auto&d:ds)if(!exact_readback(e,i.sublayer,d))return false;return true;}
static bool absent_set(HANDLE e,const std::vector<Descriptor>& ds){for(auto&d:ds)if(!filter_absent(e,d.key))return false;return true;}
static bool cleanup_owned_guards(HANDLE e,OwnedInputs&i,std::vector<Descriptor>& ds){if(!sub_exact(e,i.sublayer,true))return false;for(auto&d:ds)if(!exact_readback(e,i.sublayer,d))return false;if(FwpmTransactionBegin0(e,0)!=ERROR_SUCCESS)return false;bool ok=sub_exact(e,i.sublayer,true);for(auto&d:ds)if(ok)ok=exact_readback(e,i.sublayer,d);for(auto&d:ds)if(ok)ok=FwpmFilterDeleteByKey0(e,&d.key)==ERROR_SUCCESS;if(ok)ok=FwpmSubLayerDeleteByKey0(e,&i.sublayer)==ERROR_SUCCESS;if(!ok){FwpmTransactionAbort0(e);return false;}if(FwpmTransactionCommit0(e)!=ERROR_SUCCESS){FwpmTransactionAbort0(e);return false;}return absent_set(e,ds)&&sub_absent(e,i.sublayer);}
}
int wmain(int argc,wchar_t**){
 // This guard is secondary to GitHub's scheduler check and exact reviewed workflow.
 // It is NOT a reusable production security predicate. No local execution authorized.
 if(argc!=1||!runner_guard()){std::puts("REFUSED nonapproved hosted workflow");return 2;}
 Held root,app;if(!hold_exact(root,Root,true)||!hold_exact(app,App,false)||!hash_fixture(app.h)){std::puts("REFUSED fixture identity");return 3;}
 OwnedInputs i{};i.s={0xC0FFEEull,7,1,0x0A4D0102u,0x0A4D0100u,0xFFFFFF00u,{55180,55181,55182}};
 // Interface values/address are synthetic, deliberately not the runner's NIC configuration.
 if(CoCreateGuid(&i.sublayer)!=S_OK)return 4;for(auto&k:i.guard)if(CoCreateGuid(&k)!=S_OK)return 4;for(auto&k:i.lease)if(CoCreateGuid(&k)!=S_OK)return 4;
 Memory owner,acl;FWP_BYTE_BLOB ownerBlob{};if(!own_sd(owner,acl,ownerBlob)){std::puts("OWNER SD ERROR");return 5;}i.ownerSd=&ownerBlob;i.objectAcl=acl.p;
 Blob b;DWORD appRc=FwpmGetAppIdFromFileName0(App,&b.p);if(appRc!=ERROR_SUCCESS||!b.p){std::printf("APPID ERROR %08lx\n",(unsigned long)appRc);return 6;}i.appId=b.p;
 auto gd=guards(i);FWP_V4_ADDR_AND_MASK cidr{i.s.network,i.s.mask};auto pd=permits(i,cidr);if(gd.size()!=4||pd.size()!=4)return 7;
 Engine durable,dynamic;if(!open_engine(durable,false))return 8;bool schemaOk=true;unsigned id=0;for(auto&d:gd)schemaOk=schema(durable.h,d,id++)&&schemaOk;for(auto&d:pd)schemaOk=schema(durable.h,d,id++)&&schemaOk;if(!schemaOk){std::puts("SCHEMA BLOCKED; NO FILTER ADDED");return 9;}
 if(!sub_absent(durable.h,i.sublayer)||!absent_set(durable.h,gd)||!absent_set(durable.h,pd)){std::puts("OWN KEY COLLISION; NO FILTER ADDED");return 10;}
 bool guardCommitted=false,leaseCommitted=false;bool guardOk=add_set(durable.h,i,gd,true,true,guardCommitted);bool leaseOk=false,duplicateOk=false,leaseAbsent=false,guardClean=false;
 if(guardOk&&open_engine(dynamic,true)){
  leaseOk=add_set(dynamic.h,i,pd,false,false,leaseCommitted);
  if(leaseOk&&FwpmTransactionBegin0(dynamic.h,0)==ERROR_SUCCESS){DWORD rc=add_status(dynamic.h,i,pd[0]);std::printf("DUPLICATE_ADD %08lx\n",(unsigned long)rc);DWORD abortRc=FwpmTransactionAbort0(dynamic.h);duplicateOk=rc==FWP_E_ALREADY_EXISTS&&abortRc==ERROR_SUCCESS&&exact_readback(dynamic.h,i.sublayer,pd[0]);}
 }
 bool dynamicClosed=dynamic.close();leaseAbsent=dynamicClosed&&absent_set(durable.h,pd);
 if(guardCommitted&&guardOk&&leaseAbsent)guardClean=cleanup_owned_guards(durable.h,i,gd);
 else if(!guardCommitted)guardClean=absent_set(durable.h,gd)&&sub_absent(durable.h,i.sublayer);
 bool closed=durable.close();std::printf("API_SMOKE guard=%d lease=%d duplicate=%d dynamic_absent=%d guard_cleanup=%d engine_close=%d\n",guardOk,leaseOk,duplicateOk,leaseAbsent,guardClean,closed);
 bool pass=guardOk&&leaseOk&&duplicateOk&&leaseAbsent&&guardClean&&closed;std::puts(pass?"API SMOKE PASS; NO TRAFFIC OR INGRESS PROOF":"API SMOKE FAIL; DO NOT USE FOR PRODUCTION");return pass?0:11;
}
