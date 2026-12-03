#import enc/httpchunked
#import reader
#import test

int main() {
	reader.t *raw = reader.string("3\r\nabc\r\n2\r\nde\r\n0\r\n\r\nUNREAD");
	reader.t *r = httpchunked.newreader(raw);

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
	test.streq((char *) buf, "abcde");

	memset(buf, 0, sizeof(buf));
	reader.read(raw, buf, sizeof(buf));
	test.streq((char *) buf, "UNREAD");

	reader.free(r);
	reader.free(raw);
	return test.fails();
}
