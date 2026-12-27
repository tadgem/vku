#define VMA_IMPLEMENTATION
#include "vku/DeviceInit.h"

#include "VulkanMemoryAllocator.h"
#include "vku/Log.h"
#include "vku/Swapchain.h"
#include "vku/Macros.h"
#include "volk.h"

static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT      messageSeverity,
                                                    VkDebugUtilsMessageTypeFlagsEXT             messageType,
                                                    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                                                    void*                                       pUserData)
{
	(void) pUserData;
	if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
	{
		VKU_LOG_WARN("VL: {} : {}", messageType, pCallbackData->pMessage);
	}
	if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
	{
		VKU_LOG_INFO("VL: {} : {}", messageType, pCallbackData->pMessage);
	}
	if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
	{
		VKU_LOG_ERROR("VL: {} : {}", messageType, pCallbackData->pMessage);
	}
	return VK_FALSE;
}


bool vku::init::CheckValidationLayerSupport(VkState& vk)
{
	uint32_t layerCount;
	if (vkEnumerateInstanceLayerProperties(&layerCount, nullptr) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to enumerate supported validation layers!");
	}

	STLAllocator<VkLayerProperties> alloc(*vk.m_CPUAllocator);
	Vector<VkLayerProperties>       availableLayers(alloc);
	availableLayers.resize(layerCount);
	if (vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data()) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to enumerate supported validation layers!");
	}

	for (const char* layerName : s_ValidationLayers)
	{
		bool layerFound = false;

		for (const auto& layerProperties : availableLayers)
		{
			if (strcmp(layerName, layerProperties.layerName) == 0)
			{
				layerFound = true;
				break;
			}
		}

		if (!layerFound)
		{
			return false;
		}
	}

	return true;
}


bool vku::init::CheckDeviceExtensionSupport(VkState& vk, VkPhysicalDevice device)
{
	Vector<VkExtensionProperties> availableExtensions     = GetDeviceAvailableExtensions(*vk.m_CPUAllocator, device);

	uint32_t                      requiredExtensionsFound = 0;

	for (auto const& extension : availableExtensions)
	{
		for (auto const& requiredExtensionName : s_RequiredDeviceExtensions)
		{
			if (strcmp(requiredExtensionName, extension.extensionName) == 0)
			{
				requiredExtensionsFound++;
			}
		}

		for (auto const& desiredExtensionName : vk.m_DesiredDeviceExtensions)
		{
			if (strcmp(desiredExtensionName, extension.extensionName) == 0)
			{
				requiredExtensionsFound++;
			}
		}
	}

	auto requiredCount = s_RequiredDeviceExtensions.size() + vk.m_DesiredDeviceExtensions.size();

	return requiredExtensionsFound >= requiredCount;
}


void vku::init::SetupDebugOutput(VkState& vk)
{
	if (!vk.m_UseValidation)
		return;

	VkDebugUtilsMessengerCreateInfoEXT createInfo{};
	PopulateDebugMessengerCreateInfo(createInfo);

	PFN_vkVoidFunction rawFunction = vkGetInstanceProcAddr(vk.m_Instance, "vkCreateDebugUtilsMessengerEXT");
	PFN_vkCreateDebugUtilsMessengerEXT function = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(rawFunction);

	if (!function)
	{
		VKU_LOG_ERROR("Could not find vkCreateDebugUtilsMessengerEXT function");
		return;
	}

	if (function(vk.m_Instance, &createInfo, nullptr, &vk.m_DebugMessenger))
	{
		VKU_LOG_ERROR("Failed to create debug messenger");
	}
}


void vku::init::CleanupDebugOutput(VkState& vk)
{
	PFN_vkVoidFunction rawFunction = vkGetInstanceProcAddr(vk.m_Instance, "vkDestroyDebugUtilsMessengerEXT");
	auto               function    = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(rawFunction);

	if (function != nullptr)
	{
		function(vk.m_Instance, vk.m_DebugMessenger, nullptr);
	}
	else
	{
		VKU_LOG_ERROR("Could not find vkDestroyDebugUtilsMessengerEXT function");
	}
}


void vku::init::ListDeviceExtensions(VkState& vk, VkPhysicalDevice physicalDevice)
{
	Vector<VkExtensionProperties> extensions = GetDeviceAvailableExtensions(*vk.m_CPUAllocator, physicalDevice);

	VkPhysicalDeviceProperties    deviceProperties{};
	vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);
	VKU_LOG_INFO("Selected device {} supports the following extensions:", &deviceProperties.deviceName[0]);
	for (size_t i = 0; i < extensions.size(); i++)
	{
		VKU_LOG_INFO("    - {}", &extensions[i].extensionName[0]);
	}
}


void vku::init::PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo)
{
	createInfo       = {};
	createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

	createInfo.messageSeverity =
	        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
	        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;

	createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
	                         VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
	                         VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

	createInfo.pfnUserCallback = debugCallback;
	// TODO: Find a way to quit on a debug error
}


VkApplicationInfo vku::init::CreateAppInfo()
{
	VkApplicationInfo appInfo{};
	// each struct needs to explicitly be told its type
	appInfo.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName   = "Vulkan Example SDL";
	appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
	appInfo.pEngineName        = "None";
	appInfo.engineVersion      = VK_MAKE_VERSION(0, 1, 0);
	appInfo.apiVersion         = VK_API_VERSION_1_3;

	return appInfo;
}


void vku::init::CreateInstance(VkState& vk)
{
	if (vk.m_UseValidation && !CheckValidationLayerSupport(vk))
	{
		VKU_LOG_ERROR("Validation layers requested but not available.");
	}

	VkApplicationInfo   appInfo        = CreateAppInfo();

	Vector<const char*> extensionNames = vk.m_Backend->GetRequiredInstanceExtensions(vk);

	if (vk.m_UseValidation)
	{
		for (const auto& extension : extensionNames)
		{
			VKU_LOG_INFO("Backend Extension : {}", extension);
		}
	}
	uint32_t extensionCount;
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
	STLAllocator<VkExtensionProperties> alloc(*vk.m_CPUAllocator);
	Vector<VkExtensionProperties>       extensions(alloc);
	extensions.resize(extensionCount);
	vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

	if (vk.m_UseValidation)
	{
		VKU_LOG_INFO("Supported m_Instance extensions: ");
	}
	for (const auto& extension : extensions)
	{
		if (vk.m_UseValidation)
		{
			VKU_LOG_INFO("   - {}", &extension.extensionName[0]);
		}
		bool shouldAdd = true;
		for (size_t i = 0; i < extensionNames.size(); i++)
		{
			if (extensionNames[i] == extension.extensionName)
			{
				shouldAdd = false;
			}
		}

		if (shouldAdd)
		{
			extensionNames.push_back(extension.extensionName);
		}
	}

	// setup an m_Instance create info with our extensions & app info to create a
	// vulkan m_Instance
	VkInstanceCreateInfo createInfo{};
	createInfo.sType                                            = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo                                 = &appInfo;
	createInfo.enabledExtensionCount                            = static_cast<uint32_t>(extensionNames.size());
	createInfo.ppEnabledExtensionNames                          = extensionNames.data();
	VkDebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo = {};
	if (vk.m_UseValidation)
	{
		createInfo.enabledLayerCount   = (uint32_t) s_ValidationLayers.size();
		createInfo.ppEnabledLayerNames = s_ValidationLayers.data();

		PopulateDebugMessengerCreateInfo(debugMessengerCreateInfo);
		createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*) &debugMessengerCreateInfo;
	}
	else
	{
		createInfo.enabledLayerCount = 0;
		createInfo.pNext             = nullptr;
	}

	if (vkCreateInstance(&createInfo, nullptr, &vk.m_Instance) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to create vulkan m_Instance");
	}

	volkLoadInstance(vk.m_Instance);
}


vku::QueueFamilyIndices vku::init::FindQueueFamilies(VkState& vk, VkPhysicalDevice m_PhysicalDevice)
{
	QueueFamilyIndices indices(*vk.m_CPUAllocator);

	uint32_t           queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, nullptr);

	STLAllocator<VkQueueFamilyProperties> alloc(*vk.m_CPUAllocator);
	Vector<VkQueueFamilyProperties>       queueFamilyProperties(alloc);
	queueFamilyProperties.resize(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, queueFamilyProperties.data());

	for (size_t i = 0; i < queueFamilyProperties.size(); i++)
	{
		if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT &&
		    queueFamilyProperties[i].queueFlags & VK_QUEUE_COMPUTE_BIT)
		{
			indices.m_QueueFamilies.emplace(QueueFamilyType::GraphicsAndCompute, i);
		}

		VkBool32 presentSupport = VK_FALSE;
		vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, static_cast<uint32_t>(i), vk.m_Surface, &presentSupport);

		if (presentSupport == VK_TRUE)
		{
			indices.m_QueueFamilies[QueueFamilyType::Present] = static_cast<uint32_t>(i);
		}
	}
	return indices;
}


bool vku::init::IsDeviceSuitable(VkState& vk, VkPhysicalDevice physicalDevice)
{
	QueueFamilyIndices indices             = FindQueueFamilies(vk, physicalDevice);
	bool               extensionsSupported = CheckDeviceExtensionSupport(vk, physicalDevice);
	bool               swapChainSupport    = false;
	if (extensionsSupported)
	{
		SwapChainSupportDetais swapChainDetails = GetSwapChainSupportDetails(vk, physicalDevice);
		swapChainSupport =
		        swapChainDetails.m_SupportedFormats.size() > 0 && swapChainDetails.m_SupportedPresentModes.size() > 0;
	}

	VkPhysicalDeviceFeatures supportedFeatures;
	vkGetPhysicalDeviceFeatures(physicalDevice, &supportedFeatures);

	return indices.IsComplete() && extensionsSupported && swapChainSupport && supportedFeatures.samplerAnisotropy &&
	       supportedFeatures.wideLines && supportedFeatures.independentBlend;
}


uint32_t vku::init::AssessDeviceSuitability(VkPhysicalDevice m_PhysicalDevice)
{
	uint32_t                   score = 0;

	VkPhysicalDeviceProperties deviceProperties;
	vkGetPhysicalDeviceProperties(m_PhysicalDevice, &deviceProperties);

	VkPhysicalDeviceFeatures deviceFeatures;
	vkGetPhysicalDeviceFeatures(m_PhysicalDevice, &deviceFeatures);

	if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
	{
		score += 1000;
	}

	score += deviceFeatures.geometryShader;
	score += deviceFeatures.shaderStorageImageMultisample;
	score += deviceFeatures.multiViewport;
	score += deviceFeatures.wideLines;
	score += deviceFeatures.independentBlend;

	return score;
}


void vku::init::PickPhysicalDevice(VkState& vk)
{
	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(vk.m_Instance, &deviceCount, nullptr);

	if (deviceCount == 0)
	{
		VKU_LOG_ERROR("Failed to find any physical devices.");
	}

	STLAllocator<VkPhysicalDevice> alloc(*vk.m_CPUAllocator);

	Vector<VkPhysicalDevice>       physicalDevices(alloc);
	physicalDevices.resize(deviceCount);
	vkEnumeratePhysicalDevices(vk.m_Instance, &deviceCount, physicalDevices.data());
	VkPhysicalDevice physicalDeviceCandidate = VK_NULL_HANDLE;
	uint32_t         bestScore               = 0;

	for (size_t i = 0; i < physicalDevices.size(); i++)
	{
		uint32_t score = AssessDeviceSuitability(physicalDevices[i]);
		if (IsDeviceSuitable(vk, physicalDevices[i]) && score > bestScore)
		{
			physicalDeviceCandidate = physicalDevices[i];
			bestScore               = score;
		}
	}

	if (bestScore == 0)
	{
		VKU_LOG_ERROR("failed to find a suitable device.");
		return;
	}

	vk.m_PhysicalDevice = physicalDeviceCandidate;

	if (vk.m_PhysicalDevice == VK_NULL_HANDLE)
	{
		VKU_LOG_ERROR("Failed to find a suitable physical device.");
		return;
	}

	VkPhysicalDeviceProperties deviceProperties{};
	vkGetPhysicalDeviceProperties(vk.m_PhysicalDevice, &deviceProperties);

	if (vk.m_UseValidation)
	{
		VKU_LOG_INFO("Chose GPU : {}", &deviceProperties.deviceName[0]);
		ListDeviceExtensions(vk, vk.m_PhysicalDevice);
	}
}


void vku::init::CreateLogicalDevice(VkState& vk)
{
	vk.m_QueueFamilyIndices = FindQueueFamilies(vk, vk.m_PhysicalDevice);

	STLAllocator<VkDeviceQueueCreateInfo> alloc(*vk.m_CPUAllocator);
	Vector<VkDeviceQueueCreateInfo>       queueCreateInfos(alloc);
	float                                 priority = 1.0f;
	for (auto const& [type, index] : vk.m_QueueFamilyIndices.m_QueueFamilies)
	{
		VkDeviceQueueCreateInfo queueCreateInfo{};
		queueCreateInfo.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.queueCount       = 1;
		queueCreateInfo.queueFamilyIndex = index;
		queueCreateInfo.pQueuePriorities = &priority;
		queueCreateInfos.push_back(queueCreateInfo);
	}

	VkPhysicalDeviceFeatures physicalDeviceFeatures{};
	physicalDeviceFeatures.samplerAnisotropy = VK_TRUE;
	physicalDeviceFeatures.sampleRateShading = VK_TRUE;
	physicalDeviceFeatures.fillModeNonSolid  = VK_TRUE;
	physicalDeviceFeatures.wideLines         = VK_TRUE;
	physicalDeviceFeatures.independentBlend  = VK_TRUE;

	VkDeviceCreateInfo createInfo{};
	createInfo.sType                = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.pQueueCreateInfos    = queueCreateInfos.data();
	createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
	createInfo.pEnabledFeatures     = &physicalDeviceFeatures;

	auto extensions                 = s_RequiredDeviceExtensions;
	extensions.push_back("VK_KHR_dynamic_rendering");
	extensions.push_back("VK_KHR_synchronization2");
	extensions.push_back("VK_EXT_extended_dynamic_state");
	extensions.push_back("VK_EXT_extended_dynamic_state3");

	createInfo.enabledExtensionCount   = static_cast<uint32_t>(extensions.size());
	createInfo.ppEnabledExtensionNames = extensions.data();

	if (vk.m_UseValidation)
	{
		createInfo.enabledLayerCount   = static_cast<uint32_t>(s_ValidationLayers.size());
		createInfo.ppEnabledLayerNames = s_ValidationLayers.data();
	}
	else
	{
		createInfo.enabledLayerCount = 0;
	}
	VkPhysicalDeviceExtendedDynamicState3FeaturesEXT extendedDynamicState3{
	        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT,
	        nullptr,
	        VK_TRUE,  // extendedDynamicState3ColorBlendEquation
	        VK_TRUE,  // extendedDynamicState3ColorWriteMask
	        VK_TRUE,  // extendedDynamicState3RasterizationStream
	        VK_TRUE,  // extendedDynamicState3DepthClipEnable
	        VK_TRUE,  // extendedDynamicState3SampleLocationsEnable
	        VK_TRUE,  // extendedDynamicState3ColorBlendAdvanced
	        VK_TRUE,  // extendedDynamicState3ProvokingVertexMode
	        VK_TRUE,  // extendedDynamicState3LineRasterizationMode
	        VK_TRUE,  // extendedDynamicState3LineStippleEnable
	        VK_TRUE,  // extendedDynamicState3DepthClipNegativeOneToOne
	        VK_TRUE,  // extendedDynamicState3ViewportWScalingEnable
	        VK_TRUE,  // extendedDynamicState3ViewportSwizzle
	        VK_TRUE,  // extendedDynamicState3ConservativeRasterizationMode
	        VK_TRUE,  // extendedDynamicState3FaultMode
	};

	VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicState{
	        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
	        &extendedDynamicState3,
	        VK_TRUE,
	};

	VkPhysicalDeviceSynchronization2FeaturesKHR sync2Extension{
	        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR,
	        &extendedDynamicState,
	        VK_TRUE,
	};

	VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingExtension{
	        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR,
	        static_cast<void*>(&sync2Extension),
	        VK_TRUE,
	};

	createInfo.pNext = &dynamicRenderingExtension;

	if (vkCreateDevice(vk.m_PhysicalDevice, &createInfo, nullptr, &vk.m_LogicalDevice))
	{
		VKU_LOG_ERROR("Failed to create logical device.");
		return;
	}

	volkLoadDevice(vk.m_LogicalDevice);
}


void vku::init::GetQueueHandles(VkState& vk)
{
	vkGetDeviceQueue(vk.m_LogicalDevice,
	                 vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute],
	                 0,
	                 &vk.m_GraphicsQueue);
	vkGetDeviceQueue(vk.m_LogicalDevice,
	                 vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute],
	                 0,
	                 &vk.m_ComputeQueue);
	vkGetDeviceQueue(vk.m_LogicalDevice,
	                 vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::Present],
	                 0,
	                 &vk.m_PresentQueue);
}


void vku::init::CreateVmaAllocator(VkState& vk)
{
	VmaVulkanFunctions vulkanFunctions         = {};
	vulkanFunctions.vkGetInstanceProcAddr      = vkGetInstanceProcAddr;
	vulkanFunctions.vkGetDeviceProcAddr        = vkGetDeviceProcAddr;

	VmaAllocatorCreateInfo allocatorCreateInfo = {};
	allocatorCreateInfo.flags                  = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
	allocatorCreateInfo.vulkanApiVersion       = VK_API_VERSION_1_3;
	allocatorCreateInfo.physicalDevice         = vk.m_PhysicalDevice;
	allocatorCreateInfo.device                 = vk.m_LogicalDevice;
	allocatorCreateInfo.instance               = vk.m_Instance;
	allocatorCreateInfo.pVulkanFunctions       = &vulkanFunctions;

	VK_CHECK(vmaCreateAllocator(&allocatorCreateInfo, &vk.m_Allocator));
}


void vku::init::GetMaxUsableSampleCount(VkState& vk)
{
	VkPhysicalDeviceProperties physicalDeviceProperties;
	vkGetPhysicalDeviceProperties(vk.m_PhysicalDevice, &physicalDeviceProperties);

	auto counts = physicalDeviceProperties.limits.framebufferColorSampleCounts &
	              physicalDeviceProperties.limits.framebufferDepthSampleCounts;
	if (counts & VK_SAMPLE_COUNT_64_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_64_BIT;
		return;
	}
	if (counts & VK_SAMPLE_COUNT_32_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_32_BIT;
		return;
	}
	if (counts & VK_SAMPLE_COUNT_16_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_16_BIT;
		return;
	}
	if (counts & VK_SAMPLE_COUNT_8_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_8_BIT;
		return;
	}
	if (counts & VK_SAMPLE_COUNT_4_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_4_BIT;
		return;
	}
	if (counts & VK_SAMPLE_COUNT_2_BIT)
	{
		vk.m_MaxMsaaSamples = VK_SAMPLE_COUNT_2_BIT;
		return;
	}

	vk.m_SelectedMsaaSamples = vk.m_MaxMsaaSamples;
}


vku::Vector<VkExtensionProperties> vku::init::GetDeviceAvailableExtensions(IAllocator&      alloc,
                                                                           VkPhysicalDevice physicalDevice)
{
	using namespace vku;
	uint32_t extensionCount;
	vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);

	STLAllocator<VkExtensionProperties> epa(alloc);
	Vector<VkExtensionProperties>       availableExtensions(epa);
	availableExtensions.resize(extensionCount);
	vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableExtensions.data());

	return availableExtensions;
}

bool vku::QueueFamilyIndices::IsComplete() const
{
	bool foundGraphicsQueue = m_QueueFamilies.find(QueueFamilyType::GraphicsAndCompute) != m_QueueFamilies.end();
	bool foundPresentQueue  = m_QueueFamilies.find(QueueFamilyType::Present) != m_QueueFamilies.end();
	return foundGraphicsQueue && foundPresentQueue;
}


vku::QueueFamilyIndices::QueueFamilyIndices(IAllocator& alloc) : m_QueueFamilies(alloc) {}

