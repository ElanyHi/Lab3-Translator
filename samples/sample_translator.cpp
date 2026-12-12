#include <iostream>
#include <string>
#include "translator.h"

bool isValidVarName(const std::string& name) {
    if (name.empty() || name == "exit" ||
        name == "PI" || name == "E" || name == "FI" ||
        name == "exp" || name == "log" || name == "sin") {
        return false;
    }
    for (char c : name) {
        if (!std::isalpha(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

int main() {
    std::cout << "Translator\n";
    std::cout << "Enter an arithmetic expression or 'exit' to quit:\n\n";

    std::map<std::string, double> variables; 
    std::string input;

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, input) || input == "exit") break;
        if (input.empty()) continue; // if you 'enter' ask again 

        try {
            size_t eq_pos = input.find('=');
            if (eq_pos != std::string::npos) {
                std::string var_name = input.substr(0, eq_pos);
                
                var_name.erase(0, var_name.find_first_not_of(" \t"));
                var_name.erase(var_name.find_last_not_of(" \t") + 1);

                if (!isValidVarName(var_name)) {
                    throw std::runtime_error("Syntax error: invalid variable name '" + var_name + "'");
                }

                std::string expr = input.substr(eq_pos + 1);
                double val = calculate(expr, variables);
                variables[var_name] = val;
                std::cout << var_name << " = " << val << "\n";
            } else {
                double result = calculate(input, variables);
                std::cout << result << "\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
    return 0;
}