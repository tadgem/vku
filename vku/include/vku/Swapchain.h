#pragma once
#include "vku/Device.h"

namespace vku
{
struct SwapChainSupportDetais
{
	VkSurfaceCapabilitiesKHR   m_Capabilities{};
	Vector<VkSurfaceFormatKHR> m_SupportedFormats;
	Vector<VkPresentModeKHR>   m_SupportedPresentModes;

	SwapChainSupportDetais(IAllocator& alloc) : m_SupportedFormats(alloc), m_SupportedPresentModes(alloc) {}
};

namespace init
{
	SwapChainSupportDetais GetSwapChainSupportDetails(VkState& vk, VkPhysicalDevice physicalDevice);
	VkSurfaceFormatKHR      ChooseSwapChainSurfaceFormat(Vector<VkSurfaceFormatKHR> availableFormats);
	VkPresentModeKHR        ChooseSwapChainPresentMode(VkState& vk, Vector<VkPresentModeKHR> availableModes);
	void                    CreateSwapChain(VkState& vk);
	void                    CreateSwapChainImageViews(VkState& vk);
	void                    CreateSwapChainFramebuffers(VkState& vk);
	void                    CleanupSwapChain(VkState& vk);
	void                    RecreateSwapChain(VkState& vk);
	void                    CreateSwapChainColourTexture(VkState& vk, bool enableMsaa = false);
	void                    CreateSwapChainDepthTexture(VkState& vk, bool enableMsaa = false);
	VkExtent2D              ChooseSwapExtent(VkState& vk, VkSurfaceCapabilitiesKHR& surfaceCapabilities);
}  // namespace init
}  // namespace vku
