/**
 * Copyright L. Spiro 2026
 *
 * Written by: Shawn (L. Spiro) Wilcoxen
 *
 * Description: In-place, zero-allocation parser for NASDAQ ITCH 5.0 binary protocol streams.
 *	There's really nothing to this. Just taking some bytes, interpreting them as some type,
 *	and calling a handler for that type.
 */

#pragma once

#include "Common.h"
#include "ItchMessages.h"

namespace hlab {

	/**
	 * \class ItchParser
	 * \brief In-place, zero-allocation parser for NASDAQ ITCH 5.0 binary protocol streams.
	 */
	class ItchParser {
	public :
		/**
		 * \brief Parses a raw contiguous buffer containing framed ITCH 5.0 messages.
		 *
		 * Each message is framed as: [2-byte Length Big Endian] + [Payload].
		 *
		 * \tparam tListener		Callback listener implementing onMsg(...) handlers.
		 * \param pData				Pointer to the raw byte stream buffer.
		 * \param length			Total length of the buffer in bytes.
		 * \param theListener		Reference to the listener receiving parsed messages.
		 * \return					Returns the total number of bytes successfully consumed.
		 */
		template <typename tListener>
		static size_t				parseBuffer( const uint8_t * pData, size_t length, tListener &theListener ) {
			size_t offset = 0;

			while ( (offset + sizeof( uint16_t )) <= length ) {

				const uint16_t rawLength = (*reinterpret_cast<const uint16_t *>(&pData[offset]));
				const uint16_t msgLength = swap16( rawLength );

				if ( (offset + sizeof( uint16_t ) + msgLength) > length ) {
					// Incomplete packet in buffer.
					break;
				}

				const uint8_t *pMsgPayload = &pData[offset + sizeof( uint16_t )];
				const char msgType = static_cast<char>(pMsgPayload[0]);

				switch ( msgType ) {
					case 'A' : {
						if ( msgLength >= sizeof( MsgAddOrder ) ) {
							const MsgAddOrder *pMsg = reinterpret_cast<const MsgAddOrder *>(pMsgPayload);
							theListener.onAddOrder( (*pMsg) );
						}
						break;
					}

					case 'E' : {
						if ( msgLength >= sizeof( MsgOrderExecuted ) ) {
							const MsgOrderExecuted *pMsg = reinterpret_cast<const MsgOrderExecuted *>(pMsgPayload);
							theListener.onOrderExecuted( (*pMsg) );
						}
						break;
					}

					case 'X' : {
						if ( msgLength >= sizeof( MsgOrderCancel ) ) {
							const MsgOrderCancel *pMsg = reinterpret_cast<const MsgOrderCancel *>(pMsgPayload);
							theListener.onOrderCancel( (*pMsg) );
						}
						break;
					}

					case 'D' : {
						if ( msgLength >= sizeof( MsgOrderDelete ) ) {
							const MsgOrderDelete *pMsg = reinterpret_cast<const MsgOrderDelete *>(pMsgPayload);
							theListener.onOrderDelete( (*pMsg) );
						}
						break;
					}

					case 'U' : {
						if ( msgLength >= sizeof( MsgOrderReplace ) ) {
							const MsgOrderReplace *pMsg = reinterpret_cast<const MsgOrderReplace *>(pMsgPayload);
							theListener.onOrderReplace( (*pMsg) );
						}
						break;
					}

					case 'P' : {
						if ( msgLength >= sizeof( MsgTrade ) ) {
							const MsgTrade *pMsg = reinterpret_cast<const MsgTrade *>(pMsgPayload);
							theListener.onTrade( (*pMsg) );
						}
						break;
					}

					case 'S' : {
						if ( msgLength >= sizeof( MsgSystemEvent ) ) {
							const MsgSystemEvent *pMsg = reinterpret_cast<const MsgSystemEvent *>(pMsgPayload);
							theListener.onSystemEvent( (*pMsg) );
						}
						break;
					}

					default : {
						theListener.onUnknownMessage( msgType, pMsgPayload, msgLength );
						break;
					}
				}

				offset += sizeof( uint16_t ) + msgLength;
			}

			return offset;
		}
	};

}	// namespace hlab {
