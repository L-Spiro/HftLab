/**
 * Copyright L. Spiro 2026
 *
 * Written by: Shawn (L. Spiro) Wilcoxen
 *
 * Description: A single-procuer/single-consumer lock-free ring buffer; something you might expect to see in HFT.
 *	The focus on performance is heavy here:
 *	- Cache-line aligned using std::hardware_destructive_interference_size to eliminate false sharing.
 *	- Cached producer-only and consumer-only values for quick slot checks.
 *  - No modulus.  Bit-masking used for wrapping.
 *	- Explicit acquire/release memory ordering without full sequential consistency overhead (std::memory_order_acquire/std::memory_order_release).
 *	- No allocations.
 */

 #pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>

#if defined( _MSC_VER )
#pragma warning( push )
#pragma warning( disable : 4324 ) // warning C4324: 'hlab::SpscRingBuffer<MarketTick,65536>': structure was padded due to alignment specifier
#endif	// _MSC_VER

 namespace hlab {

	/**
	 * Class SpscRingBuffer
	 * \brief A performance-foxued lock-free ring buffer as you might find in HFT.
	 * 
	 * Description: A single-procuer/single-consumer lock-free ring buffer; something you might expect to see in HFT.
	 *	The focus on performance is heavy here:
	 *	- Cache-line aligned using std::hardware_destructive_interference_size to eliminate false sharing.
	 *	- Cached producer-only and consumer-only values for quick slot checks.
	 *  - No modulus.  Bit-masking used for wrapping.
	 *	- Explicit acquire/release memory ordering without full sequential consistency overhead (std::memory_order_acquire/std::memory_order_release).
	 *	- No allocations.
	 *
	 * \tparam type The element type to store.
	 * \tparam capacity The maximum capacity (must be a power of two).
	 */
	template <typename thisType, size_t thisCapacity>
	class SpscRingBuffer {
		static_assert( (thisCapacity != 0) && ((thisCapacity & (thisCapacity - 1)) == 0), "Capacity must be a power of two." );
	public :
		SpscRingBuffer() {
		}
		~SpscRingBuffer() {
			thisType tmp;
			while ( pop( tmp ) ) {}
		}
		
		
		// == Functions.
		/**
		 * Constructs an item in-place at the tail of the buffer.
		 * 
		 * \tparam targs		Variadic argument types for the constructor.
		 * \param args			Arguments forwarded to the constructor of thisType.
		 * \return				Returns true if successfully emplaced, or false if the buffer is full.
		 **/
		template <typename ... targs>
		inline bool													emplace( targs &&... args ) {
			const auto curWrite = writeIdx.load( std::memory_order_relaxed );

			// We keep a cached read pointer so we can do a quick cache-happy check for capacity here.
			//	We only need to know that a single slot is free, so we make that check quick and then
			//	do more work if said check fails.
			if ( (curWrite - cachedRead) >= capacity() ) {
				// There are no free slots at lest according to our cached values.
				// But the cache might be obsolete.  Update it and try again.
				cachedRead = readIdx.load( std::memory_order_acquire );
				if ( (curWrite - cachedRead) >= capacity() ) {
					// Still failing?
					return false;
				}
			}

			// We have at least 1 free slot at curWrite.  Construct it.
			const size_t finalIdx = curWrite & mask;
			::new ( static_cast<void *>(&storage[finalIdx].buffer) ) thisType( std::forward<targs>( args )... );

			// Publish it.
			writeIdx.store( curWrite + 1, std::memory_order_release );
			return true;
		}

		/**
		 * Pops an item from the head of the buffer.
		 * 
		 * \param out			Holds the return item if the function itself returns true.
		 * \return				Returns true if there are items to be popped, false otherwise.
		 **/
		inline bool													pop( thisType &out ) {
			const auto curRead = readIdx.load( std::memory_order_relaxed );

			// Speed up the check by checking against our cached value first.
			if ( curRead >= cachedWrite ) {
				// As with emplace(), the fast version failed, so we update our cache and try again.
				cachedWrite = writeIdx.load( std::memory_order_acquire );
				// And try again.
				if ( curRead >= cachedWrite ) { return false; }
			}

			// There is an item to pop.  Let's get poppin'.
			const size_t finalIdx = curRead & mask;
			thisType * itemToPop = reinterpret_cast<thisType *>(&storage[finalIdx].buffer);
			out = std::move( (*itemToPop) );
			itemToPop->~thisType();

			// Publish.
			readIdx.store( curRead + 1, std::memory_order_release );
			return true;
		}

		/**
		 * Copies an item into the ring buffer.
		 * 
		 * \param val			The value to copy.
		 * \return				Returns true if successfully pushed, or false if the buffer is full.
		 **/
		inline bool													push( const thisType &val ) {
			return emplace( val );
		}

		/**
		 * Moves an item into the ring buffer.
		 * 
		 * \param val			The rvalue to move.
		 * \return				Returns true if successfully pushed, or false if the buffer is full.
		 **/
		inline bool													push( thisType && val ) {
			return emplace( std::move( val ) );
		}

		/**
		 * Checks if the buffer is empty.
		 * 
	     * \return				Returns true if empty, false otherwise
		 **/
		inline bool													empty() const {
			return readIdx.load( std::memory_order_relaxed ) >= writeIdx.load( std::memory_order_relaxed );
			// readIdx should never be > writeIdx, but I prefer to code with aggressive safety.
		}

		/**
		 * Gets the total capacity of the ring buffer.
		 * 
		 * \return				Returns the total capacity of the ring buffer.
		 **/
		inline constexpr size_t										capacity() const { return thisCapacity; }

	protected :
		// == Types.
		/** Type-erased storage for a single item.  Deferred construction allows for more precise control over the construction and destruction of items. */
		struct storageSlot {
			alignas( alignof( thisType ) )
			std::byte												buffer[sizeof(thisType)];
		};

		// == Members.
		static constexpr uint64_t									mask = thisCapacity - 1;				/**< The bit mask for keeping our pointers in bounds. */

		storageSlot													storage[thisCapacity];					/**< The ring buffer itself. Item lifecycles are managed manually. */
		
		alignas( std::hardware_destructive_interference_size )		std::atomic<uint64_t> writeIdx = 0;		/**< Producer-owned sequence tracking on dedicated cache line. */
		uint64_t													cachedRead = 0;							/**< Producer's local copy of consumer's head index. */

		alignas( std::hardware_destructive_interference_size )		std::atomic<uint64_t> readIdx = 0;		/**< Consumer-owned sequence tracking on dedicated cache line. */
		uint64_t													cachedWrite = 0;						/**< Consumer's local copy of consumer's tail index. */

	};

}	// namespace hlab

#if defined( _MSC_VER )
#pragma warning( pop )
#endif	// _MSC_VER
