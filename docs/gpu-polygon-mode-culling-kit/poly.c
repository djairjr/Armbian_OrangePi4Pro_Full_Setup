#include <unistd.h>
/* poly <order: A|B|AB|BA> <poly: fill|line|point> <cull: none|back|front> [ccw]
   A: CCW triangle in the left half, B: CW triangle in the right half. Prints lit pixels per half. */
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vs.h"
#include "fs.h"
#include "vs2.h"
#include "fs2.h"
#define CK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { printf("FAIL %s = %d line %d\n", #x, r_, __LINE__); exit(1); } } while (0)
#ifndef W
static int W = 64;
#endif
static PFN_vkGetInstanceProcAddr gipa;
static void sync_point(const char *tag) {
  const char *pre = getenv("POLY_SYNC"); if (!pre) return;
  char r[256], g[256]; snprintf(r, sizeof r, "%s.r%s", pre, tag); snprintf(g, sizeof g, "%s.g%s", pre, tag);
  FILE *f = fopen(r, "w"); if (f) { fprintf(f, "ready\n"); fclose(f); }
  for (int i = 0; i < 600; i++) { if (access(g, F_OK) == 0) break; usleep(100000); }
}
int main(int argc, char **argv) {
  if (getenv("POLY_W")) W = atoi(getenv("POLY_W"));
  const char *order = argc > 1 ? argv[1] : "AB", *pm = argc > 2 ? argv[2] : "line", *cm = argc > 3 ? argv[3] : "none";
  void *lib = dlopen("libvulkan.so.1", RTLD_NOW); gipa = dlsym(lib, "vkGetInstanceProcAddr");
#define I(n) PFN_##n n = (PFN_##n)gipa(inst, #n)
  PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
  VkApplicationInfo ai = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
  VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &ai}; VkInstance inst; CK(ci(&ici, NULL, &inst));
  I(vkEnumeratePhysicalDevices); I(vkCreateDevice); I(vkGetDeviceProcAddr); I(vkGetPhysicalDeviceMemoryProperties);
  uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
  float prio = 1; VkDeviceQueueCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = 0, .queueCount = 1, .pQueuePriorities = &prio};
  VkPhysicalDeviceFeatures feat = {.fillModeNonSolid = VK_TRUE};
  VkPhysicalDeviceVulkan11Features f11 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, .shaderDrawParameters = VK_TRUE}; VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = getenv("POLY_DRAWID") ? &f11 : NULL, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qi, .pEnabledFeatures = &feat}; VkDevice dev; CK(vkCreateDevice(pd, &dci, NULL, &dev));
#define D(n) PFN_##n n = (PFN_##n)vkGetDeviceProcAddr(dev, #n)
  D(vkGetDeviceQueue); D(vkCreateBuffer); D(vkGetBufferMemoryRequirements); D(vkAllocateMemory); D(vkBindBufferMemory); D(vkMapMemory);
  D(vkCreateImage); D(vkGetImageMemoryRequirements); D(vkBindImageMemory); D(vkCreateImageView); D(vkCreateRenderPass); D(vkCreateFramebuffer);
  D(vkCreateShaderModule); D(vkCreatePipelineLayout); D(vkCreateGraphicsPipelines);
  D(vkCreateCommandPool); D(vkAllocateCommandBuffers); D(vkBeginCommandBuffer); D(vkCmdBindPipeline); D(vkCmdBeginRenderPass); D(vkCmdEndRenderPass);
  D(vkCmdBindVertexBuffers); D(vkCmdDraw); D(vkCmdBindIndexBuffer); D(vkCmdDrawIndexed); D(vkCmdDrawIndirect); D(vkCmdDrawIndexedIndirect); D(vkCmdCopyImageToBuffer); D(vkEndCommandBuffer); D(vkQueueSubmit); D(vkDestroyDevice); D(vkCreateFence); D(vkWaitForFences);
  VkQueue q; vkGetDeviceQueue(dev, 0, 0, &q);
  VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
  #define FINDMEM(bits, flags, out) do { out = ~0u; for (uint32_t i_ = 0; i_ < mp.memoryTypeCount; i_++) if (((bits) >> i_ & 1) && (mp.memoryTypes[i_].propertyFlags & (flags)) == (flags)) { out = i_; break; } } while (0)
  /* vertex data: A CCW in left half, B CW in right half (y up in NDC, Vulkan y down: handle by sign) */
  float A[6] = {-0.9f, 0.8f, -0.1f, 0.8f, -0.5f, -0.8f};   /* in Vulkan NDC y down: (-.9,.8)->(-.1,.8)->(-.5,-.8) */
  float B[6] = {0.1f, 0.8f, 0.5f, -0.8f, 0.9f, 0.8f};
  float C[6] = {-0.9f, 0.8f, -0.5f, -0.8f, -0.1f, 0.8f};  /* CW, left */
  float Dd[6] = {0.1f, 0.8f, 0.9f, 0.8f, 0.5f, -0.8f};   /* CCW, right */
  float verts[128]; int nv = 0;
  VkPrimitiveTopology topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  /* quad corners: p0=(-0.8,-0.8) p1=(-0.8,0.8) p2=(0.8,-0.8) p3=(0.8,0.8) (y down) */
  float strip_ccw[8] = {-0.8f,-0.8f, -0.8f,0.8f, 0.8f,-0.8f, 0.8f,0.8f};
  float strip_cw[8]  = {-0.8f,-0.8f, 0.8f,-0.8f, -0.8f,0.8f, 0.8f,0.8f};
  float fan_ccw[8]   = {-0.8f,-0.8f, -0.8f,0.8f, 0.8f,0.8f, 0.8f,-0.8f};
  float fan_cw[8]    = {-0.8f,-0.8f, 0.8f,-0.8f, 0.8f,0.8f, -0.8f,0.8f};
  static const float R6[12] = {0.77532506f,0.0457622409f, -0.148769677f,0.124282241f, -0.323790371f,0.455719709f, -0.692786336f,0.744987369f, -0.597976089f,-0.115324199f, 0.368441582f,0.897110581f};
  if (order[0] == 'R') {
    memcpy(verts, R6, sizeof(R6)); nv = 6; const char *t = getenv("POLY_TOPO");
    if (getenv("POLY_SEL")) { nv = 0; for (const char *c = getenv("POLY_SEL"); *c; c++) { memcpy(verts + nv * 2, R6 + (*c - '0') * 2, 8); nv++; } }
    topo = (t && t[0] == 'f') ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN : (t && t[0] == 'l') ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
  } else
  if (order[0] >= 'S' && order[0] <= 'V') {
    const float *q = order[0]=='S' ? strip_ccw : order[0]=='T' ? strip_cw : order[0]=='U' ? fan_ccw : fan_cw;
    memcpy(verts, q, sizeof(float) * 8); nv = 4; topo = order[0] <= 'T' ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
  } else
  if (nv == 0) for (const char *c = order; *c; c++) { memcpy(verts + nv * 2, *c == 'A' ? A : *c == 'B' ? B : *c == 'C' ? C : Dd, sizeof(A)); nv += 3; }
  if (getenv("POLY_N")) nv = atoi(getenv("POLY_N"));
  if (getenv("POLY_V")) { /* any multiple of 6 numbers: pixel coords, triangle list */
    char *dup = strdup(getenv("POLY_V")), *tok, *sp = NULL; int cnt = 0;
    for (tok = strtok_r(dup, ",", &sp); tok && cnt < 126; tok = strtok_r(NULL, ",", &sp)) verts[cnt++] = (float)atof(tok) / W * 2.0f - 1.0f;
    free(dup); if (cnt >= 6 && cnt % 6 == 0) { nv = cnt / 2; topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; }
  }
  if (getenv("POLY_DX") || getenv("POLY_DY")) { float dx = getenv("POLY_DX") ? atof(getenv("POLY_DX")) : 0, dy = getenv("POLY_DY") ? atof(getenv("POLY_DY")) : 0; for (int i = 0; i < nv; i++) { verts[i * 2] += dx; verts[i * 2 + 1] += dy; } }
  if (getenv("POLY_SC")) { float sc = atof(getenv("POLY_SC")), cx = 0, cy = 0; for (int i = 0; i < nv; i++) { cx += verts[i * 2]; cy += verts[i * 2 + 1]; } cx /= nv; cy /= nv; for (int i = 0; i < nv; i++) { verts[i * 2] = cx + (verts[i * 2] - cx) * sc; verts[i * 2 + 1] = cy + (verts[i * 2 + 1] - cy) * sc; } }
  if (argc > 5 && (argv[5][0] == 'f' || argv[5][0] == 'v')) for (int i = 0; i < nv; i++) verts[i * 2 + 1] = -verts[i * 2 + 1];
  int fv = getenv("POLY_FV") ? atoi(getenv("POLY_FV")) : 0, nv0 = nv; /* firstVertex: dummy leading vertices */
  if (fv) { memmove(verts + fv * 2, verts, nv * 2 * sizeof(float)); memset(verts, 0, fv * 2 * sizeof(float)); nv += fv; }
  int ninst = getenv("POLY_INST") ? atoi(getenv("POLY_INST")) : 1, ndraw = getenv("POLY_NDRAW") ? atoi(getenv("POLY_NDRAW")) : 1;
  if (nv * 2 > 128) { fprintf(stderr, "too many vertices\n"); return 2; }
  VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 2 * sizeof(verts) + (getenv("POLY_BIG") ? 8192 + (size_t)atoi(getenv("POLY_BIG")) * 24 : 0), .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT}; VkBuffer vb; CK(vkCreateBuffer(dev, &bi, NULL, &vb));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(dev, vb, &mr); uint32_t mt; FINDMEM(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mt);
  VkMemoryAllocateInfo mai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = mt}; VkDeviceMemory vm; CK(vkAllocateMemory(dev, &mai, NULL, &vm)); CK(vkBindBufferMemory(dev, vb, vm, 0));
  void *p; CK(vkMapMemory(dev, vm, 0, VK_WHOLE_SIZE, 0, &p)); memcpy(p, verts, sizeof(verts)); { uint32_t flag = getenv("POLY_IFLAG") ? strtoul(getenv("POLY_IFLAG"), NULL, 16) : 0; uint32_t *ix = (uint32_t *)((char *)p + sizeof(verts)); uint16_t *ix16 = (uint16_t *)ix; int fi_ = getenv("POLY_FI") ? atoi(getenv("POLY_FI")) : 0; for (int i = 0; i < nv0; i++) { if (getenv("POLY_I16")) ix16[fi_ + i] = (uint16_t)(i | flag); else ix[fi_ + i] = i | flag; } } if (getenv("POLY_RS")) { static const uint16_t rsi[9] = {0,1,2,3,0xFFFF,2,3,4,5}; uint16_t *x16 = (uint16_t *)((char *)p + sizeof(verts)); for (int i_ = 0; i_ < 9; i_++) x16[i_] = rsi[i_]; } { int aoff = getenv("POLY_AOFF") ? atoi(getenv("POLY_AOFF")) : 0; uint32_t *ic = (uint32_t *)((char *)p + 736 + 16 * aoff / 4 * 0 + 4 * aoff); for (int d_ = 0; d_ < 2; d_++) { uint32_t *c_ = ic + d_ * 4; c_[0] = nv0; c_[1] = ninst; c_[2] = fv; c_[3] = 0; } { uint32_t *ir = (uint32_t *)((char *)p + 900); ir[0] = 9; ir[1] = 1; ir[2] = 0; ir[3] = 0; ir[4] = 0; } for (int d_ = 0; d_ < 2; d_++) { uint32_t *ie = (uint32_t *)((char *)p + 800 + 20 * d_); ie[0] = nv0; ie[1] = ninst; ie[2] = getenv("POLY_FI") ? atoi(getenv("POLY_FI")) : 0; ie[3] = fv; ie[4] = 0; } } if (getenv("POLY_BIG")) { /* K identical triangles: a huge indirect draw whose pixels equal one triangle */ int k_ = atoi(getenv("POLY_BIG")); float *bv = (float *)((char *)p + 8192); for (int i_ = 0; i_ < k_; i_++) memcpy(bv + i_ * 6, verts + fv * 2, 6 * sizeof(float)); nv0 = k_ * 3; fv = 0; for (int d_ = 0; d_ < 2; d_++) { uint32_t *c_ = (uint32_t *)((char *)p + 736 + 4 * 0) + d_ * 4; c_[0] = nv0; c_[2] = 0; } }
  VkBufferCreateInfo rbi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = W * W * 4, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT}; VkBuffer rb; CK(vkCreateBuffer(dev, &rbi, NULL, &rb));
  vkGetBufferMemoryRequirements(dev, rb, &mr); FINDMEM(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mt);
  mai.allocationSize = mr.size; mai.memoryTypeIndex = mt; VkDeviceMemory rm; CK(vkAllocateMemory(dev, &mai, NULL, &rm)); CK(vkBindBufferMemory(dev, rb, rm, 0));
  uint8_t *px; CK(vkMapMemory(dev, rm, 0, VK_WHOLE_SIZE, 0, (void **)&px)); memset(px, 0, W * W * 4);
  VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {W, W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
  VkImage im; CK(vkCreateImage(dev, &ii, NULL, &im)); VkMemoryRequirements imr; vkGetImageMemoryRequirements(dev, im, &imr); FINDMEM(imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mt);
  mai.allocationSize = imr.size; mai.memoryTypeIndex = mt; VkDeviceMemory imm; CK(vkAllocateMemory(dev, &mai, NULL, &imm)); CK(vkBindImageMemory(dev, im, imm, 0));
  VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = ii.format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}}; VkImageView iv; CK(vkCreateImageView(dev, &vi, NULL, &iv));
  VkAttachmentDescription ad = {.format = ii.format, .samples = 1, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE, .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
  VkAttachmentReference ar = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}; VkSubpassDescription sd = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &ar};
  VkSubpassDependency dep = {.srcSubpass = 0, .dstSubpass = VK_SUBPASS_EXTERNAL, .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, .dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT, .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT};
  VkRenderPassCreateInfo rpi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &ad, .subpassCount = 1, .pSubpasses = &sd, .dependencyCount = 1, .pDependencies = &dep}; VkRenderPass rp; CK(vkCreateRenderPass(dev, &rpi, NULL, &rp));
  VkFramebufferCreateInfo fbi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = rp, .attachmentCount = 1, .pAttachments = &iv, .width = W, .height = W, .layers = 1}; VkFramebuffer fb; CK(vkCreateFramebuffer(dev, &fbi, NULL, &fb));
  VkShaderModuleCreateInfo smi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = getenv("POLY_DRAWID") ? sizeof(vs2_spv) : sizeof(vs_spv), .pCode = getenv("POLY_DRAWID") ? vs2_spv : vs_spv}; VkShaderModule vsm; CK(vkCreateShaderModule(dev, &smi, NULL, &vsm));
  smi.codeSize = getenv("POLY_DRAWID") ? sizeof(fs2_spv) : sizeof(fs_spv); smi.pCode = getenv("POLY_DRAWID") ? fs2_spv : fs_spv; VkShaderModule fsm; CK(vkCreateShaderModule(dev, &smi, NULL, &fsm));
  VkPipelineLayoutCreateInfo pli = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; VkPipelineLayout pl; CK(vkCreatePipelineLayout(dev, &pli, NULL, &pl));
  VkPipelineShaderStageCreateInfo st[2] = {{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = vsm, .pName = "main"}, {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = fsm, .pName = "main"}};
  VkVertexInputBindingDescription vbd = {0, 8, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription vad = {0, 0, VK_FORMAT_R32G32_SFLOAT, 0};
  VkPipelineVertexInputStateCreateInfo vis = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbd, .vertexAttributeDescriptionCount = 1, .pVertexAttributeDescriptions = &vad};
  VkPipelineInputAssemblyStateCreateInfo ias = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = topo, .primitiveRestartEnable = (getenv("POLY_RS") && atoi(getenv("POLY_RS")) == 1) ? VK_TRUE : VK_FALSE};
  int flip = argc > 5 && (argv[5][0] == 'f' || argv[5][0] == 'w'); /* 'w': negative viewport height, vertex data unchanged */
  VkViewport vp = {0, 0, W, W, 0, 1}; if (flip) { vp.y = W; vp.height = -W; } VkRect2D sc = {{0, 0}, {W, W}};
  VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp, .scissorCount = 1, .pScissors = &sc};
  VkPolygonMode pmode = pm[0] == 'l' ? VK_POLYGON_MODE_LINE : pm[0] == 'p' ? VK_POLYGON_MODE_POINT : VK_POLYGON_MODE_FILL;
  VkCullModeFlags cull = cm[0] == 'b' ? VK_CULL_MODE_BACK_BIT : cm[0] == 'f' ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE;
  VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = pmode, .cullMode = cull, .frontFace = (argc > 4 && argv[4][0] == 'c' && argv[4][1] == 'w') ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1};
  VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
  VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xf}; VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
  VkGraphicsPipelineCreateInfo gpi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st, .pVertexInputState = &vis, .pInputAssemblyState = &ias, .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cbs, .layout = pl, .renderPass = rp};
  VkPipeline pipe; CK(vkCreateGraphicsPipelines(dev, NULL, 1, &gpi, NULL, &pipe));
  VkCommandPoolCreateInfo cpci = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; CK(vkCreateCommandPool(dev, &cpci, NULL, &cp));
  VkCommandBufferAllocateInfo cbai = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1}; VkCommandBuffer cb; CK(vkAllocateCommandBuffers(dev, &cbai, &cb));
  VkCommandBufferBeginInfo bbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; CK(vkBeginCommandBuffer(cb, &bbi));
  VkClearValue cv = {.color = {{0, 0, 0, 0}}}; VkRenderPassBeginInfo rbg = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = rp, .framebuffer = fb, .renderArea = {{0, 0}, {W, W}}, .clearValueCount = 1, .pClearValues = &cv};
  PFN_vkCmdExecuteCommands vkCmdExecuteCommands_ = (PFN_vkCmdExecuteCommands)vkGetDeviceProcAddr(dev, "vkCmdExecuteCommands"); VkCommandBuffer prim_cb = cb, sec_cb = NULL;
  if (getenv("POLY_SEC")) { VkCommandBufferAllocateInfo sai = cbai; sai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY; CK(vkAllocateCommandBuffers(dev, &sai, &sec_cb));
    VkCommandBufferInheritanceInfo inh = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, .renderPass = rp, .subpass = 0, .framebuffer = fb};
    VkCommandBufferBeginInfo sbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, .pInheritanceInfo = &inh}; CK(vkBeginCommandBuffer(sec_cb, &sbi));
    vkCmdBeginRenderPass(cb, &rbg, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS); cb = sec_cb; }
  else vkCmdBeginRenderPass(cb, &rbg, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe); VkDeviceSize off = getenv("POLY_BIG") ? 8192 : 0; vkCmdBindVertexBuffers(cb, 0, 1, &vb, &off);
  if (getenv("POLY_RS")) { vkCmdBindIndexBuffer(cb, vb, sizeof(verts), VK_INDEX_TYPE_UINT16); if (atoi(getenv("POLY_RS")) == 1) { if (getenv("POLY_INDIRECT")) vkCmdDrawIndexedIndirect(cb, vb, 900, 1, 20); else vkCmdDrawIndexed(cb, 9, 1, 0, 0, 0); } else { vkCmdDrawIndexed(cb, 4, 1, 0, 0, 0); vkCmdDrawIndexed(cb, 4, 1, 5, 0, 0); } } else
  if (getenv("POLY_INDIRECT") && getenv("POLY_INDEXED")) { vkCmdBindIndexBuffer(cb, vb, sizeof(verts), getenv("POLY_I16") ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32); vkCmdDrawIndexedIndirect(cb, vb, 800, ndraw, 20); } else if (getenv("POLY_INDIRECT")) vkCmdDrawIndirect(cb, vb, 736 + 4 * (getenv("POLY_AOFF") ? atoi(getenv("POLY_AOFF")) : 0), ndraw, 16); else if (getenv("POLY_INDEXED")) { vkCmdBindIndexBuffer(cb, vb, sizeof(verts), getenv("POLY_I16") ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32); vkCmdDrawIndexed(cb, nv0, ninst, getenv("POLY_FI") ? atoi(getenv("POLY_FI")) : 0, fv, 0); } else vkCmdDraw(cb, nv0, ninst, fv, 0); if (sec_cb) { CK(vkEndCommandBuffer(sec_cb)); cb = prim_cb; vkCmdExecuteCommands_(cb, 1, &sec_cb); } vkCmdEndRenderPass(cb);
  VkBufferImageCopy bic = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {W, W, 1}}; vkCmdCopyImageToBuffer(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bic); CK(vkEndCommandBuffer(cb));
  VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence f; CK(vkCreateFence(dev, &fci, NULL, &f));
  VkSubmitInfo si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
  sync_point("1"); CK(vkQueueSubmit(q, 1, &si, f)); VkResult r = vkWaitForFences(dev, 1, &f, VK_TRUE, 10ull * 1000000000ull);
  if (r) { printf("wait=%d\n", r); return 2; }
  sync_point("2");
  int left = 0, right = 0; for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) if (px[(y * W + x) * 4] | px[(y * W + x) * 4 + 1]) { if (x < W / 2) left++; else right++; }
  if (getenv("POLY_DUMP")) for (int y_ = 0; y_ < W; y_ += 2) { for (int x_ = 0; x_ < W; x_++) putchar(px[(y_ * W + x_) * 4] | px[(y_ * W + x_) * 4 + 1] | px[(y_ * W + x_) * 4 + 2] ? '#' : '.'); putchar('\n'); }
  printf("order=%s poly=%s cull=%s : left(A,CCW)=%d right(B,CW)=%d\n", order, pm, cm, left, right);
  if (getenv("POLY_FACE")) { int fr = 0, bk = 0; for (int i = 0; i < W * W; i++) { if (px[i * 4]) fr++; if (px[i * 4 + 1]) bk++; } printf("front-facing(red)=%d back-facing(green)=%d\n", fr, bk); }
  if (getenv("PGM")) { FILE *f = fopen(getenv("PGM"), "wb"); fprintf(f, "P5 %d %d 255\n", W, W); for (int i = 0; i < W * W; i++) fputc(px[i * 4] ? 255 : 0, f); fclose(f); }
  if (getenv("ASCII")) for (int y = 0; y < W; y += 2) { for (int x = 0; x < W; x++) putchar(px[(y * W + x) * 4] ? '#' : '.'); putchar('\n'); }
  if (getenv("PVR_DUMP_FL")) vkDestroyDevice(dev, NULL);
  return 0;
}
