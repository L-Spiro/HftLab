#include "../include/SpscRingBuffer.h"

#include "SpscRingBuffer.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <pthread.h>
#endif

#if defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#endif

/**
 * \struct MarketTick
 * \brief Sample low-latency market tick payload.
 */
struct MarketTick {
    uint64_t								sequence;								/**< Monotonic sequence identifier. */    
    uint64_t								timestampNs;							/**< Nanosecond timestamp. */    
    double									price;									/**< Simulated price level. */    
    uint32_t								quantity;								/**< Quantity traded or resting. */
};

/**
 * \brief Pins a given thread to a specific logical CPU core.
 *
 * \param _thread Reference to the standard thread object.
 * \param _coreId The zero-based index of the logical core.
 * \return Returns true if the affinity was successfully set.
 */
bool pinThreadToCore( std::thread &_thread, uint32_t _coreId ) {
#if defined(_WIN32)
    HANDLE handle = static_cast<HANDLE>(_thread.native_handle());
    DWORD_PTR mask = static_cast<DWORD_PTR>(1ull << _coreId);
    return SetThreadAffinityMask( handle, mask ) != 0;
#elif defined(__linux__)
    cpu_set_t cpuset;
    CPU_ZERO( &cpuset );
    CPU_SET( _coreId, &cpuset );
    return pthread_setaffinity_np( _thread.native_handle(), sizeof(cpu_set_t), &cpuset ) == 0;
#else
    static_cast<void>(_thread);
    static_cast<void>(_coreId);
    return false; // macOS does not support strict core pinning via POSIX.
#endif
}

/**
 * \brief Produces sequential market ticks into the ring buffer.
 *
 * \param[in,out] _ring						Reference to the SPSC buffer.
 * \param[in] _count						Total number of ticks to produce.
 */
void producerThread( hlab::SpscRingBuffer<MarketTick, 65536> &_ring, uint64_t _count ) {
    for ( uint64_t i = 0; i < _count; ++i ) {
        MarketTick tick;
        tick.sequence = i;
        tick.timestampNs = static_cast<uint64_t>(i * 100);
        tick.price = 150.25 + static_cast<double>(i % 100) * 0.01;
        tick.quantity = static_cast<uint32_t>((i % 10) + 1);

        while ( !_ring.push( tick ) ) {
#if defined(__x86_64__) || defined(_M_X64)
            _mm_pause();
#endif
        }
    }
}

/**
 * \brief Consumes market ticks and validates monotonic ordering.
 *
 * \param[in,out] _ring Reference to the SPSC buffer.
 * \param[in] _count Total number of ticks expected.
 * \param[out] _success Set to true if all ticks arrived in exact order without loss.
 */
void consumerThread( hlab::SpscRingBuffer<MarketTick, 65536> &_ring, uint64_t _count, bool &_success ) {
    uint64_t expectedSeq = 0;
    _success = true;

    while ( expectedSeq < _count ) {
        MarketTick receivedTick;
        if ( _ring.pop( receivedTick ) ) {
            if ( receivedTick.sequence != expectedSeq ) {
                _success = false;
            }
            ++expectedSeq;
        }
        else {
#if defined(__x86_64__) || defined(_M_X64)
            _mm_pause();
#endif
        }
    }
}

/**
 * \brief Entry point for SPSC Ring Buffer verification and throughput benchmarking.
 *
 * \param[in] _argc Command-line argument count.
 * \param[in] _argv Command-line argument vector.
 * \return Returns 0 on success, 1 on validation failure.
 */
int main( int _argc, char * _argv[] ) {
    static_cast<void>(_argc);
    static_cast<void>(_argv);

    constexpr uint64_t totalMessages = 10000000;
    
    // Allocate the ~2MB buffer on the heap to avoid a 1MB MSVC stack overflow.
    auto buffer = std::make_unique<hlab::SpscRingBuffer<MarketTick, 65536>>();

    std::cout << "Starting SPSC Ring Buffer Benchmark..." << std::endl;
    std::cout << "Total messages: " << totalMessages << std::endl;
    std::cout << "Buffer capacity: " << buffer->capacity() << " slots" << std::endl;

    bool success = false;
    const auto start = std::chrono::high_resolution_clock::now();

    // Dereference the unique_ptr to pass by reference to the worker threads.
    std::thread producer( producerThread, std::ref( (*buffer) ), totalMessages );
    std::thread consumer( consumerThread, std::ref( (*buffer) ), totalMessages, std::ref( success ) );

	pinThreadToCore( producer, 2 );
    pinThreadToCore( consumer, 3 );

    producer.join();
    consumer.join();

    const auto end = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double> elapsedSec = end - start;

    const double messagesPerSec = static_cast<double>(totalMessages) / elapsedSec.count();
    const double nanosecondsPerMsg = (elapsedSec.count() * 1e9) / static_cast<double>(totalMessages);

    std::cout << "\n--- Results ---" << std::endl;
    std::cout << "Status: " << (success ? "PASSED (100% Correct Order)" : "FAILED (Sequence Mismatch)") << std::endl;
    std::cout << "Elapsed Time: " << elapsedSec.count() << " seconds" << std::endl;
    std::cout << "Throughput: " << (messagesPerSec / 1e6) << " Million msgs/sec" << std::endl;
    std::cout << "Average Latency per Item: " << nanosecondsPerMsg << " ns" << std::endl;

    if ( !success ) {
        return 1;
    }
    else {
        return 0;
    }
}
