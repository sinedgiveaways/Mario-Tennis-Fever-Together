// The game's button-prompt pictures per player (pad_icons.h): our Xbox and PlayStation icons as images of their own, and
// which of the game's images are prompt pictures. vk_texture.c notes each prompt picture at its upload (the game's own
// blocks stay in it: the Nintendo icons); vk_exec_draw.c swaps its view, at each draw that samples it, for the view of
// our image for the controller of the player whose screen the draw is on.
//
// Images: BC4 86x86, one level, made and uploaded once in the upload batch, at the first prompt picture's upload. They
// live for the run.
#include <string.h>

#include "host.h"
#include "input.h"
#include "pad_icons.h"
#include "vk.h"

enum { ICONS = 6, DEVS = 2, NOTED = 16, SIZE = 86, BLOCKS = (SIZE + 3) / 4 * ((SIZE + 3) / 4) * 8 };
static struct { VkImage image; VmaAllocation alloc; } g_img[ICONS][DEVS];   // [icon][0 Xbox, 1 PlayStation]
static int g_made;
static struct { VkImage image; int icon; } g_noted[NOTED];   // the game's prompt pictures (texture lock held)
static volatile int g_n;

static void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                               .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                               .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
                               .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                               .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
                               .oldLayout = from, .newLayout = to, .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .image = img,
                               .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static void make(void) {
    VkCtx *c = vk_ctx();
    if (!c) return;
    g_made = 1;
    VkCommandBuffer cb = vk_upload_begin();
    for (int i = 0; i < ICONS; i++)
        for (int d = 0; d < DEVS; d++) {
            VkImageCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
                                    .format = VK_FORMAT_BC4_UNORM_BLOCK, .extent = {SIZE, SIZE, 1}, .mipLevels = 1,
                                    .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
                                    .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                                    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
            VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
            if (vmaCreateImage(c->vma, &ci, &ai, &g_img[i][d].image, &g_img[i][d].alloc, NULL) != VK_SUCCESS) {
                g_img[i][d].image = VK_NULL_HANDLE;
                continue;
            }
            VkBuffer sb;
            uint8_t *stg = vk_staging(BLOCKS, &sb, NULL);
            pad_icon_bc4(i, d ? INPUT_DEV_PLAYSTATION : INPUT_DEV_XBOX, stg, BLOCKS);
            barrier(cb, g_img[i][d].image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
            VkBufferImageCopy rg = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {SIZE, SIZE, 1}};
            vkCmdCopyBufferToImage(cb, sb, g_img[i][d].image, VK_IMAGE_LAYOUT_GENERAL, 1, &rg);
            barrier(cb, g_img[i][d].image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
        }
    vk_upload_end();
    rt_log("vk: the button prompt pictures for Xbox and PlayStation controllers made");
}

void vk_pad_icon_note(VkImage image, int icon) {
    if (!g_made) make();
    for (int i = 0; i < g_n; i++)
        if (g_noted[i].image == image) { g_noted[i].icon = icon; return; }
    if (g_n < NOTED) g_noted[g_n].image = image, g_noted[g_n].icon = icon, __atomic_store_n(&g_n, g_n + 1, __ATOMIC_RELEASE);
}

void vk_pad_icon_forget(VkImage image) {
    for (int i = 0; i < g_n; i++)
        if (g_noted[i].image == image) {
            g_noted[i] = g_noted[g_n - 1];
            __atomic_store_n(&g_n, g_n - 1, __ATOMIC_RELEASE);
            return;
        }
}

int vk_pad_icon_of(VkImage image) {
    int n = __atomic_load_n(&g_n, __ATOMIC_ACQUIRE);
    for (int i = 0; i < n; i++)
        if (g_noted[i].image == image) return g_noted[i].icon;
    return -1;
}

VkImage vk_pad_icon_image(int icon, int dev) {
    if (icon < 0 || icon >= ICONS) return VK_NULL_HANDLE;
    if (dev == INPUT_DEV_XBOX) return g_img[icon][0].image;
    if (dev == INPUT_DEV_PLAYSTATION) return g_img[icon][1].image;
    return VK_NULL_HANDLE;   // Nintendo: the game's own picture
}
