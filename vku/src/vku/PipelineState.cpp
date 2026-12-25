#include "volk.h"
#include "vku/PipelineState.h"

#include "vku/Device.h"

void vku::VkPipelineData::Reset()
{
	if (m_Pipeline != VK_NULL_HANDLE || m_PipelineLayout != VK_NULL_HANDLE)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot destroy pipeline with no valid VkState owner");
		if (m_Owner != nullptr)
		{
			vkDestroyPipelineLayout(m_Owner->m_LogicalDevice, m_PipelineLayout, nullptr);
			vkDestroyPipeline(m_Owner->m_LogicalDevice, m_Pipeline, nullptr);
		}
	}
	m_Owner          = nullptr;
	m_Pipeline       = VK_NULL_HANDLE;
	m_PipelineLayout = VK_NULL_HANDLE;
}


void vku::VkPipelineData::Free(vku::VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Pipeline freed with wrong or moved-from VkState");
	Reset();
}


vku::VkPipelineData::VkPipelineData(VkPipelineData&& other) noexcept
	: m_Owner(other.m_Owner), m_Pipeline(other.m_Pipeline), m_PipelineLayout(other.m_PipelineLayout)
{
	other.m_Owner          = nullptr;
	other.m_Pipeline       = VK_NULL_HANDLE;
	other.m_PipelineLayout = VK_NULL_HANDLE;
}


vku::VkPipelineData& vku::VkPipelineData::operator=(VkPipelineData&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_Owner                = other.m_Owner;
		m_Pipeline             = other.m_Pipeline;
		m_PipelineLayout       = other.m_PipelineLayout;
		other.m_Owner          = nullptr;
		other.m_Pipeline       = VK_NULL_HANDLE;
		other.m_PipelineLayout = VK_NULL_HANDLE;
	}
	return *this;
}


vku::VkPipelineData::~VkPipelineData()
{
	Reset();
}

