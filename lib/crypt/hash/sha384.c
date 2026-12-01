#import crypt/hash/sha512

// SHA-384 differs from SHA-512 in its initial state and output length.
pub typedef sha512.t t;

pub void init(t *s) {
	sha512.init(s);
	uint64_t iv[] = { 0xcbbb9d5dc1059ed8, 0x629a292a367cd507,
		0x9159015a3070dd17, 0x152fecd8f70e5939, 0x67332667ffc00b31,
		0x8eb44a8768581511, 0xdb0c2e0d64f98fa7, 0x47b5481dbefa4fa4 };
	memcpy(s->h, iv, sizeof(iv));
}

pub void update(t *s, const uint8_t *p, size_t n) {
	sha512.update(s, p, n);
}

pub void digest(const t *s, uint8_t out[48]) {
	uint8_t full[64] = {};
	sha512.digest(s, full);
	memcpy(out, full, 48);
}

pub void hash(const uint8_t *p, size_t n, uint8_t out[48]) {
	t s = {};
	init(&s);
	update(&s, p, n);
	digest(&s, out);
}
