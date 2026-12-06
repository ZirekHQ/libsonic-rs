#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sonic.h"

static int read_exact(void *dst, size_t n, FILE *f)
{
	return fread(dst, 1, n, f) == n;
}

static uint64_t fnv1a(const float *s, size_t n)
{
	uint64_t h = 0xcbf29ce484222325ULL;
	for (size_t i = 0; i < n; i++) {
		uint32_t bits;
		memcpy(&bits, &s[i], sizeof bits);
		for (int b = 0; b < 4; b++) {
			h ^= (bits >> (8 * b)) & 0xff;
			h *= 0x00000100000001b3ULL;
		}
	}
	return h;
}

static int run_record(FILE *in, FILE *out)
{
	uint32_t id_len;
	size_t header = fread(&id_len, 1, 4, in);
	if (header == 0 && !ferror(in))
		return 0;
	if (header != 4 || id_len > 4096)
		exit(1);
	char *id = calloc((size_t)id_len + 1, 1);
	uint32_t rate, channels, count;
	float params[3];
	if (!id || !read_exact(id, id_len, in) || !read_exact(&rate, 4, in) || !read_exact(&channels, 4, in) ||
	    !read_exact(params, sizeof params, in) || !read_exact(&count, 4, in) || channels == 0)
		exit(1);
	float *samples = malloc(((size_t)count + 1) * sizeof(float));
	if (!samples || !read_exact(samples, (size_t)count * sizeof(float), in))
		exit(1);

	sonicStream s = sonicCreateStream((int)rate, (int)channels);
	if (!s)
		exit(1);
	sonicSetSpeed(s, params[0]);
	sonicSetPitch(s, params[1]);
	sonicSetVolume(s, params[2]);
	if (!sonicWriteFloatToStream(s, samples, (int)(count / channels)))
		exit(1);
	if (!sonicFlushStream(s))
		exit(1);

	int avail = sonicSamplesAvailable(s);
	float *result = malloc((size_t)(avail + 1) * channels * sizeof(float));
	if (!result)
		exit(1);
	int got = sonicReadFloatFromStream(s, result, avail);
	size_t total = (size_t)got * channels;
	fprintf(out, "%s\t%zu\t%016llx\n", id, total, (unsigned long long)fnv1a(result, total));

	sonicDestroyStream(s);
	free(result);
	free(samples);
	free(id);
	return 1;
}

int main(int argc, char **argv)
{
	if (argc != 2) {
		fprintf(stderr, "usage: driver INPUTS.bin > outputs.tsv\n");
		return 2;
	}
	FILE *in = fopen(argv[1], "rb");
	if (!in)
		return 1;
	while (run_record(in, stdout))
		;
	fclose(in);
	return 0;
}
