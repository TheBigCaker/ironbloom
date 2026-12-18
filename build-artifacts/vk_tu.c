#include <vulkan/vulkan_core.h>
#include <stdio.h>
int main(void) {
    printf("header %u\n", (unsigned)VK_HEADER_VERSION);
    printf("api 1.4 %u\n", (unsigned)VK_API_VERSION_1_4);
    printf("sizeof VkApplicationInfo %u\n", (unsigned)sizeof(VkApplicationInfo));
    printf("sizeof VkInstanceCreateInfo %u\n", (unsigned)sizeof(VkInstanceCreateInfo));
    printf("sizeof VkBufferCreateInfo %u\n", (unsigned)sizeof(VkBufferCreateInfo));
    printf("sizeof VkImageCreateInfo %u\n", (unsigned)sizeof(VkImageCreateInfo));
    printf("sizeof VkSubmitInfo %u\n", (unsigned)sizeof(VkSubmitInfo));
    printf("sizeof VkPhysicalDeviceFeatures %u\n", (unsigned)sizeof(VkPhysicalDeviceFeatures));
    printf("sizeof VkAllocationCallbacks %u\n", (unsigned)sizeof(VkAllocationCallbacks));
    printf("sizeof VkMemoryHeap %u\n", (unsigned)sizeof(VkMemoryHeap));
    printf("sizeof VkDeviceSize %u\n", (unsigned)sizeof(VkDeviceSize));
    printf("sizeof VkResult %u\n", (unsigned)sizeof(VkResult));
    printf("sizeof PFN_vkAllocationFunction %u\n", (unsigned)sizeof(PFN_vkAllocationFunction));
    printf("sizeof PFN_vkCreateInstance %u\n", (unsigned)sizeof(PFN_vkCreateInstance));
    printf("sizeof &vkCreateInstance %u\n", (unsigned)sizeof(&vkCreateInstance));
    printf("sizeof &vkAllocateMemory %u\n", (unsigned)sizeof(&vkAllocateMemory));
    printf("enum APP_INFO %u\n", (unsigned)VK_STRUCTURE_TYPE_APPLICATION_INFO);
    printf("enum BUFFER_CREATE %u\n", (unsigned)VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
    printf("enum SUCCESS %d\n", (int)VK_SUCCESS);
    printf("enum ERROR_OUT_OF_HOST_MEMORY %d\n", (int)VK_ERROR_OUT_OF_HOST_MEMORY);
    printf("sizeof VkClearColorValue %u\n", (unsigned)sizeof(VkClearColorValue));
    printf("sizeof VkVertexInputAttributeDescription %u\n", (unsigned)sizeof(VkVertexInputAttributeDescription));
    printf("sizeof VkVideoDecodeH264PictureInfoKHR %u\n", (unsigned)sizeof(VkVideoDecodeH264PictureInfoKHR));
    return 0;
}
