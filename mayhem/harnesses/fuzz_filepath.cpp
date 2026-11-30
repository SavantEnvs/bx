// Fuzz bx::FilePath (src/filepath.cpp) path normalisation, joining and the component getters.
// No filesystem access.
#include <bx/filepath.h>
#include <stdint.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 1 || size > 8192)
	{
		return -1;
	}

	const uint32_t split = data[0] % size;
	const bx::StringView a( (const char*)data + 1, int32_t(split > 0 ? split - 1 : 0) );
	const bx::StringView b( (const char*)data + 1 + a.getLength(), int32_t(size - 1 - a.getLength() ) );

	bx::FilePath fp(a);
	(void)fp.getPath(); (void)fp.getFileName(); (void)fp.getBaseName(); (void)fp.getExt();
	(void)fp.isAbsolute(); (void)fp.isEmpty();

	fp.join(b);
	(void)fp.getCPtr();
	(void)fp.getPath(); (void)fp.getFileName(); (void)fp.getBaseName(); (void)fp.getExt();
	(void)fp.isAbsolute(); (void)fp.isEmpty();

	bx::FilePath fp2;
	fp2.set(b);
	fp2 = bx::StringView(fp);
	(void)fp2.getExt();

	return 0;
}
