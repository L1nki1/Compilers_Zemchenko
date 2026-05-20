#include "12DFA.hpp"

#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <unordered_set>
#include <initializer_list>

using namespace std;

static bool isLetter(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
static bool isDigit(char c) {
	return (c >= '0' && c <= '9');
}

struct DFA {
	vector<vector<int>> trans;
	vector<bool> accept;
	int start = 0;

	static DFA fromTable(const int* table, int states, int classes, const int* acceptStates, int acceptCount, int startState) {

		DFA d;
		d.start = startState;

		for (int i = 0; i < states; i++) {
			vector<int> row;
			for (int j = 0; j < classes; j++) {
				row.push_back(table[i * classes + j]);
			}
			d.trans.push_back(row);
		}
		d.accept.assign(states, false);
		for (int i = 0; i < acceptCount; i++) {
			d.accept[acceptStates[i]] = true;
		}
		return d;

	}
	bool match(const string& s, int (*classificationFunction)(char))const {
		int state = start;
		for (int i = 0; i < (int)s.size(); i++) {
			char c = s[i];
			int cls = classificationFunction(c);
			if (cls < 0 || cls >= (int)trans[state].size()) {
				return false;
			}
			state = trans[state][cls];
		}
		return accept[state];

	}

	static int classIdentifier(char c) {
		if (isLetter(c)) return 0;
		if (isDigit(c)) return 1;
		return 2;
	}

	static DFA buildIdentifierDFA() {
		const int STATES = 3;
		const int CLASSES = 3;
		int t[STATES][CLASSES] = {
			{1, 2, 2},
			{1, 1, 2},
			{2, 2, 2}
		};
		int acc[] = { 1 };
		
		DFA d = DFA::fromTable(&t[0][0], STATES, CLASSES, acc, 1, 0); 
	
		return d;
		
	}

    static void runTests(const string& title,

        const vector<pair<string, bool>>& tests,

        const DFA& dfa, int (*dfaClass)(char))

    {

        cout << "=== " << title << " ===\n";

        int pass = 0;



        for (const auto& [s, expected] : tests) {

            bool d = dfa.match(s, dfaClass);



            bool okD = (d == expected);



            cout << (okD ? "[PASSED] " : "[FAILED] ");

            cout << "\"" << s << "\"  expected=" << (expected ? "true" : "false")

                << "  DFA=" << (d ? "true" : "false");

            cout << "\n";



            if (okD) pass++;

        }



        cout << "Result: " << pass << "/" << (int)tests.size() << " passed\n\n";

    }



    static void runDFA() {

        DFA IdentifierDFA = buildIdentifierDFA();



        vector<pair<string, bool>> IdentifierTests = {

            {"f", true},

            {"func", true},

            {"A1", true},

            {"a0b9", true},

            {"Z999", true},

            {"", false},

            {"9abc", false},

            {"_x", false},       // '_' �� �����

            {"ab_cd", false},    // '_' ��������

            {"ab-12", false},    // '-' ��������

            {"ab ", false},

            {"ab()", false}

        };

        runTests("Identifier = LETTER (LETTER|DIGIT)*", IdentifierTests, IdentifierDFA, classIdentifier);

    }



};

void runDFA() {
    DFA::runDFA();
}

