// Fuzz bx URL handling (src/url.cpp): UrlView::parse, urlEncode/urlDecode and the
// URL <-> file-path conversion (src/filepath.cpp normalisation).
#include <bx/url.h>
#include <bx/filepath.h>
#include <stdint.h>
#include <stdlib.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size > 65536)
	{
		return -1;
	}

	const bx::StringView str( (const char*)data, int32_t(size) );

	bx::UrlView url;
	if (url.parse(str) )
	{
		for (int32_t ii = 0; ii < bx::UrlView::Count; ++ii)
		{
			(void)url.get(bx::UrlView::Enum(ii) ).getLength();
		}
	}

	const int32_t bigMax = int32_t(size * 3 + 1);
	char* big = (char*)malloc(bigMax);
	char small[8];

	(void)bx::urlDecode(big, bigMax, str);
	(void)bx::urlDecode(small, sizeof(small), str);
	(void)bx::urlEncode(big, bigMax, str, bx::UrlEncoding::Component);
	(void)bx::urlEncode(small, sizeof(small), str, bx::UrlEncoding::Path);
	(void)bx::urlEncode(big, bigMax, str, bx::UrlEncoding::Path);

	bx::FilePath fp;
	if (bx::urlToFilePath(fp, str) )
	{
		(void)bx::urlFromFilePath(big, bigMax, fp);
		(void)bx::urlFromFilePath(small, sizeof(small), fp);
	}
	(void)bx::urlFromFilePath(big, bigMax, str);

	free(big);
	return 0;
}
