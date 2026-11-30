// Fuzz bx number parsing and printing (src/dtoa.cpp, src/string.cpp): fromString for every
// numeric type, then toString round trips with varied buffer sizes, bases and separators.
#include <bx/string.h>
#include <stdint.h>
#include <string.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 2 || size > 4096)
	{
		return -1;
	}

	const uint8_t ctl  = data[0];
	const uint8_t sep  = data[1];
	const bx::StringView str( (const char*)data + 2, int32_t(size - 2) );

	char buf[128];
	const int32_t max = 1 + (ctl % sizeof(buf) );
	const uint32_t base = 2 + (ctl % 35);

	// fromString(bool*) reads _str[0] before checking the length (src/dtoa.cpp), so an empty
	// view is a known heap over-read that every 2-byte input would hit, stopping the fuzzer
	// before it reaches anything else. Only feed it non-empty input.
	if (!str.isEmpty() )
	{
		bool b; (void)bx::fromString(&b, str);
	}
	int8_t i8; (void)bx::fromString(&i8, str);
	uint8_t u8; (void)bx::fromString(&u8, str);
	int16_t i16; (void)bx::fromString(&i16, str);
	uint16_t u16; (void)bx::fromString(&u16, str);
	unsigned long ul; (void)bx::fromString(&ul, str);
	long l; (void)bx::fromString(&l, str);

	float f;
	if (bx::fromString(&f, str) )
	{
		(void)bx::toString(buf, max, double(f) );
	}

	double d;
	if (bx::fromString(&d, str) )
	{
		const int32_t len = bx::toString(buf, max, d);
		(void)len;
		const int32_t full = bx::toString(buf, sizeof(buf), d);
		if (full > 0 && full < int32_t(sizeof(buf) ) )
		{
			double d2;
			(void)bx::fromString(&d2, bx::StringView(buf, full) );
		}
	}

	int32_t i32;
	if (bx::fromString(&i32, str) )
	{
		(void)bx::toString(buf, max, i32, base, char(sep) );
	}

	uint32_t u32;
	if (bx::fromString(&u32, str) )
	{
		(void)bx::toString(buf, max, u32, base, char(sep) );
	}

	long long i64;
	if (bx::fromString(&i64, str) )
	{
		(void)bx::toString(buf, max, int64_t(i64), base, char(sep) );
	}

	unsigned long long u64;
	if (bx::fromString(&u64, str) )
	{
		(void)bx::toString(buf, max, uint64_t(u64), base, char(sep) );
	}

	(void)bx::toString(buf, max, (ctl & 1) != 0);

	return 0;
}
