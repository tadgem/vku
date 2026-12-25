#pragma once
#include "Mesh.h"
#include "Texture.h"
#include "vku/DeviceInit.h"
#include "vku/Frame.h"
#include "vku/Swapchain.h"
#include "vku/UI.h"
#include "vku/RenderPass.h"

namespace vku
{
namespace init
{
	void Cleanup(VkState& vk);
	void InitVulkan(VkState& vk, bool enableSwapchainMsaa = false);
	void CreateBuiltInRenderPasses(VkState& vk);
	void Quit(VkState& vk);

	// Owns the VkState in stable storage so resources created during creation
	// keep a valid owner pointer for their entire lifetime.
	template <typename _BackendTy, typename _AllocatorType = MallocAllocator>
	Unique<VkState> CreateOwned(const char* appName,
	                            uint32_t    width,
	                            uint32_t    height,
	                            bool        enableSwapchainMsaa,
	                            bool        enableValidation = true)
	{
		static_assert(std::is_base_of<VkBackend, _BackendTy>::value, "Backend must inherit from VkBackend");
		static_assert(std::is_base_of<IAllocator, _AllocatorType>::value, "Allocator must inherit from IAllocator");
		auto             alloc = VKU_MEMORY_NS::make_unique<_AllocatorType>();
		auto             vk    = VKU_MEMORY_NS::make_unique<VkState>(*alloc);
		vk->m_UseValidation    = enableValidation;
		vk->m_CPUAllocator     = VKU_MEMORY_NS::move(alloc);
		vk->m_AppName          = String(appName, *vk->m_CPUAllocator);
		vk->m_Backend          = VKU_MEMORY_NS::make_unique<_BackendTy>();
		vk->m_Backend->CreateWindowVKU(*vk, width, height);
		InitVulkan(*vk, enableSwapchainMsaa);
		vk->m_MaxFramebufferExtent = vk->m_Backend->GetMaxFramebufferResolution(*vk);
		vk->m_RunComputeCommands   = false;
		InitImGui(*vk);
		InitNanoVG(*vk);
		Texture::InitDefaultTexture(*vk);
		Mesh::InitBuiltInMeshes(*vk);

		return vk;
	}

	// Legacy value-returning factory. Prefer CreateOwned so the VkState address
	// stays stable for owner-aware RAII resources.
	template <typename _BackendTy, typename _AllocatorType = MallocAllocator>
	VkState Create(const char* appName,
	               uint32_t    width,
	               uint32_t    height,
	               bool        enableSwapchainMsaa,
	               bool        enableValidation = true)
	{
		static_assert(std::is_base_of<VkBackend, _BackendTy>::value, "Backend must inherit from VkBackend");
		static_assert(std::is_base_of<IAllocator, _AllocatorType>::value, "Allocator must inherit from IAllocator");
		auto    alloc = VKU_MEMORY_NS::make_unique<_AllocatorType>();
		VkState vk(*alloc);
		vk.m_UseValidation = enableValidation;
		vk.m_CPUAllocator  = VKU_MEMORY_NS::move(alloc);
		vk.m_AppName       = String(appName, *vk.m_CPUAllocator);
		vk.m_Backend       = VKU_MEMORY_NS::make_unique<_BackendTy>();
		vk.m_Backend->CreateWindowVKU(vk, width, height);
		InitVulkan(vk, enableSwapchainMsaa);
		vk.m_MaxFramebufferExtent = vk.m_Backend->GetMaxFramebufferResolution(vk);
		vk.m_RunComputeCommands   = false;
		InitImGui(vk);
		InitNanoVG(vk);
		Texture::InitDefaultTexture(vk);
		Mesh::InitBuiltInMeshes(vk);

		return vk;
	}
}  // namespace init

}  // namespace vku
