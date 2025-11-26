#include <fstream>
#include <iostream>
#include <string>

#include "CalcDriver.h"
#include "CalcLexer.h"
#include "CalcParser.h"

using namespace antlr4;
using namespace std;

int main(int argc, const char *argv[]) {
  ifstream ifile;

  //profesor en este caso lo cambie para que si o si se tenga que poner 
  //en un archivo para leer, ya no con stdin
  if (argc < 2) {
    cerr << "Uso: " << argv[0] << " <archivo.expr> [0|1]\n";
    cerr << "  0 -> sin optimizar (por defecto)\n";
    cerr << "  1 -> con optimizacion\n";
    return 1;
  }

  // 1er argumento: archivo de entrada
  ifile.open(argv[1]);
  if (!ifile.is_open()) {
    cerr << "No se pudo abrir " << argv[1] << "\n";
    return -1;
  }
  istream &stream = ifile;

  // 2do argumento: flag de optimización (0 / 1)
  bool optimize = false;
  if (argc > 2 && string(argv[2]) == "1") {
    optimize = true;
  }

  ANTLRInputStream input(stream);
  CalcLexer lexer(&input);
  CommonTokenStream tokens(&lexer);
  CalcParser parser(&tokens);

  tree::ParseTree *tree = parser.program();

  //se pasa el flag al driver
  CalcDriver driver(optimize);
  driver.visit(tree);

  return 0;
}
