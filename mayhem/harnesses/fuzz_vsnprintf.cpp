// Fuzz bx::snprintf / bx::vsnprintf (src/string.cpp format-specifier parser, integer and
// floating-point formatting in src/dtoa.cpp) with an attacker-controlled format string.
//
// The printf contract requires the variadic arguments to match the format. Since the format is
// arbitrary, every argument slot is filled with a value that is valid for EVERY conversion bx
// supports: 8 doubles (the x86-64 vector-register slots) followed by pointers to a zeroed buffer
// that is simultaneously a valid NUL-terminated string (%s), a valid bx::StringView (%S, pointing
// at an empty string), a writable int32 (%n), a pointer (%p) and an integer (%d/%x/%c/...).
// Each conversion and each '*' consumes at most one slot, so formats needing more slots than we
// pass are rejected (-1): that is the API's own precondition, not a crash filter.
#include <bx/string.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

namespace
{
	struct alignas(16) ArgBuf
	{
		bx::StringView sv;     // %S target
		char           pad[64];
	};
}

#define P0 &g_buf
#define P8 P0, P0, P0, P0, P0, P0, P0, P0
static ArgBuf g_buf;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 1 || size > 4096)
	{
		return -1;
	}

	// bx::snprintf takes a NUL-terminated format.
	char* fmt = (char*)malloc(size);
	memcpy(fmt, data + 1, size - 1);
	fmt[size - 1] = '\0';

	int32_t slots = 0;
	for (size_t ii = 0; ii < size - 1; ++ii)
	{
		if ('%' == fmt[ii] || '*' == fmt[ii])
		{
			++slots;
		}
	}

	// %n stores the count through the same pointer %S reads a StringView from, so a format using
	// both cannot be given matching arguments by one pointer; such formats are rejected.
	if (slots > 64
	|| (NULL != memchr(fmt, 'n', size) && NULL != memchr(fmt, 'S', size) ) )
	{
		free(fmt);
		return -1;
	}

	// Reset per input: %n writes into this buffer.
	memset(&g_buf, 0, sizeof(g_buf) );
	g_buf.sv = bx::StringView(g_buf.pad, 0);

	const int32_t max = int32_t(data[0]);
	char* out = (char*)malloc(max > 0 ? max : 1);

#define ARGS fmt, 3.14159265358979, -0.0, 1e300, -2.5e-310, 123456789.0, 0.5, -1.0, 42.0, \
		P8, P8, P8, P8, P8, P8, P8, P8, P8

	const int32_t len = bx::snprintf(NULL, 0, ARGS);
	memset(&g_buf, 0, sizeof(g_buf) );
	g_buf.sv = bx::StringView(g_buf.pad, 0);
	const int32_t len2 = bx::snprintf(out, max, ARGS);
	(void)len; (void)len2;

	free(out);
	free(fmt);
	return 0;
}
