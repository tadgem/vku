#pragma once
#include "vku/Log.h"
#include "vku/Macros.h"
#include "vku/Device.h"

namespace vku
{
class Buffer
{
public:
	enum BufferStorageType
	{
		GPUOnly,
		Mapped
	};

	enum BufferType
	{
		Uniform,
		ShaderStorage
	};

	VkState*          m_Owner      = nullptr;
	VkBuffer          m_GpuBuffer  = VK_NULL_HANDLE;
	VmaAllocation     m_GpuMemory  = nullptr;
	VkDeviceSize      m_Size       = 0;
	BufferStorageType m_Type       = GPUOnly;

	Buffer(VkState& vk, const BufferStorageType& bufferType, VkBuffer buf, VmaAllocation alloc, VkDeviceSize size);
	Buffer() = default;
	Buffer(const Buffer&)            = delete;
	Buffer& operator=(const Buffer&) = delete;
	Buffer(Buffer&& other) noexcept;
	Buffer& operator=(Buffer&& other) noexcept;
	virtual ~Buffer();

	void             Reset();
	virtual void     Free(VkState& vk);
};

class MappedBuffer : public Buffer
{
public:
	MappedBuffer() = default;
	explicit MappedBuffer(Buffer&& b);
	MappedBuffer(const MappedBuffer&)            = delete;
	MappedBuffer& operator=(const MappedBuffer&) = delete;
	MappedBuffer(MappedBuffer&& other) noexcept;
	MappedBuffer& operator=(MappedBuffer&& other) noexcept;
	~MappedBuffer() override;

	void* m_MappedAddr = nullptr;

	void Map(VkState& vk);
	void Unmap();
	void Free(VkState& vk) override;
};

struct ShaderBufferFrameData
{
	Array<RefCntPtr<Buffer>, MAX_FRAMES_IN_FLIGHT> m_UniformBuffers;
	ShaderBufferFrameData() = default;

	[[nodiscard]] bool Ready() const;
	[[nodiscard]] bool CanSet(uint32_t frameIndex) const;
	[[nodiscard]] bool CanSetFrame(uint32_t frameIndex) const;
	void             SetBytes(uint32_t frameIndex, const void* data, uint64_t byteCount, uint32_t offset = 0);

	template <typename _Ty>
	void SetMemory(uint32_t frameIndex, const _Ty* start, uint64_t count)
	{
		if (!CanSet(frameIndex))
		{
			return;
		}
		MappedBuffer* mb   = static_cast<MappedBuffer*>(m_UniformBuffers[frameIndex].get());
		void*         addr = mb->m_MappedAddr;
		memcpy(addr, start, count);
	}

	template <typename _Ty>
	void Set(uint32_t frameIndex, const _Ty& data, uint32_t offset = 0)
	{
		constexpr size_t _ty_size = sizeof(_Ty);
		if (!CanSet(frameIndex))
		{
			return;
		}
		MappedBuffer* mb        = static_cast<MappedBuffer*>(m_UniformBuffers[frameIndex].get());
		uint64_t      base_addr = reinterpret_cast<uint64_t>(mb->m_MappedAddr);
		void*         addr      = reinterpret_cast<void*>(base_addr + static_cast<uint64_t>(offset));
		memcpy(addr, &data, _ty_size);
	}

	void Free(VkState& vk);
};

class buffers
{
public:
	static Buffer CreateBuffer(VkState&              vk,
	                           VkDeviceSize          size,
	                           VkBufferUsageFlags    usage,
	                           VkMemoryPropertyFlags properties);
	static void   CopyBuffer(VkState& vk, VkBuffer& src, VkBuffer& dst, VkDeviceSize size);
	static Buffer CreateIndexBuffer(VkState& vk, uint32_t* indices, size_t count);
	static Buffer CreateIndexBuffer(VkState& vk, Vector<uint32_t>& indices)
	{
		return CreateIndexBuffer(vk, indices.data(), indices.size());
	}
	static MappedBuffer          CreateMappedBuffer(VkState&              vk,
	                                                VkDeviceSize          size,
	                                                VkBufferUsageFlags    bufferUsage,
	                                                VkMemoryPropertyFlags memoryProperties);
	static ShaderBufferFrameData CreateUniformBuffers(VkState& vk, VkDeviceSize bufferSize);
	static ShaderBufferFrameData CreateShaderStorageBuffers(
	        VkState&           vk,
	        VkDeviceSize       bufferSize,
	        VkBufferUsageFlags bufferUsage = VK_BUFFER_USAGE_FLAG_BITS_MAX_ENUM);

	template <typename _Ty>
	static Vector<MappedBuffer> CreateUniformBuffers(VkState& vk)
	{
		VkDeviceSize         bufferSize = sizeof(_Ty);
		Vector<MappedBuffer> uniformBuffers(*vk.m_CPUAllocator);
		uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			uniformBuffers[i] =
			        CreateMappedBuffer(vk,
			                           bufferSize,
			                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
		}
		return uniformBuffers;
	}

	template <typename _Ty>
	static ShaderBufferFrameData CreateUniformBuffersT(VkState& vk)
	{
		constexpr VkDeviceSize bufferSize = sizeof(_Ty);
		return CreateUniformBuffers(vk, bufferSize);
	}

	template <typename _Ty>
	static Buffer CreateVertexBuffer(VkState& vk, _Ty* verts, size_t count)
	{
		VkDeviceSize bufferSize = sizeof(_Ty) * count;
		MappedBuffer stagingBuffer =
		        CreateMappedBuffer(vk,
		                           bufferSize,
		                           VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

		memcpy(stagingBuffer.m_MappedAddr, verts, bufferSize);

		Buffer vb = CreateBuffer(vk,
		                         bufferSize,
		                         VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		                         VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		CopyBuffer(vk, stagingBuffer.m_GpuBuffer, vb.m_GpuBuffer, bufferSize);

		return vb;
	}

	template <typename _Ty>
	static Buffer CreateVertexBuffer(VkState& vk, Vector<_Ty>& verts)
	{
		return CreateVertexBuffer<_Ty>(vk, verts.data(), verts.size());
	}
};
}  // namespace vku
