#include "ItchParser.h"

#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <vector>

/**
 * \class BenchmarkListener
 * \brief High-throughput message sink counting parsed ITCH events.
 */
class BenchmarkListener {
public:
    uint64_t		countAddOrder = 0;
    uint64_t		countExecuted = 0;
    uint64_t		countReplace = 0;
    uint64_t		countDelete = 0;
    uint64_t		countTotalShares = 0;

    /** \brief Add Order callback. */
    inline void		onAddOrder( const hlab::MsgAddOrder &_msg ) {
        ++countAddOrder;
        countTotalShares += hlab::swap32( _msg.shares );
    }

    /** \brief Order Executed callback. */
    inline void		onOrderExecuted( const hlab::MsgOrderExecuted &_msg ) {
        ++countExecuted;
        countTotalShares += hlab::swap32( _msg.executedShares );
    }

    /** \brief Order Cancel callback. */
    inline void		onOrderCancel( const hlab::MsgOrderCancel &_msg ) {
        (void)_msg;
    }

    /** \brief Order Delete callback. */
    inline void		onOrderDelete( const hlab::MsgOrderDelete &_msg ) {
        (void)_msg;
        ++countDelete;
    }

    /** \brief Order Replace callback. */
    inline void		onOrderReplace( const hlab::MsgOrderReplace &_msg ) {
        ++countReplace;
        countTotalShares += hlab::swap32( _msg.shares );
    }

    /** \brief Trade callback. */
    inline void		onTrade( const hlab::MsgTrade &_msg ) {
        (void)_msg;
    }

    /** \brief System Event callback. */
    inline void		onSystemEvent( const hlab::MsgSystemEvent &_msg ) {
        (void)_msg;
    }

    /** \brief Unknown message fallback. */
    inline void		onUnknownMessage( char _type, const uint8_t * _pData, uint16_t _length ) {
        (void)_type;
        (void)_pData;
        (void)_length;
    }
};

/**
 * \brief Appends a framed ITCH message into a raw byte buffer.
 *
 * \tparam _tMsg Struct type of the message.
 * \param _buffer Target vector.
 * \param _msg Message payload struct.
 */
template <typename _tMsg>
void				appendFramedMessage( std::vector<uint8_t> &_buffer, const _tMsg &_msg ) {
    const uint16_t msgSize = sizeof( _tMsg );
    const uint16_t beLength = hlab::swap16( msgSize );

    const size_t curSize = _buffer.size();
    _buffer.resize( curSize + sizeof( uint16_t ) + msgSize );

    std::memcpy( &_buffer[curSize], &beLength, sizeof( uint16_t ) );
    std::memcpy( &_buffer[curSize + sizeof( uint16_t )], &_msg, msgSize );
}

/**
 * \brief Entry point for ITCH 5.0 Feed Handler verification and benchmarking.
 *
 * \param _argc Command-line argument count.
 * \param _argv Command-line argument vector.
 * \return Returns 0 on success.
 */
int main( int _argc, char * _argv[] ) {
    static_cast<void>(_argc);
    static_cast<void>(_argv);

    constexpr size_t totalPackets = 5000000;
    std::cout << "Generating " << totalPackets << " synthetic ITCH 5.0 messages..." << std::endl;

    std::vector<uint8_t> streamBuffer;
    streamBuffer.reserve( totalPackets * 40 );

    for ( size_t i = 0; i < totalPackets; ++i ) {
        switch ( i % 4 ) {
            case 0: {
                hlab::MsgAddOrder msg{};
                msg.type = 'A';
                msg.locate = hlab::swap16( 1 );
                msg.tracking = hlab::swap16( 0 );
                msg.orderReference = hlab::swap64( 1000000 + i );
                msg.side = 'B';
                msg.shares = hlab::swap32( 100 );
                std::memcpy( msg.stock, "AAPL    ", 8 );
                msg.price = hlab::swap32( 1805000 ); // $180.5000
                appendFramedMessage( streamBuffer, msg );
                break;
            }

            case 1: {
                hlab::MsgOrderExecuted msg{};
                msg.type = 'E';
                msg.locate = hlab::swap16( 1 );
                msg.tracking = hlab::swap16( 0 );
                msg.orderReference = hlab::swap64( 1000000 + i - 1 );
                msg.executedShares = hlab::swap32( 50 );
                msg.matchNumber = hlab::swap64( 555555 + i );
                appendFramedMessage( streamBuffer, msg );
                break;
            }

            case 2: {
                hlab::MsgOrderReplace msg{};
                msg.type = 'U';
                msg.locate = hlab::swap16( 1 );
                msg.tracking = hlab::swap16( 0 );
                msg.originalOrderReference = hlab::swap64( 1000000 + i );
                msg.newOrderReference = hlab::swap64( 2000000 + i );
                msg.shares = hlab::swap32( 200 );
                msg.price = hlab::swap32( 1810000 );
                appendFramedMessage( streamBuffer, msg );
                break;
            }

            case 3: {
                hlab::MsgOrderDelete msg{};
                msg.type = 'D';
                msg.locate = hlab::swap16( 1 );
                msg.tracking = hlab::swap16( 0 );
                msg.orderReference = hlab::swap64( 2000000 + i - 1 );
                appendFramedMessage( streamBuffer, msg );
                break;
            }
        }
    }

    std::cout << "Buffer generated. Total payload: " << (streamBuffer.size() / (1024.0 * 1024.0)) << " MB" << std::endl;
    std::cout << "Starting parse benchmark..." << std::endl;

    BenchmarkListener listener;

    const auto start = std::chrono::high_resolution_clock::now();
    const size_t bytesConsumed = hlab::ItchParser::parseBuffer( streamBuffer.data(), streamBuffer.size(), listener );
    const auto end = std::chrono::high_resolution_clock::now();

    const std::chrono::duration<double> elapsedSec = end - start;
    const double messagesPerSec = static_cast<double>(totalPackets) / elapsedSec.count();
    const double nanosecondsPerMsg = (elapsedSec.count() * 1e9) / static_cast<double>(totalPackets);

    std::cout << "\n--- Parser Results ---" << std::endl;
    std::cout << "Bytes Processed: " << bytesConsumed << " / " << streamBuffer.size() << std::endl;
    std::cout << "Add Orders: " << listener.countAddOrder << std::endl;
    std::cout << "Executed: " << listener.countExecuted << std::endl;
    std::cout << "Replaced: " << listener.countReplace << std::endl;
    std::cout << "Deleted: " << listener.countDelete << std::endl;
    std::cout << "Total Elapsed Time: " << elapsedSec.count() << " seconds" << std::endl;
    std::cout << "Throughput: " << (messagesPerSec / 1e6) << " Million msgs/sec" << std::endl;
    std::cout << "Average Latency per Msg: " << nanosecondsPerMsg << " ns" << std::endl;

    return 0;
}