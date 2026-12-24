#include "vku/Structs.h"

#include "vku/Log.h"
#include "vku/Macros.h"

bool vku::QueueFamilyIndices::IsComplete() const
{
	bool foundGraphicsQueue = m_QueueFamilies.find(QueueFamilyType::GraphicsAndCompute) != m_QueueFamilies.end();
	bool foundPresentQueue  = m_QueueFamilies.find(QueueFamilyType::Present) != m_QueueFamilies.end();
	return foundGraphicsQueue && foundPresentQueue;
}
void vku::MappedBuffer::Unmap()
{
	if (m_MappedAddr == nullptr)
	{
		return;
	}
	VKU_ASSERT(m_Owner != nullptr, "Cannot unmap a buffer with no valid VkState owner");
	vmaUnmapMemory(m_Owner->m_Allocator, m_GpuMemory);
	m_MappedAddr = nullptr;
}

void vku::MappedBuffer::Free(vku::VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Buffer freed with wrong or moved-from VkState");
	Unmap();
	Buffer::Reset();
}

vku::QueueFamilyIndices::QueueFamilyIndices(IAllocator& alloc) : m_QueueFamilies(alloc) {}

void vku::ShaderBufferFrameData::Free(vku::VkState& vk)
{
	(void) vk;
	for (auto& buffer : m_UniformBuffers)
	{
		buffer.reset();
	}
}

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

vku::Buffer::Buffer(VkState& vk, const BufferStorageType& bufferType, VkBuffer buf, VmaAllocation alloc, VkDeviceSize size)
    : m_Owner(&vk), m_GpuBuffer(buf), m_GpuMemory(alloc), m_Size(size), m_Type(bufferType)
{}

vku::Buffer::~Buffer()
{
	Reset();
}

void vku::Buffer::Reset()
{
	if (m_GpuBuffer != VK_NULL_HANDLE || m_GpuMemory != VK_NULL_HANDLE)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot destroy GPU buffer with no valid VkState owner");
		if (m_Owner != nullptr)
		{
			vkDestroyBuffer(m_Owner->m_LogicalDevice, m_GpuBuffer, nullptr);
			vmaFreeMemory(m_Owner->m_Allocator, m_GpuMemory);
		}
	}
	m_Owner     = nullptr;
	m_GpuBuffer = VK_NULL_HANDLE;
	m_GpuMemory = VK_NULL_HANDLE;
	m_Size      = 0;
}

void vku::Buffer::Free(vku::VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Buffer freed with wrong or moved-from VkState");
	Reset();
}

vku::Buffer::Buffer(Buffer&& other) noexcept
	: m_Owner(other.m_Owner)
	, m_GpuBuffer(other.m_GpuBuffer)
	, m_GpuMemory(other.m_GpuMemory)
	, m_Size(other.m_Size)
	, m_Type(other.m_Type)
{
	other.m_Owner     = nullptr;
	other.m_GpuBuffer = VK_NULL_HANDLE;
	other.m_GpuMemory = VK_NULL_HANDLE;
	other.m_Size      = 0;
}

vku::Buffer& vku::Buffer::operator=(Buffer&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_Owner     = other.m_Owner;
		m_GpuBuffer = other.m_GpuBuffer;
		m_GpuMemory = other.m_GpuMemory;
		m_Size      = other.m_Size;
		m_Type      = other.m_Type;
		other.m_Owner     = nullptr;
		other.m_GpuBuffer = VK_NULL_HANDLE;
		other.m_GpuMemory = VK_NULL_HANDLE;
		other.m_Size      = 0;
	}
	return *this;
}

void vku::MappedBuffer::Map(VkState& vk)
{
	VKU_ASSERT(m_Owner == &vk, "Mapped buffer must be owned by the provided VkState");
	VKU_ASSERT(m_MappedAddr == nullptr, "Mapped buffer is already mapped");
	vmaMapMemory(vk.m_Allocator, m_GpuMemory, &m_MappedAddr);
}

vku::MappedBuffer::MappedBuffer(Buffer&& buf)
    : Buffer(std::move(buf)), m_MappedAddr(nullptr)
{
	m_Type = BufferStorageType::Mapped;
}

vku::MappedBuffer::MappedBuffer(MappedBuffer&& other) noexcept
    : Buffer(std::move(other)), m_MappedAddr(other.m_MappedAddr)
{
	other.m_MappedAddr = nullptr;
}

vku::MappedBuffer& vku::MappedBuffer::operator=(MappedBuffer&& other) noexcept
{
	if (this != &other)
	{
		Unmap();
		Buffer::operator=(std::move(other));
		m_MappedAddr       = other.m_MappedAddr;
		other.m_MappedAddr = nullptr;
	}
	return *this;
}

vku::MappedBuffer::~MappedBuffer()
{
	Unmap();
}

bool vku::ShaderBufferFrameData::CanSet(uint32_t frameIndex) const
{
	if (!Ready())
	{
		VKU_LOG_ERROR("Buffer has not beed set or allocated");
		return false;
	}
	if (m_UniformBuffers[frameIndex]->m_Type != Buffer::BufferStorageType::Mapped)
	{
		VKU_LOG_ERROR("Attempting to set data for non mapped buffer");
		return false;
	}
	return true;
}

bool vku::ShaderBufferFrameData::Ready() const
{
	bool ready = true;
	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		if (m_UniformBuffers[i].get() == nullptr)
		{
			ready = false;
			break;
		}
	}
	return ready;
}
