#import math/bignum

pub typedef {
	uint8_t *modulus;
	size_t modulus_len;
	uint8_t *exponent;
	size_t exponent_len;
} key_t;

// Allocates a key for the given mod and exp.
// mod and exp are copied.
pub key_t *new_key(const uint8_t *modulus, size_t modulus_len,
	const uint8_t *exponent, size_t exponent_len) {
	if (modulus == NULL) { panic("null modulus"); }
	if (exponent == NULL) { panic("null exponent"); }
	if (modulus_len < 256 || modulus_len > 512 || (modulus_len % 2 != 0)) {
		panic("unsupported modulus length: %zu", modulus_len);
	}
	if (exponent_len == 0) { panic("empty exponent"); }
	if ((modulus[0] & 128) == 0) { panic("expected most significant bit set on modulus"); }
	if ((modulus[modulus_len - 1] & 1) == 0) { panic("expected even modulus"); }
	if ((exponent[exponent_len - 1] & 1) == 0) { panic("expected even exponent"); }
	
	if (!valid_exponent(exponent, exponent_len)) { panic("RSA exponent must be at least three"); }
	key_t *key = calloc!(1, sizeof(key_t));
	key->modulus = calloc!(modulus_len, 1);
	key->modulus_len = modulus_len;
	key->exponent = calloc!(exponent_len, 1);
	key->exponent_len = exponent_len;
	memcpy(key->modulus, modulus, modulus_len);
	memcpy(key->exponent, exponent, exponent_len);
	return key;
}

// Releases a constructed key and its owned material; accepts NULL.
pub void free_key(key_t *key) {
	if (!key) { return; }
	free(key->modulus);
	free(key->exponent);
	free(key);
}

// Recovers the modulus-sized encoded message (computes signature^e mod n).
pub bool recover(const key_t *key, const uint8_t *signature, size_t n, uint8_t out[512]) {
	if (!key || n != key->modulus_len || n < 256 || n > 512 || n % 2 != 0
		|| !valid_exponent(key->exponent, key->exponent_len)
		|| !key->modulus || (key->modulus[0] & 128) == 0
		|| (key->modulus[n - 1] & 1) == 0) {
		return false;
	}
	bignum.t *modulus = bignum.from_int(0);
	from_be_bytes(modulus, key->modulus, n);
	bignum.t *s = bignum.from_int(0);
	bignum.t *a = bignum.from_int(1);
	from_be_bytes(s, signature, n);
	if (bignum.cmp(s, modulus) >= 0) {
		bignum.free(modulus);
		bignum.free(a);
		bignum.free(s);
		return false;
	}
	for (size_t i = 0; i < key->exponent_len; i++) {
		for (int bit = 7; bit >= 0; bit--) {
			modmul(a, a, a, modulus);
			if ((key->exponent[i] & (1 << bit)) != 0) {
				modmul(a, a, s, modulus);
			}
		}
	}
	to_be_bytes(a, out, n);
	bignum.free(modulus);
	bignum.free(a);
	bignum.free(s);
	return true;
}

// Computes (a + b) modulo modulus.
// Inputs must be nonnegative and below modulus.
void modadd(bignum.t *r, const bignum.t *a, *b, *modulus) {
	check_modular(r, a, b, modulus);
	bignum.add(r, a, b);
	if (bignum.cmp(r, modulus) >= 0) {
		bignum.sub(r, r, modulus);
	}
}

// Computes (a * b) modulo modulus.
// Inputs must be nonnegative and below modulus.
void modmul(bignum.t *r, const bignum.t *a, *b, *modulus) {
	check_modular(r, a, b, modulus);
	bignum.t *acc = bignum.from_int(0);
	for (size_t i = bignum.bit_length(b); i > 0; i--) {
		modadd(acc, acc, acc, modulus);
		if (bignum.bit(b, i - 1)) {
			modadd(acc, acc, a, modulus);
		}
	}
	bignum.set(r, acc);
	bignum.free(acc);
}

void check_modular(const bignum.t *r, *a, *b, *modulus) {
	if (r == modulus) { panic("modular arithmetic result must not alias modulus"); }
	if (bignum.is_negative(a) || bignum.is_negative(b)
		|| bignum.is_negative(modulus) || bignum.bit_length(modulus) == 0) {
		panic("modular arithmetic requires nonnegative inputs and a positive modulus");
	}
}

// Checks that the public exponent is odd and at least three.
bool valid_exponent(const uint8_t *exponent, size_t len) {
	if (!exponent || len == 0 || (exponent[len - 1] & 1) == 0) { return false; }
	size_t first = 0;
	while (first < len - 1 && exponent[first] == 0) { first++; }
	return len - first > 1 || exponent[first] >= 3;
}

// Converts an unsigned big-endian magnitude to a big integer.
void from_be_bytes(bignum.t *out, const uint8_t *data, size_t size) {
	bignum.set_int(out, 0);
	bignum.t *byte = bignum.from_int(0);
	for (size_t i = 0; i < size; i++) {
		bignum.shift_left(out, out, 8);
		bignum.set_int(byte, data[i]);
		bignum.add(out, out, byte);
	}
	bignum.free(byte);
}

void to_be_bytes(const bignum.t *a, uint8_t *out, size_t size) {
	for (size_t i = 0; i < size; i++) {
		uint8_t byte = 0;
		for (size_t j = 0; j < 8; j++) {
			if (bignum.bit(a, i * 8 + j)) {
				byte |= (uint8_t) 1 << j;
			}
		}
		out[size - 1 - i] = byte;
	}
}
