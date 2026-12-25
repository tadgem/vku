#include "vku/Material.h"

#include <algorithm>
#include <cstring>

#include "vku/Buffer.h"
#include "vku/Shader.h"
#include "vku/Texture.h"
#include "volk.h"

static auto reflect_descriptor_info = [](vku::ShaderStage& stage, vku::Material& mat)
{
	using namespace vku;

	for (auto& pushConstant : stage.m_PushConstants)
	{
		mat.m_PushConstants.push_back(pushConstant);
	}

	for (auto& descriptorSetInfo : stage.m_LayoutDatas)
	{
		for (auto& bindingInfo : descriptorSetInfo.m_BindingDatas)
		{
			if (bindingInfo.m_ExpectedBufferSizeOrDivisor == 0 &&
			    bindingInfo.m_BufferType == ShaderBindingType::Sampler)
			{
				Material::SamplerBindingData sbd{descriptorSetInfo.m_SetNumber,
				                                 bindingInfo.m_BindingIndex,
				                                 Texture::g_DefaultTexture->m_ImageView,
				                                 Texture::g_DefaultTexture->m_Sampler};
				mat.m_Samplers.emplace(bindingInfo.m_BindingName, sbd);
				continue;
			}

			if (bindingInfo.m_BufferType == ShaderBindingType::UniformBuffer ||
			    bindingInfo.m_BufferType == ShaderBindingType::ShaderStorageBuffer)
			{
				// if a uniform buffer
				//ShaderBufferFrameData uniform = buffers::CreateUniformBuffers(vk, VkDeviceSize{ bindingInfo.m_ExpectedBufferSizeOrDivisor});
				// build accessors
				for (auto& member : bindingInfo.m_Members)
				{
					String accessorName = bindingInfo.m_BindingName + "." + member.m_Name;
					auto   arraySize    = member.m_Stride > 0 ? (member.m_Size / member.m_Stride) : 0;
					Material::ShaderAccessorData data{member.m_Size,
					                                  member.m_Offset,
					                                  member.m_Stride,
					                                  static_cast<uint16_t>(arraySize),
					                                  static_cast<uint32_t>(mat.m_ShaderBuffers.size()),
					                                  Buffer::BufferType::Uniform};
					mat.m_UniformBufferAccessors.emplace(accessorName, data);
				}

				DescriptorSetBinding binding(descriptorSetInfo.m_SetNumber,
				                             bindingInfo.m_BindingIndex,
				                             bindingInfo.m_ExpectedBufferSizeOrDivisor);

				Buffer::BufferType   bufferType = bindingInfo.m_BufferType == ShaderBindingType::UniformBuffer ?
				                                          Buffer::BufferType::Uniform :
				                                          Buffer::BufferType::ShaderStorage;

				auto                 gpuBuffer  = ShaderBufferFrameData();
				mat.m_ShaderBuffers.emplace(binding,
				                            Material::ShaderBufferBindingData(
				                                    descriptorSetInfo.m_SetNumber,
				                                    bindingInfo.m_BindingIndex,
				                                    bindingInfo.m_ExpectedBufferSizeOrDivisor,
				                                    bufferType,
				                                    // Deliberately empty, other code can create buffers and assign
				                                    gpuBuffer));
				mat.m_NamedBufferBindings.emplace(bindingInfo.m_BindingName, binding);
			}
		}
	}
};

vku::Material::Material(IAllocator& alloc)
    : m_ShaderName(alloc)
    , m_DescriptorSets(alloc)
    , m_PushConstants(alloc)
    , m_ShaderBuffers(alloc)
    , m_UniformBufferAccessors(alloc)
    , m_Samplers(alloc)
    , m_NamedBufferBindings(alloc)
{}

vku::Material::Material(Material&& other) noexcept
    : m_Owner(other.m_Owner)
    , m_ShaderName(std::move(other.m_ShaderName))
    , m_DescriptorSets(std::move(other.m_DescriptorSets))
    , m_PushConstants(std::move(other.m_PushConstants))
    , m_ShaderBuffers(std::move(other.m_ShaderBuffers))
    , m_UniformBufferAccessors(std::move(other.m_UniformBufferAccessors))
    , m_Samplers(std::move(other.m_Samplers))
    , m_NamedBufferBindings(std::move(other.m_NamedBufferBindings))
{
	other.m_Owner = nullptr;
}

vku::Material& vku::Material::operator=(Material&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_Owner                 = other.m_Owner;
		m_ShaderName            = std::move(other.m_ShaderName);
		m_DescriptorSets        = std::move(other.m_DescriptorSets);
		m_PushConstants         = std::move(other.m_PushConstants);
		m_ShaderBuffers         = std::move(other.m_ShaderBuffers);
		m_UniformBufferAccessors = std::move(other.m_UniformBufferAccessors);
		m_Samplers              = std::move(other.m_Samplers);
		m_NamedBufferBindings   = std::move(other.m_NamedBufferBindings);
		other.m_Owner           = nullptr;
	}
	return *this;
}

vku::Material::~Material()
{
	Reset();
}

void vku::Material::Reset()
{
	m_UniformBufferAccessors.clear();
	m_ShaderBuffers.clear();
	m_Samplers.clear();
	m_NamedBufferBindings.clear();
	m_DescriptorSets.clear();
	m_PushConstants.clear();
	m_ShaderName.clear();
	m_Owner = nullptr;
}

vku::Material::ShaderBufferBindingData::ShaderBufferBindingData(uint32_t                    set,
                                                                uint32_t                    binding,
                                                                VkDeviceSize                size,
                                                                Buffer::BufferType          bufferType,
                                                                vku::ShaderBufferFrameData& buffer)
    : m_Binding(set, binding, size), m_Buffer(buffer), m_BufferType(bufferType)
{}

bool vku::Material::ShaderBufferBindingData::Ready() const
{
	bool ready = false;
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		ready = m_Buffer.m_UniformBuffers[i].get() != nullptr;
		if (!ready)
		{
			break;
		}
		ready = m_Buffer.m_UniformBuffers[i]->m_GpuBuffer != VK_NULL_HANDLE;
		if (!ready)
		{
			break;
		}
	}
	return ready;
}

static void WriteBufferDescriptor(vku::VkState&       vk,
                                  VkDescriptorSet    dstSet,
                                  uint32_t           binding,
                                  vku::Buffer::BufferType type,
                                  VkBuffer           buffer,
                                  VkDeviceSize       size)
{
	VkDescriptorBufferInfo bufferInfo{};
	bufferInfo.buffer = buffer;
	bufferInfo.offset = 0;
	bufferInfo.range  = size;

	VkWriteDescriptorSet write{};
	write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet          = dstSet;
	write.dstBinding      = binding;
	write.dstArrayElement = 0;
	write.descriptorType  = type == vku::Buffer::BufferType::Uniform ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER :
	                                                                  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	write.descriptorCount = 1;
	write.pBufferInfo     = &bufferInfo;
	vkUpdateDescriptorSets(vk.m_LogicalDevice, 1, &write, 0, nullptr);
}

static void WriteImageDescriptor(vku::VkState&  vk,
                                 VkDescriptorSet dstSet,
                                 uint32_t       binding,
                                 VkImageView    imageView,
                                 VkSampler      sampler,
                                 VkImageLayout  imageLayout)
{
	VkDescriptorImageInfo imageInfo{};
	imageInfo.imageLayout = imageLayout;
	imageInfo.imageView   = imageView;
	imageInfo.sampler     = sampler;

	VkWriteDescriptorSet write{};
	write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet          = dstSet;
	write.dstBinding      = binding;
	write.dstArrayElement = 0;
	write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.descriptorCount = 1;
	write.pImageInfo      = &imageInfo;
	vkUpdateDescriptorSets(vk.m_LogicalDevice, 1, &write, 0, nullptr);
}

void vku::Material::UpdateDescriptors(VkState& vk)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	for (size_t frame = 0; frame < MAX_FRAMES_IN_FLIGHT; frame++)
	{
		for (auto&& [setBinding, bufferInfo] : m_ShaderBuffers)
		{
			const uint32_t setIndex = setBinding.m_SetBinding.m_Set;
			const uint32_t binding  = setBinding.m_SetBinding.m_Binding;
			if (setIndex >= m_DescriptorSets.size())
			{
				VKU_LOG_ERROR("Material '{}' references descriptor set {} which was not allocated",
				              m_ShaderName,
				              setIndex);
				continue;
			}
			if (!bufferInfo.m_Buffer.m_UniformBuffers[frame])
			{
				continue;
			}
			const Buffer* buffer = bufferInfo.m_Buffer.m_UniformBuffers[frame].get();
			WriteBufferDescriptor(vk,
			                      m_DescriptorSets[setIndex].m_Sets[frame],
			                      binding,
			                      bufferInfo.m_BufferType,
			                      buffer->m_GpuBuffer,
			                      buffer->m_Size);
		}

		for (auto&& [name, sampler] : m_Samplers)
		{
			if (sampler.m_SetNumber >= m_DescriptorSets.size())
			{
				VKU_LOG_ERROR("Material '{}' references sampler '{}' in unallocated set {}",
				              m_ShaderName,
				              name,
				              sampler.m_SetNumber);
				continue;
			}
			WriteImageDescriptor(vk,
			                     m_DescriptorSets[sampler.m_SetNumber].m_Sets[frame],
			                     sampler.m_BindingNumber,
			                     sampler.m_ImageView,
			                     sampler.m_Sampler,
			                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}
	}
}

// todo: add ability to add existing buffers when creating the material
vku::Material vku::Material::Create(VkState& vk, ShaderProgram& shader)
{
	Material mat(*vk.m_CPUAllocator);
	mat.m_Owner = &vk;

	String   materialShaderName(*vk.m_CPUAllocator);

	for (auto& stage : shader.m_Stages)
	{
		materialShaderName += stage.m_Name + " ";
	}

	mat.m_ShaderName = materialShaderName;

	// Collect
	for (auto& stage : shader.m_Stages)
	{
		reflect_descriptor_info(stage, mat);
	}

	// Create descriptor sets for every reflected set index.
	uint32_t maxSet = 0;
	for (auto& [setBinding, _] : mat.m_ShaderBuffers)
	{
		maxSet = std::max(maxSet, setBinding.m_SetBinding.m_Set);
	}
	for (auto& [_, sampler] : mat.m_Samplers)
	{
		maxSet = std::max(maxSet, sampler.m_SetNumber);
	}
	mat.m_DescriptorSets.resize(maxSet + 1);
	for (uint32_t setIndex = 0; setIndex <= maxSet; setIndex++)
	{
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			mat.m_DescriptorSets[setIndex].m_Sets[i] = vk.m_DescriptorSetAllocator.Allocate(
			        *vk.m_CPUAllocator, vk.m_LogicalDevice, shader.m_DescriptorSetLayout, nullptr);
		}
	}

	return mat;
}

vku::Optional<vku::Material::BufferBinding> vku::Material::FindBufferBinding(std::string_view name) const
{
	for (const auto& [bindingName, key] : m_NamedBufferBindings)
	{
		if (std::string_view(bindingName.c_str()) != name)
		{
			continue;
		}
		auto it = m_ShaderBuffers.find(key);
		if (it == m_ShaderBuffers.end())
		{
			return {};
		}
		return BufferBinding{key.m_SetBinding.m_Set,
		                     key.m_SetBinding.m_Binding,
		                     it->second.m_Binding.m_BindingSize,
		                     it->second.m_BufferType};
	}
	return {};
}

vku::Optional<vku::Material::SamplerBinding> vku::Material::FindSamplerBinding(std::string_view name) const
{
	for (const auto& [samplerName, sampler] : m_Samplers)
	{
		if (std::string_view(samplerName.c_str()) == name)
		{
			return SamplerBinding{sampler.m_SetNumber, sampler.m_BindingNumber};
		}
	}
	return {};
}

void vku::Material::AttachBuffer(VkState&               vk,
                                 uint32_t               set,
                                 uint32_t               binding,
                                 ShaderBufferFrameData& buffer)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	VkDeviceSize         size = buffer.m_UniformBuffers[0]->m_Size;
	DescriptorSetBinding b(set, binding, size);

	if (m_ShaderBuffers.find(b) == m_ShaderBuffers.end())
	{
		VKU_LOG_ERROR("Material with shader {} : No binding at set {}, binding {}", m_ShaderName, set, binding);
		return;
	}

	ShaderBufferBindingData bindingData(set, binding, size, m_ShaderBuffers[b].m_BufferType, buffer);
	m_ShaderBuffers[b] = bindingData;
	UpdateDescriptors(vk);
}

void vku::Material::CreateBuffer(VkState& vk, uint32_t set, uint32_t binding)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto it = m_ShaderBuffers.find(DescriptorSetBinding(set, binding, 0));
	if (it == m_ShaderBuffers.end())
	{
		VKU_LOG_ERROR("Material with shader {} : No binding at set {}, binding {}", m_ShaderName, set, binding);
		return;
	}
	BufferBinding typed{set, binding, it->second.m_Binding.m_BindingSize, it->second.m_BufferType};
	CreateBuffer(vk, typed, typed.m_Size);
}

void vku::Material::CreateBuffer(VkState& vk, const BufferBinding& binding)
{
	CreateBuffer(vk, binding, binding.m_Size);
}

void vku::Material::CreateBuffer(VkState& vk, const BufferBinding& binding, VkDeviceSize initialSize)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto it = m_ShaderBuffers.find(DescriptorSetBinding(binding.m_Set, binding.m_Binding, binding.m_Size));
	if (it == m_ShaderBuffers.end())
	{
		VKU_LOG_ERROR("Material with shader {} : No binding at set {}, binding {}",
		              m_ShaderName,
		              binding.m_Set,
		              binding.m_Binding);
		return;
	}

	VkDeviceSize allocSize = initialSize > 0 ? initialSize : binding.m_Size;
	if (allocSize == 0)
	{
		allocSize = 1;
	}

	ShaderBufferFrameData newBuffer;
	if (it->second.m_BufferType == Buffer::BufferType::Uniform)
	{
		newBuffer = buffers::CreateUniformBuffers(vk, allocSize);
	}
	else
	{
		newBuffer = buffers::CreateShaderStorageBuffers(vk, allocSize);
	}
	it->second.m_Buffer = std::move(newBuffer);
	UpdateDescriptors(vk);
}

bool vku::Material::EnsureBufferCapacity(uint32_t             frameIndex,
                                         const BufferBinding& binding,
                                         VkDeviceSize         byteCount,
                                         uint32_t             offset)
{
	VKU_ASSERT(m_Owner != nullptr, "Cannot use a moved-from Material");
	VKU_ASSERT(frameIndex < MAX_FRAMES_IN_FLIGHT, "Frame index out of range");
	VKU_ASSERT(offset <= UINT32_MAX, "Buffer offset is too large for the mapped update API");

	auto it = m_ShaderBuffers.find(DescriptorSetBinding(binding.m_Set, binding.m_Binding, binding.m_Size));
	if (it == m_ShaderBuffers.end())
	{
		return false;
	}
	ShaderBufferBindingData& bindingData = it->second;

	const VkDeviceSize requiredSize = static_cast<VkDeviceSize>(offset) + byteCount;
	if (requiredSize == 0)
	{
		return true;
	}

	auto& existing = bindingData.m_Buffer.m_UniformBuffers[frameIndex];
	if (existing && existing->m_Size >= requiredSize)
	{
		return true;
	}

	if (binding.m_Set >= m_DescriptorSets.size())
	{
		VKU_LOG_ERROR("Material '{}' has no descriptor set {} allocated", m_ShaderName, binding.m_Set);
		return false;
	}

	const VkDeviceSize allocSize = std::max(requiredSize, bindingData.m_Binding.m_BindingSize);
	const VkBufferUsageFlags usage = bindingData.m_BufferType == Buffer::BufferType::Uniform ?
	                                         VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT :
	                                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

	MappedBuffer mapped = buffers::CreateMappedBuffer(*m_Owner,
	                                                   allocSize,
	                                                   usage,
	                                                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
	                                                           VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	existing = std::make_shared<MappedBuffer>(std::move(mapped));

	WriteBufferDescriptor(*m_Owner,
	                      m_DescriptorSets[binding.m_Set].m_Sets[frameIndex],
	                      binding.m_Binding,
	                      bindingData.m_BufferType,
	                      existing->m_GpuBuffer,
	                      existing->m_Size);
	return true;
}

bool vku::Material::SetBufferRange(uint32_t             frameIndex,
                                   const BufferBinding& binding,
                                   const void*          data,
                                   VkDeviceSize         byteCount,
                                   uint32_t             offset)
{
	VKU_ASSERT(m_Owner != nullptr, "Cannot use a moved-from Material");
	VKU_ASSERT(frameIndex < MAX_FRAMES_IN_FLIGHT, "Frame index out of range");
	VKU_ASSERT(data != nullptr || byteCount == 0, "Buffer update source must not be null");

	if (byteCount == 0)
	{
		return true;
	}
	if (!EnsureBufferCapacity(frameIndex, binding, byteCount, offset))
	{
		return false;
	}

	auto it = m_ShaderBuffers.find(DescriptorSetBinding(binding.m_Set, binding.m_Binding, binding.m_Size));
	if (it == m_ShaderBuffers.end())
	{
		return false;
	}
	auto* mapped = static_cast<MappedBuffer*>(it->second.m_Buffer.m_UniformBuffers[frameIndex].get());
	if (mapped == nullptr || mapped->m_MappedAddr == nullptr)
	{
		return false;
	}
	std::memcpy(static_cast<unsigned char*>(mapped->m_MappedAddr) + offset, data, byteCount);
	return true;
}

bool vku::Material::SetSampler(VkState&              vk,
                               const SamplerBinding& binding,
                               const VkImageView&    imageView,
                               const VkSampler&      sampler,
                               VkImageLayout         imageLayout)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	if (binding.m_Set >= m_DescriptorSets.size())
	{
		return false;
	}
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		WriteImageDescriptor(
		        vk, m_DescriptorSets[binding.m_Set].m_Sets[i], binding.m_Binding, imageView, sampler, imageLayout);
	}
	return true;
}

bool vku::Material::SetSampler(VkState& vk, const SamplerBinding& binding, Texture& texture)
{
	return SetSampler(vk, binding, texture.m_ImageView, texture.m_Sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

bool vku::Material::SetColourAttachment(VkState&              vk,
                                        const SamplerBinding& binding,
                                        Framebuffer&          framebuffer,
                                        uint32_t              colourAttachmentIndex)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	if (binding.m_Set >= m_DescriptorSets.size() ||
	    colourAttachmentIndex >= framebuffer.m_ColourAttachments.size() ||
	    framebuffer.m_ColourAttachments[colourAttachmentIndex].m_AttachmentSwapchainImages.size() < MAX_FRAMES_IN_FLIGHT)
	{
		return false;
	}
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		const Texture& attachment =
		        framebuffer.m_ColourAttachments[colourAttachmentIndex].m_AttachmentSwapchainImages[i];
		WriteImageDescriptor(vk,
		                     m_DescriptorSets[binding.m_Set].m_Sets[i],
		                     binding.m_Binding,
		                     attachment.m_ImageView,
		                     attachment.m_Sampler,
		                     VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL);
	}
	return true;
}

bool vku::Material::SetDepthAttachment(VkState& vk, const SamplerBinding& binding, Framebuffer& framebuffer)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	if (binding.m_Set >= m_DescriptorSets.size() || framebuffer.m_DepthAttachments.empty() ||
	    framebuffer.m_DepthAttachments[0].m_AttachmentSwapchainImages.size() < MAX_FRAMES_IN_FLIGHT)
	{
		return false;
	}
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		const Texture& attachment = framebuffer.m_DepthAttachments[0].m_AttachmentSwapchainImages[i];
		WriteImageDescriptor(vk,
		                     m_DescriptorSets[binding.m_Set].m_Sets[i],
		                     binding.m_Binding,
		                     attachment.m_ImageView,
		                     attachment.m_Sampler,
		                     VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL);
	}
	return true;
}

bool vku::Material::SetSampler(VkState&           vk,
                               const char*        name,
                               const VkImageView& imageView,
                               const VkSampler&   sampler,
                               bool               isAttachment)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto binding = FindSamplerBinding(name);
	if (!binding)
	{
		VKU_LOG_ERROR("Material with shader {}: No associated sampler with name {}", m_ShaderName, name);
		return false;
	}
	VkImageLayout layout =
	        isAttachment ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	return SetSampler(vk, *binding, imageView, sampler, layout);
}

bool vku::Material::SetColourAttachment(VkState&      vk,
                                        const String& name,
                                        Framebuffer&  framebuffer,
                                        uint32_t      colourAttachmentIndex)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto binding = FindSamplerBinding(name.c_str());
	if (!binding)
	{
		VKU_LOG_ERROR("Material with shader {} : No associated sampler with name {}", m_ShaderName, name);
		return false;
	}
	return SetColourAttachment(vk, *binding, framebuffer, colourAttachmentIndex);
}

bool vku::Material::SetColourAttachment(VkState&     vk,
                                        const char*  name,
                                        Framebuffer& framebuffer,
                                        uint32_t     colourAttachmentIndex)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto binding = FindSamplerBinding(name);
	if (!binding)
	{
		VKU_LOG_ERROR("Material with shader {} : No associated sampler with name {}", m_ShaderName, name);
		return false;
	}
	return SetColourAttachment(vk, *binding, framebuffer, colourAttachmentIndex);
}

bool vku::Material::SetDepthAttachment(VkState& vk, const String& name, Framebuffer& framebuffer)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto binding = FindSamplerBinding(name.c_str());
	if (!binding)
	{
		return false;
	}
	return SetDepthAttachment(vk, *binding, framebuffer);
}

bool vku::Material::SetDepthAttachment(VkState& vk, const char* name, Framebuffer& framebuffer)
{
	VKU_ASSERT(m_Owner == &vk, "Material used with wrong or moved-from VkState");
	auto binding = FindSamplerBinding(name);
	if (!binding)
	{
		return false;
	}
	return SetDepthAttachment(vk, *binding, framebuffer);
}

void vku::Material::Free(VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Material freed with wrong or moved-from VkState");
	Reset();
}

bool vku::Material::SetSampler(vku::VkState& vk, const char* name, vku::Texture& texture)
{
	return SetSampler(vk, name, texture.m_ImageView, texture.m_Sampler, false);
}
