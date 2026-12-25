#pragma once
#include "vku/VkCommon.h"

namespace vku
{
enum class ShaderStageType
{
	Vertex,
	Fragment,
	Compute
};

struct VertexDescription
{
	Vector<VkVertexInputBindingDescription>   m_BindingDescriptions;
	Vector<VkVertexInputAttributeDescription> m_AttributeDescriptions;

	VertexDescription(IAllocator& allocator)
	    : m_BindingDescriptions(STLAllocator<VkVertexInputBindingDescription>(allocator))
	    , m_AttributeDescriptions(STLAllocator<VkVertexInputAttributeDescription>(allocator))
	{}
};

struct RasterizationState
{
	VkPolygonMode       m_PolygonMode;
	VkCullModeFlags     m_CullMode;
	bool                m_EnableMSAA;
	VkCompareOp         m_DepthCompareOp;
	VkPrimitiveTopology m_InputAssemblyTopology;
	VkFrontFace         m_FrontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	float               m_LineWidth = 1.0f;
};

struct PipelineAttachmentState
{
	Vector<VkPipelineColorBlendAttachmentState> m_ColourAttachmentStates;
	VkPipelineColorBlendStateCreateInfo         m_BlendStateInfo{};

	PipelineAttachmentState(IAllocator& alloc) : m_ColourAttachmentStates(alloc) {}
};

struct PipelineDynamicState
{
	Vector<VkDynamicState>           m_DynamicStates;
	VkPipelineDynamicStateCreateInfo m_DynamicStateInfo{};

	PipelineDynamicState(IAllocator& alloc) : m_DynamicStates(alloc) {}
};

struct VkViewportData
{
	VkViewport                        m_Viewport{};
	VkRect2D                          m_Scissor{};
	VkPipelineViewportStateCreateInfo m_CreateInfo{};
};

struct VkPipelineData
{
	VkState*         m_Owner          = nullptr;
	VkPipeline       m_Pipeline       = VK_NULL_HANDLE;
	VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;

	VkPipelineData(VkState& vk, VkPipeline pipeline, VkPipelineLayout layout)
	    : m_Owner(&vk), m_Pipeline(pipeline), m_PipelineLayout(layout)
	{}

	VkPipelineData() = default;
	VkPipelineData(const VkPipelineData&)            = delete;
	VkPipelineData& operator=(const VkPipelineData&) = delete;
	VkPipelineData(VkPipelineData&& other) noexcept;
	VkPipelineData& operator=(VkPipelineData&& other) noexcept;
	~VkPipelineData();

	void            Reset();
	void            Free(VkState& vk);
};
}  // namespace vku
