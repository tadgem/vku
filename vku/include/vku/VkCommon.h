#pragma once

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include "vku/Alias.h"
#include "vku/Allocator.h"
#include "vku/Macros.h"
#include <cassert>
#include <cstring>

struct NVGcontext;

// Forward declarations for VMA handles so VMA itself stays out of public headers.
struct VmaAllocator_T;
struct VmaAllocation_T;
using VmaAllocator = VmaAllocator_T*;
using VmaAllocation = VmaAllocation_T*;

namespace vku
{
struct VkState;
using StageBinary = Vector<unsigned char>;
}  // namespace vku
