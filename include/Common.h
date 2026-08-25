/**
 * Copyright L. Spiro 2026
 *
 * Written by: Shawn (L. Spiro) Wilcoxen
 *
 * Description: Common functions, macros, and constants.
 */

#pragma once

#include <new>

namespace hlab {

#ifdef __cpp_lib_hardware_interference_size
	constexpr size_t HLAB_CACHE_LINE = std::hardware_destructive_interference_size;
#else
	constexpr size_t HLAB_CACHE_LINE = 64;
#endif

}	// namespace hlab
