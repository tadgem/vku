#include "volk.h"
#include "vku/Init.h"

#include "VulkanMemoryAllocator.h"
#include "vku/Log.h"
#include "vku/Macros.h"
#include "vku/Mesh.h"
#include "vku/RenderPass.h"
#include "vku/Texture.h"

void vku::init::Cleanup(VkState& vk)
{
	Texture::FreeDefaultTexture(vk);
	Mesh::FreeBuiltInMeshes(vk);
	CleanupImGui(vk);
	CleanupNanoVG(vk);
	vk.m_Backend->CleanupWindow(vk);
	CleanupVulkan(vk);
}


void vku::init::InitVulkan(VkState& vk, bool enableSwapchainMsaa)
{
	vk.m_CurrentFrameIndex = 0;
	vk.m_CurrentImageIndex = 0;
	vk.m_FrameValid        = false;
	vk.m_UseSwapchainMsaa  = enableSwapchainMsaa;
	VK_CHECK(volkInitialize());
	CreateInstance(vk);
	SetupDebugOutput(vk);
	vk.m_Backend->CreateSurface(vk);
	PickPhysicalDevice(vk);
	CreateLogicalDevice(vk);
	GetMaxUsableSampleCount(vk);
	GetQueueHandles(vk);
	CreateCommandPool(vk);
	CreateSwapChain(vk);
	CreateSwapChainImageViews(vk);
	CreateSwapChainDepthTexture(vk, vk.m_UseSwapchainMsaa);
	CreateSwapChainColourTexture(vk, vk.m_UseSwapchainMsaa);
	CreateBuiltInRenderPasses(vk);
	CreateSwapChainFramebuffers(vk);
	CreateDescriptorSetAllocator(vk);
	CreateSemaphores(vk);
	CreateFences(vk);
	CreateCommandBuffers(vk);
	CreateVmaAllocator(vk);
}


void vku::init::CleanupVulkan(VkState& vk)
{
	vmaDestroyAllocator(vk.m_Allocator);
	CleanupSwapChain(vk);

	vk.m_DescriptorSetAllocator.Free(vk.m_LogicalDevice);

	if (vk.m_UseValidation)
	{
		CleanupDebugOutput(vk);
	}
	for (size_t i = 0; i < vk.m_ImageAvailableSemaphores.size(); i++)
	{
		if (vk.m_ImageAvailableSemaphores[i] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, vk.m_ImageAvailableSemaphores[i], nullptr);
		}
	}
	for (size_t i = 0; i < vk.m_RenderFinishedSemaphores.size(); i++)
	{
		if (vk.m_RenderFinishedSemaphores[i] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, vk.m_RenderFinishedSemaphores[i], nullptr);
		}
	}
	for (size_t i = 0; i < vk.m_ComputeFinishedSemaphores.size(); i++)
	{
		if (vk.m_ComputeFinishedSemaphores[i] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(vk.m_LogicalDevice, vk.m_ComputeFinishedSemaphores[i], nullptr);
		}
	}
	for (size_t i = 0; i < vk.m_FrameInFlightFences.size(); i++)
	{
		if (vk.m_FrameInFlightFences[i] != VK_NULL_HANDLE)
		{
			vkDestroyFence(vk.m_LogicalDevice, vk.m_FrameInFlightFences[i], nullptr);
		}
	}
	for (size_t i = 0; i < vk.m_ComputeInFlightFences.size(); i++)
	{
		if (vk.m_ComputeInFlightFences[i] != VK_NULL_HANDLE)
		{
			vkDestroyFence(vk.m_LogicalDevice, vk.m_ComputeInFlightFences[i], nullptr);
		}
	}

	vkDestroyCommandPool(vk.m_LogicalDevice, vk.m_GraphicsComputeQueueCommandPool, nullptr);
	vkDestroyRenderPass(vk.m_LogicalDevice, vk.m_SwapchainImageRenderPass, nullptr);
	if (vk.m_ImGuiRenderPass != VK_NULL_HANDLE)
	{
		vkDestroyRenderPass(vk.m_LogicalDevice, vk.m_ImGuiRenderPass, nullptr);
		vk.m_ImGuiRenderPass = VK_NULL_HANDLE;
	}

	vkDestroySurfaceKHR(vk.m_Instance, vk.m_Surface, nullptr);
	vkDestroyDevice(vk.m_LogicalDevice, nullptr);
	vkDestroyInstance(vk.m_Instance, nullptr);
}


void vku::init::Quit(vku::VkState& vk)
{
	vk.m_ShouldRun = false;

	if (vk.m_LogicalDevice == VK_NULL_HANDLE)
	{
		return;
	}

	vkDeviceWaitIdle(vk.m_LogicalDevice);

	Texture::FreeDefaultTexture(vk);
	Mesh::FreeBuiltInMeshes(vk);
	CleanupNanoVG(vk);
	CleanupImGui(vk);
	CleanupVulkan(vk);
	if (vk.m_Backend)
	{
		vk.m_Backend->CleanupWindow(vk);
	}

	vk.m_LogicalDevice = VK_NULL_HANDLE;
	vk.m_Instance      = VK_NULL_HANDLE;
}
