/* Interactions of the tessellation lowering with other features, each with a result that can be checked:
 *   xfb: transform feedback of the evaluation shader output (record count, unique coordinates, values)
 *   occ: occlusion query of a tessellated draw against the same triangle drawn without tessellation; level 0 draws nothing
 *   sec: the tessellated draw recorded in a secondary command buffer gives the image of the primary one
 * usage: tess-interactions xfb|occ|sec   (SPV = directory of t.{vert,tesc,tese,frag}.spv)   */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 256
static PFN_vkGetInstanceProcAddr gipa; static PFN_vkGetDeviceProcAddr gdpa; static VkDevice dev;
static VkShaderModule mod(const char *dir, const char *name) {
  char p[512]; snprintf(p, sizeof p, "%s/%s.spv", dir, name); FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); if (fread(c, 1, n, f) != (size_t)n) exit(1); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  PFN_vkCreateShaderModule cs = (PFN_vkCreateShaderModule)gdpa(dev, "vkCreateShaderModule"); CK(cs(dev, &i, NULL, &m)); return m;
}
static const float P0[2] = {-0.8f, -0.8f}, P1[2] = {0.8f, -0.8f}, P2[2] = {0.0f, 0.8f};
static const float Q0[2] = {-0.95f, 0.55f}, Q1[2] = {-0.55f, 0.55f}, Q2[2] = {-0.75f, 0.95f}; /* a second, smaller patch: vertices 3..5 */
#define FN(n) static PFN_##n n
FN(vkCmdBindPipeline); FN(vkCmdBeginRenderPass); FN(vkCmdEndRenderPass); FN(vkCmdBindVertexBuffers); FN(vkCmdDraw); FN(vkCmdPushConstants);
FN(vkCmdBindTransformFeedbackBuffersEXT); FN(vkCmdBeginTransformFeedbackEXT); FN(vkCmdEndTransformFeedbackEXT);
FN(vkCmdBeginQuery); FN(vkCmdEndQuery); FN(vkCmdResetQueryPool); FN(vkCmdExecuteCommands); FN(vkCmdCopyImageToBuffer); FN(vkCmdPipelineBarrier);
FN(vkBeginCommandBuffer); FN(vkEndCommandBuffer); FN(vkQueueSubmit); FN(vkWaitForFences); FN(vkResetCommandBuffer); FN(vkResetFences);
int main(int argc, char **argv) {
  if (argc < 2) { puts("usage: tess-interactions xfb|occ|sec"); return 1; }
  const char *mode = argv[1]; const char *dir = getenv("SPV") ? getenv("SPV") : "spv";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetPhysicalDeviceMemoryProperties); I(vkGetPhysicalDeviceFeatures2); I(vkGetDeviceProcAddr);
  uint32_t n = 8; VkPhysicalDevice pds[8]; vkEnumeratePhysicalDevices(inst, &n, pds); VkPhysicalDevice pd = pds[0];
  VkPhysicalDeviceTransformFeedbackFeaturesEXT tf = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
  VkPhysicalDeviceFeatures2 f2 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &tf}; vkGetPhysicalDeviceFeatures2(pd, &f2);
  if (!f2.features.tessellationShader) { puts("NO_TESSELLATION"); return 3; }
  if (!strcmp(mode, "xfb") && !tf.transformFeedback) { puts("NO_XFB"); return 3; }
  VkPhysicalDeviceFeatures2 en = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &tf};
  en.features.tessellationShader = VK_TRUE; en.features.occlusionQueryPrecise = f2.features.occlusionQueryPrecise;
  const char *ext = "VK_EXT_transform_feedback";
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &en, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .enabledExtensionCount = 1, .ppEnabledExtensionNames = &ext};
  CK(vkCreateDevice(pd, &dci, NULL, &dev)); gdpa = vkGetDeviceProcAddr;
#define L(n) n = (PFN_##n)gdpa(dev, #n)
  L(vkCmdBindPipeline); L(vkCmdBeginRenderPass); L(vkCmdEndRenderPass); L(vkCmdBindVertexBuffers); L(vkCmdDraw); L(vkCmdPushConstants);
  L(vkCmdBindTransformFeedbackBuffersEXT); L(vkCmdBeginTransformFeedbackEXT); L(vkCmdEndTransformFeedbackEXT);
  L(vkCmdBeginQuery); L(vkCmdEndQuery); L(vkCmdResetQueryPool); L(vkCmdExecuteCommands); L(vkCmdCopyImageToBuffer); L(vkCmdPipelineBarrier);
  L(vkBeginCommandBuffer); L(vkEndCommandBuffer); L(vkQueueSubmit); L(vkWaitForFences); L(vkResetCommandBuffer); L(vkResetFences);
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory); D(vkCreateImage); D(vkGetImageMemoryRequirements);
  D(vkBindImageMemory); D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines); D(vkCreateCommandPool);
  D(vkAllocateCommandBuffers); D(vkCreateFence); D(vkCreateQueryPool); D(vkGetQueryPoolResults);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  uint32_t host = ~0u; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mp.memoryTypes[i].propertyFlags & 6) == 6) { host = i; break; }
  /* buffers: vertex (the patch), transform feedback capture, read back of the image */
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 4096, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT};
  VkBuffer vb, xb, rdb; VkMemoryRequirements mr; VkDeviceMemory vm, xm, rm; void *vp, *xp, *rp_;
  VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .memoryTypeIndex = host};
#define MKBUF(b, m, ptr, sz, use) bi.size = sz; bi.usage = use; CK(vkCreateBuffer(dev, &bi, NULL, &b)); vkGetBufferMemoryRequirements(dev, b, &mr); ma.allocationSize = mr.size; \
  CK(vkAllocateMemory(dev, &ma, NULL, &m)); CK(vkBindBufferMemory(dev, b, m, 0)); CK(vkMapMemory(dev, m, 0, sz, 0, &ptr))
  MKBUF(vb, vm, vp, 4096, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
  MKBUF(xb, xm, xp, 4096, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
  MKBUF(rdb, rm, rp_, W * W * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
  float *v = vp; v[0] = P0[0]; v[1] = P0[1]; v[2] = P1[0]; v[3] = P1[1]; v[4] = P2[0]; v[5] = P2[1]; v[6] = Q0[0]; v[7] = Q0[1]; v[8] = Q1[0]; v[9] = Q1[1]; v[10] = Q2[0]; v[11] = Q2[1];
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {W, W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1,
    .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
  VkImage im; CK(vkCreateImage(dev, &ii, NULL, &im)); vkGetImageMemoryRequirements(dev, im, &mr); uint32_t it = 0;
  for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 1)) { it = i; break; }
  ma.allocationSize = mr.size; ma.memoryTypeIndex = it; VkDeviceMemory imem; CK(vkAllocateMemory(dev, &ma, NULL, &imem)); CK(vkBindImageMemory(dev, im, imem, 0));
  VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
  VkImageView iv; CK(vkCreateImageView(dev, &vi, NULL, &iv));
  VkAttachmentDescription ad = {.format = ii.format, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
    .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
  VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
  VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
  VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fi, NULL, &fb));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4}; VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr};
  VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  VkShaderModule mv2 = mod(dir, "t.xvert"), mv = mod(dir, "t.vert"), mc = mod(dir, "t.tesc"), me = mod(dir, "t.tese"), mf = mod(dir, "t.frag");
  VkVertexInputBindingDescription vbd = {0, 8, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription vad = {0, 0, VK_FORMAT_R32G32_SFLOAT, 0};
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbd, .vertexAttributeDescriptionCount = 1, .pVertexAttributeDescriptions = &vad};
  VkPipelineTessellationStateCreateInfo ts = {.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO, .patchControlPoints = 3};
  VkViewport vpt = {0, 0, W, W, 0, 1}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vpt, .scissorCount = 1, .pScissors = &sc};
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkPipeline pipes[4]; /* 0 = tessellated, 1 = plain triangle list, 2 = triangle strip with primitive restart, 3 = triangle list capturing its vertices */
  for (int t = 0; t < 4; t++) {
    VkPipelineShaderStageCreateInfo st[4] = {0}; int ns = 0;
    st[ns++] = (VkPipelineShaderStageCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, t == 3 ? mv2 : mv, "main", NULL};
    if (!t) { st[ns++] = (VkPipelineShaderStageCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, mc, "main", NULL};
              st[ns++] = (VkPipelineShaderStageCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, me, "main", NULL}; }
    st[ns++] = (VkPipelineShaderStageCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, mf, "main", NULL};
    VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = t == 2 ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : t ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST : VK_PRIMITIVE_TOPOLOGY_PATCH_LIST, .primitiveRestartEnable = t == 2};
    VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = ns, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pTessellationState = t ? NULL : &ts,
      .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
    CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipes[t]));
  }
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  cbi.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY; VkCommandBuffer sec; CK(vkAllocateCommandBuffers(dev, &cbi, &sec));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence; CK(vkCreateFence(dev, &fci, NULL, &fence));
  VkQueryPool qp = NULL; VkQueryPoolCreateInfo qpi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_OCCLUSION, .queryCount = 4}; CK(vkCreateQueryPool(dev, &qpi, NULL, &qp));
  VkDeviceSize off = 0, xsz = 4096; float level4 = 4.0f, level2 = 2.0f, level0 = 0.0f;
  VkClearValue cv = {.color = {{0.05f, 0.05f, 0.08f, 1}}};
  VkRenderPassBeginInfo rb = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  VkBufferImageCopy bic = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}};
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
#define SUBMIT() do { CK(vkEndCommandBuffer(cb)); CK(vkQueueSubmit(q, 1, &si, fence)); VkResult w_ = vkWaitForFences(dev, 1, &fence, VK_TRUE, 10ull * 1000000000ull); \
  if (w_) { printf("RESULT %s FAIL wait=%d (device lost is -4)\n", mode, w_); return 2; } vkResetFences(dev, 1, &fence); } while (0)
#define DRAWTESSV(c, lv, fv) do { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]); vkCmdBindVertexBuffers(c, 0, 1, &vb, &off); \
  vkCmdPushConstants(c, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4, &(lv)); vkCmdDraw(c, 3, 1, fv, 0); } while (0)
#define DRAWTESS(c, lv) DRAWTESSV(c, lv, 0)
  if (!strcmp(mode, "xfb")) {
    for (int i = 0; i < 1024; i++) ((uint32_t *)xp)[i] = 0x7fc00000u; /* NaN: a record the hardware did not write stays NaN */
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
    vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4, &level4);
    vkCmdBindTransformFeedbackBuffersEXT(cb, 0, 1, &xb, &off, &xsz); vkCmdBeginTransformFeedbackEXT(cb, 0, 0, NULL, NULL);
    vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndTransformFeedbackEXT(cb, 0, 0, NULL, NULL); vkCmdEndRenderPass(cb);
    SUBMIT();
    const float *r = xp; int valid = 0, bad = 0, uniq = 0; float ux[64], uy[64];
    for (int i = 0; i < 256; i++) { const float *e = r + 4 * i; if (isnan(e[0])) continue; valid++;
      float ex = e[2] * P0[0] + e[3] * P1[0] + (1 - e[2] - e[3]) * P2[0], ey = e[2] * P0[1] + e[3] * P1[1] + (1 - e[2] - e[3]) * P2[1];
      if (fabsf(ex - e[0]) > 1e-4f || fabsf(ey - e[1]) > 1e-4f) bad++;
      int f = 0; for (int k = 0; k < uniq; k++) if (fabsf(ux[k] - e[2]) < 1e-5f && fabsf(uy[k] - e[3]) < 1e-5f) f = 1;
      if (!f && uniq < 64) { ux[uniq] = e[2]; uy[uniq] = e[3]; uniq++; } }
    /* Triangle, equal spacing, outer and inner level 4: concentric rings of 4, 2 and 0 segments per side, so 3*4 + 3*2 + 1 = 19 distinct
     * points; the bands between the rings hold 18 triangles and the innermost ring 6 around the centre point: 24 triangles = 72 captured vertices. */
    int ok = valid == 72 && uniq == 19 && !bad;
    printf("RESULT xfb %s records=%d (expect 72) unique=%d (expect 19) wrong_values=%d (expect 0)\n", ok ? "OK" : "FAIL", valid, uniq, bad);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "xfb2")) { /* two draws in one capture session: the second continues where the first ended */
    for (int i = 0; i < 1024; i++) ((uint32_t *)xp)[i] = 0x7fc00000u;
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]); /* a pipeline must be bound when the capture begins */
    vkCmdBindTransformFeedbackBuffersEXT(cb, 0, 1, &xb, &off, &xsz); vkCmdBeginTransformFeedbackEXT(cb, 0, 0, NULL, NULL);
    DRAWTESSV(cb, level4, 0); DRAWTESSV(cb, level2, 3);
    vkCmdEndTransformFeedbackEXT(cb, 0, 0, NULL, NULL); vkCmdEndRenderPass(cb); SUBMIT();
    const float *r = xp; int valid = 0, badA = 0, badB = 0, nanbefore = 0;
    for (int i = 0; i < 256; i++) { const float *e = r + 4 * i; if (isnan(e[0])) { if (i < 90) nanbefore++; continue; } valid++;
      const float *a = i < 72 ? P0 : Q0, *b = i < 72 ? P1 : Q1, *c = i < 72 ? P2 : Q2;
      float ex = e[2] * a[0] + e[3] * b[0] + (1 - e[2] - e[3]) * c[0], ey = e[2] * a[1] + e[3] * b[1] + (1 - e[2] - e[3]) * c[1];
      if (fabsf(ex - e[0]) > 1e-4f || fabsf(ey - e[1]) > 1e-4f) { if (i < 72) badA++; else badB++; } }
    /* patch A, level 4: 72 vertices; patch B, level 2: concentric rings of 2 and 0 segments = 6 triangles = 18 vertices; 90 in all, in draw order */
    int ok = valid == 90 && !nanbefore && !badA && !badB;
    printf("RESULT xfb2 %s records=%d (expect 90) holes_in_first_90=%d wrong_in_draw1=%d wrong_in_draw2=%d (expect 0)\n", ok ? "OK" : "FAIL", valid, nanbefore, badA, badB);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "sec2")) { /* two secondary command buffers, one patch each, in one primary: the image of both patches drawn inline */
    VkCommandBufferAllocateInfo c2 = cbi; c2.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY; VkCommandBuffer sec2; CK(vkAllocateCommandBuffers(dev, &c2, &sec2));
    static unsigned char keep[2][W * W * 4];
    for (int pass = 0; pass < 2; pass++) {
      CK(vkBeginCommandBuffer(cb, &bb));
      if (!pass) { vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); DRAWTESSV(cb, level4, 0); DRAWTESSV(cb, level2, 3); }
      else {
        VkCommandBufferInheritanceInfo inh = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, .renderPass = rp, .subpass = 0, .framebuffer = fb};
        VkCommandBufferBeginInfo sb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, .pInheritanceInfo = &inh};
        CK(vkBeginCommandBuffer(sec, &sb)); DRAWTESSV(sec, level4, 0); CK(vkEndCommandBuffer(sec));
        CK(vkBeginCommandBuffer(sec2, &sb)); DRAWTESSV(sec2, level2, 3); CK(vkEndCommandBuffer(sec2));
        VkCommandBuffer both[2] = {sec, sec2}; vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS); vkCmdExecuteCommands(cb, 2, both);
      }
      vkCmdEndRenderPass(cb);
      VkMemoryBarrier mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT};
      vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
      vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rdb, 1, &bic); SUBMIT(); memcpy(keep[pass], rp_, W * W * 4);
    }
    int lit = 0; for (int i = 0; i < W * W; i++) if (keep[0][i * 4] > 200) lit++;
    int same = !memcmp(keep[0], keep[1], W * W * 4);
    printf("RESULT sec2 %s lit_pixels=%d (patches A+B) secondaries_equal_inline=%d\n", same && lit > 20808 ? "OK" : "FAIL", lit, same);
    return same && lit > 20808 ? 0 : 1;
  }
  if (!strcmp(mode, "occ")) {
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdResetQueryPool(cb, qp, 0, 4); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBeginQuery(cb, qp, 0, VK_QUERY_CONTROL_PRECISE_BIT); DRAWTESS(cb, level4); vkCmdEndQuery(cb, qp, 0);
    vkCmdBeginQuery(cb, qp, 1, VK_QUERY_CONTROL_PRECISE_BIT); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[1]); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off); vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndQuery(cb, qp, 1);
    vkCmdBeginQuery(cb, qp, 2, VK_QUERY_CONTROL_PRECISE_BIT); DRAWTESS(cb, level0); vkCmdEndQuery(cb, qp, 2);
    vkCmdBeginQuery(cb, qp, 3, VK_QUERY_CONTROL_PRECISE_BIT); DRAWTESS(cb, level4); DRAWTESS(cb, level4); vkCmdEndQuery(cb, qp, 3); /* one query over two tessellated draws */
    vkCmdEndRenderPass(cb); SUBMIT();
    uint64_t res[4] = {0}; CK(vkGetQueryPoolResults(dev, qp, 0, 4, sizeof res, res, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
    int ok = res[0] > 0 && res[0] == res[1] && res[2] == 0 && res[3] == 2 * res[0];
    printf("RESULT occ %s tessellated=%llu plain=%llu (must be equal and > 0) level0=%llu (expect 0) two_draws_one_query=%llu (expect 2x first)\n", ok ? "OK" : "FAIL",
           (unsigned long long)res[0], (unsigned long long)res[1], (unsigned long long)res[2], (unsigned long long)res[3]);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "xfbq")) { /* transform feedback stream query, read by vkGetQueryPoolResults and by vkCmdCopyQueryPoolResults */
    PFN_vkCmdBeginQueryIndexedEXT bqi = (PFN_vkCmdBeginQueryIndexedEXT)gdpa(dev, "vkCmdBeginQueryIndexedEXT");
    PFN_vkCmdEndQueryIndexedEXT eqi = (PFN_vkCmdEndQueryIndexedEXT)gdpa(dev, "vkCmdEndQueryIndexedEXT");
    PFN_vkCmdCopyQueryPoolResults cpq = (PFN_vkCmdCopyQueryPoolResults)gdpa(dev, "vkCmdCopyQueryPoolResults");
    VkQueryPool xq; VkQueryPoolCreateInfo xqi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT, .queryCount = 2};
    CK(vkCreateQueryPool(dev, &xqi, NULL, &xq));
    VkBuffer cbuf; VkDeviceMemory cm; void *cp; MKBUF(cbuf, cm, cp, 4096, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    memset(cp, 0xAB, 256);
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdResetQueryPool(cb, xq, 0, 2); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]);
    vkCmdBindTransformFeedbackBuffersEXT(cb, 0, 1, &xb, &off, &xsz); vkCmdBeginTransformFeedbackEXT(cb, 0, 0, NULL, NULL);
    bqi(cb, xq, 0, 0, 0); DRAWTESS(cb, level4); eqi(cb, xq, 0, 0);
    vkCmdEndTransformFeedbackEXT(cb, 0, 0, NULL, NULL); vkCmdEndRenderPass(cb);
    cpq(cb, xq, 0, 1, cbuf, 0, 32, VK_QUERY_RESULT_WITH_AVAILABILITY_BIT); /* 32-bit: written, needed, availability */
    SUBMIT();
    uint64_t g[3] = {0}; VkResult gr = vkGetQueryPoolResults(dev, xq, 0, 1, sizeof g, g, 24, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    const uint32_t *c = cp;
    int ok = gr == VK_SUCCESS && g[0] == 24 && g[1] == 24 && g[2] == 1 && c[0] == 24 && c[1] == 24 && c[2] == 1;
    printf("RESULT xfbq %s get(written,needed,avail)=%llu,%llu,%llu (expect 24,24,1) copy=%u,%u,%u (expect 24,24,1)\n", ok ? "OK" : "FAIL",
           (unsigned long long)g[0], (unsigned long long)g[1], (unsigned long long)g[2], c[0], c[1], c[2]);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "pgqx")) { /* primitives generated query over indirect, tessellated indirect and primitive restart draws */
    VkQueryPool pq; VkQueryPoolCreateInfo pqi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PRIMITIVES_GENERATED_EXT, .queryCount = 5};
    CK(vkCreateQueryPool(dev, &pqi, NULL, &pq));
    PFN_vkCmdDrawIndirect dind = (PFN_vkCmdDrawIndirect)gdpa(dev, "vkCmdDrawIndirect");
    PFN_vkCmdDrawIndexed didx = (PFN_vkCmdDrawIndexed)gdpa(dev, "vkCmdDrawIndexed");
    PFN_vkCmdDrawIndexedIndirect didxi = (PFN_vkCmdDrawIndexedIndirect)gdpa(dev, "vkCmdDrawIndexedIndirect");
    PFN_vkCmdBindIndexBuffer bidx = (PFN_vkCmdBindIndexBuffer)gdpa(dev, "vkCmdBindIndexBuffer");
    VkBuffer ib, ub; VkDeviceMemory im, um; void *ip, *up;
    MKBUF(ib, im, ip, 4096, VK_BUFFER_USAGE_INDEX_BUFFER_BIT); MKBUF(ub, um, up, 4096, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
    static const uint16_t idx[8] = {0, 1, 2, 3, 0xffff, 3, 4, 5}; /* strip of 4 (2 triangles), restart, strip of 3 (1 triangle) */
    memcpy(ip, idx, sizeof idx);
    VkDrawIndirectCommand *dc = up; /* [0,1]: list draws (1 and 2 instances), [2]: tessellated patch */
    dc[0] = (VkDrawIndirectCommand){3, 1, 0, 0}; dc[1] = (VkDrawIndirectCommand){3, 2, 3, 0}; dc[2] = (VkDrawIndirectCommand){3, 1, 0, 0};
    VkDrawIndexedIndirectCommand *ic = (VkDrawIndexedIndirectCommand *)((char *)up + 256); ic[0] = (VkDrawIndexedIndirectCommand){8, 1, 0, 0, 0};
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdResetQueryPool(cb, pq, 0, 5); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[1]);
    vkCmdBeginQuery(cb, pq, 0, 0); dind(cb, ub, 0, 2, sizeof(VkDrawIndirectCommand)); vkCmdEndQuery(cb, pq, 0);                 /* 1 + 2 = 3 */
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]); vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4, &level4);
    vkCmdBeginQuery(cb, pq, 1, 0); dind(cb, ub, 32, 1, sizeof(VkDrawIndirectCommand)); vkCmdEndQuery(cb, pq, 1);                /* 24 */
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[2]); bidx(cb, ib, 0, VK_INDEX_TYPE_UINT16);
    vkCmdBeginQuery(cb, pq, 2, 0); didx(cb, 8, 1, 0, 0, 0); vkCmdEndQuery(cb, pq, 2);                                           /* 2 + 1 = 3 */
    vkCmdBeginQuery(cb, pq, 3, 0); didxi(cb, ub, 256, 1, sizeof(VkDrawIndexedIndirectCommand)); vkCmdEndQuery(cb, pq, 3);       /* 3 */
    vkCmdBeginQuery(cb, pq, 4, 0); didx(cb, 8, 2, 0, 0, 0); vkCmdEndQuery(cb, pq, 4);                                           /* 6 (two instances) */
    vkCmdEndRenderPass(cb);
    SUBMIT();
    uint64_t g[5] = {0}; VkResult gr = vkGetQueryPoolResults(dev, pq, 0, 5, sizeof g, g, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    static const uint64_t want[5] = {3, 24, 3, 3, 6};
    int ok = gr == VK_SUCCESS; for (int i = 0; i < 5; i++) ok &= g[i] == want[i];
    printf("RESULT pgqx %s list_indirect=%llu(3) tess_indirect=%llu(24) restart_direct=%llu(3) restart_indirect=%llu(3) restart_2instances=%llu(6)\n", ok ? "OK" : "FAIL",
           (unsigned long long)g[0], (unsigned long long)g[1], (unsigned long long)g[2], (unsigned long long)g[3], (unsigned long long)g[4]);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "pgqs")) { /* primitives generated queries begun and ended inside secondary command buffers: plain, tessellated, and one secondary with two queries */
    VkQueryPool pq; VkQueryPoolCreateInfo pqi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PRIMITIVES_GENERATED_EXT, .queryCount = 4};
    CK(vkCreateQueryPool(dev, &pqi, NULL, &pq));
    VkCommandBufferAllocateInfo c2 = cbi; c2.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY; VkCommandBuffer sec2; CK(vkAllocateCommandBuffers(dev, &c2, &sec2));
    VkCommandBufferInheritanceInfo inh = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, .renderPass = rp, .subpass = 0, .framebuffer = fb};
    VkCommandBufferBeginInfo sb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, .pInheritanceInfo = &inh};
    CK(vkBeginCommandBuffer(sec, &sb));
    vkCmdBindVertexBuffers(sec, 0, 1, &vb, &off); vkCmdBindPipeline(sec, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[1]);
    vkCmdBeginQuery(sec, pq, 0, 0); vkCmdDraw(sec, 3, 2, 0, 0); vkCmdEndQuery(sec, pq, 0);                                  /* 2 */
    vkCmdBeginQuery(sec, pq, 1, 0); vkCmdDraw(sec, 3, 1, 3, 0); vkCmdEndQuery(sec, pq, 1);                                  /* 1 */
    CK(vkEndCommandBuffer(sec));
    CK(vkBeginCommandBuffer(sec2, &sb));
    vkCmdBindVertexBuffers(sec2, 0, 1, &vb, &off); vkCmdBindPipeline(sec2, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[0]);
    vkCmdPushConstants(sec2, pl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4, &level4);
    vkCmdBeginQuery(sec2, pq, 2, 0); vkCmdDraw(sec2, 3, 1, 0, 0); vkCmdEndQuery(sec2, pq, 2);                               /* 24 */
    vkCmdBeginQuery(sec2, pq, 3, 0); vkCmdDraw(sec2, 3, 1, 0, 0); vkCmdDraw(sec2, 3, 1, 0, 0); vkCmdEndQuery(sec2, pq, 3);  /* 48 */
    CK(vkEndCommandBuffer(sec2));
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdResetQueryPool(cb, pq, 0, 4);
    VkCommandBuffer both[2] = {sec, sec2}; vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS); vkCmdExecuteCommands(cb, 2, both);
    vkCmdEndRenderPass(cb);
    SUBMIT();
    uint64_t g[4] = {0}; VkResult gr = vkGetQueryPoolResults(dev, pq, 0, 4, sizeof g, g, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    static const uint64_t want[4] = {2, 1, 24, 48};
    int ok = gr == VK_SUCCESS; for (int i = 0; i < 4; i++) ok &= g[i] == want[i];
    printf("RESULT pgqs %s plain_2_instances=%llu(2) plain_1=%llu(1) tess=%llu(24) tess_two_draws=%llu(48)\n", ok ? "OK" : "FAIL",
           (unsigned long long)g[0], (unsigned long long)g[1], (unsigned long long)g[2], (unsigned long long)g[3]);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "bcnt")) { /* vkCmdDrawIndirectByteCountEXT inside a primitives generated query: the vertex count comes from a transform feedback counter */
    PFN_vkCmdDrawIndirectByteCountEXT dbc = (PFN_vkCmdDrawIndirectByteCountEXT)gdpa(dev, "vkCmdDrawIndirectByteCountEXT");
    VkQueryPool pq; VkQueryPoolCreateInfo pqi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PRIMITIVES_GENERATED_EXT, .queryCount = 1};
    CK(vkCreateQueryPool(dev, &pqi, NULL, &pq));
    VkBuffer cbuf; VkDeviceMemory cm; void *cp; MKBUF(cbuf, cm, cp, 4096, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT);
    memset(cp, 0, 256);
    VkDeviceSize zero = argc > 2 ? strtoull(argv[2], NULL, 0) : 0; /* counter buffer offset (CTS: 16, 244, 508) */
    CK(vkBeginCommandBuffer(cb, &bb)); vkCmdResetQueryPool(cb, pq, 0, 1); vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[3]); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
    vkCmdBindTransformFeedbackBuffersEXT(cb, 0, 1, &xb, &off, &xsz);
    vkCmdBeginTransformFeedbackEXT(cb, 0, 0, NULL, NULL); vkCmdDraw(cb, 6, 1, 0, 0); vkCmdEndTransformFeedbackEXT(cb, 0, 1, &cbuf, &zero); /* 6 vertices * 8 bytes = 48 */
    vkCmdBeginQuery(cb, pq, 0, 0); dbc(cb, 2, 0, cbuf, zero, 0, 8); vkCmdEndQuery(cb, pq, 0);                                                 /* 6 vertices, 2 instances = 4 triangles */
    vkCmdEndRenderPass(cb);
    SUBMIT();
    uint64_t g = 0; VkResult gr = vkGetQueryPoolResults(dev, pq, 0, 1, sizeof g, &g, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    uint32_t counter = ((uint32_t *)((char *)cp + zero))[0];
    int ok = gr == VK_SUCCESS && g == 4 && counter == 48;
    printf("RESULT bcnt %s offset=%llu generated=%llu (expect 4) counter_buffer=%u (expect 48)\n", ok ? "OK" : "FAIL", (unsigned long long)zero, (unsigned long long)g, counter);
    return ok ? 0 : 1;
  }
  if (!strcmp(mode, "sec")) {
    unsigned char *img[2]; static unsigned char keep[2][W * W * 4];
    for (int pass = 0; pass < 2; pass++) {
      CK(vkBeginCommandBuffer(cb, &bb));
      if (!pass) { vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); DRAWTESS(cb, level4); }
      else {
        VkCommandBufferInheritanceInfo inh = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, .renderPass = rp, .subpass = 0, .framebuffer = fb};
        VkCommandBufferBeginInfo sb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, .pInheritanceInfo = &inh};
        CK(vkResetCommandBuffer(sec, 0)); CK(vkBeginCommandBuffer(sec, &sb)); DRAWTESS(sec, level4); CK(vkEndCommandBuffer(sec));
        vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS); vkCmdExecuteCommands(cb, 1, &sec);
      }
      vkCmdEndRenderPass(cb);
      VkMemoryBarrier mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT};
      vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
      vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rdb, 1, &bic); SUBMIT();
      memcpy(keep[pass], rp_, W * W * 4); img[pass] = keep[pass]; (void)img;
    }
    int lit = 0; for (int i = 0; i < W * W; i++) if (keep[0][i * 4] > 200) lit++;
    int same = !memcmp(keep[0], keep[1], W * W * 4);
    printf("RESULT sec %s lit_pixels=%d (must be > 0) secondary_equals_primary=%d\n", same && lit > 0 ? "OK" : "FAIL", lit, same);
    return same && lit > 0 ? 0 : 1;
  }
  puts("unknown mode"); return 1;
}
