# Programador de ESC 4 en 1 (BLHeli_S / Bluejay) con RP2040

El RP2040 se presenta por USB como una controladora de vuelo con *passthrough*
(MSP + interfaz 4way) y habla con el bootloader de cada ESC por 1 hilo
(UART semiduplex, 19200 baudios). Se usa con https://esc-configurator.com
en Chrome o Edge.

Estado: el protocolo se probo en PC con un ESC simulado y el codigo de
esc-configurator. **Todavia no se compilo para ARM ni se probo en hardware.**

## 1. Elegir los pines

Edita `config.h` antes de compilar (numeros GPIO, no pines fisicos):

| Ajuste      | Por defecto | Pin fisico en la Pico |
|-------------|-------------|-----------------------|
| MOTOR1_PIN  | GP2         | 4                     |
| MOTOR2_PIN  | GP3         | 5                     |
| MOTOR3_PIN  | GP4         | 6                     |
| MOTOR4_PIN  | GP5         | 7                     |
| LED_PIN     | 25          | LED integrado         |

En una Pico W pon `LED_PIN -1`. Si hay pines repetidos o invalidos, la
compilacion falla con un mensaje.

## 2. Compilar

Necesitas pico-sdk 2.0.0 o superior.

**Linux (Debian/Ubuntu):**

    sudo apt install cmake git build-essential gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
    cmake -B build -DPICO_SDK_FETCH_FROM_GIT=ON
    cmake --build build -j

Tambien puedes elegir pines sin editar el archivo (borra `build/` si vuelves
a `config.h`, porque cmake recuerda estos valores):

    cmake -B build -DPICO_SDK_FETCH_FROM_GIT=ON -DMOTOR1_PIN=10 -DMOTOR2_PIN=11 -DMOTOR3_PIN=12 -DMOTOR4_PIN=13

**Windows:** instala la extension "Raspberry Pi Pico" de VS Code e importa
esta carpeta como proyecto.

**Sin instalar nada:** sube la carpeta a un repositorio de GitHub. La accion
incluida (`.github/workflows/build.yml`) compila y deja el `.uf2` en
*Actions > build > Artifacts*.

## 3. Grabar el RP2040

Manten BOOTSEL, conecta el USB y copia `build/esc4in1_programmer.uf2` a la
unidad `RPI-RP2`.

## 4. Conexiones

| RP2040      | ESC 4 en 1  |
|-------------|-------------|
| GND         | GND         |
| MOTOR1_PIN  | S1 / M1     |
| MOTOR2_PIN  | S2 / M2     |
| MOTOR3_PIN  | S3 / M3     |
| MOTOR4_PIN  | S4 / M4     |

- **No conectes VBAT, BAT ni la salida BEC del ESC al RP2040.** Los GPIO no
  toleran mas de 3,3 V. La Pico se alimenta solo por USB.
- El ESC se alimenta con su bateria.
- Recomendado: una resistencia de 330 a 470 ohm en serie en cada senal.
- **Quita las helices** y usa un *smoke stopper* la primera vez.

## 5. Usar

1. Conecta el RP2040 al PC y despues la bateria al ESC.
2. Abre esc-configurator.com, elige el puerto serie y pulsa **Connect**.
3. Pulsa **Read Settings**: deben aparecer los 4 ESC.
4. Antes de flashear, anota el *layout* actual (por ejemplo `A-H-30`) y
   guarda una copia del firmware si la pagina lo permite.
5. **Flash All** > Bluejay > el layout que corresponde a tu ESC > version.
   No uses la opcion de forzar si avisa que el layout o el MCU no coinciden.

## Limitaciones

- Solo ESC con MCU SiLabs EFM8 (BLHeli_S / Bluejay). No AM32 ni BLHeli_32.
- No hace girar motores (el control de motores de la pagina no funciona) ni
  mide la bateria.
- Solo RP2040.

## Si algo falla

| Sintoma | Revisar |
|---------|---------|
| No aparece el puerto | Cable USB de datos; Chrome o Edge |
| Conecta pero no lee ningun ESC | GND comun, bateria conectada, GPIO correctos. Desconecta y reconecta la bateria con la pagina ya conectada y vuelve a leer |
| Lee solo algunos ESC | Cable o GPIO de esos canales |
| Lecturas intermitentes | Cables mas cortos; resistencia de 4,7 k entre cada senal y 3V3 |
| Flasheo interrumpido | No cortes la energia; vuelve a leer y repite el flasheo |

## Pruebas en PC

    git clone https://github.com/stylesuxx/esc-configurator /tmp/esc-configurator
    test/run.sh /tmp/esc-configurator

Requiere gcc y node.

## Licencia

GPL-3.0-or-later. El protocolo sigue la implementacion de Betaflight.
