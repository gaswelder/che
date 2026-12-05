#import crypt/pub/rsa
#import test

int main() {
	uint8_t modulus[256] = {};
	modulus[0] = 128;
	modulus[255] = 1;
	uint8_t exponent[] = { 1, 0, 0, 0, 3 };
	rsa.key_t *key = rsa.new_key(modulus, sizeof(modulus), exponent, sizeof(exponent));
	uint8_t signature[256] = {};
	signature[255] = 2;
	uint8_t output[512] = {};
	uint8_t expected[256] = {};
	// 2^2047 = -1 modulo (2^2047 + 1), and (2^32 + 3) % 4094 = 1027.
	expected[127] = 8;
	test.truth("recovery", rsa.recover(key, signature, sizeof(signature), output));
	test.truth("matches 2^1027", memcmp(output, expected, sizeof(expected)) == 0);
	rsa.free_key(key);
	return test.fails();
}
