/* Pipeline statistics queries, each with a result that can be checked against the draw parameters:
 *   in:   a query begun and ended inside a render pass around one instanced draw
 *   span: a query begun and ended outside the render pass, around a whole render pass with a draw
 *   two:  two draws of different sizes in one query
 *   indirect: two indirect draw commands in one query
 *   restart: an indexed strip with a restart index, two instances
 *   dispatch, dispatch_indirect: compute shader invocations (4x2 workgroups)
 *   tess (when tessellationShader is offered): a direct draw, a two instance draw and an indirect draw of level 4 patches
 *   fragments: fragment shader invocations of draws inside and around a render pass, against an occlusion query of the same draws
 *   copy: the result of the first query read back with vkCmdCopyQueryPoolResults (32 and 64 bit)
 * usage: pstat   (SPV = directory of t.vert.spv and t.frag.spv; the device must offer pipelineStatisticsQuery)
 * The statistic bits that the driver supports are requested together; one 32-bit word each, in bit order. */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#define W 64
static PFN_vkGetInstanceProcAddr gipa; static PFN_vkGetDeviceProcAddr gdpa; static VkDevice dev;
static VkShaderModule mod(const char *dir, const char *name) {
  char p[512]; snprintf(p, sizeof p, "%s/%s.spv", dir, name); FILE *f = fopen(p, "rb"); if (!f) { printf("no %s\n", p); exit(1); }
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); uint32_t *c = malloc(n); if (fread(c, 1, n, f) != (size_t)n) exit(1); fclose(f);
  VkShaderModuleCreateInfo i = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = n, .pCode = c}; VkShaderModule m;
  PFN_vkCreateShaderModule cs = (PFN_vkCreateShaderModule)gdpa(dev, "vkCreateShaderModule"); CK(cs(dev, &i, NULL, &m)); return m;
}
static int bad;
static void expect(const char *what, const uint32_t *got, const uint32_t *want, int n) {
  for (int i = 0; i < n; i++) if (got[i] != want[i]) { printf("  %s word %d: got %u expected %u\n", what, i, got[i], want[i]); bad++; }
}
int main(void) {
  const char *dir = getenv("SPV") ? getenv("SPV") : "spv";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); gipa = dlsym(lib, "vkGetInstanceProcAddr");
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetPhysicalDeviceMemoryProperties); I(vkGetPhysicalDeviceFeatures); I(vkGetDeviceProcAddr);
  uint32_t n = 8; VkPhysicalDevice pds[8]; vkEnumeratePhysicalDevices(inst, &n, pds); VkPhysicalDevice pd = pds[0];
  VkPhysicalDeviceFeatures f; vkGetPhysicalDeviceFeatures(pd, &f);
  if (!f.pipelineStatisticsQuery) { puts("NO_PIPELINE_STATISTICS"); return 3; }
  VkPhysicalDeviceFeatures en = {.pipelineStatisticsQuery = VK_TRUE, .tessellationShader = f.tessellationShader};
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio};
  VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .pEnabledFeatures = &en};
  CK(vkCreateDevice(pd, &dci, NULL, &dev)); gdpa = vkGetDeviceProcAddr;
#define D(n) PFN_##n n = (PFN_##n)gdpa(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory); D(vkCreateImage); D(vkGetImageMemoryRequirements);
  D(vkBindImageMemory); D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines); D(vkCreateCommandPool);
  D(vkAllocateCommandBuffers); D(vkCreateFence); D(vkCreateQueryPool); D(vkGetQueryPoolResults); D(vkCmdBindPipeline); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass);
  D(vkCmdBindVertexBuffers); D(vkCmdDraw); D(vkCmdDrawIndirect); D(vkCmdDrawIndexed); D(vkCmdBindIndexBuffer); D(vkCreateComputePipelines); D(vkCmdDispatch); D(vkCmdDispatchIndirect); D(vkCmdPushConstants); D(vkCmdBeginQuery); D(vkCmdEndQuery); D(vkCmdResetQueryPool); D(vkCmdCopyQueryPoolResults); D(vkBeginCommandBuffer);
  D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkWaitForFences); D(vkResetFences);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q); VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  uint32_t host = ~0u; for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mp.memoryTypes[i].propertyFlags & 6) == 6) { host = i; break; }
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; VkBuffer vb, cpb, ib, indb, dib; VkDeviceMemory dm; void *dp; VkDeviceMemory im2, in2; void *ip, *inp; VkMemoryRequirements mr; VkDeviceMemory vm, cm; void *vp, *cp_;
  VkMemoryAllocateInfo ma = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .memoryTypeIndex = host};
#define MKBUF(b, m, ptr, sz, use) bi.size = sz; bi.usage = use; CK(vkCreateBuffer(dev, &bi, NULL, &b)); vkGetBufferMemoryRequirements(dev, b, &mr); ma.allocationSize = mr.size; \
  CK(vkAllocateMemory(dev, &ma, NULL, &m)); CK(vkBindBufferMemory(dev, b, m, 0)); CK(vkMapMemory(dev, m, 0, sz, 0, &ptr))
  MKBUF(vb, vm, vp, 4096, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
  MKBUF(cpb, cm, cp_, 4096, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
  MKBUF(ib, im2, ip, 4096, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
  MKBUF(indb, in2, inp, 4096, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
  { uint16_t *x = ip; const uint16_t idx[9] = {0, 1, 2, 3, 0xffff, 4, 5, 6, 7}; memcpy(x, idx, sizeof idx); }
  MKBUF(dib, dm, dp, 4096, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
  { uint32_t *x = dp; x[0] = 2; x[1] = 1; x[2] = 1; }
  { VkDrawIndirectCommand *c = inp; c[0] = (VkDrawIndirectCommand){6, 1, 0, 0}; c[1] = (VkDrawIndirectCommand){3, 2, 0, 0}; }
  float *v = vp; for (int i = 0; i < 12; i++) { v[2 * i] = -0.8f + 0.1f * i; v[2 * i + 1] = (i & 1) ? 0.6f : -0.6f; }
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {W, W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = 1,
    .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
  VkImage im; CK(vkCreateImage(dev, &ii, NULL, &im)); vkGetImageMemoryRequirements(dev, im, &mr); uint32_t it = 0;
  for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 1)) { it = i; break; }
  ma.allocationSize = mr.size; ma.memoryTypeIndex = it; VkDeviceMemory imem; CK(vkAllocateMemory(dev, &ma, NULL, &imem)); CK(vkBindImageMemory(dev, im, imem, 0));
  VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
  VkImageView iv; CK(vkCreateImageView(dev, &vi, NULL, &iv));
  VkAttachmentDescription ad = {.format = ii.format, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
    .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
  VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
  VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fi, NULL, &fb));
  VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  VkShaderModule mv = mod(dir, "t.vert"), mf = mod(dir, "t.frag");
  VkVertexInputBindingDescription vbd = {0, 8, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription vad = {0, 0, VK_FORMAT_R32G32_SFLOAT, 0};
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbd, .vertexAttributeDescriptionCount = 1, .pVertexAttributeDescriptions = &vad};
  VkViewport vpt = {0, 0, W, W, 0, 1}; VkRect2D sc = {{0, 0}, {W, W}}; VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vpt, .scissorCount = 1, .pScissors = &sc};
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, mv, "main", NULL},
                                           {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, mf, "main", NULL}};
  VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
  VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias,
    .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
  VkPipeline pipe, pipe_strip; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe));
  ias.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP; ias.primitiveRestartEnable = VK_TRUE; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe_strip));
  VkPipeline tpipe = NULL; VkPipelineLayout tpl = NULL;
  if (f.tessellationShader) {
    VkPushConstantRange pcr = {VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4}; VkPipelineLayoutCreateInfo tli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr};
    CK(vkCreatePipelineLayout(dev, &tli, NULL, &tpl));
    VkPipelineShaderStageCreateInfo ts4[4] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, mv, "main", NULL},
      {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, mod(dir, "t.tesc"), "main", NULL},
      {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, mod(dir, "t.tese"), "main", NULL},
      {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, mf, "main", NULL}};
    VkPipelineTessellationStateCreateInfo tsi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO, .patchControlPoints = 3};
    ias.topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST; ias.primitiveRestartEnable = VK_FALSE; gpi.stageCount = 4; gpi.pStages = ts4; gpi.pTessellationState = &tsi; gpi.layout = tpl;
    CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &tpipe));
  }
  VkPipeline cpipe; { VkComputePipelineCreateInfo cpci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .layout = pl,
    .stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT, mod(dir, "p.comp"), "main", NULL}}; CK(vkCreateComputePipelines(dev, NULL, 1, &cpci, NULL, &cpipe)); }
  VkCommandPoolCreateInfo cpi = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpi, NULL, &cp));
  VkCommandBufferAllocateInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbi, &cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence; CK(vkCreateFence(dev, &fci, NULL, &fence));
  /* IA vertices, IA primitives, VS invocations, clipping invocations, clipping primitives, compute invocations: six words per query */
  const VkQueryPipelineStatisticFlags bits = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT | VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT | VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;
  const int NW = 6;
  VkQueryPool qp; VkQueryPoolCreateInfo qpi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS, .queryCount = 7, .pipelineStatistics = bits}; CK(vkCreateQueryPool(dev, &qpi, NULL, &qp));
  VkQueryPool tp = NULL; if (tpipe) { VkQueryPoolCreateInfo tqi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS, .queryCount = 3,
    .pipelineStatistics = bits | VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_CONTROL_SHADER_PATCHES_BIT | VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_EVALUATION_SHADER_INVOCATIONS_BIT}; CK(vkCreateQueryPool(dev, &tqi, NULL, &tp)); }
  /* fragment shader invocations: one word, compared with the samples that an occlusion query counts for the same draw (one sample, no depth test) */
  VkQueryPool fq, oq; { VkQueryPoolCreateInfo q1 = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS, .queryCount = 3, .pipelineStatistics = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT};
    CK(vkCreateQueryPool(dev, &q1, NULL, &fq)); q1.queryType = VK_QUERY_TYPE_OCCLUSION; q1.pipelineStatistics = 0; CK(vkCreateQueryPool(dev, &q1, NULL, &oq)); }
  VkClearValue cv = {.color = {{0, 0, 0, 1}}}; VkDeviceSize off = 0;
  VkRenderPassBeginInfo rb = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  VkCommandBufferBeginInfo bb = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  CK(vkBeginCommandBuffer(cb, &bb));
  vkCmdResetQueryPool(cb, qp, 0, 7);
  /* in: inside the render pass, 6 vertices (2 triangles) x 2 instances */
  vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  vkCmdBeginQuery(cb, qp, 0, 0); vkCmdDraw(cb, 6, 2, 0, 0); vkCmdEndQuery(cb, qp, 0);
  /* two: 3 vertices then 9 vertices (3 triangles) in one query */
  vkCmdBeginQuery(cb, qp, 2, 0); vkCmdDraw(cb, 3, 1, 0, 0); vkCmdDraw(cb, 9, 1, 0, 0); vkCmdEndQuery(cb, qp, 2);
  /* indirect: two commands, (6 vertices, 1 instance) and (3 vertices, 2 instances) */
  vkCmdBeginQuery(cb, qp, 3, 0); vkCmdDrawIndirect(cb, indb, 0, 2, sizeof(VkDrawIndirectCommand)); vkCmdEndQuery(cb, qp, 3);
  /* restart: a strip of 4 + 4 vertices around a restart index, 2 instances */
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_strip); vkCmdBindIndexBuffer(cb, ib, 0, VK_INDEX_TYPE_UINT16);
  vkCmdBeginQuery(cb, qp, 4, 0); vkCmdDrawIndexed(cb, 9, 2, 0, 0, 0); vkCmdEndQuery(cb, qp, 4);
  vkCmdEndRenderPass(cb);
  /* span: outside the render pass, around a whole render pass with one draw of 3 vertices x 3 instances */
  vkCmdBeginQuery(cb, qp, 1, 0);
  vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  vkCmdDraw(cb, 3, 3, 0, 0); vkCmdEndRenderPass(cb);
  vkCmdEndQuery(cb, qp, 1);
  /* fragments: draw 6 vertices; query 0 inside a render pass, query 1 around a render pass, query 2 over two draws (one of them an instanced one) */
  vkCmdResetQueryPool(cb, fq, 0, 3); vkCmdResetQueryPool(cb, oq, 0, 3);
  vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  vkCmdDraw(cb, 6, 1, 0, 0); /* before the query: not counted */
  vkCmdBeginQuery(cb, fq, 0, 0); vkCmdBeginQuery(cb, oq, 0, 0); vkCmdDraw(cb, 6, 1, 0, 0); vkCmdEndQuery(cb, oq, 0); vkCmdEndQuery(cb, fq, 0);
  vkCmdBeginQuery(cb, fq, 2, 0); vkCmdBeginQuery(cb, oq, 2, 0); vkCmdDraw(cb, 6, 1, 0, 0); vkCmdDraw(cb, 6, 2, 0, 0); vkCmdEndQuery(cb, oq, 2); vkCmdEndQuery(cb, fq, 2);
  vkCmdEndRenderPass(cb);
  vkCmdBeginQuery(cb, fq, 1, 0);
  vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  vkCmdBeginQuery(cb, oq, 1, 0); vkCmdDraw(cb, 6, 1, 0, 0); vkCmdEndQuery(cb, oq, 1); vkCmdEndRenderPass(cb);
  vkCmdEndQuery(cb, fq, 1);
  /* compute: a direct dispatch (3,2,1) of 4x2 and an indirect one (2,1,1), each in its own query, outside any render pass */
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cpipe);
  vkCmdBeginQuery(cb, qp, 5, 0); vkCmdDispatch(cb, 3, 2, 1); vkCmdEndQuery(cb, qp, 5);
  vkCmdBeginQuery(cb, qp, 6, 0); vkCmdDispatchIndirect(cb, dib, 0); vkCmdEndQuery(cb, qp, 6);
  if (tpipe) { /* tessellation: patches of 3 control points, level 4; queries 0..2 of the second pool */
    float level = 4.0f;
    vkCmdResetQueryPool(cb, tp, 0, 3);
    vkCmdBeginRenderPass(cb, &rb, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tpipe); vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
    vkCmdPushConstants(cb, tpl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, 0, 4, &level);
    vkCmdBeginQuery(cb, tp, 0, 0); vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndQuery(cb, tp, 0);
    vkCmdBeginQuery(cb, tp, 1, 0); vkCmdDraw(cb, 6, 2, 0, 0); vkCmdEndQuery(cb, tp, 1);
    vkCmdBeginQuery(cb, tp, 2, 0); vkCmdDrawIndirect(cb, indb, sizeof(VkDrawIndirectCommand), 1, sizeof(VkDrawIndirectCommand)); vkCmdEndQuery(cb, tp, 2);
    vkCmdEndRenderPass(cb);
  }
  /* copy: the first two queries, 64 bit, with availability */
  vkCmdCopyQueryPoolResults(cb, qp, 0, 2, cpb, 0, 8 * (NW + 1), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);
  CK(vkEndCommandBuffer(cb)); CK(vkQueueSubmit(q, 1, &si, fence));
  VkResult w = vkWaitForFences(dev, 1, &fence, VK_TRUE, 10ull * 1000000000ull);
  if (w) { printf("RESULT pstat FAIL wait=%d\n", w); return 2; }
  const uint32_t want[7][6] = { { 12, 4, 12, 4, 4, 0 }, { 9, 3, 9, 3, 3, 0 }, { 12, 4, 12, 4, 4, 0 }, { 12, 4, 12, 4, 4, 0 }, { 16, 8, 16, 8, 8, 0 }, { 0, 0, 0, 0, 0, 48 }, { 0, 0, 0, 0, 0, 16 } };
  for (int qn = 0; qn < 7; qn++) {
    uint32_t r[8] = {0}; VkResult g = vkGetQueryPoolResults(dev, qp, qn, 1, sizeof r, r, sizeof r, VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (g || r[NW] != 1) { printf("  query %d: result %d availability %u\n", qn, g, r[NW]); bad++; }
    printf("  query %d: %u %u %u %u %u %u (expect %u %u %u %u %u %u)\n", qn, r[0], r[1], r[2], r[3], r[4], r[5], want[qn][0], want[qn][1], want[qn][2], want[qn][3], want[qn][4], want[qn][5]);
    expect(qn == 0 ? "in" : qn == 1 ? "span" : qn == 2 ? "two" : qn == 3 ? "indirect" : qn == 4 ? "restart" : qn == 5 ? "dispatch" : "dispatch_indirect", r, want[qn], NW);
  }
  if (tpipe) { /* words by statistic bit: IA vertices, IA primitives, VS, clipping invocations, clipping primitives, TCS patches, TES invocations, compute */
    /* a level 4 triangle patch (outer = inner = 4) generates 12 + 6 + 6 = 24 triangles: 72 evaluation shader invocations */
    const uint32_t patches[3] = { 1, 4, 2 };
    for (int qn = 0; qn < 3; qn++) {
      uint32_t r[10] = {0}, P = patches[qn]; VkResult g = vkGetQueryPoolResults(dev, tp, qn, 1, sizeof r, r, sizeof r, VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
      const uint32_t want_t[8] = { 3 * P, P, 3 * P, 24 * P, 24 * P, P, 72 * P, 0 };
      printf("  tess query %d: %u %u %u %u %u %u %u %u (expect %u %u %u %u %u %u %u %u)\n", qn, r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7],
             want_t[0], want_t[1], want_t[2], want_t[3], want_t[4], want_t[5], want_t[6], want_t[7]);
      if (g || r[8] != 1) { printf("  tess query %d: result %d availability %u\n", qn, g, r[8]); bad++; }
      expect(qn == 0 ? "tess" : qn == 1 ? "tess_instanced" : "tess_indirect", r, want_t, 8);
    }
  }
  { uint32_t fr[3][2] = {{0}}, orr[3][2] = {{0}};
    for (int qn = 0; qn < 3; qn++) {
      VkResult g1 = vkGetQueryPoolResults(dev, fq, qn, 1, sizeof fr[qn], fr[qn], sizeof fr[qn], VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
      VkResult g2 = vkGetQueryPoolResults(dev, oq, qn, 1, sizeof orr[qn], orr[qn], sizeof orr[qn], VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
      printf("  fragment query %d: invocations %u (occlusion samples %u) availability %u/%u\n", qn, fr[qn][0], orr[qn][0], fr[qn][1], orr[qn][1]);
      if (g1 || g2 || fr[qn][1] != 1 || orr[qn][1] != 1) { printf("  fragment query %d: result %d/%d availability %u/%u\n", qn, g1, g2, fr[qn][1], orr[qn][1]); bad++; }
      if (fr[qn][0] == 0 || fr[qn][0] != orr[qn][0]) { printf("  fragment query %d: invocations differ from the occlusion count\n", qn); bad++; }
    }
    if (fr[2][0] != 3 * fr[0][0]) { printf("  fragment query 2: expected 3 x query 0 (draws of 1 + 2 instances)\n"); bad++; }
    if (fr[1][0] != fr[0][0]) { printf("  fragment query 1: expected the count of query 0\n"); bad++; }
  }
  const uint64_t *c = cp_;
  for (int qn = 0; qn < 2; qn++) for (int i = 0; i < NW; i++) if (c[qn * (NW + 1) + i] != want[qn][i]) { printf("  copy query %d word %d: got %lu expected %u\n", qn, i, (unsigned long)c[qn * (NW + 1) + i], want[qn][i]); bad++; }
  for (int qn = 0; qn < 2; qn++) if (c[qn * (NW + 1) + NW] != 1) { printf("  copy query %d availability %lu\n", qn, (unsigned long)c[qn * (NW + 1) + NW]); bad++; }
  printf("RESULT pstat %s\n", bad ? "FAIL" : "OK");
  return bad ? 1 : 0;
}
