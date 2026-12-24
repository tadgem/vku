#pragma once
#include "backends/imgui_impl_vulkan.h"
#include "vku/Structs.h"
#include "vku/Texture.h"

namespace vku
{
namespace textures
{
	[[nodiscard]] uint32_t GetFormatSize(VkFormat format);
	void CreateImage(VkState&              vk,
	                 uint32_t              width,
	                 uint32_t              height,
	                 uint32_t              numMips,
	                 VkSampleCountFlagBits sampleCount,
	                 VkFormat              format,
	                 VkImageTiling         tiling,
	                 VkImageUsageFlags     usage,
	                 VkMemoryPropertyFlags properties,
	                 VkImage&              image,
	                 VkDeviceMemory&       imageMemory,
	                 uint32_t              depth = 1);
	void CreateImageView(VkState&           vk,
	                     VkImage&           image,
	                     VkFormat           format,
	                     uint32_t           numMips,
	                     VkImageAspectFlags aspectFlags,
	                     VkImageView&       imageView,
	                     VkImageViewType    imageViewType = VK_IMAGE_VIEW_TYPE_2D);
	void CreateImageSampler(VkState&             vk,
	                        uint32_t             numMips,
	                        VkFilter             filterMode,
	                        VkSamplerAddressMode addressMode,
	                        VkSampler&           sampler);
	void CreateFramebuffer(VkState&             vk,
	                       Vector<VkImageView>& attachments,
	                       VkRenderPass         renderPass,
	                       VkExtent2D           extent,
	                       VkFramebuffer&       framebuffer);
	void CreateTexture(VkState&        vk,
	                   const char*     path,
	                   VkFormat        format,
	                   VkImage&        image,
	                   VkImageView&    imageView,
	                   VkDeviceMemory& imageMemory,
	                   uint32_t*       numMips = nullptr);
	void CreateTextureFromMemory(VkState&        vk,
	                             unsigned char*  tex_data,
	                             uint32_t        dataSize,
	                             VkFormat        format,
	                             VkImage&        image,
	                             VkImageView&    imageView,
	                             VkDeviceMemory& imageMemory,
	                             uint32_t*       numMips = nullptr);
	void CreateTexture3DFromMemory(VkState&        vk,
	                               unsigned char*  tex_data,
	                               uint32_t        dataSize,
	                               VkFormat        format,
	                               VkImage&        image,
	                               VkImageView&    imageView,
	                               VkDeviceMemory& imageMemory,
	                               uint32_t*       numMips = nullptr);
	void CopyBufferToImage(VkState& vk, VkBuffer& src, VkImage& image, uint32_t width, uint32_t height);
	void GenerateMips(VkState& vk,
	                  VkImage  image,
	                  VkFormat format,
	                  uint32_t imageWidth,
	                  uint32_t imageHeight,
	                  uint32_t numMips,
	                  VkFilter filterMethod);
	void TransitionImageLayout(VkState&      vk,
	                           VkImage       image,
	                           VkFormat      format,
	                           uint32_t      numMips,
	                           VkImageLayout oldLayout,
	                           VkImageLayout newLayout);
}  // namespace textures
enum class ResolutionScale
{
	Full,
	Half,
	Quarter,
	Eighth
};

inline static void ResolveResolutionScale(ResolutionScale scale,
                                          uint32_t        inWidth,
                                          uint32_t        inHeight,
                                          uint32_t&       outWidth,
                                          uint32_t&       outHeight)
{
	switch (scale)
	{
		case ResolutionScale::Full:
			outWidth  = inWidth;
			outHeight = inHeight;
			return;
		case ResolutionScale::Half:
			outWidth  = inWidth / 2;
			outHeight = inHeight / 2;
			return;
		case ResolutionScale::Quarter:
			outWidth  = inWidth / 4;
			outHeight = inHeight / 4;
			return;
		case ResolutionScale::Eighth:
			outWidth  = inWidth / 8;
			outHeight = inHeight / 8;
			return;
	}
}

class Texture
{
public:
	static Texture*       g_DefaultTexture;

	VkState*              m_Owner       = nullptr;
	VkImage               m_Image       = VK_NULL_HANDLE;
	VkImageView           m_ImageView   = VK_NULL_HANDLE;
	VkDeviceMemory        m_Memory      = VK_NULL_HANDLE;
	VkSampler             m_Sampler     = VK_NULL_HANDLE;
	VkFormat              m_Format      = VK_FORMAT_UNDEFINED;
	VkSampleCountFlagBits m_SampleCount = VK_SAMPLE_COUNT_1_BIT;
	VkDescriptorSet       m_ImGuiHandle = VK_NULL_HANDLE;
	bool                  m_OwnsSampler = true;

	Texture() = default;

	Texture(VkState&               vk,
	        VkImage               image,
	        VkImageView           imageView,
	        VkDeviceMemory        memory,
	        VkSampler             sampler,
	        VkFormat              format,
	        VkSampleCountFlagBits sampleCount,
	        VkDescriptorSet       imguiHandle = VK_NULL_HANDLE,
	        bool                  ownsSampler = true)
	    : m_Owner(&vk)
	    , m_Image(image)
	    , m_ImageView(imageView)
	    , m_Memory(memory)
	    , m_Sampler(sampler)
	    , m_Format(format)
	    , m_SampleCount(sampleCount)
	    , m_ImGuiHandle(imguiHandle)
	    , m_OwnsSampler(ownsSampler)
	{}

	Texture(const Texture&)            = delete;
	Texture& operator=(const Texture&) = delete;
	Texture(Texture&& other) noexcept;
	Texture& operator=(Texture&& other) noexcept;
	~Texture();

	void        Reset();
	void        Free(VkState& vk);

	static Texture CreateAttachment(vku::VkState&            vk,
	                                uint32_t                 width,
	                                uint32_t                 height,
	                                uint32_t                 numMips,
	                                VkSampleCountFlagBits    sampleCount,
	                                VkFormat                 format,
	                                VkImageTiling            tiling,
	                                VkImageUsageFlags        usageFlags,
	                                VkMemoryPropertyFlagBits memoryFlags,
	                                VkImageAspectFlagBits    imageAspect,
	                                VkFilter                 samplerFilter      = VK_FILTER_NEAREST,
	                                VkSamplerAddressMode     samplerAddressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT)
	{
		VkImage        image;
		VkImageView    imageView;
		VkDeviceMemory memory;
		VkSampler      sampler;
		textures::CreateImage(
		        vk, width, height, numMips, sampleCount, format, tiling, usageFlags, memoryFlags, image, memory);
		textures::CreateImageView(vk, image, format, numMips, imageAspect, imageView);
		textures::CreateImageSampler(vk, numMips, samplerFilter, samplerAddressMode, sampler);

		VkDescriptorSet imguiTextureHandle = VK_NULL_HANDLE;
		if (vk.m_UseImGui)
		{
			imguiTextureHandle = ImGui_ImplVulkan_AddTexture(sampler, imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}

		return Texture(vk, image, imageView, memory, sampler, format, sampleCount, imguiTextureHandle);
	}

	static Texture CreateTexture(vku::VkState&        vk,
	                             const char*          path,
	                             VkFormat             format,
	                             VkFilter             samplerFilter      = VK_FILTER_LINEAR,
	                             VkSamplerAddressMode samplerAddressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT)
	{
		VkImage        image;
		VkImageView    imageView;
		VkDeviceMemory memory;
		// Texture abstraction
		uint32_t       mipLevels;
		vku::textures::CreateTexture(vk, path, format, image, imageView, memory, &mipLevels);
		VkSampler sampler;
		textures::CreateImageSampler(vk, mipLevels, samplerFilter, samplerAddressMode, sampler);

		VkDescriptorSet imguiTextureHandle = VK_NULL_HANDLE;
		if (vk.m_UseImGui)
		{
			imguiTextureHandle =
			        ImGui_ImplVulkan_AddTexture(sampler, imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}

		return Texture(vk, image, imageView, memory, sampler, format, VK_SAMPLE_COUNT_1_BIT, imguiTextureHandle);
	}

	static Texture CreateTextureFromMemory(vku::VkState&        vk,
	                                       unsigned char*       tex_data,
	                                       uint32_t             length,
	                                       VkFormat             format,
	                                       VkFilter             samplerFilter      = VK_FILTER_LINEAR,
	                                       VkSamplerAddressMode samplerAddressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT)
	{
		VkImage        image;
		VkImageView    imageView;
		VkDeviceMemory memory;
		// Texture abstraction
		uint32_t       mipLevels;
		vku::textures::CreateTextureFromMemory(vk, tex_data, length, format, image, imageView, memory, &mipLevels);
		VkSampler sampler;
		textures::CreateImageSampler(vk, mipLevels, samplerFilter, samplerAddressMode, sampler);

		VkDescriptorSet imguiTextureHandle = VK_NULL_HANDLE;
		if (vk.m_UseImGui)
		{
			// imguiTextureHandle = ImGui_ImplVulkan_AddTexture(sampler, imageView,
			// VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}

		return Texture(vk, image, imageView, memory, sampler, format, VK_SAMPLE_COUNT_1_BIT, imguiTextureHandle);
	}

	static Texture CreateTexture3DFromMemory(vku::VkState&        vk,
	                                         unsigned char*       tex_data,
	                                         uint32_t             length,
	                                         VkFormat             format,
	                                         VkFilter             samplerFilter      = VK_FILTER_LINEAR,
	                                         VkSamplerAddressMode samplerAddressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT)
	{
		VkImage        image;
		VkImageView    imageView;
		VkDeviceMemory memory;
		// Texture abstraction
		uint32_t       mipLevels;
		vku::textures::CreateTexture3DFromMemory(vk, tex_data, length, format, image, imageView, memory, &mipLevels);
		VkSampler sampler;
		textures::CreateImageSampler(vk, mipLevels, samplerFilter, samplerAddressMode, sampler);

		VkDescriptorSet imguiTextureHandle = VK_NULL_HANDLE;
		if (vk.m_UseImGui)
		{
			// imguiTextureHandle = ImGui_ImplVulkan_AddTexture(sampler, imageView,
			// VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		}

		return Texture(vk, image, imageView, memory, sampler, format, VK_SAMPLE_COUNT_1_BIT, imguiTextureHandle);
	}

	static void InitDefaultTexture(vku::VkState& vk);
	static void FreeDefaultTexture(vku::VkState& vk);
};
}  // namespace vku
