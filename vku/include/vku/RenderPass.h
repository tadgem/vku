#pragma once
#include "vku/Device.h"

namespace vku
{
struct RenderPassInfo
{
	Vector<VkFramebuffer>         m_SwapchainFramebuffers;
	VkRenderPass                  m_RenderPass = VK_NULL_HANDLE;
	Vector<VkRenderPassBeginInfo> m_RenderPassInfos;

	RenderPassInfo(IAllocator& alloc) : m_SwapchainFramebuffers(alloc), m_RenderPassInfos(alloc) {}
};

struct DynamicRenderingInfo
{
	Array<Vector<VkRenderingAttachmentInfoKHR>, MAX_FRAMES_IN_FLIGHT> m_ColourAttachmentInfos;
	Array<Vector<VkRenderingAttachmentInfoKHR>, MAX_FRAMES_IN_FLIGHT> m_DepthAttachmentInfos;
	Array<Vector<VkRenderingAttachmentInfoKHR>, MAX_FRAMES_IN_FLIGHT> m_ResolveAttachmentInfos;
	Vector<VkRenderingInfoKHR>                                        m_RenderingInfos;
};

namespace render_passes
{
	void CreateRenderPass(VkState&                         vk,
	                      VkRenderPass&                    renderPass,
	                      Vector<VkAttachmentDescription>& colourAttachments,
	                      Vector<VkAttachmentDescription>& resolveAttachments,
	                      bool                             hasDepthAttachment = true,
	                      VkAttachmentDescription          depthAttachment    = {},
	                      VkAttachmentLoadOp               attachmentLoadOp   = VK_ATTACHMENT_LOAD_OP_CLEAR);
	void BeginSwapchainRenderPass(VkState& vk, VkCommandBuffer& cmd);
}  // namespace render_passes
}  // namespace vku
