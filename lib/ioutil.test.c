#import ioutil.c
#import reader
#import test

int main() {
	reader.t *raw = reader.string("abcdef");
	reader.t *r = ioutil.limitreader(raw, 3);

	uint8_t buf[100] = {};
	size_t pos = 0;
	size_t len = sizeof(buf);
	while (true) {
		int n = reader.read(r, &buf[pos], len);
		if (n < 0) {
			break;
		}
		pos += n;
		len -= n;
	}
	test.streq((char *) buf, "abc");

	memset(buf, 0, sizeof(buf));
	reader.read(raw, buf, sizeof(buf));
	test.streq((char *) buf, "def");

	reader.free(r);
	reader.free(raw);
	return test.fails();
}
