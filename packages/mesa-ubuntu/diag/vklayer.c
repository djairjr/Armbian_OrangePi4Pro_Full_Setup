// generated: counts selected Vulkan entry points via vkGet{Instance,Device}ProcAddr interposition (aarch64 asm tail-call stubs)
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <vulkan/vulkan.h>
#include <vulkan/vk_layer.h>
typedef PFN_vkVoidFunction pfn;

#define N 50
static const char *names[N] = {"vkQueueSubmit","vkQueueSubmit2","vkQueuePresentKHR","vkAcquireNextImageKHR","vkWaitForFences","vkWaitSemaphores","vkGetFenceStatus","vkCmdDraw","vkCmdDrawIndexed","vkCmdDrawIndirect","vkCmdDrawIndexedIndirect","vkCmdDispatch","vkCmdDispatchIndirect","vkCmdCopyBuffer","vkCmdCopyBuffer2","vkCmdCopyBufferToImage","vkCmdCopyBufferToImage2","vkCmdCopyImage","vkCmdCopyImage2","vkCmdCopyImageToBuffer","vkCmdCopyImageToBuffer2","vkCmdBlitImage","vkCmdBlitImage2","vkCmdResolveImage","vkCmdResolveImage2","vkCmdClearColorImage","vkCmdClearDepthStencilImage","vkCmdClearAttachments","vkCmdFillBuffer","vkCmdUpdateBuffer","vkCmdPipelineBarrier","vkCmdPipelineBarrier2","vkCmdBeginRendering","vkCmdBeginRenderPass","vkCmdBeginRenderPass2","vkCmdCopyQueryPoolResults","vkCmdResetQueryPool","vkCmdWriteTimestamp","vkCmdWriteTimestamp2","vkCmdBeginQuery","vkCmdSetEvent2","vkCmdWaitEvents2","vkCreateBuffer","vkCreateImage","vkAllocateMemory","vkCreateImageView","vkCreateGraphicsPipelines","vkCreateComputePipelines","vkCreateShaderModule","vkCreateSampler"};
__attribute__((visibility("hidden"))) volatile uint64_t cnt[N]; __attribute__((visibility("hidden"))) pfn real[N];
__asm__(".text\n.type stub0,%function\nstub0:\n adrp x16, cnt+0\n add x16, x16, :lo12:cnt+0\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+0\n add x16,x16,:lo12:real+0\n ldr x16,[x16]\n br x16\n");
extern void stub0(void);
__asm__(".text\n.type stub1,%function\nstub1:\n adrp x16, cnt+8\n add x16, x16, :lo12:cnt+8\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+8\n add x16,x16,:lo12:real+8\n ldr x16,[x16]\n br x16\n");
extern void stub1(void);
__asm__(".text\n.type stub2,%function\nstub2:\n adrp x16, cnt+16\n add x16, x16, :lo12:cnt+16\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+16\n add x16,x16,:lo12:real+16\n ldr x16,[x16]\n br x16\n");
extern void stub2(void);
__asm__(".text\n.type stub3,%function\nstub3:\n adrp x16, cnt+24\n add x16, x16, :lo12:cnt+24\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+24\n add x16,x16,:lo12:real+24\n ldr x16,[x16]\n br x16\n");
extern void stub3(void);
__asm__(".text\n.type stub4,%function\nstub4:\n adrp x16, cnt+32\n add x16, x16, :lo12:cnt+32\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+32\n add x16,x16,:lo12:real+32\n ldr x16,[x16]\n br x16\n");
extern void stub4(void);
__asm__(".text\n.type stub5,%function\nstub5:\n adrp x16, cnt+40\n add x16, x16, :lo12:cnt+40\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+40\n add x16,x16,:lo12:real+40\n ldr x16,[x16]\n br x16\n");
extern void stub5(void);
__asm__(".text\n.type stub6,%function\nstub6:\n adrp x16, cnt+48\n add x16, x16, :lo12:cnt+48\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+48\n add x16,x16,:lo12:real+48\n ldr x16,[x16]\n br x16\n");
extern void stub6(void);
__asm__(".text\n.type stub7,%function\nstub7:\n adrp x16, cnt+56\n add x16, x16, :lo12:cnt+56\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+56\n add x16,x16,:lo12:real+56\n ldr x16,[x16]\n br x16\n");
extern void stub7(void);
__asm__(".text\n.type stub8,%function\nstub8:\n adrp x16, cnt+64\n add x16, x16, :lo12:cnt+64\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+64\n add x16,x16,:lo12:real+64\n ldr x16,[x16]\n br x16\n");
extern void stub8(void);
__asm__(".text\n.type stub9,%function\nstub9:\n adrp x16, cnt+72\n add x16, x16, :lo12:cnt+72\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+72\n add x16,x16,:lo12:real+72\n ldr x16,[x16]\n br x16\n");
extern void stub9(void);
__asm__(".text\n.type stub10,%function\nstub10:\n adrp x16, cnt+80\n add x16, x16, :lo12:cnt+80\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+80\n add x16,x16,:lo12:real+80\n ldr x16,[x16]\n br x16\n");
extern void stub10(void);
__asm__(".text\n.type stub11,%function\nstub11:\n adrp x16, cnt+88\n add x16, x16, :lo12:cnt+88\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+88\n add x16,x16,:lo12:real+88\n ldr x16,[x16]\n br x16\n");
extern void stub11(void);
__asm__(".text\n.type stub12,%function\nstub12:\n adrp x16, cnt+96\n add x16, x16, :lo12:cnt+96\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+96\n add x16,x16,:lo12:real+96\n ldr x16,[x16]\n br x16\n");
extern void stub12(void);
__asm__(".text\n.type stub13,%function\nstub13:\n adrp x16, cnt+104\n add x16, x16, :lo12:cnt+104\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+104\n add x16,x16,:lo12:real+104\n ldr x16,[x16]\n br x16\n");
extern void stub13(void);
__asm__(".text\n.type stub14,%function\nstub14:\n adrp x16, cnt+112\n add x16, x16, :lo12:cnt+112\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+112\n add x16,x16,:lo12:real+112\n ldr x16,[x16]\n br x16\n");
extern void stub14(void);
__asm__(".text\n.type stub15,%function\nstub15:\n adrp x16, cnt+120\n add x16, x16, :lo12:cnt+120\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+120\n add x16,x16,:lo12:real+120\n ldr x16,[x16]\n br x16\n");
extern void stub15(void);
__asm__(".text\n.type stub16,%function\nstub16:\n adrp x16, cnt+128\n add x16, x16, :lo12:cnt+128\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+128\n add x16,x16,:lo12:real+128\n ldr x16,[x16]\n br x16\n");
extern void stub16(void);
__asm__(".text\n.type stub17,%function\nstub17:\n adrp x16, cnt+136\n add x16, x16, :lo12:cnt+136\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+136\n add x16,x16,:lo12:real+136\n ldr x16,[x16]\n br x16\n");
extern void stub17(void);
__asm__(".text\n.type stub18,%function\nstub18:\n adrp x16, cnt+144\n add x16, x16, :lo12:cnt+144\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+144\n add x16,x16,:lo12:real+144\n ldr x16,[x16]\n br x16\n");
extern void stub18(void);
__asm__(".text\n.type stub19,%function\nstub19:\n adrp x16, cnt+152\n add x16, x16, :lo12:cnt+152\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+152\n add x16,x16,:lo12:real+152\n ldr x16,[x16]\n br x16\n");
extern void stub19(void);
__asm__(".text\n.type stub20,%function\nstub20:\n adrp x16, cnt+160\n add x16, x16, :lo12:cnt+160\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+160\n add x16,x16,:lo12:real+160\n ldr x16,[x16]\n br x16\n");
extern void stub20(void);
__asm__(".text\n.type stub21,%function\nstub21:\n adrp x16, cnt+168\n add x16, x16, :lo12:cnt+168\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+168\n add x16,x16,:lo12:real+168\n ldr x16,[x16]\n br x16\n");
extern void stub21(void);
__asm__(".text\n.type stub22,%function\nstub22:\n adrp x16, cnt+176\n add x16, x16, :lo12:cnt+176\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+176\n add x16,x16,:lo12:real+176\n ldr x16,[x16]\n br x16\n");
extern void stub22(void);
__asm__(".text\n.type stub23,%function\nstub23:\n adrp x16, cnt+184\n add x16, x16, :lo12:cnt+184\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+184\n add x16,x16,:lo12:real+184\n ldr x16,[x16]\n br x16\n");
extern void stub23(void);
__asm__(".text\n.type stub24,%function\nstub24:\n adrp x16, cnt+192\n add x16, x16, :lo12:cnt+192\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+192\n add x16,x16,:lo12:real+192\n ldr x16,[x16]\n br x16\n");
extern void stub24(void);
__asm__(".text\n.type stub25,%function\nstub25:\n adrp x16, cnt+200\n add x16, x16, :lo12:cnt+200\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+200\n add x16,x16,:lo12:real+200\n ldr x16,[x16]\n br x16\n");
extern void stub25(void);
__asm__(".text\n.type stub26,%function\nstub26:\n adrp x16, cnt+208\n add x16, x16, :lo12:cnt+208\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+208\n add x16,x16,:lo12:real+208\n ldr x16,[x16]\n br x16\n");
extern void stub26(void);
__asm__(".text\n.type stub27,%function\nstub27:\n adrp x16, cnt+216\n add x16, x16, :lo12:cnt+216\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+216\n add x16,x16,:lo12:real+216\n ldr x16,[x16]\n br x16\n");
extern void stub27(void);
__asm__(".text\n.type stub28,%function\nstub28:\n adrp x16, cnt+224\n add x16, x16, :lo12:cnt+224\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+224\n add x16,x16,:lo12:real+224\n ldr x16,[x16]\n br x16\n");
extern void stub28(void);
__asm__(".text\n.type stub29,%function\nstub29:\n adrp x16, cnt+232\n add x16, x16, :lo12:cnt+232\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+232\n add x16,x16,:lo12:real+232\n ldr x16,[x16]\n br x16\n");
extern void stub29(void);
__asm__(".text\n.type stub30,%function\nstub30:\n adrp x16, cnt+240\n add x16, x16, :lo12:cnt+240\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+240\n add x16,x16,:lo12:real+240\n ldr x16,[x16]\n br x16\n");
extern void stub30(void);
__asm__(".text\n.type stub31,%function\nstub31:\n adrp x16, cnt+248\n add x16, x16, :lo12:cnt+248\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+248\n add x16,x16,:lo12:real+248\n ldr x16,[x16]\n br x16\n");
extern void stub31(void);
__asm__(".text\n.type stub32,%function\nstub32:\n adrp x16, cnt+256\n add x16, x16, :lo12:cnt+256\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+256\n add x16,x16,:lo12:real+256\n ldr x16,[x16]\n br x16\n");
extern void stub32(void);
__asm__(".text\n.type stub33,%function\nstub33:\n adrp x16, cnt+264\n add x16, x16, :lo12:cnt+264\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+264\n add x16,x16,:lo12:real+264\n ldr x16,[x16]\n br x16\n");
extern void stub33(void);
__asm__(".text\n.type stub34,%function\nstub34:\n adrp x16, cnt+272\n add x16, x16, :lo12:cnt+272\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+272\n add x16,x16,:lo12:real+272\n ldr x16,[x16]\n br x16\n");
extern void stub34(void);
__asm__(".text\n.type stub35,%function\nstub35:\n adrp x16, cnt+280\n add x16, x16, :lo12:cnt+280\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+280\n add x16,x16,:lo12:real+280\n ldr x16,[x16]\n br x16\n");
extern void stub35(void);
__asm__(".text\n.type stub36,%function\nstub36:\n adrp x16, cnt+288\n add x16, x16, :lo12:cnt+288\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+288\n add x16,x16,:lo12:real+288\n ldr x16,[x16]\n br x16\n");
extern void stub36(void);
__asm__(".text\n.type stub37,%function\nstub37:\n adrp x16, cnt+296\n add x16, x16, :lo12:cnt+296\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+296\n add x16,x16,:lo12:real+296\n ldr x16,[x16]\n br x16\n");
extern void stub37(void);
__asm__(".text\n.type stub38,%function\nstub38:\n adrp x16, cnt+304\n add x16, x16, :lo12:cnt+304\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+304\n add x16,x16,:lo12:real+304\n ldr x16,[x16]\n br x16\n");
extern void stub38(void);
__asm__(".text\n.type stub39,%function\nstub39:\n adrp x16, cnt+312\n add x16, x16, :lo12:cnt+312\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+312\n add x16,x16,:lo12:real+312\n ldr x16,[x16]\n br x16\n");
extern void stub39(void);
__asm__(".text\n.type stub40,%function\nstub40:\n adrp x16, cnt+320\n add x16, x16, :lo12:cnt+320\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+320\n add x16,x16,:lo12:real+320\n ldr x16,[x16]\n br x16\n");
extern void stub40(void);
__asm__(".text\n.type stub41,%function\nstub41:\n adrp x16, cnt+328\n add x16, x16, :lo12:cnt+328\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+328\n add x16,x16,:lo12:real+328\n ldr x16,[x16]\n br x16\n");
extern void stub41(void);
__asm__(".text\n.type stub42,%function\nstub42:\n adrp x16, cnt+336\n add x16, x16, :lo12:cnt+336\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+336\n add x16,x16,:lo12:real+336\n ldr x16,[x16]\n br x16\n");
extern void stub42(void);
__asm__(".text\n.type stub43,%function\nstub43:\n adrp x16, cnt+344\n add x16, x16, :lo12:cnt+344\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+344\n add x16,x16,:lo12:real+344\n ldr x16,[x16]\n br x16\n");
extern void stub43(void);
__asm__(".text\n.type stub44,%function\nstub44:\n adrp x16, cnt+352\n add x16, x16, :lo12:cnt+352\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+352\n add x16,x16,:lo12:real+352\n ldr x16,[x16]\n br x16\n");
extern void stub44(void);
__asm__(".text\n.type stub45,%function\nstub45:\n adrp x16, cnt+360\n add x16, x16, :lo12:cnt+360\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+360\n add x16,x16,:lo12:real+360\n ldr x16,[x16]\n br x16\n");
extern void stub45(void);
__asm__(".text\n.type stub46,%function\nstub46:\n adrp x16, cnt+368\n add x16, x16, :lo12:cnt+368\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+368\n add x16,x16,:lo12:real+368\n ldr x16,[x16]\n br x16\n");
extern void stub46(void);
__asm__(".text\n.type stub47,%function\nstub47:\n adrp x16, cnt+376\n add x16, x16, :lo12:cnt+376\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+376\n add x16,x16,:lo12:real+376\n ldr x16,[x16]\n br x16\n");
extern void stub47(void);
__asm__(".text\n.type stub48,%function\nstub48:\n adrp x16, cnt+384\n add x16, x16, :lo12:cnt+384\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+384\n add x16,x16,:lo12:real+384\n ldr x16,[x16]\n br x16\n");
extern void stub48(void);
__asm__(".text\n.type stub49,%function\nstub49:\n adrp x16, cnt+392\n add x16, x16, :lo12:cnt+392\n ldr x17,[x16]\n add x17,x17,1\n str x17,[x16]\n adrp x16, real+392\n add x16,x16,:lo12:real+392\n ldr x16,[x16]\n br x16\n");
extern void stub49(void);
static pfn stubs[N] = {stub0,stub1,stub2,stub3,stub4,stub5,stub6,stub7,stub8,stub9,stub10,stub11,stub12,stub13,stub14,stub15,stub16,stub17,stub18,stub19,stub20,stub21,stub22,stub23,stub24,stub25,stub26,stub27,stub28,stub29,stub30,stub31,stub32,stub33,stub34,stub35,stub36,stub37,stub38,stub39,stub40,stub41,stub42,stub43,stub44,stub45,stub46,stub47,stub48,stub49};


static PFN_vkGetInstanceProcAddr next_gipa; static PFN_vkGetDeviceProcAddr next_gdpa; static FILE *out; static uint64_t prev[N];
static void *th(void *a){ for(;;){ sleep(1); fprintf(out,"T=%ld",(long)time(0)%100000); for(int i=0;i<N;i++){uint64_t c=cnt[i]; if(c!=prev[i]){fprintf(out," %s=%lu",names[i]+2,c-prev[i]);prev[i]=c;}} fprintf(out,"\n"); fflush(out);} return 0;}
static pfn wrap(const char *n, pfn r){ if(!r) return r; for(int i=0;i<N;i++) if(!strcmp(n,names[i])){ if(!real[i]) real[i]=r; return stubs[i]; } return r; }
static VkInstance g_inst;
static VKAPI_ATTR VkResult VKAPI_CALL l_CreateInstance(const VkInstanceCreateInfo *ci, const VkAllocationCallbacks *a, VkInstance *out_i){
  VkLayerInstanceCreateInfo *li=(VkLayerInstanceCreateInfo*)ci->pNext;
  while(li && !(li->sType==VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO && li->function==VK_LAYER_LINK_INFO)) li=(VkLayerInstanceCreateInfo*)li->pNext;
  if(!li) return VK_ERROR_INITIALIZATION_FAILED;
  next_gipa=li->u.pLayerInfo->pfnNextGetInstanceProcAddr; li->u.pLayerInfo=li->u.pLayerInfo->pNext;
  PFN_vkCreateInstance f=(PFN_vkCreateInstance)next_gipa(NULL,"vkCreateInstance");
  VkResult r=f(ci,a,out_i); g_inst=*out_i;
  if(!out){const char *p=getenv("VKSHIM_OUT"); out=fopen(p?p:"/tmp/vkshim.log","w"); pthread_t t; pthread_create(&t,0,th,0);}
  return r; }
static VKAPI_ATTR VkResult VKAPI_CALL l_CreateDevice(VkPhysicalDevice pd, const VkDeviceCreateInfo *ci, const VkAllocationCallbacks *a, VkDevice *d){
  VkLayerDeviceCreateInfo *li=(VkLayerDeviceCreateInfo*)ci->pNext;
  while(li && !(li->sType==VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO && li->function==VK_LAYER_LINK_INFO)) li=(VkLayerDeviceCreateInfo*)li->pNext;
  if(!li) return VK_ERROR_INITIALIZATION_FAILED;
  PFN_vkGetInstanceProcAddr gi=li->u.pLayerInfo->pfnNextGetInstanceProcAddr; next_gdpa=li->u.pLayerInfo->pfnNextGetDeviceProcAddr; li->u.pLayerInfo=li->u.pLayerInfo->pNext;
  PFN_vkCreateDevice f=(PFN_vkCreateDevice)gi(g_inst,"vkCreateDevice"); return f(pd,ci,a,d); }
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL l_gdpa(VkDevice d, const char *n);
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL l_gipa(VkInstance i, const char *n){
  if(!strcmp(n,"vkCreateInstance")) return (pfn)l_CreateInstance;
  if(!strcmp(n,"vkCreateDevice")) return (pfn)l_CreateDevice;
  if(!strcmp(n,"vkGetInstanceProcAddr")) return (pfn)l_gipa;
  if(!strcmp(n,"vkGetDeviceProcAddr")) return (pfn)l_gdpa;
  return wrap(n, next_gipa(i,n)); }
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL l_gdpa(VkDevice d, const char *n){
  if(!strcmp(n,"vkGetDeviceProcAddr")) return (pfn)l_gdpa;
  return wrap(n, next_gdpa(d,n)); }
__attribute__((visibility("default"))) VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *v){
  v->loaderLayerInterfaceVersion=2; v->pfnGetInstanceProcAddr=l_gipa; v->pfnGetDeviceProcAddr=l_gdpa; v->pfnGetPhysicalDeviceProcAddr=NULL; return VK_SUCCESS; }
