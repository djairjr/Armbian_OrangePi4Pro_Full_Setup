/* costbench <dc|ri|rb> <0|1> [reps] : cost of depthClamp (dc), robustImageAccess (ri), robustBufferAccess (rb), feature off (0) against on (1), same driver */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 512
static PFN_vkGetDeviceProcAddr gdpa; static VkDevice dev; static VkPhysicalDeviceMemoryProperties mp;
static void *last_map;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
static VkShaderModule mod(const char *name) {
  FILE *f = fopen(name, "rb"); if (!f) { printf("no %s\n", name); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); if (fread(c, 1, n, f) != (size_t)n) exit(1); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  D(vkCreateShaderModule); CK(vkCreateShaderModule(dev, &i, NULL, &m)); return m;
}
static uint32_t memtype(uint32_t bits, VkMemoryPropertyFlags want) {
  for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
  printf("no memtype\n"); exit(1);
}
static VkBuffer mkbuf(VkDeviceSize sz, VkBufferUsageFlags us) {
  D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); VkBuffer b;
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz, .usage = us}; CK(vkCreateBuffer(dev, &bi, NULL, &b));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, b, &mr); VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = memtype(mr.memoryTypeBits, 6)};
  VkDeviceMemory m; CK(vkAllocateMemory(dev, &ma, NULL, &m)); CK(vkBindBufferMemory(dev, b, m, 0)); { D(vkMapMemory); CK(vkMapMemory(dev, m, 0, VK_WHOLE_SIZE, 0, &last_map)); } return b;
}
static VkImage mkimg(VkFormat f, VkImageUsageFlags us, uint32_t w) {
  D(vkCreateImage); D(vkGetImageMemoryRequirements); D(vkAllocateMemory); D(vkBindImageMemory); VkImage im;
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = f, .extent = {w, w, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = us};
  CK(vkCreateImage(dev, &ii, NULL, &im)); VkMemoryRequirements mr; vkGetImageMemoryRequirements(dev, im, &mr);
  VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = memtype(mr.memoryTypeBits, 1)};
  VkDeviceMemory m; CK(vkAllocateMemory(dev, &ma, NULL, &m)); CK(vkBindImageMemory(dev, im, m, 0)); return im;
}
static VkImageView mkview(VkImage im, VkFormat f, VkImageAspectFlags a) {
  D(vkCreateImageView); VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = f, .subresourceRange = {a, 0, 1, 0, 1}};
  VkImageView v; CK(vkCreateImageView(dev, &vi, NULL, &v)); return v;
}
int main(int argc, char **argv) {
  if (argc < 3) { printf("usage: cb dc|ri|rb 0|1 [reps]\n"); return 1; }
  const char *mode = argv[1]; int flag = atoi(argv[2]); int reps = argc > 3 ? atoi(argv[3]) : 5;
  int is_dv = !strcmp(mode, "dv"), is_pm = !strcmp(mode, "pm"), is_dc = !strcmp(mode, "dc"), is_ri = !strcmp(mode, "ri"), is_rb = !strcmp(mode, "rb");
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); PFN_vkGetInstanceProcAddr gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetDeviceProcAddr); I(vkGetPhysicalDeviceMemoryProperties);
  uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
  VkPhysicalDeviceFeatures feat = {0}; feat.depthClamp = (is_dc || is_dv) && flag; feat.fillModeNonSolid = is_pm; feat.robustBufferAccess = is_rb && flag;
  VkPhysicalDeviceImageRobustnessFeatures irf = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ROBUSTNESS_FEATURES, .robustImageAccess = is_ri && flag};
  const char *ext[] = {"VK_EXT_image_robustness"};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = is_ri ? &irf : NULL, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .pEnabledFeatures = &feat, .enabledExtensionCount = is_ri ? 1 : 0, .ppEnabledExtensionNames = ext};
  CK(vkCreateDevice(pd, &dci, NULL, &dev)); gdpa = vkGetDeviceProcAddr;
  D(vkGetDeviceQueue); D(vkCreateCommandPool); D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkCreateFence); D(vkWaitForFences);
  D(vkCmdBindPipeline); D(vkCreatePipelineLayout);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q);
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; CK(vkBeginCommandBuffer(cb, &bb));
  double work = 0; const char *unit = "";
  VkBuffer dvbuf = 0; float *dvmap = NULL;
  if (is_dc || is_pm || is_dv) {
    D(vkCmdBindIndexBuffer); D(vkCmdDrawIndexed);
    D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreateGraphicsPipelines); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass); D(vkCmdDraw);
    VkImage col = mkimg(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, W), dep = mkimg(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | (is_dv ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0), W);
    VkImageView views[2] = {mkview(col, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT), mkview(dep, VK_FORMAT_D32_SFLOAT, VK_IMAGE_ASPECT_DEPTH_BIT)};
    VkAttachmentDescription ad[2] = {
      {.format = VK_FORMAT_R8G8B8A8_UNORM, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},
      {.format = VK_FORMAT_D32_SFLOAT, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = is_dv ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .finalLayout = is_dv ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}};
    VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, dr = {1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar, .pDepthStencilAttachment = &dr};
    VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 2, .pAttachments = ad, .subpassCount = 1, .pSubpasses = &sd}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
    VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 2, .pAttachments = views, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fi, NULL, &fb));
    VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
    VkPipelineShaderStageCreateInfo st[2] = {0}; VkShaderStageFlagBits fl[2] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT}; st[0].module = mod(is_dv ? "dv.vert.spv" : is_pm ? "pm.vert.spv" : "dc.vert.spv"); st[1].module = mod((is_pm || is_dv) ? "pm.frag.spv" : "dc.frag.spv");
    for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = fl[i]; st[i].pName = "main"; }
    VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport vp = {0, 0, W, W, is_dv ? 0.25f : 0.0f, is_dv ? 0.75f : 1.0f}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .depthClampEnable = ((is_dc || is_dv) && flag) ? VK_TRUE : VK_FALSE, .polygonMode = (is_pm && flag / 100) ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL, .cullMode = is_pm ? ((flag / 10) % 10 == 1 ? VK_CULL_MODE_FRONT_BIT : (flag / 10) % 10 == 2 ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE) : VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
    VkPipelineDepthStencilStateCreateInfo ds = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = is_dc || is_dv, .depthWriteEnable = is_dc || is_dv, .depthCompareOp = is_dv ? VK_COMPARE_OP_ALWAYS : VK_COMPARE_OP_LESS_OR_EQUAL, .maxDepthBounds = 1};
    VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
    VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pDepthStencilState = &ds, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
    VkPipeline pipe; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe));
    VkClearValue cv[2] = {{.color = {{0, 0, 0, 1}}}, {.depthStencil = {1.0f, 0}}};
    VkRenderPassBeginInfo rb2 = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 2, .pClearValues = cv};
    vkCmdBeginRenderPass(cb, &rb2, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    if (is_dv) { vkCmdDraw(cb, 6, 1, 0, 0); work = 1; unit = "draw"; }
    else if (is_dc) { vkCmdDraw(cb, 6, 41, 0, 0); work = 41.0 * W * W / 1e6; unit = "Mpix covered/s"; }
    else {
      const int NT = 262144, REP = 20; int indexed = flag % 10;
      if (indexed) { VkBuffer ib = mkbuf((VkDeviceSize)NT * 12, VK_BUFFER_USAGE_INDEX_BUFFER_BIT); uint32_t *ix = last_map; for (int i = 0; i < NT * 3; i++) ix[i] = i; vkCmdBindIndexBuffer(cb, ib, 0, VK_INDEX_TYPE_UINT32); }
      for (int i = 0; i < REP; i++) { if (indexed) vkCmdDrawIndexed(cb, NT * 3, 1, 0, 0, 0); else vkCmdDraw(cb, NT * 3, 1, 0, 0); }
      work = (double)NT * REP / 1e6; unit = "Mtri/s";
    }
    vkCmdEndRenderPass(cb);
    if (is_dv) {
      D(vkCmdCopyImageToBuffer); dvbuf = mkbuf(W * W * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT); dvmap = last_map;
      VkBufferImageCopy bc = {.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}};
      vkCmdCopyImageToBuffer(cb, dep, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dvbuf, 1, &bc);
    }
  } else {
    D(vkCreateDescriptorSetLayout); D(vkCreateDescriptorPool); D(vkAllocateDescriptorSets); D(vkUpdateDescriptorSets); D(vkCreateComputePipelines);
    D(vkCmdBindDescriptorSets); D(vkCmdDispatch); D(vkCmdPipelineBarrier);
    VkImage im = mkimg(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT, 1024); VkImageView iv = mkview(im, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
    VkBuffer bf = mkbuf(16u << 20, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    VkDescriptorSetLayoutBinding lb[2] = {{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT}, {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT}};
    VkDescriptorSetLayoutCreateInfo dli = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = lb}; VkDescriptorSetLayout dl; CK(vkCreateDescriptorSetLayout(dev, &dli, NULL, &dl));
    VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &dl}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
    VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}};
    VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 2, .pPoolSizes = ps}; VkDescriptorPool dp; CK(vkCreateDescriptorPool(dev, &dpi, NULL, &dp));
    VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = dp, .descriptorSetCount = 1, .pSetLayouts = &dl}; VkDescriptorSet ds; CK(vkAllocateDescriptorSets(dev, &dai, &ds));
    VkDescriptorImageInfo dii = {.imageView = iv, .imageLayout = VK_IMAGE_LAYOUT_GENERAL}; VkDescriptorBufferInfo dbi = {bf, 0, VK_WHOLE_SIZE};
    VkWriteDescriptorSet wr[2] = {{.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &dii},
      {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = ds, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .pBufferInfo = &dbi}};
    vkUpdateDescriptorSets(dev, 2, wr, 0, NULL);
    VkComputePipelineCreateInfo cpci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = mod(is_ri ? "ri.comp.spv" : "rb.comp.spv"), .pName = "main"}, .layout = pl};
    VkPipeline pipe; CK(vkCreateComputePipelines(dev, NULL, 1, &cpci, NULL, &pipe));
    VkImageMemoryBarrier ib = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .newLayout = VK_IMAGE_LAYOUT_GENERAL, .srcQueueFamilyIndex = ~0u, .dstQueueFamilyIndex = ~0u, .image = im, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &ib);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
    int groups = 4096, disp = 20; for (int i = 0; i < disp; i++) vkCmdDispatch(cb, groups, 1, 1);
    work = (double)groups * 64 * disp * (is_ri ? 64 : 16 * 4) / 1e6; unit = is_ri ? "Mimage loads/s" : "Mvec4 load+store pairs/s";
  }
  CK(vkEndCommandBuffer(cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  for (int rep = 0; rep < reps; rep++) { VkFence f; CK(vkCreateFence(dev, &fci, NULL, &f)); double t0 = now(); CK(vkQueueSubmit(q, 1, &si, f)); VkResult r = vkWaitForFences(dev, 1, &f, VK_TRUE, 120ull * 1000000000ull); double t1 = now();
    if (r) { printf("wait=%d\n", r); return 2; } printf("%s=%d rep%d %.1f ms (%.1f %s)\n", mode, flag, rep, t1 - t0, work / (t1 - t0) * 1000.0, unit); }
  if (is_dv) printf("depth at centre = %.4f (clamp to viewport [0.25,0.75] would give 0.7500; z=2.0 sent)\n", dvmap[(W / 2) * W + W / 2]);
  return 0;
}
