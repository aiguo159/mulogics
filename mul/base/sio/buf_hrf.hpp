/**
@file buf_hrf.hpp

@ingroup mulSio

Utilities to outputs a buffer in a human-readable format.

*/

#ifndef MUL_BUF_OUTPUT_HPP_
#define MUL_BUF_OUTPUT_HPP_

#include <functional>
#include <iostream>

#include "mul/base/printf_fn.h"
#include "mul/base/sio/hex.hpp"

namespace mul {
namespace sio {

/// Type of function to format-print an address & offset to an ostream.
typedef std::ostream& (FmtAddrOffsetFn_t)(
		std::ostream &os, const void *addr, unsigned int offset);

/// Type of function to format-print a buffer to an ostream.
typedef std::ostream &(PrintBufFn_t)(std::ostream &os,
		const void *pBuf, unsigned uLen);

inline std::ostream &out_null(std::ostream &os, const void *, unsigned int )
{
	return os;
}

inline std::ostream &addr_only(
		std::ostream &os, const void *addr, unsigned int offset)
{
	os << (const void*)((const char*)addr + offset) << ": ";
	return os;
}

inline std::ostream &offset_addr(
		std::ostream &os, const void *addr, unsigned int offset)
{
	os << mul::sio::Hex1{offset, 3} << " >"
			<< (const void*)((const char*)addr + offset) << ": ";
	return os;
}

inline std::ostream &offset_only(
		std::ostream &os, const void *, unsigned int offset)
{
	os << mul::sio::Hex1{offset, 3} << ": ";
	return os;
}


/*std::ostream &buf_hrf(std::ostream &os, const void *pBuf, unsigned uLen,
		outAddrOffsetFn_t *pfx_fn = addr_only);
*/
// # of bytes required to hold one-line of ASCII output excluding prefix,
// including up to 2-bytes of EOL ("\r\n") and terminating '\0'.
static constexpr unsigned int BUF2ASCII_LINE_SZ_REQ = 69;

static constexpr char STR_NIL[] = "(nil)";

/// Outputs ASCII values of a buffer byte by byte, along with hex values.
/// @tparam pfx_fn: function to print address & offset as prefix of each line.
template<FmtAddrOffsetFn_t pfx_fn = addr_only>
std::ostream &buf2ascii(std::ostream &os, const void *pBuf, unsigned uLen)
{
	if (pBuf) {
		char tmpBuf[BUF2ASCII_LINE_SZ_REQ];
		unsigned j = 0;
		unsigned char *px = (unsigned char*)pBuf;
		unsigned char c;

		while (j < uLen) {
			char *pTmp = tmpBuf;
			unsigned offset = j;
			unsigned k = 0;
			for (; k < 16 && j < uLen; ++k) {
				put_c_02x(pTmp, px[j++]);
				pTmp[2] = ' ';
				pTmp += 3;
			}
			unsigned m = k;
			for (; m < 16; ++m) {
				pTmp[0] = ' ';
				pTmp[1] = ' ';
				pTmp[2] = ' ';
				pTmp += 3;
			}
			unsigned ix = 0;
			pTmp[ix++] = '[';

			for (m = j-k; m < j; ++m) {
				c = px[m];
				if (c >= 32 && c < 127) {
					pTmp[ix++] = c;
				} else {
					pTmp[ix++] = '.';
				}
			}
			pTmp[ix++] = ']';
			if (j < uLen) {
				pTmp[ix++] = '\n';
			}
			pTmp[ix] = '\0';
			pfx_fn(os, pBuf, offset) << tmpBuf;
		}
	} else {
		os << STR_NIL;
	}

	return os;
}

// # of bytes required to hold one-line of hex bytes output excluding prefix,
// including up to 2-bytes of EOL ("\r\n") and terminating '\0'.
static constexpr unsigned int BUF2HEX_BYTES_LINE_SZ_REQ = 52;

/// Outputs the given number of bytes in hex byte by byte.
/// @tparam pfx_fn: function to print address & offset as prefix of each line.
template<FmtAddrOffsetFn_t pfx_fn = addr_only>
std::ostream &buf2hex_bytes(std::ostream &os, const void *pBuf, unsigned uLen)
{
	if (pBuf) {
		char tmpBuf[BUF2HEX_BYTES_LINE_SZ_REQ];
		unsigned j = 0;
		unsigned char *px = (unsigned char*)pBuf;

		while (j < uLen) {
			char *pTmp = tmpBuf;
			unsigned offset = j;
			unsigned k = 0;
			for (; k < 16 && j < uLen; ++k) {
				put_c_02x(pTmp, px[j++]);
				pTmp[2] = ' ';
				pTmp += 3;
			}
			unsigned m = k;
			for (; m < 16; ++m) {
				pTmp[0] = ' ';
				pTmp[1] = ' ';
				pTmp[2] = ' ';
				pTmp += 3;
			}
			*pTmp++ = '\n';
			*pTmp = '\0';
			pfx_fn(os, pBuf, offset) << tmpBuf;
		}
	} else {
		os << STR_NIL;
	}

	return os;
}

struct HexFmtOpts {

};

}  // namespace sio
}  // namespace mul

#endif  // MUL_BUF_OUTPUT_HPP_
