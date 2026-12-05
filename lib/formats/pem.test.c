#import formats/pem
#import error
#import test
#import writer
#import reader

int main() {
	test_reader();
	test_writer();
	return test.fails();
}

void test_reader() {
	error.t err = {};
	reader.t *in = reader.string("-----BEGIN CERTIFICATE-----\nZm9v\nYmFy\n-----END CERTIFICATE-----\n");
	pem.reader_t *r = pem.newreader(in);
	test.truth("reads certificate", pem.next(r, &err));
	test.truth("PEM read succeeds", !err.set);
	test.streq(r->label, "CERTIFICATE");
	test.truth("decoded certificate", r->size == 6 && memcmp(r->data, "foobar", 6) == 0);
	pem.closereader(r);
	reader.free(in);
}

void test_writer() {
	uint8_t wrapping_data[49];
	memset(wrapping_data, 'a', sizeof(wrapping_data));
	uint8_t output[256] = {};
	writer.t *w = writer.static_buffer(output, sizeof(output) - 1);
	error.t err = {};
	pem.write(w, "CERTIFICATE", wrapping_data, sizeof(wrapping_data), &err);
	test.truth("PEM write succeeds", !err.set);
	test.streq((char *) output, "-----BEGIN CERTIFICATE-----\n"
		"YWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFhYWFh\n"
		"YQ==\n-----END CERTIFICATE-----\n");
	writer.free(w);
}
