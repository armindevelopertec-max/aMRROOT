#include "BluetoothSerial.h"
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth no está activado en el ESP32
#endif
extern bool robotMoviendo;
extern bool rotacionActiva;

void iniciarConteoPulso();
long obtenerDeltaPulsoL();
long obtenerDeltaPulsoR();
BluetoothSerial SerialBT;

#define IN1 22
#define IN2 19
#define IN3 18
#define IN4 21

String orden = "";
const float PULSOS_POR_GRADO = 7900.0 / 360.0;
long targetRotationPulses = 0;

struct PasoSecuencia {
  const char* comando;
  unsigned long duracion;
};

const PasoSecuencia pasosCuadrado[] = {
  {"ADELANTE", 1000},
  {"DER", 3000},
  {"ADELANTE", 1000},
  {"DER", 3000},
  {"ADELANTE", 10000}
};

const PasoSecuencia pasosTriangulo[] = {
  {"ADELANTE", 1200},
  {"DER", 3000},
  {"ADELANTE", 1200},
  {"DER", 3000},
  {"ADELANTE", 1200},
  {"DER", 3000}
};

const PasoSecuencia pasosOctogono[] = {
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800},
  {"ADELANTE", 900},  {"DER", 1800}
};

const size_t cantidadPasosCuadrado = sizeof(pasosCuadrado) / sizeof(PasoSecuencia);
const size_t cantidadPasosTriangulo = sizeof(pasosTriangulo) / sizeof(PasoSecuencia);
const size_t cantidadPasosOctogono = sizeof(pasosOctogono) / sizeof(PasoSecuencia);

bool movimientoTemporizadoActivo = false;
unsigned long finMovimientoMillis = 0;
String nombreMovimientoActual = "";
bool secuenciaActiva = false;
const PasoSecuencia* secuenciaActivaPtr = nullptr;
size_t longitudSecuenciaActiva = 0;
size_t indiceSecuenciaActiva = 0;
const char* nombreSecuenciaActual = nullptr;

void alto(){ //0000
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void adelante(){//1010
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void atras(){//0101
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void giroIzq(){//0110
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void giroDer(){//1001
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

long obtenerPromedioPulsosRotacion(){
  long pulsosL = abs(obtenerDeltaPulsoL());
  long pulsosR = abs(obtenerDeltaPulsoR());
  return (pulsosL + pulsosR) / 2;
}

void iniciarRotacion(int grados, bool izquierda){
  iniciarConteoPulso();
  targetRotationPulses = (long)(grados * PULSOS_POR_GRADO + 0.5);
  if(targetRotationPulses < 1)
    targetRotationPulses = 1;
  rotacionActiva = true;
  robotMoviendo = true;
  if(izquierda)
    giroIzq();
  else
    giroDer();
  SerialBT.print("Girando ");
  SerialBT.print(grados);
  SerialBT.print("° ");
  SerialBT.println(izquierda ? "IZQUIERDA" : "DERECHA");
}

void verificarFinDeRotacion(){
  if(!rotacionActiva)
    return;
  long pulsosPromedio = obtenerPromedioPulsosRotacion();
  if(pulsosPromedio >= targetRotationPulses){
    alto();
    robotMoviendo = false;
    rotacionActiva = false;
    targetRotationPulses = 0;
    SerialBT.print("Giro completo (pulsos aprox.: ");
    SerialBT.print(pulsosPromedio);
    SerialBT.println(")");
  }
}

bool aplicarAccionSimple(const String &accion){
  rotacionActiva = false;
  if(accion == "ADELANTE"){
    adelante();
    return true;
  }
  if(accion == "ATRAS"){
    atras();
    return true;
  }
  if(accion == "IZQ"){
    giroIzq();
    return true;
  }
  if(accion == "DER"){
    giroDer();
    return true;
  }
  return false;
}

long leerDuracionOpcional(const String &texto, int offset){
  if(texto.length() <= offset)
    return 0;
  String parametro = texto.substring(offset);
  parametro.trim();
  if(parametro.length() == 0)
    return -1;
  long valor = parametro.toInt();
  return valor > 0 ? valor : -1;
}

void limpiarMovimientoTemporizado(){
  movimientoTemporizadoActivo = false;
  finMovimientoMillis = 0;
  nombreMovimientoActual = "";
}

void cancelarSecuencia(){
  secuenciaActiva = false;
  secuenciaActivaPtr = nullptr;
  longitudSecuenciaActiva = 0;
  indiceSecuenciaActiva = 0;
  nombreSecuenciaActual = nullptr;
}

void prepararNuevoComando(){
  alto();
  robotMoviendo = false;
  rotacionActiva = false;
  targetRotationPulses = 0;
  limpiarMovimientoTemporizado();
  cancelarSecuencia();
}

void iniciarMovimientoSimple(const String &accion){
  prepararNuevoComando();
  if(!aplicarAccionSimple(accion)){
    SerialBT.print("Acción desconocida: ");
    SerialBT.println(accion);
    return;
  }
  iniciarConteoPulso();
  robotMoviendo = true;
  SerialBT.print("Ejecutando ");
  SerialBT.println(accion);
}

void iniciarMovimientoTemporizado(const String &accion, unsigned long duracion, bool desdeSecuencia = false){
  if(!desdeSecuencia)
    prepararNuevoComando();
  else
    limpiarMovimientoTemporizado();
  if(!aplicarAccionSimple(accion)){
    SerialBT.print("Acción desconocida: ");
    SerialBT.println(accion);
    return;
  }
  iniciarConteoPulso();
  robotMoviendo = true;
  movimientoTemporizadoActivo = true;
  finMovimientoMillis = millis() + duracion;
  nombreMovimientoActual = accion;
  SerialBT.print("Moviendo ");
  SerialBT.print(accion);
  SerialBT.print(" por ");
  SerialBT.print(duracion);
  SerialBT.println(" ms.");
}

void iniciarPasoActual(){
  if(!secuenciaActiva || !secuenciaActivaPtr || indiceSecuenciaActiva >= longitudSecuenciaActiva)
    return;
  const PasoSecuencia &paso = secuenciaActivaPtr[indiceSecuenciaActiva];
  SerialBT.print("Secuencia ");
  SerialBT.print(nombreSecuenciaActual ? nombreSecuenciaActual : "DESCONOCIDA");
  SerialBT.print(" paso ");
  SerialBT.print(indiceSecuenciaActiva + 1);
  SerialBT.print("/");
  SerialBT.print(longitudSecuenciaActiva);
  SerialBT.print(": ");
  SerialBT.print(paso.comando);
  SerialBT.print(" ");
  SerialBT.print(paso.duracion);
  SerialBT.println(" ms.");
  iniciarMovimientoTemporizado(paso.comando, paso.duracion, true);
}

void iniciarSecuencia(const PasoSecuencia secuencia[], size_t longitud, const char* nombre){
  if(longitud == 0)
    return;
  prepararNuevoComando();
  secuenciaActivaPtr = secuencia;
  longitudSecuenciaActiva = longitud;
  indiceSecuenciaActiva = 0;
  secuenciaActiva = true;
  nombreSecuenciaActual = nombre;
  SerialBT.print("Iniciando secuencia ");
  SerialBT.println(nombre);
  iniciarPasoActual();
}

void detenerMovimientoActual(){
  alto();
  robotMoviendo = false;
  movimientoTemporizadoActivo = false;
  finMovimientoMillis = 0;
  nombreMovimientoActual = "";
}

void actualizarMovimientoTemporizado(){
  if(!movimientoTemporizadoActivo)
    return;
  if((long)(millis() - finMovimientoMillis) >= 0){
    detenerMovimientoActual();
    if(secuenciaActiva){
      indiceSecuenciaActiva++;
      if(indiceSecuenciaActiva < longitudSecuenciaActiva){
        iniciarPasoActual();
      } else {
        SerialBT.print("Secuencia ");
        SerialBT.print(nombreSecuenciaActual ? nombreSecuenciaActual : "DESCONOCIDA");
        SerialBT.println(" completada.");
        cancelarSecuencia();
      }
    }
  }
}

bool procesarMovimientoConDuracion(const String &comandoBase){
  if(!orden.startsWith(comandoBase))
    return false;
  long duracion = leerDuracionOpcional(orden, comandoBase.length());
  if(duracion == -1){
    SerialBT.print("Duración inválida para ");
    SerialBT.println(comandoBase);
    return true;
  }
  if(duracion > 0){
    iniciarMovimientoTemporizado(comandoBase, (unsigned long)duracion);
  } else if(orden == comandoBase){
    iniciarMovimientoSimple(comandoBase);
  } else {
    SerialBT.print("Usa ");
    SerialBT.print(comandoBase);
    SerialBT.print(" o ");
    SerialBT.print(comandoBase);
    SerialBT.println(" <ms>");
  }
  return true;
}

void setup() {

  Serial.begin(115200);
  SerialBT.begin("MRROOTBOT");
  
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  Serial.println("Robot listo");
  alto();
  setupdip();
}

void loop() {
  if (SerialBT.available()) {
    orden = SerialBT.readStringUntil('\n');
    orden.trim();
    orden.toUpperCase();

    SerialBT.print("Comando recibido: ");
    SerialBT.println(orden);
    bool manejado = procesarMovimientoConDuracion("ADELANTE");
    manejado = manejado || procesarMovimientoConDuracion("ATRAS");
    manejado = manejado || procesarMovimientoConDuracion("IZQ");
    manejado = manejado || procesarMovimientoConDuracion("DER");
    if(!manejado){
      if(orden.startsWith("GIRO")){
        String parametros = orden.substring(4);
        parametros.trim();
        int espacio = parametros.indexOf(' ');
        String anguloStr = espacio >= 0 ? parametros.substring(0, espacio) : parametros;
        String direccion = espacio >= 0 ? parametros.substring(espacio + 1) : "";
        anguloStr.trim();
        direccion.trim();
        direccion.toUpperCase();
        int angulo = anguloStr.toInt();
        bool esIzquierda = direccion == "IZQ";
        bool esDerecha = direccion == "DER";
        if(anguloStr.length() == 0 || !(esIzquierda || esDerecha) || angulo <= 0 || angulo > 360){
          SerialBT.println("Uso: GIRO <45|90|180|360> <IZQ|DER>");
      } else if(rotacionActiva){
          SerialBT.println("Ya hay un giro en curso. Deténlo con STOP antes de iniciar otro.");
        } else {
          prepararNuevoComando();
          iniciarRotacion(angulo, esIzquierda);
          manejado = true;
        }
      }
    }
    if(!manejado && orden == "STOP"){
      prepararNuevoComando();
      long pulsosL = obtenerDeltaPulsoL();
      long pulsosR = obtenerDeltaPulsoR();
      long promedio = (abs(pulsosL) + abs(pulsosR)) / 2;
      SerialBT.print("Pulsos L: ");
      SerialBT.println(pulsosL);
      SerialBT.print("Pulsos R: ");
      SerialBT.println(pulsosR);
      SerialBT.print("Pulsos promedio (aprox. 360°): ");
      SerialBT.println(promedio);
      if (promedio != 0) {
        float porGrado = promedio / 360.0;
        SerialBT.print("Pulsos por grado: ");
        SerialBT.println(porGrado, 2);
        SerialBT.println("Usa ese valor como base para calcular 180°, 90° u otros giros.");
      }
      manejado = true;
    }
    if(!manejado && orden == "CUADRADO"){
      iniciarSecuencia(pasosCuadrado, cantidadPasosCuadrado, "CUADRADO");
      manejado = true;
    }
    if(!manejado && orden == "TRIANGULO"){
      iniciarSecuencia(pasosTriangulo, cantidadPasosTriangulo, "TRIANGULO");
      manejado = true;
    }
    if(!manejado && orden == "OCTOGONO"){
      iniciarSecuencia(pasosOctogono, cantidadPasosOctogono, "OCTOGONO");
      manejado = true;
    }
    if(!manejado){
      SerialBT.println("Comando no válido. Usa: ADELANTE, ATRAS, IZQ, DER, STOP, GIRO o una figura.");
    }
    orden = "";
  }
  verificarFinDeRotacion();
  actualizarMovimientoTemporizado();
  ejecutardip();
}
