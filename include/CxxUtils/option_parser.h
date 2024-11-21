/**
 * @file option_parser.h
 * @brief Defines the OptionParser class for parsing command-line options.
 *
 * Usage example:
 * @code
 * OptionParser options {argc, argv,
 *     Option{'p', {"port",     "Set server port",      "1234"}},
 *     Option{'l', {"login",    "Set user name",        "user"}},
 *     Option{'s', {"password", "Set user password",    ""}},
 *     Option{'f', {            "Set foreground mode"   }},
 * };
 *
 * uint16_t port = options['p'];
 * const char *login = options['l'];
 * const char *password = options['s'];
 * bool is_foreground = options['f'];
 * @endcode
 */

#ifndef CXX_UTILS_OPTION_PARSER_H
#define CXX_UTILS_OPTION_PARSER_H

#include <map>          // for std::map
#include <iostream>     // for std::cerr, std::endl
#include <iomanip>      // for std::setw(), std::left
#include <cstdlib>      // for exit()
#include <cstring>      // for strcmp()
#include <unistd.h>     // for getopt(), ::optarg

namespace CxxUtils {

/**
 * @class OptionValue
 * @brief Represents a command-line option value.
 */
class OptionValue {
public:
    /**
     * @brief Constructs an OptionValue object which doesn't have a parameter.
     * @param description The description of the option.
     */
    OptionValue(const char* description)
            : name_{nullptr}, description_{description}, value_{nullptr} {}

    /**
     * @brief Constructs an OptionValue object without default parameter value.
     * @param name The name of the option parameter.
     * @param description The description of the option.
     */
    OptionValue(const char* name, const char* description)
            : name_{name}, description_{description} {}

    /**
     * @brief Constructs an OptionValue object with a default parameter value.
     * @param name The name of the option parameter.
     * @param description The description of the option.
     * @param default_value The default value of the option parameter.
     */
    OptionValue(const char* name, const char* description, const char* default_value)
            : name_{name}, description_{description}, value_{default_value} {}

    /**
     * @brief Prints the option help information to the standard error stream.
     * @param key The key associated with the option.
     */
    void print(char key) const {
        std::cerr << "  -" << key << " " << std::setw(19) << std::left << (name_ ?: "") << description_ << std::endl;
    }

    /**
     * @brief Parses the command-line option.
     * If the option has a parameter, sets the value to the corresponding argument value (if present).
     * If the option does not have a parameter, sets the value to "true".
     * @throw std::runtime_error if the option value is not defined.
     */
    void parse() {
        value_ = (hasParam() ? ::optarg : "true");
        if (value_ == nullptr) {
            throw std::runtime_error("Option value is not defined!");
        }
    }

    /**
     * @brief Retrieves the value of the option.
     * @return The value of the option parameter.
     * @return nullptr or "true" for options which doesn't have a parameter.
     */
    const char* value() const {
        return value_;
    }
    operator const char*() const {
        return value_;
    }
    operator long long() const {
        if (value_ == nullptr) return 0; // false
        if (std::strcmp(value_, "true") == 0) return 1; // true
        return std::strtoll(value_, nullptr, 0); // parse number
    }

    /**
     * @brief Checks if the option has a parameter.
     * @return true if the option has a parameter, false otherwise.
     * @note The implementation uses the fact that if the parameter exists, then it must have the name
     */
    bool hasParam() const {
        return name_ != nullptr;
    }

private:
    const char* name_;          /**< The name of the option parameter. */
    const char* description_;   /**< The description of the option. */
    const char* value_;         /**< The parsed value of the option. */
};

/**
 * @typedef Option
 * @brief Represents a command-line option.
 */
using Option = std::pair<char, OptionValue>;

/**
 * @class OptionParser
 * @brief Parses command-line options.
 */
class OptionParser {
public:
    /**
     * @brief Constructs an OptionParser object with the specified options.
     * @param argc The number of command-line arguments.
     * @param argv An array of command-line arguments.
     * @param options The options to be parsed.
     */
    template <class... Options>
    OptionParser(int argc, const char* argv[], Options&&... options): options_{std::forward<Options>(options)...} {
        std::string opts;
        for (const auto& option: options_) {
            opts += option.first;
            if (option.second.hasParam()) { opts += ':'; }
        }

        int opt;
        while ((opt = getopt(argc, const_cast<char**>(argv), opts.c_str())) != -1) {
            auto option_it = options_.find(opt);
            if ((option_it == options_.end()) || (opt == '?') || (opt == ':')) {
                help(argv[0]);
                std::exit(-1);
            } else {
                option_it->second.parse();
            }
        }
    }

    /**
     * @brief Prints the help message with usage information and available options.
     * @param progname The name of the program.
     */
    void help(const char* progname) const {
        std::cerr << "Usage: " << progname << " [options]" << std::endl;
        std::cerr << "Options:" << std::endl;
        for (const auto& option : options_) {
            option.second.print(option.first);
        }
    }

    /**
     * @brief Retrieves the value of the specified option.
     * @param key The key associated with the option.
     * @return The value of the option or nullptr if the option is not specified.
     * @throw std::runtime_error if the specified option is not defined.
     */
    const OptionValue& operator[](char key) const {
        auto option_it = options_.find(key);
        if (option_it == options_.end()) {
            throw std::runtime_error(std::string("Option not defined: ") + key);
        }
        return option_it->second;
    }

private:
    std::map<char, OptionValue> options_;   /**< The map of options with their associated values. */
};

}

#endif /* CXX_UTILS_OPTION_PARSER_H */
