
#define ENA 25
#define ENB 26

#define ENC_LA 34
#define ENC_LB 35
#define ENC_RA 32
#define ENC_RB 33

volatile long conteoIzquierdo = 0;
volatile long conteoDerecho = 0;

long referenciaConteoIzquierdo = 0;
long referenciaConteoDerecho = 0;

long ultimoConteoIzquierdo = 0;
long ultimoConteoDerecho = 0;

int pwmIzquierda = 167;
int pwmDerecha = 255;

int PWM_MIN = 200;

float Kp = 0.6;
float Ki = 0.02;
float Kd = 0.05;

float errorVelocidad = 0;
float ultimoError = 0;
float integralError = 0;

unsigned long ultimoMicrosPID = 0;

bool robotMoviendo = false;
bool rotacionActiva = false;

void IRAM_ATTR encoderIzquierda(){

  bool A = digitalRead(ENC_LA);
  bool B = digitalRead(ENC_LB);

  if(A == B)
    conteoIzquierdo++;
  else
    conteoIzquierdo--;
}

void IRAM_ATTR encoderDerecha(){

  bool A = digitalRead(ENC_RA);
  bool B = digitalRead(ENC_RB);

  if(A == B)
    conteoDerecho++;
  else
    conteoDerecho--;
}

void setupdip(){

  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);

  ledcWrite(ENA, pwmIzquierda);
  ledcWrite(ENB, pwmDerecha);

  pinMode(ENC_LA, INPUT_PULLUP);
  pinMode(ENC_LB, INPUT_PULLUP);

  pinMode(ENC_RA, INPUT_PULLUP);
  pinMode(ENC_RB, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_LA), encoderIzquierda, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_RA), encoderDerecha, CHANGE);
}

long obtenerDeltaPulsoL() {
  return conteoIzquierdo - referenciaConteoIzquierdo;
}

long obtenerDeltaPulsoR() {
  return conteoDerecho - referenciaConteoDerecho;
}

void iniciarConteoPulso(){
  referenciaConteoIzquierdo = conteoIzquierdo;
  referenciaConteoDerecho = conteoDerecho;
}

void ejecutardip(){

  if(robotMoviendo && !rotacionActiva){

    delay(100);

    unsigned long currentMicros = micros();
    float dt = ultimoMicrosPID == 0 ? 0.0f : (currentMicros - ultimoMicrosPID) / 1000000.0f;
    ultimoMicrosPID = currentMicros;

    long newL = conteoIzquierdo;
    long newR = conteoDerecho;

    int speedL = newL - ultimoConteoIzquierdo;
    int speedR = newR - ultimoConteoDerecho;

    ultimoConteoIzquierdo = newL;
    ultimoConteoDerecho = newR;

    errorVelocidad = abs(speedR) - abs(speedL);

    if(dt > 0.0f)
      integralError += errorVelocidad * dt;

    float derivative = dt > 0.0f ? (errorVelocidad - ultimoError) / dt : 0.0f;

    float correction = Kp * errorVelocidad + Ki * integralError + Kd * derivative;

    pwmIzquierda += correction;

    pwmIzquierda = constrain(pwmIzquierda, PWM_MIN, 255);

    ledcWrite(ENA, pwmIzquierda);
    ledcWrite(ENB, pwmDerecha);

    ultimoError = errorVelocidad;
  } else {
    ultimoMicrosPID = 0;
  }

}
