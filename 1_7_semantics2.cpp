#include "1_7_semantics2.hpp"

void runSemantics2() {
    {
        std::cout << "==============================\n";
        std::cout << "TEST PASS\n";

        semv2::Program P = semv2::buildPassProgram();
        semv2::SemanticAnalyzer sem;
        semv2::Diagnostics D = sem.analyze(P);

        if (!D.ok()) {
            std::cout << "UNEXPECTED FAIL\n";
            semv2::printDiagnostics(D);
            return;
        }

    }

    {
        std::cout << "==============================\n";
        std::cout << "TEST FAIL (should produce many errors)\n";

        semv2::Program P = semv2::buildFailProgram();
        semv2::SemanticAnalyzer sem;
        semv2::Diagnostics D = sem.analyze(P);

        if (D.ok()) {
            std::cout << "UNEXPECTED OK\n";
            return;
        }

        semv2::printDiagnostics(D);
    }
}
