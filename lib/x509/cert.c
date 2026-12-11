#import formats/asn1
#import enc/hex
#import fmt
#import writer
#import lists/oid
#import time
#import os/net

// RSA-PSS parameters.
pub typedef {
	char hash_oid[256]; // Message digest algorithm.
	char mgf_oid[256]; // Mask generation algorithm.
	char mgf_hash_oid[256]; // Mask generation digest algorithm.
	size_t salt_length; // Salt length in bytes.
	size_t trailer_field; // Trailer field identifier.
} pss_parameters_t;

pub typedef {
	char oid[256]; // Algorithm identifier.
	pss_parameters_t pss; // Parameters RSA-PSS signatures, if pss is used.
} signature_params_t;

pub typedef {
	char oid[256]; // Attribute identifier.
	asn1.value_t *value; // Attribute value.
	char *text; // Legacy emailAddress, when present.
} name_attribute_t;

// "Relative distinguished name", a logical group of entity attributes.
pub typedef {
	name_attribute_t *attributes;
	size_t count;
} rdn_t;

// "Distinguished name".
// Describes the certificate signer and receiver.
pub typedef {
	rdn_t *attrgroups;
	size_t count;
} entity_t;

// OtherName
pub typedef {
	char oid[256]; // Type identifier in dotted decimal.
	asn1.value_t *value; // Value of that type.
} other_name_t;

pub enum {
	NAME_UNKNOWN, NAME_OTHER, NAME_EMAIL, NAME_DNS, NAME_X400,
	NAME_DIRECTORY, NAME_EDI_PARTY, NAME_URI, NAME_IP, NAME_REGISTERED_ID
}

pub const char *name_form_label(int kind) {
	switch (kind) {
		case NAME_EMAIL: { return "rfc822Name"; }
		case NAME_DNS: { return "DNS name"; }
		case NAME_DIRECTORY: { return "directoryName"; }
		case NAME_URI: { return "URI"; }
		case NAME_IP: { return "IP address"; }
		case NAME_OTHER: { return "otherName"; }
		case NAME_X400: { return "x400Address"; }
		case NAME_EDI_PARTY: { return "ediPartyName"; }
		case NAME_REGISTERED_ID: { return "registeredID"; }
		default: { return "unknown GeneralName"; }
	}
}

// GeneralName.
// Identity used in subject alternative names (SANs) or name constraints.
pub typedef {
	int kind; // NAME_* kind selecting the name form.
	union {
		other_name_t other_name; // Name identified by an OID.
		char *email; // Email address or email constraint.
		char *dns; // DNS name or DNS constraint.
		asn1.value_t *x400_address; // Structured X.400 address.
		entity_t *directory_name; // Name inside a directory, such as LDAP.
		asn1.value_t *edi_party_name; // Structured EDI party name.
		char *uri; // URI or URI host constraint.
		net.ip_address_t ip; // IP address or constraint.
		char oid[256]; // Object identifier in dotted decimal.
	} value;
} general_name_t;

pub typedef {
	general_name_t *items; // Array of names.
	size_t count; // Number of names.
} general_names_t;

pub typedef {
	uint8_t *bytes; // Bit-string payload.
	size_t size; // Payload size in bytes.
	uint8_t unused_bits; // Unused low bits in the final byte.
} bit_string_t;

pub typedef {
	uint8_t *mod; // Unsigned big-endian modulus (n).
	size_t modlen; // Size in bytes.
	uint8_t *exp; // Unsigned big-endian public exponent (e).
	size_t explen; // Size in bytes.
} rsa_public_key_t;

pub typedef {
	bool restricted; // Whether parameters restrict allowed RSA-PSS signatures.
	pss_parameters_t parameters; // RSA-PSS restrictions, when present.
	rsa_public_key_t key; // RSA modulus and public exponent.
} pss_public_key_t;

pub typedef {
	char curve_oid[256]; // Identifies the elliptic curve, such as P-256.
	uint8_t *point; // SEC 1 point on the curve.
	size_t point_size; // Point's bytes length.
} ec_public_key_t;

// SubjectPublicKeyInfo
pub typedef {
	char oid[256]; // Public-key algorithm ID.
	union {
		rsa_public_key_t rsa; // RSA key.
		pss_public_key_t pss; // RSA-PSS key.
		ec_public_key_t ec; // EC curve and point.
	} value;
} public_key_t;

// Certificate extension, opaque uninterpreted field.
pub typedef {
	bool critical; // Client must support to validate correctly.
	char oid[256]; // Extension ID.
	asn1.value_t *value; // Extension contents.
} extension_t;

// Basic Constraints extension.
pub typedef {
	bool present;
	bool critical;
	bool ca; // Subject may issue certificates.
	bool has_path_length; // Whether path_length is set.
	size_t path_length; // How many levels down the holder can spawn further CA's.
} basic_constraints_t;

// Key Usage extension.
// Specifies permitted operations for the public key.
pub typedef {
	bool present;
	bool critical;
	bool digital_signature; // May sign data, such as a TLS handshake.
	bool content_commitment; // May sign commitments to content (non-repudiation).
	bool key_encipherment; // May encrypt keys for transport.
	bool data_encipherment; // May encrypt application data directly.
	bool key_agreement; // May participate in key agreement.
	bool key_cert_sign; // May sign certificates.
	bool crl_sign; // May sign certificate revocation lists.
	bool encipher_only; // May only encipher during key agreement.
	bool decipher_only; // May only decipher during key agreement.
} key_usage_t;

// Extended Key Usage extension.
// Permitted application roles, such as serverAuth.
pub typedef {
	bool present;
	bool critical;
	char **purposes; // Purpose OIDs
	size_t npurposes; // Number of purpose OIDs.
} extended_key_usage_t;

// Subject Alternative Name extension.
// Identities bound to the public key, such as DNS names
// and IP addresses to identify a TLS server.
pub typedef {
	bool present;
	bool critical;
	general_names_t names; // Subject alternative identities.
} subject_alt_names_t;

// Name Constraints extension.
// Specifies for whom the CA may issue certificates.
pub typedef {
	bool present;
	bool critical;
	general_names_t permitted; // Allow signing for these.
	general_names_t excluded; // Except for these.
} name_constraints_t;

// Represents an X.509 certificate.
pub typedef {
	uint8_t sha256[32]; // SHA-256 fingerprint of the complete original DER certificate.
	int version; // X.509 version number, from 1 to 3.
	char *serial; // Serial number as a decimal string.
	time.iso_t not_before; // Inclusive validity start in UTC.
	time.iso_t not_after; // Inclusive validity end in UTC.
	entity_t issuer; // Issuer's identity ("distinguished name").
	entity_t subject; // Subject's identity ("distinguished name").
	bit_string_t issuer_unique_id; // Deprecated, issuer identifier.
	bit_string_t subject_unique_id; // Deprecated, subject identifier.
	public_key_t public_key; // Subject's public key.
	signature_params_t signature_algorithm; // Algorithm used to sign the certificate.
	uint8_t *signed_bytes; // Complete DER TBSCertificate.
	size_t signed_size;
	uint8_t *signature; // Signature over signed_bytes.
	size_t signature_size;
	//
	// extensions
	//
	basic_constraints_t basic_constraints;
	key_usage_t key_usage;
	extended_key_usage_t extended_key_usage;
	subject_alt_names_t subject_alt_names;
	name_constraints_t name_constraints;
	extension_t unknown_extensions[64];
	size_t nunknown_extensions;	
} cert_t;

// Releases the certificate and its contents.
pub void free(cert_t *c) {
	if (!c) { return; }
	OS.free(c->serial);
	OS.free(c->signed_bytes);
	OS.free(c->signature);
	OS.free(c->issuer_unique_id.bytes);
	OS.free(c->subject_unique_id.bytes);
	free_public_key(&c->public_key);
	for (size_t i = 0; i < c->nunknown_extensions; i++) { asn1.free(c->unknown_extensions[i].value); }
	for (size_t i = 0; i < c->extended_key_usage.npurposes; i++) {
		OS.free(c->extended_key_usage.purposes[i]);
	}
	OS.free(c->extended_key_usage.purposes);
	free_entity(&c->issuer);
	free_entity(&c->subject);
	free_general_names(&c->subject_alt_names.names);
	free_general_names(&c->name_constraints.permitted);
	free_general_names(&c->name_constraints.excluded);
	OS.free(c);
}

void free_entity(entity_t *name) {
	for (size_t i = 0; i < name->count; i++) {
		rdn_t *rdn = &name->attrgroups[i];
		for (size_t j = 0; j < rdn->count; j++) {
			OS.free(rdn->attributes[j].text);
			asn1.free(rdn->attributes[j].value);
		}
		OS.free(rdn->attributes);
	}
	OS.free(name->attrgroups);
}

void free_general_names(general_names_t *names) {
	for (size_t i = 0; i < names->count; i++) {
		general_name_t *name = &names->items[i];
		switch (name->kind) {
			case NAME_EMAIL: { OS.free(name->value.email); }
			case NAME_DNS: { OS.free(name->value.dns); }
			case NAME_URI: { OS.free(name->value.uri); }
			case NAME_OTHER: { asn1.free(name->value.other_name.value); }
			case NAME_X400: { asn1.free(name->value.x400_address); }
			case NAME_EDI_PARTY: { asn1.free(name->value.edi_party_name); }
			case NAME_DIRECTORY: {
				if (name->value.directory_name) {
					free_entity(name->value.directory_name);
					OS.free(name->value.directory_name);
				}
			}
		}
	}
	OS.free(names->items);
}

void free_public_key(public_key_t *key) {
	const char *label = oid.label(key->oid);
	if (!label) { return; }
	switch str (label) {
		case "EC": {
			OS.free(key->value.ec.point);
		}
		case "RSA": {
			OS.free(key->value.rsa.mod);
			OS.free(key->value.rsa.exp);
		}
		case "RSA-PSS": {
			OS.free(key->value.pss.key.mod);
			OS.free(key->value.pss.key.exp);
		}
	}
}

// Pretty-prints cert into w.
pub void print(writer.t *w, const cert_t *cert) {
	fmt.write(w, "  version: %d\n", cert->version);
	fmt.write(w, "  not before: ");
	print_date(w, &cert->not_before);
	fmt.write(w, "\n");
	fmt.write(w, "  not after: ");
	print_date(w, &cert->not_after);
	fmt.write(w, "\n");

	fmt.write(w, "  serial: %s\n", cert->serial);

	fmt.write(w, "  issuer: ");
	print_name(w, &cert->issuer);
	fmt.write(w, "\n");

	fmt.write(w, "  subject: ");
	print_name(w, &cert->subject);
	fmt.write(w, "\n");
	
	fmt.write(w, "  public key: ");
	print_key_algorithm(w, &cert->public_key);
	if (strcmp(cert->public_key.oid, oid.code("EC")) == 0) {
		fmt.write(w, "\n  EC point: %zu bytes", cert->public_key.value.ec.point_size);
	} else {
		const rsa_public_key_t *numbers = &cert->public_key.value.rsa;
		if (strcmp(cert->public_key.oid, oid.code("RSA-PSS")) == 0) { numbers = &cert->public_key.value.pss.key; }
		fmt.write(w, "\n  RSA modulus: %zu bytes\n  RSA exponent: ", numbers->modlen);
		hex.write(w, (char *) numbers->exp, numbers->explen);
	}

	fmt.write(w, "\n  signature algorithm: ");
	print_signature_algorithm(w, &cert->signature_algorithm);

	fmt.write(w, "\n  extensions:\n");
	if (cert->basic_constraints.present) {
		print_extension_heading(w, "basicConstraints", cert->basic_constraints.critical);
		const char *ca = "false";
		if (cert->basic_constraints.ca) { ca = "true"; }
		fmt.write(w, " CA: %s", ca);
		if (cert->basic_constraints.has_path_length) { fmt.write(w, ", path length: %zu", cert->basic_constraints.path_length); }
		fmt.write(w, "\n");
	}
	if (cert->key_usage.present) {
		print_extension_heading(w, "keyUsage", cert->key_usage.critical);
		if (cert->key_usage.digital_signature) { fmt.write(w, " digitalSignature"); }
		if (cert->key_usage.content_commitment) { fmt.write(w, " contentCommitment"); }
		if (cert->key_usage.key_encipherment) { fmt.write(w, " keyEncipherment"); }
		if (cert->key_usage.data_encipherment) { fmt.write(w, " dataEncipherment"); }
		if (cert->key_usage.key_agreement) { fmt.write(w, " keyAgreement"); }
		if (cert->key_usage.key_cert_sign) { fmt.write(w, " keyCertSign"); }
		if (cert->key_usage.crl_sign) { fmt.write(w, " cRLSign"); }
		if (cert->key_usage.encipher_only) { fmt.write(w, " encipherOnly"); }
		if (cert->key_usage.decipher_only) { fmt.write(w, " decipherOnly"); }
		fmt.write(w, "\n");
	}
	if (cert->extended_key_usage.present) {
		print_extension_heading(w, "extendedKeyUsage", cert->extended_key_usage.critical);
		for (size_t i = 0; i < cert->extended_key_usage.npurposes; i++) {
			fmt.write(w, " ");
			print_oid(w, cert->extended_key_usage.purposes[i]);
		}
		fmt.write(w, "\n");
	}
	if (cert->subject_alt_names.present) {
		print_extension_heading(w, "subjectAltName", cert->subject_alt_names.critical);
		fmt.write(w, "\n");
		print_general_names(w, &cert->subject_alt_names.names);
	}
	if (cert->name_constraints.present) {
		print_extension_heading(w, "nameConstraints", cert->name_constraints.critical);
		fmt.write(w, "\n      permitted:\n");
		print_general_names(w, &cert->name_constraints.permitted);
		fmt.write(w, "      excluded:\n");
		print_general_names(w, &cert->name_constraints.excluded);
	}
	for (size_t i = 0; i < cert->nunknown_extensions; i++) {
		const extension_t *ext = &cert->unknown_extensions[i];
		fmt.write(w, "    ");
		print_oid(w, ext->oid);
		if (ext->critical) {
			fmt.write(w, " critical");
		}
		asn1.print(w, ext->value);
		fmt.write(w, "\n");
	}
}

// Prints the identifier and critical flag of a supported extension.
void print_extension_heading(writer.t *w, const char *label, bool critical) {
	fmt.write(w, "    ");
	print_oid(w, oid.code(label));
	if (critical) { fmt.write(w, " critical"); }
}

// Prints alternative identities or name-constraint subtrees.
void print_general_names(writer.t *w, const general_names_t *names) {
	for (size_t i = 0; i < names->count; i++) {
		const general_name_t *name = &names->items[i];
		fmt.write(w, "        %s: ", name_form_label(name->kind));
		switch (name->kind) {
			case NAME_EMAIL: { fmt.write(w, "%s", name->value.email); }
			case NAME_DNS: { fmt.write(w, "%s", name->value.dns); }
			case NAME_URI: { fmt.write(w, "%s", name->value.uri); }
			case NAME_DIRECTORY: { print_name(w, name->value.directory_name); }
			case NAME_REGISTERED_ID: { print_oid(w, name->value.oid); }
			case NAME_IP: {
				hex.write(w, (char *) name->value.ip.bytes, name->value.ip.size);
				if (name->value.ip.net_size > 0) {
					fmt.write(w, "/%zu", name->value.ip.size * 8 - name->value.ip.net_size);
				}
			}
			case NAME_OTHER: {
				print_oid(w, name->value.other_name.oid);
				asn1.print(w, name->value.other_name.value);
			}
			case NAME_X400: { asn1.print(w, name->value.x400_address); }
			case NAME_EDI_PARTY: { asn1.print(w, name->value.edi_party_name); }
		}
		fmt.write(w, "\n");
	}
}

void print_key_algorithm(writer.t *w, const public_key_t *algorithm) {
	print_oid(w, algorithm->oid);
	if (strcmp(algorithm->oid, oid.code("EC")) == 0) {
		fmt.write(w, " (curve: ");
		print_oid(w, algorithm->value.ec.curve_oid);
		fmt.write(w, ")");
	} else if (strcmp(algorithm->oid, oid.code("RSA-PSS")) == 0) {
		if (algorithm->value.pss.restricted) {
			print_pss_parameters(w, &algorithm->value.pss.parameters);
		} else {
			fmt.write(w, " (unrestricted)");
		}
	}
}

void print_signature_algorithm(writer.t *w, const signature_params_t *algorithm) {
	print_oid(w, algorithm->oid);
	if (strcmp(algorithm->oid, oid.code("RSA-PSS")) == 0) { print_pss_parameters(w, &algorithm->pss); }
}

void print_pss_parameters(writer.t *w, const pss_parameters_t *parameters) {
	fmt.write(w, " (hash: ");
	print_oid(w, parameters->hash_oid);
	fmt.write(w, ", mask: ");
	print_oid(w, parameters->mgf_oid);
	fmt.write(w, ", mask hash: ");
	print_oid(w, parameters->mgf_hash_oid);
	fmt.write(w, ", salt length: %zu bytes, trailer: %zu)", parameters->salt_length, parameters->trailer_field);
}

void print_date(writer.t *w, const time.iso_t *date) {
	fmt.write(w, "%04d-%02d-%02dT%02d:%02d:%02dZ",
		date->Y, date->M, date->D, date->h, date->m, date->s);
}

void print_name(writer.t *w, const entity_t *name) {
	if (name->count == 0) { fmt.write(w, "(empty)"); }
	for (size_t i = 0; i < name->count; i++) {
		if (i > 0) { fmt.write(w, ", "); }
		const rdn_t *rdn = &name->attrgroups[i];
		for (size_t j = 0; j < rdn->count; j++) {
			if (j > 0) { fmt.write(w, " + "); }
			print_name_attribute(w, &rdn->attributes[j]);
		}
	}
}

// Prints a distinguished-name attribute.
void print_name_attribute(writer.t *w, const name_attribute_t *attr) {
	print_oid(w, attr->oid);
	fmt.write(w, "=\"");
	if (!attr->value->primitive) { asn1.print(w, attr->value); }
	for (size_t j = 0; j < attr->value->size; j++) {
		uint8_t byte = attr->value->bytes[j];
		if (byte >= 32 && byte < 127 && byte != 34 && byte != 92) {
			writer.writebyte(w, byte);
		} else { fmt.write(w, "\\x%02x", byte); }
	}
	fmt.write(w, "\"");
}

void print_oid(writer.t *w, const char *oid) {
	const char *label = oid.label(oid);
	if (label) {
		fmt.write(w, "%s", label);
	} else {
		fmt.write(w, "%s", oid);
	}
}
