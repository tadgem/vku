#include "volk.h"
#include "vku/UI.h"

#include "backends/imgui_impl_vulkan.h"
#include "imgui.h"
#include "nanovg.h"
#define NANOVG_VULKAN_IMPLEMENTATION
#include "nanovg_vk.h"
#include "vku/Log.h"
#include "vku/Macros.h"

void vku::init::CleanupImGui(VkState& vk, bool destroyPool)
{
	if (vk.m_UseImGui)
	{
		ImGui_ImplVulkan_Shutdown();
		vk.m_Backend->CleanupImGuiBackend(vk);
		if (destroyPool && vk.m_ImGuiDescriptorPool != VK_NULL_HANDLE)
		{
			vkDestroyDescriptorPool(vk.m_LogicalDevice, vk.m_ImGuiDescriptorPool, nullptr);
			vk.m_ImGuiDescriptorPool = VK_NULL_HANDLE;
		}
	}
}


void vku::init::CleanupNanoVG(VkState& vk)
{
	nvgDeleteVk(vk.m_NanoVG);
}


void SetImGuiStyle()
{
	auto&   style                          = ImGui::GetStyle();
	ImVec4* colors                         = style.Colors;
	colors[ImGuiCol_Text]                  = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
	colors[ImGuiCol_TextDisabled]          = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
	colors[ImGuiCol_WindowBg]              = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
	colors[ImGuiCol_ChildBg]               = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	colors[ImGuiCol_PopupBg]               = ImVec4(0.19f, 0.19f, 0.19f, 0.92f);
	colors[ImGuiCol_Border]                = ImVec4(0.19f, 0.19f, 0.19f, 0.29f);
	colors[ImGuiCol_BorderShadow]          = ImVec4(0.00f, 0.00f, 0.00f, 0.24f);
	colors[ImGuiCol_FrameBg]               = ImVec4(0.05f, 0.05f, 0.05f, 0.54f);
	colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.19f, 0.19f, 0.19f, 0.54f);
	colors[ImGuiCol_FrameBgActive]         = ImVec4(0.20f, 0.22f, 0.23f, 1.00f);
	colors[ImGuiCol_TitleBg]               = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_TitleBgActive]         = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
	colors[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_MenuBarBg]             = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
	colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.05f, 0.05f, 0.05f, 0.54f);
	colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.34f, 0.34f, 0.34f, 0.54f);
	colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.40f, 0.40f, 0.40f, 0.54f);
	colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.56f, 0.56f, 0.56f, 0.54f);
	colors[ImGuiCol_CheckMark]             = ImVec4(0.33f, 0.67f, 0.86f, 1.00f);
	colors[ImGuiCol_SliderGrab]            = ImVec4(0.34f, 0.34f, 0.34f, 0.54f);
	colors[ImGuiCol_SliderGrabActive]      = ImVec4(0.56f, 0.56f, 0.56f, 0.54f);
	colors[ImGuiCol_Button]                = ImVec4(0.29f, 0.29f, 0.29f, 0.62f);
	colors[ImGuiCol_ButtonHovered]         = ImVec4(0.29f, 0.29f, 0.29f, 0.72f);
	colors[ImGuiCol_ButtonActive]          = ImVec4(0.29f, 0.29f, 0.23f, 1.00f);
	colors[ImGuiCol_Header]                = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
	colors[ImGuiCol_HeaderHovered]         = ImVec4(0.00f, 0.00f, 0.00f, 0.36f);
	colors[ImGuiCol_HeaderActive]          = ImVec4(0.20f, 0.22f, 0.23f, 0.33f);
	colors[ImGuiCol_Separator]             = ImVec4(0.28f, 0.28f, 0.28f, 0.29f);
	colors[ImGuiCol_SeparatorHovered]      = ImVec4(0.44f, 0.44f, 0.44f, 0.29f);
	colors[ImGuiCol_SeparatorActive]       = ImVec4(0.40f, 0.44f, 0.47f, 1.00f);
	colors[ImGuiCol_ResizeGrip]            = ImVec4(0.28f, 0.28f, 0.28f, 0.29f);
	colors[ImGuiCol_ResizeGripHovered]     = ImVec4(0.44f, 0.44f, 0.44f, 0.29f);
	colors[ImGuiCol_ResizeGripActive]      = ImVec4(0.40f, 0.44f, 0.47f, 1.00f);
	colors[ImGuiCol_Tab]                   = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
	colors[ImGuiCol_TabHovered]            = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
	// colors[ImGuiCol_TabActive]             = ImVec4(0.20f, 0.20f, 0.20f, 0.36f);
	// colors[ImGuiCol_TabUnfocused]          = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
	// colors[ImGuiCol_TabUnfocusedActive]    = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
	colors[ImGuiCol_DockingPreview]        = ImVec4(0.33f, 0.67f, 0.86f, 1.00f);
	colors[ImGuiCol_DockingEmptyBg]        = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_PlotLines]             = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_PlotLinesHovered]      = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_PlotHistogram]         = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_PlotHistogramHovered]  = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_TableHeaderBg]         = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
	colors[ImGuiCol_TableBorderStrong]     = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
	colors[ImGuiCol_TableBorderLight]      = ImVec4(0.28f, 0.28f, 0.28f, 0.29f);
	colors[ImGuiCol_TableRowBg]            = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	colors[ImGuiCol_TableRowBgAlt]         = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
	colors[ImGuiCol_TextSelectedBg]        = ImVec4(0.20f, 0.22f, 0.23f, 1.00f);
	colors[ImGuiCol_DragDropTarget]        = ImVec4(0.33f, 0.67f, 0.86f, 1.00f);
	colors[ImGuiCol_NavHighlight]          = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
	colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 0.00f, 0.00f, 0.70f);
	colors[ImGuiCol_NavWindowingDimBg]     = ImVec4(1.00f, 0.00f, 0.00f, 0.20f);
	colors[ImGuiCol_ModalWindowDimBg]      = ImVec4(1.00f, 0.00f, 0.00f, 0.35f);

	style.WindowPadding                    = ImVec2(8.00f, 8.00f);
	style.FramePadding                     = ImVec2(5.00f, 2.00f);
	style.CellPadding                      = ImVec2(6.00f, 6.00f);
	style.ItemSpacing                      = ImVec2(6.00f, 6.00f);
	style.ItemInnerSpacing                 = ImVec2(6.00f, 6.00f);
	style.TouchExtraPadding                = ImVec2(0.00f, 0.00f);
	style.IndentSpacing                    = 25;
	style.ScrollbarSize                    = 15;
	style.GrabMinSize                      = 10;
	style.WindowBorderSize                 = 2;
	style.ChildBorderSize                  = 2;
	style.PopupBorderSize                  = 2;
	style.FrameBorderSize                  = 1;
	style.TabBorderSize                    = 1;
	style.WindowRounding                   = 7;
	style.ChildRounding                    = 4;
	style.FrameRounding                    = 1;
	style.PopupRounding                    = 4;
	style.ScrollbarRounding                = 9;
	style.GrabRounding                     = 3;
	style.LogSliderDeadzone                = 4;
	style.TabRounding                      = 4;
}


void vku::init::InitImGui(VkState& vk)
{
	if (!vk.m_UseImGui)
	{
		return;
	}
	if (!ImGui::GetCurrentContext())
	{
		ImGui::CreateContext();
	}
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	// TODO : Reinit imgui backend on backend refactor
	vk.m_Backend->InitImGuiBackend(vk);
	if (vk.m_ImGuiDescriptorPool == VK_NULL_HANDLE)
	{
		vk.m_ImGuiDescriptorPool = vk.m_DescriptorSetAllocator.CreatePool(*vk.m_CPUAllocator, vk.m_LogicalDevice, 4096);
	}

	ImGui_ImplVulkan_InitInfo init_info 	= {};
	init_info.Instance                  	= vk.m_Instance;
	init_info.PhysicalDevice            	= vk.m_PhysicalDevice;
	init_info.Device                    	= vk.m_LogicalDevice;
	init_info.QueueFamily               	= vk.m_QueueFamilyIndices.m_QueueFamilies[QueueFamilyType::GraphicsAndCompute];
	init_info.Queue                     	= vk.m_GraphicsQueue;
	init_info.PipelineCache             	= VK_NULL_HANDLE;
	init_info.DescriptorPool            	= vk.m_ImGuiDescriptorPool;
	init_info.Allocator                 	= nullptr;
	init_info.MinImageCount             	= 2;
	init_info.ImageCount                	= 2;
	init_info.PipelineInfoMain.RenderPass   = vk.m_ImGuiRenderPass;
	init_info.PipelineInfoMain.Subpass      = 0;
	init_info.PipelineInfoMain.MSAASamples  = VK_SAMPLE_COUNT_1_BIT;
	if (vk.m_UseSwapchainMsaa)
	{
		init_info.PipelineInfoMain.MSAASamples = vk.m_MaxMsaaSamples;
	}
	ImGui_ImplVulkan_Init(&init_info);


	SetImGuiStyle();
}


void vku::init::InitNanoVG(VkState& vk)
{
	VKNVGCreateInfo nvgCreateInfo        = {};
	nvgCreateInfo.device                 = vk.m_LogicalDevice;
	nvgCreateInfo.gpu                    = vk.m_PhysicalDevice;
	nvgCreateInfo.renderpass             = vk.m_SwapchainImageRenderPass;
	nvgCreateInfo.cmdBuffer              = vk.m_GraphicsCommandBuffers.data();
	// NanoVG's Vulkan backend sizes its per-frame resources using this value and
	// indexes them with VkState::m_CurrentFrameIndex, so it must match the number
	// of command buffers / frames in flight rather than the swapchain image count.
	nvgCreateInfo.swapchainImageCount    = MAX_FRAMES_IN_FLIGHT;
	nvgCreateInfo.currentFrame           = &vk.m_CurrentFrameIndex;

	nvgCreateInfo.ext.colorBlendEquation = true;
	nvgCreateInfo.ext.colorWriteMask     = true;
	nvgCreateInfo.ext.dynamicState       = true;
	nvgCreateInfo.ext.sampleCount        = vk.m_UseSwapchainMsaa ? vk.m_MaxMsaaSamples : VK_SAMPLE_COUNT_1_BIT;

	int flags                            = 0;
	flags |= NVG_ANTIALIAS;
	flags |= NVG_STENCIL_STROKES;

	vk.m_NanoVG = nvgCreateVk(nvgCreateInfo, flags, vk.m_GraphicsQueue);
}

