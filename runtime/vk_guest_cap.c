// GameShare: each guest's own picture to that guest's browser. The game draws each guest's view into the textures of a
// window of its own (ov_net.c stpl_guest_window, nvn_api_obj.c nvnQueuePresentTexture); when the stream wants one
// (webplay_guest_take) its present comes here instead of the host's screen. The picture is scaled into a small image
// and copied into a mapped buffer by a command buffer of its own on gfx_queue, after the game's work on it in queue
// order; nobody waits for it: the next call hands the newest finished copy to the stream (webplay_push_guest_video),
// one or two pictures later. A ring of RING copies per guest: when all are still on the GPU, this picture is let go.
//
// Threads: the game's thread (synchronous replay) or the replay thread (MTF_REPLAY_ASYNC, vk_backend.c), one at a
// time; vk_guest_cap_release (device idle, gfx_window_release_vk) takes the same lock.
#include <string.h>

#include "gfx.h"
#include "host.h"
#include "nvn_api.h"
#include "platform/platform.h"
#include "stream/stream.h"
#include "vk.h"

enum { GUESTS = 3, RING = 3 };
typedef struct {
    VkCommandBuffer cb;
    VkFence fence;
    VkImage img;
    VmaAllocation img_alloc;
    VkBuffer buf;
    VmaAllocation buf_alloc;
    uint8_t *ptr;
    VkFormat fmt;
    int w, h, pending;
    uint64_t seq;
} Slot;
static PlatMutex g_lock = PLAT_MUTEX_INIT;
static VkCommandPool g_pool;
static Slot g_slot[GUESTS][RING];
static uint64_t g_seq;
static int g_said[GUESTS];

static void slot_free(VkCtx *c, Slot *s) {
    if (s->img) vmaDestroyImage(c->vma, s->img, s->img_alloc);
    if (s->buf) vmaDestroyBuffer(c->vma, s->buf, s->buf_alloc);
    s->img = VK_NULL_HANDLE, s->buf = VK_NULL_HANDLE, s->ptr = NULL, s->w = s->h = 0, s->pending = 0;
}

// The slot's image and buffer at w x h in fmt (made again when they change; the slot is idle).
static int slot_ready(VkCtx *c, Slot *s, int w, int h, VkFormat fmt) {
    if (!g_pool) {
        VkCommandPoolCreateInfo pci = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                                       .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
                                       .queueFamilyIndex = c->gfx_family};
        if (vkCreateCommandPool(c->device, &pci, NULL, &g_pool) != VK_SUCCESS) return g_pool = VK_NULL_HANDLE, 0;
    }
    if (!s->cb) {
        VkCommandBufferAllocateInfo ai = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = g_pool,
                                          .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1};
        if (vkAllocateCommandBuffers(c->device, &ai, &s->cb) != VK_SUCCESS) return s->cb = VK_NULL_HANDLE, 0;
    }
    if (!s->fence) {
        VkFenceCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT};
        if (vkCreateFence(c->device, &fi, NULL, &s->fence) != VK_SUCCESS) return s->fence = VK_NULL_HANDLE, 0;
    }
    if (s->buf && (s->w != w || s->h != h || s->fmt != fmt)) slot_free(c, s);
    if (s->buf) return 1;
    VkImageCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = fmt,
                            .extent = {(uint32_t)w, (uint32_t)h, 1}, .mipLevels = 1, .arrayLayers = 1,
                            .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
                            .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
    VmaAllocationCreateInfo ia = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ci, &ia, &s->img, &s->img_alloc, NULL) != VK_SUCCESS) return s->img = VK_NULL_HANDLE, 0;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = (VkDeviceSize)w * h * 4,
                             .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT};
    VmaAllocationCreateInfo ba = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VmaAllocationInfo info = {0};
    if (vmaCreateBuffer(c->vma, &bi, &ba, &s->buf, &s->buf_alloc, &info) != VK_SUCCESS || !info.pMappedData) {
        if (s->buf) vmaDestroyBuffer(c->vma, s->buf, s->buf_alloc);
        s->buf = VK_NULL_HANDLE;
        slot_free(c, s);
        return 0;
    }
    s->ptr = info.pMappedData, s->w = w, s->h = h, s->fmt = fmt;
    return 1;
}

static void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 s0,
                    VkAccessFlags2 a0, VkPipelineStageFlags2 s1, VkAccessFlags2 a1) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = s0, .srcAccessMask = a0,
                               .dstStageMask = s1, .dstAccessMask = a1, .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static int is_srgb(VkFormat f) {
    return f == VK_FORMAT_R8G8B8A8_SRGB || f == VK_FORMAT_B8G8R8A8_SRGB || f == VK_FORMAT_A8B8G8R8_SRGB_PACK32;
}

volatile uint64_t vk_guest_target_addr[3];

void vk_guest_picture(const tex_t *t, const int crop[4], int guest, int w, int h) {
    if (guest < 0 || guest >= GUESTS) return;
    VkCtx *c = vk_ctx();
    if (!c) return;
    const VkTexImage *img = vk_texture_get(t);
    if (!img || !(img->aspect & VK_IMAGE_ASPECT_COLOR_BIT)) return;
    __atomic_store_n(&vk_guest_target_addr[guest], img->addr, __ATOMIC_RELAXED);   // its passes' prompts: that guest's
    int sx = 0, sy = 0, sw = (int)img->width, sh = (int)img->height;
    if (crop && crop[2] > 0 && crop[3] > 0) {
        sx = crop[0] < 0 ? 0 : crop[0], sy = crop[1] < 0 ? 0 : crop[1];
        sw = crop[2], sh = crop[3];
        if (sx + sw > (int)img->width) sw = (int)img->width - sx;
        if (sy + sh > (int)img->height) sh = (int)img->height - sy;
    }
    if (sw <= 0 || sh <= 0) return;
    // never larger than the picture, even sizes for the encoders
    if (w > sw) w = sw;
    if (h > sh) h = sh;
    w &= ~1, h &= ~1;
    if (w <= 0 || h <= 0) return;
    VkFormat fmt = is_srgb(img->format) ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;

    plat_mutex_lock(&g_lock);
    Slot *ring = g_slot[guest];
    // the newest finished copy goes to the stream; the older finished ones are let go
    Slot *done = NULL;
    for (int i = 0; i < RING; i++) {
        Slot *s = &ring[i];
        if (!s->pending || vkGetFenceStatus(c->device, s->fence) != VK_SUCCESS) continue;
        if (!done || s->seq > done->seq) done = s;
    }
    if (done) {
        vmaInvalidateAllocation(c->vma, done->buf_alloc, 0, VK_WHOLE_SIZE);
        webplay_push_guest_video(guest, done->ptr, done->w, done->h, done->w * 4, 1);
        uint64_t upto = done->seq;
        for (int i = 0; i < RING; i++)
            if (ring[i].pending && ring[i].seq <= upto && vkGetFenceStatus(c->device, ring[i].fence) == VK_SUCCESS)
                ring[i].pending = 0;
    }
    Slot *s = NULL;
    for (int i = 0; i < RING && !s; i++)
        if (!ring[i].pending) s = &ring[i];
    if (!s || !slot_ready(c, s, w, h, fmt)) { plat_mutex_unlock(&g_lock); return; }   // all on the GPU: let it go

    VkCommandBuffer cb = s->cb;
    vkResetFences(c->device, 1, &s->fence);
    vkResetCommandBuffer(cb, 0);
    VkCommandBufferBeginInfo bi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                                   .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    vkBeginCommandBuffer(cb, &bi);
    // the game's images stay in GENERAL: its earlier writes become visible to the blit, its later ones wait for it
    barrier(cb, img->image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    barrier(cb, s->img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkImageBlit region = {.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                          .srcOffsets = {{sx, sy, 0}, {sx + sw, sy + sh, 1}},
                          .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .dstOffsets = {{0, 0, 0}, {w, h, 1}}};
    vkCmdBlitImage(cb, img->image, VK_IMAGE_LAYOUT_GENERAL, s->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region,
                   VK_FILTER_LINEAR);
    barrier(cb, img->image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
    barrier(cb, s->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT,
            VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy bc = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {(uint32_t)w, (uint32_t)h, 1}};
    vkCmdCopyImageToBuffer(cb, s->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s->buf, 1, &bc);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                           .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
                           .dstAccessMask = VK_ACCESS_2_HOST_READ_BIT};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &d);
    vkEndCommandBuffer(cb);

    vk_upload_flush(0);   // an upload vk_texture_get just recorded goes before the blit
    VkCommandBufferSubmitInfo cbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, .commandBuffer = cb};
    VkSubmitInfo2 si = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2, .commandBufferInfoCount = 1, .pCommandBufferInfos = &cbi};
    vk_queue_lock();
    VkResult r = vkQueueSubmit2(c->gfx_queue, 1, &si, s->fence);
    vk_queue_unlock();
    if (r == VK_SUCCESS) {
        s->pending = 1, s->seq = ++g_seq;
        if (!g_said[guest]) {
            g_said[guest] = 1;
            rt_log("vk: GameShare guest %d's picture to its browser: %dx%d of %dx%d (format %d)", guest, w, h, sw, sh,
                   (int)img->format);
        }
    } else {
        vk_device_fault_report(r);
        rt_log("vk: GameShare guest %d's picture: submit failed (%d)", guest, (int)r);
    }
    plat_mutex_unlock(&g_lock);
}

void vk_guest_cap_release(void) {
    VkCtx *c = vk_ctx();
    plat_mutex_lock(&g_lock);
    if (c) {
        for (int g = 0; g < GUESTS; g++)
            for (int i = 0; i < RING; i++) {
                Slot *s = &g_slot[g][i];
                slot_free(c, s);
                if (s->fence) vkDestroyFence(c->device, s->fence, NULL);
                s->fence = VK_NULL_HANDLE, s->cb = VK_NULL_HANDLE;
            }
        if (g_pool) vkDestroyCommandPool(c->device, g_pool, NULL);   // frees the command buffers
        g_pool = VK_NULL_HANDLE;
    }
    plat_mutex_unlock(&g_lock);
}
