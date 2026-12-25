#pragma once
#include "vku/Device.h"

namespace vku::init
{
	void CreateCommandPool(VkState& vk);
	void CreateDescriptorSetAllocator(VkState& vk);
	void CreateSemaphores(VkState& vk);
	void CreateFences(VkState& vk);
	void CreateCommandBuffers(VkState& vk);
	void ClearCommandBuffers(VkState& vk);
	bool BeginFrame(VkState& vk);
}  // namespace vku::init
