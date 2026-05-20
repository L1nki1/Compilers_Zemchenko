// codegen_phase.cpp
// ------------------------------------------------------------
// ����������� ���� ��������� ���� ��� AST �� ����� sema.txt.
// ���������� 32-bit x86 MASM-����������� asm (Win32 / Visual Studio 2019).
//
// �����:
// 1) ��������� ��������� �� semv2::Expr::inferred, ������� �������
//    ����������� ����� �������� SemanticAnalyzer.
// 2) ��� ��������� ���������� �������� � 4-�������� ������.
//    ���� char �������� ��� dword � ��� ������� ����� ��� ������������ ����.
// 3) �������������� ������ ��� �������� �����, ������� ���� � ����� AST:
//    - �������
//    - ��������� ����������
//    - ����� �� ������ scope
//    - ������������
//    - return
//    - �������� int/float/char
//    - + � *
//    - ������ �������
//
#pragma once
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <string>
#include <iostream>

#include "1_8_codegen.hpp"
#include "1_7_semantics2.hpp"

namespace codegenv2 {

    using semv2::TypeKind;

    static int align4(int x) {
        return (x + 3) & ~3;
    }

    struct Slot {
        TypeKind type = TypeKind::Error;
        int offset = 0;      // >0: param [ebp+offset], <0: local [ebp-offset]
        bool isParam = false;
    };

    struct FunctionFrame {
        std::unordered_map<const semv2::VarDecl*, int> localOffsets;
        int localBytes = 0;
    };

    class FrameBuilder {
    public:
        FunctionFrame build(const semv2::Function& fn) {
            currentLocalBytes_ = 0;
            FunctionFrame frame;
            scanBlock(*fn.body, frame);
            frame.localBytes = align4(currentLocalBytes_);
            return frame;
        }

    private:
        int currentLocalBytes_ = 0;

        void allocLocal(const semv2::VarDecl& d, FunctionFrame& frame) {
            currentLocalBytes_ += 4; // ��� ������ � 4-�������� �����
            frame.localOffsets[&d] = -currentLocalBytes_;
        }

        void scanStmt(const semv2::Stmt& st, FunctionFrame& frame) {
            if (auto* s = dynamic_cast<const semv2::VarDecl*>(&st)) {
                allocLocal(*s, frame);
                return;
            }
            if (auto* s = dynamic_cast<const semv2::Block*>(&st)) {
                scanBlock(*s, frame);
                return;
            }
            // ��������� stmt �� �������� ������.
        }

        void scanBlock(const semv2::Block& b, FunctionFrame& frame) {
            for (const auto& st : b.stmts) {
                scanStmt(*st, frame);
            }
        }
    };

    struct FnInfo {
        TypeKind ret = TypeKind::Error;
        std::vector<TypeKind> params;
    };

    class MasmCodeGenerator {
    public:
        std::string generate(semv2::Program& prog) {
            buildFnTable(prog);

            data_.str("");
            data_.clear();
            code_.str("");
            code_.clear();

            for (auto& fn : prog.functions) {
                emitFunction(fn);
            }

            std::ostringstream out;
            out << "; ============================================================\n";
            out << "; Auto-generated x86 asm (MASM, Win32)\n";
            out << "; ============================================================\n";
            out << ".386\n";
            out << ".model flat, c\n";
            out << "option casemap:none\n\n";

            out << ".data\n";
            out << data_.str();
            out << "\n.code\n";
            out << code_.str();
            out << "END main\n";
            return out.str();
        }

    private:
        std::unordered_map<std::string, FnInfo> fns_;
        std::ostringstream data_;
        std::ostringstream code_;

        FunctionFrame frame_;
        const semv2::Function* currentFn_ = nullptr;
        std::string currentReturnLabel_;

        std::vector<std::unordered_map<std::string, Slot>> scopes_;
        int labelCounter_ = 0;

        // float constants de-dup
        std::unordered_map<std::uint32_t, std::string> floatConstLabels_;

        void buildFnTable(const semv2::Program& prog) {
            fns_.clear();
            for (const auto& fn : prog.functions) {
                FnInfo info;
                info.ret = fn.retType;
                for (const auto& p : fn.params) {
                    info.params.push_back(p.type);
                }
                fns_[fn.name] = info;
            }
        }

        std::string makeLabel(const std::string& base) {
            return base + "_" + std::to_string(labelCounter_++);
        }

        void enterScope() {
            scopes_.push_back({});
        }

        void exitScope() {
            scopes_.pop_back();
        }

        void bindName(const std::string& name, const Slot& slot) {
            scopes_.back()[name] = slot;
        }

        Slot lookupName(const std::string& name) const {
            for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
                auto it = scopes_[i].find(name);
                if (it != scopes_[i].end()) {
                    return it->second;
                }
            }
            throw std::runtime_error("codegen: unknown variable '" + name + "'");
        }

        std::string memAt(int offset) const {
            std::ostringstream ss;
            if (offset >= 0) ss << "[ebp+" << offset << "]";
            else ss << "[ebp" << offset << "]";
            return ss.str();
        }

        std::string getFloatConstLabel(float value) {
            std::uint32_t bits = 0;
            static_assert(sizeof(bits) == sizeof(value), "float size mismatch");
            std::memcpy(&bits, &value, sizeof(bits));

            auto it = floatConstLabels_.find(bits);
            if (it != floatConstLabels_.end()) {
                return it->second;
            }

            std::string label = "LCF_" + std::to_string(floatConstLabels_.size());
            floatConstLabels_[bits] = label;

            data_ << label << " REAL4 ";
            data_ << std::setprecision(9) << value << "\n";
            return label;
        }

        void emitLine(const std::string& s = "") {
            code_ << s << "\n";
        }

        void emitFunction(semv2::Function& fn) {
            currentFn_ = &fn;

            FrameBuilder fb;
            frame_ = fb.build(fn);
            currentReturnLabel_ = makeLabel(fn.name + "_ret");

            scopes_.clear();
            enterScope(); // function scope: parameters

            // ��������� ����� �� [ebp+8], [ebp+12], ...
            int paramOffset = 8;
            for (const auto& p : fn.params) {
                bindName(p.name, Slot{ p.type, paramOffset, true });
                paramOffset += 4;
            }

            emitLine(fn.name + " PROC");
            emitLine("    push ebp");
            emitLine("    mov ebp, esp");
            if (frame_.localBytes > 0) {
                emitLine("    sub esp, " + std::to_string(frame_.localBytes));
            }

            emitBlock(*fn.body);

            // ���� �� return �� �����, ��� ������������ ������ ������ epilogue.
            // �� ������ ��������� ��� ������ ���� ��� ���������.
            emitLine(currentReturnLabel_ + ":");
            emitLine("    mov esp, ebp");
            emitLine("    pop ebp");
            emitLine("    ret");
            emitLine(fn.name + " ENDP");
            emitLine();

            exitScope();
            currentFn_ = nullptr;
        }

        void emitBlock(const semv2::Block& b) {
            enterScope();
            for (const auto& st : b.stmts) {
                emitStmt(*st);
            }
            exitScope();
        }

        void emitStmt(const semv2::Stmt& st) {
            if (auto* s = dynamic_cast<const semv2::VarDecl*>(&st)) {
                int offset = frame_.localOffsets.at(s);
                Slot slot{ s->type, offset, false };

                // �����: ��������� ��� �� ��������������,
                // ����� int x = x; ���������� � ����� ����������,
                // ��� � � ������������� �����������.
                bindName(s->name, slot);

                if (s->init.has_value() && s->init.value()) {
                    emitExprAsType(*s->init.value(), s->type);
                    emitStore(slot);
                }
                return;
            }

            if (auto* s = dynamic_cast<const semv2::Assign*>(&st)) {
                Slot slot = lookupName(s->name);
                emitExprAsType(*s->value, slot.type);
                emitStore(slot);
                return;
            }

            if (auto* s = dynamic_cast<const semv2::ExprStmt*>(&st)) {
                emitExpr(*s->expr);
                discardExprResult(s->expr->inferred);
                return;
            }

            if (auto* s = dynamic_cast<const semv2::Return*>(&st)) {
                emitExprAsType(*s->expr, currentFn_->retType);
                emitLine("    jmp " + currentReturnLabel_);
                return;
            }

            if (auto* s = dynamic_cast<const semv2::Block*>(&st)) {
                emitBlock(*s);
                return;
            }

            throw std::runtime_error("codegen: unsupported statement node");
        }

        void emitStore(const Slot& slot) {
            if (slot.type == TypeKind::Float) {
                emitLine("    fstp DWORD PTR " + memAt(slot.offset));
            }
            else {
                emitLine("    mov DWORD PTR " + memAt(slot.offset) + ", eax");
            }
        }

        void discardExprResult(TypeKind t) {
            if (t == TypeKind::Float) {
                emitLine("    sub esp, 4");
                emitLine("    fstp DWORD PTR [esp]");
                emitLine("    add esp, 4");
            }
        }

        void emitExpr(const semv2::Expr& e) {
            if (e.inferred == TypeKind::Float) emitFloatExpr(e);
            else emitIntExpr(e);
        }

        void emitExprAsType(const semv2::Expr& e, TypeKind target) {
            if (target == TypeKind::Float) {
                if (e.inferred == TypeKind::Float) {
                    emitFloatExpr(e);
                }
                else {
                    emitIntExpr(e);
                    emitLine("    push eax");
                    emitLine("    fild DWORD PTR [esp]");
                    emitLine("    add esp, 4");
                }
                return;
            }

            // ��� int/char ���������� integer path.
            // float -> int/char ��� �� ������, ������ ��� ����� ������� ���������
            // � ���� � ��������� ���������.
            emitIntExpr(e);
        }

        void emitIntExpr(const semv2::Expr& e) {
            if (auto* n = dynamic_cast<const semv2::IntLit*>(&e)) {
                emitLine("    mov eax, " + std::to_string(n->v));
                return;
            }

            if (auto* n = dynamic_cast<const semv2::CharLit*>(&e)) {
                emitLine("    mov eax, " + std::to_string(static_cast<unsigned char>(n->v)));
                return;
            }

            if (auto* v = dynamic_cast<const semv2::VarRef*>(&e)) {
                Slot slot = lookupName(v->name);
                if (slot.type == TypeKind::Float) {
                    throw std::runtime_error("codegen: float value requested in integer context: " + v->name);
                }
                emitLine("    mov eax, DWORD PTR " + memAt(slot.offset));
                return;
            }

            if (auto* b = dynamic_cast<const semv2::Binary*>(&e)) {
                if (e.inferred == TypeKind::Float) {
                    throw std::runtime_error("codegen: float binary requested in integer emitter");
                }

                emitIntExpr(*b->lhs);
                emitLine("    push eax");
                emitIntExpr(*b->rhs);
                emitLine("    pop ecx");

                if (b->op == '+') {
                    emitLine("    add eax, ecx");
                    return;
                }
                if (b->op == '*') {
                    emitLine("    imul eax, ecx");
                    return;
                }

                throw std::runtime_error("codegen: unsupported binary op");
            }

            if (auto* c = dynamic_cast<const semv2::Call*>(&e)) {
                emitCall(*c);
                if (e.inferred == TypeKind::Float) {
                    throw std::runtime_error("codegen: float call result requested in integer emitter");
                }
                return;
            }

            if (dynamic_cast<const semv2::FloatLit*>(&e)) {
                throw std::runtime_error("codegen: float literal requested in integer context");
            }

            throw std::runtime_error("codegen: unsupported integer expression");
        }

        void emitFloatExpr(const semv2::Expr& e) {
            if (auto* n = dynamic_cast<const semv2::FloatLit*>(&e)) {
                float fv = static_cast<float>(n->v);
                std::string lbl = getFloatConstLabel(fv);
                emitLine("    fld DWORD PTR " + lbl);
                return;
            }

            if (auto* v = dynamic_cast<const semv2::VarRef*>(&e)) {
                Slot slot = lookupName(v->name);
                if (slot.type == TypeKind::Float) {
                    emitLine("    fld DWORD PTR " + memAt(slot.offset));
                    return;
                }

                // int/char variable used as float
                emitLine("    mov eax, DWORD PTR " + memAt(slot.offset));
                emitLine("    push eax");
                emitLine("    fild DWORD PTR [esp]");
                emitLine("    add esp, 4");
                return;
            }

            if (auto* b = dynamic_cast<const semv2::Binary*>(&e)) {
                emitExprAsType(*b->lhs, TypeKind::Float); // st0 = lhs
                emitExprAsType(*b->rhs, TypeKind::Float); // st0 = rhs, st1 = lhs

                if (b->op == '+') {
                    emitLine("    faddp st(1), st(0)");
                    return;
                }
                if (b->op == '*') {
                    emitLine("    fmulp st(1), st(0)");
                    return;
                }

                throw std::runtime_error("codegen: unsupported float binary op");
            }

            if (auto* c = dynamic_cast<const semv2::Call*>(&e)) {
                emitCall(*c);
                if (e.inferred != TypeKind::Float) {
                    // int function used as float
                    emitLine("    push eax");
                    emitLine("    fild DWORD PTR [esp]");
                    emitLine("    add esp, 4");
                }
                return;
            }

            // int/char literal used as float
            if (dynamic_cast<const semv2::IntLit*>(&e) || dynamic_cast<const semv2::CharLit*>(&e)) {
                emitIntExpr(e);
                emitLine("    push eax");
                emitLine("    fild DWORD PTR [esp]");
                emitLine("    add esp, 4");
                return;
            }

            throw std::runtime_error("codegen: unsupported float expression");
        }

        void emitCall(const semv2::Call& c) {
            auto it = fns_.find(c.callee);
            if (it == fns_.end()) {
                throw std::runtime_error("codegen: unknown function '" + c.callee + "'");
            }

            const FnInfo& info = it->second;

            // cdecl: ��������� ������ ������
            for (int i = static_cast<int>(c.args.size()) - 1; i >= 0; --i) {
                TypeKind targetType = (i < static_cast<int>(info.params.size()))
                    ? info.params[i]
                    : c.args[i]->inferred;

                emitExprAsType(*c.args[i], targetType);

                if (targetType == TypeKind::Float) {
                    emitLine("    sub esp, 4");
                    emitLine("    fstp DWORD PTR [esp]");
                }
                else {
                    emitLine("    push eax");
                }
            }

            emitLine("    call " + c.callee);

            if (!c.args.empty()) {
                emitLine("    add esp, " + std::to_string(static_cast<int>(c.args.size()) * 4));
            }
        }
    };

    static std::string generateMasm(semv2::Program& prog) {
        MasmCodeGenerator gen;
        return gen.generate(prog);
    }

} // namespace codegenv2

// ------------------------------------------------------------
// ���������������� runner:
// 1) ��������� ������������� ������ ��� ������� ���������,
// 2) ���������� pass_program.asm,
// 3) ��� ������������ ��������� asm �� ����������.
// ------------------------------------------------------------
void runCodegen() {
    {
        std::cout << "==============================\n";
        std::cout << "CODEGEN PASS\n";

        semv2::Program P = semv2::buildPassProgram();
        semv2::SemanticAnalyzer sem;
        semv2::Diagnostics D = sem.analyze(P);

        if (!D.ok()) {
            std::cout << "Cannot generate asm: semantic analysis failed\n";
            semv2::printDiagnostics(D);
            return;
        }

        try {
            std::string asmText = codegenv2::generateMasm(P);
            std::ofstream out("pass_program.asm");
            out << asmText;
            out.close();
            std::cout << "ASM written to pass_program.asm\n";
        }
        catch (const std::exception& ex) {
            std::cout << "Codegen failed: " << ex.what() << "\n";
            return;
        }
    }

    {
        std::cout << "==============================\n";
        std::cout << "CODEGEN FAIL (expected semantic errors)\n";

        semv2::Program P = semv2::buildFailProgram();
        semv2::SemanticAnalyzer sem;
        semv2::Diagnostics D = sem.analyze(P);

        if (D.ok()) {
            std::cout << "Unexpected OK for fail program\n";
            return;
        }

        semv2::printDiagnostics(D);
        std::cout << "ASM is NOT generated for invalid program.\n";
    }

    return;
}
