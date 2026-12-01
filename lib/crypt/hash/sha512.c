// SHA-512 (FIPS 180-4).

pub typedef {
	uint64_t h[8];
	uint8_t block[128];
	uint64_t bytes_low, bytes_high;
	size_t used;
} t;

const uint64_t K[80] = {
	0x428a2f98d728ae22, 0x7137449123ef65cd, 0xb5c0fbcfec4d3b2f, 0xe9b5dba58189dbbc,
	0x3956c25bf348b538, 0x59f111f1b605d019, 0x923f82a4af194f9b, 0xab1c5ed5da6d8118,
	0xd807aa98a3030242, 0x12835b0145706fbe, 0x243185be4ee4b28c, 0x550c7dc3d5ffb4e2,
	0x72be5d74f27b896f, 0x80deb1fe3b1696b1, 0x9bdc06a725c71235, 0xc19bf174cf692694,
	0xe49b69c19ef14ad2, 0xefbe4786384f25e3, 0x0fc19dc68b8cd5b5, 0x240ca1cc77ac9c65,
	0x2de92c6f592b0275, 0x4a7484aa6ea6e483, 0x5cb0a9dcbd41fbd4, 0x76f988da831153b5,
	0x983e5152ee66dfab, 0xa831c66d2db43210, 0xb00327c898fb213f, 0xbf597fc7beef0ee4,
	0xc6e00bf33da88fc2, 0xd5a79147930aa725, 0x06ca6351e003826f, 0x142929670a0e6e70,
	0x27b70a8546d22ffc, 0x2e1b21385c26c926, 0x4d2c6dfc5ac42aed, 0x53380d139d95b3df,
	0x650a73548baf63de, 0x766a0abb3c77b2a8, 0x81c2c92e47edaee6, 0x92722c851482353b,
	0xa2bfe8a14cf10364, 0xa81a664bbc423001, 0xc24b8b70d0f89791, 0xc76c51a30654be30,
	0xd192e819d6ef5218, 0xd69906245565a910, 0xf40e35855771202a, 0x106aa07032bbd1b8,
	0x19a4c116b8d2d0c8, 0x1e376c085141ab53, 0x2748774cdf8eeb99, 0x34b0bcb5e19b48a8,
	0x391c0cb3c5c95a63, 0x4ed8aa4ae3418acb, 0x5b9cca4f7763e373, 0x682e6ff3d6b2b8a3,
	0x748f82ee5defb2fc, 0x78a5636f43172f60, 0x84c87814a1f0ab72, 0x8cc702081a6439ec,
	0x90befffa23631e28, 0xa4506cebde82bde9, 0xbef9a3f7b2c67915, 0xc67178f2e372532b,
	0xca273eceea26619c, 0xd186b8c721c0c207, 0xeada7dd6cde0eb1e, 0xf57d4f7fee6ed178,
	0x06f067aa72176fba, 0x0a637dc5a2c898a6, 0x113f9804bef90dae, 0x1b710b35131c471b,
	0x28db77f523047d84, 0x32caab7b40c72493, 0x3c9ebe0a15c9bebc, 0x431d67c49c100d4c,
	0x4cc5d4becb3e42b6, 0x597f299cfc657e2a, 0x5fcb6fab3ad6faec, 0x6c44198c4a475817,
};

pub void init(t *s) {
	memset(s, 0, sizeof(t));
	uint64_t iv[] = { 0x6a09e667f3bcc908, 0xbb67ae8584caa73b,
		0x3c6ef372fe94f82b, 0xa54ff53a5f1d36f1, 0x510e527fade682d1,
		0x9b05688c2b3e6c1f, 0x1f83d9abfb41bd6b, 0x5be0cd19137e2179 };
	memcpy(s->h, iv, sizeof(iv));
}

// Adds bytes p into the digest.
pub void update(t *s, const uint8_t *p, size_t n) {
	uint64_t before = s->bytes_low;
	s->bytes_low += n;
	if (s->bytes_low < before) { s->bytes_high++; }
	while (n > 0) {
		size_t k = 128 - s->used;
		if (k > n) { k = n; }
		memcpy(s->block + s->used, p, k);
		s->used += k;
		p += k;
		n -= k;
		if (s->used == 128) {
			compress(s);
			s->used = 0;
		}
	}
}

// Finishes the digest and puts the result into out.
pub void digest(const t *state, uint8_t out[64]) {
	t s = *state;
	uint64_t low = s.bytes_low << 3;
	uint64_t high = (s.bytes_high << 3) | (s.bytes_low >> 61);
	uint8_t pad[256] = { 128 };
	size_t n = 240 - s.used;
	if (s.used < 112) { n = 112 - s.used; }
	for (size_t i = 0; i < 8; i++) {
		pad[n + i] = high >> (56 - i * 8);
		pad[n + 8 + i] = low >> (56 - i * 8);
	}
	update(&s, pad, n + 16);
	for (size_t i = 0; i < 64; i++) {
		out[i] = s.h[i / 8] >> (56 - (i % 8) * 8);
	}
}

pub void hash(const uint8_t *p, size_t n, uint8_t out[64]) {
	t s = {};
	init(&s);
	update(&s, p, n);
	digest(&s, out);
}

uint64_t rotr(uint64_t x, size_t n) {
	return (x >> n) | (x << (64 - n));
}

void compress(t *s) {
	uint64_t w[80] = {};
	for (size_t i = 0; i < 16; i++) {
		for (size_t j = 0; j < 8; j++) { w[i] = (w[i] << 8) | s->block[i * 8 + j]; }
	}
	for (size_t i = 16; i < 80; i++) {
		uint64_t a = w[i - 15];
		uint64_t b = w[i - 2];
		w[i] = w[i - 16] + (rotr(a, 1) ^ rotr(a, 8) ^ (a >> 7))
			+ w[i - 7] + (rotr(b, 19) ^ rotr(b, 61) ^ (b >> 6));
	}
	uint64_t a = s->h[0];
	uint64_t b = s->h[1];
	uint64_t c = s->h[2];
	uint64_t d = s->h[3];
	uint64_t e = s->h[4];
	uint64_t f = s->h[5];
	uint64_t g = s->h[6];
	uint64_t h = s->h[7];
	for (size_t i = 0; i < 80; i++) {
		uint64_t t1 = h + (rotr(e, 14) ^ rotr(e, 18) ^ rotr(e, 41))
			+ ((e & f) ^ (~e & g)) + K[i] + w[i];
		uint64_t t2 = (rotr(a, 28) ^ rotr(a, 34) ^ rotr(a, 39))
			+ ((a & b) ^ (a & c) ^ (b & c));
		h = g; g = f; f = e; e = d + t1;
		d = c; c = b; b = a; a = t1 + t2;
	}
	s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d;
	s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
