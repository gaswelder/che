/*
 * The internal "machinery" processes a stream of 64-byte blocks.
 * The message itself is put in the base of that stream, followed by
 * a padding:
 *
 * | message | eof | zeros | length |
 *
 * Everything is measured in bits, but here we always deal with bytes.
 * 'message' is the actual data, its length is 'b' bits (b/8 bytes).
 * 'eof' byte is a bit '1' followed by seven zero bits.
 * 'zeros' is 'z' zero bytes.
 * 'length' is an 64-bit encoding of length of the message.
 * The number of zeros 'z' is such that end of stream happens to be at
 * a length mark that is a multiple of 512 bits (64 bytes).
 */
pub typedef {
	uint64_t length; // current message length in bits
	int zeros; // how many zeros left to put out

	uint8_t lenbuf[8]; // buffer with the message length representation
	size_t lenpos; // current position in lenbuf

	bool more;

	uint32_t digest[4];


	// Compose a word from bytes, least-significant byte first.
	uint32_t word;
	uint32_t mul;
	int wsize;

	// Compose 16-word blocks.
	uint32_t block[16];
	int bsize;
} src_t;

// Returns a new intance of the digest.
pub src_t *new() {
	src_t *sp = calloc!(1, sizeof(src_t));
	sp->more = true;
	sp->mul = 1;
	// Init from spec.
	sp->digest[0] = 0x67452301;
	sp->digest[1] = 0xEFCDAB89;
	sp->digest[2] = 0x98BADCFE;
	sp->digest[3] = 0x10325476;
	return sp;
}

// Adds byte b into the digest.
pub void pushb(src_t *s, uint8_t b) {
	s->length += 8;
	s->word += s->mul * b;
	s->mul *= 256;
	s->wsize++;
	if (s->wsize == 4) {
		s->block[s->bsize++] = s->word;
		if (s->bsize == 16) {
			md5_feed(s->digest, s->block);
			s->bsize = 0;
		}
		s->word = 0;
		s->mul = 1;
		s->wsize = 0;
	}
}

// Frees the instance and puts the result into digest.
pub void finish(src_t *sp, uint32_t digest[4]) {
	// Calculate padding now that we know the actual message length.
	init_padding(sp);
	pushb(sp, 128);

	while (sp->zeros > 0) {
		sp->zeros--;
		pushb(sp, 0);
	}
	while (sp->more) {
		if (sp->lenpos >= sizeof(sp->lenbuf)) {
			panic("!");
		}
		uint8_t b = sp->lenbuf[sp->lenpos++];

		// Put a flag after the stream is finished.
		if (sp->lenpos == sizeof(sp->lenbuf)) {
			sp->more = false;
		}
		pushb(sp, b);
	}

	for (int i = 0; i < 4; i++) {
		digest[i] = sp->digest[i];
	}
	free(sp);
}

void init_padding(src_t *s) {
	/*
	 * Now we know 'b' (data length in bits), so we can create the
	 * length mark and calculate how many zero bytes need to be added.
	 */
	/*
	 * The length mark is a sequence of two words, low word first.
	 */
	int i = 0;
	uint8_t b = 0;
	uint32_t w = 0;
	uint8_t *pos = (uint8_t *) &s->lenbuf;

	// low word
	w = s->length & 0xFFFFFFFF;
	for (i = 0; i < 4; i++) {
		b = (w >> (i * 8)) & 0xFF;
		*pos = b;
		pos++;
	}
	// high word
	w = (s->length >> 32) & 0xFFFFFFFF;
	for (int i = 0; i < 4; i++) {
		b = (w >> (i * 8)) & 0xFF;
		*pos = b;
		pos++;
	}

	s->lenpos = 0;

	/*
	 * To get the number of zero bytes we have to solve the following:
	 * (length + 1 + zeros + 8) % 64 == 0
	 * where '1' is for the 'eof' byte and '8' is for the length marker.
	 */
	int l = s->length / 8;
	int n = (9 + l) / 64;
	if ((9 + l) % 64 != 0) {
		n++;
	}
	s->zeros = 64 * n - 9 - l;
}

/*
 * Data type for the MD5 message digest.
 */
pub typedef uint32_t md5sum_t[4];
pub typedef char md5str_t[33];

pub void md5_sprint(uint32_t s[4], md5str_t buf) {
	char *p = buf;
	for (int i = 0; i < 4; i++) {
		uint32_t w = s[i];
		for (int j = 0; j < 4; j++) {
			uint8_t b = (w >> (j * 8)) & 0xFF;
			sprintf(p, "%02x", b);
			p += 2;
		}
	}
}

/*
 * The core routine of the MD5.
 * Defines two main operations: init and feed.
 */
/*
 * https://www.ietf.org/rfc/rfc1321.txt
 * http://stackoverflow.com/a/4124950
 * https://rosettacode.org/wiki/MD5/Implementation
 */
/*
 * 4294967296 * fabs(sin(i)) for i=1..64
 */
uint32_t T[64] = {
	0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf,
	0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af,
	0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e,
	0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
	0xd62f105d,  0x2441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6,
	0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8,
	0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122,
	0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
	0x289b7ec6, 0xeaa127fa, 0xd4ef3085,  0x4881d05, 0xd9d4d039,
	0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97,
	0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d,
	0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
	0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};



/*
 * Feeds next block into the digest
 */
void md5_feed(uint32_t buf[4], uint32_t block[16]) {
	// tmp = buf
	uint32_t tmp[4] = {};
	tmp[0] = buf[0];
	tmp[1] = buf[1];
	tmp[2] = buf[2];
	tmp[3] = buf[3];

	uint32_t *a = NULL;
	uint32_t *b = NULL;
	uint32_t *c = NULL;
	uint32_t *d = NULL;
	int i = 0;

	/*
	 * 4 vectors, one for each round
	 */
	int V[] = {
		// round 1
		7,
		12,
		17,
		22,
		// round 2 
		5,
		9,
		14,
		20,
		// round 3
		4,
		11,
		16,
		23,
		// round 4 
		6,
		10,
		15,
		21,
	};

	for (i = 0; i < 16; i++) {
		int p = 3 * i;
		a = &tmp[(p++) % 4];
		b = &tmp[(p++) % 4];
		c = &tmp[(p++) % 4];
		d = &tmp[(p++) % 4];
		int k = (0 + i) % 16;
		int *v = V;
		int s = v[i % 4];
		int g = i;
		*a = *b + rotate(F(*b, *c, *d) + *a + block[k] + T[g], s);
	}

	for (i = 0; i < 16; i++) {
		int p = 3 * i;
		a = &tmp[(p++) % 4];
		b = &tmp[(p++) % 4];
		c = &tmp[(p++) % 4];
		d = &tmp[(p++) % 4];

		int k = (1 + 5 * i) % 16;
		int *v = V + 4;
		int s = v[i % 4];
		int g = 16 + i;
		*a = *b + rotate(*a + G(*b, *c, *d) + block[k] + T[g], s);
	}

	for (i = 0; i < 16; i++) {
		int p = 3 * i;
		a = &tmp[(p++) % 4];
		b = &tmp[(p++) % 4];
		c = &tmp[(p++) % 4];
		d = &tmp[(p++) % 4];

		int k = (5 + 3 * i) % 16;
		int *v = V + 8;
		int s = v[i % 4];
		int g = 32 + i;
		*a = *b + rotate(*a + H(*b, *c, *d) + block[k] + T[g], s);
	}

	for (i = 0; i < 16; i++) {
		int p = 3 * i;
		a = &tmp[(p++) % 4];
		b = &tmp[(p++) % 4];
		c = &tmp[(p++) % 4];
		d = &tmp[(p++) % 4];

		int k = (7 * i) % 16;
		int *v = V + 12;
		int s = v[i % 4];
		int g = 48 + i;
		*a = *b + rotate(*a + I(*b, *c, *d) + block[k] + T[g], s);
	}

	// b "+=" tmp
	buf[0] += tmp[0];
	buf[1] += tmp[1];
	buf[2] += tmp[2];
	buf[3] += tmp[3];
}

uint32_t F(uint32_t x, uint32_t y, uint32_t z) {
	return (x & y) | (~x & z);
}
uint32_t G(uint32_t x, uint32_t y, uint32_t z) {
	return (x & z) | (y & ~z);
}
uint32_t H(uint32_t x, uint32_t y, uint32_t z) {
	return x ^ y ^ z;
}
uint32_t I(uint32_t x, uint32_t y, uint32_t z) {
	return y ^ (x | (~z));
}

uint32_t rotate(uint32_t value, int bits) {
	return (value << bits) | (value >> (32 - bits));
}
