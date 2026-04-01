#include <iostream>
#include <fstream>
using namespace std;

struct Matricula
{
  string CODIGO;
  int CICLO;
  float MENSUALIDAD;
  string OBSERVACIONES;

  Matricula(
    string codigo,
    int ciclo,
    float mensualidad,
    string observaciones
  ) : CODIGO(codigo), 
  CICLO(ciclo), 
  MENSUALIDAD(mensualidad), 
  OBSERVACIONES(observaciones) {};
};

int main()
{
  srand(time(NULL));

  ofstream bin("matricula.bin", std::ios::out | std::ios::binary);
  if (bin.is_open()){
    for (int i = 1; i <= 100; i++){
      Matricula r(
        to_string(rand() % (202700000 - 201100000) + 201100000), 
        rand() % (2027 - 2011) + 2011, 
        rand() % (21600 - 11400) + 11400, 
        "Registro numero [" + to_string(i) + "]"
      );
      bin.write(reinterpret_cast<const char *>(&r), sizeof(Matricula));
    }
    bin.close();
  }

  return 0;
}