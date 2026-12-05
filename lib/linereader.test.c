#import linereader
#import reader
#import test

int main() {
	// a\rb, last
	reader.t *in = reader.string("a\rb\r\nlast");
	linereader.t *r = linereader.new(in);

	linereader.read(r);
	test.streq(linereader.line(r), "a\rb\r\n");

	linereader.read(r);
	test.streq(linereader.line(r), "last");
	
	test.truth("EOF", !linereader.read(r));
	test.streq(linereader.line(r), "");

	linereader.free(r);
	reader.free(in);
	return test.fails();
}
