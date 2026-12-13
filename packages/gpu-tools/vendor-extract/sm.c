#define VK_NO_PROTOTYPES
/* Minimal compute runner: sm <shader.spv> <elem_bytes>. Buffer of 128 elements, the first 64 are the input
 * (value i+1, for float16 the half 1.0+i/8), the shader writes elements 64..127. Prints the whole buffer. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dlfcn.h>
#include <vulkan/vulkan.h>
static PFN_vkAllocateCommandBuffers vkAllocateCommandBuffers;
static PFN_vkAllocateDescriptorSets vkAllocateDescriptorSets;
static PFN_vkAllocateMemory vkAllocateMemory;
static PFN_vkBeginCommandBuffer vkBeginCommandBuffer;
static PFN_vkBindBufferMemory vkBindBufferMemory;
static PFN_vkCmdBindDescriptorSets vkCmdBindDescriptorSets;
static PFN_vkCmdBindPipeline vkCmdBindPipeline;
static PFN_vkCmdDispatch vkCmdDispatch;
static PFN_vkCmdPushConstants vkCmdPushConstants;
static PFN_vkCreateBuffer vkCreateBuffer;
static PFN_vkCreateCommandPool vkCreateCommandPool;
static PFN_vkCreateComputePipelines vkCreateComputePipelines;
static PFN_vkCreateDescriptorPool vkCreateDescriptorPool;
static PFN_vkCreateDescriptorSetLayout vkCreateDescriptorSetLayout;
static PFN_vkCreateDevice vkCreateDevice;
static PFN_vkCreatePipelineLayout vkCreatePipelineLayout;
static PFN_vkCreateShaderModule vkCreateShaderModule;
static PFN_vkEndCommandBuffer vkEndCommandBuffer;
static PFN_vkEnumeratePhysicalDevices vkEnumeratePhysicalDevices;
static PFN_vkGetBufferMemoryRequirements vkGetBufferMemoryRequirements;
static PFN_vkGetDeviceQueue vkGetDeviceQueue;
static PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2;
static PFN_vkGetPhysicalDeviceMemoryProperties vkGetPhysicalDeviceMemoryProperties;
static PFN_vkMapMemory vkMapMemory;
static PFN_vkQueueSubmit vkQueueSubmit;
static PFN_vkQueueWaitIdle vkQueueWaitIdle;
static PFN_vkUpdateDescriptorSets vkUpdateDescriptorSets;
static PFN_vkCreateInstance vkCreateInstance;

#define CK(x) do { VkResult r_ = (x); if (r_) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
static uint16_t f2h(float f) { /* exact for the small values used */
   union { float f; uint32_t u; } v = { f }; int e = ((v.u >> 23) & 255) - 127 + 15; uint32_t m = (v.u >> 13) & 0x3ff;
   return (v.u >> 31) << 15 | e << 10 | m; }
int main(int argc, char **argv) {
   unsigned eb = atoi(argv[2]); FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
   uint32_t *code = malloc(n); fread(code, 1, n, f); fclose(f);
   void *lib = dlopen("libvulkan.so.1", RTLD_NOW); PFN_vkGetInstanceProcAddr gipa = dlsym(lib, "vkGetInstanceProcAddr");
   vkCreateInstance = (PFN_vkCreateInstance)gipa(0, "vkCreateInstance");
   VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO, 0, "sm", 1, "sm", 1, VK_API_VERSION_1_2 };
   VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, 0, 0, &ai };
   VkInstance inst; CK(vkCreateInstance(&ici, 0, &inst));
   vkAllocateCommandBuffers = (PFN_vkAllocateCommandBuffers)gipa(inst, "vkAllocateCommandBuffers");
   vkAllocateDescriptorSets = (PFN_vkAllocateDescriptorSets)gipa(inst, "vkAllocateDescriptorSets");
   vkAllocateMemory = (PFN_vkAllocateMemory)gipa(inst, "vkAllocateMemory");
   vkBeginCommandBuffer = (PFN_vkBeginCommandBuffer)gipa(inst, "vkBeginCommandBuffer");
   vkBindBufferMemory = (PFN_vkBindBufferMemory)gipa(inst, "vkBindBufferMemory");
   vkCmdBindDescriptorSets = (PFN_vkCmdBindDescriptorSets)gipa(inst, "vkCmdBindDescriptorSets");
   vkCmdBindPipeline = (PFN_vkCmdBindPipeline)gipa(inst, "vkCmdBindPipeline");
   vkCmdDispatch = (PFN_vkCmdDispatch)gipa(inst, "vkCmdDispatch");
   vkCmdPushConstants = (PFN_vkCmdPushConstants)gipa(inst, "vkCmdPushConstants");
   vkCreateBuffer = (PFN_vkCreateBuffer)gipa(inst, "vkCreateBuffer");
   vkCreateCommandPool = (PFN_vkCreateCommandPool)gipa(inst, "vkCreateCommandPool");
   vkCreateComputePipelines = (PFN_vkCreateComputePipelines)gipa(inst, "vkCreateComputePipelines");
   vkCreateDescriptorPool = (PFN_vkCreateDescriptorPool)gipa(inst, "vkCreateDescriptorPool");
   vkCreateDescriptorSetLayout = (PFN_vkCreateDescriptorSetLayout)gipa(inst, "vkCreateDescriptorSetLayout");
   vkCreateDevice = (PFN_vkCreateDevice)gipa(inst, "vkCreateDevice");
   vkCreatePipelineLayout = (PFN_vkCreatePipelineLayout)gipa(inst, "vkCreatePipelineLayout");
   vkCreateShaderModule = (PFN_vkCreateShaderModule)gipa(inst, "vkCreateShaderModule");
   vkEndCommandBuffer = (PFN_vkEndCommandBuffer)gipa(inst, "vkEndCommandBuffer");
   vkEnumeratePhysicalDevices = (PFN_vkEnumeratePhysicalDevices)gipa(inst, "vkEnumeratePhysicalDevices");
   vkGetBufferMemoryRequirements = (PFN_vkGetBufferMemoryRequirements)gipa(inst, "vkGetBufferMemoryRequirements");
   vkGetDeviceQueue = (PFN_vkGetDeviceQueue)gipa(inst, "vkGetDeviceQueue");
   vkGetPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2)gipa(inst, "vkGetPhysicalDeviceFeatures2");
   vkGetPhysicalDeviceMemoryProperties = (PFN_vkGetPhysicalDeviceMemoryProperties)gipa(inst, "vkGetPhysicalDeviceMemoryProperties");
   vkMapMemory = (PFN_vkMapMemory)gipa(inst, "vkMapMemory");
   vkQueueSubmit = (PFN_vkQueueSubmit)gipa(inst, "vkQueueSubmit");
   vkQueueWaitIdle = (PFN_vkQueueWaitIdle)gipa(inst, "vkQueueWaitIdle");
   vkUpdateDescriptorSets = (PFN_vkUpdateDescriptorSets)gipa(inst, "vkUpdateDescriptorSets");
   uint32_t np = 1; VkPhysicalDevice pd; CK(vkEnumeratePhysicalDevices(inst, &np, &pd));
   VkPhysicalDevice8BitStorageFeatures s8 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES };
   VkPhysicalDevice16BitStorageFeatures s16 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES, &s8 };
   VkPhysicalDeviceShaderFloat16Int8Features fi = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES, &s16 };
   VkPhysicalDeviceFeatures2 pf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &fi };
   vkGetPhysicalDeviceFeatures2(pd, &pf);
   printf("shaderInt16=%u shaderInt8=%u shaderFloat16=%u st16=%u st8=%u\n", pf.features.shaderInt16, fi.shaderInt8,
          fi.shaderFloat16, s16.storageBuffer16BitAccess, s8.storageBuffer8BitAccess);
   float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 0, 0, 0, 1, &pr };
   VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &pf, 0, 1, &qi };
   VkDevice dev; CK(vkCreateDevice(pd, &di, 0, &dev)); VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q);
   VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, 0, 0, 128 * eb, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT };
   VkBuffer buf; CK(vkCreateBuffer(dev, &bi, 0, &buf)); VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, buf, &mr);
   VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp); uint32_t mt = 0;
   for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) &&
      (mp.memoryTypes[i].propertyFlags & 6) == 6) { mt = i; break; }
   VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, mt }; VkDeviceMemory mem;
   CK(vkAllocateMemory(dev, &ma, 0, &mem)); CK(vkBindBufferMemory(dev, buf, mem, 0));
   uint8_t *p; CK(vkMapMemory(dev, mem, 0, VK_WHOLE_SIZE, 0, (void **)&p)); memset(p, 0, 128 * eb);
   for (int i = 0; i < 64; i++) { if (eb == 2 && strstr(argv[1], "f16")) ((uint16_t *)p)[i] = f2h(1.0f + i / 8.0f);
      else if (eb == 2) ((int16_t *)p)[i] = i + 1; else p[i] = i + 1; }
   VkShaderModuleCreateInfo smi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, 0, 0, n, code }; VkShaderModule sm; CK(vkCreateShaderModule(dev, &smi, 0, &sm));
   VkDescriptorSetLayoutBinding lb = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT };
   VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, 0, 0, 1, &lb }; VkDescriptorSetLayout dl; CK(vkCreateDescriptorSetLayout(dev, &dli, 0, &dl));
   VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 4 };
   VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, 0, 0, 1, &dl, 1, &pcr }; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, 0, &pl));
   VkComputePipelineCreateInfo cpi = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, 0, 0, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main" }, pl };
   VkPipeline pipe; CK(vkCreateComputePipelines(dev, 0, 1, &cpi, 0, &pipe));
   VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, 0, 0, 1, 1, &ps };
   VkDescriptorPool dp; CK(vkCreateDescriptorPool(dev, &dpi, 0, &dp)); VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, 0, dp, 1, &dl }; VkDescriptorSet ds; CK(vkAllocateDescriptorSets(dev, &dai, &ds));
   VkDescriptorBufferInfo dbi = { buf, 0, VK_WHOLE_SIZE }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0, &dbi }; vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
   VkCommandPoolCreateInfo cpci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpci, 0, &cp));
   VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, cp, 0, 1 }; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cai, &cb));
   VkCommandBufferBeginInfo bgi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; CK(vkBeginCommandBuffer(cb, &bgi));
   vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0);
   { uint32_t pc = 0x3c004000u; /* k0 = 2.0, k1 = 1.0 (float16) */ vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &pc); }
   vkCmdDispatch(cb, 2, 1, 1); CK(vkEndCommandBuffer(cb));
   VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO, 0, 0, 0, 0, 1, &cb }; CK(vkQueueSubmit(q, 1, &si, 0)); CK(vkQueueWaitIdle(q));
   for (int i = 64; i < 128; i++) { if (eb == 2 && strstr(argv[1], "f16")) printf("%04x ", ((uint16_t *)p)[i]);
      else if (eb == 2) printf("%d ", ((int16_t *)p)[i]); else printf("%d ", ((int8_t *)p)[i]); if (i % 16 == 15) printf("\n"); }
   printf("DONE\n"); return 0; }
