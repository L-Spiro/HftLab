#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#if defined(_MSC_VER)
#include <stdlib.h>
#endif

namespace hlab {

#pragma pack( push, 1 )

	/**
	 * \struct MsgSystemEvent
	 * \brief System Event Message ('S'). Size: 12 bytes.
	 */
	struct MsgSystemEvent {
		char					type;										/**< Message Type: 'S'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		char					eventCode;									/**< Event Code ('O' = Start of Messages, 'C' = End of Day, etc.) */
	};

	/**
	 * \struct MsgAddOrder
	 * \brief Add Order Message - No MPID Attribution ('A'). Size: 36 bytes.
	 */
	struct MsgAddOrder {
		char					type;										/**< Message Type: 'A'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				orderReference;								/**< Unique order reference number. */
		char					side;										/**< Buy/Sell indicator: 'B' = Buy, 'S' = Sell. */
		uint32_t				shares;										/**< Quantity of shares. */
		char					stock[8];									/**< Stock ticker symbol (8 bytes space-padded). */
		uint32_t				price;										/**< Price fixed-point (4 implied decimal places). */
	};

	/**
	 * \struct MsgOrderExecuted
	 * \brief Order Executed Message ('E'). Size: 31 bytes.
	 */
	struct MsgOrderExecuted {
		char					type;										/**< Message Type: 'E'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				orderReference;								/**< Reference number of resting order. */
		uint32_t				executedShares;								/**< Number of shares executed. */
		uint64_t				matchNumber;								/**< NASDAQ execution match identifier. */
	};

	/**
	 * \struct MsgOrderCancel
	 * \brief Order Cancel / Partial Cancel Message ('X'). Size: 23 bytes.
	 */
	struct MsgOrderCancel {
		char					type;										/**< Message Type: 'X'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				orderReference;								/**< Reference number of resting order. */
		uint32_t				canceledShares;								/**< Number of shares canceled. */
	};

	/**
	 * \struct MsgOrderDelete
	 * \brief Order Delete Message ('D'). Size: 19 bytes.
	 */
	struct MsgOrderDelete {
		char					type;										/**< Message Type: 'D'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				orderReference;								/**< Reference number of resting order to remove. */
	};

	/**
	 * \struct MsgOrderReplace
	 * \brief Order Replace Message ('U'). Size: 35 bytes.
	 */
	struct MsgOrderReplace {
		char					type;										/**< Message Type: 'U'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				originalOrderReference;						/**< Original order reference number. */
		uint64_t				newOrderReference;							/**< New order reference number. */
		uint32_t				shares;										/**< New share quantity. */
		uint32_t				price;										/**< New price fixed-point. */
	};

	/**
	 * \struct MsgTrade
	 * \brief Non-Cross Trade Message ('P'). Size: 44 bytes.
	 */
	struct MsgTrade {
		char					type;										/**< Message Type: 'P'. */
		uint16_t				locate;										/**< Stock locate code. */
		uint16_t				tracking;									/**< Tracking sequence number. */
		uint8_t					timestamp[6];								/**< 48-bit big-endian nanoseconds timestamp. */
		uint64_t				orderReference;								/**< Unique order reference number. */
		char					side;										/**< Buy/Sell indicator. */
		uint32_t				shares;										/**< Quantity executed. */
		char					stock[8];									/**< Stock ticker symbol. */
		uint32_t				price;										/**< Execution price. */
		uint64_t				matchNumber;								/**< NASDAQ execution match identifier. */
	};

	#pragma pack( pop )


	/**
	 * \brief Converts a 48-bit (6-byte) ITCH timestamp into a 64-bit nanosecond integer.
	 *
	 * \param pBytes			Pointer to 6 contiguous big-endian bytes.
	 * \return					Nanoseconds since midnight.
	 */
	inline uint64_t				parseTimestamp48( const uint8_t * pBytes ) {
		return (static_cast<uint64_t>(pBytes[0]) << 40) |
			   (static_cast<uint64_t>(pBytes[1]) << 32) |
			   (static_cast<uint64_t>(pBytes[2]) << 24) |
			   (static_cast<uint64_t>(pBytes[3]) << 16) |
			   (static_cast<uint64_t>(pBytes[4]) << 8)  |
			   (static_cast<uint64_t>(pBytes[5]));
	}

} // namespace hlab
