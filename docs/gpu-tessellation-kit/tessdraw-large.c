/* tess <mode TRI|QUAD|DISK|ISO> <spacing equal|odd|even> <fill|line> o0 o1 o2 o3 i0 i1 out.ppm  (spv dir in $SPV, default ./spv) */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 256
static VKAPI_ATTR VkBool32 VKAPI_CALL dbg_cb(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT type, const VkDebugUtilsMessengerCallbackDataEXT *d, void *u) {
  printf("MESSENGER sev=0x%x: %s\n", (unsigned)sev, d->pMessage); return VK_FALSE; }
static PFN_vkGetInstanceProcAddr gipa; static VkDevice dev; static PFN_vkGetDeviceProcAddr gdpa;
static VkShaderModule mod(const char *dir, const char *name) {
  char p[512]; snprintf(p, sizeof p, "%s/%s.spv", dir, name); FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); fread(c, 1, n, f); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  PFN_vkCreateShaderModule cs = (PFN_vkCreateShaderModule)gdpa(dev, "vkCreateShaderModule"); CK(cs(dev, &i, NULL, &m)); return m;
}
int main(int argc, char **argv) {
  if (argc < 4) { puts("usage: tess2 DRAW|INDEXED|INDIRECT|INDEXED_INDIRECT instances out.ppm"); return 1; }
  const char *mode = argv[1]; uint32_t ninst = atoi(argv[2]); const char *out = argv[3]; float pc[6] = {0};
  uint32_t zc = getenv("ZC") ? atoi(getenv("ZC")) : 12, zi = getenv("ZI") ? atoi(getenv("ZI")) : ninst;
  const char *dir = getenv("SPV") ? getenv("SPV") : "spv";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  /* DBG=1: install a VK_EXT_debug_utils messenger that prints what the driver reports to the application. */
  const char *dbg_ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai};
  if (getenv("DBG")) { ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &dbg_ext; }
  VkInstance inst; CK(ci(&ici, NULL, &inst));
  if (getenv("DBG")) {
    PFN_vkCreateDebugUtilsMessengerEXT cm = (PFN_vkCreateDebugUtilsMessengerEXT)gipa(inst, "vkCreateDebugUtilsMessengerEXT");
    VkDebugUtilsMessengerCreateInfoEXT mi = {.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
      .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
      .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
      .pfnUserCallback = dbg_cb};
    VkDebugUtilsMessengerEXT m; CK(cm(inst, &mi, NULL, &m));
  }
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetDeviceProcAddr); I(vkGetPhysicalDeviceMemoryProperties); I(vkGetPhysicalDeviceProperties); I(vkGetPhysicalDeviceFeatures);
  uint32_t n = 8; VkPhysicalDevice pds[8]; vkEnumeratePhysicalDevices(inst, &n, pds); int pick = getenv("DEV") ? atoi(getenv("DEV")) : 0; VkPhysicalDevice pd = pds[pick];
  VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(pd, &pr); fprintf(stderr, "device: %s\n", pr.deviceName);
  VkPhysicalDeviceFeatures have; vkGetPhysicalDeviceFeatures(pd, &have); if (!have.tessellationShader) { printf("NO_TESSELLATION %s\n", pr.deviceName); return 3; }
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
  VkPhysicalDeviceFeatures feat = {.tessellationShader = VK_TRUE, .fillModeNonSolid = VK_TRUE, .multiDrawIndirect = have.multiDrawIndirect, .drawIndirectFirstInstance = have.drawIndirectFirstInstance};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .pEnabledFeatures = &feat}; CK(vkCreateDevice(pd, &dci, NULL, &dev));
  gdpa = vkGetDeviceProcAddr;
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory); D(vkCreateImage); D(vkGetImageMemoryRequirements); D(vkBindImageMemory);
  D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines); D(vkCreateCommandPool); D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer);
  D(vkCmdBindPipeline); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass); D(vkCmdBindVertexBuffers); D(vkCmdDraw); D(vkCmdCopyImageToBuffer); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkCreateFence); D(vkWaitForFences); D(vkCmdPushConstants); D(vkCmdDrawIndexed); D(vkCmdDrawIndirect); D(vkCmdDrawIndexedIndirect); D(vkCmdBindIndexBuffer); D(vkCmdPipelineBarrier);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  uint32_t host = ~0u, devl = ~0u; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) { VkMemoryPropertyFlags f = mp.memoryTypes[i].propertyFlags; if (host == ~0u && (f & 6) == 6) host = i; if (devl == ~0u && (f & 1)) devl = i; }
  /* 4 patches (3 vertices each) in the cells of a 2x2 grid of the unit square [-1,1]; 3 dummy vertices first */
  float vdata[2 * 15] = {0};
  { const float cx[4] = {-0.5f, 0.5f, -0.5f, 0.5f}, cy[4] = {-0.5f, -0.5f, 0.5f, 0.5f};
    for (int k = 0; k < 4; k++) { float *v = vdata + 6 + k * 6; v[0] = cx[k]; v[1] = cy[k] - 0.4f; v[2] = cx[k] + 0.4f; v[3] = cy[k] + 0.3f; v[4] = cx[k] - 0.4f; v[5] = cy[k] + 0.3f; } }
  int indexed = !strcmp(mode, "INDEXED") || !strcmp(mode, "INDEXED_INDIRECT"); int indirect = !strcmp(mode, "INDIRECT") || !strcmp(mode, "INDEXED_INDIRECT");
  int nv = 3; (void)nv;
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 8 << 20, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT}; VkBuffer vb; CK(vkCreateBuffer(dev, &bi, NULL, &vb));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, vb, &mr); VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = host}; VkDeviceMemory vm; CK(vkAllocateMemory(dev, &ma, NULL, &vm));
  CK(vkBindBufferMemory(dev, vb, vm, 0)); void *p; CK(vkMapMemory(dev, vm, 0, 8 << 20, 0, &p)); memcpy(p, vdata, sizeof vdata);
  uint32_t G = getenv("G") ? atoi(getenv("G")) : 0, SPLIT = getenv("SPLIT") ? atoi(getenv("SPLIT")) : 1;
  if (G) { /* G small triangles on a grid, patch k at vertex 3 + 3k, in the lower left quadrant of the framebuffer */
    float *v = (float *)((char *)p + 4096); uint32_t side = 1; while (side * side < G) side++;
    float cell = 0.9f / side;
    for (uint32_t k = 0; k < G; k++) { float x0 = -0.95f + (k % side) * cell, y0 = -0.95f + (k / side) * cell; /* p = pos*0.5-0.5 */
      float pts[6] = {x0 + 0.1f * cell, y0 + 0.9f * cell, x0 + 0.9f * cell, y0 + 0.9f * cell, x0 + 0.5f * cell, y0 + 0.1f * cell};
      for (int j = 0; j < 6; j++) v[k * 6 + j] = (pts[j] + 0.5f) * 2.0f; } }
  /* offset 128: indices (u32) for 4 patches in REVERSE order (indexed with vertexOffset 3: index i -> vertex 3 + i), offset 192: indirect commands */
  { uint32_t *ix = (uint32_t *)((char *)p + 128); const int ord[4] = {3, 2, 1, 0}; for (int k = 0; k < 4; k++) for (int j = 0; j < 3; j++) ix[k * 3 + j] = ord[k] * 3 + j;
    uint32_t *ic = (uint32_t *)((char *)p + 192);
    if (indexed) { ic[0] = zc; ic[1] = zi; ic[2] = 0; ic[3] = 3; ic[4] = 0; } else { ic[0] = zc; ic[1] = zi; ic[2] = getenv("IFV") ? atoi(getenv("IFV")) : 3; ic[3] = 0; } }
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {W, W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
  VkImage im; CK(vkCreateImage(dev, &ii, NULL, &im)); vkGetImageMemoryRequirements(dev, im, &mr); uint32_t it = devl; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 1)) { it = i; break; }
  ma.allocationSize = mr.size; ma.memoryTypeIndex = it; VkDeviceMemory imem; CK(vkAllocateMemory(dev, &ma, NULL, &imem)); CK(vkBindImageMemory(dev, im, imem, 0));
  VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}}; VkImageView iv; CK(vkCreateImageView(dev, &vi, NULL, &iv));
  bi.size = W * W * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; VkBuffer rb; CK(vkCreateBuffer(dev, &bi, NULL, &rb)); vkGetBufferMemoryRequirements(dev, rb, &mr); ma.allocationSize = mr.size; ma.memoryTypeIndex = host;
  VkDeviceMemory rm; CK(vkAllocateMemory(dev, &ma, NULL, &rm)); CK(vkBindBufferMemory(dev, rb, rm, 0)); unsigned char *px; CK(vkMapMemory(dev, rm, 0, W * W * 4, 0, (void **)&px));
  VkAttachmentDescription ad = {.format = ii.format, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
  VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
  VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
  VkAttachmentDescription ad2 = ad; ad2.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ad2.initialLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
  VkRenderPassCreateInfo rpi2 = rpi; rpi2.pAttachments = &ad2; VkRenderPass rp2; CK(vkCreateRenderPass(dev, &rpi2, NULL, &rp2));
  VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fi, NULL, &fb));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 24}; VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  char nm[128]; (void)nm;
  VkPipelineShaderStageCreateInfo st[4] = {0}; VkShaderStageFlagBits fl[4] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, VK_SHADER_STAGE_FRAGMENT_BIT};
  st[0].module = mod(dir, "vert2"); st[1].module = mod(dir, "tesc2"); st[2].module = mod(dir, "tese2"); st[3].module = mod(dir, "frag");
  for (int i = 0; i < 4; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = fl[i]; st[i].pName = "main"; }
  VkVertexInputBindingDescription vbd = {0, 8, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription vad = {0, 0, VK_FORMAT_R32G32_SFLOAT, 0};
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbd, .vertexAttributeDescriptionCount = 1, .pVertexAttributeDescriptions = &vad};
  VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST};
  VkPipelineTessellationStateCreateInfo ts = {.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO, .patchControlPoints = 3};
  VkViewport vp = {0, 0, W, W, 0, 1}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = getenv("FILL") ? VK_POLYGON_MODE_FILL : VK_POLYGON_MODE_LINE, .cullMode = getenv("CULLBACK") ? VK_CULL_MODE_BACK_BIT : getenv("CULLFRONT") ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 4, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pTessellationState = &ts, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
  VkPipeline pipe; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe));
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = getenv("SIM") ? VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT : 0}; CK(vkBeginCommandBuffer(cb, &bb));
  VkClearValue cv = {.color = {{0.05f, 0.05f, 0.08f, 1}}}; VkRenderPassBeginInfo rb2 = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  vkCmdBeginRenderPass(cb, &rb2, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); VkDeviceSize off = 0; vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  (void)pc;
  if (indexed) vkCmdBindIndexBuffer(cb, vb, 128, VK_INDEX_TYPE_UINT32);
  if (!indexed && !indirect && G) { uint32_t per = (G + SPLIT - 1) / SPLIT; uint32_t RPS = getenv("RPS") ? atoi(getenv("RPS")) : 1, firstd = 1; uint32_t draws = (G + per - 1) / per, perrp = (draws + RPS - 1) / RPS, di = 0;
    for (uint32_t d = 0; d < G; d += per, di++) { uint32_t n = G - d < per ? G - d : per;
      if (di && perrp && di % perrp == 0) { vkCmdEndRenderPass(cb); VkRenderPassBeginInfo r3 = rb2; r3.renderPass = rp2; r3.clearValueCount = 0; vkCmdBeginRenderPass(cb, &r3, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off); }
      (void)firstd; vkCmdDraw(cb, 3 * n, 1, 512 + 3 * d, 0); } }
  else if (!indexed && !indirect) vkCmdDraw(cb, zc, zi, 3, getenv("FI") ? atoi(getenv("FI")) : 0);
  else if (indexed && !indirect) vkCmdDrawIndexed(cb, zc, zi, 0, 3, 0);
  else if (!indexed) vkCmdDrawIndirect(cb, vb, 192, 1, 16);
  else vkCmdDrawIndexedIndirect(cb, vb, 192, 1, 20); vkCmdEndRenderPass(cb);
  { VkMemoryBarrier mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT}; vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL); }
  VkBufferImageCopy bic = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}}; vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bic); CK(vkEndCommandBuffer(cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence f; CK(vkCreateFence(dev, &fci, NULL, &f)); VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  uint32_t nsub = getenv("SUBMITS") ? atoi(getenv("SUBMITS")) : 1; VkFence fs[8]; fs[0] = f;
  CK(vkQueueSubmit(q, 1, &si, f));
  if (!getenv("SIM")) { VkResult r0 = vkWaitForFences(dev, 1, &f, VK_TRUE, 10ull * 1000000000ull); if (r0) { printf("wait=%d\n", r0); return 2; } }
  for (uint32_t k = 1; k < nsub && k < 8; k++) { CK(vkCreateFence(dev, &fci, NULL, &fs[k])); CK(vkQueueSubmit(q, 1, &si, fs[k])); if (!getenv("SIM")) CK(vkWaitForFences(dev, 1, &fs[k], VK_TRUE, 10ull * 1000000000ull)); }
  VkResult r = vkWaitForFences(dev, nsub < 8 ? nsub : 8, fs, VK_TRUE, 10ull * 1000000000ull); if (r) { printf("wait=%d\n", r); return 2; }
  FILE *o = fopen(out, "wb"); fprintf(o, "P6 %d %d 255\n", W, W); for (int i = 0; i < W * W; i++) { fputc(px[i * 4], o); fputc(px[i * 4 + 1], o); fputc(px[i * 4 + 2], o); } fclose(o);
  printf("ok %s\n", pr.deviceName); return 0;
}
