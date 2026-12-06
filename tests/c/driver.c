#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sonic.h"

#define MAX_ID_LEN 4096

struct record {
	char *id;
	uint32_t rate, channels, count;
	float params[3];
	float *samples;
};

static int read_exact(void *dst, size_t n, FILE *f)
{
	return fread(dst, 1, n, f) == n;
}

static int read_u32(FILE *f, uint32_t *v)
{
	unsigned char b[4];
	if (!read_exact(b, sizeof b, f))
		return 0;
	*v = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
	return 1;
}

static int read_f32s(FILE *f, float *dst, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		uint32_t bits;
		if (!read_u32(f, &bits))
			return 0;
		memcpy(&dst[i], &bits, sizeof bits);
	}
	return 1;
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

static int read_header(FILE *in, uint32_t *id_len)
{
	int first = getc(in);
	if (first == EOF && !ferror(in))
		return 0;
	if (first == EOF || ungetc(first, in) == EOF || !read_u32(in, id_len) || *id_len > MAX_ID_LEN)
		exit(1);
	return 1;
}

static int read_record(FILE *in, struct record *r)
{
	uint32_t id_len;
	if (!read_header(in, &id_len))
		return 0;
	r->id = calloc((size_t)id_len + 1, 1);
	if (!r->id || !read_exact(r->id, id_len, in) || !read_u32(in, &r->rate) || !read_u32(in, &r->channels) ||
	    !read_f32s(in, r->params, 3) || !read_u32(in, &r->count) || r->channels == 0)
		exit(1);
	r->samples = malloc(((size_t)r->count + 1) * sizeof(float));
	if (!r->samples || !read_f32s(in, r->samples, r->count))
		exit(1);
	return 1;
}

static void clamp_samples(float *s, size_t n)
{
	for (size_t i = 0; i < n; i++)
		s[i] = s[i] > 1.0f ? 1.0f : (s[i] < -1.0f ? -1.0f : s[i]);
}

static void process_record(struct record *r, int clamp, FILE *out)
{
	if (clamp)
		clamp_samples(r->samples, r->count);
	sonicStream s = sonicCreateStream((int)r->rate, (int)r->channels);
	if (!s)
		exit(1);
	sonicSetSpeed(s, r->params[0]);
	sonicSetPitch(s, r->params[1]);
	sonicSetVolume(s, r->params[2]);
	if (!sonicWriteFloatToStream(s, r->samples, (int)(r->count / r->channels)) || !sonicFlushStream(s))
		exit(1);

	int avail = sonicSamplesAvailable(s);
	float *result = malloc((size_t)(avail + 1) * r->channels * sizeof(float));
	if (!result)
		exit(1);
	size_t total = (size_t)sonicReadFloatFromStream(s, result, avail) * r->channels;
	fprintf(out, "%s\t%zu\t%016llx\n", r->id, total, (unsigned long long)fnv1a(result, total));
	sonicDestroyStream(s);
	free(result);
}

int main(int argc, char **argv)
{
	int clamp = argc == 3 && strcmp(argv[2], "--clamp") == 0;
	if (argc != 2 && !clamp) {
		fprintf(stderr, "usage: driver INPUTS.bin [--clamp] > outputs.tsv\n");
		return 2;
	}
	FILE *in = fopen(argv[1], "rb");
	if (!in)
		return 1;
	struct record r;
	while (read_record(in, &r)) {
		process_record(&r, clamp, stdout);
		free(r.samples);
		free(r.id);
	}
	fclose(in);
	return 0;
}
