#pragma once
#include "vku/Device.h"

namespace vku::init
{
	void CleanupImGui(VkState& vk, bool destroyPool = true);
	void CleanupNanoVG(VkState& vk);
	void InitImGui(VkState& vk);
	void InitNanoVG(VkState& vk);
}  // namespace vku::init
