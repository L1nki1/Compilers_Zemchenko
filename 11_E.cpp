#include "11_E.hpp"

#include <iostream>
#include <regex>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct Task {
    string name;
    regex re;
    vector<pair<string, bool>> tests;
};

void runRegex() {
    vector<Task> tasks = {
        {
            "Email",
            regex(R"(^(?!\.)(?!.*\.\.)(?!.*\.@)[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9-]+(?:\.[a-zA-Z0-9-]+)*\.[a-zA-Z]{2,}$)"),
            {
                {"ivan.petrov+lab@cs.example.edu", true},
                {"a_b-c%1@my-domain.org", true},
                {".start@domain.com", false},
                {"end.@domain.com", false},
                {"two..dots@domain.com", false},
                {"name@domain", false},
                {"name@do_main.com", false},
            }
        },
        {
            "FIO",
            regex(R"(^([A-Z][a-z]+(-[A-Z][a-z]+)?)( [A-Z][a-z]+(-[A-Z][a-z]+)?){1,2}$)"),
            {
                {"Ivan Petrov", true},
                {"Ivan Petrov Sidorov", true},
                {"Anne-Marie Smith", true},
                {"John", false},
                {"john Smith", false},
                {"John  Smith", false},
                {"John Smith2", false},
                {"John smith", false},
            }
        },
        {
            "Measurement",
            regex(R"(^-?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)\s*[a-zA-Z]{1,3}$)"),
            {
                {"12cm", true},
                {"-3.5 kg", true},
                {".75m", true},
                {"0.001s", true},
                {"25C", true},
                {"12 cm m", false},
                {"3,14m", false},
                {"--2kg", false},
                {"10meters", false},
            }
        },
        {
            "IPv4",
            regex(R"(^(?:(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])\.){3}(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])$)"),
            {
                {"0.0.0.0", true},
                {"192.168.1.1", true},
                {"255.255.255.255", true},
                {"256.1.1.1", false},
                {"01.2.3.4", false},
                {"1.2.3", false},
                {"1.2.3.4.5", false},
            }
        },
    };

    for (const auto& task : tasks) {
        cout << "! " << task.name << " !\n";
        int passed = 0;

        for (const auto& [s, expected] : task.tests) {
            bool actual = regex_match(s, task.re);
            bool ok = (actual == expected);
            if (ok) passed++;

            cout << (ok ? "[PASSED] " : "[FAILED] ")
                 << "\"" << s << "\" -> "
                 << (actual ? "match" : "no match")
                 << " expected="
                 << (expected ? "match" : "no match")
                 << "\n";
        }

        cout << "Result: " << passed << "/" << task.tests.size() << " passed\n\n";
    }
}
