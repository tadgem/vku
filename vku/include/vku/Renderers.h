#pragma once
#include "Im3D/im3d_vku.h"
#include "vku/Device.h"

namespace vku
{
// Thin wrapper around the NanoVG Vulkan context owned by VkState.
class NanoVGRenderer
{
public:
	explicit NanoVGRenderer(VkState& vk) : m_VK(&vk) {}

	bool        Valid() const;
	NVGcontext* Context() const;
	void        BeginFrame(float width, float height, float pixelRatio = 1.0f);
	void        EndFrame();

private:
	VkState* m_VK = nullptr;
};

// Thin wrapper around ImGui Vulkan draw-data submission.
class ImGuiRenderer
{
public:
	explicit ImGuiRenderer(VkState& vk) : m_VK(&vk) {}

	bool Valid() const;
	void RenderDrawData(VkCommandBuffer& cmd) const;

private:
	VkState* m_VK = nullptr;
};

// Owns an Im3d shader/state set and the forward-pass view state.
class Im3dRenderer
{
public:
	explicit Im3dRenderer(VkState& vk);

	Im3dRenderer(const Im3dRenderer&)            = delete;
	Im3dRenderer& operator=(const Im3dRenderer&) = delete;
	Im3dRenderer(Im3dRenderer&&) noexcept        = default;
	Im3dRenderer& operator=(Im3dRenderer&&) noexcept = default;
	~Im3dRenderer() = default;

	bool                     Valid() const;
	void                     BeginFrame() const;
	void                     EndFrame() const;
	void                     Draw(VkCommandBuffer& cmd,
	                              uint32_t         frameIndex,
	                              const float*     viewProj,
	                              uint32_t         width,
	                              uint32_t         height,
	                              bool             drawText = false);
	void                     Reset();
	VkuIm3dState&            State();
	const VkuIm3dState&      State() const;
	VkuIm3dViewState&        ViewState();
	const VkuIm3dViewState&  ViewState() const;

private:
	VkState*          m_VK = nullptr;
	VkuIm3dState      m_State;
	VkuIm3dViewState  m_ViewState;
};
}  // namespace vku
