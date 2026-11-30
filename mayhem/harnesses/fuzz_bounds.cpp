// Fuzz bx bounding-volume computation over an attacker-supplied vertex cloud (src/bounds.cpp):
// toAabb, calcObb, calcMaxBoundingSphere, calcMinBoundingSphere. NaN/inf/degenerate vertices are
// allowed on purpose (a hang there is a finding).
#include <bx/bounds.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if (size < 4 + 12 || size > 4 + 12 * 4096)
	{
		return -1;
	}

	float step;
	memcpy(&step, data, sizeof(step) );
	// calcMinBoundingSphere's _step is the lerp factor it refines the radius with; keep the step from
	// the input but inside the meaningful interpolation range (0, 1].
	if (!(step > 0.0f) || !(step <= 1.0f) )
	{
		step = 0.01f;
	}
	if (step < 1e-4f)
	{
		step = 1e-4f;
	}

	const uint32_t num = uint32_t( (size - 4) / 12);
	float* verts = (float*)malloc(num * 12);
	memcpy(verts, data + 4, num * 12);

	bx::Aabb aabb;
	bx::toAabb(aabb, verts, num, 12);

	bx::Obb obb;
	bx::calcObb(obb, verts, num, 12, 3);

	bx::Sphere sphere;
	bx::calcMaxBoundingSphere(sphere, verts, num, 12);
	bx::calcMinBoundingSphere(sphere, verts, num, 12, step);

	free(verts);
	return 0;
}
