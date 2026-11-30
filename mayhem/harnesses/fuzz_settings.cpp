// Fuzz bx::Settings: the INI-style settings parser (src/settings.cpp) fed an attacker-controlled
// settings file, then queried, edited, serialized and re-parsed.
#include <bx/settings.h>
#include <bx/readerwriter.h>
#include <stdint.h>
#include <string.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size > (1u << 20) )
	{
		return -1;
	}

	bx::DefaultAllocator allocator;

	bx::Settings settings(&allocator, data, uint32_t(size) );

	static const char* kKeys[] = { "a", "a/b", "section/name", "meh/podmac", "test/foo/bar/abvgd", "/", "" };
	for (const char* key : kKeys)
	{
		bx::StringView v = settings.get(key);
		(void)v.getLength();
	}

	// Use part of the input as a key for get/set/remove.
	const uint32_t keyLen = size > 0 ? uint32_t(data[0] % 32) : 0;
	if (size > 1 + keyLen)
	{
		bx::StringView key( (const char*)data + 1, int32_t(keyLen) );
		(void)settings.get(key);
		settings.set(key, "value");
		(void)settings.get(key);
		settings.remove(key);
	}

	bx::MemoryBlock mb(&allocator);
	bx::MemoryWriter writer(&mb);
	bx::Error err;
	const int32_t total = bx::write(&writer, settings, &err);

	if (err.isOk() && total > 0)
	{
		bx::Settings reloaded(&allocator);
		bx::MemoryReader reader(mb.more(0), uint32_t(total) );
		bx::Error rerr;
		bx::read(&reader, reloaded, &rerr);
		for (const char* key : kKeys)
		{
			(void)reloaded.get(key);
		}
	}

	return 0;
}
