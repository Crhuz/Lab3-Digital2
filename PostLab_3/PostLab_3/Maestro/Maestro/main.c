 #define F_CPU 16000000UL  // Define la frecuencia del reloj del sistema (16 MHz) para las funciones de retardo
#include <avr/io.h>         // Librería principal de E/S del AVR
#include <util/delay.h>     // Librería para funciones de retardo como delayms()
#include "SPI.h"        // Archivo de cabecera personalizado para manejo de SPI
#include "UART.h"// Archivo de cabecera personalizado para manejo de UART
#include "UART2.h"
uint8_t valor_spi = 0;  // Variable para almacenar el valor recibido por SPI
float volt1 = 0;        // Variable para almacenar el voltaje del canal 1
float volt2 = 0;        // Variable para almacenar el voltaje del canal 2
int numero = 0;
unsigned char dato = 0;
uint8_t leds_val = 0;
void LEDS_PORT(uint8_t mascara);
unsigned char pines[8] = {2, 3, 4, 5, 6, 7, 8, 9};

int main(void)
{

	DDRD |= (1<<2)|(1<<3)|(1<<4)|(1<<5)|(1<<6)|(1<<7);
	DDRB |= (1<<0)|(1<<1)|(1<<2); // Incluye PB2 como salida (Chip Select SPI)
	PORTD = 0;
	PORTB = 0;

	SPI_init(SPI_MASTER_OSC_DIV16, SPI_DATA_ORDER_MSB, SPI_CLOCK_IDLE_HIGH, SPI_CLOCK_FIRST_EDGE);
	USART_Init(103);
	LEDS_PORT(0);

	char opcion;

	while (1)
	{
		// Mostrar menú principal
		UART_Char('\n');
		UART_Write("=============== MENU ============\r\n");
		UART_Write("1. Ver voltajes de los potenciometros\r\n");
		UART_Write("2. Ingresar numero para mostrar con LEDs y SPI\r\n");
		UART_Write("Selecciona una opcion: ");

		opcion = USART_Receive();
		UART_Char(opcion);
		UART_Char('\n');

		// Opción 1: Mostrar voltajes en bucle hasta presionar 'x'
		if (opcion == '1') {
			UART_Write("\r\nPresiona 'x' para salir de las lecturas.\r\n");

			while (1) {
				// Verificar si el usuario quiere salir (sin bloquear)
				if (UCSR0A & (1 << RXC0)) {
					char salida = UDR0;
					if (salida == 'x') break;
				}

				// Leer y mostrar voltaje 1
				PORTB &= ~(1<<2);
				SPI_Write('a');
				valor_spi = SPI_Read();
				volt1 = 5.0 * valor_spi / 255.0;
				PORTB |= (1<<2);

				// Leer y mostrar voltaje 2
				PORTB &= ~(1<<2);
				SPI_Write('b');
				valor_spi = SPI_Read();
				volt2 = 5.0 * valor_spi / 255.0;
				PORTB |= (1<<2);

				// Mostrar por UART
				UART_Char('\n');
				UART_Write("Volt 1: ");
				UART_Var(volt1);
				UART_Write(" V\r\n");

				UART_Write("Volt 2: ");
				UART_Var(volt2);
				UART_Write(" V\r\n");

				_delay_ms(500);
			}
		}

		// Opción 2: Ingresar un número completo y mostrarlo
		else if (opcion == '2') {
			// LIMPIAR EL BUFFER ANTES DE PEDIR EL NÚMERO
			_delay_ms(1000);  // Pequeña pausa
			while (UCSR0A & (1 << RXC0)) {
				char temp10 = UDR0;  // Leer y descartar caracteres residuales
			}
			
			UART_Write("\r\nIngresa un numero (0-255): ");
			uint8_t numero = USART_GetNum();
			// Confirmación
			UART_Write("\r\nNumero ingresado: ");
			UART_Num(numero);
			UART_Write("\r\n");
			// Mostrar en LEDs
			LEDS_PORT(numero);
			// Enviar por SPI
			PORTB &= ~(1<<2);
			SPI_Write(numero);
			valor_spi = SPI_Read();
			PORTB |= (1<<2);
		}

		else {
			UART_Write("Opcion invalida. Intenta nuevamente.\r\n");
		}
	}
}


 void LEDS_PORT(uint8_t mascara) {
     for(int i = 0; i<8; i++){ // verifica cada posición
         if(mascara&(1<<i)){    // enciende los pines
             uint8_t pin = pines[i];
             if(pin >= 8 && pin <= 13){
                 PORTB |= (1 << (pin - 8));
                 } else if (pin <= 7){
                 PORTD |= (1 << pin);    // coloca el valor en el puerto
             }
             } else { // apaga los pines
             uint8_t pin = pines[i];
             if(pin >= 8 && pin <= 13){
                 PORTB &= ~(1 << (pin - 8));
                 } else if (pin <= 7){
                 PORTD &= ~(1 << pin);
             }
         }
     }

 }

    /*// Configura el pin PB2 (Chip Select del SPI) como salida
    DDRB |= (1<<2);
    // Inicializa PB2 en nivel alto (CS inactivo)
    PORTB |= (1<<2);
    // Inicializa el SPI como maestro:
    // Frecuencia: Fosc/16, orden de bits MSB primero,
    // reloj inactivo en alto, primer flanco de subida válido
    SPI_init(SPI_MASTER_OSC_DIV16, SPI_DATA_ORDER_MSB, SPI_CLOCK_IDLE_HIGH, SPI_CLOCK_FIRST_EDGE);
    // Inicializa la UART con baud rate de 9600 (valor UBRR = 103 para 16 MHz)
    UART_Init();
    while (1)
    {
        // --- LABORATORIO ---
        // Comunicación SPI para leer el valor del primer potenciómetro
        PORTB &= ~(1<<2);         // Activa el esclavo (CS a 0)
        SPI_Write('a');           // Envía comando 'a' para solicitar voltaje 1
        valor_spi = SPI_Read();   // Lee la respuesta del esclavo
        volt1 = 5.00 * valor_spi / 255;  // Convierte el valor de 8 bits a voltaje (0-5V)
        PORTB |= (1<<2);          // Desactiva el esclavo (CS a 1)
        // Muestra el voltaje 1 en el monitor serial
        UART_Char('\n');
        UART_Char('\n');
        UART_Write("Volt 1: ");
        UART_Var(volt1);          // Envía el valor flotante como texto
        UART_Write(" V");
        // Comunicación SPI para leer el valor del segundo potenciómetro
        PORTB &= ~(1<<2);         // Activa el esclavo (CS a 0)
        SPI_Write('b');           // Envía comando 'b' para solicitar voltaje 2
        valor_spi = SPI_Read();   // Lee la respuesta del esclavo
        volt2 = 5.00 * valor_spi / 255;  // Convierte el valor a voltaje
        PORTB |= (1<<2);          // Desactiva el esclavo (CS a 1)
        // Muestra el voltaje 2 en el monitor serial
        UART_Char('\n');
        UART_Write("Volt 2: ");
        UART_Var(volt2);
        UART_Write(" V");
        delayms(500); // Pequeño retardo para evitar saturar la UART
    }*/