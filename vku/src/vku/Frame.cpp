#include "volk.h"
#include "vku/Frame.h"

#include "vku/Log.h"
#include "vku/Macros.h"
#include "vku/Swapchain.h"

void vku::init::CreateCommandPool(VkState& vk)
{
	VkCommandPoolCreateInfo createInfo{};
	createInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	createInfo.queueFamilyIndex = vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute];
	createInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

	if (vkCreateCommandPool(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_GraphicsComputeQueueCommandPool) !=
	    VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to create Command Pool!");
	}
}


void vku::init::CreateDescriptorSetAllocator(VkState& vk)
{
	STLAllocator<DescriptorSetAllocator::PoolSizeRatio> ratioAlloc(*vk.m_CPUAllocator);
	Vector<DescriptorSetAllocator::PoolSizeRatio>       ratios(ratioAlloc);
	ratios.push_back({VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0.33f});
	ratios.push_back({VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0.33f});
	ratios.push_back({VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0.33f});
	vk.m_DescriptorSetAllocator.Init(*vk.m_CPUAllocator, vk.m_LogicalDevice, MAX_FRAMES_IN_FLIGHT * 128, ratios);
}


void vku::init::CreateSemaphores(VkState& vk)
{
	// Destroy any existing semaphores first so this can be called again on
	// swapchain recreation. Callers must ensure the device is idle.
	for (auto s : vk.m_ImageAvailableSemaphores)
	{
		if (s != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, s, nullptr);
		}
	}
	for (auto s : vk.m_RenderFinishedSemaphores)
	{
		if (s != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, s, nullptr);
		}
	}
	for (auto s : vk.m_ComputeFinishedSemaphores)
	{
		if (s != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, s, nullptr);
		}
	}
	vk.m_ImageAvailableSemaphores.clear();
	vk.m_RenderFinishedSemaphores.clear();
	vk.m_ComputeFinishedSemaphores.clear();

	// One image-available semaphore per frame in flight (waited by the submit),
	// and one render-finished semaphore per swapchain image (waited by present).
	vk.m_ImageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
	vk.m_ComputeFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
	vk.m_RenderFinishedSemaphores.resize(vk.m_SwapChainImages.size());

	VkSemaphoreCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		if (vkCreateSemaphore(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_ImageAvailableSemaphores[i]) !=
		            VK_SUCCESS ||
		    vkCreateSemaphore(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_ComputeFinishedSemaphores[i]) !=
		            VK_SUCCESS)
		{
			VKU_LOG_ERROR("Failed to create semaphores!");
		}
	}

	for (size_t i = 0; i < vk.m_SwapChainImages.size(); i++)
	{
		if (vkCreateSemaphore(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_RenderFinishedSemaphores[i]) !=
		    VK_SUCCESS)
		{
			VKU_LOG_ERROR("Failed to create render finished semaphores!");
		}
	}
}


void vku::init::CreateFences(VkState& vk)
{
	for (auto f : vk.m_FrameInFlightFences)
	{
		if (f != VK_NULL_HANDLE)
		{
			vkDestroyFence(vk.m_LogicalDevice, f, nullptr);
		}
	}
	for (auto f : vk.m_ComputeInFlightFences)
	{
		if (f != VK_NULL_HANDLE)
		{
			vkDestroyFence(vk.m_LogicalDevice, f, nullptr);
		}
	}
	vk.m_FrameInFlightFences.clear();
	vk.m_ComputeInFlightFences.clear();

	vk.m_FrameInFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
	vk.m_ComputeInFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
	vk.m_ImagesInFlightFences.resize(vk.m_SwapChainImages.size(), VK_NULL_HANDLE);

	VkFenceCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	createInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		if (vkCreateFence(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_FrameInFlightFences[i]) != VK_SUCCESS ||
		    vkCreateFence(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_ComputeInFlightFences[i]) != VK_SUCCESS)
		{
			VKU_LOG_ERROR("Failed to create Fences!");
		}
	}
}


bool vku::init::BeginFrame(VkState& vk)
{
	vk.m_FrameValid = false;

	if (vk.m_SwapChainImageExtent.width == 0 || vk.m_SwapChainImageExtent.height == 0)
	{
		return false;
	}

	vkWaitForFences(vk.m_LogicalDevice, 1, &vk.m_FrameInFlightFences[vk.m_CurrentFrameIndex], VK_TRUE, UINT64_MAX);

	uint32_t imageIndex = 0;
	VkResult result     = vkAcquireNextImageKHR(vk.m_LogicalDevice,
                                            vk.m_SwapChain,
                                            UINT64_MAX,
                                            vk.m_ImageAvailableSemaphores[vk.m_CurrentFrameIndex],
                                            VK_NULL_HANDLE,
                                            &imageIndex);

	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		RecreateSwapChain(vk);
		return false;
	}
	if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
	{
		VKU_LOG_ERROR("VulkanAPI : Failed to acquire swap chain image!");
		return false;
	}

	vk.m_CurrentImageIndex = imageIndex;
	vk.m_FrameValid        = true;
	return true;
}


void vku::init::CreateCommandBuffers(VkState& vk)
{
	vk.m_GraphicsCommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
	vk.m_ComputeCommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

	VkCommandBufferAllocateInfo allocateInfo{};
	allocateInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocateInfo.commandPool        = vk.m_GraphicsComputeQueueCommandPool;
	allocateInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocateInfo.commandBufferCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

	VK_CHECK(vkAllocateCommandBuffers(vk.m_LogicalDevice, &allocateInfo, vk.m_GraphicsCommandBuffers.data()))
	VK_CHECK(vkAllocateCommandBuffers(vk.m_LogicalDevice, &allocateInfo, vk.m_ComputeCommandBuffers.data()))
}


void vku::init::ClearCommandBuffers(VkState& vk)
{
	for (uint32_t i = 0; i < vk.m_GraphicsCommandBuffers.size(); i++)
	{
		vkResetCommandBuffer(vk.m_GraphicsCommandBuffers[i], 0);
	}

	for (uint32_t i = 0; i < vk.m_ComputeCommandBuffers.size(); i++)
	{
		vkResetCommandBuffer(vk.m_ComputeCommandBuffers[i], 0);
	}
}

