#pragma once
#include "vku/Buffer.h"
#include "vku/Descriptors.h"
#include "vku/Framebuffer.h"
#include "vku/Texture.h"
#include <string_view>
#include VKU_UTILITY_ALIAS
namespace vku
{
struct ShaderProgram;
class Material
{
public:
	// create a material from a shader
	// material is the interface to an instance of a shader
	// contains descriptor set and associated buffers.
	// set mat4, mat3, vec4, vec3, sampler etc.
	// reflect the size of each bound thing in each set (one set for now)

	class ShaderBufferBindingData
	{
	public:
		DescriptorSetBinding  m_Binding;
		ShaderBufferFrameData m_Buffer;
		Buffer::BufferType    m_BufferType;

		ShaderBufferBindingData(uint32_t               set,
		                        uint32_t               binding,
		                        VkDeviceSize           size,
		                        Buffer::BufferType     bufferType,
		                        ShaderBufferFrameData& buffer);
		ShaderBufferBindingData() = default;

		[[nodiscard]] bool Ready() const;
	};

	struct BufferBinding
	{
		uint32_t           m_Set     = 0;
		uint32_t           m_Binding = 0;
		VkDeviceSize       m_Size    = 0;
		Buffer::BufferType m_Type    = Buffer::BufferType::Uniform;
	};

	struct SamplerBinding
	{
		uint32_t m_Set     = 0;
		uint32_t m_Binding = 0;
	};

	struct SamplerBindingData
	{
		uint32_t    m_SetNumber;
		uint32_t    m_BindingNumber;
		VkImageView m_ImageView;
		VkSampler   m_Sampler;
	};

	struct ShaderAccessorData
	{
		uint32_t           m_ExpectedSize;
		uint32_t           m_Offset;
		uint32_t           m_Stride;
		uint32_t           m_ArraySize;
		uint32_t           m_BufferIndex;
		Buffer::BufferType m_BufferType;
	};

	struct FrameDescriptorSets
	{
		Array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_Sets;
	};

	VkState*                                               m_Owner = nullptr;
	String                                                 m_ShaderName;
	Vector<FrameDescriptorSets>                            m_DescriptorSets;
	Vector<PushConstantBlock>                              m_PushConstants;
	HashMap<DescriptorSetBinding, ShaderBufferBindingData> m_ShaderBuffers;
	HashMap<String, ShaderAccessorData>                    m_UniformBufferAccessors;
	HashMap<String, SamplerBindingData>                    m_Samplers;
	HashMap<String, DescriptorSetBinding>                  m_NamedBufferBindings;

	Material(IAllocator& alloc);
	Material() = default;
	Material(const Material&)            = delete;
	Material& operator=(const Material&) = delete;
	Material(Material&& other) noexcept;
	Material& operator=(Material&& other) noexcept;
	~Material();

	static Material Create(VkState& vk, ShaderProgram& shader);

	[[nodiscard]] Optional<BufferBinding>  FindBufferBinding(std::string_view name) const;
	[[nodiscard]] Optional<SamplerBinding> FindSamplerBinding(std::string_view name) const;

	void AttachBuffer(VkState& vk, uint32_t set, uint32_t binding, ShaderBufferFrameData& buffer);
	void CreateBuffer(VkState& vk, uint32_t set, uint32_t binding);
	void CreateBuffer(VkState& vk, const BufferBinding& binding);
	void CreateBuffer(VkState& vk, const BufferBinding& binding, VkDeviceSize initialSize);

	bool EnsureBufferCapacity(uint32_t frameIndex, const BufferBinding& binding, VkDeviceSize byteCount, uint32_t offset = 0);
	bool SetBufferRange(uint32_t frameIndex, const BufferBinding& binding, const void* data, VkDeviceSize byteCount, uint32_t offset = 0);

	void UpdateDescriptors(VkState& vk);

	template <typename _Ty>
	bool SetBuffer(uint32_t frameIndex, const BufferBinding& binding, const _Ty& value, uint32_t offset = 0)
	{
		return SetBufferRange(frameIndex, binding, &value, sizeof(_Ty), offset);
	}

	template <typename _Ty>
	bool SetBuffer(uint32_t frameIndex, const BufferBinding& binding, const _Ty* start, uint32_t count, uint32_t offset = 0)
	{
		return SetBufferRange(frameIndex, binding, start, sizeof(_Ty) * static_cast<VkDeviceSize>(count), offset);
	}

	template <typename _Ty>
	bool SetBuffer(uint32_t frameIndex, uint32_t set, uint32_t binding, const _Ty& value)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot use a moved-from Material");
		VKU_ASSERT(frameIndex < MAX_FRAMES_IN_FLIGHT, "Frame index out of range");
		static constexpr size_t _type_size = sizeof(_Ty);
		DescriptorSetBinding    sb(set, binding, _type_size);

		auto it = m_ShaderBuffers.find(sb);
		if (it == m_ShaderBuffers.end())
		{
			return false;
		}

		BufferBinding typed{set, binding, it->second.m_Binding.m_BindingSize, it->second.m_BufferType};
		return SetBuffer(frameIndex, typed, value);
	}

	template <typename _Ty>
	bool SetBuffer(uint32_t frameIndex, uint32_t set, uint32_t binding, _Ty* start, uint32_t count)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot use a moved-from Material");
		VKU_ASSERT(frameIndex < MAX_FRAMES_IN_FLIGHT, "Frame index out of range");
		static constexpr size_t _type_size = sizeof(_Ty);
		DescriptorSetBinding    sb(set, binding, _type_size);

		auto it = m_ShaderBuffers.find(sb);
		if (it == m_ShaderBuffers.end())
		{
			return false;
		}

		BufferBinding typed{set, binding, it->second.m_Binding.m_BindingSize, it->second.m_BufferType};
		return SetBuffer(frameIndex, typed, start, count);
	}

	template <typename _Ty>
	bool SetBufferArrayElement(uint32_t   frameIndex,
	                           uint32_t   set,
	                           uint32_t   binding,
	                           uint32_t   index,
	                           const _Ty& value,
	                           uint32_t   innerElementOffset = 0)
	{
		// size of each element
		VKU_ASSERT(m_Owner != nullptr, "Cannot use a moved-from Material");
		VKU_ASSERT(frameIndex < MAX_FRAMES_IN_FLIGHT, "Frame index out of range");
		static constexpr size_t _type_size = sizeof(_Ty);
		DescriptorSetBinding    sb(set, binding, _type_size);

		auto it = m_ShaderBuffers.find(sb);
		if (it == m_ShaderBuffers.end())
		{
			return false;
		}

		BufferBinding typed{set, binding, it->second.m_Binding.m_BindingSize, it->second.m_BufferType};
		uint32_t      offset = static_cast<uint32_t>((_type_size * index) + innerElementOffset);
		return SetBuffer(frameIndex, typed, value, offset);
	}

	bool SetSampler(VkState&           vk,
	                const SamplerBinding& binding,
	                const VkImageView& imageView,
	                const VkSampler&   sampler,
	                VkImageLayout      imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	bool SetSampler(VkState& vk, const SamplerBinding& binding, Texture& texture);
	bool SetColourAttachment(VkState& vk, const SamplerBinding& binding, Framebuffer& framebuffer, uint32_t colourAttachmentIndex);
	bool SetDepthAttachment(VkState& vk, const SamplerBinding& binding, Framebuffer& framebuffer);

	bool SetSampler(VkState&           vk,
	                const char*        name,
	                const VkImageView& imageView,
	                const VkSampler&   sampler,
	                bool               isAttachment = false);
	bool SetSampler(VkState& vk, const char* name, Texture& texture);
	bool SetColourAttachment(VkState& vk, const String& name, Framebuffer& framebuffer, uint32_t colourAttachmentIndex);
	bool SetColourAttachment(VkState& vk, const char* name, Framebuffer& framebuffer, uint32_t colourAttachmentIndex);
	bool SetDepthAttachment(VkState& vk, const String& name, Framebuffer& framebuffer);
	bool SetDepthAttachment(VkState& vk, const char* name, Framebuffer& framebuffer);

	void Reset();
	void Free(VkState& vk);
};

}  // namespace vku
