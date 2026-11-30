// Fuzz bx::LiteralParser (src/literal-parser.cpp), the numeric literal lexer used for shader
// languages, with every built-in profile.
#include <bx/literal-parser.h>
#include <stdint.h>
#include <stdlib.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 1 || size > 4096)
	{
		return -1;
	}

	const bx::StringView str( (const char*)data + 1, int32_t(size - 1) );

	bx::LiteralParser::Profile profile = bx::LiteralParser::defaults();
	switch (data[0] % 7)
	{
		default:
		case 0: profile = bx::LiteralParser::defaults(); break;
		case 1: profile = bx::LiteralParser::wgsl();     break;
		case 2: profile = bx::LiteralParser::glsl();     break;
		case 3: profile = bx::LiteralParser::hlsl();     break;
		case 4: profile = bx::LiteralParser::c();        break;
		case 5: profile = bx::LiteralParser::cpp();      break;
		case 6: profile = bx::LiteralParser::msl();      break;
	}

	bx::LiteralParser parser(str, profile);
	if (parser.isOk() )
	{
		const bx::StringView& lit = parser.getLiteral();
		(void)parser.getType();
		// The literal is a view of the input.
		if (lit.getLength() > 0
		&& (lit.getPtr() < str.getPtr() || lit.getTerm() > str.getTerm() ) )
		{
			abort();
		}
	}

	return 0;
}
