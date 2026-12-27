#include "im3d_vku.h"

#include "Im3dShaders.hpp"
#include "im3d_math.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "vku/Buffer.h"
#include "vku/Debug.h"
#include "vku/Defaults.h"
#include "vku/Log.h"
#include "vku/Mesh.h"
#include "vku/Pipeline.h"
#include "volk.h"

static vku::ShaderStage CreateIm3dStage(vku::VkState&        vk,
                                        const char*          source,
                                        vku::ShaderStageType type,
                                        const char*          name)
{
#if defined(VKU_RT_SHADER_COMPILATION)
	vku::String shaderSource(source, *vk.m_CPUAllocator);
	return vku::ShaderStage::CreateFromSource(vk, shaderSource, type, name, name);
#else
	(void) source;
	(void) type;
	VKU_LOG_ERROR("Im3d requires VKU_RT_SHADER_COMPILATION to compile '{}'", name);
	return vku::ShaderStage(*vk.m_CPUAllocator);
#endif
}

namespace vku
{
Vector<unsigned char> ToVector(IAllocator& alloc, const unsigned char* src, uint32_t count)
{
	Vector<unsigned char> chars(alloc);
	for (uint32_t i = 0; i < count; i++)
	{
		chars.push_back(src[i]);
	}
	return chars;
}

VkuIm3dState LoadIm3D(VkState& vk)
{
	ShaderStage tris_vert =
	        CreateIm3dStage(vk, im3d_shaders::TrisVert, ShaderStageType::Vertex, "Im3dTrisVert");
	ShaderStage tris_frag =
	        CreateIm3dStage(vk, im3d_shaders::TrisFrag, ShaderStageType::Fragment, "Im3dTrisFrag");
	ShaderProgram tris_prog = ShaderProgram::CreateGraphics(vk, std::move(tris_vert), std::move(tris_frag));

	ShaderStage lines_vert =
	        CreateIm3dStage(vk, im3d_shaders::LinesVert, ShaderStageType::Vertex, "Im3dLinesVert");
	ShaderStage lines_frag =
	        CreateIm3dStage(vk, im3d_shaders::LinesFrag, ShaderStageType::Fragment, "Im3dLinesFrag");
	ShaderProgram lines_prog = ShaderProgram::CreateGraphics(vk, std::move(lines_vert), std::move(lines_frag));

	ShaderStage points_vert =
	        CreateIm3dStage(vk, im3d_shaders::PointsVert, ShaderStageType::Vertex, "Im3dPointsVert");
	ShaderStage points_frag =
	        CreateIm3dStage(vk, im3d_shaders::PointsFrag, ShaderStageType::Fragment, "Im3dPointsFrag");
	ShaderProgram points_prog = ShaderProgram::CreateGraphics(vk, std::move(points_vert), std::move(points_frag));

	Vector<VertexDataPos4> vertexData(*vk.m_CPUAllocator);
	vertexData.push_back(VertexDataPos4{{-1.0f, -1.0f, 0.0f, 1.0f}});
	vertexData.push_back(VertexDataPos4{{1.0f, -1.0f, 0.0f, 1.0f}});
	vertexData.push_back(VertexDataPos4{{1.0f, 1.0f, 0.0f, 1.0f}});
	vertexData.push_back(VertexDataPos4{{-1.0f, 1.0f, 0.0f, 1.0f}});

	Buffer vertexBuffer = buffers::CreateVertexBuffer<VertexDataPos4>(vk, vertexData);

	VkuIm3dState state;
	state.m_TriProg         = std::move(tris_prog);
	state.m_PointsProg      = std::move(points_prog);
	state.m_LinesProg       = std::move(lines_prog);
	state.m_ScreenQuadBuffer = std::move(vertexBuffer);
	return state;
}

VkuIm3dViewState AddIm3dForViewport(VkState&      vk,
                                    VkuIm3dState& state,
                                    VkRenderPass  renderPass,
                                    bool          enableMSAA,
                                    bool          enableDynamicRendering)
{
	auto               vertexDescription = VertexDataPos4::GetVertexDescription(*vk.m_CPUAllocator);

	RasterizationState tris_raster_state{VK_POLYGON_MODE_FILL,
	                                     VK_CULL_MODE_NONE,
	                                     enableMSAA,
	                                     VK_COMPARE_OP_LESS,
	                                     VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	Vector<VkFormat>   formats(*vk.m_CPUAllocator);
	formats.push_back(VK_FORMAT_R8G8B8A8_UNORM);

	VkPipelineData tris_pipeline = !enableDynamicRendering ?
	                                       pipelines::CreateRasterPipeline(vk,
	                                                                       state.m_TriProg,
	                                                                       vertexDescription,
	                                                                       tris_raster_state,
	                                                                       renderPass,
	                                                                       vk.m_SwapChainImageExtent) :

	                                       pipelines::CreateDynamicRasterPipeline(vk,
	                                                                              state.m_TriProg,
	                                                                              vertexDescription,
	                                                                              tris_raster_state,
	                                                                              vk.m_SwapChainImageExtent,
	                                                                              formats.data(),
	                                                                              static_cast<uint32_t>(formats.size()));

	Material       tris_material = Material::Create(vk, state.m_TriProg);
	tris_material.CreateBuffer(vk, 0, 1);

	RasterizationState points_raster_state{VK_POLYGON_MODE_POINT,
	                                       VK_CULL_MODE_NONE,
	                                       enableMSAA,
	                                       VK_COMPARE_OP_LESS,
	                                       VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	VkPipelineData     points_pipeline = !enableDynamicRendering ?
	                                             pipelines::CreateRasterPipeline(vk,
	                                                                             state.m_PointsProg,
	                                                                             vertexDescription,
	                                                                             points_raster_state,
	                                                                             renderPass,
	                                                                             vk.m_SwapChainImageExtent) :

	                                             pipelines::CreateDynamicRasterPipeline(vk,
	                                                                                    state.m_PointsProg,
	                                                                                    vertexDescription,
	                                                                                    points_raster_state,
	                                                                                    vk.m_SwapChainImageExtent,
	                                                                                    formats.data(),
	                                                                                    static_cast<uint32_t>(formats.size()));

	Material           points_material = Material::Create(vk, state.m_PointsProg);
	points_material.CreateBuffer(vk, 0, 1);

	RasterizationState lines_raster_state{VK_POLYGON_MODE_LINE,
	                                      VK_CULL_MODE_NONE,
	                                      enableMSAA,
	                                      VK_COMPARE_OP_LESS,
	                                      VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
	VkPipelineData     lines_pipeline = !enableDynamicRendering ?
	                                            pipelines::CreateRasterPipeline(vk,
	                                                                            state.m_LinesProg,
	                                                                            vertexDescription,
	                                                                            lines_raster_state,
	                                                                            renderPass,
	                                                                            vk.m_SwapChainImageExtent) :

	                                            pipelines::CreateDynamicRasterPipeline(vk,
	                                                                                   state.m_LinesProg,
	                                                                                   vertexDescription,
	                                                                                   lines_raster_state,
	                                                                                   vk.m_SwapChainImageExtent,
	                                                                                   formats.data(),
	                                                                                   static_cast<uint32_t>(formats.size()));

	Material           lines_material = Material::Create(vk, state.m_LinesProg);
	lines_material.CreateBuffer(vk, 0, 1);

	VkuIm3dViewState viewState;
	viewState.m_TrisMaterial   = std::move(tris_material);
	viewState.m_PointsMaterial = std::move(points_material);
	viewState.m_LinesMaterial  = std::move(lines_material);
	viewState.m_TrisPipeline   = std::move(tris_pipeline);
	viewState.m_PointsPipeline = std::move(points_pipeline);
	viewState.m_LinesPipeline  = std::move(lines_pipeline);
	return viewState;
}

VkuIm3dViewState AddIm3dForGBuffer(VkState& vk, VkuIm3dState& state)
{
	auto               vertexDescription = VertexDataPos4::GetVertexDescription(*vk.m_CPUAllocator);

	RasterizationState tris_raster_state{
	        VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	Vector<VkFormat> singleFormat(*vk.m_CPUAllocator);
	singleFormat.push_back(vk.m_SwapChainImageFormat);

	VkPipelineData tris_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                      state.m_TriProg,
	                                                                      vertexDescription,
	                                                                      tris_raster_state,
	                                                                      vk.m_SwapChainImageExtent,
	                                                                      singleFormat.data(),
	                                                                      1);

	Material       tris_material = Material::Create(vk, state.m_TriProg);
	tris_material.CreateBuffer(vk, 0, 1);

	RasterizationState points_raster_state{
	        VK_POLYGON_MODE_POINT, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	VkPipelineData points_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                        state.m_PointsProg,
	                                                                        vertexDescription,
	                                                                        points_raster_state,
	                                                                        vk.m_SwapChainImageExtent,
	                                                                        singleFormat.data(),
	                                                                        1);

	Material       points_material = Material::Create(vk, state.m_PointsProg);
	points_material.CreateBuffer(vk, 0, 1);

	RasterizationState lines_raster_state{
	        VK_POLYGON_MODE_LINE, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
	VkPipelineData lines_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                       state.m_LinesProg,
	                                                                       vertexDescription,
	                                                                       lines_raster_state,
	                                                                       vk.m_SwapChainImageExtent,
	                                                                       singleFormat.data(),
	                                                                       1);

	Material       lines_material = Material::Create(vk, state.m_LinesProg);
	lines_material.CreateBuffer(vk, 0, 1);

	VkuIm3dViewState viewState;
	viewState.m_TrisMaterial   = std::move(tris_material);
	viewState.m_PointsMaterial = std::move(points_material);
	viewState.m_LinesMaterial  = std::move(lines_material);
	viewState.m_TrisPipeline   = std::move(tris_pipeline);
	viewState.m_PointsPipeline = std::move(points_pipeline);
	viewState.m_LinesPipeline  = std::move(lines_pipeline);
	return viewState;
}

VkuIm3dViewState AddIm3dForDeferredLightPass(VkState& vk, VkuIm3dState& state, VkFormat format)
{
	auto               vertexDescription = VertexDataPos4::GetVertexDescription(*vk.m_CPUAllocator);

	RasterizationState tris_raster_state{
	        VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	Vector<VkFormat> singleFormat(*vk.m_CPUAllocator);
	singleFormat.push_back(format);

	VkPipelineData tris_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                      state.m_TriProg,
	                                                                      vertexDescription,
	                                                                      tris_raster_state,
	                                                                      vk.m_SwapChainImageExtent,
	                                                                      singleFormat.data(),
	                                                                      1);

	Material       tris_material = Material::Create(vk, state.m_TriProg);
	tris_material.CreateBuffer(vk, 0, 1);

	RasterizationState points_raster_state{
	        VK_POLYGON_MODE_POINT, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	VkPipelineData points_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                        state.m_PointsProg,
	                                                                        vertexDescription,
	                                                                        points_raster_state,
	                                                                        vk.m_SwapChainImageExtent,
	                                                                        singleFormat.data(),
	                                                                        1);

	Material       points_material = Material::Create(vk, state.m_PointsProg);
	points_material.CreateBuffer(vk, 0, 1);

	RasterizationState lines_raster_state{
	        VK_POLYGON_MODE_LINE, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
	VkPipelineData lines_pipeline = pipelines::CreateDynamicRasterPipeline(vk,
	                                                                       state.m_LinesProg,
	                                                                       vertexDescription,
	                                                                       lines_raster_state,
	                                                                       vk.m_SwapChainImageExtent,
	                                                                       singleFormat.data(),
	                                                                       1);

	Material       lines_material = Material::Create(vk, state.m_LinesProg);
	lines_material.CreateBuffer(vk, 0, 1);

	VkuIm3dViewState viewState;
	viewState.m_TrisMaterial   = std::move(tris_material);
	viewState.m_PointsMaterial = std::move(points_material);
	viewState.m_LinesMaterial  = std::move(lines_material);
	viewState.m_TrisPipeline   = std::move(tris_pipeline);
	viewState.m_PointsPipeline = std::move(points_pipeline);
	viewState.m_LinesPipeline  = std::move(lines_pipeline);
	return viewState;
}

VkuIm3dViewState AddIm3dForGBufferRenderPass(VkState& vk, VkuIm3dState& state, VkRenderPass gbufferRenderPass)
{
	auto               vertexDescription = VertexDataPos4::GetVertexDescription(*vk.m_CPUAllocator);

	RasterizationState tris_raster_state{
	        VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	Vector<VkFormat> singleFormat(*vk.m_CPUAllocator);
	singleFormat.push_back(vk.m_SwapChainImageFormat);

	VkPipelineData tris_pipeline = pipelines::CreateRasterPipeline(
	        vk, state.m_TriProg, vertexDescription, tris_raster_state, gbufferRenderPass, vk.m_SwapChainImageExtent, 1);

	Material tris_material = Material::Create(vk, state.m_TriProg);
	tris_material.CreateBuffer(vk, 0, 1);

	RasterizationState points_raster_state{
	        VK_POLYGON_MODE_POINT, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	VkPipelineData points_pipeline = pipelines::CreateRasterPipeline(vk,
	                                                                 state.m_PointsProg,
	                                                                 vertexDescription,
	                                                                 points_raster_state,
	                                                                 gbufferRenderPass,
	                                                                 vk.m_SwapChainImageExtent,
	                                                                 1);

	Material       points_material = Material::Create(vk, state.m_PointsProg);
	points_material.CreateBuffer(vk, 0, 1);

	RasterizationState lines_raster_state{
	        VK_POLYGON_MODE_LINE, VK_CULL_MODE_NONE, false, VK_COMPARE_OP_LESS, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
	VkPipelineData lines_pipeline = pipelines::CreateRasterPipeline(vk,
	                                                                state.m_LinesProg,
	                                                                vertexDescription,
	                                                                lines_raster_state,
	                                                                gbufferRenderPass,
	                                                                vk.m_SwapChainImageExtent,
	                                                                1);

	Material       lines_material = Material::Create(vk, state.m_LinesProg);
	lines_material.CreateBuffer(vk, 0, 1);

	VkuIm3dViewState viewState;
	viewState.m_TrisMaterial   = std::move(tris_material);
	viewState.m_PointsMaterial = std::move(points_material);
	viewState.m_LinesMaterial  = std::move(lines_material);
	viewState.m_TrisPipeline   = std::move(tris_pipeline);
	viewState.m_PointsPipeline = std::move(points_pipeline);
	viewState.m_LinesPipeline  = std::move(lines_pipeline);
	return viewState;
}

VkuIm3dViewState AddIm3dForForwardPass(VkState& vk, VkuIm3dState& state, bool enableDynamicRendering)
{
	auto               vertexDescription = VertexDataPos4::GetVertexDescription(*vk.m_CPUAllocator);

	RasterizationState tris_raster_state{VK_POLYGON_MODE_FILL,
	                                     VK_CULL_MODE_NONE,
	                                     vk.m_UseSwapchainMsaa,
	                                     VK_COMPARE_OP_LESS,
	                                     VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	Vector<VkFormat>   formats(*vk.m_CPUAllocator);
	formats.push_back(vk.m_SwapChainImageFormat);

	VkPipelineData tris_pipeline = !enableDynamicRendering ?
	                                       pipelines::CreateRasterPipeline(vk,
	                                                                       state.m_TriProg,
	                                                                       vertexDescription,
	                                                                       tris_raster_state,
	                                                                       vk.m_SwapchainImageRenderPass,
	                                                                       vk.m_SwapChainImageExtent) :

	                                       pipelines::CreateDynamicRasterPipeline(vk,
	                                                                              state.m_TriProg,
	                                                                              vertexDescription,
	                                                                              tris_raster_state,
	                                                                              vk.m_SwapChainImageExtent,
	                                                                              formats.data(),
	                                                                              static_cast<uint32_t>(formats.size()));

	Material       tris_material = Material::Create(vk, state.m_TriProg);
	tris_material.CreateBuffer(vk, 0, 1);

	RasterizationState points_raster_state{VK_POLYGON_MODE_POINT,
	                                       VK_CULL_MODE_NONE,
	                                       vk.m_UseSwapchainMsaa,
	                                       VK_COMPARE_OP_LESS,
	                                       VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	VkPipelineData     points_pipeline = !enableDynamicRendering ?
	                                             pipelines::CreateRasterPipeline(vk,
	                                                                             state.m_PointsProg,
	                                                                             vertexDescription,
	                                                                             points_raster_state,
	                                                                             vk.m_SwapchainImageRenderPass,
	                                                                             vk.m_SwapChainImageExtent) :

	                                             pipelines::CreateDynamicRasterPipeline(vk,
	                                                                                    state.m_PointsProg,
	                                                                                    vertexDescription,
	                                                                                    points_raster_state,
	                                                                                    vk.m_SwapChainImageExtent,
	                                                                                    formats.data(),
	                                                                                    static_cast<uint32_t>(formats.size()));

	Material           points_material = Material::Create(vk, state.m_PointsProg);
	points_material.CreateBuffer(vk, 0, 1);

	RasterizationState lines_raster_state{VK_POLYGON_MODE_LINE,
	                                      VK_CULL_MODE_NONE,
	                                      vk.m_UseSwapchainMsaa,
	                                      VK_COMPARE_OP_LESS,
	                                      VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
	VkPipelineData     lines_pipeline = !enableDynamicRendering ?
	                                            pipelines::CreateRasterPipeline(vk,
	                                                                            state.m_LinesProg,
	                                                                            vertexDescription,
	                                                                            lines_raster_state,
	                                                                            vk.m_SwapchainImageRenderPass,
	                                                                            vk.m_SwapChainImageExtent) :

	                                            pipelines::CreateDynamicRasterPipeline(vk,
	                                                                                   state.m_LinesProg,
	                                                                                   vertexDescription,
	                                                                                   lines_raster_state,
	                                                                                   vk.m_SwapChainImageExtent,
	                                                                                   formats.data(),
	                                                                                   static_cast<uint32_t>(formats.size()));

	Material           lines_material = Material::Create(vk, state.m_LinesProg);
	lines_material.CreateBuffer(vk, 0, 1);

	VkuIm3dViewState viewState;
	viewState.m_TrisMaterial   = std::move(tris_material);
	viewState.m_PointsMaterial = std::move(points_material);
	viewState.m_LinesMaterial  = std::move(lines_material);
	viewState.m_TrisPipeline   = std::move(tris_pipeline);
	viewState.m_PointsPipeline = std::move(points_pipeline);
	viewState.m_LinesPipeline  = std::move(lines_pipeline);
	return viewState;
}

void FreeIm3dViewport(VkState& vk, VkuIm3dViewState& viewState)
{
	(void) vk;
	viewState.Reset();
}

Im3d::Mat4 ToIm3D(const glm::mat4& _m)
{
	Im3d::Mat4 m(1.0);
	for (int i = 0; i < 16; ++i)
	{
		m[i] = *(&(_m[0][0]) + i);
	}
	return m;
}

void FreeIm3d(VkState& vk, VkuIm3dState& state)
{
	(void) vk;
	state.Reset();
}

void DrawIm3d(VkState&          vk,
              VkCommandBuffer&  buffer,
              uint32_t          frameIndex,
              VkuIm3dState&     state,
              VkuIm3dViewState& viewState,
              float*            _viewProj,
              uint32_t          width,
              uint32_t          height,
              bool              drawText)
{
	auto& context = Im3d::GetContext();
	debug::BeginDebugMarker(buffer, "Im3D Pass");
	struct CameraUniformData
	{
		glm::mat4 ViewProj;
		glm::vec2 ViewPort;
	};

	CameraUniformData camData{{}, {width, height}};
	memcpy(&camData.ViewProj[0][0], _viewProj, sizeof(glm::mat4));

	struct Batch
	{
		Material*             m_Material             = nullptr;
		VkPipelineData*       m_Pipeline             = nullptr;
		uint32_t              m_VerticesPerPrimitive = 0;
		uint32_t              m_TotalInstances       = 0;
		Vector<unsigned char> m_VertexBytes;
	};

	Batch batches[3] = {
	        {&viewState.m_TrisMaterial, &viewState.m_TrisPipeline, 3, 0, Vector<unsigned char>(*vk.m_CPUAllocator)},
	        {&viewState.m_LinesMaterial, &viewState.m_LinesPipeline, 2, 0, Vector<unsigned char>(*vk.m_CPUAllocator)},
	        {&viewState.m_PointsMaterial, &viewState.m_PointsPipeline, 1, 0, Vector<unsigned char>(*vk.m_CPUAllocator)},
	};

	struct DrawCall
	{
		uint32_t m_BatchIndex    = 0;
		uint32_t m_FirstInstance = 0;
		uint32_t m_InstanceCount = 0;
	};
	Vector<DrawCall> drawCalls(*vk.m_CPUAllocator);

	for (uint32_t i = 0; i < context.getDrawListCount(); i++)
	{
		auto*    drawList   = &context.getDrawLists()[i];
		uint32_t batchIndex = 0;
		switch (drawList->m_primType)
		{
			case Im3d::DrawPrimitiveType::DrawPrimitive_Triangles:
				batchIndex = 0;
				break;
			case Im3d::DrawPrimitiveType::DrawPrimitive_Lines:
				batchIndex = 1;
				break;
			case Im3d::DrawPrimitiveType::DrawPrimitive_Points:
				batchIndex = 2;
				break;
			default:
				VKU_LOG_ERROR("Im3d: unknown primitive type");
				continue;
		}

		Batch&   batch         = batches[batchIndex];
		uint32_t instanceCount = drawList->m_vertexCount / batch.m_VerticesPerPrimitive;
		if (instanceCount == 0)
		{
			continue;
		}

		const VkDeviceSize byteCount = static_cast<VkDeviceSize>(drawList->m_vertexCount) * sizeof(Im3d::VertexData);
		const size_t       oldSize   = batch.m_VertexBytes.size();
		batch.m_VertexBytes.resize(oldSize + byteCount);
		memcpy(batch.m_VertexBytes.data() + oldSize, drawList->m_vertexData, byteCount);

		drawCalls.push_back({batchIndex, batch.m_TotalInstances, instanceCount});
		batch.m_TotalInstances += instanceCount;
	}

	const Material::BufferBinding vertexBinding{0, 0, 0, Buffer::BufferType::ShaderStorage};
	const Material::BufferBinding cameraBinding{0, 1, sizeof(CameraUniformData), Buffer::BufferType::Uniform};

	for (Batch& batch : batches)
	{
		if (batch.m_TotalInstances == 0)
		{
			continue;
		}
		if (!batch.m_Material->SetBufferRange(frameIndex,
		                                      vertexBinding,
		                                      batch.m_VertexBytes.data(),
		                                      batch.m_VertexBytes.size()) ||
		    !batch.m_Material->SetBuffer(frameIndex, cameraBinding, camData))
		{
			VKU_LOG_ERROR("Im3d: failed to update material buffers");
			return;
		}
	}

	for (const DrawCall& drawCall : drawCalls)
	{
		Batch& batch = batches[drawCall.m_BatchIndex];

		VkViewport viewport{};
		viewport.x        = 0.0f;
		viewport.y        = 0.0f;
		viewport.width    = static_cast<float>(width);
		viewport.height   = static_cast<float>(height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;

		VkRect2D     scissor{};
		scissor.offset       = {0, 0};
		scissor.extent       = VkExtent2D{static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
		VkDeviceSize sizes[] = {0};
		vkCmdBindPipeline(buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, batch.m_Pipeline->m_Pipeline);
		vkCmdSetViewport(buffer, 0, 1, &viewport);
		vkCmdSetScissor(buffer, 0, 1, &scissor);
		vkCmdBindVertexBuffers(buffer, 0, 1, &state.m_ScreenQuadBuffer.m_GpuBuffer, sizes);
		vkCmdBindDescriptorSets(buffer,
		                        VK_PIPELINE_BIND_POINT_GRAPHICS,
		                        batch.m_Pipeline->m_PipelineLayout,
		                        0,
		                        1,
		                        &batch.m_Material->m_DescriptorSets[0].m_Sets[frameIndex],
		                        0,
		                        nullptr);
		const uint32_t vertexCount = batch.m_VerticesPerPrimitive == 3 ? 3u : 4u;
		vkCmdDraw(buffer, vertexCount, drawCall.m_InstanceCount, 0, drawCall.m_FirstInstance);
	}
	debug::EndDebugMarker(buffer);
	if (!drawText)
	{
		return;
	}

	DrawIm3dTextListsImGui(vk.m_SwapChainImageExtent.width, vk.m_SwapChainImageExtent.height, camData.ViewProj);
}

void DrawIm3dTextListsImGui(uint32_t width, uint32_t height, glm::mat4 _viewProj)
{
	// Using ImGui here as a simple means of rendering text draw lists, however as
	// with primitives the application is free to draw text in any conceivable
	// manner.

	// Invisible ImGui window which covers the screen.
	ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32_BLACK_TRANS);
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
	ImGui::SetNextWindowSize(ImVec2((float) width, (float) height));
	ImGui::Begin("Invisible",
	             nullptr,
	             0 | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
	                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
	                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus);

	DrawIm3dTextListsImGuiAsChild(_viewProj);

	ImGui::End();
	ImGui::PopStyleColor(1);
}

void DrawIm3dTextListsImGuiAsChild(glm::mat4 _viewProj)
{
	ImDrawList*      imDrawList = ImGui::GetWindowDrawList();
	uint32_t         _count     = Im3d::GetTextDrawListCount();
	const Im3d::Mat4 viewProj   = ToIm3D(_viewProj);
	for (uint32_t i = 0; i < _count; ++i)
	{
		const Im3d::TextDrawList& textDrawList = Im3d::GetTextDrawLists()[i];

		if (textDrawList.m_layerId == Im3d::MakeId("NamedLayer"))
		{
			// The application may group primitives into layers, which can be used to
			// change the draw state (e.g. enable depth testing, use a different
			// shader)
		}

		for (uint32_t j = 0; j < textDrawList.m_textDataCount; ++j)
		{
			const Im3d::TextData& textData = textDrawList.m_textData[j];
			if (textData.m_positionSize.w == 0.0f || textData.m_color.getA() == 0.0f)
			{
				continue;
			}

			// Project world -> screen space.
			Im3d::Vec4 clip =
			        viewProj *
			        Im3d::Vec4(textData.m_positionSize.x, textData.m_positionSize.y, textData.m_positionSize.z, 1.0f);
			Im3d::Vec2 screen = Im3d::Vec2(clip.x / clip.w, clip.y / clip.w);

			// Cull text which falls offscreen. Note that this doesn't take into
			// account text size but works well enough in practice.
			if (clip.w < 0.0f || screen.x >= 1.0f || screen.y >= 1.0f)
			{
				continue;
			}

			// Pixel coordinates for the ImGuiWindow ImGui.
			screen           = screen * Im3d::Vec2(0.5f) + Im3d::Vec2(0.5f);
			auto windowSize  = ImGui::GetWindowSize();
			screen           = screen * Im3d::Vec2{windowSize.x, windowSize.y};

			// All text data is stored in a single buffer; each textData instance has
			// an offset into this buffer.
			const char* text = textDrawList.m_textBuffer + textData.m_textBufferOffset;

			// Calculate the final text size in pixels to apply alignment flags
			// correctly.
			ImGui::SetWindowFontScale(
			        textData.m_positionSize.w);  // NB no CalcTextSize API which takes a font/size directly...
			auto textSize = ImGui::CalcTextSize(text, text + textData.m_textLength);
			ImGui::SetWindowFontScale(1.0f);

			// Generate a pixel offset based on text flags.
			Im3d::Vec2 textOffset = Im3d::Vec2(-textSize.x * 0.5f, -textSize.y * 0.5f);  // default to center
			if ((textData.m_flags & Im3d::TextFlags_AlignLeft) != 0)
			{
				textOffset.x = -textSize.x;
			}
			else if ((textData.m_flags & Im3d::TextFlags_AlignRight) != 0)
			{
				textOffset.x = 0.0f;
			}

			if ((textData.m_flags & Im3d::TextFlags_AlignTop) != 0)
			{
				textOffset.y = -textSize.y;
			}
			else if ((textData.m_flags & Im3d::TextFlags_AlignBottom) != 0)
			{
				textOffset.y = 0.0f;
			}
			ImFont* font     = nullptr;
			// Add text to the window draw list.
			screen           = screen + textOffset;
			ImVec2 windowPos = ImGui::GetWindowPos();
			ImVec2 imguiScreen{windowPos.x + screen.x, windowPos.y + screen.y};
			imDrawList->AddText(font,
			                    (float) (textData.m_positionSize.w * ImGui::GetFontSize()),
			                    imguiScreen,
			                    textData.m_color.getABGR(),
			                    text,
			                    text + textData.m_textLength);
		}
	}
}
}  // namespace vku
