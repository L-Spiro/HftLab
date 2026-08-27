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

	// == Constants.
#ifdef __cpp_lib_hardware_interference_size
	constexpr size_t HLAB_CACHE_LINE = std::hardware_destructive_interference_size;
#else
	constexpr size_t HLAB_CACHE_LINE = 64;
#endif


	// == Functions.
	/**
	 * \brief Converts a 16-bit big-endian integer to host byte order.
	 *
	 * \param val Value in big-endian format.
	 * \return Host order integer.
	 */
	inline uint16_t					swap16( uint16_t val ) {
#if defined(_MSC_VER)
		return _byteswap_ushort( val );
#else
		return __builtin_bswap16( val );
#endif
	}

	/**
	 * \brief Converts a 32-bit big-endian integer to host byte order.
	 *
	 * \param val Value in big-endian format.
	 * \return Host order integer.
	 */
	inline uint32_t					swap32( uint32_t val ) {
#if defined(_MSC_VER)
		return _byteswap_ulong( val );
#else
		return __builtin_bswap32( val );
#endif
	}

	/**
	 * \brief Converts a 64-bit big-endian integer to host byte order.
	 *
	 * \param val Value in big-endian format.
	 * \return Host order integer.
	 */
	inline uint64_t					swap64( uint64_t val ) {
#if defined(_MSC_VER)
		return _byteswap_uint64( val );
#else
		return __builtin_bswap64( val );
#endif
	}

}	// namespace hlab
