#import crypt/pub/ecdsa
#import crypt/hash/sha256
#import crypt/hash/sha384
#import test

int main() {
	uint8_t hash256[32] = {};
	sha256.hash((uint8_t *) "sample", 6, hash256);
	uint8_t hash384[48] = {};
	sha384.hash((uint8_t *) "sample", 6, hash384);
	// RFC 6979 A.2.5: P-256, SHA-256, message "sample".
	check(ecdsa.P256, 256, hash256, sizeof(hash256),
		"60FED4BA255A9D31C961EB74C6356D68C049B8923B61FA6CE669622E60F29FB6",
		"7903FE1008B8BC99A41AE9E95628BC64F2F1B20C2D7E9F5177A3C294D4462299",
		"EFD48B2AACB6A8FD1140DD9CD45E81D69D2C877B56AAF991C34D0EA84EAF3716",
		"F7CB1C942D657C41D436C7A1B6E29F65F3E900DBB9AFF4064DC4AB2F843ACDA8");
	// RFC 6979 A.2.6: P-384, SHA-384, message "sample".
	check(ecdsa.P384, 384, hash384, sizeof(hash384),
		"EC3A4E415B4E19A4568618029F427FA5DA9A8BC4AE92E02E06AAE5286B300C64DEF8F0EA9055866064A254515480BC13",
		"8015D9B72D7D57244EA8EF9AC0C621896708A59367F9DFB9F54CA84B3F1C9DB1288B231C3AE0D4FE7344FD2533264720",
		"94EDBB92A5ECB8AAD4736E56C691916B3F88140666CE9FA73D64C4EA95AD133C81A648152E44ACF96E36DD1E80FABE46",
		"99EF4AEB15F178CEA1FE40DB2603138F130E740A19624526203B6351D0A3A94FA329C145786E679E7B82C71A38628AC8");
	return test.fails();
}

void check(int curve, size_t bits, uint8_t *hash, size_t hash_size, const char *x, *y, *rhex, *shex) {
	uint8_t encoded[97] = { 4 };
	unhex(x, encoded + 1);
	unhex(y, encoded + 1 + bits / 8);
	ecdsa.key_t key = {};
	test.truth("valid public point", ecdsa.read_key(&key, curve, encoded, 1 + bits / 4));
	encoded[10] ^= 1; // The key owns its coordinate bytes.
	uint8_t *rbytes = calloc!(bits / 8, 1);
	uint8_t *sbytes = calloc!(bits / 8, 1);
	unhex(rhex, rbytes);
	unhex(shex, sbytes);
	ecdsa.sig_t signature = {
		.r = rbytes, .s = sbytes,
		.r_size = bits / 8, .s_size = bits / 8
	};
	test.truth("RFC 6979 signature", ecdsa.verify(&key, &signature, hash, hash_size));
	hash[0] ^= 1;
	test.truth("changed hash rejected", !ecdsa.verify(&key, &signature, hash, hash_size));
	hash[0] ^= 1;
	memset(rbytes, 0, signature.r_size);
	test.truth("zero scalar rejected", !ecdsa.verify(&key, &signature, hash, hash_size));
	test.truth("off-curve point rejected", !ecdsa.read_key(&key, curve, encoded, 1 + bits / 4));
	ecdsa.free_signature(&signature);
}

void unhex(const char *hex, uint8_t *out) {
	for (size_t i = 0; i < strlen(hex) / 2; i++) {
		uint32_t value = 0;
		sscanf(hex + i * 2, "%2x", &value);
		out[i] = value;
	}
}
