/* syncgap <loops> : compute (long loop, then marker store) -> barrier -> draw whose VS reads the marker.
 * Prints lit pixels: >0 means the draw saw the compute result (dependency honoured). */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 64
static PFN_vkGetDeviceProcAddr gdpa; static VkDevice dev;
static VkShaderModule mod(const char *dir, const char *name) {
  char p[512]; snprintf(p, sizeof p, "%s/%s.spv", dir, name); FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); if (fread(c, 1, n, f) != (size_t)n) exit(1); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  PFN_vkCreateShaderModule cs = (PFN_vkCreateShaderModule)gdpa(dev, "vkCreateShaderModule"); CK(cs(dev, &i, NULL, &m)); return m;
}
int main(int argc, char **argv) {
  uint32_t loops = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 0) : 1000; const char *dir = getenv("SPV") ? getenv("SPV") : "spv";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); PFN_vkGetInstanceProcAddr gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetDeviceProcAddr); I(vkGetPhysicalDeviceMemoryProperties); I(vkGetPhysicalDeviceProperties);
  uint32_t n = 8; VkPhysicalDevice pds[8]; vkEnumeratePhysicalDevices(inst, &n, pds); VkPhysicalDevice pd = pds[0];
  VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(pd, &pr); fprintf(stderr, "device: %s\n", pr.deviceName);
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi}; CK(vkCreateDevice(pd, &dci, NULL, &dev));
  gdpa = vkGetDeviceProcAddr;
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory); D(vkCreateImage); D(vkGetImageMemoryRequirements); D(vkBindImageMemory);
  D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines); D(vkCreateComputePipelines); D(vkCreateCommandPool); D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer);
  D(vkCmdBindPipeline); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass); D(vkCmdDraw); D(vkCmdCopyImageToBuffer); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkCreateFence); D(vkWaitForFences); D(vkCmdPushConstants);
  D(vkCreateDescriptorSetLayout); D(vkCreateDescriptorPool); D(vkAllocateDescriptorSets); D(vkUpdateDescriptorSets); D(vkCmdBindDescriptorSets); D(vkCmdDispatch); D(vkCmdPipelineBarrier); D(vkQueueWaitIdle);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  uint32_t host = ~0u, devl = ~0u; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) { VkMemoryPropertyFlags f = mp.memoryTypes[i].propertyFlags; if (host == ~0u && (f & 6) == 6) host = i; if (devl == ~0u && (f & 1)) devl = i; }
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 256, .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT}; VkBuffer sb; CK(vkCreateBuffer(dev, &bi, NULL, &sb));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, sb, &mr); VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = host}; VkDeviceMemory sm; CK(vkAllocateMemory(dev, &ma, NULL, &sm));
  CK(vkBindBufferMemory(dev, sb, sm, 0)); volatile uint32_t *sp; CK(vkMapMemory(dev, sm, 0, 256, 0, (void **)&sp)); sp[0] = 0;
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {W, W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
  VkImage im; CK(vkCreateImage(dev, &ii, NULL, &im)); vkGetImageMemoryRequirements(dev, im, &mr); uint32_t it = devl; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 1)) { it = i; break; }
  ma.allocationSize = mr.size; ma.memoryTypeIndex = it; VkDeviceMemory imem; CK(vkAllocateMemory(dev, &ma, NULL, &imem)); CK(vkBindImageMemory(dev, im, imem, 0));
  VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}}; VkImageView iv; CK(vkCreateImageView(dev, &vi, NULL, &iv));
  bi.size = W * W * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; VkBuffer rb; CK(vkCreateBuffer(dev, &bi, NULL, &rb)); vkGetBufferMemoryRequirements(dev, rb, &mr); ma.allocationSize = mr.size; ma.memoryTypeIndex = host;
  VkDeviceMemory rm; CK(vkAllocateMemory(dev, &ma, NULL, &rm)); CK(vkBindBufferMemory(dev, rb, rm, 0)); unsigned char *px; CK(vkMapMemory(dev, rm, 0, W * W * 4, 0, (void **)&px));
  VkAttachmentDescription ad = {.format = ii.format, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
  VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
  VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
  VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fi, NULL, &fb));
  VkDescriptorSetLayoutBinding lb = {.binding = 0, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1, .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT};
  VkDescriptorSetLayoutCreateInfo dli = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &lb}; VkDescriptorSetLayout dsl; CK(vkCreateDescriptorSetLayout(dev, &dli, NULL, &dsl));
  VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}; VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &ps}; VkDescriptorPool dp; CK(vkCreateDescriptorPool(dev, &dpi, NULL, &dp));
  VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dsl}; VkDescriptorSet ds; CK(vkAllocateDescriptorSets(dev, &dai, &ds));
  VkDescriptorBufferInfo dbi = {sb, 0, 256}; VkWriteDescriptorSet wds = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi}; vkUpdateDescriptorSets(dev, 1, &wds, 0, NULL);
  VkPushConstantRange pcr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, 4}; VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  VkComputePipelineCreateInfo cpci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod(dir, "comp"), .pName = "main"}, .layout = pl}; VkPipeline cpipe; CK(vkCreateComputePipelines(dev, NULL, 1, &cpci, NULL, &cpipe));
  VkPipelineShaderStageCreateInfo st[2] = {0}; st[0].module = mod(dir, "vert"); st[1].module = mod(dir, "frag"); st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].pName = "main"; }
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
  VkViewport vp = {0, 0, W, W, 0, 1}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
  VkPipeline gpipe; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &gpipe));
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  int var = getenv("V") ? atoi(getenv("V")) : 0;
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; CK(vkBeginCommandBuffer(cb, &bb));
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
  vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &loops); vkCmdDispatch(cb, 1, 1, 1);
  VkBufferMemoryBarrier bmb = {.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT, .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .buffer = sb, .size = VK_WHOLE_SIZE};
  if (var == 3) { CK(vkEndCommandBuffer(cb)); VkSubmitInfo s1 = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb}; CK(vkQueueSubmit(q, 1, &s1, NULL)); CK(vkQueueWaitIdle(q)); CK(vkBeginCommandBuffer(cb, &bb)); }
  else vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, var == 1 ? VK_PIPELINE_STAGE_ALL_COMMANDS_BIT : var == 4 ? (VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT) : var == 5 ? (VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT) : var == 6 ? (VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT) : var == 2 ? VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT : VK_PIPELINE_STAGE_VERTEX_SHADER_BIT, 0, 0, NULL, 1, &bmb, 0, NULL);
  VkClearValue cv = {.color = {{0, 0, 0, 1}}}; VkRenderPassBeginInfo rb2 = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  vkCmdBeginRenderPass(cb, &rb2, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gpipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, NULL); vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndRenderPass(cb);
  if (getenv("B")) { VkMemoryBarrier mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT}; vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL); }
  VkBufferImageCopy bic = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}}; vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bic); CK(vkEndCommandBuffer(cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence f; CK(vkCreateFence(dev, &fci, NULL, &f)); VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  CK(vkQueueSubmit(q, 1, &si, f)); VkResult r = vkWaitForFences(dev, 1, &f, VK_TRUE, 20ull * 1000000000ull); if (r) { printf("wait=%d\n", r); return 2; }
  unsigned lit = 0; for (int i = 0; i < W * W; i++) if (px[i * 4]) lit++;
  printf("V=%d loops=%u marker=%u lit=%u/%d %s\n", var, loops, sp[0], lit, W * W, lit ? "SEEN" : "MISSED"); return 0;
}
