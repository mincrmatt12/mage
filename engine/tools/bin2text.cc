#include <mage/data/plain.h>
#include <mage/data/binary.h>
#include <fstream>

using namespace mage::data;

int main(int argc, char ** argv) {
	// Usage:
	//   bin2text
	//     reads binary from stdin, outputs text to stdout
	//   bin2text file
	//     reads binary from stdin, outputs to file
	//   bin2text binary file
	//     reads binary from binary, outputs to file
	//   bin2text --bin-out / -b
	//     " same as above, reading text outputting binary
	//   bin2text --validate
	//     " same as above, but only validates input is ok
	std::string input_filename;
	std::string output_filename;
	bool read_stdin = true;
	bool output_to_file = false;
	bool read_text = false;
	bool validate_only = false;

	for (int i = 1; i < argc; ++i) {
		std::string arg = argv[i];
		if (arg == "--validate") validate_only = true;
		else if (arg == "-b" || arg == "--bin-out") read_text = true;
		else if (arg[0] == '-') {
			std::cerr << "Unknown option: " << arg << "\n";
			return 2;
		}
		else if (!output_to_file) {
			output_to_file = true;
			output_filename = arg;
		}
		else if (read_stdin) {
			read_stdin = false;
			input_filename = output_filename;
			output_filename = arg;
		}
		else {
			std::cerr << "Usage: bin2text [in] [out] [--bin-out] [--validate]\n";
			return 2;
		}
	}

	if (validate_only && read_stdin && output_to_file) {
		read_stdin = false;
		input_filename = output_filename;
		output_to_file = false;
	}

	value_t read_content;
	if (read_text) {
		if (read_stdin) read_content = read_from_text(std::cin);
		else {
			std::ifstream rd{input_filename};
			read_content = read_from_text(rd);
		}
	}
	else {
		if (read_stdin) read_content = read_from_stream(std::istreambuf_iterator(std::cin), std::istreambuf_iterator<char>{});
		else {
			std::ifstream rd{input_filename};
			read_content = read_from_stream(std::istreambuf_iterator(rd), std::istreambuf_iterator<char>{});
		}
	}

	if (validate_only) return 0;

	std::ofstream target;
	if (output_to_file) {
        target.open(output_filename);
        if (!target) return 1;
    }

	if (read_text) {
		write_to_stream(read_content, output_to_file ? target : std::cout);
	}
	else {
		write_to_text(read_content, output_to_file ? target : std::cout);
	}

	return 0;
}
