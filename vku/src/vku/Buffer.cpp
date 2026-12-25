#include "volk.h"
#include "vku/Buffer.h"

#include "VulkanMemoryAllocator.h"
#include "vku/Device.h"

#include "vku/Commands.h"
#include "vku/Log.h"
#include "vku/Macros.h"

namespace vku
{
Buffer buffers::CreateBuffer(VkState& vk, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
{
	VkBuffer           buffer;
	VmaAllocation      allocation;
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType                  = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size                   = size;
	bufferInfo.usage                  = usage;
	bufferInfo.sharingMode            = VK_SHARING_MODE_EXCLUSIVE;

	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage                   = VMA_MEMORY_USAGE_AUTO;
	allocInfo.requiredFlags           = properties;

	if (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
	{
		// if we access members of the array non sequentially,
		// we may need to request random access instead of sequential
		// VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT
		allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
	}

	VK_CHECK(vmaCreateBuffer(vk.m_Allocator, &bufferInfo, &allocInfo, &buffer, &allocation, nullptr));

	return Buffer(vk, Buffer::BufferStorageType::GPUOnly, buffer, allocation, size);
}

void buffers::CopyBuffer(VkState& vk, VkBuffer& src, VkBuffer& dst, VkDeviceSize size)
{
	// create a new command buffer to record the buffer copy
	VkCommandBuffer commandBuffer = commands::BeginSingleTimeCommands(vk);

	// record copy command
	VkBufferCopy    copyRegion{};
	copyRegion.srcOffset = 0;  // Optional
	copyRegion.dstOffset = 0;  // Optional
	copyRegion.size      = size;
	vkCmdCopyBuffer(commandBuffer, src, dst, 1, &copyRegion);
	commands::EndSingleTimeCommands(vk, commandBuffer);
}

Buffer buffers::CreateIndexBuffer(VkState& vk, uint32_t* indices, size_t count)
{
	VkDeviceSize bufferSize = sizeof(uint32_t) * count;

	// create a CPU side buffer to dump vertex data into
	MappedBuffer stagingBuf =
	        buffers::CreateMappedBuffer(vk,
	                                    bufferSize,
	                                    VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
	                                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	memcpy(stagingBuf.m_MappedAddr, indices, bufferSize);

	// create GPU side buffer
	Buffer buf = CreateBuffer(vk,
	                          bufferSize,
	                          VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
	                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

	CopyBuffer(vk, stagingBuf.m_GpuBuffer, buf.m_GpuBuffer, bufferSize);

	return buf;
}

MappedBuffer buffers::CreateMappedBuffer(VkState&              vk,
                                         VkDeviceSize          size,
                                         VkBufferUsageFlags    bufferUsage,
                                         VkMemoryPropertyFlags memoryProperties)
{
	Buffer       b = CreateBuffer(vk, VkDeviceSize{size}, bufferUsage, memoryProperties);
	MappedBuffer mb(std::move(b));
	mb.Map(vk);
	return mb;
}

ShaderBufferFrameData buffers::CreateUniformBuffers(VkState& vk, VkDeviceSize bufferSize)
{
	ShaderBufferFrameData uniformData{};

	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		uniformData.m_UniformBuffers[i] = std::move(std::make_unique<MappedBuffer>(
		        CreateMappedBuffer(vk,
		                           static_cast<uint32_t>(bufferSize),
		                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
		                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)));
	}
	return uniformData;
}

ShaderBufferFrameData buffers::CreateShaderStorageBuffers(VkState&           vk,
                                                          VkDeviceSize       bufferSize,
                                                          VkBufferUsageFlags bufferUsage)
{
	ShaderBufferFrameData uniformData{};
	VkBufferUsageFlags    usageFlags = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	if (bufferUsage != VK_BUFFER_USAGE_FLAG_BITS_MAX_ENUM)
	{
		usageFlags |= bufferUsage;
	}
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		uniformData.m_UniformBuffers[i] = std::move(std::make_unique<MappedBuffer>(CreateMappedBuffer(
		        vk, static_cast<uint32_t>(bufferSize), usageFlags, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)));
	}
	return uniformData;
}
}  // namespace vku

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


void vku::ShaderBufferFrameData::Free(vku::VkState& vk)
{
	(void) vk;
	for (auto& buffer : m_UniformBuffers)
	{
		buffer.reset();
	}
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
	return CanSetFrame(frameIndex);
}

bool vku::ShaderBufferFrameData::CanSetFrame(uint32_t frameIndex) const
{
	if (frameIndex >= MAX_FRAMES_IN_FLIGHT || m_UniformBuffers[frameIndex].get() == nullptr)
	{
		VKU_LOG_ERROR("Buffer frame {} has not been allocated", frameIndex);
		return false;
	}
	if (m_UniformBuffers[frameIndex]->m_Type != Buffer::BufferStorageType::Mapped)
	{
		VKU_LOG_ERROR("Attempting to set data for non mapped buffer");
		return false;
	}
	return true;
}

void vku::ShaderBufferFrameData::SetBytes(uint32_t frameIndex, const void* data, uint64_t byteCount, uint32_t offset)
{
	if (!CanSetFrame(frameIndex))
	{
		return;
	}
	auto* mb = static_cast<MappedBuffer*>(m_UniformBuffers[frameIndex].get());
	if (mb->m_MappedAddr == nullptr)
	{
		return;
	}
	memcpy(static_cast<unsigned char*>(mb->m_MappedAddr) + offset, data, byteCount);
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
