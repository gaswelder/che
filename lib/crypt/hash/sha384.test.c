#import crypt/hash/sha384
#import test

int main() {
	uint8_t out[48] = {};
	sha384.hash((uint8_t *) "", 0, out);
	check(out, "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da274edebfe76f65fbd51ad2f14898b95b");
	sha384.hash((uint8_t *) "abc", 3, out);
	check(out, "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7");
	uint8_t data[256];
	for (size_t i = 0; i < sizeof(data); i++) { data[i] = i; }
	check123(data, 111, "f5f9fe110d809d34029de262a01b208356caec6e054c7f926b2591f6c9780579d4b59f5578c6f531a84f158a33660cef");
	check123(data, 112, "33ba080ec0ccb378e4e95fed3b26c23aa1a280476e007519ee47f60cd9c5c8a65d627259a9aa2fd33ca06d3c14ee5548");
	check123(data, 127, "d5fcfe2fcf6b3ef375ede37c8123d9b78065fecc1d55197e2f7721e6e9a93d0ba4d7fd15f9b96dea2744df24141ba2ef");
	check123(data, 128, "ca2385773319124534111a36d0581fc3f00815e907034b90cff9c3a861e126a741d5dfcff65a417b6d7296863ac0ec17");
	check123(data, 129, "ef49ae5b9ad51433d00323528d81ea8d2e4d2b507dbd9f1cb84f952b66249a788b1c89fcdb77a0db9f1feb901d47fc73");
	check123(data, 255, "98d7ac796c4cfb5d98a1c323656a4be8afaaad168e5ee72b6b7a3fa3260461a043e27243120d41584b58f1ae4463121a");
	check123(data, 256, "ffdaebff65ed05cf400f0221c4ccfb4b2104fb6a51f87e40be6c4309386bfdec2892e9179b34632331a59592737db5c5");
	sha384.t state = {};
	sha384.init(&state);
	for (size_t i = 0; i < sizeof(data); i++) { sha384.update(&state, data + i, 1); }
	sha384.digest(&state, out);
	check(out, "ffdaebff65ed05cf400f0221c4ccfb4b2104fb6a51f87e40be6c4309386bfdec2892e9179b34632331a59592737db5c5");
	sha384.digest(&state, out); // Digest leaves the streaming state unchanged.
	check(out, "ffdaebff65ed05cf400f0221c4ccfb4b2104fb6a51f87e40be6c4309386bfdec2892e9179b34632331a59592737db5c5");
	return test.fails();
}

void check123(uint8_t *data, size_t len, const char *expected) {
	uint8_t out[48] = {};
	sha384.hash(data, len, out);
	check(out, expected);
}

void check(const uint8_t *got, const char *hex) {
	uint8_t expected[48] = {};
	for (size_t i = 0; i < sizeof(expected); i++) {
		uint32_t value = 0;
		sscanf(hex + i * 2, "%2x", &value);
		expected[i] = value;
	}
	test.truth("SHA-384 vector", memcmp(got, expected, sizeof(expected)) == 0);
}
