#include "volk.h"
#include "vku/Swapchain.h"

#include "vku/Frame.h"
#include "vku/Log.h"
#include "vku/Macros.h"
#include "vku/RenderPass.h"
#include "vku/Texture.h"
#include "vku/UI.h"
#include "vku/Utils.h"

vku::SwapChainSupportDetais vku::init::GetSwapChainSupportDetails(VkState& vk, VkPhysicalDevice physicalDevice)
{
	SwapChainSupportDetais details(*vk.m_CPUAllocator);

	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, vk.m_Surface, &details.m_Capabilities);

	uint32_t supportedNumberFormats = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, vk.m_Surface, &supportedNumberFormats, nullptr);

	if (supportedNumberFormats > 0)
	{
		details.m_SupportedFormats.resize(supportedNumberFormats);
		vkGetPhysicalDeviceSurfaceFormatsKHR(
		        physicalDevice, vk.m_Surface, &supportedNumberFormats, details.m_SupportedFormats.data());
	}

	uint32_t supportedPresentModes = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, vk.m_Surface, &supportedPresentModes, nullptr);

	if (supportedNumberFormats > 0)
	{
		details.m_SupportedPresentModes.resize(supportedPresentModes);
		vkGetPhysicalDeviceSurfacePresentModesKHR(
		        physicalDevice, vk.m_Surface, &supportedPresentModes, details.m_SupportedPresentModes.data());
	}

	return details;
}


VkSurfaceFormatKHR vku::init::ChooseSwapChainSurfaceFormat(Vector<VkSurfaceFormatKHR> availableFormats)
{
	if (availableFormats.size() == 0)
	{
		VKU_LOG_ERROR(
		        "Could not find any suitable Swapchain Surface Format in "
		        "provided collection!");
	}

	for (auto const& format : availableFormats)
	{
		if (format.format == VK_FORMAT_B8G8R8A8_UNORM)
		{
			return format;
		}
	}

	VKU_LOG_ERROR(
	        "Could not find suitable Swapchain Surface Format in provided "
	        "collection!");
	return availableFormats[0];
}


VkPresentModeKHR vku::init::ChooseSwapChainPresentMode(VkState& vk, Vector<VkPresentModeKHR> availableModes)
{
	if (vk.m_WaitForVerticalSync)
	{
		return VK_PRESENT_MODE_FIFO_KHR;
	}
	for (auto const& presentMode : availableModes)
	{
		if (presentMode == VK_PRESENT_MODE_MAILBOX_KHR)
		{
			return presentMode;
		}
	}
	return VK_PRESENT_MODE_FIFO_KHR;
}


void vku::init::CreateSwapChain(VkState& vk)
{
	SwapChainSupportDetais swapChainDetails = GetSwapChainSupportDetails(vk, vk.m_PhysicalDevice);

	VkSurfaceFormatKHR     format           = ChooseSwapChainSurfaceFormat(swapChainDetails.m_SupportedFormats);
	VkPresentModeKHR       presentMode      = ChooseSwapChainPresentMode(vk, swapChainDetails.m_SupportedPresentModes);
	VkExtent2D             surfaceExtent    = ChooseSwapExtent(vk, swapChainDetails.m_Capabilities);
	// request one more than minimum supported number of images in swap chain
	// from vk-tutorial : "we may sometimes have to wait on the driver to complete
	// internal operations before we can acquire another image to render to.
	// Therefore it is recommended to request at least one more image than the
	// minimum"
	uint32_t               swapChainImageCount = swapChainDetails.m_Capabilities.minImageCount;
	if (swapChainImageCount > swapChainDetails.m_Capabilities.maxImageCount)
	{
		swapChainImageCount = swapChainDetails.m_Capabilities.maxImageCount;
	}

	VkSwapchainCreateInfoKHR createInfo{};
	createInfo.sType              = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	createInfo.surface            = vk.m_Surface;
	createInfo.minImageCount      = swapChainImageCount;
	createInfo.clipped            = VK_TRUE;
	createInfo.imageFormat        = format.format;
	createInfo.imageColorSpace    = format.colorSpace;
	createInfo.presentMode        = presentMode;
	createInfo.imageExtent        = surfaceExtent;
	// This is always 1 unless you are developing a stereoscopic 3D application
	createInfo.imageArrayLayers   = 1;
	createInfo.imageUsage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

	uint32_t queueFamilyIndices[] = {vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute],
	                                 vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::Present]};

	if (vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute] !=
	    vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::Present])
	{
		createInfo.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
		createInfo.queueFamilyIndexCount = 2;
		createInfo.pQueueFamilyIndices   = queueFamilyIndices;
	}
	else
	{
		createInfo.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
		createInfo.queueFamilyIndexCount = 0;
		createInfo.pQueueFamilyIndices   = nullptr;
	}
	// flip, rotate, if specified possible in capabilities.
	createInfo.preTransform   = swapChainDetails.m_Capabilities.currentTransform;
	// specifies if the alpha channel should be used for blending with other
	// windows in the window system. You'll almost always want to simply ignore
	// the alpha channel, hence OPAQUE_BIT_KHR.
	createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	createInfo.oldSwapchain   = VK_NULL_HANDLE;

	if (vkCreateSwapchainKHR(vk.m_LogicalDevice, &createInfo, nullptr, &vk.m_SwapChain) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to create swapchain.");
	}

	vkGetSwapchainImagesKHR(vk.m_LogicalDevice, vk.m_SwapChain, &swapChainImageCount, nullptr);
	vk.m_SwapChainImages.resize(swapChainImageCount);
	vkGetSwapchainImagesKHR(vk.m_LogicalDevice, vk.m_SwapChain, &swapChainImageCount, vk.m_SwapChainImages.data());

	vk.m_SwapChainImageFormat = format.format;
	vk.m_SwapChainImageExtent = surfaceExtent;
}


void vku::init::CreateSwapChainFramebuffers(VkState& vk)
{
	vk.m_SwapChainFramebuffers.resize(vk.m_SwapChainImageViews.size());

	for (uint32_t i = 0; i < vk.m_SwapChainImageViews.size(); i++)
	{
		Vector<VkImageView> attachments(*vk.m_CPUAllocator);

		if (vk.m_UseSwapchainMsaa)
		{
			attachments.resize(3);
			attachments[0] = vk.m_SwapChainColourImageView;
			attachments[1] = vk.m_SwapChainDepthImageView;
			attachments[2] = vk.m_SwapChainImageViews[i];
		}
		else
		{
			attachments.resize(2);
			attachments[0] = vk.m_SwapChainImageViews[i];
			attachments[1] = vk.m_SwapChainDepthImageView;
		}

		textures::CreateFramebuffer(vk,
		                            attachments,
		                            vk.m_SwapchainImageRenderPass,
		                            vk.m_SwapChainImageExtent,
		                            vk.m_SwapChainFramebuffers[i]);
	}
}


void vku::init::CreateSwapChainImageViews(VkState& vk)
{
	vk.m_SwapChainImageViews.resize(vk.m_SwapChainImages.size());

	for (uint32_t i = 0; i < vk.m_SwapChainImages.size(); i++)
	{
		textures::CreateImageView(vk,
		                          vk.m_SwapChainImages[i],
		                          vk.m_SwapChainImageFormat,
		                          1,
		                          VK_IMAGE_ASPECT_COLOR_BIT,
		                          vk.m_SwapChainImageViews[i]);
	}
}


void vku::init::CleanupSwapChain(VkState& vk)
{
	for (size_t i = 0; i < vk.m_SwapChainFramebuffers.size(); i++)
	{
		vkDestroyFramebuffer(vk.m_LogicalDevice, vk.m_SwapChainFramebuffers[i], nullptr);
	}
	for (size_t i = 0; i < vk.m_SwapChainImageViews.size(); i++)
	{
		vkDestroyImageView(vk.m_LogicalDevice, vk.m_SwapChainImageViews[i], nullptr);
	}

	vkDestroyImageView(vk.m_LogicalDevice, vk.m_SwapChainColourImageView, nullptr);
	vkDestroyImage(vk.m_LogicalDevice, vk.m_SwapChainColourImage, nullptr);
	vkFreeMemory(vk.m_LogicalDevice, vk.m_SwapChainColourImageMemory, nullptr);

	vkDestroyImageView(vk.m_LogicalDevice, vk.m_SwapChainDepthImageView, nullptr);
	vkDestroyImage(vk.m_LogicalDevice, vk.m_SwapChainDepthImage, nullptr);
	vkFreeMemory(vk.m_LogicalDevice, vk.m_SwapChainDepthImageMemory, nullptr);

	vkDestroySwapchainKHR(vk.m_LogicalDevice, vk.m_SwapChain, nullptr);
}


void vku::init::RecreateSwapChain(VkState& vk)
{
	VKU_LOG_INFO("VulkanAPI : Recreating Swapchain");
	while (vkDeviceWaitIdle(vk.m_LogicalDevice) != VK_SUCCESS)
		;

	CleanupSwapChain(vk);
	CleanupImGui(vk, false);
	CleanupNanoVG(vk);

	CreateSwapChain(vk);
	CreateSwapChainImageViews(vk);
	CreateSwapChainColourTexture(vk, vk.m_UseSwapchainMsaa);
	CreateSwapChainDepthTexture(vk, vk.m_UseSwapchainMsaa);
	CreateSwapChainFramebuffers(vk);
	CreateSemaphores(vk);
	CreateFences(vk);

	InitImGui(vk);
	InitNanoVG(vk);
}


void vku::init::CreateSwapChainColourTexture(VkState& vk, bool enableMsaa)
{
	VkSampleCountFlagBits sampleCount = VK_SAMPLE_COUNT_1_BIT;

	if (enableMsaa)
	{
		sampleCount = vk.m_MaxMsaaSamples;
	}

	textures::CreateImage(vk,
	                      vk.m_SwapChainImageExtent.width,
	                      vk.m_SwapChainImageExtent.height,
	                      1,
	                      sampleCount,
	                      vk.m_SwapChainImageFormat,
	                      VK_IMAGE_TILING_OPTIMAL,
	                      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
	                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
	                      vk.m_SwapChainColourImage,
	                      vk.m_SwapChainColourImageMemory);

	textures::CreateImageView(vk,
	                          vk.m_SwapChainColourImage,
	                          vk.m_SwapChainImageFormat,
	                          1,
	                          VK_IMAGE_ASPECT_COLOR_BIT,
	                          vk.m_SwapChainColourImageView);
}


void vku::init::CreateSwapChainDepthTexture(VkState& vk, bool enableMsaa)
{
	VkFormat              depthFormat = utils::FindDepthFormat(vk);

	VkSampleCountFlagBits sampleCount = VK_SAMPLE_COUNT_1_BIT;

	if (enableMsaa)
	{
		sampleCount = vk.m_MaxMsaaSamples;
	}

	textures::CreateImage(vk,
	                      vk.m_SwapChainImageExtent.width,
	                      vk.m_SwapChainImageExtent.height,
	                      1,
	                      sampleCount,
	                      depthFormat,
	                      VK_IMAGE_TILING_OPTIMAL,
	                      VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
	                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
	                      vk.m_SwapChainDepthImage,
	                      vk.m_SwapChainDepthImageMemory);

	textures::CreateImageView(
	        vk, vk.m_SwapChainDepthImage, depthFormat, 1, VK_IMAGE_ASPECT_DEPTH_BIT, vk.m_SwapChainDepthImageView);
	textures::TransitionImageLayout(vk,
	                                vk.m_SwapChainDepthImage,
	                                depthFormat,
	                                1,
	                                VK_IMAGE_LAYOUT_UNDEFINED,
	                                VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
}


VkExtent2D vku::init::ChooseSwapExtent(VkState& vk, VkSurfaceCapabilitiesKHR& surfaceCapabilities)
{
	if (surfaceCapabilities.currentExtent.width != UINT32_MAX)
	{
		return surfaceCapabilities.currentExtent;
	}
	else
	{
		return vk.m_Backend->GetSurfaceExtent(vk, surfaceCapabilities);
	}
}

