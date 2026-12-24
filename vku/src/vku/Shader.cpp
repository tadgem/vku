#include "vku/Shader.h"

#include "vku/Log.h"
#include "vku/Macros.h"
#include "volk.h"

#include VKU_FILESYSTEM_ALIAS
#include VKU_STRING_STREAM_ALIAS
#include VKU_REGEX_ALIAS

#if defined(VKU_RT_SHADER_COMPILATION)
#include "shaderc/shaderc.h"
#endif

#include <cstring>
#include <string>

namespace vku
{

#if defined(VKU_RT_SHADER_COMPILATION)
static shaderc_shader_kind GetShadercShaderKind(ShaderStageType type)
{
	switch (type)
	{
		case ShaderStageType::Vertex:
			return shaderc_glsl_vertex_shader;
		case ShaderStageType::Fragment:
			return shaderc_glsl_fragment_shader;
		case ShaderStageType::Compute:
			return shaderc_glsl_compute_shader;
		default:
			return shaderc_glsl_vertex_shader;
	}
}

StageBinary CreateStageBinaryFromSource(VkState& vk, ShaderStageType type, const String& source, const char* shaderName)
{
	StageBinary        bin(*vk.m_CPUAllocator);

	shaderc_compiler_t compiler = shaderc_compiler_initialize();
	if (compiler == nullptr)
	{
		VKU_LOG_ERROR("Failed to initialize shaderc compiler");
		return bin;
	}

	shaderc_compile_options_t options = shaderc_compile_options_initialize();
	shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_2);
	shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);
	// Preserve OpName debug info so spirv-reflect can recover descriptor /
	// member names (required by vku's name-based Material binding lookup).
	shaderc_compile_options_set_generate_debug_info(options);

	shaderc_compilation_result_t result = shaderc_compile_into_spv(
	        compiler, source.c_str(), source.size(), GetShadercShaderKind(type), shaderName, "main", options);

	if (result == nullptr)
	{
		VKU_LOG_ERROR("Failed to compile shader '{}' : shaderc returned null", shaderName);
		shaderc_compile_options_release(options);
		shaderc_compiler_release(compiler);
		return bin;
	}

	if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success)
	{
		VKU_LOG_ERROR("Failed to compile shader '{}' : {}", shaderName, shaderc_result_get_error_message(result));
		shaderc_result_release(result);
		shaderc_compile_options_release(options);
		shaderc_compiler_release(compiler);
		return bin;
	}

	VKU_LOG_INFO("shaderc: compilation successful for '{}'", shaderName);

	const char*  bytes  = shaderc_result_get_bytes(result);
	const size_t length = shaderc_result_get_length(result);

	if (bytes == nullptr || length == 0)
	{
		VKU_LOG_ERROR("Failed to compile shader '{}' : no SPIR-V produced", shaderName);
		shaderc_result_release(result);
		shaderc_compile_options_release(options);
		shaderc_compiler_release(compiler);
		return bin;
	}

	bin.resize(length);
	std::memcpy(bin.data(), bytes, length);

	shaderc_result_release(result);
	shaderc_compile_options_release(options);
	shaderc_compiler_release(compiler);

	return bin;
}
#endif

ShaderStage::ShaderStage(IAllocator& alloc)
    : m_Name(alloc), m_StageBinary(alloc), m_PushConstants(alloc), m_LayoutDatas(alloc)
{}

vku::ShaderStage::ShaderStage(ShaderStage&& other) noexcept
    : m_Owner(other.m_Owner)
    , m_Name(std::move(other.m_Name))
    , m_StageBinary(std::move(other.m_StageBinary))
    , m_Module(other.m_Module)
    , m_Type(other.m_Type)
    , m_PushConstants(std::move(other.m_PushConstants))
    , m_LayoutDatas(std::move(other.m_LayoutDatas))
{
	other.m_Owner   = nullptr;
	other.m_Module  = VK_NULL_HANDLE;
}

vku::ShaderStage& vku::ShaderStage::operator=(ShaderStage&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_Owner         = other.m_Owner;
		m_Name          = std::move(other.m_Name);
		m_StageBinary   = std::move(other.m_StageBinary);
		m_Module        = other.m_Module;
		m_Type          = other.m_Type;
		m_PushConstants = std::move(other.m_PushConstants);
		m_LayoutDatas   = std::move(other.m_LayoutDatas);
		other.m_Owner   = nullptr;
		other.m_Module  = VK_NULL_HANDLE;
	}
	return *this;
}

vku::ShaderStage::~ShaderStage()
{
	Reset();
}

void vku::ShaderStage::Reset()
{
	if (m_Module != VK_NULL_HANDLE)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot destroy shader stage with no valid VkState owner");
		if (m_Owner != nullptr)
		{
			vkDestroyShaderModule(m_Owner->m_LogicalDevice, m_Module, nullptr);
		}
	}
	m_Owner = nullptr;
	m_Module = VK_NULL_HANDLE;
	m_StageBinary.clear();
	m_LayoutDatas.clear();
	m_PushConstants.clear();
}

void ShaderStage::Free(VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Shader stage freed with wrong or moved-from VkState");
	Reset();
}

vku::ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
    : m_Owner(other.m_Owner)
    , m_Stages(std::move(other.m_Stages))
    , m_DescriptorSetLayout(other.m_DescriptorSetLayout)
    , m_PushConstantRanges(std::move(other.m_PushConstantRanges))
{
	other.m_Owner = nullptr;
	other.m_DescriptorSetLayout = VK_NULL_HANDLE;
}

vku::ShaderProgram& vku::ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_Owner                = other.m_Owner;
		m_Stages               = std::move(other.m_Stages);
		m_DescriptorSetLayout  = other.m_DescriptorSetLayout;
		m_PushConstantRanges   = std::move(other.m_PushConstantRanges);
		other.m_Owner              = nullptr;
		other.m_DescriptorSetLayout = VK_NULL_HANDLE;
	}
	return *this;
}

vku::ShaderProgram::~ShaderProgram()
{
	Reset();
}

void vku::ShaderProgram::Reset()
{
	if (m_DescriptorSetLayout != VK_NULL_HANDLE)
	{
		VKU_ASSERT(m_Owner != nullptr, "Cannot destroy shader program with no valid VkState owner");
		if (m_Owner != nullptr)
		{
			vkDestroyDescriptorSetLayout(m_Owner->m_LogicalDevice, m_DescriptorSetLayout, nullptr);
		}
	}
	m_Stages.clear();
	m_PushConstantRanges.clear();
	m_Owner = nullptr;
	m_DescriptorSetLayout = VK_NULL_HANDLE;
}

void ShaderProgram::Free(VkState& vk)
{
	(void) vk;
	VKU_ASSERT(m_Owner == &vk, "Shader program freed with wrong or moved-from VkState");
	Reset();
}

ShaderProgram ShaderProgram::CreateCompute(VkState& vk, ShaderStage&& compute)
{
	VkDescriptorSetLayout                layout;

	Vector<VkDescriptorSetLayoutBinding> bindings(*vk.m_CPUAllocator);
	for (auto& layoutData : compute.m_LayoutDatas)
	{
		for (auto& binding : layoutData.m_Bindings)
		{
			bindings.push_back(binding);
		}
	}
	VkDescriptorSetLayoutCreateInfo layoutInfo{};
	layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
	layoutInfo.pBindings    = bindings.data();

	VK_CHECK(vkCreateDescriptorSetLayout(vk.m_LogicalDevice, &layoutInfo, nullptr, &layout))

	Vector<ShaderStage> stages(*vk.m_CPUAllocator);
	stages.push_back(std::move(compute));
	auto shader = ShaderProgram(vk, std::move(stages), layout);
	return shader;
}

ShaderProgram::ShaderProgram(VkState& vk, Vector<ShaderStage> shaderStages, VkDescriptorSetLayout layout)
    : m_Owner(&vk)
    , m_Stages(std::move(shaderStages))
    , m_DescriptorSetLayout(layout)
    , m_PushConstantRanges(*vk.m_CPUAllocator)
{
	BuildPushConstantRanges();
}

void ShaderProgram::BuildPushConstantRanges()
{
	// update
	// valid combos:
	// 1 stage has 1 push constant block
	// both stages share the same push constant block
	// each stage has a separate push constant block
	// e.g. only ever 1 block per stage
	for (auto& stage : m_Stages)
	{
		VKU_LOG_INFO("DBGPUSH stage={} pushConstantCount={}", stage.m_Name, stage.m_PushConstants.size());
		for (auto& pc : stage.m_PushConstants)
		{
			VKU_LOG_INFO("DBGPUSH   name={} offset={} size={} stageFlags={}",
			             pc.m_Name,
			             pc.m_Offset,
			             pc.m_Size,
			             static_cast<uint32_t>(pc.m_Stage));
		}
		if (stage.m_PushConstants.empty())
		{
			continue;
		}

		if (stage.m_PushConstants.size() > 1)
		{
			VKU_LOG_ERROR(
			        "VulkanAPI : CreateRasterizationPipeline : Supplied stage "
			        "has more than 1 push constant block, this is not allowed.");
			continue;
		}

		PushConstantBlock& block = stage.m_PushConstants[0];

		bool               skip  = false;

		for (auto& range : m_PushConstantRanges)
		{
			if (block.m_Offset == range.offset && block.m_Size == range.size)
			{
				range.stageFlags |= block.m_Stage;
			}
		}

		if (skip)
		{
			continue;
		}

		VkPushConstantRange range{};
		range.offset     = block.m_Offset;
		range.size       = block.m_Size;
		range.stageFlags = block.m_Stage;

		m_PushConstantRanges.push_back(range);
	}
}

uint32_t ShaderProgram::GetPushConstantRangeCount() const
{
	return static_cast<uint32_t>(m_PushConstantRanges.size());
}

VkPipelineLayoutCreateInfo ShaderProgram::GetPipelineLayoutCreateInfo() const
{
	VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.setLayoutCount         = 1;
	pipelineLayoutInfo.pSetLayouts            = &m_DescriptorSetLayout;
	pipelineLayoutInfo.pushConstantRangeCount = GetPushConstantRangeCount();
	pipelineLayoutInfo.pPushConstantRanges    = !m_PushConstantRanges.empty() ? m_PushConstantRanges.data() : nullptr;

	return pipelineLayoutInfo;
}

VkShaderModule CreateShaderModule(VkState& vk, const StageBinary& data)
{
	VkShaderModuleCreateInfo createInfo{};
	createInfo.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.codeSize = static_cast<uint32_t>(data.size());
	createInfo.pCode    = reinterpret_cast<const uint32_t*>(data.data());

	VkShaderModule shaderModule;
	if (vkCreateShaderModule(vk.m_LogicalDevice, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to create shader module!");
	}
	return shaderModule;
}

VkShaderModule CreateShaderModuleRaw(VkState& vk, const unsigned char* data, size_t length)
{
	VkShaderModuleCreateInfo createInfo{};
	createInfo.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.codeSize = static_cast<uint32_t>(length);
	createInfo.pCode    = reinterpret_cast<const uint32_t*>(data);

	VkShaderModule shaderModule;
	if (vkCreateShaderModule(vk.m_LogicalDevice, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
	{
		VKU_LOG_ERROR("Failed to create shader module!");
	}
	return shaderModule;
}

// Recursively resolves #include "..." directives relative to the including
// file's directory, producing a single self contained GLSL source string.
static void ResolveShaderIncludes(VkState& vk, const std::string& filePath, String& output, int depth)
{
	if (depth > 32)
	{
		VKU_LOG_ERROR("Shader include depth exceeded while resolving '{}'", filePath);
		return;
	}

	String            loaded = vk.m_Backend->LoadStringFromPath(vk, filePath.c_str());
	std::string       source(loaded.c_str());

	const std::string dir = VKU_FILESYSTEM_NS::filesystem::path(filePath).parent_path().string();

	IStringStream     iss(loaded.c_str());
	for (std::string line; std::getline(iss, line);)
	{
		const size_t includePos = line.find("#include");
		if (includePos != std::string::npos)
		{
			const size_t firstQuote = line.find('"');
			const size_t lastQuote  = line.rfind('"');
			if (firstQuote != std::string::npos && lastQuote != std::string::npos && lastQuote > firstQuote)
			{
				const std::string includeName = line.substr(firstQuote + 1, lastQuote - firstQuote - 1);
				const std::string includePath = dir.empty() ? includeName : dir + "/" + includeName;
				ResolveShaderIncludes(vk, includePath, output, depth + 1);
				continue;
			}
		}
		output += line + "\n";
	}
}

String ShaderStage::LoadShaderSource(VkState& vk, const char* path)
{
	String output(*vk.m_CPUAllocator);
	ResolveShaderIncludes(vk, std::string(path), output, 0);
	return output;
}
}  // namespace vku
