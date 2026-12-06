#import enc/hex
#import fmt
#import writer

pub enum {
	CLASS_UNIVERSAL = 0, // Standard ASN.1 types.
	CLASS_APPLICATION = 1, // Types defined by an application or protocol.
	CLASS_CONTEXT_SPECIFIC = 2, // Types meaning is defined by the parent type.
	CLASS_PRIVATE = 3, // Private types.
}

const char *classes[] = { "universal", "application", "context-specific", "private" };

// Universal ASN.1 type numbers.
pub enum {
	BOOLEAN = 1,
	INTEGER = 2,
	BIT_STRING = 3,
	OCTET_STRING = 4,
	NULL_VALUE = 5,
	OBJECT_IDENTIFIER = 6,
	UTF8_STRING = 12,
	SEQUENCE = 16,
	SET = 17,
	PRINTABLE_STRING = 19,
	TELETEX_STRING = 20,
	IA5_STRING = 22,
	UTC_TIME = 23,
	GENERALIZED_TIME = 24,
	UNIVERSAL_STRING = 28,
	BMP_STRING = 30,
}

pub typedef {
	int class; // One of the CLASS_ constants, affects the meaning.
	size_t typeid; // Type identifier within the class.
	bool primitive; // If false, the value is a composite.
	uint8_t *bytes; // Content, when val is primivite.
	size_t size; // Content size in bytes.
	value_t **children; // Nested values, when val is composite.
	size_t nchildren; // Number of children.
} value_t;

// Releases the value.
pub void free(value_t *v) {
	if (!v) { return; }
	OS.free(v->bytes);
	for (size_t i = 0; i < v->nchildren; i++) { free(v->children[i]); }
	OS.free(v->children);
	OS.free(v);
}

// Returns true is a and b are equal by value.
pub bool same(const value_t *a, *b) {
	if (a->class != b->class || a->typeid != b->typeid || a->primitive != b->primitive) { return false; }
	if (a->nchildren != b->nchildren || a->size != b->size) { return false; }
	if (a->size > 0 && memcmp(a->bytes, b->bytes, a->size) != 0) { return false; }
	for (size_t i = 0; i < a->nchildren; i++) {
		if (!same(a->children[i], b->children[i])) { return false; }
	}
	return true;
}

// Prints v into w.
pub void print(writer.t *w, const value_t *v) {
	if (v->class == CLASS_UNIVERSAL) {
		fmt.write(w, " [");
		const char *name = universal_type_name(v->typeid);
		if (!name) {
			name = "unknown universal type";
		}
		fmt.write(w, "%s", name);
	} else {
		fmt.write(w, " [%s %zu", classes[v->class], v->typeid);
	}
	fmt.write(w, "]");
	if (!v->primitive) {
		fmt.write(w, " {");
		for (size_t i = 0; i < v->nchildren; i++) { print(w, v->children[i]); }
		fmt.write(w, " }");
	} else {
		fmt.write(w, " (%zu bytes): ", v->size);
		hex.write(w, (char *) v->bytes, v->size);
	}
}

// Returns the name of a known universal type, or NULL.
const char *universal_type_name(size_t typeid) {
	switch (typeid) {
		case BOOLEAN: { return "BOOLEAN"; }
		case INTEGER: { return "INTEGER"; }
		case BIT_STRING: { return "BIT STRING"; }
		case OCTET_STRING: { return "OCTET STRING"; }
		case NULL_VALUE: { return "NULL"; }
		case OBJECT_IDENTIFIER: { return "OBJECT IDENTIFIER"; }
		case UTF8_STRING: { return "UTF8String"; }
		case SEQUENCE: { return "SEQUENCE"; }
		case SET: { return "SET"; }
		case PRINTABLE_STRING: { return "PrintableString"; }
		case TELETEX_STRING: { return "TeletexString"; }
		case IA5_STRING: { return "IA5String"; }
		case UTC_TIME: { return "UTCTime"; }
		case GENERALIZED_TIME: { return "GeneralizedTime"; }
		case UNIVERSAL_STRING: { return "UniversalString"; }
		case BMP_STRING: { return "BMPString"; }
	}
	return NULL;
}
