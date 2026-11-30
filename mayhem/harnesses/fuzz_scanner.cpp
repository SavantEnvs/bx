// Fuzz bx::Scanner / bx::LineReader (src/scanner.cpp) and the string search/trim/EOL helpers in
// src/string.cpp. The first bytes are an op-code program, the rest is the text scanned.
#include <bx/scanner.h>
#include <bx/string.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 4 || size > 65536)
	{
		return -1;
	}

	const uint32_t numOps = data[0] % 32;
	const uint32_t needleLen = data[1] % 16;
	if (size < 2 + numOps + needleLen)
	{
		return -1;
	}

	const uint8_t* ops = data + 2;
	const bx::StringView needle( (const char*)ops + numOps, int32_t(needleLen) );
	const uint32_t off = 2 + numOps + needleLen;
	// bx's string scanners (strWord, strFindBlock, normalizeEolLf, ...) read the byte at the view's
	// end (src/string.cpp loops of the form `ch = *(++curr)`), so on a view that is not
	// NUL-terminated they over-read by one on almost every input. Feed a NUL-terminated copy, as most
	// callers have, so this target finds bugs beyond that one; the view length still excludes the NUL.
	const int32_t len = int32_t(size - off);
	char* copy = (char*)malloc(len + 1);
	memcpy(copy, data + off, len);
	copy[len] = '\0';
	const bx::StringView text(copy, len);

	bx::Scanner scanner(text);
	for (uint32_t ii = 0; ii < numOps && !scanner.isDone(); ++ii)
	{
		const uint8_t op = ops[ii];
		const bx::StringView before = scanner.getCursor();
		const bx::Scanner::Class cls = bx::Scanner::Class( (op >> 4) % 7);
		switch (op % 16)
		{
			case 0:  (void)scanner.accept(); break;
			case 1:  (void)scanner.accept(cls); break;
			case 2:  (void)scanner.acceptUntil(cls); break;
			case 3:  (void)scanner.acceptUntil(needle); break;
			case 4:  (void)scanner.acceptWhile(needle); break;
			case 5:  (void)scanner.accept(needle); break;
			case 6:  (void)scanner.acceptToken(needle); break;
			case 7:  (void)scanner.peek(cls); break;
			case 8:  (void)scanner.seek(needle); break;
			case 9:  (void)scanner.seek(int32_t(op >> 4) - 8); break;
			case 10: (void)scanner.getLine(); (void)scanner.getColumn(); break;
			case 11: (void)scanner.getCursor(bx::Scanner::Cursor( (op >> 4) % 3) ); break;
			case 12: (void)scanner.between(before); break;
			case 13: (void)scanner.peek(needle); (void)scanner.acceptWhile(needle); break;
			case 14: (void)scanner.acceptAll(); scanner.reset(); break;
			case 15: (void)scanner.accept(char(op >> 4 | 0x20) ); break;
		}
	}
	(void)scanner.getTail();

	bx::LineReader lr(text);
	while (!lr.isDone() )
	{
		(void)lr.next();
		(void)lr.getLine();
	}

	(void)bx::strFind(text, needle);
	(void)bx::strFindI(text, needle);
	if (needleLen > 0)
	{
		(void)bx::strFind(text, needle.getPtr()[0]);
		(void)bx::strTrim(text, needle);
		(void)bx::findIdentifierMatch(text, needle);
	}
	(void)bx::strWord(text);

	(void)bx::strFindBlock(text, '{', '}');
	char small[16];
	(void)bx::normalizeEolLf(small, sizeof(small), text);
	char* big = (char*)malloc(len + 1);
	(void)bx::normalizeEolLf(big, len + 1, text);
	free(big);

	free(copy);
	return 0;
}
