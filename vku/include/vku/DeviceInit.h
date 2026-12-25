#pragma once
#include "vku/Device.h"

namespace vku::init
{
	inline const Vector<const char*> s_ValidationLayers         = {"VK_LAYER_KHRONOS_validation"};
	inline const Vector<const char*> s_RequiredDeviceExtensions = {"VK_KHR_swapchain"};

	bool                            CheckValidationLayerSupport(VkState& vk);
	bool                            CheckDeviceExtensionSupport(VkState& vk, VkPhysicalDevice device);
	void                            SetupDebugOutput(VkState& vk);
	void                            CleanupDebugOutput(VkState& vk);
	void                            ListDeviceExtensions(VkState& vk, VkPhysicalDevice physicalDevice);
	void                            PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);
	VkApplicationInfo               CreateAppInfo();
	void                            CreateInstance(VkState& vk);
	void                            CleanupVulkan(VkState& vk);
	QueueFamilyIndices              FindQueueFamilies(VkState& vk, VkPhysicalDevice physicalDevice);
	uint32_t                        AssessDeviceSuitability(VkPhysicalDevice physicalDevice);
	bool                            IsDeviceSuitable(VkState& vk, VkPhysicalDevice physicalDevice);
	void                            PickPhysicalDevice(VkState& vk);
	void                            CreateLogicalDevice(VkState& vk);
	void                            GetQueueHandles(VkState& vk);
	void                            CreateVmaAllocator(VkState& vk);
	void                            GetMaxUsableSampleCount(VkState& vk);
	Vector<VkExtensionProperties>   GetDeviceAvailableExtensions(IAllocator& alloc, VkPhysicalDevice physicalDevice);
	void                            EnableCommonExtensions(VkState& vk);
}  // namespace vku::init
