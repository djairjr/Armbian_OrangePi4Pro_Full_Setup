/* Copyright (c) 2026 Djair Guilherme da Silva Junior. SPDX-License-Identifier: MIT */
/* tessdraw <fill|line> geom.txt out.ppm: draws GPU-tessellated triangle patch (points+indices from the compute tessellator). Based on tess.c. */
/* tess <mode TRI|QUAD|DISK|ISO> <spacing equal|odd|even> <fill|line> o0 o1 o2 o3 i0 i1 out.ppm  (spv dir in $SPV, default ./spv) */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 256
static PFN_vkGetInstanceProcAddr gipa; static VkDevice dev; static PFN_vkGetDeviceProcAddr gdpa;
static VkShaderModule mod(const char *dir, const char *name) {
  char p[512]; snprintf(p, sizeof p, "%s/%s.spv", dir, name); FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); fread(c, 1, n, f); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  PFN_vkCreateShaderModule cs = (PFN_vkCreateShaderModule)gdpa(dev, "vkCreateShaderModule"); CK(cs(dev, &i, NULL, &m)); return m;
}
int main(int argc, char **argv) {
  if (argc < 4) { puts("usage: tessdraw fill|line geom.txt out.ppm"); return 1; }
  const char *fm = argv[1]; const char *geom = argv[2]; const char *out = argv[3]; int nv = 0; (void)nv;
  const char *dir = getenv("SPV") ? getenv("SPV") : "spv";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetDeviceProcAddr); I(vkGetPhysicalDeviceMemoryProperties); I(vkGetPhysicalDeviceProperties); I(vkGetPhysicalDeviceFeatures);
  uint32_t n = 8; VkPhysicalDevice pds[8]; vkEnumeratePhysicalDevices(inst, &n, pds); int pick = getenv("DEV") ? atoi(getenv("DEV")) : 0; VkPhysicalDevice pd = pds[pick];
  VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(pd, &pr); fprintf(stderr, "device: %s\n", pr.deviceName);
  VkPhysicalDeviceFeatures have; vkGetPhysicalDeviceFeatures(pd, &have); 
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
  VkPhysicalDeviceFeatures feat = {.fillModeNonSolid = have.fillModeNonSolid};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .pEnabledFeatures = &feat}; CK(vkCreateDevice(pd, &dci, NULL, &dev));
  gdpa = vkGetDeviceProcAddr;
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory); D(vkCreateImage); D(vkGetImageMemoryRequirements); D(vkBindImageMemory);
  D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines); D(vkCreateCommandPool); D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer);
  D(vkCmdBindPipeline); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass); D(vkCmdBindVertexBuffers); D(vkCmdDraw); D(vkCmdDrawIndexed); D(vkCmdBindIndexBuffer); D(vkCmdCopyImageToBuffer); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkCreateFence); D(vkWaitForFences); D(vkCmdPushConstants);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  uint32_t host = ~0u, devl = ~0u; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) { VkMemoryPropertyFlags f = mp.memoryTypes[i].propertyFlags; if (host == ~0u && (f & 6) == 6) host = i; if (devl == ~0u && (f & 1)) devl = i; }
  /* control points */
  /* geometry: P u v (16.16 fixed) and I a b c lines; patch corners as in tess.c */
  float tri[6] = {0.0f, -0.85f, 0.85f, 0.75f, -0.85f, 0.75f};
  float vtx[1024 * 5]; uint32_t idx[4096]; int npt = 0, nidx = 0; char ln[128]; FILE *gf = fopen(geom, "r"); if (!gf) { printf("no %s\n", geom); return 1; }
  while (fgets(ln, sizeof ln, gf)) { unsigned a_, b_, c_; if (ln[0] == 'P' && sscanf(ln + 2, "%u %u", &a_, &b_) == 2 && npt < 1024) { float u = a_ / 65536.0f, v = b_ / 65536.0f, w = 1.0f - u - v;
      vtx[npt * 5 + 0] = tri[0] * u + tri[2] * v + tri[4] * w; vtx[npt * 5 + 1] = tri[1] * u + tri[3] * v + tri[5] * w; vtx[npt * 5 + 2] = u; vtx[npt * 5 + 3] = v; vtx[npt * 5 + 4] = w; npt++; }
    else if (ln[0] == 'I' && sscanf(ln + 2, "%u %u %u", &a_, &b_, &c_) == 3 && nidx + 3 <= 4096) { idx[nidx++] = a_; idx[nidx++] = b_; idx[nidx++] = c_; } }
  fclose(gf); fprintf(stderr, "geometry: %d points, %d indices\n", npt, nidx); for (int i = 0; i < nidx; i++) if (idx[i] >= (uint32_t)npt) { printf("bad index\n"); return 1; }
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 1024 * 20, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT}; VkBuffer vb; CK(vkCreateBuffer(dev, &bi, NULL, &vb));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, vb, &mr); VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = host}; VkDeviceMemory vm; CK(vkAllocateMemory(dev, &ma, NULL, &vm));
  CK(vkBindBufferMemory(dev, vb, vm, 0)); void *p; CK(vkMapMemory(dev, vm, 0, 1024 * 20, 0, &p)); memcpy(p, vtx, npt * 20);
  bi.size = 4096 * 4; bi.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT; VkBuffer ib; CK(vkCreateBuffer(dev, &bi, NULL, &ib)); vkGetBufferMemoryRequirements(dev, ib, &mr); ma.allocationSize = mr.size; VkDeviceMemory im2; CK(vkAllocateMemory(dev, &ma, NULL, &im2));
  CK(vkBindBufferMemory(dev, ib, im2, 0)); void *p2; CK(vkMapMemory(dev, im2, 0, 4096 * 4, 0, &p2)); memcpy(p2, idx, nidx * 4);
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
  VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  VkPipelineShaderStageCreateInfo st[2] = {0}; VkShaderStageFlagBits fl[2] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT};
  st[0].module = mod(dir, "dvert"); st[1].module = mod(dir, "dfrag");
  for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = fl[i]; st[i].pName = "main"; }
  VkVertexInputBindingDescription vbd = {0, 20, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription vad[2] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32B32_SFLOAT, 8}};
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbd, .vertexAttributeDescriptionCount = 2, .pVertexAttributeDescriptions = vad};
  VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
  VkViewport vp = {0, 0, W, W, 0, 1}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = !strcmp(fm, "line") ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
  VkPipeline pipe; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe));
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; CK(vkBeginCommandBuffer(cb, &bb));
  VkClearValue cv = {.color = {{0.05f, 0.05f, 0.08f, 1}}}; VkRenderPassBeginInfo rb2 = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  vkCmdBeginRenderPass(cb, &rb2, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); VkDeviceSize off = 0; vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off); vkCmdBindIndexBuffer(cb, ib, 0, VK_INDEX_TYPE_UINT32);
  vkCmdDrawIndexed(cb, nidx, 1, 0, 0, 0); vkCmdEndRenderPass(cb);
  VkBufferImageCopy bic = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}}; vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bic); CK(vkEndCommandBuffer(cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence f; CK(vkCreateFence(dev, &fci, NULL, &f)); VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  CK(vkQueueSubmit(q, 1, &si, f)); VkResult r = vkWaitForFences(dev, 1, &f, VK_TRUE, 10ull * 1000000000ull); if (r) { printf("wait=%d\n", r); return 2; }
  FILE *o = fopen(out, "wb"); fprintf(o, "P6 %d %d 255\n", W, W); for (int i = 0; i < W * W; i++) { fputc(px[i * 4], o); fputc(px[i * 4 + 1], o); fputc(px[i * 4 + 2], o); } fclose(o);
  printf("ok %s\n", pr.deviceName); return 0;
}
