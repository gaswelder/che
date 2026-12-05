#import wrap
#import test
#import writer

int main() {
	uint8_t output[32] = {};
	writer.t *out = writer.static_buffer(output, sizeof(output) - 1);
	writer.t *w = wrap.new(out, 3);
	writer.write(w, (uint8_t *) "abcdefg", 7);
	wrap.close(w);
	test.streq((char *) output, "abc\ndef\ng\n");
	writer.free(out);
	return test.fails();
}
