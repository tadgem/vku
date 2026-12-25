#pragma once
#include "vku/VkCommon.h"

namespace vku
{
enum class ShaderBindingType
{
	UniformBuffer,
	ShaderStorageBuffer,
	PushConstants,
	Sampler,
	SampledImage
};

enum class ShaderBufferMemberType
{
	UNKNOWN,
	_vec2,
	_vec3,
	_vec4,
	_mat2,
	_mat3,
	_mat4,
	_float,
	_double,
	_int,
	_uint,
	_array,
	_sampler
};

struct PushConstantBlock
{
	uint32_t           m_Size = 0;
	uint32_t           m_Offset = 0;
	String             m_Name;
	VkShaderStageFlags m_Stage = 0;

	PushConstantBlock(IAllocator& alloc) : m_Name(alloc) {}
};

struct ShaderBufferMember
{
	uint32_t               m_Size = 0;
	uint32_t               m_Offset = 0;
	uint32_t               m_Stride = 0;
	String                 m_Name;
	ShaderBufferMemberType m_Type = ShaderBufferMemberType::UNKNOWN;

	ShaderBufferMember(IAllocator& alloc) : m_Name(alloc) {}
};

struct DescriptorSetLayoutBindingData
{
	String                     m_BindingName;
	uint32_t                   m_BindingIndex = 0;
	uint32_t                   m_ExpectedBufferSizeOrDivisor = 0;
	ShaderBindingType          m_BufferType = ShaderBindingType::UniformBuffer;
	Vector<ShaderBufferMember> m_Members;

	DescriptorSetLayoutBindingData(IAllocator& alloc) : m_BindingName(alloc), m_Members(alloc) {}
};

struct DescriptorSetLayoutData
{
	uint32_t                               m_SetNumber = 0;
	VkDescriptorSetLayoutCreateInfo        m_CreateInfo{};
	VkDescriptorSetLayout                  m_Layout = VK_NULL_HANDLE;
	Vector<VkDescriptorSetLayoutBinding>   m_Bindings;
	Vector<DescriptorSetLayoutBindingData> m_BindingDatas;

	explicit DescriptorSetLayoutData(IAllocator& alloc) : m_Bindings(alloc), m_BindingDatas(alloc) {}

	~DescriptorSetLayoutData() = default;
	DescriptorSetLayoutData(const DescriptorSetLayoutData& other) = default;
	DescriptorSetLayoutData(DescriptorSetLayoutData&& other) = default;

	DescriptorSetLayoutData& operator=(const DescriptorSetLayoutData& other)
	{
		return *this = DescriptorSetLayoutData(other);
	}

	DescriptorSetLayoutData& operator=(DescriptorSetLayoutData&& other) noexcept
	{
		std::swap(m_SetNumber, other.m_SetNumber);
		std::swap(m_CreateInfo, other.m_CreateInfo);
		std::swap(m_Layout, other.m_Layout);
		std::swap(m_Bindings, other.m_Bindings);
		std::swap(m_BindingDatas, other.m_BindingDatas);
		return *this;
	}
};

struct DescriptorSetBinding
{
	struct SetBinding
	{
		uint32_t m_Set;
		uint32_t m_Binding;
	};
	union
	{
		uint64_t   m_Data;
		SetBinding m_SetBinding;
	};
	VkDeviceSize m_BindingSize = 0;

	DescriptorSetBinding(uint32_t set, uint32_t binding, VkDeviceSize size)
	    : m_SetBinding({set, binding}), m_BindingSize(size)
	{}
	DescriptorSetBinding() = default;

	bool operator==(const DescriptorSetBinding& other) const { return (this->m_Data == other.m_Data); }
};
}  // namespace vku

template <>
struct VKU_UNORDERED_MAP_NS::hash<vku::DescriptorSetBinding>
{
	VKU_UNORDERED_MAP_NS::size_t operator()(const vku::DescriptorSetBinding& sb) const
	{
		using VKU_UNORDERED_MAP_NS::hash;
		return hash<uint64_t>()(sb.m_Data);
	}
};
