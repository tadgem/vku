#include "volk.h"
#include "vku/Renderers.h"

#include "imgui.h"
#include "backends/imgui_impl_vulkan.h"
#include "nanovg.h"

bool vku::NanoVGRenderer::Valid() const
{
	return m_VK != nullptr && m_VK->m_NanoVG != nullptr;
}

NVGcontext* vku::NanoVGRenderer::Context() const
{
	return m_VK != nullptr ? m_VK->m_NanoVG : nullptr;
}

void vku::NanoVGRenderer::BeginFrame(float width, float height, float pixelRatio)
{
	VKU_ASSERT(Valid(), "NanoVG renderer requires a valid VkState and context");
	nvgBeginFrame(Context(), width, height, pixelRatio);
}

void vku::NanoVGRenderer::EndFrame()
{
	VKU_ASSERT(Valid(), "NanoVG renderer requires a valid VkState and context");
	nvgEndFrame(Context());
}

bool vku::ImGuiRenderer::Valid() const
{
	return m_VK != nullptr && m_VK->m_LogicalDevice != VK_NULL_HANDLE;
}

void vku::ImGuiRenderer::RenderDrawData(VkCommandBuffer& cmd) const
{
	VKU_ASSERT(Valid(), "ImGui renderer requires a valid VkState");
	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

vku::Im3dRenderer::Im3dRenderer(VkState& vk) : m_VK(&vk)
{
	m_State     = LoadIm3D(vk);
	m_ViewState = AddIm3dForForwardPass(vk, m_State, false);
}

bool vku::Im3dRenderer::Valid() const
{
	return m_VK != nullptr && m_State.m_TriProg.m_Owner != nullptr;
}

void vku::Im3dRenderer::BeginFrame() const
{
	Im3d::NewFrame();
}

void vku::Im3dRenderer::EndFrame() const
{
	Im3d::EndFrame();
}

void vku::Im3dRenderer::Draw(VkCommandBuffer& cmd,
                             uint32_t         frameIndex,
                             const float*     viewProj,
                             uint32_t         width,
                             uint32_t         height,
                             bool             drawText)
{
	VKU_ASSERT(Valid(), "Im3d renderer must be initialized before drawing");
	float* proj = const_cast<float*>(viewProj);
	DrawIm3d(*m_VK, cmd, frameIndex, m_State, m_ViewState, proj, width, height, drawText);
}

void vku::Im3dRenderer::Reset()
{
	m_ViewState.Reset();
	m_State.Reset();
}

vku::VkuIm3dState& vku::Im3dRenderer::State()
{
	return m_State;
}

const vku::VkuIm3dState& vku::Im3dRenderer::State() const
{
	return m_State;
}

vku::VkuIm3dViewState& vku::Im3dRenderer::ViewState()
{
	return m_ViewState;
}

const vku::VkuIm3dViewState& vku::Im3dRenderer::ViewState() const
{
	return m_ViewState;
}
