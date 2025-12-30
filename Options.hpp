// Project Identifier: 01BD41C3BF016AD7E8B6F837DF18926EC3251350

#include <iostream>
#include <fstream>
#include <getopt.h>

struct Options {
    std::ifstream logFile;
};  // Options{}

void printHelp()
{
    std::cout << "poo poo";
}

void getOptions(int argc, char **argv, Options &options) {
    // These are used with getopt_long()
    opterr = static_cast<int>(false);  // Let us handle all error output for command line options
    int choice = 0;
    int index = 0;

    // NOLINTBEGIN: getopt predates C++ style, this usage is from `man getopt`
    option longOptions[] = {
  // Insert two lines for the "mode" ('m') and the "help" ('h') options.
        {"help", no_argument, nullptr, 'h'},
        {"file", required_argument, nullptr, 'f'},
        {nullptr, 0, nullptr, '\0'},
    };  // longOptions[]
    // NOLINTEND

    // Fill in the double quotes, to match the mode and help options.
    while ((choice = getopt_long(argc, argv, "hf:", static_cast<option *>(longOptions), &index)) != -1) {
        switch (choice) {
        case 'h':
            printHelp();
            exit(0);
        case 'f': {
            std::string arg = {optarg};
            options.logFile.open(arg);
            break;
        }
        default:
            std::cerr << "Unknown command line option" << std::flush;
            exit(1);
        }  // switch ..choice
    }  // while

}  // getOptions()

/* void optionCheck(Options &options)
{
    return;
} */