#import math/bignum

pub enum { P256 = 256, P384 = 384 }

pub typedef {
	int curve; // Curve flavor, P256 or P384.
	uint8_t x[48], y[48]; // Unsigned big-endian coordinates, curve / 8 bytes each.
} key_t;

pub typedef {
	uint8_t *r, *s;
	size_t r_size, s_size;
} sig_t;

// Releases a signature's scalar buffers.
pub void free_signature(sig_t *signature) {
	free(signature->r);
	free(signature->s);
	memset(signature, 0, sizeof(sig_t));
}

typedef { bignum.t *x, *y; } affine_t;

typedef {
	bignum.t *value, *reciprocal;
	size_t bits;
} modulus_t;

typedef {
	modulus_t field, order;
	bignum.t *b, *gx, *gy;
} curve_t;

typedef { bignum.t *x, *y, *z; } point_t;

void init_affine(affine_t *point, const uint8_t *x, const uint8_t *y, size_t size) {
	point->x = from_bytes(x, size);
	point->y = from_bytes(y, size);
}

void free_affine(affine_t *point) {
	bignum.free(point->x);
	bignum.free(point->y);
}

void init_point(point_t *p) {
	p->x = bignum.from_int(0); p->y = bignum.from_int(0); p->z = bignum.from_int(0);
}

void free_point(point_t *p) {
	bignum.free(p->x); bignum.free(p->y); bignum.free(p->z);
}

void zero_point(point_t *p) {
	bignum.set_int(p->x, 0); bignum.set_int(p->y, 0); bignum.set_int(p->z, 0);
}

void copy_point(point_t *r, const point_t *p) {
	bignum.set(r->x, p->x); bignum.set(r->y, p->y); bignum.set(r->z, p->z);
}

void free_curve(curve_t *c) {
	bignum.free(c->field.value); bignum.free(c->field.reciprocal);
	bignum.free(c->order.value); bignum.free(c->order.reciprocal);
	bignum.free(c->b); bignum.free(c->gx); bignum.free(c->gy);
}

// Reads an uncompressed SEC 1 public point from bytes.
pub bool read_key(key_t *out, int curve, const uint8_t *bytes, size_t size) {
	if (!bytes) {
		panic("null buffer");
	}
	if (curve != P256 && curve != P384) {
		panic("unsupported curve");
	}
	// Bytes is 0x04 || X || Y
	size_t bits = curve;
	if (size != 1 + bits / 4 || bytes[0] != 4) {
		return false;
	}
	affine_t point = {};
	init_affine(&point, bytes + 1, bytes + 1 + bits / 8, bits / 8);
	curve_t parameters = {};
	init_curve(&parameters, curve);
	bool valid = valid_point(&point, &parameters);
	free_curve(&parameters);
	free_affine(&point);
	if (!valid) { return false; }
	key_t key = {};
	key.curve = curve;
	memcpy(key.x, bytes + 1, bits / 8);
	memcpy(key.y, bytes + 1 + bits / 8, bits / 8);
	*out = key;
	return true;
}

// Verifies a signature against a message hash using the signer's public key.
pub bool verify(const key_t *key, const sig_t *sig, const uint8_t *digest, size_t size) {
	if ((key->curve != P256 && key->curve != P384) || !digest || size == 0 || size > 64
		|| !sig->r || !sig->s || sig->r_size == 0 || sig->s_size == 0
		|| sig->r_size > (size_t) key->curve / 8 || sig->s_size > (size_t) key->curve / 8) { return false; }
	bignum.t *rn = from_bytes(sig->r, sig->r_size);
	bignum.t *sn = from_bytes(sig->s, sig->s_size);
	affine_t point = {};
	init_affine(&point, key->x, key->y, key->curve / 8);
	bool valid = verify_numbers(key->curve, &point, rn, sn, digest, size);
	free_affine(&point);
	bignum.free(sn);
	bignum.free(rn);
	return valid;
}

bool verify_numbers(int named_curve, const affine_t *key, const bignum.t *r, const bignum.t *s,
	const uint8_t *digest, size_t size) {
	size_t bits = named_curve;
	curve_t curve = {};
	init_curve(&curve, named_curve);
	if (!valid_point(key, &curve) || !valid_scalar(r, &curve.order) || !valid_scalar(s, &curve.order)) {
		free_curve(&curve);
		return false;
	}
	bignum.t *e = from_bytes(digest, size);
	if (size * 8 > bits) { bignum.shift_right(e, e, size * 8 - bits); }
	bignum.mod(e, e, curve.order.value);
	bignum.t *inverse = bignum.from_int(0);
	mod_inverse(inverse, s, &curve.order);
	bignum.t *u1 = bignum.from_int(0);
	bignum.t *u2 = bignum.from_int(0);
	mod_multiply(u1, e, inverse, &curve.order);
	mod_multiply(u2, r, inverse, &curve.order);
	point_t sum = {};
	init_point(&sum);
	for (size_t i = bits; i > 0; i--) {
		double_point(&sum, &sum, &curve.field);
		if (bignum.bit(u1, i - 1)) { add_affine(&sum, &sum, curve.gx, curve.gy, &curve.field); }
		if (bignum.bit(u2, i - 1)) { add_affine(&sum, &sum, key->x, key->y, &curve.field); }
	}
	if (bignum.bit_length(sum.z) == 0) {
		free_point(&sum);
		free_curve(&curve);
		bignum.free(e);
		bignum.free(inverse);
		bignum.free(u1);
		bignum.free(u2);
		return false;
	}
	mod_inverse(inverse, sum.z, &curve.field);
	mod_multiply(inverse, inverse, inverse, &curve.field);
	mod_multiply(sum.x, sum.x, inverse, &curve.field);
	bignum.mod(sum.x, sum.x, curve.order.value);
	bool valid = bignum.cmp(sum.x, r) == 0;
	free_point(&sum);
	free_curve(&curve);
	bignum.free(u2);
	bignum.free(u1);
	bignum.free(inverse);
	bignum.free(e);
	return valid;
}

bool valid_scalar(const bignum.t *a, const modulus_t *m) {
	return !bignum.is_negative(a) && bignum.bit_length(a) != 0 && bignum.cmp(a, m->value) < 0;
}

bool valid_point(const affine_t *key, const curve_t *c) {
	if (bignum.is_negative(key->x) || bignum.is_negative(key->y)
		|| bignum.cmp(key->x, c->field.value) >= 0 || bignum.cmp(key->y, c->field.value) >= 0) {
		return false;
	}
	bignum.t *lhs = bignum.from_int(0);
	bignum.t *rhs = bignum.from_int(0);
	bignum.t *three_x = bignum.from_int(0);
	mod_multiply(lhs, key->y, key->y, &c->field);
	mod_multiply(rhs, key->x, key->x, &c->field);
	mod_multiply(rhs, rhs, key->x, &c->field);
	mod_scale(three_x, key->x, 3, &c->field);
	mod_subtract(rhs, rhs, three_x, &c->field);
	mod_add(rhs, rhs, c->b, &c->field);
	// Both supported curves have prime order and cofactor one.
	bool valid = bignum.cmp(lhs, rhs) == 0;
	bignum.free(three_x);
	bignum.free(rhs);
	bignum.free(lhs);
	return valid;
}

void mod_add(bignum.t *r, const bignum.t *a, const bignum.t *b, const modulus_t *m) {
	bignum.add(r, a, b);
	if (bignum.cmp(r, m->value) >= 0) { bignum.sub(r, r, m->value); }
}

void mod_subtract(bignum.t *r, const bignum.t *a, const bignum.t *b, const modulus_t *m) {
	bignum.sub(r, a, b);
	if (bignum.is_negative(r)) { bignum.add(r, r, m->value); }
}

void mod_scale(bignum.t *r, const bignum.t *a, int factor, const modulus_t *m) {
	bignum.t *scale = bignum.from_int(factor);
	bignum.mul(r, a, scale);
	while (bignum.cmp(r, m->value) >= 0) { bignum.sub(r, r, m->value); }
	bignum.free(scale);
}

void mod_multiply(bignum.t *r, const bignum.t *a, const bignum.t *b, const modulus_t *m) {
	bignum.t *product = bignum.from_int(0);
	bignum.t *q = bignum.from_int(0);
	bignum.mul(product, a, b);
	bignum.mul(q, product, m->reciprocal);
	bignum.shift_right(q, q, m->bits * 2);
	bignum.mul(q, q, m->value);
	bignum.sub(r, product, q);
	if (bignum.cmp(r, m->value) >= 0) { bignum.sub(r, r, m->value); }
	bignum.free(q);
	bignum.free(product);
}

void mod_inverse(bignum.t *r, const bignum.t *a, const modulus_t *m) {
	bignum.t *exponent = bignum.from_int(0);
	bignum.t *two = bignum.from_int(2);
	bignum.sub(exponent, m->value, two);
	bignum.t *value = bignum.from_int(1);
	for (size_t i = m->bits; i > 0; i--) {
		mod_multiply(value, value, value, m);
		if (bignum.bit(exponent, i - 1)) { mod_multiply(value, value, a, m); }
	}
	bignum.set(r, value);
	bignum.free(value);
	bignum.free(two);
	bignum.free(exponent);
}

void double_point(point_t *r, const point_t *p, const modulus_t *m) {
	if (bignum.bit_length(p->z) == 0 || bignum.bit_length(p->y) == 0) {
		zero_point(r);
		return;
	}
	bignum.t *delta = bignum.from_int(0);
	bignum.t *gamma = bignum.from_int(0);
	bignum.t *beta = bignum.from_int(0);
	bignum.t *alpha = bignum.from_int(0);
	bignum.t *t1 = bignum.from_int(0);
	bignum.t *t2 = bignum.from_int(0);
	point_t out = {};
	init_point(&out);
	mod_multiply(delta, p->z, p->z, m);
	mod_multiply(gamma, p->y, p->y, m);
	mod_multiply(beta, p->x, gamma, m);
	mod_subtract(t1, p->x, delta, m);
	mod_add(t2, p->x, delta, m);
	mod_multiply(alpha, t1, t2, m);
	mod_scale(alpha, alpha, 3, m);
	mod_multiply(out.x, alpha, alpha, m);
	mod_scale(t1, beta, 8, m);
	mod_subtract(out.x, out.x, t1, m);
	mod_add(t1, p->y, p->z, m);
	mod_multiply(out.z, t1, t1, m);
	mod_subtract(out.z, out.z, gamma, m);
	mod_subtract(out.z, out.z, delta, m);
	mod_scale(t1, beta, 4, m);
	mod_subtract(t1, t1, out.x, m);
	mod_multiply(out.y, alpha, t1, m);
	mod_multiply(t2, gamma, gamma, m);
	mod_scale(t2, t2, 8, m);
	mod_subtract(out.y, out.y, t2, m);
	copy_point(r, &out);
	free_point(&out);
	bignum.free(t2);
	bignum.free(t1);
	bignum.free(alpha);
	bignum.free(beta);
	bignum.free(gamma);
	bignum.free(delta);
}

void add_affine(point_t *r, const point_t *p, const bignum.t *x, const bignum.t *y, const modulus_t *m) {
	if (bignum.bit_length(p->z) == 0) {
		bignum.set(r->x, x); bignum.set(r->y, y);
		bignum.set_int(r->z, 1);
		return;
	}
	bignum.t *z2 = bignum.from_int(0);
	bignum.t *h = bignum.from_int(0);
	bignum.t *d = bignum.from_int(0);
	bignum.t *hh = bignum.from_int(0);
	bignum.t *hhh = bignum.from_int(0);
	bignum.t *v = bignum.from_int(0);
	bignum.t *t = bignum.from_int(0);
	point_t out = {};
	init_point(&out);
	mod_multiply(z2, p->z, p->z, m);
	mod_multiply(h, x, z2, m);
	mod_subtract(h, h, p->x, m);
	mod_multiply(d, y, z2, m);
	mod_multiply(d, d, p->z, m);
	mod_subtract(d, d, p->y, m);
	if (bignum.bit_length(h) == 0) {
		if (bignum.bit_length(d) == 0) { double_point(r, p, m); }
		else { zero_point(r); }
		free_point(&out);
		bignum.free(t);
		bignum.free(v);
		bignum.free(hhh);
		bignum.free(hh);
		bignum.free(d);
		bignum.free(h);
		bignum.free(z2);
		return;
	}
	mod_multiply(hh, h, h, m);
	mod_multiply(hhh, hh, h, m);
	mod_multiply(v, p->x, hh, m);
	mod_multiply(out.x, d, d, m);
	mod_subtract(out.x, out.x, hhh, m);
	mod_scale(t, v, 2, m);
	mod_subtract(out.x, out.x, t, m);
	mod_subtract(t, v, out.x, m);
	mod_multiply(out.y, d, t, m);
	mod_multiply(t, p->y, hhh, m);
	mod_subtract(out.y, out.y, t, m);
	mod_multiply(out.z, p->z, h, m);
	copy_point(r, &out);
	free_point(&out);
	bignum.free(t);
	bignum.free(v);
	bignum.free(hhh);
	bignum.free(hh);
	bignum.free(d);
	bignum.free(h);
	bignum.free(z2);
}

void init_modulus(modulus_t *m, const char *hex) {
	m->value = bignum.from_int(0);
	m->reciprocal = bignum.from_int(0);
	from_hex(m->value, hex);
	m->bits = bignum.bit_length(m->value);
	bignum.t *power = bignum.from_int(1);
	bignum.shift_left(power, power, m->bits * 2);
	bignum.div(m->reciprocal, power, m->value);
	bignum.free(power);
}

void init_curve(curve_t *c, int curve) {
	c->b = bignum.from_int(0);
	c->gx = bignum.from_int(0);
	c->gy = bignum.from_int(0);
	if (curve == P256) {
		init_modulus(&c->field, "FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF");
		init_modulus(&c->order, "FFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551");
		from_hex(c->b, "5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B");
		from_hex(c->gx, "6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296");
		from_hex(c->gy, "4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5");
	} else {
		init_modulus(&c->field, "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFFFF0000000000000000FFFFFFFF");
		init_modulus(&c->order, "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFC7634D81F4372DDF581A0DB248B0A77AECEC196ACCC52973");
		from_hex(c->b, "B3312FA7E23EE7E4988E056BE3F82D19181D9C6EFE8141120314088F5013875AC656398D8A2ED19D2A85C8EDD3EC2AEF");
		from_hex(c->gx, "AA87CA22BE8B05378EB1C71EF320AD746E1D3B628BA79B9859F741E082542A385502F25DBF55296C3A545E3872760AB7");
		from_hex(c->gy, "3617DE4A96262C6F5D9E98BF9292DC29F8F41DBD289A147CE9DA3113B5F0B8C00A60B1CE1D7E819D7A431D7C90EA0E5F");
	}
}

bignum.t *from_bytes(const uint8_t *bytes, size_t n) {
	bignum.t *out = bignum.from_int(0);
	bignum.t *byte = bignum.from_int(0);
	for (size_t i = 0; i < n; i++) {
		bignum.shift_left(out, out, 8);
		bignum.set_int(byte, bytes[i]);
		bignum.add(out, out, byte);
	}
	bignum.free(byte);
	return out;
}

void from_hex(bignum.t *out, const char *hex) {
	bignum.set_int(out, 0);
	bignum.t *digit = bignum.from_int(0);
	while (*hex != 0) {
		int value = (int) *hex - 48;
		if (*hex >= 'A') { value = (int) *hex - 65 + 10; }
		bignum.shift_left(out, out, 4);
		bignum.set_int(digit, value);
		bignum.add(out, out, digit);
		hex++;
	}
	bignum.free(digit);
}
