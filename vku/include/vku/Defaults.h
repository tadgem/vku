#pragma once
#include "vku/PipelineState.h"

namespace vku
{
namespace defaults
{
	inline constexpr RasterizationState DefaultRasterState{VK_POLYGON_MODE_FILL,
	                                                    VK_CULL_MODE_BACK_BIT,
	                                                    false,
	                                                    VK_COMPARE_OP_LESS,
	                                                    VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	inline constexpr RasterizationState DefaultRasterStateMSAA{VK_POLYGON_MODE_FILL,
	                                                        VK_CULL_MODE_BACK_BIT,
	                                                        true,
	                                                        VK_COMPARE_OP_LESS,
	                                                        VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	inline constexpr RasterizationState CullNoneRasterState{VK_POLYGON_MODE_FILL,
	                                                     VK_CULL_MODE_NONE,
	                                                     false,
	                                                     VK_COMPARE_OP_LESS,
	                                                     VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

	inline constexpr RasterizationState CullNoneRasterStateMSAA{VK_POLYGON_MODE_FILL,
	                                                         VK_CULL_MODE_NONE,
	                                                         true,
	                                                         VK_COMPARE_OP_LESS,
	                                                         VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};

}  // namespace defaults
}  // namespace vku
