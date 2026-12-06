typedef {
	const char *code;
	const char *label;
} entry_t;

entry_t entries[] = {
	// 0 ITU-T
	{ "0.9.2342.19200300.100.1.25", "DC" },
	// 1  ISO
	{ "1.2.840.10045.2.1", "EC" },
	{ "1.2.840.10045.3.1.7", "P-256" },
	{ "1.2.840.10045.4.1", "ecdsaWithSHA1" },
	{ "1.2.840.10045.4.3.1", "ecdsaWithSHA224" },
	{ "1.2.840.10045.4.3.2", "ecdsaWithSHA256" },
	{ "1.2.840.10045.4.3.3", "ecdsaWithSHA384" },
	{ "1.2.840.10045.4.3.4", "ecdsaWithSHA512" },
	{ "1.2.840.113549.1.1.1", "RSA" },
	{ "1.2.840.113549.1.1.10", "RSA-PSS" },
	{ "1.2.840.113549.1.1.11", "sha256WithRSAEncryption" },
	{ "1.2.840.113549.1.1.12", "sha384WithRSAEncryption" },
	{ "1.2.840.113549.1.1.13", "sha512WithRSAEncryption" },
	{ "1.2.840.113549.1.1.14", "sha224WithRSAEncryption" },
	{ "1.2.840.113549.1.1.5", "sha1WithRSAEncryption" },
	{ "1.2.840.113549.1.1.8", "MGF1" },
	{ "1.2.840.113549.1.9.1", "emailAddress" },
	{ "1.3.101.112", "Ed25519" },
	{ "1.3.101.113", "Ed448" },
	{ "1.3.132.0.34", "P-384" },
	{ "1.3.132.0.35", "P-521" },
	{ "1.3.14.3.2.26", "SHA-1" },
	{ "1.3.6.1.5.5.7.3.1", "serverAuth" },
	// 2 joint-iso-itu-t
	{ "2.16.840.1.101.3.4.2.1", "SHA-256" },
	{ "2.16.840.1.101.3.4.2.2", "SHA-384" },
	{ "2.16.840.1.101.3.4.2.3", "SHA-512" },
	{ "2.5.29.14", "subjectKeyIdentifier" },
	{ "2.5.29.15", "keyUsage" },
	{ "2.5.29.17", "subjectAltName" },
	{ "2.5.29.19", "basicConstraints" },
	{ "2.5.29.30", "nameConstraints" },
	{ "2.5.29.33", "policyMappings" },
	{ "2.5.29.35", "authorityKeyIdentifier" },
	{ "2.5.29.36", "policyConstraints" },
	{ "2.5.29.37", "extendedKeyUsage" },
	{ "2.5.29.54", "inhibitAnyPolicy" },
	{ "2.5.4.10", "O" },
	{ "2.5.4.11", "OU" },
	{ "2.5.4.3", "CN" },
	{ "2.5.4.6", "C" },
	{ "2.5.4.7", "L" },
	{ "2.5.4.8", "ST" },
};

pub const char *label(const char *code) {
	for (size_t i = 0; i < nelem(entries); i++) {
		if (strcmp(entries[i].code, code) == 0) {
			return entries[i].label;
		}
	}
	return NULL;
}

pub const char *code(const char *label) {
	for (size_t i = 0; i < nelem(entries); i++) {
		if (strcmp(entries[i].label, label) == 0) {
			return entries[i].code;
		}
	}
	return NULL;
}
