# Compilers_Zemchenko

Проект собран как набор лабораторных этапов по мини-компилятору.

## Как запускать

Собрать решение:

```powershell
msbuild Compilers_Zemchenko.sln /p:Configuration=Debug /p:Platform=x64
```

Запуск всех этапов:

```powershell
.\x64\Debug\Compilers_Zemchenko.exe all
```

В GitHub Codespaces проект запускается через Linux-сборку:

```bash
make
./compilers_zemchenko all
```

Или одной командой:

```bash
make run
```

Запуск отдельного этапа:

```powershell
.\x64\Debug\Compilers_Zemchenko.exe regex
.\x64\Debug\Compilers_Zemchenko.exe dfa
.\x64\Debug\Compilers_Zemchenko.exe nfa
.\x64\Debug\Compilers_Zemchenko.exe lexspec
.\x64\Debug\Compilers_Zemchenko.exe rda
.\x64\Debug\Compilers_Zemchenko.exe lalr
.\x64\Debug\Compilers_Zemchenko.exe semantics
.\x64\Debug\Compilers_Zemchenko.exe codegen
```

Разбор своей программы из файла:

```powershell
.\x64\Debug\Compilers_Zemchenko.exe source example_program.txt
.\x64\Debug\Compilers_Zemchenko.exe source example_program.txt --lalr
```

Для LALR можно включить подробный shift/reduce trace:

```powershell
.\x64\Debug\Compilers_Zemchenko.exe lalr --debug
.\x64\Debug\Compilers_Zemchenko.exe source example_program.txt --lalr --debug
```

## Что сдавать по этапам

1. `regex`, `dfa`, `nfa`, `lexspec` - отдельные лабораторные по лексическому анализу.
2. `rda` - рекурсивный нисходящий анализатор, AST и печать AST.
3. `lalr` - отдельная лабораторная по LALR(1): генерация таблиц, shift/reduce parser, AST.
4. `semantics` - семантический анализ typed AST: типы, функции, параметры, области видимости, return, диагностика.
5. `codegen` - связанный этап после семантики: сначала запускается SemanticAnalyzer, затем генерируется `pass_program.asm`.

Полная цепочка для последней части сейчас такая:

```text
typed AST builders -> SemanticAnalyzer -> MASM codegen -> pass_program.asm
```

RDA/LALR парсят учебный expression-language из синтаксических лабораторных. Семантика и генерация кода используют более богатый typed AST из файлов `1_7_semantics2.*` и `1_8_codegen.*`, поэтому их логично сдавать как связанную пару.
