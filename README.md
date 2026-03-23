# MRROOT Robot Control

Este proyecto controla un robot diferencial a base de ruedas impulsadas por un ESP32 y se comunica por Bluetooth con un dispositivo maestro. Es ideal como base para prácticas de robótica, seguimiento de trayectorias o demostraciones de mallas cinemáticas básicas.

## Arquitectura general

- `aMRROOT.ino`: sketch principal que expone una interfaz de comandos vía `BluetoothSerial`, traduce órdenes a acciones motrices, habilita secuencias predefinidas (cuadrado, triángulo, octógono) y lanza rotaciones controladas por encoders.
- `control.ino`: responsabilidades de bajo nivel (PWM, lectura de encoders, control PID de pares de ruedas y conteo de pulsos). Las interrupciones actualizan los contadores, mientras que `ejecutardip()` aplica la corrección proporcional-integral-derivativa cuando el robot se mueve pero no está girando.

## Comunicación y comandos disponibles

1. **Movimientos básicos** (pueden incluir duración en milisegundos opcional):
   - `ADELANTE`, `ATRAS`, `IZQ`, `DER` (ej. `ADELANTE 1500` mueve por 1.5 s).
2. **Rotaciones absolutas**:
   - `GIRO <ángulo> <IZQ|DER>`: gira cantidades exactas (45, 90, 180, 360) usando el conteo de pulsos y la constante `PULSOS_POR_GRADO`.
3. **Secuencias geométricas**:
   - `CUADRADO`, `TRIANGULO`, `OCTOGONO` ejecutan pasos temporizados precargados.
4. **Parada y diagnóstico**:
   - `STOP` detiene el robot, imprime pulsos acumulados y muestra el cálculo de pulsos/grado para calibración.

## Control de motores y sensores

- Pines `IN1`..`IN4` seleccionan la dirección en los controladores de motor.
- `ENA` y `ENB` usan `ledcAttach` con resolución de 8 bits para manejar PWM en los drivers (frecuencia 1 kHz). Valores iniciales de PWM diferenciados para compensar desbalance (167 izquierda, 255 derecha).
- Los encoders conectados a `ENC_LA`, `ENC_LB`, `ENC_RA`, `ENC_RB` generan interrupciones con `CHANGE` para incrementar/decrementar los conteos.
- El PID (Kp 0.6, Ki 0.02, Kd 0.05) se aplica mientras `robotMoviendo` está activo y no hay rotación. Ajusta `pwmIzquierda` sobre la marcha y mantiene fija `pwmDerecha` como referencia.

## Flujo de ejecución

1. `setup()` inicia `Serial` y `SerialBT`, configura pines y llama a `setupdip()` para inicializar PWM y encoders.
2. En `loop()`, se leen comandos Bluetooth y se procesan con providencias: movimiento simple, movimiento temporizado, secuencias, giros con control de rotación y la respuesta de `STOP`.
3. Fuera de la recepción de comandos, se ejecutan `verificarFinDeRotacion()` y `actualizarMovimientoTemporizado()` para terminar acciones automáticas y lanzar el siguiente paso de una secuencia.

## Requisitos de hardware

- ESP32 (Bluetooth y suficientes GPIOs), preferible en la familia DEVKIT.
- Driver de motor como L298N o DRV8833 para manejar las cuatro entradas `IN1`..`IN4` y las salidas PWM `ENA`, `ENB`.
- Dos encoders con salidas A/B para detectar rotación de cada rueda.
- Fuente de alimentación adecuada para los motores y el ESP32.

## Compilación y despliegue

1. Abrir `aMRROOT.ino` o proyecto Arduino completo en el IDE oficial.
2. Seleccionar placa ESP32 correcta (ej. "ESP32 Dev Module") y puerto serie.
3. Compilar y cargar en la placa.
4. Emparejar un terminal Bluetooth con el dispositivo "MRROOTBOT" y enviar comandos terminados en `\n`.

## Calibración

- Ajusta los valores de PWM mínimo (`PWM_MIN`) y la ganancia PID para evitar que una rueda se atrase.
- Usa el comando `STOP` para leer los pulsos registrados por el encoder y calcular la eficiencia del giro (pulsos por grado).
- Si la rotación no coincide con el ángulo solicitado, modifica `PULSOS_POR_GRADO` o agrega una rutina de calibración adicional.

## Siguientes pasos sugeridos

1. Agregar filtrado digital o anti-rebote a las interrupciones de encoder si el conteo se vuelve ruidoso.
2. Integrar sensores adicionales (ultrasonidos, IMU) para navegación autónoma.
3. Empaquetar este código en una biblioteca o módulo reutilizable para otros robots.
