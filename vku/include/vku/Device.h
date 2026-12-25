#pragma once
#include "vku/VkCommon.h"
#include "vku/DescriptorSetAllocator.h"

namespace vku
{
class VulkanAPIWindowHandle
{};

enum QueueFamilyType
{
	GraphicsAndCompute = VK_QUEUE_GRAPHICS_BIT,
	Transfer           = VK_QUEUE_TRANSFER_BIT,
	Present            = 8
};

struct QueueFamilyIndices
{
	HashMap<QueueFamilyType, uint32_t> m_QueueFamilies;

	QueueFamilyIndices(IAllocator& alloc);
	[[nodiscard]] bool IsComplete() const;
};

class VkBackend
{
public:
	virtual ~VkBackend() = default;

	virtual Vector<const char*> GetRequiredInstanceExtensions(VkState& vk)                      = 0;
	virtual void                CreateSurface(VkState& vk)                                      = 0;
	virtual void                CreateWindowVKU(VkState& vk, uint32_t width, uint32_t height)  = 0;
	virtual void                CleanupWindow(VkState& vk)                                      = 0;
	virtual VkExtent2D          GetSurfaceExtent(VkState& vk, VkSurfaceCapabilitiesKHR surface) = 0;
	virtual VkExtent2D          GetMaxFramebufferResolution(VkState& vk)                        = 0;
	virtual bool                ShouldRun(VkState& vk)                                          = 0;
	virtual void                PreFrame(VkState& vk)                                           = 0;
	virtual void                PostFrame(VkState& vk)                                          = 0;
	virtual void                Run(VkState& vk, VKU_FUNCTIONAL_NS::function<void()> callback) = 0;
	virtual void                InitImGuiBackend(VkState& vk)                                   = 0;
	virtual void                CleanupImGuiBackend(VkState& vk)                                = 0;
	virtual StageBinary         LoadBinaryFromPath(VkState& vk, const char* path)               = 0;
	virtual String              LoadStringFromPath(VkState& vk, const char* path)               = 0;
};

// Owns the Vulkan instance/device/queues and the per-frame device state.
struct VkState
{
	Unique<VkBackend>        m_Backend;
	Unique<IAllocator>       m_CPUAllocator;

	VkInstance               m_Instance                        = VK_NULL_HANDLE;
	VkSurfaceKHR             m_Surface                         = VK_NULL_HANDLE;
	VkSwapchainKHR           m_SwapChain                       = VK_NULL_HANDLE;
	VkDebugUtilsMessengerEXT m_DebugMessenger                  = VK_NULL_HANDLE;
	VkPhysicalDevice         m_PhysicalDevice                  = VK_NULL_HANDLE;
	VkDevice                 m_LogicalDevice                   = VK_NULL_HANDLE;
	VkRenderPass             m_SwapchainImageRenderPass        = VK_NULL_HANDLE;
	VkRenderPass             m_ImGuiRenderPass                 = VK_NULL_HANDLE;
	VkDescriptorPool         m_ImGuiDescriptorPool             = VK_NULL_HANDLE;
	VkCommandPool            m_GraphicsComputeQueueCommandPool = VK_NULL_HANDLE;
	VmaAllocator             m_Allocator                       = nullptr;
	DescriptorSetAllocator   m_DescriptorSetAllocator;

	Vector<VkSemaphore>      m_ImageAvailableSemaphores;
	Vector<VkSemaphore>      m_RenderFinishedSemaphores;
	Vector<VkSemaphore>      m_ComputeFinishedSemaphores;
	Vector<VkFence>          m_FrameInFlightFences;
	Vector<VkFence>          m_ImagesInFlightFences;
	Vector<VkFence>          m_ComputeInFlightFences;
	QueueFamilyIndices       m_QueueFamilyIndices;

	VkQueue                  m_GraphicsQueue = VK_NULL_HANDLE;
	VkQueue                  m_ComputeQueue  = VK_NULL_HANDLE;
	VkQueue                  m_PresentQueue  = VK_NULL_HANDLE;

	VulkanAPIWindowHandle*   m_WindowHandle  = nullptr;

	Vector<VkImage>          m_SwapChainImages;
	Vector<VkImageView>      m_SwapChainImageViews;
	Vector<VkFramebuffer>    m_SwapChainFramebuffers;
	Vector<VkCommandBuffer>  m_GraphicsCommandBuffers;
	Vector<VkCommandBuffer>  m_ComputeCommandBuffers;

	VkFormat                 m_SwapChainImageFormat = VK_FORMAT_UNDEFINED;
	VkExtent2D               m_SwapChainImageExtent{};

	VkImage                  m_SwapChainColourImage       = VK_NULL_HANDLE;
	VkDeviceMemory           m_SwapChainColourImageMemory = VK_NULL_HANDLE;
	VkImageView              m_SwapChainColourImageView   = VK_NULL_HANDLE;

	VkImage                  m_SwapChainDepthImage        = VK_NULL_HANDLE;
	VkDeviceMemory           m_SwapChainDepthImageMemory  = VK_NULL_HANDLE;
	VkImageView              m_SwapChainDepthImageView    = VK_NULL_HANDLE;

	VkSampleCountFlagBits    m_MaxMsaaSamples       = VK_SAMPLE_COUNT_1_BIT;
	VkSampleCountFlags       m_SelectedMsaaSamples  = VK_SAMPLE_COUNT_1_BIT;

	Vector<const char*>      m_DesiredDeviceExtensions;

	double                   m_DeltaTime           = 0.0;
	bool                     m_ShouldRun           = true;
	bool                     m_RunComputeCommands  = false;
	bool                     m_UseSwapchainMsaa    = false;
	bool                     m_WaitForVerticalSync = false;
	bool                     m_UseDynamicRendering = false;
	bool                     m_UseValidation       = true;
	const bool               m_UseImGui            = true;
	uint64_t                 m_LastFrameTime       = 0;
	uint32_t                 m_CurrentFrameIndex   = 0;
	uint32_t                 m_CurrentImageIndex   = 0;
	bool                     m_FrameValid          = false;
	VkExtent2D               m_MaxFramebufferExtent{};
	String                   m_AppName;
	NVGcontext*              m_NanoVG = nullptr;

	VkState(IAllocator& alloc)
	    : m_DescriptorSetAllocator(alloc)
	    , m_ImageAvailableSemaphores(alloc)
	    , m_RenderFinishedSemaphores(alloc)
	    , m_ComputeFinishedSemaphores(alloc)
	    , m_FrameInFlightFences(alloc)
	    , m_ImagesInFlightFences(alloc)
	    , m_ComputeInFlightFences(alloc)
	    , m_QueueFamilyIndices(alloc)
	    , m_SwapChainImages(alloc)
	    , m_SwapChainImageViews(alloc)
	    , m_SwapChainFramebuffers(alloc)
	    , m_GraphicsCommandBuffers(alloc)
	    , m_ComputeCommandBuffers(alloc)
	    , m_DesiredDeviceExtensions(alloc)
	    , m_AppName(alloc)
	{}
};
}  // namespace vku
