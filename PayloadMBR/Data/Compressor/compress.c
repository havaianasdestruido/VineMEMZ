/* Compressor for MEMZ and VineMEMZ
 * The code has been optimized for the larger files of VineMEMZ */ 

#include <stdio.h>

#define BUFFER_SIZE 65536

#define LMIN 4
#define LMAX 32767

#define WINDOW 32768
#define HASH_BITS 15
#define HASH_SIZE (1 << HASH_BITS)

/* One chain per 4 byte prefix. Matches shorter than LMIN are never written to
 * the output, so positions with a different prefix can not influence it. */
static int head[HASH_SIZE];
static int prev[BUFFER_SIZE];

static int hash4(const unsigned char *p) {
	unsigned int v = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
	return (v * 2654435761u) >> (32 - HASH_BITS);
}

int main(int argc, char **argv) {
	if (argc != 3) {
		fprintf(stderr, "Usage: compress [input file] [output file]\n");
		return 1;
	}
	
	FILE *infile = fopen(argv[1], "rb");
	if (!infile) {
		fprintf(stderr, "Could not open input file for reading.\n");
		return 2;
	}
	
	unsigned char buf[BUFFER_SIZE] = { 0 };
	int fsize = fread(buf, 1, BUFFER_SIZE, infile);
	
	if (fsize >= BUFFER_SIZE) {
		fprintf(stderr, "The input file is too large for compressing!\n");
		return 3;
	} else if (fsize <= 0) {
		fprintf(stderr, "The input file is empty.\n");
		return 3;
	}
	
	fclose(infile);
	
	FILE *outfile = fopen(argv[2], "wb");
	if (!outfile) {
		fprintf(stderr, "Could not open output file for writing.\n");
		return 2;
	}
	
	unsigned char bytes[BUFFER_SIZE] = { 0 };
	int bi = 0;
	
	int pos = 0;
	int inserted = 0;
	int i;

	for (i = 0; i < HASH_SIZE; i++)
		head[i] = -1;

	while (pos < fsize) {
		int ml = 0, mp = 0;
		
		/* Index every position left of pos exactly once, so that the set of
		 * candidates is the same one the exhaustive scan used. */
		for (; inserted < pos; inserted++) {
			if (inserted + 3 < BUFFER_SIZE) {
				int h = hash4(buf + inserted);
				
				prev[inserted] = head[h];
				head[h] = inserted;
			}
		}
		
		/* Only positions sharing the first 4 bytes can hold a match of at least
		 * LMIN bytes. The chain runs from the newest position to the oldest one,
		 * and on equal lengths the newest start wins, just like the scan did. */
		if (pos + 3 < BUFFER_SIZE) {
			int p = head[hash4(buf + pos)];
			
			for (; p >= 0 && (pos - p) < WINDOW; p = prev[p]) {
				int l = 0;
				int cap = pos - p;
				
				if (cap > LMAX)
					cap = LMAX;
				
				/* Can not get longer than the best match found so far. */
				if (cap <= ml)
					continue;
				
				/* A mismatch right behind the best match rules this one out. */
				if (ml > 0 && buf[p + ml] != buf[pos + ml])
					continue;
				
				while (l < cap && buf[p + l] == buf[pos + l])
					l++;
				
				if (l > ml) {
					ml = l;
					mp = p;
					
					if (ml == LMAX)
						break;
				}
			}
		}

		if (ml >= LMIN) {
			int bs = 0;
			while (bi > 0) {
				int bx = bi;
				if (bx > 128) bx = 128;

				unsigned char b = (1 << 7) | (bx-1);

				fwrite(&b, 1, 1, outfile);
				fwrite(bytes + bs, 1, bx, outfile);

				bi -= bx;
				bs += bx;
			}
			
			/* mp is the start of the match, so the offset is pos - mp */
			unsigned short mp2 = (pos - mp);
			
			if (ml < 64) {
				char ml2 = ml;
				fwrite(&ml2, 1, 1, outfile);
			} else {
				unsigned short ml2 = 0x4000 | ml;
				ml2 = (ml2 >> 8) | (ml2 << 8);
				fwrite(&ml2, 2, 1, outfile);
			}
			
			fwrite(&mp2, 2, 1, outfile);
			
			pos += ml;
		} else {
			bytes[bi++] = buf[pos++];
		}
		
		printf("Position: %d/%d\n", pos, fsize);
	}

	int bs = 0;
	while (bi > 0) {
		int bx = bi;
		if (bx > 128) bx = 128;

		unsigned char b = (1 << 7) | (bx - 1);

		fwrite(&b, 1, 1, outfile);
		fwrite(bytes + bs, 1, bx, outfile);

		bi -= bx;
		bs += bx;
	}
	
	fclose(outfile);
	system("pause");
	
	return 0;
}