// Fuzz bx::tokenizeCommandLine and bx::CommandLine option lookup (src/commandline.cpp).
#include <bx/commandline.h>
#include <stdint.h>
#include <stdlib.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size > 65536)
	{
		return -1;
	}

	bx::StringView cmdLine( (const char*)data, int32_t(size) );

	// tokenizeCommandLine does not bound its writes by _bufferSize; the caller must provide room for
	// every input byte plus a terminator per argument and a final one: 2*len + 2 always suffices.
	const uint32_t bufCap = 2 * uint32_t(size) + 2;
	char* buffer = (char*)malloc(bufCap);

	for (int32_t iter = 0; iter < 64 && !cmdLine.isEmpty(); ++iter)
	{
		char* argv[64];
		int32_t argc = 0;
		uint32_t bufSize = bufCap;
		const bx::StringView next = bx::tokenizeCommandLine(cmdLine, buffer, bufSize, argc, argv, 64, '\n');

		if (argc > 0)
		{
			bx::CommandLine cl(argc, argv);
			const char* str = NULL;
			int32_t i32 = 0; uint32_t u32 = 0; float f = 0.0f; double d = 0.0; bool b = false;
			(void)cl.hasArg('i', "int");
			(void)cl.hasArg(i32, 'i', "int");
			(void)cl.hasArg(u32, 'u', "uint");
			(void)cl.hasArg(f, 'f', "float");
			(void)cl.hasArg(d, 'd', "double");
			(void)cl.hasArg(b, 'b', "bool");
			(void)cl.hasArg(str, 's', "string");
			(void)cl.hasArg("help");
			(void)cl.findOption('o', "output", 2);
			(void)cl.findOption("long", "default");
			(void)cl.findOption(1, 'x', "xx", 1);
			for (int32_t ii = 0, num = cl.getNumPositional(); ii < num; ++ii)
			{
				(void)cl.getPositional(ii);
			}
			for (int32_t ii = 0, num = cl.getNum(); ii < num; ++ii)
			{
				(void)cl.get(ii);
			}
			(void)cl.findUnknownOption();
		}

		if (next.getPtr() == cmdLine.getPtr() && next.getLength() == cmdLine.getLength() )
		{
			break;
		}
		cmdLine = next;
	}

	free(buffer);
	return 0;
}
